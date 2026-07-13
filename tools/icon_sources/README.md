Source icons for the NEXT BUS / MRT / LRT header glyphs and the MRT
advisory banner.

- `bus.svg` — Phosphor Icons "Bus", fill weight
- `train.svg` — Phosphor Icons "Train", fill weight
- `warning.svg` — Phosphor Icons "Warning", fill weight (MRT advisory
  banner icon; rendered smaller than bus/train - 14px, the smallest size
  at which the exclamation mark stays legible, see tools/gen_icons.py)

Origin: https://github.com/phosphor-icons/core (MIT License), fetched
unmodified from `assets/fill/bus-fill.svg`, `assets/fill/train-fill.svg`,
and `assets/fill/warning-fill.svg`.

Regenerate `renderer/assets/icons/*.png` and `firmware/include/icon_bitmaps.h`
from these sources with:

    python3 tools/gen_icons.py

Requires macOS (uses `qlmanage` to rasterize SVG - there is no portable
system-level SVG rasterizer available in this project's toolchain).
