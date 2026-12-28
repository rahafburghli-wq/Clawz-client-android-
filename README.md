# Clawz Android port (work in progress)

This repository ports Clawz Client 2.2.2 to Android ARM64 as a native library for a launcher that already hosts Minecraft Bedrock in the same process. The Windows x64 client remains the reference implementation; its Win32 hooks, Direct3D renderer, offsets, signatures and calling conventions are not reused on Android.

## Current stage: mobile menu shell

- Android Library module targeting `arm64-v8a` (Android API 26+).
- JNI bridge and read-only detection of the host process's `libminecraftpe.so` image.
- Persistent native configuration, bounded input event queue and native status reporting.
- Touch-friendly Clawz menu overlay that can be attached to the host Minecraft Activity.
- Upstream GDK feature inventory shown by category, with per-feature Android port prerequisites.
- All gameplay/rendering controls remain locked. No Android Bedrock engine hooks or gameplay modules are claimed as functional.
- GitHub Actions builds the ARM64 AAR and runs portable C++ tests.

The upstream `gdk/FEATURES.md` prose says “47 modules”, but its table enumerates 51 entries and `gdk/Dll/src/modules/registry.cpp` plus `movement.cpp` instantiate 51 module objects. The Android catalog mirrors the 51 registered entries: HUD 17, Render 8, Movement 3, Player 10, World 7 and Misc 6. This discrepancy is recorded rather than silently discarding modules.

## Build

```bash
gradle :clawz-android:assembleRelease
```

The AAR is produced under `clawz-android/build/outputs/aar/` and contains `libclawz_android.so` for `arm64-v8a`.

Portable C++ core tests:

```bash
cmake -S clawz-android/src/main/cpp -B build-core
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

## Host integration

Add the AAR to the Android host app and include it as a dependency. Attach the overlay to the Activity that actually hosts Minecraft (not the launcher screen):

```kotlin
import dev.clawz.android.ClawzOverlay

// In MinecraftActivity.onResume(), after super.onResume():
ClawzOverlay.attach(this)

// In dispatchKeyEvent(), before forwarding to the game:
if (ClawzOverlay.handleKey(this, event.keyCode, event.action, event.repeatCount > 0)) {
    return true
}

// In MinecraftActivity.onDestroy(), before super.onDestroy():
ClawzOverlay.detach(this)
```

The touch menu is an Android View layered over the host Activity. It does not consume game touch input while closed. F9 toggles the menu on a physical keyboard; a floating Clawz button opens it on touch devices.

Configuration is stored under the host app's private files directory, not Minecraft's version-isolated `games/com.mojang` directory. The bridge only probes for `libminecraftpe.so`; it does not launch Minecraft, inject into another process, modify game memory, install hooks or bypass Minecraft authentication/licensing.

See `ICE_CLIENT_INTEGRATION.md` for Ice/Xelo attachment notes and `PORTING_STATUS.md` for implementation status.

## Remaining engineering blocker

A playable feature port still requires Android-version-specific Bedrock engine and RenderDragon research. The uploaded Clawz source supplies Windows offsets/signatures and x64 hook implementations for its GDK builds, not Android ARM64 symbols or callable interfaces. Implement and test each Android engine adapter against the exact Android Bedrock build before enabling any module.
