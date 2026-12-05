// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.
#include QMK_KEYBOARD_H

#ifdef OLED_ENABLE
#include "transactions.h"
#include "i2c_master.h"
#include "soft_font.c"
#include "oled_art.h"

// Two screens. Left: status (layer, held mods, toggles). Right: a little night sky.
// Both draw a whole frame into the screen buffer, then only blocks that changed are sent.

enum layers { BASE, TAP, BUTTON, NAV, MOUSE, NUM, SYM, FUN, WOW };  // same order as MIRYOKU_LAYER_LIST
static const char NAMES[][7] PROGMEM = {"Qwerty", "Game", "Button", "Nav", "Window", "Num", "Sym", "Fun", "WoW"};

#define BRIGHT 128          // while typing
#define DIM 0               // after 30 s idle: as low as the panel goes
#define DIM_MS 30000
#define OFF_MS 300000       // dark after 5 min idle

// What the right half (USB) sends the left half.
typedef struct { uint8_t layer, leds, mods, taps; bool ac, sc, cw; } status_t;
static status_t st;
static bool got;  // a real status has arrived (no popup for the first one)
static void status_recv(uint8_t in_len, const void *in, uint8_t out_len, void *out) { memcpy(&st, in, sizeof(st)), got = true; }
void keymap_post_init(void) { transaction_register_rpc(USER_SYNC_TOGGLES, status_recv); }

static uint8_t taps, energy;          // energy: 16 per heart, so a 120 wpm burst (10 keys/s) fills all 8
static struct { uint8_t x, y, age; } sparks[4];
static uint8_t shoot;                 // shooting star position, 0 = none
static uint16_t rng = 0xACE1;
static uint8_t rnd(void) { rng ^= rng << 7; rng ^= rng >> 9; rng ^= rng << 8; return rng; }

void keymap_on_press(uint16_t keycode, keyrecord_t *record) {  // called from process_record_user
  taps++;
  if (energy < 160) energy += 16;
  static uint8_t next;
  sparks[next] = (typeof(sparks[0])){34 + rnd() % 64, 2 + rnd() % 19, 0};
  next = (next + 1) & 3;
  if ((keycode & 0xFF) == KC_ENT && (!IS_QK_LAYER_TAP(keycode) || record->tap.count)) shoot = 34;
}

void housekeeping_task_user(void) {
  if (!is_keyboard_master()) return;
  static status_t sent;
  static uint32_t last = 0;
  status_t now = {get_highest_layer(layer_state | default_layer_state), host_keyboard_led_state().raw,
                  get_mods() | get_oneshot_mods(), taps, autocorrect_is_enabled(), is_sentence_case_on(), is_caps_word_on()};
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

static void col(uint8_t x, int8_t y, uint8_t b, bool clr) {  // 8 pixels down from (x, y); off-screen x wraps and is skipped
  x += dx;
  if (x > 127 || y < -7 || y > 31) return;
  int8_t p = y >> 3;
  for (uint16_t v = (uint16_t)b << (y & 7); v; v >>= 8, p++) {
    if ((uint8_t)p > 3 || !(uint8_t)v) continue;
    uint8_t *q = buf + p * 128 + x;
    *q = clr ? *q & ~(uint8_t)v : *q | (uint8_t)v;
  }
}
static void px(uint8_t x, int8_t y) { col(x, y, 1, false); }
static void blit(uint8_t x, int8_t y, const uint8_t *s, uint8_t w, uint8_t pages, bool clr) {
  for (uint8_t p = 0; p < pages; p++, y += 8)
    for (uint8_t i = 0; i < w; i++) col(x + i, y, pgm_read_byte(s++), clr);
}
static void wipe(uint8_t x, int8_t y, uint8_t w) {  // clears a w x 16 box
  for (uint8_t i = 0; i < w; i++) col(x + i, y, 0xFF, true), col(x + i, y + 8, 0xFF, true);
}
static void spark(uint8_t x, int8_t y, uint8_t lvl) { blit(x - 3, y - 3, SPARKS + 7 * lvl, 7, 1, false); }
static void gem(uint8_t x, int8_t y, uint8_t i) { blit(x, y, GEMS + 9 * i, 9, 1, false); }
static void dots(const uint8_t (*p)[2], uint8_t n) {
  for (; n--; p++) px(1 + pgm_read_byte(&(*p)[0]), 1 + pgm_read_byte(&(*p)[1]));
}
static void text(uint8_t x, int8_t y, const char *s, bool clr) {
  for (; *s; s++, x += 6)
    if (*s != ' ') blit(x, y, font + (*s - 'A') * 6, 6, 1, clr);
}

// Big letters, smoothed with Scale2x / Scale3x so they look round instead of blocky.
static void big(uint8_t x, int8_t y, const char *s, uint8_t k) {
  for (; *s; s++, x += 6 * k) {
    if (*s == ' ') continue;
    uint8_t c[8] = {0};  // glyph columns with a blank one each side
    memcpy_P(c + 1, font + (*s - 'A') * 6, 6);
    for (uint8_t i = 1; i < 7; i++) {
      uint16_t l = c[i - 1] << 1, m = c[i] << 1, r = c[i + 1] << 1;  // bits 0..2: the rows above, at and below
      for (uint8_t j = 0; j < 7; j++, l >>= 1, m >>= 1, r >>= 1) {
        bool D = l >> 1 & 1, B = m & 1, E = m >> 1 & 1, H = m >> 2 & 1, F = r >> 1 & 1;
        bool e[9] = {E, E, E, E, E, E, E, E, E};  // 3x3 result; 2x uses the corners
        if (B != H && D != F) {
          e[0] = D == B ? D : E, e[2] = B == F ? F : E, e[6] = D == H ? D : E, e[8] = H == F ? F : E;
        }
        for (uint8_t v = 0; v < k; v++)
          for (uint8_t u = 0; u < k; u++)
            if (e[k == 3 ? v * 3 + u : v * 6 + u * 2]) px(x + (i - 1) * k + u, y + j * k + v);
      }
    }
  }
}

static void pill(uint8_t x, const char *s, bool on, uint8_t w) {  // a rounded label, filled when on
  for (uint8_t i = 1; i < w - 1; i++) col(x + i, 22, on ? 0xFF : 0x01, false), col(x + i, 30, on ? 0x03 : 0x02, false);
  col(x, 23, 0xFF, false), col(x + w - 1, 23, 0xFF, false);
  text(x + (w - 6 * strlen(s) + 1) / 2, 24, s, on);
}

static const uint8_t TWINKLE[] = {3, 2, 1, 2}, STAR_A[] = {0, 1, 2, 1, 0, 0}, STAR_B[] = {0, 1, 0, 0};

// ---- screens ----------------------------------------------------------------
static uint8_t tick, popup, popup_which;

static void draw_left(void) {
  uint8_t L = st.layer < 9 ? st.layer : 0;
  char name[7];
  if (popup) {
    const char *w = popup_which ? (st.sc ? "SC ON" : "SC OFF") : (st.ac ? "AC ON" : "AC OFF");
    uint8_t wd = 3 * (6 * strlen(w) - 1), x0 = (128 - wd) / 2, x1 = x0 + wd;
    big(x0, 0, w, 3);
    const char *cap = popup_which ? "sentence case" : "autocorrect";
    text((129 - 6 * strlen(cap)) / 2, 24, cap, false);
    uint8_t t = 15 - popup;
    for (uint8_t i = 0; i < 4; i++)
      spark(i < 2 ? x0 - 7 - 5 * i : x1 + 6 + 5 * (i - 2), 4 + 10 * (i & 1) + (i >> 1), t < 3 ? t + 1 : t < 5 ? 3 : TWINKLE[(i + t) & 3]);
    gem(12, 24, 0), gem(109, 24, 0);
    return;
  }
  blit(1, 0, ICONS + 32 * L, 16, 2, false);
  strcpy_P(name, NAMES[L]);
  big(22, 1, name, 2);
  spark(123, 4, TWINKLE[(tick >> 1) & 3]);
  for (uint8_t x = 0; x < 128; x++) {  // the drifting dotted ribbon
    uint8_t t = (x + tick) % 20;
    if (((x + tick) & 1) == 0) px(x, 18 + (t >= 2 && t <= 8) - (t >= 12 && t <= 18));
  }
  uint8_t m = st.mods | st.mods >> 4;  // fold right-hand mods onto left: bits are Ctrl, Shift, Alt, Win
  gem(1, 24, !(m & 2)), gem(11, 24, 2 + !(m & 1)), gem(21, 24, 4 + !(m & 4)), gem(31, 24, 6 + !(m & 8));
  if (L == TAP || L == WOW) {
    pill(62, "SOCD", L == WOW, 31), pill(96, L == WOW ? "ESDF" : "WASD", true, 31);
  } else {
    bool caps = st.leds & 2;
    pill(56, "AC", st.ac, 21), pill(80, "SC", st.sc, 21), pill(104, caps ? "CL" : "CW", st.cw || caps, 23);
  }
}

static void draw_right(bool awake) {
  blit(1, 1, MOON, 30, 4, false);
  if (awake) dots(EYES_OPEN, 5);
  else dots(EYES_SHUT, 4), text(26, 2, "z", false), text(32, -2, "z", false);
  dots(CHEEKS, 7);
  for (uint8_t i = 0; i < 12; i++) {
    uint8_t t = tick >> 1, lvl = i % 3 ? STAR_A[(t + i * 7) % 6] : STAR_B[(t + i) & 3];
    spark(pgm_read_byte(&STARS[i][0]), pgm_read_byte(&STARS[i][1]), lvl);
  }
  wipe(100, 0, 21);
  blit(101, 1, SATURN, 19, 2, false);
  for (uint8_t i = 0; i < 4; i++)
    if (sparks[i].age < 4) blit(sparks[i].x - 3, sparks[i].y - 3, SPARKS + 21, 7, 1, true), spark(sparks[i].x, sparks[i].y, 3 - sparks[i].age);
  if (shoot) {
    int8_t hy = 2 + (shoot - 34) / 8;
    for (uint8_t k = 0; k < 14; k++) if (k < 6 || !(k & 1)) px(shoot - k, hy - k / 3);
    spark(shoot, hy, 2);
  }
  wipe(36, 23, 92);
  for (uint8_t i = 0; i < 8; i++) gem(38 + i * 11, 25, i < energy / 16 ? 0 : 1);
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

  static uint16_t tick_at;
  static status_t drawn;
  static bool first = true, ready;
  bool ticked = timer_elapsed(tick_at) >= 100;
  if (ticked) {
    tick_at = timer_read(), tick++;
    energy -= (energy + 7) / 8;
    for (uint8_t i = 0; i < 4; i++) if (sparks[i].age < 4) sparks[i].age++;
    if (shoot && (shoot += 8) > 132) shoot = 0;
    if (popup) popup--;
  }
  if (got && !ready) drawn = st, ready = true;
  if (ready && st.ac != drawn.ac) popup = 15, popup_which = 0;
  if (ready && st.sc != drawn.sc) popup = 15, popup_which = 1;
  if (!ticked && !first && !memcmp(&st, &drawn, sizeof(st))) return false;
  drawn = st, first = false;
  dx = (int8_t[]){0, 1, 0, -1}[(timer_read32() / 180000) & 3];

  buf = (uint8_t *)oled_read_raw(0).current_element;
  memset(buf, 0, OLED_MATRIX_SIZE);
  if (is_keyboard_left()) draw_left(); else draw_right(idle < DIM_MS);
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