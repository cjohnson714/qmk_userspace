// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.
#include QMK_KEYBOARD_H

#ifdef OLED_ENABLE
#include "transactions.h"
#include "i2c_master.h"
#include "oled_art.h"

// Two 128x32 screens, one composition, set in Inter. They are mounted on end; all type runs along
// their long side, like the spine of a book, the same on both.
// Typing (Qwerty, Game, WoW, Button): the left screen names the layer, the right one shows your speed.
// Hold a layer and its cheat sheet appears on the screen above the hand that does the pressing, while
// the name moves to the other screen: Nav and Window map the right hand; Number, Symbol and
// Function map the left. Along the bottom of each named screen, four short rules mark the home-row
// mods in that hand's finger order; a held mod rises onto its rule. Toggles show their label when on
// and a short dash when off. Every frame is drawn whole; only blocks that changed go over I2C.

enum layers { BASE, TAP, BUTTON, NAV, MOUSE, NUM, SYM, FUN, WOW, LAYERS };  // MIRYOKU_LAYER_LIST order
extern bool socd_cleaner_enabled;

#define BRIGHT 128
#define DIM 0               // after 30 s idle: as low as the panel goes
#define DIM_MS 30000
#define OFF_MS 300000       // dark after 5 min idle
#define FRAME_MS 30         // about 33 fps: transitions glide instead of step

// What the right half (USB) sends the left half.
typedef struct { uint8_t layer, leds, mods, taps; bool ac, sc, cw, socd; } status_t;
static status_t st;
static void status_recv(uint8_t in_len, const void *in, uint8_t out_len, void *out) { memcpy(&st, in, sizeof(st)); }
void keymap_post_init(void) { transaction_register_rpc(USER_SYNC_TOGGLES, status_recv); }

// Typing speed, counted on the right half (it sees every key). Only seconds in which you typed count,
// so the number holds while you stop to think or look down, and settles at your real pace.
static uint8_t taps, now_keys, typed[8], typed_n;
void keymap_on_press(uint16_t keycode, keyrecord_t *record) {  // called from process_record_user
  (void)keycode, (void)record;
  taps++;
  if (now_keys < 255) now_keys++;
}

void housekeeping_task_user(void) {
  if (!is_keyboard_master()) return;
  static status_t sent;
  static uint32_t last = 0;
  status_t now = {get_highest_layer(layer_state | default_layer_state), host_keyboard_led_state().raw,
                  get_mods(), taps, autocorrect_is_enabled(), is_sentence_case_on(), is_caps_word_on(), socd_cleaner_enabled};
  st = now;
  // send on change, and every half second in case the left half was replugged
  if (memcmp(&now, &sent, sizeof(now)) || timer_elapsed32(last) > 500) {
    if (transaction_rpc_send(USER_SYNC_TOGGLES, sizeof(now), &now)) { sent = now; last = timer_read32(); }
  }
}

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
  return is_keyboard_left() ? rotation : OLED_ROTATION_180;  // the right screen is mounted upside down
}

// ---- drawing ---------------------------------------------------------------
static uint8_t *buf;
static int8_t dx;  // shifts everything a pixel now and then, so nothing burns in

static void col(uint8_t x, int8_t y, uint8_t b) {  // 8 pixels down from (x, y), clipped to the screen
  x += dx;
  if (x > 127 || y < -7 || y > 31) return;
  int8_t p = y >> 3;
  for (uint16_t v = (uint16_t)b << (y & 7); v; v >>= 8, p++)
    if ((uint8_t)p < 4) buf[p * 128 + x] |= (uint8_t)v;
}
static void rule(uint8_t x0, uint8_t x1, int8_t y) { for (; x0 <= x1; x0++) col(x0, y, 1); }

static uint8_t glyph(uint8_t g, uint8_t x, int8_t y) {  // an Inter glyph with its pen at x; returns the advance
  const uint8_t *s = HERO_BITS + pgm_read_word(&HERO[g].at);
  int8_t lp = pgm_read_byte(&HERO[g].lsb);  // left bearing * 4 + byte-rows - 2
  uint8_t pages = 2 + (lp & 3);
  x += lp >> 2;
  for (uint8_t w = pgm_read_byte(&HERO[g].w); w--; x++)
    for (uint8_t p = 0; p < pages; p++) col(x, y + 8 * p, pgm_read_byte(s++));
  return pgm_read_byte(&HERO[g].adv);
}

static void word(uint8_t l, int8_t y, bool right) {  // a layer name, spaced and kerned as the typeface intends
  uint8_t x = right ? 127 - pgm_read_byte(&WORD_W[l]) : 1;
  for (uint8_t i = pgm_read_byte(&WORD_AT[l]); i < pgm_read_byte(&WORD_AT[l + 1]); i++)
    glyph(pgm_read_byte(&WORD_PAIRS[2 * i]), x + pgm_read_byte(&WORD_PAIRS[2 * i + 1]), y);
}

static uint8_t number(uint8_t n) {  // right-aligned to the screen edge; returns its left x
  uint8_t d[3], k = 0, w = 0;
  do d[k] = n % 10, w += pgm_read_byte(&HERO[d[k]].adv), k++; while (n /= 10);  // digits are glyphs 0-9
  uint8_t x0 = 127 - w;
  for (uint8_t x = x0; k--;) x += glyph(d[k], x, 0);
  return x0;
}

static uint8_t micro(const char *s, uint8_t x, int8_t y) {  // 3x5 caps; returns the x after the text
  for (; *s; s++, x += 4) {
    const uint8_t *g = MICRO + 3 * (strchr_P(MICRO_CHARS, *s) - MICRO_CHARS);
    for (uint8_t i = 0; i < 3; i++) col(x + i, y, pgm_read_byte(g + i));
  }
  return x;
}
#define MICRO_W(n) (4 * (n) - 1)

// One cheat-sheet label centred on cx in the row starting at y. Words that micro caps can set are set
// in micro caps, centred on the row; anything else in QMK's 5x7 font.
static void label(const char *s, uint8_t cx, int8_t y) {
  uint8_t n = strlen(s), w = 0;
  bool caps = n > 1;
  for (uint8_t i = 0; i < n; i++) caps &= strchr_P(MICRO_CHARS, s[i]) != NULL;
  if (caps) { micro(s, cx - MICRO_W(n) / 2, y + (SMALL_H - 5) / 2); return; }
  for (uint8_t i = 0; i < n; i++) w += pgm_read_byte(&SMALL[strchr_P(SMALL_CHARS, s[i]) - SMALL_CHARS].w) + 1;
  for (uint8_t i = 0, x = cx - w / 2; i < n; i++, x++) {
    uint8_t g = strchr_P(SMALL_CHARS, s[i]) - SMALL_CHARS;
    const uint8_t *b = SMALL_BITS + pgm_read_byte(&SMALL[g].at);
    for (uint8_t c = pgm_read_byte(&SMALL[g].w); c--; x++) col(x, y, pgm_read_byte(b++));
  }
}

// Clears everything from row y down: how a cheat sheet unrolls, top to bottom.
static void clear_below(uint8_t y) {
  if (y > 31) return;
  for (uint8_t p = y >> 3, keep = (1 << (y & 7)) - 1, x = 0; x < 128; x++) buf[p * 128 + x] &= keep;
  memset(buf + ((y >> 3) + 1) * 128, 0, (3 - (y >> 3)) * 128);
}

// A layer's cheat sheet: 5 columns x 3 rows, in key order. shown: how many rows of pixels are unrolled.
static void sheet(uint8_t g, uint8_t shown) {
  const char *p = GRIDS;
  for (uint8_t skip = g * 15; skip; p++) skip -= pgm_read_byte(p) == '\t';
  for (uint8_t i = 0; i < 15; i++) {
    char s[6], c;
    uint8_t k = 0;
    while ((c = pgm_read_byte(p)) && c != '\t') s[k++] = c, p++;
    s[k] = 0, p += c == '\t';
    if (k) label(s, 13 + (i % 5) * 51 / 2, (i / 5) * (32 - SMALL_H) / 2);  // rows at the top, middle and bottom
  }
  clear_below(shown);
}

// A label at the right edge when on; a short dash in its place when off.
static void flag(const char *s, int8_t y, bool on) {
  if (on) micro(s, 126 - MICRO_W(strlen(s)), y); else rule(123, 125, y + 2);
}

// The four mod slots along the bottom edge: a short rule each; a held mod's label rises onto its rule.
// order: mod bits (CTL SFT ALT GUI = 0..3) in finger order, 2 bits each.
static uint8_t rise[2][4];  // frames each slot has been held, per screen side
static void mods(uint8_t m, uint8_t order, bool right) {
  static const char LAB[][4] PROGMEM = {"CTL", "SFT", "ALT", "GUI"};
  m |= m >> 4;  // a mod counts whichever hand holds it
  for (uint8_t i = 0; i < 4; i++, order >>= 2) {
    uint8_t b = order & 3, cx = 16 + 32 * i, *r = &rise[right][i];
    rule(cx - 5, cx + 5, 31);
    if (m >> b & 1) {
      char s[4];
      strcpy_P(s, LAB[b]);
      if (*r < 3) (*r)++;
      micro(s, cx - 5, 28 - *r);  // rises up onto the rule
    } else *r = 0;
  }
}
#define ORDER(a, b, c, d) ((a) | (b) << 2 | (c) << 4 | (d) << 6)
enum { CTL, SFT, ALT, GUI };
#define LEFT_HAND ORDER(GUI, ALT, CTL, SFT)   // pinky to index
#define RIGHT_HAND ORDER(SFT, CTL, ALT, GUI)  // index to pinky

static bool name_right(uint8_t l) { return l == NUM || l == SYM || l == FUN; }  // the left hand does the pressing

// A cubic ease-out, 22 (1 - t)^3, over 7 frames (about 200 ms): a new name glides up into place and
// settles; a cheat sheet unrolls on the same curve.
static const int8_t ROLL[] = {22, 15, 9, 5, 3, 1, 0};
#define UNROLLED(roll) (32 - ROLL[roll] * 32 / 22)

static void draw_name(uint8_t L, uint8_t prev, uint8_t roll, bool right) {
  int8_t y = ROLL[roll];
  word(L, y, right);
  if (y && name_right(prev) == right) word(prev, y - 23, right);
  for (uint8_t x = 0; x < 128; x++) buf[256 + x] &= 0x3F;  // a name lives in rows 0-21 only
  memset(buf + 384, 0, 128);
  mods(st.mods, right ? RIGHT_HAND : LEFT_HAND, right);
}

static void draw_left(uint8_t L, uint8_t prev, uint8_t roll) {
  if (name_right(L)) { sheet(pgm_read_byte(&GRID_OF[L]), UNROLLED(roll)); return; }
  draw_name(L, prev, roll, false);
  if (L == TAP || L == WOW) {
    flag(L == WOW ? "ESDF" : "WASD", 1, true);
    flag("SOCD", 8, st.socd);
  } else {
    bool caps = st.leds & 2;
    flag("AC", 1, st.ac), flag("SC", 8, st.sc), flag(caps ? "CL" : "CW", 15, st.cw || caps);
  }
}

static uint16_t shown;  // the speed on screen, x16, easing toward the real one
static void draw_right(uint8_t L, uint8_t prev, uint8_t roll) {
  if (name_right(L)) { draw_name(L, prev, roll, true); return; }
  uint8_t g = pgm_read_byte(&GRID_OF[L]);
  if (g != 255) { sheet(g, UNROLLED(roll)); return; }
  uint16_t sum = 0;
  for (uint8_t i = 0; i < 8; i++) sum += typed[i];
  uint8_t n = typed_n < 8 ? typed_n : 8;
  uint16_t want = n ? sum * 12 / n * 16 : 0;  // presses a second -> words a minute (5 presses a word)
  shown += ((int16_t)(want - shown)) / 6;
  micro("WPM", number((shown + 8) >> 4) - 15, 11);  // set beside the figure, on its baseline
  mods(st.mods, RIGHT_HAND, true);
}

bool oled_task_user(void) {
  // how long since a key was pressed (the left half counts the right half's key presses)
  static uint8_t seen;
  static uint32_t at;
  if (st.taps != seen) seen = st.taps, at = timer_read32();
  uint32_t idle = is_keyboard_master() ? last_input_activity_elapsed() : timer_elapsed32(at);
  if (idle > OFF_MS) { oled_off(); return false; }
  oled_on();
  static uint8_t lvl;  // full brightness at once, a slow fade down to dim
  uint8_t want = idle < DIM_MS ? BRIGHT : DIM;
  if (lvl != want) {
    oled_set_brightness(lvl = lvl < want || lvl - want < 4 ? want : lvl - 4);
    // At the bottom, go past what contrast alone can do: shorter pre-charge, lower VCOMH.
    static bool deep;
    if ((lvl == DIM) != deep) {
      deep = lvl == DIM;
      const uint8_t cmd[] = {0x00, 0xD9, deep ? 0x11 : 0xF1, 0xDB, deep ? 0x00 : 0x20};
      i2c_transmit(OLED_DISPLAY_ADDRESS << 1, cmd, sizeof(cmd), 100);
    }
  }

  static uint16_t frame_at, sec_at;
  if (timer_elapsed(frame_at) < FRAME_MS) return false;
  frame_at = timer_read();
  if (timer_elapsed(sec_at) >= 1000) {
    sec_at += 1000;
    if (now_keys) typed[typed_n++ & 7] = now_keys, now_keys = 0;
    if (typed_n > 15) typed_n -= 8;  // keep the count meaning "at least 8" without overflowing
  }

  static uint8_t L, prev, roll = sizeof ROLL - 1;
  uint8_t now = st.layer < LAYERS ? st.layer : BASE;
  if (now != L) prev = L, L = now, roll = 0;
  else if (roll < sizeof ROLL - 1) roll++;
  dx = (int8_t[]){0, 1, 0, -1}[(timer_read32() / 180000) & 3];

  buf = (uint8_t *)oled_read_raw(0).current_element;
  memset(buf, 0, OLED_MATRIX_SIZE);
  if (is_keyboard_left()) draw_left(L, prev, roll); else draw_right(L, prev, roll);
  // Send only the blocks that changed: compare a hash per block, and poke changed ones dirty.
  static uint16_t sums[OLED_BLOCK_COUNT];
  for (uint8_t b = 0; b < OLED_BLOCK_COUNT; b++) {
    uint8_t *q = buf + b * OLED_BLOCK_SIZE;
    uint16_t s = 0;
    for (uint8_t i = 0; i < OLED_BLOCK_SIZE; i++) s = (s << 1 | s >> 15) ^ q[i];
    if (s != sums[b]) { sums[b] = s; uint8_t v = *q; *q = ~v; oled_write_raw_byte(v, b * OLED_BLOCK_SIZE); }
  }
  return false;
}
#endif

const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM =
    LAYOUT(
        'L', 'L', 'L', 'L', 'L', 'L',            'R', 'R', 'R', 'R', 'R', 'R', 
        'L', 'L', 'L', 'L', 'L', 'L',            'R', 'R', 'R', 'R', 'R', 'R', 
        'L', 'L', 'L', 'L', 'L', 'L',            'R', 'R', 'R', 'R', 'R', 'R', 
        'L', 'L', 'L', 'L', 'L', 'L', 'L',  'R', 'R', 'R', 'R', 'R', 'R', 'R', 
                       'L', 'L', 'L', 'L',  'R', 'R', 'R', 'R'
    );