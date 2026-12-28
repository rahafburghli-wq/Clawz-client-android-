# Android porting status

## Stage 0 — native host foundation (complete)

- [x] Separate Android ARM64 module; Windows project remains unchanged.
- [x] JNI initialization/shutdown bridge.
- [x] Android private-storage configuration under the host application's files directory.
- [x] Bounded touch/key event queue.
- [x] Read-only `libminecraftpe.so` loaded-image detection via `dl_iterate_phdr`.
- [x] Native catalog with all 51 entries instantiated by the upstream GDK registry.
- [x] Portable core CMake smoke tests.
- [x] Android NDK AAR build verified by GitHub Actions.

## Stage 1 — mobile menu shell (implemented; host integration pending)

- [x] Touch-accessible floating Clawz button and dark mobile menu overlay.
- [x] Six category tabs, module search, module list and per-module Android port notes.
- [x] F9 menu toggle for a physical keyboard.
- [x] Every gameplay entry is explicitly marked `ENGINE PENDING`; no feature toggle is enabled.
- [ ] Add the AAR to the Ice/Xelo host build and attach it to the actual Minecraft Activity.
- [ ] Verify the overlay's Z-order above GameActivity's native Bedrock surface on-device.

## Stage 2 — verified Android Bedrock adapters (not started)

- [ ] Identify exact Android Bedrock version and engine build IDs.
- [ ] Inspect ARM64 symbols/ABI and renderer lifecycle from lawful source/debug interfaces.
- [ ] Implement safe, read-only game-state adapters first (player position, selected slot, timing).
- [ ] Verify lifecycle, thread affinity, device compatibility and rollback before enabling any hook.
- [ ] Port features individually with regression tests on multiple Android GPUs/devices.

## Porting rules

- Do not reuse Windows x64 addresses, offsets, signatures, calling conventions, Direct3D hooks or Win32 input/cursor code on Android.
- Do not install an engine hook until its target, ABI, thread, lifecycle and rollback behavior are verified for the exact Android Bedrock build.
- Keep each gameplay/render feature unavailable until its Android implementation has a test and is connected to a verified engine adapter.
- Keep Minecraft authentication/licensing behavior unchanged; do not add Play Store ownership or install-source verification.
- Do not claim the 51 catalog entries work merely because they appear in the menu.
