// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.
#include QMK_KEYBOARD_H

#ifdef OLED_ENABLE
#include "transactions.h"

// The status screen is on the left half (the follower, since USB is on the right),
// so the right half sends it the two toggles the left can't see on its own.
typedef struct { uint8_t layer; uint8_t leds; bool autocorrect; bool sentence_case; } toggles_t;
static toggles_t shown;  // what the left half last received

static void toggles_recv(uint8_t in_len, const void *in, uint8_t out_len, void *out) {
  memcpy(&shown, in, sizeof(shown));
}

void keymap_post_init(void) {  // called from keyboard_post_init_user
  transaction_register_rpc(USER_SYNC_TOGGLES, toggles_recv);
}

void housekeeping_task_user(void) {
  if (!is_keyboard_master()) return;
  static toggles_t sent;
  static uint32_t last = 0;
  toggles_t now = { get_highest_layer(layer_state | default_layer_state), host_keyboard_led_state().raw,
                    autocorrect_is_enabled(), is_sentence_case_on() };
  // send on change, and every half second in case the left half was replugged
  if (memcmp(&now, &sent, sizeof(now)) || timer_elapsed32(last) > 500) {
    if (transaction_rpc_send(USER_SYNC_TOGGLES, sizeof(now), &now)) { sent = now; last = timer_read32(); }
  }
}

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
  if (!is_keyboard_left())
    return OLED_ROTATION_180;  // the right half's screen is mounted upside down
  return rotation;
}
enum layers { BASE, TAP, BUTTON, NAV, MOUSE, NUM, SYM, FUN, WOW };  // same order as MIRYOKU_LAYER_LIST
const char *read_logo(void);

static const char *layer_name(void) {
  switch (shown.layer) {
    case BASE:   return PSTR("QWERTY");
    case TAP:    return PSTR("Game");
    case BUTTON: return PSTR("Button");
    case NAV:    return PSTR("Nav");
    case MOUSE:  return PSTR("Window");
    case NUM:    return PSTR("Num");
    case SYM:    return PSTR("Sym");
    case FUN:    return PSTR("Fun");
    case WOW:    return PSTR("WoW");
    default:     return PSTR("Undefined");
  }
}

// Draw s (up to 6 characters) at 3x size, with a small caption under it. The glyphs are
// written normally, read back out of the screen buffer and scaled up, so no second font is needed.
static void draw_big(const char *s, const char *caption_P, uint8_t caption_col) {
  uint8_t n = strlen(s), g[36];
  oled_clear();
  oled_set_cursor(0, 0);
  oled_write(s, false);
  memcpy(g, oled_read_raw(0).current_element, 6 * n);
  oled_clear();
  for (uint8_t c = 0; c < 6 * n; c++) {
    uint32_t v = 0;
    for (uint8_t b = 0; b < 8; b++) if (g[c] & (1 << b)) v |= 7UL << (3 * b);
    for (uint8_t k = 0; k < 3; k++) {
      uint16_t x = (128 - 18 * n) / 2 + 3 * c + k;
      for (uint8_t p = 0; p < 3; p++) oled_write_raw_byte(v >> (8 * p), p * 128 + x);
    }
  }
  oled_set_cursor(caption_col, 3);
  oled_write_P(caption_P, false);
}

#define SCREEN_ON_MS 10000  // both screens go dark after this long

bool oled_task_user(void) {
  if (!is_keyboard_left()) {  // right half: the Lily58 logo, while you're typing
    if (last_input_activity_elapsed() > SCREEN_ON_MS) { oled_off(); return false; }
    oled_on();
    oled_write(read_logo(), false);
    return false;
  }
  // Left half: dark until a toggle, a lock key or the game layer changes, then on for 10 s.
  // A toggle flipping shows big "AC ON" / "SC OFF" letters for 1.5 s first.
  static toggles_t drawn;
  static bool first = true, big_shown = false;
  static uint16_t awake_at = 0, big_at = 0;
  bool game = shown.layer == TAP || shown.layer == WOW;
  bool wake = first || shown.leds != drawn.leds || (game && shown.layer != drawn.layer);
  if (!first && shown.autocorrect != drawn.autocorrect) {
    draw_big(shown.autocorrect ? "AC ON" : "AC OFF", PSTR("    AUTOCORRECT"), 0);
    wake = big_shown = true; big_at = timer_read();
  } else if (!first && shown.sentence_case != drawn.sentence_case) {
    draw_big(shown.sentence_case ? "SC ON" : "SC OFF", PSTR("   SENTENCE CASE"), 0);
    wake = big_shown = true; big_at = timer_read();
  }
  drawn = shown; first = false;
  if (wake) { awake_at = timer_read(); oled_on(); }
  if (timer_elapsed(awake_at) > SCREEN_ON_MS) { oled_off(); return false; }
  if (big_shown) {
    if (timer_elapsed(big_at) < 1500) return false;
    big_shown = false; oled_clear();
  }
  oled_set_cursor(0, 0);
  oled_write_P(PSTR("Layer: "), false);
  oled_write_ln_P(layer_name(), false);
  led_t led_state = { .raw = shown.leds };
  oled_write_P(led_state.num_lock ? PSTR("NUM ") : PSTR("    "), false);
  oled_write_P(led_state.caps_lock ? PSTR("CAP ") : PSTR("    "), false);
  oled_write_ln_P(led_state.scroll_lock ? PSTR("SCR") : PSTR("   "), false);
  oled_write_P(shown.autocorrect ? PSTR("AC on  ") : PSTR("AC off "), false);
  oled_write_ln_P(shown.sentence_case ? PSTR("Sentence on") : PSTR("Sentence off"), false);
  oled_write_ln_P(PSTR(""), false);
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