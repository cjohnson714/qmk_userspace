// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#pragma once
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
#define FLOW_TAP_TERM 100
#define TAPPING_TERM_PER_KEY
// Getreuer: mods from home-row keys apply at once, so mod+click works without waiting
#define SPECULATIVE_HOLD
#define SPECULATIVE_HOLD_ONE_KEY
#define SPECULATIVE_HOLD_FLOW_TERM 200

// Game (TAP), and WoW, which reads the same keys. The outer left thumb sends Insert, which games can bind;
// Windows stays on Fun (right pinky home).
#define MIRYOKU_LAYER_TAP \
KC_GRV,   KC_1,   KC_2,    KC_3,    KC_4,    KC_5,                     KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_EQL, \
KC_LALT,   KC_Q,   KC_W,    KC_E,    KC_R,    KC_T,                     KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_MINS, \
KC_LCTL,  KC_A,   KC_S,    KC_D,    KC_F,    KC_G,                     KC_H,    KC_J,    KC_K,    KC_L,    KC_QUOT, KC_SCLN, \
KC_LSFT,  KC_Z,   KC_X,    KC_C,    KC_V,    KC_B, KC_LBRC,  KC_RBRC,  KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH,  KC_BSLS, \
                        KC_INS,  KC_ESC, KC_SPC, KC_TAB, KC_ENT, KC_BSPC, KC_DEL, U_GAME_FN

// Base: QWERTY with home-row mods.
#define MIRYOKU_LAYER_BASE \
KC_Q,              KC_W,              KC_E,              KC_R,              KC_T,              KC_Y,              KC_U,              KC_I,              KC_O,              KC_P,              \
LGUI_T(KC_A),      LALT_T(KC_S),      LCTL_T(KC_D),      LSFT_T(KC_F),      KC_G,              KC_H,              LSFT_T(KC_J),      LCTL_T(KC_K),      LALT_T(KC_L),      LGUI_T(KC_QUOT),   \
KC_Z, ALGR_T(KC_X),      KC_C,              KC_V,              KC_B,              KC_N,              KC_M,              KC_COMM,           ALGR_T(KC_DOT),    KC_SLSH,\
U_NP,              U_NP,              KC_ESC,            LT(U_NAV,KC_SPC),  LT(U_MOUSE,KC_TAB),LT(U_SYM,KC_ENT),  LT(U_NUM,KC_BSPC), LT(U_FUN,KC_DEL),  U_NP,              U_NP

// Held layers. The inner index beside Shift is U_DT_LOCK; Autocorrect and Sentence Case toggles sit on the
// hand you are not using.
#define MIRYOKU_LAYER_NAV \
C(KC_A), SELWBAK, SELWORD, SELLINE, U_DT_TAP, U_RDO, U_PST, U_CPY, U_CUT, U_UND, \
KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, U_DT_LOCK, KC_LEFT, KC_DOWN, KC_UP, KC_RGHT, CW_TOGG, \
KC_ALGR, AC_TOGG, SENTENCE_CASE_TOGGLE, U_NA, U_DT_WOW, KC_HOME, KC_PGDN, KC_PGUP, KC_END, KC_INS, \
U_NP, U_NP, U_NA, U_NA, U_NA, KC_ENT, KC_BSPC, KC_DEL, U_NP, U_NP
// Window layer (hold Tab; was Mouse): Windows snap, desktops, task view, screenshots, move to other monitor,
// Task Manager, emoji picker, and your email under the right pinky (from secrets.h).
#define MIRYOKU_LAYER_MOUSE \
C(KC_A), SELWBAK, SELWORD, SELLINE, U_DT_TAP, G(KC_TAB), C(G(KC_LEFT)), C(G(KC_RGHT)), S(G(KC_S)), G(KC_V), \
KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, U_DT_LOCK, G(KC_LEFT), G(KC_DOWN), G(KC_UP), G(KC_RGHT), G(KC_D), \
KC_ALGR, AC_TOGG, SENTENCE_CASE_TOGGLE, U_NA, U_DT_WOW, U_ALT_TAB, U_ALT_STAB, G(KC_L), C(S(KC_ESC)), U_EMAIL, \
U_NP, U_NP, U_NA, U_NA, U_NA, S(G(KC_LEFT)), S(G(KC_RGHT)), G(KC_DOT), U_NP, U_NP

#define MIRYOKU_LAYER_NUM \
KC_LBRC, KC_7, KC_8, KC_9, KC_RBRC, U_DT_TAP, SELLINE, SELWORD, SELWBAK, C(KC_A), \
KC_SCLN, KC_4, KC_5, KC_6, KC_EQL, U_DT_LOCK, KC_LSFT, KC_LCTL, KC_LALT, KC_LGUI, \
KC_GRV, KC_1, KC_2, KC_3, KC_BSLS, U_DT_WOW, U_NA, SENTENCE_CASE_TOGGLE, AC_TOGG, KC_ALGR, \
U_NP, U_NP, KC_DOT, KC_0, KC_MINS, U_NA, U_NA, U_NA, U_NP, U_NP

#define MIRYOKU_LAYER_SYM \
KC_LCBR, KC_AMPR, KC_ASTR, KC_LPRN, KC_RCBR, U_DT_TAP, SELLINE, SELWORD, SELWBAK, C(KC_A), \
KC_COLN, KC_DLR, KC_PERC, KC_CIRC, KC_PLUS, U_DT_LOCK, KC_LSFT, KC_LCTL, KC_LALT, KC_LGUI, \
KC_TILD, KC_EXLM, KC_AT, KC_HASH, KC_PIPE, U_DT_WOW, U_NA, SENTENCE_CASE_TOGGLE, AC_TOGG, KC_ALGR, \
U_NP, U_NP, KC_LPRN, KC_RPRN, KC_UNDS, U_NA, U_NA, U_NA, U_NP, U_NP

#define MIRYOKU_LAYER_FUN \
KC_F12, KC_F7, KC_F8, KC_F9, KC_PSCR, U_DT_TAP, SELLINE, SELWORD, SELWBAK, C(KC_A), \
KC_F11, KC_F4, KC_F5, KC_F6, KC_SCRL, U_DT_LOCK, KC_LSFT, KC_LCTL, KC_LALT, KC_LGUI, \
KC_F10, KC_F1, KC_F2, KC_F3, KC_PAUS, U_DT_WOW, U_SOCD, SENTENCE_CASE_TOGGLE, AC_TOGG, KC_ALGR, \
U_NP, U_NP, KC_APP, KC_SPC, KC_TAB, U_NA, U_NA, U_NA, U_NP, U_NP
