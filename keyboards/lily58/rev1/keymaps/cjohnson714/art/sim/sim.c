// Runs the real keymap.c on a PC and writes the frames the OLED would show. Commands come in
// on stdin, one per line (mockups.py writes them):
//   out DIR                      where frames go (also keeps a manifest.txt there)
//   side left|right              which half to be (the right half is the USB master)
//   layer N                      keyboard state: layer number
//   default N | hold N           base layer, or the layer a thumb holds (hold 0 = let go)
//   caps 0|1 | ac 0|1 | sc 0|1 | cw 0|1 | socd 0|1 | lock N (the locked layer, 0 = none)
//   run MS                       let time pass, with the screen task running
//   type N GAP                   N key presses, GAP ms apart
//   idle MS                      (right half) pretend the last key was MS ago
//   snap NAME                    save the frame now as NAME.bin
//   shown NAME                   save what the panel shows (only blocks sent as dirty) as NAME.bin
//   (env SIM_STALE=1: at exit, count the frames where the panel lagged the picture)
//   (env SIM_BUS=N: send at most N blocks per 10 ms, lowest first, like a slow I2C bus; default 16)
//   (env SIM_STEP=MS: the time step, default 10; build with -DSMOOTH_SCREENS for the RP2040's screens)
//   rec NAME COUNT STEP          save COUNT frames, STEP ms apart, as NAME_000.bin ...
#include "keymap.c"

static char outdir[200] = ".";
static FILE *manifest;

static void dump(const char *name) {
  char path[300];
  snprintf(path, sizeof path, "%s/%s.bin", outdir, name);
  FILE *f = fopen(path, "wb");
  if (!f) { perror(path); exit(1); }
  fwrite(sim_buf, 1, sizeof sim_buf, f), fclose(f);
  fprintf(manifest, "%s %u %d\n", name, sim_brightness, sim_off), fflush(manifest);
}

static void push_status(void) {  // what the right half sends the left one
  status_t s = {get_highest_layer(sim_layer_state | sim_default_layers), get_highest_layer(sim_default_layers), sim_leds, sim_taps, sim_lock, sim_ac, sim_sc, sim_cw, socd_pref};
  status_recv(sizeof s, &s, 0, NULL);
}

static void run(uint32_t ms) {
  static int bus = -1, step, credit;  // bus: blocks sent per 10 ms; QMK sends one a main loop, lowest first
  if (bus < 0) bus = getenv("SIM_BUS") ? atoi(getenv("SIM_BUS")) : 16, step = getenv("SIM_STEP") ? atoi(getenv("SIM_STEP")) : 10;
  for (uint32_t t = 0; t < ms; t += step) {
    sim_now += step, sim_idle += step;
    if (sim_master) housekeeping_task_user(); else push_status();
    oled_task_user();
    credit += bus * step;
    for (uint8_t b = 0; b < 16 && credit >= 10; b++)
      if (oled_dirty >> b & 1) memcpy(sim_shown + b * 32, sim_buf + b * 32, 32), oled_dirty &= ~(1u << b), credit -= 10;
    if (!oled_dirty) credit = 0;  // an idle bus saves nothing up
    sim_frames++, sim_stale += memcmp(sim_shown, sim_buf, 512) != 0;  // frames where the panel lags the picture
  }
}

static void press(void) {
  if (sim_master) keymap_on_press();
  sim_taps++, sim_idle = 0;
}

int main(void) {
  char line[256], cmd[32], arg[128];
  unsigned n, m;
  while (fgets(line, sizeof line, stdin)) {
    if (sscanf(line, "%31s", cmd) != 1 || cmd[0] == '#') continue;
    if (!strcmp(cmd, "out") && sscanf(line, "%*s %127s", arg) == 1) {
      snprintf(outdir, sizeof outdir, "%s", arg);
      snprintf(line, sizeof line, "%s/manifest.txt", outdir);
      manifest = fopen(line, "a");
      if (!manifest) { perror(line); return 1; }
    } else if (!strcmp(cmd, "side") && sscanf(line, "%*s %127s", arg) == 1) {
      sim_left = !strcmp(arg, "left"), sim_master = !sim_left;
      keymap_post_init(), oled_init_user(OLED_ROTATION_0);
    } else if (!strcmp(cmd, "layer") && sscanf(line, "%*s %u", &n) == 1) sim_layer_state = 1u << n, sim_default_layers = 1;
    else if (!strcmp(cmd, "default") && sscanf(line, "%*s %u", &n) == 1) sim_default_layers = 1u << n;  // keeps any held layer
    else if (!strcmp(cmd, "hold") && sscanf(line, "%*s %u", &n) == 1) sim_layer_state = n ? 1u << n : 0;  // 0 = let go
    else if (!strcmp(cmd, "caps") && sscanf(line, "%*s %u", &n) == 1) sim_leds = n ? 2 : 0;
    else if (!strcmp(cmd, "ac") && sscanf(line, "%*s %u", &n) == 1) sim_ac = n;
    else if (!strcmp(cmd, "sc") && sscanf(line, "%*s %u", &n) == 1) sim_sc = n;
    else if (!strcmp(cmd, "lock") && sscanf(line, "%*s %u", &n) == 1) sim_lock = n;
    else if (!strcmp(cmd, "socd") && sscanf(line, "%*s %u", &n) == 1) socd_pref = n;
    else if (!strcmp(cmd, "cw") && sscanf(line, "%*s %u", &n) == 1) sim_cw = n;
    else if (!strcmp(cmd, "run") && sscanf(line, "%*s %u", &n) == 1) run(n);
    else if (!strcmp(cmd, "type") && sscanf(line, "%*s %u %u", &n, &m) == 2) { while (n--) press(), run(m); }
    else if (!strcmp(cmd, "idle") && sscanf(line, "%*s %u", &n) == 1) sim_idle = n;
    else if (!strcmp(cmd, "snap") && sscanf(line, "%*s %127s", arg) == 1) dump(arg);
    else if (!strcmp(cmd, "shown") && sscanf(line, "%*s %127s", arg) == 1) { uint8_t t[512]; memcpy(t, sim_buf, 512), memcpy(sim_buf, sim_shown, 512), dump(arg), memcpy(sim_buf, t, 512); }
    else if (!strcmp(cmd, "rec") && sscanf(line, "%*s %127s %u %u", arg, &n, &m) == 3) {
      char name[160];
      for (unsigned i = 0; i < n; i++) run(m), snprintf(name, sizeof name, "%s_%03u", arg, i), dump(name);
    } else { fprintf(stderr, "bad command: %s", line); return 1; }
  }
  if (getenv("SIM_STALE")) fprintf(stderr, "stale %lu of %lu frames\n", sim_stale, sim_frames);
  return 0;
}
