#include "game_probe.hpp"

#include <link.h>
#include <cstring>

namespace clawz {
namespace {
int visitImage(dl_phdr_info* info, std::size_t, void* userData) {
    auto* result = static_cast<GameProbeResult*>(userData);
    if (info == nullptr || info->dlpi_name == nullptr) return 0;
    const char* name = std::strrchr(info->dlpi_name, '/');
    name = name == nullptr ? info->dlpi_name : name + 1;
    if (std::strcmp(name, "libminecraftpe.so") == 0) {
        result->found = true;
        result->baseAddress = static_cast<std::uintptr_t>(info->dlpi_addr);
        result->libraryPath = info->dlpi_name;
        return 1;
    }
    return 0;
}
} // namespace

GameProbeResult probeMinecraftLibrary() noexcept {
    GameProbeResult result;
    dl_iterate_phdr(visitImage, &result);
    return result;
}

} // namespace clawz
