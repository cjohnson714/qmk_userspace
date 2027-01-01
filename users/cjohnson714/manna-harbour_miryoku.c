// Copyright 2022 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#include QMK_KEYBOARD_H

#include "manna-harbour_miryoku.h"
#include "keymap_introspection.h"

#ifdef __AVR__
// The same layers in about half the bytes, by never storing what can be worked out:
//  - Game (WoW reads it too) is the one full-board table, and its keys are all plain, so a byte each. The
//    only one that isn't, U_GAME_FN, goes in as KC_TRNS.
//  - The hand that holds the layer key has the same keys on all five held layers, mirrored, so it is stored once.
//  - Sym is Num with Shift held, apart from its outer thumb.
// The checks below stop the build if a keymap edit ever makes one of these untrue.
// Each table is one hand, outer column first, row by row; HOLE is the outer thumb switch, which types nothing.
#define HOLE KC_NO
#define LEFT(K00, K01, K02, K03, K04, K05, K06, K07, K08, K09, K10, K11, K12, K13, K14, K15, K16, K17, K18, K19, K20, K21, K22, K23, K24, K25, K26, K27, K28, K29, N30, N31, K32, K33, K34, K35, K36, K37, N38, N39) \
    K00, K01, K02, K03, K04, K10, K11, K12, K13, K14, K20, K21, K22, K23, K24, HOLE, K32, K33, K34
#define RIGHT(K00, K01, K02, K03, K04, K05, K06, K07, K08, K09, K10, K11, K12, K13, K14, K15, K16, K17, K18, K19, K20, K21, K22, K23, K24, K25, K26, K27, K28, K29, N30, N31, K32, K33, K34, K35, K36, K37, N38, N39) \
    K09, K08, K07, K06, K05, K19, K18, K17, K16, K15, K29, K28, K27, K26, K25, HOLE, K37, K36, K35
#define HAND(side, ...) side(__VA_ARGS__)
enum { HAND_KEYS = 19, SOCD_AT = 13 };  // U_SOCD is the one key only Fun has on the holding hand

#define GAME_KEY(k) ((uint16_t)(k) == U_GAME_FN ? KC_TRNS : (k))
#define GAME_ROWS(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q, r, s, t, u, v, w, x, y, z, A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z, aa, bb, cc, dd, ee, ff) \
    LAYOUT(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q, r, s, t, u, v, w, x, y, z, A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z, aa, bb, cc, dd, ee, GAME_KEY(ff))
static const uint8_t PROGMEM game[MATRIX_ROWS][MATRIX_COLS] = U_MACRO_VA_ARGS(GAME_ROWS, MIRYOKU_LAYER_TAP);
static const uint16_t PROGMEM wide[][HAND_KEYS] = {
    {HAND(LEFT, MIRYOKU_LAYER_BASE)}, {HAND(RIGHT, MIRYOKU_LAYER_BASE)},
    {HAND(RIGHT, MIRYOKU_LAYER_NAV)}, {HAND(RIGHT, MIRYOKU_LAYER_MOUSE)},
    {HAND(LEFT, MIRYOKU_LAYER_NAV)},  // the holding hand, for all five
};
static const uint8_t PROGMEM slim[][HAND_KEYS] = {{HAND(LEFT, MIRYOKU_LAYER_NUM)}, {HAND(LEFT, MIRYOKU_LAYER_FUN)}};
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {{{0}}};  // QMK wants one; nothing reads it

#define PAIRS19(ok, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11, b12, b13, b14, b15, b16, b17, b18) \
    (ok(a0, b0) && ok(a1, b1) && ok(a2, b2) && ok(a3, b3) && ok(a4, b4) && ok(a5, b5) && ok(a6, b6) && ok(a7, b7) && ok(a8, b8) && ok(a9, b9) && \
     ok(a10, b10) && ok(a11, b11) && ok(a12, b12) && ok(a13, b13) && ok(a14, b14) && ok(a15, b15) && ok(a16, b16) && ok(a17, b17) && ok(a18, b18))
#define SAME(a, b) ((uint16_t)(a) == (uint16_t)(b))
#define SAME_BUT_SOCD(a, b) (SAME(a, b) || SAME(b, U_SOCD))
#define NUMBER_13(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, ...) a13
#define SHIFTED(s, n) ((s) == ((n) == KC_DOT ? S(KC_9) : (n) ? S(n) : KC_NO))
#define HOLDS(how, side, ...) _Static_assert(U_MACRO_VA_ARGS(PAIRS19, how, HAND(LEFT, MIRYOKU_LAYER_NAV), HAND(side, __VA_ARGS__)), "Pro Micro: the hand holding a layer must have the same keys on all of them, see `wide` in manna-harbour_miryoku.c")
HOLDS(SAME, LEFT, MIRYOKU_LAYER_MOUSE);
HOLDS(SAME, RIGHT, MIRYOKU_LAYER_NUM);
HOLDS(SAME, RIGHT, MIRYOKU_LAYER_SYM);
HOLDS(SAME_BUT_SOCD, RIGHT, MIRYOKU_LAYER_FUN);
_Static_assert(SAME(U_MACRO_VA_ARGS(NUMBER_13, HAND(RIGHT, MIRYOKU_LAYER_FUN)), U_SOCD), "Pro Micro: U_SOCD has moved, see SOCD_AT");
_Static_assert(U_MACRO_VA_ARGS(PAIRS19, SHIFTED, HAND(LEFT, MIRYOKU_LAYER_SYM), HAND(LEFT, MIRYOKU_LAYER_NUM)), "Pro Micro: Sym must be Num with Shift held, see keymap_key_to_keycode");

uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key) {
    uint8_t row = key.row, i;
    if (layer == U_TAP || layer == U_WOW) {
        i = pgm_read_byte(&game[row][key.col]);
        return i == KC_TRNS ? U_GAME_FN : i;
    }
    bool right = false;
    if (row >= MATRIX_ROWS / 2) row -= MATRIX_ROWS / 2, right = true;
    i = row * 5 + key.col - 6;
    if (!key.col || i >= HAND_KEYS) return KC_NO;  // the outer keys
    uint8_t hand = right;
    if (layer != U_BASE) {
        if (layer > U_MOUSE) right = !right;  // Nav and Window type with the right hand, the others with the left
        if (!right) {
            if (i == SOCD_AT && layer == U_FUN) return U_SOCD;
            hand = 4;
        } else if (layer > U_MOUSE) {
            i = pgm_read_byte(&slim[layer == U_FUN][i]);
            if (layer != U_SYM || !i) return i;
            return S(i == KC_DOT ? KC_9 : i);
        } else {
            hand = layer - 1;
        }
    }
    return pgm_read_word(&wide[hand][i]);
}
#else
// Game is the one full-board table, and WoW reads it too. The six 36-key layers keep only their 36 keys
// (keys36, Base first, then Nav to Fun), and U_POS says which of the 36 each switch is: 0 for the outer keys
// they leave empty (LAYOUT_miryoku, the keymap's config.h). That saves 164 bytes of flash.
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    U_MACRO_VA_ARGS(LAYOUT, MIRYOKU_LAYER_TAP),
};
#define MIRYOKU36(K00, K01, K02, K03, K04, K05, K06, K07, K08, K09, K10, K11, K12, K13, K14, K15, K16, K17, K18, K19, K20, K21, K22, K23, K24, K25, K26, K27, K28, K29, N30, N31, K32, K33, K34, K35, K36, K37, N38, N39) \
    {K00, K01, K02, K03, K04, K05, K06, K07, K08, K09, K10, K11, K12, K13, K14, K15, K16, K17, K18, K19, K20, K21, K22, K23, K24, K25, K26, K27, K28, K29, K32, K33, K34, K35, K36, K37}
static const uint16_t PROGMEM keys36[][36] = {
    U_MACRO_VA_ARGS(MIRYOKU36, MIRYOKU_LAYER_BASE),
    U_MACRO_VA_ARGS(MIRYOKU36, MIRYOKU_LAYER_NAV),
    U_MACRO_VA_ARGS(MIRYOKU36, MIRYOKU_LAYER_MOUSE),
    U_MACRO_VA_ARGS(MIRYOKU36, MIRYOKU_LAYER_NUM),
    U_MACRO_VA_ARGS(MIRYOKU36, MIRYOKU_LAYER_SYM),
    U_MACRO_VA_ARGS(MIRYOKU36, MIRYOKU_LAYER_FUN),
};
static const uint8_t PROGMEM U_POS[MATRIX_ROWS][MATRIX_COLS] = LAYOUT_miryoku(
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
    21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 0, 0, 31, 32, 33, 34, 35, 36, 0, 0);
uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key) {
    if (layer == U_TAP || layer == U_WOW) return keycode_at_keymap_location(0, key.row, key.col);
    const uint8_t i = pgm_read_byte(&U_POS[key.row][key.col]);
    if (!i || layer > U_FUN) return KC_NO;
    return pgm_read_word(&keys36[layer ? layer - 2 : 0][i - 1]);
}
#endif

static bool alt_tab_held = false;
static uint16_t alt_tab_timer;

void keymap_on_press(void);  // in keymap.c: counts presses for the typing speed
// Double-tap keys: the same key twice within this many ms. They replace Miryoku's tap dances,
// which cost about 1 KB more for the same thing.
#define DOUBLE_TAP_MS 300

// SOCD: the later of two opposing keys wins. Game cleans WASD, WoW cleans ESDF; U_SOCD (on Fun)
// turns it off and on for both. Typing layers never clean.
socd_cleaner_t socd_opposing_pairs[] = {
    {{KC_W, KC_S}, SOCD_CLEANER_LAST},
    {{KC_A, KC_D}, SOCD_CLEANER_LAST},
};

bool socd_pref = true;  // shown on the screens
static bool in_game = false, ac_was, sc_was;

// Entering a game turns autocorrect and Sentence Case off: there letters are abilities, and a correction
// would send Backspace and letters you didn't press. Both can still be toggled on for chat; leaving
// restores what you had.
layer_state_t default_layer_state_set_user(layer_state_t state) {
    const bool wow = IS_LAYER_ON_STATE(state, U_WOW), game = wow || IS_LAYER_ON_STATE(state, U_TAP);
    static const uint8_t PAIRS[2][4] = {{KC_W, KC_S, KC_A, KC_D}, {KC_E, KC_D, KC_S, KC_F}};
    // The cleaner only tracks held keys while it is on, so forget them on every change: a movement key let
    // go in between would otherwise get pressed again when its opposite is let go (a phantom strafe).
    for (uint8_t i = 0; i < 4; i++) socd_opposing_pairs[i >> 1].keys[i & 1] = PAIRS[wow][i], socd_opposing_pairs[i >> 1].held[i & 1] = false;
    if (game && !in_game) {
        ac_was = autocorrect_is_enabled(), sc_was = is_sentence_case_on();
        keymap_config.autocorrect_enable = false, sentence_case_off();  // RAM only: your saved setting stays
    } else if (!game && in_game) {
        keymap_config.autocorrect_enable = ac_was;
        if (sc_was) sentence_case_on(); else sentence_case_off();
    }
    in_game = game;
    socd_cleaner_enabled = game && socd_pref;
    return state;
}

uint8_t locked_layer;  // the held layer a double tap of the inner index keeps on, 0 = none (on the screens)
layer_state_t layer_state_set_user(layer_state_t state) { return locked_layer ? state | (layer_state_t)1 << locked_layer : state; }

// Autocorrect retypes in lowercase, so a fix to the first letter ("Yhe" -> "the") would lose the capital that
// Sentence Case or Shift gave it. Bit n of cap_history: was the key n presses back a capital?
// Only letters count, so the shifted quote or bracket before a sentence doesn't hide its capital.
#ifdef __AVR__
static uint16_t cap_history;  // room for a 14-letter typo, which pack_autocorrect.py checks
#else
static uint32_t cap_history;
#endif

#ifdef __AVR__
// For tiny_autocorrect.c: was the key `back` presses ago a word's first letter in capitals?
bool capital_at(uint8_t back) { return (cap_history >> back & 3) == 1; }
#else
bool apply_autocorrect(uint8_t backspaces, const char *str, char *typo, char *correct) {
    const char first = pgm_read_byte(str);
    // only a word's first letter: shifted, and the key before it not
    if ((cap_history >> backspaces & 3) != 1 || first < 'a' || first > 'z') return true;
    while (backspaces--) tap_code(KC_BSPC);
    tap_code16(S(KC_A + first - 'a'));
    send_string_P(str + 1);
    return false;
}
#endif

static uint8_t held_layers;  // bit n: the thumb for layer n is down

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) keymap_on_press();
    uint16_t typed = keycode;
    if (IS_QK_LAYER_TAP(keycode) || IS_QK_MOD_TAP(keycode)) {
        typed = record->tap.count ? (uint8_t)keycode : KC_NO;  // a held mod or layer types nothing
        if (IS_QK_LAYER_TAP(keycode) && !record->tap.count) {
            const uint8_t bit = 1 << QK_LAYER_TAP_GET_LAYER(keycode);
            held_layers ^= bit;
        }
    }
    if (record->event.pressed) {
        if (typed == KC_BSPC) cap_history >>= 1;
        else if (typed) cap_history = cap_history << 1 | (typed >= KC_A && typed <= KC_Z && (get_mods() | get_weak_mods()) & MOD_MASK_SHIFT);
    }
    static uint16_t dt_key, dt_at;
    if (keycode == U_GAME_FN) {  // game thumb: hold for Fun, double-tap for Qwerty
        if (!record->event.pressed) { held_layers &= ~(1 << U_FUN); layer_off(U_FUN); return false; }
        held_layers |= 1 << U_FUN;
        layer_on(U_FUN);
        keycode = U_DT_BASE;
    }
    if (keycode >= U_DT_BASE && keycode <= U_DT_LOCK) {
        if (!record->event.pressed) return false;
        if (keycode != dt_key || timer_elapsed(dt_at) > DOUBLE_TAP_MS) { dt_key = keycode, dt_at = timer_read(); return false; }
        dt_key = 0;
        if (keycode == U_DT_LOCK) {  // keep the held layer on after its thumb lets go; again to let it go
            const uint8_t l = locked_layer;
            locked_layer = l ? 0 : get_highest_layer(layer_state);
            if (l && !(held_layers & 1 << l)) layer_off(l);  // a held thumb keeps its layer until let go
            return false;
        }
        if (locked_layer) { const uint8_t l = locked_layer; locked_layer = 0; layer_off(l); }  // as game_focus.c does
        default_layer_set((layer_state_t)1 << (keycode == U_DT_BASE ? U_BASE : keycode == U_DT_TAP ? U_TAP : U_WOW));
        return false;
    }
    if (record->event.pressed) dt_key = 0;  // anything in between breaks a double tap
    if (keycode == KC_LALT && record->event.pressed) alt_tab_held = false;  // now it is your Alt
    if (keycode == U_SOCD) {
        if (record->event.pressed) socd_pref = !socd_pref, default_layer_state_set_user(default_layer_state);
        return false;
    }
    if (keycode == AC_TOGG && in_game) {  // in a game, for chat only: QMK's own toggle would also save it as your setting
        if (record->event.pressed) keymap_config.autocorrect_enable ^= 1;
        return false;
    }
    if ((keycode == U_ALT_TAB || keycode == U_ALT_STAB) && record->event.pressed) {
        // an Alt you are holding yourself stays yours: it is never taken over, so never released for you
        if (!alt_tab_held && !(get_mods() & MOD_BIT(KC_LALT))) { alt_tab_held = true; register_code(KC_LALT); }
        alt_tab_timer = timer_read();
        tap_code16(keycode == U_ALT_TAB ? KC_TAB : S(KC_TAB));
        return false;
    }
    // Shift + Caps Word = Caps Lock, by hand: a key override costs several hundred bytes for this one rule.
    if (keycode == CW_TOGG && record->event.pressed && (get_mods() & MOD_MASK_SHIFT)) {
        const uint8_t mods = get_mods();
        del_mods(MOD_MASK_SHIFT);
        tap_code(KC_CAPS);
        set_mods(mods);
        return false;
    }
    return true;
}

// Alt-Tab lets go of Alt a second after the last tap, or as soon as you leave its layer, so typing
// right after never goes out with Alt held.
void matrix_scan_user(void) {
    if (alt_tab_held && (!IS_LAYER_ON(U_MOUSE) || timer_elapsed(alt_tab_timer) > 1000)) {
        unregister_code(KC_LALT);
        alt_tab_held = false;
    }
}

void keymap_post_init(void);  // in keymap.c
void keyboard_post_init_user(void) {
    keymap_post_init();
    default_layer_state_set_user(default_layer_state);  // pairs and flags match the saved layer
}

// Flow Tap: a home-row mod pressed right after a typing key is its letter. Shift is left out, so
// capitals stay quick. The typing keys are QMK's plus ', the right pinky's home key: QMK's list
// leaves it out, so Win there never got Flow Tap, and "it's" didn't count as typing.
bool is_flow_tap_key(uint16_t keycode) {
    if (get_mods() & (MOD_MASK_CG | MOD_BIT_LALT)) return false;  // a hotkey
    switch (get_tap_keycode(keycode)) {
        case KC_A ... KC_Z: case KC_SPC: case KC_DOT: case KC_COMM: case KC_SCLN: case KC_SLSH: case KC_QUOT:
            return true;
    }
    return false;
}

uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    if (!is_flow_tap_key(prev_keycode)) return 0;
    switch (keycode) {
        case LGUI_T(KC_A): case LALT_T(KC_S): case ALGR_T(KC_X):
        case LGUI_T(KC_QUOT): case LALT_T(KC_L): case ALGR_T(KC_DOT):
            return FLOW_TAP_TERM;
        case LCTL_T(KC_D): case LCTL_T(KC_K):
            return FLOW_TAP_TERM - 25;
    }
    return 0;
}

// Backspace and Delete repeat on tap-then-hold, like a normal key; every other dual-role key switches to its hold
// at once (QUICK_TAP_TERM 0 in config.h).
uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LT(U_NUM, KC_BSPC):
        case LT(U_FUN, KC_DEL):
            return BSPC_REPEAT_TERM;
        default:
            return QUICK_TAP_TERM;
    }
}

uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LSFT_T(KC_F):
        case LSFT_T(KC_J):
            return TAPPING_TERM - 45;
        default:
            return TAPPING_TERM;
    }
}
