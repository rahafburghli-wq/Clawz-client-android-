# Clawz Android port (work in progress)

This repository is the Android port workspace for Clawz Client 2.2.2. The Windows x64 client remains the reference implementation; Android is being developed as a separate ARM64 native library for a host launcher that already starts Minecraft Bedrock.

## Current stage

- Android Library module with an ARM64-only NDK build (`arm64-v8a`).
- JNI bridge that can be loaded by an Android launcher in the Minecraft host process.
- Read-only detection of the loaded `libminecraftpe.so` image via `dl_iterate_phdr`.
- Bounded touch/key input queue and persistent client settings under the host app's private files directory.
- Catalog of the upstream GDK feature set with explicit `waiting_for_android_engine_adapter` status.
- GitHub Actions workflow to build the release AAR.

**No gameplay feature is enabled yet.** This stage deliberately does not reuse Windows x64 offsets/signatures, install hooks, patch game memory, or claim that catalog entries are working. Android Bedrock's ARM64 engine and RenderDragon integration must be researched and tested before features can be safely implemented.

## Build

Open the repository in Android Studio or run:

```bash
gradle :clawz-android:assembleRelease
```

The AAR is produced under `clawz-android/build/outputs/aar/`. It contains `libclawz_android.so` for `arm64-v8a`.

Portable core smoke tests (host CMake):

```bash
cmake -S clawz-android/src/main/cpp -B build-core -G Ninja
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

## Host integration contract

The host must already be running Minecraft in the same process and may load the AAR/library only through its supported runtime lifecycle. The host should:

1. Call `ClawzBridge.initialize(context)` after the process is ready.
2. Forward touch/key events to the bridge while preserving normal game input unless the client explicitly consumes an event.
3. Call `ClawzBridge.onFrame(width, height, density)` on the render thread with the graphics context current.
4. Call `ClawzBridge.shutdown()` before unloading the client/runtime.

The current `onFrame` callback only records lifecycle/frame information; the Android overlay renderer is a later porting stage. It does not draw into Minecraft yet.

## Upstream feature inventory

The catalog is based on `gdk/FEATURES.md` from Clawz 2.2.2. Each feature needs its own Android game adapter. Module names are preserved for parity, but a catalog entry is not an implementation.
