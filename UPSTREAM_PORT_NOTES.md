# Upstream source inspection notes

- Upstream source: Clawz Client 2.2.2 archive supplied in this conversation; upstream repository identified in its source metadata as Kaenzy/Clawz-Client.
- Archive license: MIT No Attribution (preserved in `LICENSE`).
- Android implementation target: a separate ARM64 native library; the Windows project is not compiled into the Android target.
- `gdk/Dll/src/core/platform.cpp` is Win32-specific (HWND, WNDPROC, ShowCursor, ClipCursor and user32 hooks).
- The GDK graphics integration uses Windows graphics APIs/Direct3D 12, not Android renderer entry points.
- `1.26.70` and `1.26.71` directories contain Windows version facts/signatures, not Android ARM64 offsets.
- `gdk/FEATURES.md` says 47 modules in its prose, while its table has 51 entries. The native registries instantiate 51, including Anti-AFK under Misc. The Android feature catalogue mirrors that set.
- `shared/deps/imgui` and `shared/deps/minhook` are submodules and were not included as source in the supplied ZIP.
- The Android menu is an independent Android View implementation; it does not reuse the original Win32/ImGui menu implementation.
