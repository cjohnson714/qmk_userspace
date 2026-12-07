// Runs the real keymap.c on a PC and writes the frames the OLED would show. Commands come in
// on stdin, one per line (mockups.py writes them):
//   out DIR                      where frames go (also keeps a manifest.txt there)
//   side left|right              which half to be (the right half is the USB master)
//   layer N | mods N | osm N     keyboard state: layer number, held mods, one-shot mods
//   caps 0|1 | ac 0|1 | sc 0|1 | cw 0|1 | socd 0|1
//   run MS                       let time pass, with the screen task running
//   type N GAP                   N key presses, GAP ms apart
//   idle MS                      (right half) pretend the last key was MS ago
//   snap NAME                    save the frame now as NAME.bin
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
  status_t s = {get_highest_layer(sim_layer_state | sim_default_layers), sim_leds, (uint8_t)(sim_mods | sim_osm), sim_taps, sim_ac, sim_sc, sim_cw, socd_cleaner_enabled};
  status_recv(sizeof s, &s, 0, NULL);
}

static void run(uint32_t ms) {
  for (uint32_t t = 0; t < ms; t += 10) {
    sim_now += 10, sim_idle += 10;
    if (sim_master) housekeeping_task_user(); else push_status();
    oled_task_user();
  }
}

static void press(uint16_t kc) {
  static keyrecord_t r = {{1}};
  if (sim_master) keymap_on_press(kc, &r);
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
    else if (!strcmp(cmd, "mods") && sscanf(line, "%*s %u", &n) == 1) sim_mods = n;
    else if (!strcmp(cmd, "osm") && sscanf(line, "%*s %u", &n) == 1) sim_osm = n;
    else if (!strcmp(cmd, "caps") && sscanf(line, "%*s %u", &n) == 1) sim_leds = n ? 2 : 0;
    else if (!strcmp(cmd, "ac") && sscanf(line, "%*s %u", &n) == 1) sim_ac = n;
    else if (!strcmp(cmd, "sc") && sscanf(line, "%*s %u", &n) == 1) sim_sc = n;
    else if (!strcmp(cmd, "socd") && sscanf(line, "%*s %u", &n) == 1) socd_cleaner_enabled = n;
    else if (!strcmp(cmd, "cw") && sscanf(line, "%*s %u", &n) == 1) sim_cw = n;
    else if (!strcmp(cmd, "run") && sscanf(line, "%*s %u", &n) == 1) run(n);
    else if (!strcmp(cmd, "type") && sscanf(line, "%*s %u %u", &n, &m) == 2) { while (n--) press(0x04), run(m); }
    else if (!strcmp(cmd, "idle") && sscanf(line, "%*s %u", &n) == 1) sim_idle = n;
    else if (!strcmp(cmd, "snap") && sscanf(line, "%*s %127s", arg) == 1) dump(arg);
    else if (!strcmp(cmd, "rec") && sscanf(line, "%*s %127s %u %u", arg, &n, &m) == 3) {
      char name[160];
      for (unsigned i = 0; i < n; i++) run(m), snprintf(name, sizeof name, "%s_%03u", arg, i), dump(name);
    } else { fprintf(stderr, "bad command: %s", line); return 1; }
  }
  return 0;
}
