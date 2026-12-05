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
enum layers { BASE, EXTRA, TAP, BUTTON, NAV, MOUSE, MEDIA, NUM, SYM, FUN, WOW };  // same order as MIRYOKU_LAYER_LIST
const char *read_logo(void);

static const char *layer_name(void) {
  switch (shown.layer) {
    case BASE:   return PSTR("QWERTY");
    case EXTRA:  return PSTR("Gallium");
    case TAP:    return PSTR("Game");
    case BUTTON: return PSTR("Button");
    case NAV:    return PSTR("Nav");
    case MOUSE:  return PSTR("Mouse");
    case MEDIA:  return PSTR("Media");
    case NUM:    return PSTR("Num");
    case SYM:    return PSTR("Sym");
    case FUN:    return PSTR("Fun");
    case WOW:    return PSTR("WoW");
    default:     return PSTR("Undefined");
  }
}

bool oled_task_user(void) {
  if (!is_keyboard_left()) {  // right half: the Lily58 logo
    oled_write(read_logo(), false);
    return false;
  }
  // Left half: status, with a 1.5 s banner whenever a toggle flips.
  static toggles_t drawn;
  static bool first = true;
  static uint16_t banner_at = 0;
  static const char *banner = NULL;
  if (!first && shown.autocorrect != drawn.autocorrect) {
    banner = shown.autocorrect ? PSTR("  AUTOCORRECT  ON   ") : PSTR("  AUTOCORRECT  OFF  ");
    banner_at = timer_read();
  } else if (!first && shown.sentence_case != drawn.sentence_case) {
    banner = shown.sentence_case ? PSTR(" SENTENCE CASE  ON  ") : PSTR(" SENTENCE CASE  OFF ");
    banner_at = timer_read();
  }
  drawn = shown; first = false;
  if (banner && timer_elapsed(banner_at) < 1500) {
    oled_clear();
    oled_set_cursor(0, 1);
    oled_write_P(banner, true);  // inverted, so it stands out
    return false;
  }
  banner = NULL;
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