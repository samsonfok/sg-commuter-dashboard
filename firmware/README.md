# Firmware — SG Commuter Dashboard

Embedded firmware for the [Seeed Studio reTerminal E1001](https://www.seeedstudio.com/reTerminal-E1001-p-6534.html), the monochrome ePaper device this dashboard targets.

> **Status:** Project scaffold only. No display init or application logic is implemented yet.

## Hardware Target

- Seeed Studio reTerminal E1001 (monochrome ePaper)
- ESP32-S3 (built on the XIAO ESP32S3 Sense module)
- Arduino framework, built via PlatformIO

## Toolchain

- [PlatformIO](https://platformio.org/) (CLI or the VS Code extension)

```bash
# Build
pio run -d firmware

# Flash to the connected device
pio run -d firmware -t upload

# Serial monitor
pio device monitor -b 115200
```

## Display Library

This project uses Seeed's official **[Seeed_GFX](https://github.com/Seeed-Studio/Seeed_GFX)** library (a fork of TFT_eSPI with first-class support for Seeed's ePaper hardware) to drive the E1001's display. It is declared as a `lib_deps` entry in `platformio.ini` and fetched automatically by PlatformIO — no manual install needed.

`include/driver.h` sets `BOARD_SCREEN_COMBO 520`, the compile-time switch Seeed_GFX uses to select its pre-built E1001 driver. **This project does not implement or modify any display driver code** — all low-level display control is owned by Seeed_GFX.

## Project Structure

```
firmware/
├── include/
│   └── driver.h     # BOARD_SCREEN_COMBO selector required by Seeed_GFX
├── src/
│   └── main.cpp      # Entry point (setup/loop) — no app logic yet
├── lib/               # Private/local project libraries (none yet)
├── test/              # PlatformIO on-device tests (none yet)
└── platformio.ini      # Build config: board, framework, library pins
```

## References

- [reTerminal E Series Arduino Cookbook](https://wiki.seeedstudio.com/reterminal_e10xx_with_arduino/)
- [reTerminal E1001 — PlatformIO setup](https://wiki.seeedstudio.com/epaper_work_with_platformio/)
- [Seeed_GFX](https://github.com/Seeed-Studio/Seeed_GFX)

## License

MIT — see [LICENSE](../LICENSE).
