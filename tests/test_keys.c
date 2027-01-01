// Runs the real key handling from users/cjohnson714/manna-harbour_miryoku.c on this PC, with stand-ins for QMK.
// tests/check.py cuts that code out into keys_under_test.h and compiles this.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// keycodes: only their ranges matter here
enum { KC_NO, KC_A = 4, KC_D = 7, KC_E, KC_F, KC_H = 11, KC_S = 22, KC_T, KC_W = 26, KC_Y = 28, KC_Z, KC_QUOT = 52, KC_BSPC = 42,
       KC_TAB, KC_SPC, KC_SLSH = 56, KC_CAPS, KC_LALT = 0xE2, AC_TOGG = 0x7000, CW_TOGG, SAFE_RANGE = 0x7E40 };
#define S(k) (0x200 | (k))
#define LT(layer, k) (0x4000 | (layer) << 8 | (k))
#define IS_QK_LAYER_TAP(k) ((k) >= 0x4000 && (k) < 0x5000)
#define IS_QK_MOD_TAP(k) ((k) >= 0x2000 && (k) < 0x4000)
#define QK_LAYER_TAP_GET_LAYER(k) ((k) >> 8 & 15)
#define MOD_BIT(k) (1 << ((k) & 7))
#define MOD_MASK_SHIFT 0x22
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t *)(p))
typedef uint32_t layer_state_t;
typedef struct { struct { bool pressed; } event; struct { uint8_t count; } tap; } keyrecord_t;
typedef struct { uint8_t keys[2]; uint8_t resolution; bool held[2]; } socd_cleaner_t;
enum { SOCD_CLEANER_LAST };
static bool socd_cleaner_enabled, sentence_on;
static struct { bool autocorrect_enable; } keymap_config;
static bool autocorrect_is_enabled(void) { return keymap_config.autocorrect_enable; }
static bool is_sentence_case_on(void) { return sentence_on; }
static void sentence_case_on(void) { sentence_on = true; }
static void sentence_case_off(void) { sentence_on = false; }

#include "manna-harbour_miryoku.h"

static uint8_t mods, weak_mods;
static layer_state_t layer_state, default_layer_state = 1;
static uint16_t now;
static char screen[64];
static int length;
#define IS_LAYER_ON(l) (layer_state >> (l) & 1)
#define IS_LAYER_ON_STATE(s, l) ((s) >> (l) & 1)
static void layer_on(uint8_t l) { layer_state |= 1u << l; }
static void layer_off(uint8_t l);
static void default_layer_set(layer_state_t s) { default_layer_state = s; }
static uint8_t get_highest_layer(layer_state_t s) { uint8_t l = 0; while (s >>= 1) l++; return l; }
static uint8_t get_mods(void) { return mods; }
static uint8_t get_weak_mods(void) { return weak_mods; }
static void set_mods(uint8_t m) { mods = m; }
static void del_mods(uint8_t m) { mods &= ~m; }
static uint16_t timer_read(void) { return now; }
static uint16_t timer_elapsed(uint16_t at) { return now - at; }
static void register_code(uint16_t k) { mods |= MOD_BIT(k); }
static void unregister_code(uint16_t k) { mods &= ~MOD_BIT(k); }
static void tap_code(uint16_t k) {
    if (k == KC_BSPC && length) length--;
    else if (k >= KC_A && k < KC_A + 26) screen[length++] = 'a' + k - KC_A;
}
static void tap_code16(uint16_t k) {
    tap_code(k & 0xFF);
    if (k & 0x200 && length) screen[length - 1] ^= 32;
}
static void send_string_P(const char *s) { while (*s) screen[length++] = *s++; }
void keymap_on_press(void) {}
void keymap_post_init(void) {}

#include "keys_under_test.h"

static void layer_off(uint8_t l) { layer_state = layer_state_set_user(layer_state & ~(1u << l)); }

static void key(uint16_t k, bool pressed, uint8_t taps) {
    keyrecord_t r = {{pressed}, {taps}};
    process_record_user(k, &r);
}
static void tap(uint16_t k) { key(k, true, 1), key(k, false, 1); }

// types `typed` (capitals with Shift), then lets autocorrect replace the last `back` letters with `fix`
static const char *corrected(const char *typed, uint8_t back, const char *fix) {
    length = 0, cap_history = 0;
    tap(KC_SPC), screen[length++] = ' ';
    for (const char *c = typed; *c; c++) {
        weak_mods = *c < 'a' ? MOD_BIT(0xE1) : 0;  // as Sentence Case does
        tap(*c == '"' ? KC_QUOT : KC_A + (*c | 32) - 'a'), screen[length++] = *c;
    }
    weak_mods = 0;
    tap(KC_SPC);
    if (apply_autocorrect(back, fix, "", "")) {
        while (back--) tap_code(KC_BSPC);
        send_string_P(fix);
    }
    screen[length] = 0;
    return screen + 1;
}

int main(void) {
    // the capital survives a fix to a word's first letter, and nothing else gains one
    assert(!strcmp(corrected("Yhe", 3, "the"), "The"));
    assert(!strcmp(corrected("yhe", 3, "the"), "the"));
    assert(!strcmp(corrected("Teh", 2, "he"), "The"));
    assert(!strcmp(corrected("TEH", 2, "he"), "The"));
    assert(!strcmp(corrected("\"Yhe", 3, "the"), "\"The"));  // a sentence that opens with a quote

    // unlocking a layer while its thumb is held keeps the layer until the thumb lets go
    const uint16_t thumb = LT(U_NAV, KC_SPC);
    layer_on(U_NAV), key(thumb, true, 0);
    tap(U_DT_LOCK), tap(U_DT_LOCK);
    key(thumb, false, 0), layer_off(U_NAV);
    assert(IS_LAYER_ON(U_NAV));  // locked
    layer_on(U_NAV), key(thumb, true, 0);
    tap(U_DT_LOCK), tap(U_DT_LOCK);
    assert(IS_LAYER_ON(U_NAV) && !locked_layer);
    key(thumb, false, 0), layer_off(U_NAV);
    assert(!IS_LAYER_ON(U_NAV));
    // ...and without the thumb, unlocking drops it at once
    layer_on(U_NAV), tap(U_DT_LOCK), tap(U_DT_LOCK), tap(U_DT_LOCK), tap(U_DT_LOCK);
    assert(!IS_LAYER_ON(U_NAV));

    // Alt-Tab lets go of its own Alt, never yours
    const uint8_t alt = MOD_BIT(KC_LALT);
    layer_on(U_MOUSE), tap(U_ALT_TAB);
    assert(mods == alt);
    layer_off(U_MOUSE), matrix_scan_user();
    assert(!mods);
    layer_on(U_MOUSE), key(KC_LALT, true, 0), register_code(KC_LALT), tap(U_ALT_TAB);  // your Alt first
    layer_off(U_MOUSE), matrix_scan_user();
    assert(mods == alt);
    mods = 0, layer_on(U_MOUSE), tap(U_ALT_TAB), key(KC_LALT, true, 0);  // your Alt second
    now += 2000, matrix_scan_user();
    assert(mods == alt);
    return 0;
}
