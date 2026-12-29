#!/usr/bin/env python3
"""Apply small Android-only fixes to the bundled Clawz source-port project."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
menu = ROOT / "clawz-android/src/main/cpp/android/port/menu.cpp"
source = menu.read_text(encoding="utf-8")

# This adaptation accidentally closes one namespace too many in the staged file.
old = "    return result;\n}\n}\n}\n\nnamespace Menu {"
new = "    return result;\n}\n\nnamespace Menu {"
if old in source:
    source = source.replace(old, new, 1)
elif new not in source:
    raise SystemExit("Unexpected Clawz Android menu namespace layout")

# The upstream shared UI already defines Theme::FontDensity; remove the duplicate adapter.
duplicate = "void FontDensity(float d) { Ui::SetFontDensity(d); }\n"
source = source.replace(duplicate, "")
menu.write_text(source, encoding="utf-8")

entry = ROOT / "clawz-android/src/main/cpp/android/android_entry.cpp"
source = entry.read_text(encoding="utf-8")
if '#include "config.h"' not in source:
    marker = '#include "menu.h"\n'
    if marker not in source:
        raise SystemExit("Could not locate Clawz Android menu include")
    source = source.replace(marker, marker + '#include "config.h"\n', 1)
entry.write_text(source, encoding="utf-8")

print("Applied Android namespace, duplicate-theme-symbol and config-header compile fixes.")
