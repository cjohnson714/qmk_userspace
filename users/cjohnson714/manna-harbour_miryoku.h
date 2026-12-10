// Copyright 2022 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#pragma once

// Super Alt-Tab: tap to open the window switcher, tap again to keep cycling.
// U_DT_*: double-tap keys (hold a layer thumb, double-tap). TAP and WOW switch the typing layer; LOCK
// keeps the held layer on after its thumb lets go (double-tap again to drop it). BASE is only the game
// thumb's double-tap now: Navigate, Window, Number and Symbol are only reached from Base anyway. Flashing uses
// the reset switch on each half, so its old double-tap key is Select all (C(KC_A)). U_EMAIL types
// SECRET_EMAIL (see secrets.example.h).
enum custom_keycodes { U_ALT_TAB = SAFE_RANGE, U_ALT_STAB, U_DT_BASE, U_DT_TAP, U_DT_WOW, U_DT_LOCK, U_EMAIL, U_GAME_FN, U_SOCD };

// The layers, bottom to top (README.md, Layers, says what each one is). Game and WoW sit below every held
// layer: a default layer numbered above Fun would hide it. WoW is Game's keys with its own SOCD keys and
// its own name on the screen, so it stores no keys of its own (keymap_key_to_keycode, in the .c).
enum miryoku_layers { U_BASE, U_TAP, U_WOW, U_NAV, U_MOUSE, U_NUM, U_SYM, U_FUN };

#define U_MACRO_VA_ARGS(macro, ...) macro(__VA_ARGS__)

#define U_NP KC_NO // key is not present
#define U_NA KC_NO // present but not available for use

#define U_RDO C(KC_Y)
#define U_PST C(KC_V)
#define U_CPY C(KC_C)
#define U_CUT C(KC_X)
#define U_UND C(KC_Z)
