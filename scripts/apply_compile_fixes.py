#!/usr/bin/env python3
"""Apply deterministic Android-only compatibility edits to Clawz 2.2.2."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
menu = ROOT / "clawz-android/src/main/cpp/android/port/menu.cpp"
source = menu.read_text(encoding="utf-8")

# The archive's correct boundary is: close ActionCard, then close Theme.
# Normalize a prior over-closed variant back to that exact two-brace ending.
too_many = "    return result;\n}\n}\n}\n\nnamespace Menu {"
correct = "    return result;\n}\n}\n\nnamespace Menu {"
if too_many in source:
    source = source.replace(too_many, correct, 1)
elif correct not in source:
    raise SystemExit("Unexpected Clawz Android menu namespace layout")

# Keep the Android bridge adapter; remove the duplicate canonical definition
# from upstream draw.cpp instead, leaving its shared SetFontDensity helper.
declaration = "void FontDensity(float d);\n"
definition = "void FontDensity(float d) { Ui::SetFontDensity(d); }\n"
if declaration in source:
    source = source.replace(declaration, definition, 1)
elif definition not in source:
    raise SystemExit("Clawz Theme::FontDensity adapter not found")
menu.write_text(source, encoding="utf-8")

entry = ROOT / "clawz-android/src/main/cpp/android/android_entry.cpp"
source = entry.read_text(encoding="utf-8")
if '#include "config.h"' not in source:
    marker = '#include "menu.h"\n'
    if marker not in source:
        raise SystemExit("Could not locate Clawz Android menu include")
    source = source.replace(marker, marker + '#include "config.h"\n', 1)
entry.write_text(source, encoding="utf-8")

draw = ROOT / "upstream/clawz/shared/src/ui/draw.cpp"
source = draw.read_text(encoding="utf-8")
duplicate = "void Theme::FontDensity(float d) { Ui::SetFontDensity(d); }\n"
if duplicate in source:
    source = source.replace(duplicate, "", 1)
elif "void Theme::FontDensity(float d)" in source:
    raise SystemExit("Unexpected upstream FontDensity implementation; refusing a fuzzy edit")
draw.write_text(source, encoding="utf-8")

print("Applied Android Clawz namespace/config fixes and removed duplicate upstream FontDensity definition.")
