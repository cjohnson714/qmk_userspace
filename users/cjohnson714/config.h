// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#pragma once

#include "custom_config.h"

// How long a hold takes (QMK's default is 200 ms).
#undef TAPPING_TERM
#define TAPPING_TERM 240

// Enable rapid switch from tap to hold, disables double tap hold auto-repeat.
#define QUICK_TAP_TERM 0

// Space savers for the Pro Micro's 28 KB: features this keymap doesn't use.
#undef LOCKING_SUPPORT_ENABLE      // no mechanically locking Caps Lock switches
#undef LOCKING_RESYNC_ENABLE
#ifdef __AVR__
#define CAPS_WORD_IDLE_TIMEOUT 0    // Pro Micro: Caps Word ends on space or punctuation only (saves 62 bytes);
#endif                              // the RP2040 keeps QMK's default and also ends it after 5 s idle

#ifndef __AVR__
// RP2040: every held key reaches the computer (NKRO, rules.mk), not just six. QMK falls back to six
// on its own where a BIOS asks for that.
#define NKRO_DEFAULT_ON true
#endif
