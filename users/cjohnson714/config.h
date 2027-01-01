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
// ...except on the Backspace and Delete thumbs (get_quick_tap_term in manna-harbour_miryoku.c): tap, then hold
// within this many ms, and the key repeats instead of opening its layer.
#define QUICK_TAP_TERM_PER_KEY
#define BSPC_REPEAT_TERM 150

// Space savers for the Pro Micro's 28 KB: features this keymap doesn't use.
#undef LOCKING_SUPPORT_ENABLE      // no mechanically locking Caps Lock switches
#undef LOCKING_RESYNC_ENABLE
#ifdef __AVR__
#define NO_ACTION_ONESHOT          // no one-shot keys in this layout; Sentence Case is patched not to need them
#endif
// Caps Word keeps QMK's default: it ends on space or punctuation, or after 5 s without a key.
// Sentence Case forgets the sentence after this many ms without a key (its own default is 5000). The keyboard can't see
// the mouse, so after ". " and a click elsewhere, the next letter would otherwise get a capital.
#define SENTENCE_CASE_TIMEOUT 2000

#ifndef __AVR__
// RP2040: every held key reaches the computer (NKRO, rules.mk), not just six. QMK falls back to six
// on its own where a BIOS asks for that.
#define NKRO_DEFAULT_ON true
#endif
