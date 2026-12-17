// Game focus, RP2040 build only (users/cjohnson714/rules.mk adds this file when CONVERT_TO is set).
//
// QMKonnect, a tray app on the PC, tells the board which window is in front. Its rules.toml
// (%APPDATA%\QMKonnect\rules.toml) turns one of two named switches on for that window:
//   "wow"  -> the WoW layer
//   "game" -> the Game layer (any other WASD game)
// Any other window turns both off -> back to Base. Adding a game is a rules.toml edit, never a reflash.
//
// The switch happens once per focus change, and only when every key on both halves is up and no
// modifier is held (the Alt that Alt-Tab holds included), so nothing held is ever cut off. Leaving a
// game waits 300 ms (a toast or overlay that grabs focus for a moment doesn't flip you out) and only
// undoes the board's own switch: a layer you picked by hand stays.
//
// Uses qmk_notifier (modules/dabstractor/qmk_notifier) for the USB side.

#include QMK_KEYBOARD_H
#include "manna-harbour_miryoku.h"
#include "notifier.h"

#define LEAVE_GRACE_MS 300
#define NO_SWITCH 0xFF

extern uint8_t locked_layer;  // manna-harbour_miryoku.c

static uint8_t  wanted = NO_SWITCH;  // layer waiting to be applied: U_WOW, U_TAP, or U_BASE to leave
static uint8_t  front  = U_BASE;     // layer for the window the board last acted on
static uint16_t wanted_at;

static void want(uint8_t layer) { wanted = layer, wanted_at = timer_read(); }
static void wow_on(void) { want(U_WOW); }
static void game_on(void) { want(U_TAP); }
static void left(void) { want(U_BASE); }  // QMKonnect sends any "off" before the next "on", so a newer "on" wins

DEFINE_HOST_CALLBACKS({
    {"wow", &wow_on, &left},
    {"game", &game_on, &left},
});

void raw_hid_receive(uint8_t *data, uint8_t length) { hid_notify(data, length); }

static bool all_keys_up(void) {
    for (uint8_t r = 0; r < MATRIX_ROWS; r++)  // the leading half sees both halves' rows
        if (matrix_get_row(r)) return false;
    return !get_mods() && !get_oneshot_mods();  // Alt-Tab's held Alt shows up here too
}

// Called from housekeeping_task_user in keymap.c.
void game_focus_task(void) {
    if (wanted == NO_SWITCH || !all_keys_up()) return;
    if (wanted == U_BASE && timer_elapsed(wanted_at) < LEAVE_GRACE_MS) return;
    if (wanted != front) {
        // Into a game: always. Out of one: only if the board is still on the layer it switched to.
        if (wanted != U_BASE || IS_LAYER_ON_STATE(default_layer_state, front)) {
            if (locked_layer) {
                const uint8_t l = locked_layer;
                locked_layer = 0;
                layer_off(l);
            }
            default_layer_set((layer_state_t)1 << wanted);
        }
        front = wanted;
    }
    wanted = NO_SWITCH;
}
