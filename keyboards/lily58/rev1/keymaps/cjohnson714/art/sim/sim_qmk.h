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
#define memcpy_P memcpy
#define strcpy_P strcpy
#define strchr_P strchr

#define MATRIX_ROWS 10
#define MATRIX_COLS 6
#define LAYOUT(...) {0}  // only the chordal-hold table uses it; the screens don't care

#define KC_ENT 0x28
#define IS_QK_LAYER_TAP(kc) ((kc) >= 0x4000 && (kc) <= 0x4FFF)
typedef struct { struct { uint8_t count; } tap; } keyrecord_t;

// ---- what the scenarios in sim.c can set ------------------------------------------------
static uint32_t sim_now, sim_idle, sim_layer_state, sim_default_layers;
static uint8_t sim_mods, sim_osm, sim_leds, sim_brightness = 255, sim_taps;
static bool sim_left, sim_master, sim_ac, sim_sc, sim_cw, sim_off;
static bool socd_cleaner_enabled;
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
static uint8_t get_mods(void) { return sim_mods; }
static uint8_t get_oneshot_mods(void) { return sim_osm; }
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
#define OLED_BLOCK_COUNT 16
#define OLED_BLOCK_SIZE 32
#define OLED_DISPLAY_ADDRESS 0x3C
typedef enum { OLED_ROTATION_0, OLED_ROTATION_90, OLED_ROTATION_180, OLED_ROTATION_270 } oled_rotation_t;
typedef struct { uint8_t *current_element; uint16_t remaining_element_count; } oled_buffer_reader_t;
static oled_buffer_reader_t oled_read_raw(uint16_t i) { oled_buffer_reader_t r = {sim_buf + i, (uint16_t)(512 - i)}; return r; }
static void oled_write_raw_byte(const char d, uint16_t i) { sim_buf[i] = (uint8_t)d; }
static void oled_on(void) { sim_off = false; }
static void oled_off(void) { sim_off = true; }
static void oled_set_brightness(uint8_t b) { sim_brightness = b; }
static int i2c_transmit(uint8_t a, const uint8_t *d, uint16_t n, uint16_t t) { return (void)a, (void)d, (void)n, (void)t, 0; }
