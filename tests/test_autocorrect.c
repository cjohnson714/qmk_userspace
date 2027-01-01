// Types on the Pro Micro's autocorrect (users/cjohnson714/tiny_autocorrect.c) on this PC, with stand-ins for QMK and
// for the lookup in tiny.S. tests/check.py hands it the word list: "drawer typo right words" on each line.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { KC_NO, KC_A = 4, KC_Z = 29, KC_1, KC_0 = 39, KC_ENT, KC_ESC, KC_BSPC, KC_TAB, KC_SPC, KC_QUOT = 52, KC_COMM = 54, KC_SLSH = 56, KC_CAPS,
       KC_LCTL = 0xE0, KC_LSFT, KC_RSFT = 0xE5, QK_LSFT = 0x200, QK_MOD_TAP = 0x2000, QK_LAYER_TAP_MAX = 0x4FFF, AC_TOGG = 0x7C73 };
#define S(k) (QK_LSFT | (k))
#define MOD_MASK_SHIFT 0x22
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define eeconfig_update_keymap(config)
typedef struct { struct { bool pressed; } event; struct { uint8_t count; } tap; } keyrecord_t;
static struct { bool autocorrect_enable; } keymap_config = {true};

static char     screen[4096];
static int      length;
static uint32_t capitals;  // as cap_history in manna-harbour_miryoku.c
static uint8_t  mods;
static uint8_t get_mods(void) { return mods; }
static void    tap_code16(uint16_t k) {
    const uint8_t c = k;
    assert(k != S(KC_SPC));
    if (c == KC_BSPC) length -= length > 0;
    else if (c >= KC_A && c <= KC_Z) screen[length++] = (k & QK_LSFT || mods & MOD_MASK_SHIFT ? 'A' : 'a') + c - KC_A;
    else if (c == KC_SPC || c == KC_QUOT) screen[length++] = c == KC_SPC ? ' ' : '\'';
}
#define tap_code tap_code16

#define QMK_KEYBOARD_H "tiny.h"  // nothing else is needed from there
#include "tiny.h"
static const char LETTERS[] = "\1 qwertyuiopasdfghjklzxcvbnm'I";
const uint8_t     KEYS[]    = {0, KC_SPC, 20, 26, 8, 21, 23, 28, 24, 12, 18, 19, 4, 22, 7, 9, 10, 11, 13, 14, 15, 29, 27, 6, 25, 5, 17, 16, KC_QUOT, 12};
uint8_t           fix[18];
bool              capital_at(uint8_t back) { return (capitals >> back & 3) == 1; }
#include "tiny_autocorrect.c"

static struct { int drawer, size; char typo[20], word[20]; } list[4000];
static int count;
static uint8_t number(char c) { return strchr(LETTERS, c) - LETTERS; }
const uint8_t *find_typo(uint8_t drawer, uint8_t first) {
    assert(drawer < 54 && (!drawer || drawer == first || drawer == first + 26));
    for (int i = 0; i < count; i++) {
        const int n = list[i].size;
        if (list[i].drawer != drawer || n > KEEP) continue;
        const uint8_t *at = typed + KEEP + 1 - n;
        int same = 0;
        while (same < n && at[same] == number(list[i].typo[same])) same++;
        if (same < n || (drawer && at[-1] > SPACE)) continue;
        memset(fix, 0, sizeof fix);
        for (int c = 0; list[i].word[c]; c++) fix[c] = number(list[i].word[c]);
        return at;
    }
    return NULL;
}

static void key(uint16_t k) {
    keyrecord_t r = {{true}, {1}};
    const uint8_t c = k;
    if (c == KC_BSPC) capitals >>= 1;
    else capitals = capitals << 1 | (c >= KC_A && c <= KC_Z && mods & MOD_MASK_SHIFT);
    if (process_autocorrect(k, &r)) tap_code16(k);
    r.event.pressed = false;
    process_autocorrect(k, &r);
}
static const char *type(const char *text) {  // on an empty line; capitals with Shift
    length = 0, key(KC_ESC), key(KC_SPC), length = 0;
    for (; *text; text++) {
        mods = *text >= 'A' && *text <= 'Z' ? 2 : 0;
        key(*text == ' ' ? KC_SPC : *text == '\'' ? KC_QUOT : *text == '<' ? KC_BSPC : *text == '.' ? KC_COMM + 1 : KC_A + (*text | 32) - 'a');
        mods = 0;
    }
    screen[length] = 0;
    return screen;
}
static void expect(const char *text, const char *want) {
    if (strcmp(type(text), want)) printf("%s typed %s, not %s\n", text, screen, want), exit(1);
}

int main(void) {
    char typo[40], want[40];
    while (scanf("%d %19s %19[^\n]", &list[count].drawer, list[count].typo, list[count].word) == 3) list[count].size = strlen(list[count].typo), count++;
    assert(count > 1000);
    for (int i = 0; i < count; i++) {
        sprintf(typo, "%s ", list[i].typo), sprintf(want, "%s ", list[i].word);
        expect(typo, want);
        typo[0] -= 32, want[0] -= want[0] >= 'a' ? 32 : 0;  // the capital stays
        expect(typo, want);
    }
    expect("the tehx ", "the tehx ");             // a whole-word typo inside another word
    expect("t<teh ", "the ");                     // Backspace takes letters back
    expect("'teh ", "'teh ");                     // QMK's rule: a quote is part of the word
    expect("abcdefghijklmnopqrstuvwxyz ", "abcdefghijklmnopqrstuvwxyz ");  // longer than it remembers
    expect("inFront ", "in front ");
    key(AC_TOGG);
    expect("teh ", "teh ");
    return 0;
}
