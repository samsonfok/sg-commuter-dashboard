#pragma once

// Selects Seeed_GFX's pre-built driver for the reTerminal E1001
// (monochrome ePaper). This is a configuration switch required by the
// library, not a driver implementation — see requirement to not
// implement/modify display drivers in this project.
#define BOARD_SCREEN_COMBO 520
