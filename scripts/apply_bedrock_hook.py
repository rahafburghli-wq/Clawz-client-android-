#!/usr/bin/env python3
"""Apply the pinned Android Bedrock EGL hook to the restored Clawz source tree."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def replace_once(path: Path, old: str, new: str, label: str) -> None:
    source = path.read_text(encoding="utf-8")
    if new in source:
        return
    if old not in source:
        raise SystemExit(f"Cannot apply {label}: expected source block was not found in {path}")
    path.write_text(source.replace(old, new, 1), encoding="utf-8")


cpp = ROOT / "clawz-android/src/main/cpp/android/android_entry.cpp"
replace_once(cpp, "#include <GLES3/gl3.h>\n",
             "#include <GLES3/gl3.h>\n#include <EGL/egl.h>\n", "EGL include")
replace_once(cpp, '#include "bridge_state.h"\n',
             '#include "bridge_state.h"\n#include "game_hook.h"\n', "hook header include")
replace_once(cpp, "bool g_initialized = false;\nbool g_glReady = false;\n",
             "std::atomic<bool> g_initialized{false};\nbool g_glReady = false;\nEGLContext g_rendererContext = EGL_NO_CONTEXT;\n",
             "atomic lifecycle and EGL context state")

old_init = "bool EnsureInitialized() { return g_initialized; }\n"
new_init = """bool EnsureInitialized() { return g_initialized.load(std::memory_order_acquire); }

bool EnsureRendererForCurrentContext() {
    const EGLContext context = eglGetCurrentContext();
    if (context == EGL_NO_CONTEXT) return false;
    if (context != g_rendererContext) {
        if (g_glReady) ImGui_ImplOpenGL3_Shutdown();
        g_glReady = ImGui_ImplOpenGL3_Init("#version 300 es");
        g_rendererContext = g_glReady ? context : EGL_NO_CONTEXT;
    }
    return g_glReady;
}

void DrawFrameInternal(int width, int height, float deltaSeconds) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!EnsureInitialized() || width <= 0 || height <= 0 || !EnsureRendererForCurrentContext()) return;
    const float dt = (deltaSeconds > 0.f && deltaSeconds < 1.f) ? deltaSeconds : 1.f / 60.f;
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
    io.DisplayFramebufferScale = ImVec2(1.f, 1.f);
    io.DeltaTime = dt;
    g_frameAverage = g_frameAverage <= 0.f ? (1.f / dt) : (g_frameAverage * 0.88f + (1.f / dt) * 0.12f);
    State::fps = g_frameAverage;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
    Menu::Draw();
    ImGui::Render();
    // Let the ImGui backend save and restore Bedrock's current GL state.
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    g_width = static_cast<uint32_t>(width);
    g_height = static_cast<uint32_t>(height);
}
"""
replace_once(cpp, old_init, new_init, "render-thread frame helper")

attach_marker = 'extern "C" JNIEXPORT jboolean JNICALL\nJava_dev_clawz_android_ClawzRuntime_nativeInitialize'
attach_code = """void ClawzRenderForGame(int width, int height, float deltaSeconds) {
    DrawFrameInternal(width, height, deltaSeconds);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_clawz_android_ClawzRuntime_nativeAttachToGame(JNIEnv*, jclass) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!EnsureInitialized()) return JNI_FALSE;
    return GameHook::Attach() ? JNI_TRUE : JNI_FALSE;
}

"""
replace_once(cpp, attach_marker, attach_code + attach_marker, "JNI attach entry point")

old_surface = """    if (g_glReady) ImGui_ImplOpenGL3_Shutdown();
    g_glReady = ImGui_ImplOpenGL3_Init("#version 300 es");
    return g_glReady ? JNI_TRUE : JNI_FALSE;
"""
new_surface = """    g_rendererContext = EGL_NO_CONTEXT;
    return EnsureRendererForCurrentContext() ? JNI_TRUE : JNI_FALSE;
"""
replace_once(cpp, old_surface, new_surface, "EGL context lifecycle")

old_draw = """    if (!g_initialized || !g_glReady || width <= 0 || height <= 0) return;
    const float dt = (deltaSeconds > 0.f && deltaSeconds < 1.f) ? deltaSeconds : 1.f / 60.f;
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
    io.DisplayFramebufferScale = ImVec2(1.f, 1.f);
    io.DeltaTime = dt;
    g_frameAverage = g_frameAverage <= 0.f ? (1.f / dt) : (g_frameAverage * 0.88f + (1.f / dt) * 0.12f);
    State::fps = g_frameAverage;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
    Menu::Draw();
    ImGui::Render();
    glViewport(0, 0, width, height);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    g_width = static_cast<uint32_t>(width); g_height = static_cast<uint32_t>(height);
"""
replace_once(cpp, old_draw, "    DrawFrameInternal(width, height, deltaSeconds);\n", "shared frame draw path")
# Serialize Java/UI input and menu-state calls with the EGL render callback.
replace_once(cpp,
    """Java_dev_clawz_android_ClawzRuntime_nativeToggleMenu(JNIEnv*, jclass) {
    if (!g_initialized) return;""",
    """Java_dev_clawz_android_ClawzRuntime_nativeToggleMenu(JNIEnv*, jclass) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_initialized) return;""",
    "serialize menu toggle with rendering")
replace_once(cpp,
    """Java_dev_clawz_android_ClawzRuntime_nativeIsMenuOpen(JNIEnv*, jclass) {
    return Menu::IsOpen() ? JNI_TRUE : JNI_FALSE;""",
    """Java_dev_clawz_android_ClawzRuntime_nativeIsMenuOpen(JNIEnv*, jclass) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return Menu::IsOpen() ? JNI_TRUE : JNI_FALSE;""",
    "serialize menu state reads with rendering")
replace_once(cpp,
    """Java_dev_clawz_android_ClawzRuntime_nativeOnTouch(JNIEnv*, jclass, jint action, jfloat x, jfloat y, jint pointerId) {
    if (!g_initialized || !Menu::IsOpen() || pointerId != 0) return JNI_FALSE;""",
    """Java_dev_clawz_android_ClawzRuntime_nativeOnTouch(JNIEnv*, jclass, jint action, jfloat x, jfloat y, jint pointerId) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_initialized || !Menu::IsOpen() || pointerId != 0) return JNI_FALSE;""",
    "serialize touch input with rendering")
replace_once(cpp,
    """Java_dev_clawz_android_ClawzRuntime_nativeOnKey(JNIEnv*, jclass, jint keyCode, jint action, jint unicode) {
    if (!g_initialized) return JNI_FALSE;""",
    """Java_dev_clawz_android_ClawzRuntime_nativeOnKey(JNIEnv*, jclass, jint keyCode, jint action, jint unicode) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_initialized) return JNI_FALSE;""",
    "serialize key input with rendering")
replace_once(cpp,
    """Java_dev_clawz_android_ClawzRuntime_nativeRecordGameTap(JNIEnv*, jclass, jint button) {
    if (g_initialized && button >= 0 && button <= 1) Input::RecordClick(button);""",
    """Java_dev_clawz_android_ClawzRuntime_nativeRecordGameTap(JNIEnv*, jclass, jint button) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_initialized && button >= 0 && button <= 1) Input::RecordClick(button);""",
    "serialize click tracking with rendering")
replace_once(cpp,
    """Java_dev_clawz_android_ClawzRuntime_nativeSetInGame(JNIEnv*, jclass, jboolean inGame) {
    if (g_initialized) { ClawzSetInGame(inGame == JNI_TRUE); State::gameCursorVisible = (inGame != JNI_TRUE) || State::open.load(); }""",
    """Java_dev_clawz_android_ClawzRuntime_nativeSetInGame(JNIEnv*, jclass, jboolean inGame) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_initialized) { ClawzSetInGame(inGame == JNI_TRUE); State::gameCursorVisible = (inGame != JNI_TRUE) || State::open.load(); }""",
    "serialize game-state updates with rendering")

replace_once(cpp, "    g_unload = true;\n    Config::Save();\n",
             "    g_unload = true;\n    GameHook::Detach();\n    Config::Save();\n", "hook detach on shutdown")
replace_once(cpp, "    g_glReady = false;\n    ImGui::DestroyContext();\n",
             "    g_glReady = false;\n    g_rendererContext = EGL_NO_CONTEXT;\n    ImGui::DestroyContext();\n",
             "renderer context reset")

cmake = ROOT / "clawz-android/src/main/cpp/CMakeLists.txt"
replace_once(cmake, "    android/android_entry.cpp\n",
             "    android/android_entry.cpp\n    android/port/game_hook.cpp\n", "hook compilation")
replace_once(cmake, "    find_library(ANDROID_GLES GLESv3 REQUIRED)\n"
                    "    target_link_libraries(clawz_android PRIVATE ${ANDROID_LOG} ${ANDROID_LIB} ${ANDROID_EGL} ${ANDROID_GLES})\n",
             "    find_library(ANDROID_GLES GLESv3 REQUIRED)\n"
             "    find_library(ANDROID_DL dl REQUIRED)\n"
             "    target_link_libraries(clawz_android PRIVATE ${ANDROID_LOG} ${ANDROID_LIB} ${ANDROID_EGL} ${ANDROID_GLES} ${ANDROID_DL})\n",
             "libdl linkage")

java = ROOT / "clawz-android/src/main/java/dev/clawz/android/ClawzRuntime.java"
replace_once(java, """    /** Call after an OpenGL ES 3 context becomes current, and again after context recreation. */
    public static boolean surfaceCreated() { return nativeSurfaceCreated(); }
""", """    /** Optional manual renderer setup; the Bedrock EGL hook also initializes on its render thread. */
    public static boolean surfaceCreated() { return nativeSurfaceCreated(); }

    /**
     * Attach to the matching in-process Bedrock 1.26.70 ARM64 build.
     * Returns false until libminecraftpe.so is loaded, or if its GNU build ID differs.
     */
    public static boolean attachToGame() { return nativeAttachToGame(); }
""", "Java attach API")
replace_once(java, "    private static native boolean nativeInitialize(AssetManager assets, String filesDir);\n",
             "    private static native boolean nativeInitialize(AssetManager assets, String filesDir);\n"
             "    private static native boolean nativeAttachToGame();\n", "JNI declaration")

status = ROOT / "PORTING_STATUS.md"
status_text = status.read_text(encoding="utf-8")
status_note = """
## Android Bedrock hook added

The Android source-port branch now includes a version-guarded eglSwapBuffers import hook. It verifies GNU build ID c49cfa3e05869104c8915406b8865945b9d9c8a7, resolves the AArch64 R_AARCH64_JUMP_SLOT relocation by symbol name at runtime, temporarily adjusts the GOT page protection for the patch, and restores the original import during shutdown. It draws the existing Clawz ImGui menu on the game render thread using the current EGL/GLES3 context.

This code has not yet been built in CI or tested on a physical device. The host must load the Clawz AAR in the same process as Bedrock, call ClawzRuntime.initialize(context), and then call ClawzRuntime.attachToGame() after the matching libminecraftpe.so is loaded. A different GNU build ID is rejected.
"""
if "## Android Bedrock hook added" not in status_text:
    status.write_text(status_text.rstrip() + "\n\n" + status_note.strip() + "\n", encoding="utf-8")

readme = ROOT / "README.md"
readme_text = readme.read_text(encoding="utf-8")
readme_note = """
## Attaching to Android Bedrock 1.26.70 ARM64

The Android runtime contains a build-ID-guarded eglSwapBuffers import hook for the user-supplied 70v2.zip game binary. It draws Clawz on Bedrock's current EGL/GLES3 render thread and refuses to patch another libminecraftpe.so build.

The host must load the AAR/native library inside the same process as Bedrock. After Bedrock has loaded its game library, initialize Clawz and request attachment:

    ClawzRuntime.initialize(context);
    boolean attached = ClawzRuntime.attachToGame();

attachToGame() returns false if Bedrock is not loaded yet or if the GNU build ID differs. The host can retry after the library is loaded. ClawzRuntime.shutdown() restores the original EGL import before tearing down ImGui.

This hook is an in-process menu-rendering integration point, not a completed port of the Windows game bindings. Player/world/camera/network interfaces and the remaining gameplay modules still need Android-specific implementations and device validation.
"""
if "## Attaching to Android Bedrock 1.26.70 ARM64" not in readme_text:
    readme.write_text(readme_text.rstrip() + "\n\n" + readme_note.strip() + "\n", encoding="utf-8")

print("Applied Android Bedrock build-ID-guarded EGL hook integration.")
