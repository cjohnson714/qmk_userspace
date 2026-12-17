// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.
#include QMK_KEYBOARD_H

#include "transactions.h"
#include "i2c_master.h"
#include "oled_art.h"

// Two 128x32 screens, one composition, set in Inter. They are mounted on end; all type runs along
// their long side, like the spine of a book, the same on both.
// One typeface in two sizes, one baseline across both screens. The left screen names the layer (a
// held one after a moment's hold); the right one shows your speed. Only what is out of the ordinary
// gets a word (a note on the right), and a locked layer's name ends in a full stop. Every frame is
// drawn whole; only blocks that changed go over I2C.

enum layers { BASE, TAP, WOW, NAV, MOUSE, NUM, SYM, FUN, LAYERS };  // manna-harbour_miryoku.h's order
extern bool socd_pref;
extern uint8_t locked_layer;  // in manna-harbour_miryoku.c: the held layer kept on, 0 = none

#define BRIGHT 128
#define DIM 0               // after 30 s idle: as low as the panel goes
#define DIM_MS 30000
#define OFF_MS 300000       // dark after 5 min idle
// A screen dims after a minute with nothing new, even while typing: text held bright for hours burns
// into the panel. With no notes the right screen stays bright, since its number keeps changing.
// SMOOTH_SCREENS (users/cjohnson714/rules.mk, both boards; leave it out for the old 33 fps): twice the frames, every move the same length
// and on the same curve, only drawn in finer steps. A full frame takes the panel's bus about 13 ms.
#ifdef SMOOTH_SCREENS
#define FRAME_MS 16         // at most 62 fps
#define STILL_FRAMES 3750   // a minute
#define HOLD_FRAMES 15      // a held layer shows after this many frames held (about 250 ms)
#define SPEED_EASE 8        // the speed closes 1/8 of the gap a frame (same pace as 1/4 at 33 fps)
#define FADE_SHIFT 4        // dimming takes a 16th of the way a frame (same pace as an 8th at 33 fps)
#else
#define FRAME_MS 30         // at most 33 fps (fewer if the panel's bus can't keep up): transitions glide
#define STILL_FRAMES 2000   // a minute
#define HOLD_FRAMES 8       // a held layer shows after this many frames held (about 250 ms)
#define SPEED_EASE 4
#define FADE_SHIFT 3
#endif

// What the right half (USB) sends the left half.
typedef struct { uint8_t layer, base, leds, taps, lock; bool ac, sc, cw, socd; } status_t;
static status_t st;
static void status_recv(uint8_t in_len, const void *in, uint8_t out_len, void *out) { memcpy(&st, in, sizeof(st)); }
void keymap_post_init(void) { transaction_register_rpc(USER_SYNC_TOGGLES, status_recv); }

// Typing speed, counted on the right half (it sees every key). Only seconds in which you typed count,
// so the number holds while you stop to think or look down, and settles at your real pace.
static uint8_t taps, now_keys, typed[8], typed_n;
void keymap_on_press(void) {  // called from process_record_user
  taps++;
  if (now_keys < 255) now_keys++;
}

#ifdef GAME_FOCUS_ENABLE
void game_focus_task(void);  // users/cjohnson714/game_focus.c, RP2040 only
#endif

void housekeeping_task_user(void) {
  if (!is_keyboard_master()) return;
#ifdef GAME_FOCUS_ENABLE
  game_focus_task();
#endif
  static status_t sent;
  static uint16_t last;
  status_t now = {get_highest_layer(layer_state | default_layer_state), get_highest_layer(default_layer_state), host_keyboard_led_state().raw,
                  taps, locked_layer, autocorrect_is_enabled(), is_sentence_case_on(), is_caps_word_on(), socd_pref};
  st = now;
  // send on change, and every half second in case the left half was replugged
  if (memcmp(&now, &sent, sizeof(now)) || timer_elapsed(last) > 500) {
    if (transaction_rpc_send(USER_SYNC_TOGGLES, sizeof(now), &now)) { sent = now; last = timer_read(); }
  }
}

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
  return is_keyboard_left() ? rotation : OLED_ROTATION_180;  // the right screen is mounted upside down
}

// ---- drawing ---------------------------------------------------------------
static uint8_t buf[OLED_MATRIX_SIZE];  // the frame (QMK keeps its own copy: what the panel should show)
static int8_t dx;  // shifts everything a pixel now and then, so nothing burns in
static void col(uint8_t x, int8_t y, uint8_t b) {  // 8 pixels down from (x, y), clipped to the screen
  x += dx;  // off the left edge wraps past 127, so it clips too
  if (x > 127 || y < -7 || y > 31) return;
  int8_t p = y >> 3;
  for (uint16_t v = (uint16_t)b << (y & 7); v; v >>= 8, p++)
    if ((uint8_t)p < 4) buf[p * 128 + x] |= (uint8_t)v;
}

static uint8_t glyph(const glyph_t *t, const uint8_t *bits, uint8_t g, uint8_t x, int8_t y) {  // pen at x; returns the advance
  const uint8_t *s = bits + pgm_read_word(&t[g].at);
  int8_t lp = pgm_read_byte(&t[g].lsb);  // left bearing * 4 + byte-rows - 2
  uint8_t pages = 2 + (lp & 3);
  x += lp >> 2;
  for (uint8_t w = pgm_read_byte(&t[g].w); w--; x++)
    for (uint8_t p = 0; p < pages; p++) col(x, y + 8 * p, pgm_read_byte(s++));
  return pgm_read_byte(&t[g].adv);
}
// A run of type: (glyph, pen x) pairs i to end, set from x, spaced and kerned as the typeface intends.
static void typeset(const glyph_t *t, const uint8_t *bits, const uint8_t *pairs, uint8_t i, uint8_t end, uint8_t x, int8_t y) {
  for (; i < end; i++) glyph(t, bits, pgm_read_byte(&pairs[2 * i]), x + pgm_read_byte(&pairs[2 * i + 1]), y);
}

// One baseline for both screens: BIG capitals centred on the 32 rows, descenders hanging below.
#define TOP ((32 - BIG_CAP) / 2)
#define BASELINE (TOP + BIG_CAP - 1)

// ROLL: an ease-out over about 200 ms, a page (32 rows) to 0. A new name glides up into place and
// settles; the full stop and the notes come in on the same curve. STEPS: frames from start to rest.
#ifdef SMOOTH_SCREENS
static const uint8_t ROLL[] = {32, 27, 22, 18, 14, 11, 8, 6, 4, 2, 1, 0, 0};  // 32 * (1 - t)^2 in 12 steps, rounded
#else
static const uint8_t ROLL[] = {32, 22, 13, 7, 4, 1, 0};
#endif
#define STEPS (sizeof ROLL - 1)

// Left screen: the name, and a full stop after it while the layer is locked: the layer stops there.
// The stop rises onto the baseline, and stays with its own name as it goes.
static uint8_t dot, dot_l;  // 0 (gone) .. STEPS (in place); the layer it belongs to
static void title(uint8_t l, int8_t y) {
  typeset(BIG, BIG_BITS, WORD_PAIRS, pgm_read_byte(&WORD_AT[l]), pgm_read_byte(&WORD_AT[l + 1]), 1, y + TOP);
  if (dot && l == dot_l) glyph(BIG, BIG_BITS, BIG_DOT, 1 + pgm_read_byte(&WORD_DOT[l]), y + TOP + ROLL[dot] / 4);
}

// Right screen: the speed, and notes only for what is out of the ordinary. AC and SC are normally
// on, and normally paused in games; SOCD is normally on; Caps Word and Caps Lock are normally off. A
// note slides in from the left edge on the baseline (a second one above it) and back out when things
// are normal again; nothing is said while they are.
enum { NONE = 255 };  // the NOTE_* names come from export.py, with the notes themselves
static uint8_t note[3], seen[3];  // per kind (caps, SOCD, AC/SC): its note, and 0 (gone) .. STEPS (in place)
static bool tick(void) {  // true while the full stop or a note is moving
  bool moved = false;
  if (st.lock) dot_l = st.lock;
  if (st.lock ? dot < STEPS : dot > 0) dot += st.lock ? 1 : -1, moved = true;
  bool game = st.base == TAP || st.base == WOW;
  uint8_t odd = (st.ac == game) | (st.sc == game) << 1;  // bit 0: AC is unusual here, bit 1: SC
  uint8_t now[] = {st.leds & 2 ? NOTE_CAPS_LOCK : st.cw ? NOTE_CAPS_WORD : NONE, st.socd ? NONE : NOTE_SOCD_OFF,
                   odd ? (game ? NOTE_AC_ON : NOTE_AC_OFF) + odd - 1 : NONE};
  for (uint8_t k = 0; k < 3; k++) {
    bool on = now[k] != NONE;
    if (on) note[k] = now[k];  // kept while it slides out
    if (on ? seen[k] < STEPS : seen[k] > 0) seen[k] += on ? 1 : -1, moved = true;
  }
  return moved;
}

static uint16_t shown;  // the speed on screen, x16, easing toward the real one

// The left screen names the layer, held ones too; the right one shows your speed. A new name rises
// from the bottom edge and pushes the old one off the top.
static void draw(uint8_t L, uint8_t prev, uint8_t roll, bool right) {
  if (right) {
    uint16_t n = (shown + 8) >> 4;  // the figure, flush right; digits are BIG glyphs 0-9
    if (n > 399) n = 399;  // 33 presses a second for 8 s; past it the figure would touch a note
    uint8_t d[3], k = 0, w = 0;
    do d[k] = n % 10, w += pgm_read_byte(&BIG[d[k]].adv), k++; while (n /= 10);
    for (uint8_t x = 127 - w; k--;) x += glyph(BIG, BIG_BITS, d[k], x, TOP);
    int8_t y = BASELINE - SMALL_CAP + 1;
    // ponytail: two lines; a third note waits until one clears. Beside "Caps word" the figure leaves 2 px
    // at 2xx wpm and 1 px at 3xx
    for (uint8_t i = 0; i < 3 && y > 0; i++)
      if (seen[i]) typeset(SMALL, SMALL_BITS, NOTE_PAIRS, pgm_read_byte(&NOTE_AT[note[i]]), pgm_read_byte(&NOTE_AT[note[i] + 1]), 1 - ROLL[seen[i]] * 3, y), y -= 13;
    return;
  }
  int8_t y = ROLL[roll];
  title(L, y);
  if (y) title(prev, y - 32);
}

extern OLED_BLOCK_TYPE oled_dirty;  // QMK's oled_driver.c: the blocks not yet sent to the panel

bool oled_task_user(void) {
  // how long since a key was pressed (the left half counts the right half's key presses)
  static uint8_t taps_seen;
  static uint32_t at;
  if (st.taps != taps_seen) taps_seen = st.taps, at = timer_read32();
  uint32_t idle = is_keyboard_master() ? last_input_activity_elapsed() : timer_elapsed32(at);
  if (idle > OFF_MS) { oled_off(); return false; }
  oled_on();
  // A new frame waits until the panel has all of the last one. QMK sends one block a main loop, top
  // rows first: when frames came faster than that, the top kept jumping the queue and the bottom rows
  // froze mid-slide (sticky pixels). Frames now come as fast as the bus allows, at most one per FRAME_MS.
  static uint16_t frame_at, sec_at;
  if (timer_elapsed(frame_at) < FRAME_MS || oled_dirty) return false;
  frame_at = timer_read();
  static uint8_t lvl;  // full brightness at once; down to dim, a little of the way each frame (under a second)
  static uint16_t still;  // frames since anything new: a name, the full stop, a note
  bool fixed = is_keyboard_left() || (seen[0] | seen[1] | seen[2]);  // text that could burn in is up
  uint8_t want = idle < DIM_MS && (!fixed || still < STILL_FRAMES) ? BRIGHT : DIM;
  if (lvl != want) {
    oled_set_brightness(lvl = lvl < want ? want : lvl - ((lvl - want + (1 << FADE_SHIFT) - 1) >> FADE_SHIFT));  // eases out, lands exactly
    // At the bottom, go past what contrast alone can do: shorter pre-charge, lower VCOMH.
    static bool deep;
    if ((lvl == DIM) != deep) {
      deep = lvl == DIM;
      static const uint8_t PROGMEM cmd[2][5] = {{0x00, 0xD9, 0xF1, 0xDB, 0x20}, {0x00, 0xD9, 0x11, 0xDB, 0x00}};
      i2c_transmit_P(OLED_DISPLAY_ADDRESS << 1, cmd[deep], 5, 100);
    }
  }
  if (timer_elapsed(sec_at) >= 1000) {
    sec_at += 1000;
    if (now_keys) typed[typed_n++ & 7] = now_keys, now_keys = 0;
    if (typed_n > 15) typed_n -= 8;  // keep the count meaning "at least 8" without overflowing
  }

  // A held layer shows once it has been held a moment, so a quick symbol or arrow mid-word leaves the
  // screen alone; typing layers show at once, and so does letting go.
  static uint8_t L, prev, roll = STEPS, next, held;
  uint8_t now = st.layer < LAYERS ? st.layer : BASE;
  if (now != next) next = now, held = 0; else if (held < HOLD_FRAMES) held++;
  if (now != L && (now < NAV || held == HOLD_FRAMES)) prev = L, L = now, roll = 0;
  else if (roll < STEPS) roll++;
  dx = (int8_t[]){0, 1, 0, -1}[(timer_read32() >> 18) & 3];

  memset(buf, 0, sizeof buf);
  bool right = !is_keyboard_left();
  if (right) {  // ease the speed toward the last 8 seconds of typing
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 8; i++) sum += typed[i];
    uint8_t n = typed_n < 8 ? typed_n : 8;
    uint16_t want = n ? sum * 12 / n * 16 : 0;  // presses a second -> words a minute (5 presses a word)
    shown += ((int16_t)(want - shown)) / SPEED_EASE;
  }
  if (tick() || roll < STEPS) still = 0;  // anything new: full brightness at once
  else if (still < STILL_FRAMES) still++;
  draw(L, prev, roll, right);
  // QMK compares every byte and sends only the blocks that changed. ponytail: a second 512-byte frame
  // (RAM: 1.7 of 2.5 KB) instead of a checksum per block, which cost flash and could miss a change.
  oled_write_raw((const char *)buf, sizeof buf);
  return false;
}

// Chordal Hold: which hand a key is on. The left half's matrix rows come first.
char chordal_hold_handedness(keypos_t key) { return key.row < MATRIX_ROWS / 2 ? 'L' : 'R'; }
