// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#pragma once

// The USB cable goes into the right half (the left half's port is worn).
// Flash both halves with this: the right half leads, the left one follows.
#define MASTER_RIGHT

// The screens' bus, above the SSD1306's rated 400 kHz so a full frame takes about 5 ms (RP2040) or 7 ms
// (Pro Micro) instead of 13, for smoother moves (keymap.c). Short wires and the modules' own pull-ups
// usually manage it; if a screen shows garbage or freezes, delete these lines to go back to 400 kHz.
#ifdef __AVR__
#define F_SCL 800000UL
#else
#define I2C1_CLOCK_SPEED 1000000
#endif

#ifndef __AVR__
// RP2040: double-tap a half's reset switch to flash it (it shows up as a drive, RPI-RP2: drop the .uf2
// on it). One press only restarts it. Without this, flashing needs the BOOT button on the controller.
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 500U  // ms between the two presses (QMK's 200 is tight)
#endif

// The left screen shows status; the right half sends it in one small message (keymap.c).
#define SPLIT_TRANSACTION_IDS_USER USER_SYNC_TOGGLES

// Screens: brightness and sleep are handled in keymap.c, which draws its own type (oled_art.h).
#define OLED_BRIGHTNESS 0
#define OLED_TIMEOUT 0
#ifdef __AVR__
#define OLED_UPDATE_PROCESS_LIMIT 2  // two blocks of the screen at a time: a frame takes longer to draw than it did
#endif
#define OLED_UPDATE_INTERVAL 0  // keymap.c paces its own frames (FRAME_MS); QMK's split default, 50 ms,
                                // held the screens to 20 fps and stretched every animation by 5/3
#undef OLED_FONT_H
#define OLED_FONT_H "soft_font.c"
#define OLED_FONT_START 0   // the driver gets a one-glyph stub font, see soft_font.c
#define OLED_FONT_END 0

// Debounce time in ms (QMK's default is 5); see rules.mk. Still getting doubles? Try 15.
// If releases ever feel late (fast double-taps of one key merge), try 8.
#define DEBOUNCE 10

#define XXX KC_NO

#define LAYOUT_miryoku(\
     K00, K01, K02, K03, K04,                K05, K06, K07, K08, K09,\
     K10, K11, K12, K13, K14,                K15, K16, K17, K18, K19,\
     K20, K21, K22, K23, K24,                K25, K26, K27, K28, K29,\
     N30, N31, K32, K33, K34,                K35, K36, K37, N38, N39\
)\
LAYOUT(\
XXX, XXX, XXX, XXX, XXX, XXX,                XXX, XXX, XXX, XXX, XXX, XXX,\
XXX, K00, K01, K02, K03, K04,                K05, K06, K07, K08, K09, XXX,\
XXX, K10, K11, K12, K13, K14,                K15, K16, K17, K18, K19, XXX,\
XXX, K20, K21, K22, K23, K24, XXX,      XXX, K25, K26, K27, K28, K29, XXX,\
               XXX, K32, K33, K34,      K35, K36, K37, XXX\
)
#define LAYER_STATE_8BIT  // 8 layer numbers exactly (Base..Fun); a ninth needs this removed
