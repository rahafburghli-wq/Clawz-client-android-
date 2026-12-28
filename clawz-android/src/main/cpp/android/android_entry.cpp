#include "config_store.hpp"
#include "feature_catalog.hpp"
#include "game_probe.hpp"
#include "input_router.hpp"
#include <jni.h>
#include <atomic>
#include <mutex>
#include <sstream>

namespace {
std::mutex mutex;
clawz::ConfigStore config;
clawz::InputRouter input;
std::atomic<bool> ready{false};
std::atomic<unsigned long long> frames{0};
std::string deviceAbi = "unknown";
int sdk = 0;
clawz::GameProbeResult game;
std::string fromJni(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* text = env->GetStringUTFChars(value, nullptr);
    if (!text) return {};
    std::string result(text);
    env->ReleaseStringUTFChars(value, text);
    return result;
}
jstring toJni(JNIEnv* env, const std::string& value) { return env->NewStringUTF(value.c_str()); }
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) { return JNI_VERSION_1_6; }
extern "C" JNIEXPORT jboolean JNICALL
Java_dev_clawz_android_ClawzBridge_nativeInitialize(JNIEnv* env, jclass, jstring path, jint sdkInt, jstring abi) {
#if !defined(__aarch64__)
    return JNI_FALSE;
#endif
    std::lock_guard<std::mutex> guard(mutex);
    const std::string dir = fromJni(env, path);
    if (dir.empty() || !config.load(dir)) return JNI_FALSE;
    sdk = sdkInt; deviceAbi = fromJni(env, abi); game = clawz::probeMinecraftLibrary();
    ready.store(true); return JNI_TRUE;
}
extern "C" JNIEXPORT void JNICALL
Java_dev_clawz_android_ClawzBridge_nativeShutdown(JNIEnv*, jclass) {
    std::lock_guard<std::mutex> guard(mutex);
    if (ready.load()) (void)config.save();
    ready.store(false);
}
extern "C" JNIEXPORT jstring JNICALL
Java_dev_clawz_android_ClawzBridge_nativeStatusJson(JNIEnv* env, jclass) {
    std::lock_guard<std::mutex> guard(mutex);
    std::size_t count = 0; (void)clawz::featureCatalog(count);
    std::ostringstream out;
    out << "{\"initialized\":" << (ready.load() ? "true" : "false")
        << ",\"abi\":\"" << deviceAbi << "\",\"sdkInt\":" << sdk
        << ",\"minecraftLibraryLoaded\":" << (game.found ? "true" : "false")
        << ",\"minecraftLibraryBase\":" << game.baseAddress
        << ",\"catalogFeatures\":" << count << ",\"androidFeaturesImplemented\":0"
        << ",\"framesObserved\":" << frames.load()
        << ",\"menuOpen\":" << (config.config().menuOpen ? "true" : "false") << '}';
    return toJni(env, out.str());
}
extern "C" JNIEXPORT jint JNICALL Java_dev_clawz_android_ClawzBridge_nativeFeatureCount(JNIEnv*, jclass) {
    std::size_t n = 0; (void)clawz::featureCatalog(n); return static_cast<jint>(n);
}
extern "C" JNIEXPORT jstring JNICALL Java_dev_clawz_android_ClawzBridge_nativeFeatureName(JNIEnv* e, jclass, jint i) {
    std::size_t n = 0; const auto* f = clawz::featureCatalog(n);
    return i < 0 || static_cast<std::size_t>(i) >= n ? toJni(e, "") : toJni(e, std::string(f[i].name));
}
extern "C" JNIEXPORT jstring JNICALL Java_dev_clawz_android_ClawzBridge_nativeFeatureCategory(JNIEnv* e, jclass, jint i) {
    std::size_t n = 0; const auto* f = clawz::featureCatalog(n);
    return i < 0 || static_cast<std::size_t>(i) >= n ? toJni(e, "") : toJni(e, clawz::categoryName(f[i].category));
}
extern "C" JNIEXPORT jstring JNICALL Java_dev_clawz_android_ClawzBridge_nativeFeatureNote(JNIEnv* e, jclass, jint i) {
    std::size_t n = 0; const auto* f = clawz::featureCatalog(n);
    return i < 0 || static_cast<std::size_t>(i) >= n ? toJni(e, "") : toJni(e, std::string(f[i].sourceNote));
}
extern "C" JNIEXPORT jstring JNICALL Java_dev_clawz_android_ClawzBridge_nativeFeatureStatus(JNIEnv* e, jclass, jint i) {
    std::size_t n = 0; (void)clawz::featureCatalog(n);
    return toJni(e, i < 0 || static_cast<std::size_t>(i) >= n ? "invalid_index" : "waiting_for_android_engine_adapter");
}
extern "C" JNIEXPORT jboolean JNICALL Java_dev_clawz_android_ClawzBridge_nativeSetFeatureEnabled(JNIEnv*, jclass, jint, jboolean) { return JNI_FALSE; }
extern "C" JNIEXPORT void JNICALL Java_dev_clawz_android_ClawzBridge_nativeSetMenuOpen(JNIEnv*, jclass, jboolean open) {
    std::lock_guard<std::mutex> guard(mutex); config.config().menuOpen = open == JNI_TRUE;
    if (ready.load()) (void)config.save();
}
extern "C" JNIEXPORT void JNICALL Java_dev_clawz_android_ClawzBridge_nativeOnFrame(JNIEnv*, jclass, jint, jint, jfloat) {
    if (!ready.load()) return;
    clawz::InputEvent events[clawz::InputRouter::Capacity]; (void)input.drain(events, clawz::InputRouter::Capacity);
    if ((++frames % 120u) == 0u) { std::lock_guard<std::mutex> guard(mutex); if (ready.load()) game = clawz::probeMinecraftLibrary(); }
}
extern "C" JNIEXPORT jboolean JNICALL Java_dev_clawz_android_ClawzBridge_nativeOnTouch(JNIEnv*, jclass, jint a, jint id, jfloat x, jfloat y) {
    if (!ready.load()) return JNI_FALSE;
    input.pushTouch(a, id, x, y);
    return JNI_FALSE; // No overlay UI exists yet, so never consume Minecraft touch input.
}
extern "C" JNIEXPORT jboolean JNICALL Java_dev_clawz_android_ClawzBridge_nativeOnKey(JNIEnv*, jclass, jint key, jboolean down, jboolean repeat) {
    if (!ready.load()) return JNI_FALSE;
    input.pushKey(key, down == JNI_TRUE, repeat == JNI_TRUE); std::lock_guard<std::mutex> guard(mutex);
    if (down == JNI_TRUE && repeat == JNI_FALSE && key == config.config().menuKeyCode) {
        config.config().menuOpen = !config.config().menuOpen; (void)config.save(); return JNI_TRUE;
    }
    return JNI_FALSE; // Until the menu is drawn, keep normal game key input intact.
}