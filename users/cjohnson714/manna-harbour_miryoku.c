// Copyright 2022 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#include QMK_KEYBOARD_H

#include "manna-harbour_miryoku.h"

// Additional Features double tap guard

enum {
    U_TD_BOOT,
#define MIRYOKU_X(LAYER, STRING) U_TD_U_##LAYER,
    MIRYOKU_LAYER_LIST
#undef MIRYOKU_X
};

void u_td_fn_boot(tap_dance_state_t *state, void *user_data) {
    if (state->count == 2) {
        reset_keyboard();
    }
}

#define MIRYOKU_X(LAYER, STRING)                                        \
    void u_td_fn_U_##LAYER(tap_dance_state_t *state, void *user_data) { \
        if (state->count == 2) {                                        \
            default_layer_set((layer_state_t)1 << U_##LAYER);           \
        }                                                               \
    }
MIRYOKU_LAYER_LIST
#undef MIRYOKU_X

tap_dance_action_t tap_dance_actions[] = {[U_TD_BOOT] = ACTION_TAP_DANCE_FN(u_td_fn_boot),
#define MIRYOKU_X(LAYER, STRING) [U_TD_U_##LAYER] = ACTION_TAP_DANCE_FN(u_td_fn_U_##LAYER),
                                          MIRYOKU_LAYER_LIST
#undef MIRYOKU_X
};

// keymap

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
#define MIRYOKU_X(LAYER, STRING) [U_##LAYER] = U_MACRO_VA_ARGS(MIRYOKU_LAYERMAPPING_##LAYER, MIRYOKU_LAYER_##LAYER),
    MIRYOKU_LAYER_LIST
#undef MIRYOKU_X
};

// shift functions

// Shift + Caps Word = Caps Lock. Done by hand instead of a key override:
// Key Overrides cost several hundred bytes for this one rule.
static bool alt_tab_held = false;
static uint16_t alt_tab_timer;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if ((keycode == U_ALT_TAB || keycode == U_ALT_STAB) && record->event.pressed) {
        if (!alt_tab_held) { alt_tab_held = true; register_code(KC_LALT); }
        alt_tab_timer = timer_read();
        tap_code16(keycode == U_ALT_TAB ? KC_TAB : S(KC_TAB));
        return false;
    }
    if (keycode == CW_TOGG && record->event.pressed && (get_mods() & MOD_MASK_SHIFT)) {
        const uint8_t mods = get_mods();
        del_mods(MOD_MASK_SHIFT);
        tap_code(KC_CAPS);
        set_mods(mods);
        return false;
    }
    return true;
}

// thumb combos

#if defined(MIRYOKU_KLUDGE_THUMBCOMBOS)
const uint16_t PROGMEM thumbcombos_base_right[] = {LT(U_SYM, KC_ENT), LT(U_NUM, KC_BSPC), COMBO_END};
const uint16_t PROGMEM thumbcombos_base_left[]  = {LT(U_NAV, KC_SPC), LT(U_MOUSE, KC_TAB), COMBO_END};
const uint16_t PROGMEM thumbcombos_nav[]        = {KC_ENT, KC_BSPC, COMBO_END};
const uint16_t PROGMEM thumbcombos_mouse[]      = {KC_BTN2, KC_BTN1, COMBO_END};
const uint16_t PROGMEM thumbcombos_media[]      = {KC_MSTP, KC_MPLY, COMBO_END};
const uint16_t PROGMEM thumbcombos_num[]        = {KC_0, KC_MINS, COMBO_END};
#    if defined(MIRYOKU_LAYERS_FLIP)
const uint16_t PROGMEM thumbcombos_sym[] = {KC_UNDS, KC_LPRN, COMBO_END};
#    else
const uint16_t PROGMEM thumbcombos_sym[] = {KC_RPRN, KC_UNDS, COMBO_END};
#    endif
const uint16_t PROGMEM thumbcombos_fun[]       = {KC_SPC, KC_TAB, COMBO_END};
combo_t                key_combos[COMBO_COUNT] = {COMBO(thumbcombos_base_right, LT(U_FUN, KC_DEL)),
                                                  COMBO(thumbcombos_base_left, KC_ESC),
                                                  COMBO(thumbcombos_nav, KC_DEL),
                                                  COMBO(thumbcombos_mouse, KC_BTN3),
                                                  COMBO(thumbcombos_media, KC_MUTE),
                                                  COMBO(thumbcombos_num, KC_DOT),
#    if defined(MIRYOKU_LAYERS_FLIP)
                                   COMBO(thumbcombos_sym, KC_RPRN),
#    else
                                   COMBO(thumbcombos_sym, KC_LPRN),
#    endif
                                                  COMBO(thumbcombos_fun, KC_APP)};
#endif

// Getreuer's SOCD Cleaner module, on the WoW layer only: when two opposing
// ESDF keys are held, the last one pressed wins instead of both cancelling.
// Game stays plain: E and F are action keys in WASD games, and Counter-Strike
// kicks players who use SOCD filtering.
socd_cleaner_t socd_opposing_pairs[] = {
    {{KC_E, KC_D}, SOCD_CLEANER_LAST},
    {{KC_S, KC_F}, SOCD_CLEANER_LAST},
};

// Getreuer's Sentence Case capitalizes the first letter of each sentence.
// It pauses on the game layers, where letters are abilities, and comes back
// as you left it when you return to typing.
static bool in_game              = false;
static bool sentence_case_was_on = true;

layer_state_t default_layer_state_set_user(layer_state_t state) {
    const bool game = IS_LAYER_ON_STATE(state, U_TAP) || IS_LAYER_ON_STATE(state, U_WOW);
    socd_cleaner_enabled = IS_LAYER_ON_STATE(state, U_WOW);
    if (game && !in_game) {
        sentence_case_was_on = is_sentence_case_on();
        sentence_case_off();
    } else if (!game && in_game && sentence_case_was_on) {
        sentence_case_on();
    }
    in_game = game;
    return state;
}

// Release Alt a second after the last Alt-Tab tap.
void matrix_scan_user(void) {
    if (alt_tab_held && timer_elapsed(alt_tab_timer) > 1000) {
        unregister_code(KC_LALT);
        alt_tab_held = false;
    }
}

// No autocorrect on the game layers: there, letters are abilities and movement,
// and a match (the default list has "refered", all WoW keys) would send
// Backspace plus extra letters, firing abilities you didn't press.
bool process_autocorrect_user(uint16_t *keycode, keyrecord_t *record, uint8_t *typo_buffer_size, uint8_t *mods) {
    if (IS_LAYER_ON_STATE(default_layer_state, U_TAP) || IS_LAYER_ON_STATE(default_layer_state, U_WOW)) {
        return false;
    }
    return process_autocorrect_default_handler(keycode, record, typo_buffer_size, mods);
}

#ifdef OLED_ENABLE
void keymap_post_init(void);  // in keymap.c
#endif
void keyboard_post_init_user(void) {
#ifdef OLED_ENABLE
    keymap_post_init();
#endif
    socd_cleaner_enabled = IS_LAYER_ON_STATE(default_layer_state, U_WOW);
}

// Game layers: the 2nd thumb taps Esc (where Esc is on Base) and holds Shift.
// Shift wins the moment any other key goes down, even one on the same hand.
#define GAME_SHIFT_ESC LSFT_T(KC_ESC)
bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    return keycode == GAME_SHIFT_ESC;
}
bool get_chordal_hold(uint16_t tap_hold_keycode, keyrecord_t *tap_hold_record,
                      uint16_t other_keycode, keyrecord_t *other_record) {
    return tap_hold_keycode == GAME_SHIFT_ESC ||
           get_chordal_hold_default(tap_hold_record, other_record);
}

#ifdef FLOW_TAP_TERM
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    if (is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode) &&
        (get_mods() & (MOD_MASK_CG | MOD_BIT_LALT)) == 0) {
        switch (keycode) {
            // QWERTY Layer
            case LGUI_T(KC_A):
            case LALT_T(KC_S):
            case LT(U_BUTTON, KC_Z):
            case ALGR_T(KC_X):
            case LGUI_T(KC_QUOT):
            case LALT_T(KC_L):
            case LT(U_BUTTON, KC_SLSH):
            case ALGR_T(KC_DOT):

            // Gallium Layer
            case LGUI_T(KC_N):
            case LALT_T(KC_R):
            case LT(U_BUTTON, KC_X):
            case ALGR_T(KC_Q):
            case LGUI_T(KC_I):
            case LALT_T(KC_E):
            case LT(U_BUTTON, KC_DOT):
            case ALGR_T(KC_SCLN):
                return FLOW_TAP_TERM;

            // QWERTY Layer
            case LCTL_T(KC_D):
            case LCTL_T(KC_K):

            // Gallium Layer
            case LCTL_T(KC_T):
            case LCTL_T(KC_A):
                return FLOW_TAP_TERM - 25;
        }
    }

    return 0;
}
#endif

uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LSFT_T(KC_F):
        case LSFT_T(KC_J):
            return TAPPING_TERM - 45;
        default:
            return TAPPING_TERM;
    }
}
