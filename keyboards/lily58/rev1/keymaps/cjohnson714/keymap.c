// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.
#include QMK_KEYBOARD_H

#ifdef OLED_ENABLE
#include "transactions.h"
#include "i2c_master.h"
#include "oled_art.h"

// Two 128x32 screens, one composition. Left: the layer, set large. Right: typing speed, set large.
// Each screen is a hero word over a quiet row of four slots, one per home-row mod, in the order your
// fingers hold them on that hand. A held mod rises into its slot; an idle slot is a single dot.
// Every frame is drawn whole into the screen buffer; only blocks that changed go over I2C.

enum layers { BASE, TAP, BUTTON, NAV, MOUSE, NUM, SYM, FUN, WOW };  // same order as MIRYOKU_LAYER_LIST
extern bool socd_cleaner_enabled;

#define BRIGHT 128
#define DIM 0               // after 30 s idle: as low as the panel goes
#define DIM_MS 30000
#define OFF_MS 300000       // dark after 5 min idle
#define FRAME_MS 40         // 25 fps: smooth enough for the type to glide

// What the right half (USB) sends the left half.
typedef struct { uint8_t layer, leds, mods, taps; bool ac, sc, cw, socd; } status_t;
static status_t st;
static bool got;
static void status_recv(uint8_t in_len, const void *in, uint8_t out_len, void *out) { memcpy(&st, in, sizeof(st)), got = true; }
void keymap_post_init(void) { transaction_register_rpc(USER_SYNC_TOGGLES, status_recv); }

// Typing speed, counted on the right half (it sees every key): presses in each of the last 32 seconds.
static uint8_t taps, hist[32], sec;
void keymap_on_press(uint16_t keycode, keyrecord_t *record) {  // called from process_record_user
  (void)keycode, (void)record;
  taps++;
  if (hist[sec & 31] < 255) hist[sec & 31]++;
}

void housekeeping_task_user(void) {
  if (!is_keyboard_master()) return;
  static status_t sent;
  static uint32_t last = 0;
  status_t now = {get_highest_layer(layer_state | default_layer_state), host_keyboard_led_state().raw,
                  get_mods() | get_oneshot_mods(), taps, autocorrect_is_enabled(), is_sentence_case_on(), is_caps_word_on(), socd_cleaner_enabled};
  st = now, got = true;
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

static uint8_t glyph(uint8_t g, uint8_t x, int8_t y) {  // a hero glyph with its pen at x; returns the advance
  const uint8_t *s = HERO_BITS + 3 * pgm_read_word(&HERO[g].at);
  x += (int8_t)pgm_read_byte(&HERO[g].lsb);
  for (uint8_t w = pgm_read_byte(&HERO[g].w); w--; x++)
    for (uint8_t p = 0; p < 3; p++) col(x, y + 8 * p, pgm_read_byte(s++));
  return pgm_read_byte(&HERO[g].adv);
}

static void word(uint8_t l, int8_t y) {  // a layer name, spaced and kerned as the typeface intends
  for (uint8_t i = pgm_read_byte(&WORD_AT[l]); i < pgm_read_byte(&WORD_AT[l + 1]); i++)
    glyph(pgm_read_byte(&WORD_PAIRS[2 * i]), 1 + pgm_read_byte(&WORD_PAIRS[2 * i + 1]), y);
}

static uint8_t number(uint8_t n) {  // right-aligned to the screen edge, mirroring the layer name; returns its left x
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

// A label at the right edge when on; a single dot when off.
static void flag(const char *s, int8_t y, bool on) {
  if (on) micro(s, 128 - MICRO_W(strlen(s)), y); else col(126, y + 2, 1);
}

// The four mod slots along the bottom edge. order: the mod bits in finger order, packed 2 bits each.
static uint8_t rise[4];  // frames each slot has been held, for the label's rise
static void mods(uint8_t m, uint8_t order) {
  static const char LAB[][4] PROGMEM = {"CTL", "SFT", "ALT", "GUI"};  // bit 0..3 of the mod byte
  m |= m >> 4;  // a mod counts whichever hand holds it
  for (uint8_t i = 0; i < 4; i++, order >>= 2) {
    uint8_t b = order & 3, cx = 16 + 32 * i;
    if (m >> b & 1) {
      char s[4];
      strcpy_P(s, LAB[b]);
      if (rise[i] < 3) rise[i]++;
      micro(s, cx - 5, 30 - rise[i]);  // rises up out of the bottom edge
    } else rise[i] = 0, col(cx, 29, 1);
  }
}
#define ORDER(a, b, c, d) ((a) | (b) << 2 | (c) << 4 | (d) << 6)
enum { CTL, SFT, ALT, GUI };

static const int8_t ROLL[] = {22, 12, 6, 3, 1, 0};  // ease-out: the new name glides up into place

static void draw_left(uint8_t L, uint8_t prev, uint8_t roll) {
  int8_t y = ROLL[roll];
  word(L, y);
  if (y) word(prev, y - 23);
  for (uint8_t x = 0; x < 128; x++) buf[256 + x] &= 0x3F;  // the name lives in rows 0-21 only
  memset(buf + 384, 0, 128);
  if (L == TAP || L == WOW) {
    flag(L == WOW ? "ESDF" : "WASD", 1, true);
    flag("SOCD", 8, st.socd);
  } else {
    bool caps = st.leds & 2;
    flag("AC", 1, st.ac), flag("SC", 8, st.sc), flag(caps ? "CL" : "CW", 15, st.cw || caps);
  }
  mods(st.mods, ORDER(GUI, ALT, CTL, SFT));  // left hand, pinky to index
}

static uint16_t shown;  // the speed on screen, x16, easing toward the real one so digits don't jump
static void draw_right(void) {
  uint8_t sum = 0;
  for (uint8_t i = 0; i < 5; i++) sum += hist[(sec - i) & 31];
  uint16_t want = (uint16_t)sum * 12 / 5 * 16;  // presses in 5 s -> words a minute (5 presses a word)
  shown += ((int16_t)(want - shown)) / 6;
  micro("WPM", number((shown + 8) >> 4) - 15, 12);  // set beside the figure, on its baseline
  for (uint8_t i = 0; i < 30; i++) {  // the last 30 seconds, newest nearest the number
    uint8_t k = hist[(sec - 29 + i) & 31], h = k > 10 ? 16 : k * 3 / 2 + (k > 0);
    for (uint8_t r = 0; r < (h ? h : 1); r++) col(2 * i + 1, 16 - r, 1);
  }
  mods(st.mods, ORDER(SFT, CTL, ALT, GUI));  // right hand, index to pinky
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
  if (timer_elapsed(sec_at) >= 1000) sec_at += 1000, hist[++sec & 31] = 0;

  static uint8_t L, prev, roll = sizeof ROLL - 1;
  uint8_t now = st.layer < 9 ? st.layer : 0;
  if (now != L) prev = L, L = now, roll = 0;
  else if (roll < sizeof ROLL - 1) roll++;
  dx = (int8_t[]){0, 1, 0, -1}[(timer_read32() / 180000) & 3];

  buf = (uint8_t *)oled_read_raw(0).current_element;
  memset(buf, 0, OLED_MATRIX_SIZE);
  if (is_keyboard_left()) draw_left(L, prev, roll); else draw_right();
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