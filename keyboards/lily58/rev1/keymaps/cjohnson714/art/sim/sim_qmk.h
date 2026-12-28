// Stand-ins for the few QMK calls keymap.c makes, so the real keymap.c runs on a PC and
// produces exactly the pixels the keyboard would. Used by sim.c and mockups.py only; this is
// not part of the firmware. Everything is static because sim.c is the only file that uses it.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))

#define MATRIX_ROWS 10
typedef struct { uint8_t col, row; } keypos_t;  // only Chordal Hold uses it; the screens do not

// ---- what the scenarios in sim.c can set ------------------------------------------------
static uint32_t sim_now, sim_idle, sim_layer_state, sim_default_layers;
static uint8_t sim_lock, sim_leds, sim_brightness = 255, sim_taps;
static bool sim_left, sim_master, sim_ac = true, sim_sc = true, sim_cw, sim_off;  // AC and SC start on, as on the keyboard
bool socd_pref = true;  // as the firmware starts
uint8_t locked_layer;  // the sim sets st.lock directly (lock N)
static uint8_t sim_buf[512];

// ---- time -------------------------------------------------------------------------------
static uint16_t timer_read(void) { return (uint16_t)sim_now; }
static uint32_t timer_read32(void) { return sim_now; }
static uint16_t timer_elapsed(uint16_t t) { return (uint16_t)((uint16_t)sim_now - t); }
static uint32_t timer_elapsed32(uint32_t t) { return sim_now - t; }
static uint32_t last_input_activity_elapsed(void) { return sim_idle; }

// ---- keyboard state ---------------------------------------------------------------------
#define layer_state sim_layer_state
#define default_layer_state sim_default_layers
static uint8_t get_highest_layer(uint32_t s) { uint8_t l = 0; while (s >>= 1) l++; return l; }
typedef union { uint8_t raw; } led_t;
static led_t host_keyboard_led_state(void) { led_t l = {sim_leds}; return l; }
static bool autocorrect_is_enabled(void) { return sim_ac; }
static bool is_sentence_case_on(void) { return sim_sc; }
static bool is_caps_word_on(void) { return sim_cw; }
static bool is_keyboard_master(void) { return sim_master; }
static bool is_keyboard_left(void) { return sim_left; }

// ---- split link: the scenarios call status_recv() themselves ----------------------------
#define USER_SYNC_TOGGLES 1
typedef void (*slave_handler_t)(uint8_t, const void *, uint8_t, void *);
static void transaction_register_rpc(int8_t id, slave_handler_t f) { (void)id, (void)f; }
static bool transaction_rpc_send(int8_t id, uint8_t len, const void *p) { return (void)id, (void)len, (void)p, true; }

// ---- the OLED driver: a 512-byte page buffer, 128 x 32 ----------------------------------
#define OLED_MATRIX_SIZE 512
#define OLED_DISPLAY_ADDRESS 0x3C
typedef enum { OLED_ROTATION_0, OLED_ROTATION_90, OLED_ROTATION_180, OLED_ROTATION_270 } oled_rotation_t;
static uint8_t sim_shown[512];  // what the panel shows: a block is only sent when it is marked dirty
#define OLED_BLOCK_TYPE uint16_t
OLED_BLOCK_TYPE oled_dirty;  // as in QMK's oled_driver.c: the blocks still to send
static unsigned long sim_frames, sim_stale;
static void oled_write_raw(const char *d, uint16_t n) {  // as QMK's: only the blocks that changed are marked
  for (uint16_t i = 0; i < n; i++) { if (sim_buf[i] != (uint8_t)d[i]) oled_dirty |= 1u << (i / 32); sim_buf[i] = (uint8_t)d[i]; }
}
static void oled_on(void) { sim_off = false; }
static void oled_off(void) { sim_off = true; }
static void oled_set_brightness(uint8_t b) { sim_brightness = b; }
static int i2c_transmit(uint8_t a, const uint8_t *d, uint16_t n, uint16_t t) { return (void)a, (void)d, (void)n, (void)t, 0; }
#define I2C_STATUS_SUCCESS 0
static int i2c_transmit_P(uint8_t a, const uint8_t *d, uint16_t n, uint16_t t) { return i2c_transmit(a, d, n, t); }
