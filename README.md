# Lily58 · Miryoku (cjohnson714)

Miryoku on a Lily58, QWERTY, USB in the right half. Flash both halves: press the reset switch on the half you're flashing (there is no flash key).

## Layers

| Screen | In code | Get there | What's on it |
|---|---|---|---|
| Qwerty | `BASE` | the default; from a game, double-tap the right outer thumb | letters, home-row mods |
| Game | `TAP` | hold a layer thumb, double-tap T (layers held by the left thumb) or Y (right) | the whole board; SOCD on W/S and A/D |
| WoW | `WOW` | the same, double-tap B or N | Game's keys; SOCD on E/D and S/F |
| Navigate | `NAV` | hold Space | arrows, Home/End, PgUp/PgDn, Insert, undo, cut, copy, paste, redo, Caps Word |
| Window | `MOUSE` | hold Tab | Windows shortcuts: snap, desktops, task view, Alt-Tab, screenshot, clipboard, other monitor, lock, Task Manager, emoji; and your email |
| Number | `NUM` | hold Backspace | numbers, under the left hand |
| Symbol | `SYM` | hold Enter | symbols, under the left hand |
| Function | `FUN` | hold Delete; in a game, the right outer thumb | F1–F12, PrtSc, ScrLk, Pause, Menu, SOCD on/off |

Every held layer puts the same things under the other hand: the mods, select word, line and all, the Autocorrect and Sentence Case toggles, and the double-taps (Game, Lock, WoW). The wallpaper shows every key; `wallpaper/wallpaper.py` draws it from `users/cjohnson714/custom_config.h`.

## Layout rules

Every key has a reason. When adding something, it has to fit these.

1. **Thumbs tap the same thing on Base and in games:** Esc, Space, Tab (left), Enter, Backspace, Delete (right). On Base a held thumb is a layer; in games only the right outer thumb holds anything (Fun). While a thumb holds a layer, the other thumbs on that hand do nothing. Double-tap that hand's inner index (beside Shift) to keep the layer on after you let go; double-tap it again to drop it.
2. **Base is a 36-key Miryoku.** No finger reaches past one key from home. The number row, outer columns and outer thumbs are only used on the game layers.
3. **Only keys you never spam get a hold.** A tap-hold key fires on release and turns into its hold if you roll into the next key. In games no key you press in a fight has one: Esc fires on press.
4. **In games the pinky holds every modifier, for rare or calm buttons only.** Nothing pressed often and nothing urgent (interrupts, panic buttons, potion, taunts) goes on a chord; Ctrl is the cheapest chord, Alt the costliest.
5. **The game pinky column is the standard PC corner:** Alt, Ctrl, Shift, for games that expect Shift to sprint and Ctrl to crouch. The outer left thumb is Insert, a key games can bind (Windows is on Fun, under the right pinky); the right bottom corner is `\` (Shift: `|`). The outer right thumb: hold for Fun (SOCD, Autocorrect and Sentence Case toggles, F-keys), tap twice for Base.
6. **Game and WoW are the same keys.** SOCD cleans W/S and A/D on Game, E/D and S/F on WoW; both pause Autocorrect and Sentence Case. Hold the right outer thumb to switch any of them back on for chat; leaving restores what you had.

## Screens

Left: the layer name, big, alone; a held layer's name slides in after a quarter second, so quick symbols leave the screen alone, and a locked layer's name ends in a full stop. Right: typing speed, and a short note only when something is out of the ordinary (Caps word, Caps lock, SOCD off, AC or SC off, or on in a game). One typeface, Inter, in two sizes, on one baseline across both screens; the wallpaper is set in Inter too. Full brightness while typing, a fade to as dim as the panel goes after 30 s idle, dark after 5 min, and everything drifts a pixel every few minutes. A screen also dims after a minute with nothing new on it, even while you type, and comes back at once when something changes: text held bright for hours would burn in. The right screen stays bright while it shows only your speed. The wallpaper's legend explains the full stop.

The type lives in `keyboards/lily58/rev1/keymaps/cjohnson714/art/`: run `export.py` after renaming a layer, `mockups.py` to see both screens, then rebuild.

## Space

The Pro Micro holds 28,672 bytes, and whatever the code leaves goes to autocorrect words (`art/README.md` keeps the count). QMK grows a little each release, so one day the daily build will say the firmware is too large: delete a few words from the bottom of `keyboards/lily58/rev1/keymaps/cjohnson714/autocorrect_dictionary.txt` (its last section is ordered most useful first), then run `qmk generate-autocorrect-data` on that file with `-o` pointing at `autocorrect_data.h` beside it. Off because nothing here uses them: mouse keys, media keys, key overrides, Auto Shift, console and command (QMK leaves these off), and magic, space cadet and grave escape (QMK turns these on; `users/cjohnson714/rules.mk` turns them off).

## Build

GitHub Actions builds on every push and once a day against the newest QMK, and makes a release only when the firmware changed: a new release means flash it. Your email comes from the `SECRET_EMAIL` repository secret.

Locally: put your email in `users/cjohnson714/secrets.h` (see `secrets.example.h`), run `qmk config user.overlay_dir="$(realpath .)"` in this folder, then `qmk compile -kb lily58/rev1 -km cjohnson714`.
