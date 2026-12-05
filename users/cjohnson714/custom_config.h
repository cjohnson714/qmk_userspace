// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#pragma once
#define MIRYOKU_CLIPBOARD_WIN
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
#define HOLD_ON_OTHER_KEY_PRESS_PER_KEY
#define FLOW_TAP_TERM 100
#define TAPPING_TERM_PER_KEY
// Getreuer: mods from home-row keys apply at once, so mod+click works without waiting
#define SPECULATIVE_HOLD
#define SPECULATIVE_HOLD_ONE_KEY
#define SPECULATIVE_HOLD_FLOW_TERM 200


#define MIRYOKU_LAYER_TAP \
KC_GRV,   KC_1,   KC_2,    KC_3,    KC_4,    KC_5,                     KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_EQL, \
KC_LALT,   KC_Q,   KC_W,    KC_E,    KC_R,    KC_T,                     KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_MINS, \
KC_LCTL,  KC_A,   KC_S,    KC_D,    KC_F,    KC_G,                     KC_H,    KC_J,    KC_K,    KC_L,    KC_QUOT, KC_SCLN, \
KC_LSFT,  KC_Z,   KC_X,    KC_C,    KC_V,    KC_B, KC_LBRC,  KC_RBRC,  KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH,  KC_BSLS, \
                        KC_LGUI, LSFT_T(KC_ESC), KC_SPC, KC_TAB, KC_ENT, KC_BSPC, KC_DEL, TD(U_TD_U_BASE)

#if defined (KEYBOARD_lily58)

#define XXX KC_NO

#define MIRYOKU_LAYERMAPPING_TAP(\
     K00, K01, K02, K03, K04, K05,                K06, K07, K08, K09, K10, K11,\
     K12, K13, K14, K15, K16, K17,                K18, K19, K20, K21, K22, K23,\
     K24, K25, K26, K27, K28, K29,                K30, K31, K32, K33, K34, K35,\
     K36, K37, K38, K39, K40, K41, K42,      K43, K44, K45, K46, K47, K48, K49,\
     K50, K51, K52, K53,                          K54, K55, K56, K57\
)\
LAYOUT(\
K00, K01, K02, K03, K04, K05,                K06, K07, K08, K09, K10, K11,\
K12, K13, K14, K15, K16, K17,                K18, K19, K20, K21, K22, K23,\
K24, K25, K26, K27, K28, K29,                K30, K31, K32, K33, K34, K35,\
K36, K37, K38, K39, K40, K41, K42,      K43, K44, K45, K46, K47, K48, K49,\
K50, K51, K52, K53,                          K54, K55, K56, K57\
)

#endif

// WoW: a second game layer with the same keys as Game (TAP). Only WoW turns on
// SOCD cleaning for ESDF, so Game stays plain for WASD games.
#define MIRYOKU_LAYER_LIST \
MIRYOKU_X(BASE,   "Base") \
MIRYOKU_X(TAP,    "Tap") \
MIRYOKU_X(BUTTON, "Button") \
MIRYOKU_X(NAV,    "Nav") \
MIRYOKU_X(MOUSE,  "Mouse") \
MIRYOKU_X(NUM,    "Num") \
MIRYOKU_X(SYM,    "Sym") \
MIRYOKU_X(FUN,    "Fun") \
MIRYOKU_X(WOW,    "WoW")

#define MIRYOKU_LAYER_WOW MIRYOKU_LAYER_TAP
#define MIRYOKU_LAYERMAPPING_WOW MIRYOKU_LAYERMAPPING_TAP

// Base: QWERTY. Esc is a plain key now (the Media layer is gone).
#define MIRYOKU_LAYER_BASE \
KC_Q,              KC_W,              KC_E,              KC_R,              KC_T,              KC_Y,              KC_U,              KC_I,              KC_O,              KC_P,              \
LGUI_T(KC_A),      LALT_T(KC_S),      LCTL_T(KC_D),      LSFT_T(KC_F),      KC_G,              KC_H,              LSFT_T(KC_J),      LCTL_T(KC_K),      LALT_T(KC_L),      LGUI_T(KC_QUOT),   \
LT(U_BUTTON,KC_Z), ALGR_T(KC_X),      KC_C,              KC_V,              KC_B,              KC_N,              KC_M,              KC_COMM,           ALGR_T(KC_DOT),    LT(U_BUTTON,KC_SLSH),\
U_NP,              U_NP,              KC_ESC,            LT(U_NAV,KC_SPC),  LT(U_MOUSE,KC_TAB),LT(U_SYM,KC_ENT),  LT(U_NUM,KC_BSPC), LT(U_FUN,KC_DEL),  U_NP,              U_NP

// Add Autocorrect key toggle on the same hand as mod activation on bottom row pinky
#define MIRYOKU_LAYER_NAV \
TD(U_TD_BOOT),     TD(U_TD_U_TAP),    U_NU,  TD(U_TD_U_BASE),   TD(U_TD_U_WOW),              U_RDO,             U_PST,             U_CPY,             U_CUT,             U_UND,             \
KC_LGUI,           KC_LALT,           KC_LCTL,           KC_LSFT,           SENTENCE_CASE_TOGGLE,              KC_LEFT,           KC_DOWN,           KC_UP,             KC_RGHT,           CW_TOGG,           \
AC_TOGG,              KC_ALGR,           TD(U_TD_U_NUM),    TD(U_TD_U_NAV),    SELWORD,              KC_HOME,           KC_PGDN,           KC_PGUP,           KC_END,            KC_INS,            \
U_NP,              U_NP,              U_NA,              U_NA,              SELWBAK,              KC_ENT,            KC_BSPC,           KC_DEL,            U_NP,              U_NP
// Window layer (hold Tab; was Mouse): Windows snap, desktops, task view, screenshots, move to other monitor, Task Manager, emoji picker.
#define MIRYOKU_LAYER_MOUSE \
TD(U_TD_BOOT),     TD(U_TD_U_TAP),    U_NU,  TD(U_TD_U_BASE),   TD(U_TD_U_WOW),    G(KC_TAB),         C(G(KC_LEFT)),     C(G(KC_RGHT)),     S(G(KC_S)),        G(KC_V),           \
KC_LGUI,           KC_LALT,           KC_LCTL,           KC_LSFT,           SENTENCE_CASE_TOGGLE, G(KC_LEFT),     G(KC_DOWN),        G(KC_UP),          G(KC_RGHT),        G(KC_D),           \
AC_TOGG,           KC_ALGR,           TD(U_TD_U_SYM),    TD(U_TD_U_MOUSE),  U_NA,              U_ALT_TAB,         U_ALT_STAB,      G(KC_L),           C(S(KC_ESC)),      U_NU,              \
U_NP,              U_NP,              U_NA,              U_NA,              U_NA,              S(G(KC_LEFT)),    S(G(KC_RGHT)),     G(KC_DOT),         U_NP,              U_NP

#define MIRYOKU_LAYER_NUM \
KC_LBRC,           KC_7,              KC_8,              KC_9,              KC_RBRC,           TD(U_TD_U_WOW),   TD(U_TD_U_BASE),   U_NU,  TD(U_TD_U_TAP),    TD(U_TD_BOOT),     \
KC_SCLN,           KC_4,              KC_5,              KC_6,              KC_EQL,            SENTENCE_CASE_TOGGLE,              KC_LSFT,           KC_LCTL,           KC_LALT,           KC_LGUI,           \
KC_GRV,            KC_1,              KC_2,              KC_3,              KC_BSLS,           U_NA,              TD(U_TD_U_NUM),    TD(U_TD_U_NAV),    KC_ALGR,           AC_TOGG,              \
U_NP,              U_NP,              KC_DOT,            KC_0,              KC_MINS,           KC_ENT,            KC_BSPC,           KC_DEL,              U_NP,              U_NP

#define MIRYOKU_LAYER_SYM \
KC_LCBR,           KC_AMPR,           KC_ASTR,           KC_LPRN,           KC_RCBR,           TD(U_TD_U_WOW),   TD(U_TD_U_BASE),   U_NU,  TD(U_TD_U_TAP),    TD(U_TD_BOOT),     \
KC_COLN,           KC_DLR,            KC_PERC,           KC_CIRC,           KC_PLUS,           SENTENCE_CASE_TOGGLE,              KC_LSFT,           KC_LCTL,           KC_LALT,           KC_LGUI,           \
KC_TILD,           KC_EXLM,           KC_AT,             KC_HASH,           KC_PIPE,           U_NA,              TD(U_TD_U_SYM),    TD(U_TD_U_MOUSE),  KC_ALGR,           AC_TOGG,              \
U_NP,              U_NP,              KC_LPRN,           KC_RPRN,           KC_UNDS,           U_NA,              U_NA,              U_NA,              U_NP,              U_NP

#define MIRYOKU_LAYER_FUN \
KC_F12,            KC_F7,             KC_F8,             KC_F9,             KC_PSCR,           TD(U_TD_U_WOW),   TD(U_TD_U_BASE),   U_NU,  TD(U_TD_U_TAP),    TD(U_TD_BOOT),     \
KC_F11,            KC_F4,             KC_F5,             KC_F6,             KC_SCRL,           SENTENCE_CASE_TOGGLE,              KC_LSFT,           KC_LCTL,           KC_LALT,           KC_LGUI,           \
KC_F10,            KC_F1,             KC_F2,             KC_F3,             KC_PAUS,           U_NA,              TD(U_TD_U_FUN),    U_NA,  KC_ALGR,           AC_TOGG,              \
U_NP,              U_NP,              KC_APP,            KC_SPC,            KC_TAB,            U_NA,              U_NA,              U_NA,              U_NP,              U_NP
