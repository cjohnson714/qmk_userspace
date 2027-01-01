// The Pro Micro's autocorrect: it behaves like QMK's, and a word costs it about 2.3 bytes instead of 10. This half
// follows what you type; the lookup is in tiny.S, and tools/pack_autocorrect.py packs the words.
#include QMK_KEYBOARD_H
#include "tiny.h"

extern const uint8_t KEYS[];                          // in flash: each letter's keycode, in the low 6 bits
extern uint8_t fix[];                                 // the right word, when find_typo finds one
const uint8_t *find_typo(uint8_t drawer, uint8_t first);
bool capital_at(uint8_t back);                        // manna-harbour_miryoku.c

// The last KEEP letters typed, the newest at typed[KEEP]. The places before and after them stay END, so looking for
// the start of a word and comparing two words both stop there.
uint8_t typed[KEEP + 2] = {[KEEP] = SPACE};

bool autocorrect_is_enabled(void) { return keymap_config.autocorrect_enable; }

static void remember(uint8_t letter) {
    memmove(typed + 1, typed + 2, KEEP - 1);
    typed[KEEP] = letter;
}

// Looks in one drawer, and if the typo is there takes back what is wrong and types the rest of the right word.
// `unsent` is 1 if the last letter hasn't gone out yet.
static bool correct(uint8_t drawer, uint8_t first, uint8_t unsent) {
    const uint8_t *was = find_typo(drawer, first), *now = fix;
    if (!was) return false;
    while (*was == *now) was++, now++;
    uint8_t back = typed + KEEP + 1 - unsent - was;
    bool    up   = *now > SPACE && *now < QUOTE && capital_at(back);  // "Yhe" becomes "The"
    while (back--) tap_code(KC_BSPC);
    for (uint8_t letter; (letter = *now++); up = false) {
        const uint8_t key = pgm_read_byte(&KEYS[letter]) & 0x3F;
        if (up || letter == CAPITAL_I) tap_code16(S(key)); else tap_code(key);
    }
    return true;
}

// Which keys count as letters, end a word or start afresh is QMK's process_autocorrect_default_handler, for the keys
// this keymap has.
bool process_autocorrect(uint16_t keycode, keyrecord_t *record) {
    if (keycode == AC_TOGG && record->event.pressed) {
        keymap_config.autocorrect_enable ^= 1;
        eeconfig_update_keymap(&keymap_config);
        remember(END);
        return false;
    }
    if (!keymap_config.autocorrect_enable) { remember(END); return true; }
    if (!record->event.pressed) return true;
    uint8_t mods = get_mods(), key = keycode, kind = keycode >> 8;
    if (kind >= QK_MOD_TAP >> 8 && kind < (QK_LAYER_TAP_MAX + 1) >> 8) {
        if (!record->tap.count) return true;  // held: a mod or a layer
    } else if (kind == QK_LSFT >> 8) mods = MOD_MASK_SHIFT;
    else if (kind) goto afresh;
    if (key == KC_LSFT || key == KC_RSFT || key == KC_CAPS) return true;
    if (mods & ~MOD_MASK_SHIFT) goto afresh;  // a hotkey
    if (key == KC_BSPC) {
        if (typed[KEEP]) memmove(typed + 2, typed + 1, KEEP - 1), typed[1] = END;
        return true;
    }

    uint8_t letter = SPACE;  // or anything else that ends a word
    if (key == KC_ENT) remember(END);
    else if ((key >= KC_A && key <= KC_Z) || (key == KC_QUOT && !(mods & MOD_MASK_SHIFT))) {
        letter = 2;
        while ((pgm_read_byte(&KEYS[letter]) & 0x3F) != key) letter++;
        remember(letter);
    } else if (!((key >= KC_1 && key <= KC_0) || (key >= KC_TAB && key <= KC_SLSH))) goto afresh;

    const uint8_t *before = typed + KEEP + 1;  // the space, or END, before the word
    while (*--before > SPACE) ;
    const uint8_t length = typed + KEEP - before, first = before[1];
    // Mid-word, look for typos that count as soon as a word starts with them; once it ends, for the whole-word ones.
    // After an END nobody knows how the word began, so only typos that count anywhere. No typo starts with
    // a quote, so that has no drawer.
    if (length >= 2 && *before && first < QUOTE && correct(letter == SPACE ? first + 26 : first, first, letter != SPACE)) goto fixed;
    if (letter == SPACE) remember(SPACE);
    else if (length >= SHORTEST_INSIDE && correct(INSIDE, 0, 1)) goto fixed;
    return true;
fixed:
    remember(END);
    if (letter != SPACE) return false;  // the right word brought this letter along
    remember(SPACE);
    return true;
afresh:
    remember(END);
    return true;
}
