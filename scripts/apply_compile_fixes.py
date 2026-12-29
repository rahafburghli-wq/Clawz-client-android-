#!/usr/bin/env python3
"""Apply small Android-only fixes to the bundled Clawz source-port project."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
menu = ROOT / "clawz-android/src/main/cpp/android/port/menu.cpp"
source = menu.read_text(encoding="utf-8")

# Keep the Android adapter's local helper namespace, the ActionCard function,
# and the outer Clawz Theme namespace separately balanced.
old = "    return result;\n}\n}\n\nnamespace Menu {"
new = "    return result;\n}\n}\n}\n\nnamespace Menu {"
if old in source:
    source = source.replace(old, new, 1)
elif new not in source:
    raise SystemExit("Unexpected Clawz Android menu namespace layout")

# Theme::FontDensity already has its canonical implementation in shared/src/ui/draw.cpp.
source = source.replace(
    "void FontDensity(float d) { Ui::SetFontDensity(d); }\n",
    "void FontDensity(float d);\n",
)
menu.write_text(source, encoding="utf-8")

entry = ROOT / "clawz-android/src/main/cpp/android/android_entry.cpp"
source = entry.read_text(encoding="utf-8")
if '#include "config.h"' not in source:
    marker = '#include "menu.h"\n'
    if marker not in source:
        raise SystemExit("Could not locate Clawz Android menu include")
    source = source.replace(marker, marker + '#include "config.h"\n', 1)
entry.write_text(source, encoding="utf-8")

print("Applied Android namespace and duplicate-theme-symbol fixes.")
