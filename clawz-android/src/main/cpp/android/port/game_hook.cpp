#include "game_hook.h"

#include <EGL/egl.h>
#include <android/log.h>
#include <elf.h>
#include <link.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cerrno>
#include <ctime>

#include <atomic>
#include <cstdint>
#include <cstring>

#define CLAWZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "ClawzHook", __VA_ARGS__)
#define CLAWZ_LOGW(...) __android_log_print(ANDROID_LOG_WARN, "ClawzHook", __VA_ARGS__)
#define CLAWZ_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "ClawzHook", __VA_ARGS__)

namespace {
// GNU build ID from the user-supplied 70v2/libminecraftpe.so.
constexpr uint8_t kBedrockBuildId[20] = {
    0xc4, 0x9c, 0xfa, 0x3e, 0x05, 0x86, 0x91, 0x04, 0xc8, 0x91,
    0x54, 0x06, 0xb8, 0x86, 0x59, 0x45, 0xb9, 0xd9, 0xc8, 0xa7
};
constexpr char kBedrockSoname[] = "libminecraftpe.so";
using EglSwapBuffersFn = EGLBoolean (*)(EGLDisplay, EGLSurface);

std::atomic<EglSwapBuffersFn> g_originalSwap{nullptr};
std::atomic<void**> g_importSlot{nullptr};
std::atomic<bool> g_attached{false};

uintptr_t Align4(uintptr_t value) { return (value + 3u) & ~uintptr_t(3u); }

bool HasExpectedBuildId(const dl_phdr_info* info) {
    const uintptr_t base = static_cast<uintptr_t>(info->dlpi_addr);
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr)& ph = info->dlpi_phdr[i];
        if (ph.p_type != PT_NOTE || ph.p_memsz < sizeof(ElfW(Nhdr))) continue;
        const uint8_t* cursor = reinterpret_cast<const uint8_t*>(base + ph.p_vaddr);
        const uint8_t* end = cursor + ph.p_memsz;
        while (cursor + sizeof(ElfW(Nhdr)) <= end) {
            const auto* note = reinterpret_cast<const ElfW(Nhdr)*>(cursor);
            cursor += sizeof(ElfW(Nhdr));
            const uintptr_t nameSize = Align4(note->n_namesz);
            const uintptr_t descSize = Align4(note->n_descsz);
            if (cursor + nameSize + descSize > end) break;
            const uint8_t* name = cursor;
            const uint8_t* desc = cursor + nameSize;
            if (note->n_type == NT_GNU_BUILD_ID && note->n_namesz >= 3 &&
                std::memcmp(name, "GNU", 3) == 0 &&
                note->n_descsz == sizeof(kBedrockBuildId)) {
                return std::memcmp(desc, kBedrockBuildId, sizeof(kBedrockBuildId)) == 0;
            }
            cursor += nameSize + descSize;
        }
    }
    return false;
}

int ProtectionForAddress(const dl_phdr_info* info, uintptr_t address) {
    const uintptr_t base = static_cast<uintptr_t>(info->dlpi_addr);
    bool inRelro = false;
    int loadProtection = -1;
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr)& ph = info->dlpi_phdr[i];
        const uintptr_t start = base + ph.p_vaddr;
        const uintptr_t end = start + ph.p_memsz;
        if (ph.p_type == PT_GNU_RELRO && address >= start && address < end) inRelro = true;
        if (ph.p_type == PT_LOAD && address >= start && address < end) {
            loadProtection = 0;
            if (ph.p_flags & PF_R) loadProtection |= PROT_READ;
            if (ph.p_flags & PF_W) loadProtection |= PROT_WRITE;
            if (ph.p_flags & PF_X) loadProtection |= PROT_EXEC;
        }
    }
    if (loadProtection < 0) return -1;
    // Bionic seals GNU_RELRO pages read-only after relocations have completed.
    return inRelro ? PROT_READ : loadProtection;
}

bool WriteImport(void** slot, void* value, int restoreProtection) {
    if (restoreProtection < 0) return false;
    const long pageSizeRaw = sysconf(_SC_PAGESIZE);
    if (pageSizeRaw <= 0) return false;
    const uintptr_t pageSize = static_cast<uintptr_t>(pageSizeRaw);
    const uintptr_t address = reinterpret_cast<uintptr_t>(slot);
    const uintptr_t page = address & ~(pageSize - 1u);
    if (mprotect(reinterpret_cast<void*>(page), pageSize, PROT_READ | PROT_WRITE) != 0) {
        CLAWZ_LOGE("mprotect(RW) failed for eglSwapBuffers GOT slot: %d", errno);
        return false;
    }
    void* previous = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    __atomic_store_n(slot, value, __ATOMIC_RELEASE);
    if (mprotect(reinterpret_cast<void*>(page), pageSize, restoreProtection) != 0) {
        const int restoreError = errno;
        CLAWZ_LOGE("Could not restore GOT page permissions after patch: %d", restoreError);
        if (mprotect(reinterpret_cast<void*>(page), pageSize, PROT_READ | PROT_WRITE) == 0) {
            __atomic_store_n(slot, previous, __ATOMIC_RELEASE);
            (void)mprotect(reinterpret_cast<void*>(page), pageSize, restoreProtection);
        }
        return false;
    }
    return true;
}

EGLBoolean HookedEglSwapBuffers(EGLDisplay display, EGLSurface surface) {
    const EglSwapBuffersFn original = g_originalSwap.load(std::memory_order_acquire);
    if (original == nullptr) return EGL_FALSE;

    static thread_local bool inHook = false;
    if (!inHook) {
        inHook = true;
        if (eglGetCurrentContext() != EGL_NO_CONTEXT && surface != EGL_NO_SURFACE) {
            EGLint width = 0;
            EGLint height = 0;
            if (eglQuerySurface(display, surface, EGL_WIDTH, &width) == EGL_TRUE &&
                eglQuerySurface(display, surface, EGL_HEIGHT, &height) == EGL_TRUE &&
                width > 0 && height > 0) {
                static int64_t previousNs = 0;
                timespec now{};
                if (clock_gettime(CLOCK_MONOTONIC, &now) == 0) {
                    const int64_t currentNs = static_cast<int64_t>(now.tv_sec) * 1000000000LL + now.tv_nsec;
                    float delta = previousNs == 0 ? (1.0f / 60.0f)
                        : static_cast<float>(currentNs - previousNs) / 1000000000.0f;
                    previousNs = currentNs;
                    if (!(delta > 0.0f && delta < 0.25f)) delta = 1.0f / 60.0f;
                    ClawzRenderForGame(width, height, delta);
                }
            }
        }
        inHook = false;
    }
    return original(display, surface);
}

struct AttachContext {
    bool moduleSeen = false;
    bool buildIdMatched = false;
    bool relocationFound = false;
    bool installed = false;
};

int FindAndInstall(dl_phdr_info* info, size_t, void* opaque) {
    auto* result = static_cast<AttachContext*>(opaque);
    if (info->dlpi_name == nullptr) return 0;
    const char* fileName = std::strrchr(info->dlpi_name, '/');
    fileName = fileName ? fileName + 1 : info->dlpi_name;
    if (std::strcmp(fileName, kBedrockSoname) != 0) return 0;

    result->moduleSeen = true;
    if (!HasExpectedBuildId(info)) {
        CLAWZ_LOGE("libminecraftpe.so build ID mismatch; refusing to hook this game build.");
        return 1;
    }
    result->buildIdMatched = true;

    const uintptr_t base = static_cast<uintptr_t>(info->dlpi_addr);
    const ElfW(Dyn)* dynamic = nullptr;
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) {
            dynamic = reinterpret_cast<const ElfW(Dyn)*>(base + info->dlpi_phdr[i].p_vaddr);
            break;
        }
    }
    if (!dynamic) return 1;

    const ElfW(Sym)* symbols = nullptr;
    const char* strings = nullptr;
    const ElfW(Rela)* relocations = nullptr;
    size_t relocationBytes = 0;
    ElfW(Sword) relocationType = 0;
    for (const ElfW(Dyn)* entry = dynamic; entry->d_tag != DT_NULL; ++entry) {
        switch (entry->d_tag) {
            case DT_SYMTAB: symbols = reinterpret_cast<const ElfW(Sym)*>(base + entry->d_un.d_ptr); break;
            case DT_STRTAB: strings = reinterpret_cast<const char*>(base + entry->d_un.d_ptr); break;
            case DT_JMPREL: relocations = reinterpret_cast<const ElfW(Rela)*>(base + entry->d_un.d_ptr); break;
            case DT_PLTRELSZ: relocationBytes = static_cast<size_t>(entry->d_un.d_val); break;
            case DT_PLTREL: relocationType = static_cast<ElfW(Sword)>(entry->d_un.d_val); break;
            default: break;
        }
    }
    if (!symbols || !strings || !relocations || relocationType != DT_RELA ||
        relocationBytes < sizeof(ElfW(Rela))) return 1;

    const size_t count = relocationBytes / sizeof(ElfW(Rela));
    for (size_t i = 0; i < count; ++i) {
        const ElfW(Rela)& relocation = relocations[i];
        if (ELF64_R_TYPE(relocation.r_info) != R_AARCH64_JUMP_SLOT) continue;
        const size_t symbolIndex = static_cast<size_t>(ELF64_R_SYM(relocation.r_info));
        const char* symbolName = strings + symbols[symbolIndex].st_name;
        if (std::strcmp(symbolName, "eglSwapBuffers") != 0) continue;

        result->relocationFound = true;
        auto** slot = reinterpret_cast<void**>(base + relocation.r_offset);
        void* current = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
        if (current == reinterpret_cast<void*>(&HookedEglSwapBuffers)) {
            result->installed = true;
            g_importSlot.store(slot, std::memory_order_release);
            g_attached.store(true, std::memory_order_release);
            return 1;
        }
        if (current == nullptr) {
            CLAWZ_LOGE("eglSwapBuffers GOT slot is null; refusing to patch.");
            return 1;
        }

        const int restoreProtection = ProtectionForAddress(info, reinterpret_cast<uintptr_t>(slot));
        g_originalSwap.store(reinterpret_cast<EglSwapBuffersFn>(current), std::memory_order_release);
        if (WriteImport(slot, reinterpret_cast<void*>(&HookedEglSwapBuffers), restoreProtection)) {
            g_importSlot.store(slot, std::memory_order_release);
            g_attached.store(true, std::memory_order_release);
            result->installed = true;
            CLAWZ_LOGI("Installed build-ID-guarded eglSwapBuffers hook for Bedrock 1.26.70 ARM64.");
        } else {
            g_originalSwap.store(nullptr, std::memory_order_release);
        }
        return 1;
    }
    return 1;
}

int FindAndRestore(dl_phdr_info* info, size_t, void* opaque) {
    auto** wanted = static_cast<void***>(opaque);
    if (info->dlpi_name == nullptr) return 0;
    const char* fileName = std::strrchr(info->dlpi_name, '/');
    fileName = fileName ? fileName + 1 : info->dlpi_name;
    if (std::strcmp(fileName, kBedrockSoname) != 0 || !HasExpectedBuildId(info)) return 0;
    void** slot = g_importSlot.load(std::memory_order_acquire);
    if (!slot || slot != *wanted) return 0;
    const int protection = ProtectionForAddress(info, reinterpret_cast<uintptr_t>(slot));
    EglSwapBuffersFn original = g_originalSwap.load(std::memory_order_acquire);
    if (original && WriteImport(slot, reinterpret_cast<void*>(original), protection)) {
        g_attached.store(false, std::memory_order_release);
        g_importSlot.store(nullptr, std::memory_order_release);
        // Keep the original function pointer alive for any callback already in flight.
        CLAWZ_LOGI("Restored original eglSwapBuffers GOT import.");
    }
    return 1;
}
} // namespace

namespace GameHook {
bool Attach() {
    if (g_attached.load(std::memory_order_acquire)) return true;
    AttachContext context{};
    dl_iterate_phdr(FindAndInstall, &context);
    if (!context.moduleSeen) CLAWZ_LOGW("libminecraftpe.so is not loaded in this process yet.");
    else if (context.buildIdMatched && !context.relocationFound)
        CLAWZ_LOGE("Pinned Bedrock build has no eglSwapBuffers JUMP_SLOT import.");
    return context.installed;
}

void Detach() {
    void** slot = g_importSlot.load(std::memory_order_acquire);
    if (!slot) return;
    void** expected = slot;
    dl_iterate_phdr(FindAndRestore, &expected);
}

bool IsAttached() { return g_attached.load(std::memory_order_acquire); }
} // namespace GameHook
