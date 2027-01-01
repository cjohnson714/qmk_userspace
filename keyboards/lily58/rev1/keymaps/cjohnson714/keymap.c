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
// Moves run on the clock, not on frames: each one takes MOVE_MS on the same curve however often a
// frame is drawn, so a busy moment costs steps, never pace. Frames come as fast as the panel's bus
// allows, up to one per FRAME_MS (config.h runs the bus at 1 MHz on the RP2040 and 800 kHz on the Pro
// Micro, above the panel's rated 400 kHz: a full frame then takes about 5 or 7 ms instead of 13).
#define FRAME_MS 8          // at most 125 fps
#define STILL_MS 60000      // a minute
#define HOLD_MS 250         // a held layer shows once held this long
#define SPEED_EASE 16       // the speed closes 1/16 of the gap a frame
#define FADE_SHIFT 5        // dimming takes a 32nd of the way a frame

// What the right half (USB) sends the left half.
typedef struct { uint8_t layer, base, leds, taps, lock; bool ac, sc, cw, socd; } status_t;
static status_t st;
static void status_recv(uint8_t in_len, const void *in, uint8_t out_len, void *out) { if (in_len == sizeof(st)) memcpy(&st, in, sizeof(st)); }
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
#ifndef __AVR__  // tiny.S draws into it too
static
#endif
uint8_t buf[OLED_MATRIX_SIZE];  // the frame (QMK keeps its own copy: what the panel should show)
static int8_t dx;  // shifts everything a pixel now and then, so nothing burns in
#ifndef __AVR__
static void col(uint8_t x, int8_t y, uint8_t b) {  // 8 pixels down from (x, y), clipped to the screen
  x += dx;  // off the left edge wraps past 127, so it clips too
  if (x > 127 || y < -7 || y > 31) return;
  int8_t p = y >> 3;
  for (uint16_t v = (uint16_t)b << (y & 7); v; v >>= 8, p++)
    if ((uint8_t)p < 4) buf[p * 128 + x] |= (uint8_t)v;
}

static uint8_t glyph(const glyph_t *t, const uint8_t *idx, uint8_t g, uint8_t x, int8_t y) {  // pen at x; returns the advance
  for (uint8_t i = 0; i < g; i++) idx += pgm_read_byte(&t[i].w);
  int8_t lp = pgm_read_byte(&t[g].lsb);  // left bearing * 4 + byte-rows - 2
  uint8_t pages = 2 + (lp & 3);
  const uint8_t *cols = COLS + pgm_read_word(&COLS_AT[pages - 2]);
  x += lp >> 2;
  for (uint8_t w = pgm_read_byte(&t[g].w); w--; x++) {
    const uint8_t *s = cols + pgm_read_byte(idx++) * pages;
    for (uint8_t p = 0; p < pages; p++) col(x, y + 8 * p, pgm_read_byte(s++));
  }
  return pgm_read_byte(&t[g].adv);
}
// A run of type: 1 packed byte per letter (((kern+1)<<shift)|glyph), from i to end, spaced and kerned.
static void typeset(const glyph_t *t, const uint8_t *idx, const uint8_t *runs, uint8_t i, uint8_t end, uint8_t x, int8_t y, uint8_t shift) {
  uint8_t mask = (1u << shift) - 1;
  for (; i < end; i++) {
    uint8_t b = pgm_read_byte(&runs[i]);
    x += (int8_t)(b >> shift) - 1;
    x += glyph(t, idx, b & mask, x, y);
  }
}
#else
// The Pro Micro keeps its letters as outlines and fills them with ink as it draws: users/cjohnson714/tiny.S.
uint8_t draw_letter(uint8_t letter, uint8_t x, int8_t y);  // returns the pen after it
#define glyph(font, idx, g, x, y) draw_letter((font) + (g), dx + (x), y)
static void typeset(uint8_t font, const uint8_t *idx, const uint8_t *runs, uint8_t i, uint8_t end, uint8_t x, int8_t y, uint8_t shift) {
  uint8_t mask = (1u << shift) - 1;
  x += dx;
  for (; i < end; i++) {
    uint8_t b = pgm_read_byte(&runs[i]);
    x = draw_letter((b & mask) + font, x + (int8_t)(b >> shift) - 1, y);
  }
}
#endif

// One baseline for both screens: BIG capitals centred on the 32 rows, descenders hanging below.
#define TOP ((32 - BIG_CAP) / 2)
#define BASELINE (TOP + BIG_CAP - 1)

// A move (a new name, the full stop, a note) lasts MOVE_MS: quick to start, then a long, even slowing
// into place, with nothing past the mark. rows(t) is how far it still has to go t ms in,
// 32 * (1 - t / MOVE_MS)^3, a page (32 rows) down to 0. step(): t a frame later, dt ms on.
#define MOVE_MS 250
static __attribute__((noinline)) uint8_t rows(uint8_t t) {
  uint8_t r = MOVE_MS - t;
  uint8_t u = (uint16_t)r * r >> 8, v = (uint16_t)u * r >> 8;  // r^3 / 65536, up to 238
  return (uint16_t)v * 35 >> 8;  // 32 at the start
}
static __attribute__((noinline)) uint8_t step(uint8_t t, bool in, uint8_t dt) { return in ? (t + dt < MOVE_MS ? t + dt : MOVE_MS) : (t > dt ? t - dt : 0); }

// Left screen: the name, and a full stop after it while the layer is locked: the layer stops there.
// The stop rises onto the baseline, and stays with its own name as it goes.
static uint8_t dot, dot_l;  // 0 (gone) .. MOVE_MS (in place); the layer it belongs to
static void title(uint8_t l, int8_t y) {
  typeset(BIG, BIG_IDX, WORD_RUNS, pgm_read_byte(&WORD_AT[l]), pgm_read_byte(&WORD_AT[l + 1]), 1, y + TOP, 6);
  if (dot && l == dot_l) glyph(BIG, BIG_IDX, BIG_DOT, 1 + pgm_read_byte(&WORD_DOT[l]), y + TOP + rows(dot) / 4);
}

// Right screen: the speed, and notes only for what is out of the ordinary. AC and SC are normally
// on, and normally paused in games; SOCD is normally on; Caps Word and Caps Lock are normally off. A
// note slides in from the left edge on the baseline (a second one above it) and back out when things
// are normal again; nothing is said while they are.
enum { NONE = 255 };  // the NOTE_* names come from export.py, with the notes themselves
static uint8_t note[3], seen[3];  // per kind (caps, SOCD, AC/SC): its note, and 0 (gone) .. MOVE_MS (in place)
static bool tick(uint8_t dt) {  // true while the full stop or a note is moving
  bool moved = false;
  if (st.lock) dot_l = st.lock;
  if (st.lock ? dot < MOVE_MS : dot > 0) dot = step(dot, st.lock, dt), moved = true;
  bool game = st.base == TAP || st.base == WOW;
  uint8_t odd = (st.ac == game) | (st.sc == game) << 1;  // bit 0: AC is unusual here, bit 1: SC
  uint8_t now[] = {st.leds & 2 ? NOTE_CAPS_LOCK : st.cw ? NOTE_CAPS_WORD : NONE, st.socd ? NONE : NOTE_SOCD_OFF,
                   odd ? (game ? NOTE_AC_ON : NOTE_AC_OFF) + odd - 1 : NONE};
  for (uint8_t k = 0; k < 3; k++) {
    bool on = now[k] != NONE;
    if (on) note[k] = now[k];  // kept while it slides out
    if (on ? seen[k] < MOVE_MS : seen[k] > 0) seen[k] = step(seen[k], on, dt), moved = true;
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
#ifdef __AVR__
    do d[k] = n % 10, w += pgm_read_byte(&DIGIT_ADV[d[k]]), k++; while (n /= 10);
    for (uint8_t x = 127 + dx - w; k--;) x = draw_letter(d[k], x, TOP);
#else
    do d[k] = n % 10, w += pgm_read_byte(&BIG[d[k]].adv), k++; while (n /= 10);
    for (uint8_t x = 127 - w; k--;) x += glyph(BIG, BIG_IDX, d[k], x, TOP);
#endif
    int8_t y = BASELINE - SMALL_CAP + 1;
    // ponytail: two lines; a third note waits until one clears. Beside "Caps word" the figure leaves 2 px
    // at 2xx wpm and 1 px at 3xx
    for (uint8_t i = 0; i < 3 && y > 0; i++)
      if (seen[i]) typeset(SMALL, SMALL_IDX, NOTE_RUNS, pgm_read_byte(&NOTE_AT[note[i]]), pgm_read_byte(&NOTE_AT[note[i] + 1]), 1 - rows(seen[i]) * 3, y, 5), y -= 13;
    return;
  }
  int8_t y = rows(roll);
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
  static bool paused, woke;  // typing again after a pause counts as something new
  if (idle >= DIM_MS) paused = true;
  else if (paused) paused = false, woke = true;
  if (idle > OFF_MS) { oled_off(); return false; }
  oled_on();
  // A new frame waits until the panel has all of the last one. QMK sends one block a main loop, top
  // rows first: when frames came faster than that, the top kept jumping the queue and the bottom rows
  // froze mid-slide (sticky pixels). Frames now come as fast as the bus allows, at most one per FRAME_MS.
  static uint16_t frame_at, sec_at;
  uint16_t ms = timer_elapsed(frame_at);
  if (ms < FRAME_MS || oled_dirty) return false;
  frame_at = timer_read();
  uint8_t dt = ms < 40 ? ms : 40;  // ms since the last frame; after a pause, a move starts from its start
  static uint8_t lvl;  // full brightness at once; down to dim, a little of the way each frame (under a second)
  static uint16_t still;  // ms since anything new: a name, the full stop, a note
  bool fixed = is_keyboard_left() || (seen[0] | seen[1] | seen[2]);  // text that could burn in is up
  uint8_t want = idle < DIM_MS && (!fixed || still < STILL_MS) ? BRIGHT : DIM;
  if (lvl != want) {  // up in about 150 ms (a soft wake, not a snap), down over most of a second; both ease out
    oled_set_brightness(lvl = lvl < want ? lvl + ((want - lvl + 7) >> 3) : lvl - ((lvl - want + (1 << FADE_SHIFT) - 1) >> FADE_SHIFT));
  }
  // At the bottom, go past what contrast alone can do: shorter pre-charge, lower VCOMH.
  // Checked every frame, so a write the bus drops is tried again.
  static bool deep;
  if ((lvl == DIM) != deep) {
    static const uint8_t PROGMEM cmd[2][5] = {{0x00, 0xD9, 0xF1, 0xDB, 0x20}, {0x00, 0xD9, 0x11, 0xDB, 0x00}};
    if (i2c_transmit_P(OLED_DISPLAY_ADDRESS << 1, cmd[!deep], 5, 100) == I2C_STATUS_SUCCESS) deep = !deep;
  }
  if (timer_elapsed(sec_at) >= 1000) {
    sec_at = timer_read();  // from now: no catch-up burst after the screens were off
    if (now_keys) typed[typed_n++ & 7] = now_keys, now_keys = 0;
    if (typed_n > 15) typed_n -= 8;  // keep the count meaning "at least 8" without overflowing
  }

  // A held layer shows once it has been held a moment, so a quick symbol or arrow mid-word leaves the
  // screen alone; typing layers show at once, and so does letting go.
  static uint8_t L, prev, roll = MOVE_MS, next, held;  // roll: ms into the move; held: ms held
  uint8_t now = st.layer < LAYERS ? st.layer : BASE;
  if (now != next) next = now, held = 0; else held = held + dt < HOLD_MS ? held + dt : HOLD_MS;
  if (now != L && (now < NAV || held == HOLD_MS)) prev = L, L = now, roll = 0;
  else roll = step(roll, true, dt);
  uint8_t phase = (timer_read32() >> 18) & 3;  // 0, 1, 0, -1
  dx = (phase & 1) * (1 - (int8_t)(phase & 2));

#ifndef __AVR__
  memset(buf, 0, sizeof buf);
#endif
  bool right = !is_keyboard_left();
  if (right) {  // ease the speed toward the last 8 seconds of typing
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 8; i++) sum += typed[i];
    uint8_t n = typed_n < 8 ? typed_n : 8;
    uint16_t want = n ? sum * 12 / n * 16 : 0;  // presses a second -> words a minute (5 presses a word)
    shown += ((int16_t)(want - shown)) / SPEED_EASE;
  }
  if (tick(dt) || roll < MOVE_MS || woke) still = 0, woke = false;  // anything new: full brightness at once
  else if (still < STILL_MS) still += dt;
#ifdef __AVR__
  // A frame where nothing moved would come out the same, so skip it. That leaves the Pro Micro time to unpack
  // its letters: screens and keys keep the pace they had.
  static uint8_t drawn[14];
  uint8_t frame[14] = {L, prev, roll, dx, dot, dot_l, seen[0], seen[1], seen[2], note[0], note[1], note[2], (shown + 8) >> 4, (shown + 8) >> 12};
  if (!memcmp(frame, drawn, sizeof frame)) return false;
  memcpy(drawn, frame, sizeof frame);
  memset(buf, 0, sizeof buf);
#endif
  draw(L, prev, roll, right);
  // QMK compares every byte and sends only the blocks that changed. ponytail: a second 512-byte frame
  // (RAM: 1.7 of 2.5 KB) instead of a checksum per block, which cost flash and could miss a change.
  oled_write_raw((const char *)buf, sizeof buf);
  return false;
}

// Chordal Hold: which hand a key is on. The left half's matrix rows come first.
char chordal_hold_handedness(keypos_t key) { return key.row < MATRIX_ROWS / 2 ? 'L' : 'R'; }
