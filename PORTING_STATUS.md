# Android porting status

## Stage 0 — native host foundation

- [x] Separate Android ARM64 module; Windows project remains unchanged.
- [x] JNI initialization/shutdown bridge.
- [x] Android private-storage configuration file.
- [x] Touch/key event queue.
- [x] `libminecraftpe.so` loaded-image detection without modifying the game.
- [x] Upstream feature catalog and explicit unavailable status.
- [x] Portable core smoke tests.
- [ ] Android NDK build verified on CI/device.
- [ ] Renderer backend and touch UI.
- [ ] Android Bedrock build identification and symbol/ABI research.
- [ ] First verified engine hook and first functioning module.

## Porting rules

- Do not reuse Windows x64 addresses, offsets, signatures, calling conventions, Direct3D hooks, or Win32 input/cursor code on Android.
- Do not install an engine hook until its target, ABI, thread, lifecycle and rollback behavior are verified for the exact Android Bedrock build.
- Keep each module unavailable until its Android implementation has a test and is connected to a verified engine adapter.
- Keep Minecraft authentication/licensing behavior unchanged; do not add Play Store ownership or install-source verification.

## Initial feature priorities

1. Overlay framework and menu input.
2. Read-only HUD data: FPS, coordinates, selected slot and ping where safely available.
3. Player/camera controls after thread-safe engine access is established.
4. RenderDragon modules after render-stage and graphics-backend identification.
5. World and server-specific features after their APIs are verified.
