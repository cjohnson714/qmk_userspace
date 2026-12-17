# Lily58 Miryoku (cjohnson714)

A QWERTY Miryoku keymap for the Lily58, with the USB cable plugged into the right half. There's no flash key, so flash each half by pressing its reset switch.

## Layers

| Screen | In code | Get there | What's on it |
|---|---|---|---|
| Qwerty | `BASE` | the default; double-tap the right outer thumb to leave a game | letters, home-row mods |
| Game | `TAP` | hold a layer thumb, then double-tap T (left-thumb layers) or Y (right-thumb layers) | the whole board, with SOCD on W/S and A/D |
| WoW | `WOW` | same as Game, but double-tap B or N | Game's keys, with SOCD on E/D and S/F |
| Navigate | `NAV` | hold Space | arrows, Home/End, PgUp/PgDn, Insert, undo, cut, copy, paste, redo, Caps Word |
| Window | `MOUSE` | hold Tab | Windows shortcuts (snap, desktops, task view, Alt-Tab, screenshot, clipboard, other monitor, lock, Task Manager, emoji) and your email |
| Number | `NUM` | hold Backspace | numbers, under the left hand |
| Symbol | `SYM` | hold Enter | symbols, under the left hand |
| Function | `FUN` | hold Delete, or the right outer thumb in a game | F1-F12, PrtSc, ScrLk, Pause, Menu, SOCD on/off |

Every held layer puts the same keys under the hand that's holding it: the mods, select word, line and all, the Autocorrect and Sentence Case toggles, and the double-taps (Game, Lock, WoW). The wallpaper shows every key, and `wallpaper/wallpaper.py` draws it from `users/cjohnson714/custom_config.h`.

## Layout rules

Anything added to the layout has to follow these.

1. Thumbs tap the same keys on Base and in games: Esc, Space and Tab on the left; Enter, Backspace and Delete on the right. On Base, a held thumb is a layer. In games, only the right outer thumb has a hold (Fun). While a thumb holds a layer, the other thumbs on that hand do nothing. Double-tap that hand's inner index key (beside Shift) to keep the layer on after you let go, and double-tap it again to drop it.
2. Base is a 36-key Miryoku, and no finger reaches past one key from home. The number row, outer columns and outer thumbs are only used on the game layers.
3. Only keys you never spam get a hold. A tap-hold key fires on release and turns into its hold if you roll into the next key. In games, nothing you press in a fight has a hold, so Esc fires on press.
4. In games, the pinky holds every modifier. Chords are only for things you press rarely and never in a rush, so interrupts, panic buttons, potions and taunts stay off them. Ctrl is the cheapest chord and Alt the costliest.
5. The game pinky column holds the usual PC corner keys, Alt, Ctrl and Shift, for games that expect Shift to sprint and Ctrl to crouch. The outer left thumb is Insert, a key games can bind (the Windows key is on Fun, under the right pinky). The bottom right corner is `\` (`|` with Shift). Hold the outer right thumb for Fun (SOCD, the Autocorrect and Sentence Case toggles, F-keys), or double-tap it to go back to Base.
6. Game and WoW have the same keys. SOCD cleans W/S and A/D on Game, and E/D and S/F on WoW. Both pause Autocorrect and Sentence Case; to turn either back on for chat, hold the right outer thumb and use the toggles there. Leaving the layer puts them back the way you had them.

## Screens

The left screen shows only the layer name, in large type. A held layer's name slides in after a quarter second, so quick symbols leave the screen alone. A locked layer's name ends in a full stop, as the wallpaper's legend explains.

The right screen shows your typing speed, plus a short note only when something is out of the ordinary: Caps word, Caps lock, SOCD off, AC off or SC off (Autocorrect, Sentence Case). Games pause both of those, so in a game the note shows when they're on instead.

Both screens use Inter in two sizes, and the text on both sits on the same baseline. The wallpaper is set in Inter too.

While you type, the screens are at full brightness. After 30 seconds idle they fade as dim as the panel goes, and after 5 minutes they go dark. Everything drifts by a pixel every few minutes. A screen also dims after a minute with nothing new on it, even while you're typing, and comes back as soon as something changes, because text held bright for hours would burn in. The right screen stays bright while it shows only your speed.

The type lives in `keyboards/lily58/rev1/keymaps/cjohnson714/art/`. Run `export.py` after renaming a layer and `mockups.py` to see both screens, then rebuild.

## Firmware size

The Pro Micro holds 28,672 bytes, and whatever the code leaves free goes to autocorrect words (`art/README.md` keeps the count). QMK grows a little with each release, so one day the daily build will say the firmware is too large. When that happens, delete a few words from the bottom of `keyboards/lily58/rev1/keymaps/cjohnson714/autocorrect_dictionary.txt` (its last section is ordered most useful first), then run `qmk generate-autocorrect-data` on that file with `-o` pointing at `autocorrect_data_promicro.h` next to it. A local build with full email addresses in `secrets.h` is fuller than the GitHub one, so it runs out first. An RP2040 build uses the long list in `autocorrect_dictionary_rp2040.txt` (regenerate it into `autocorrect_data_rp2040.h` the same way).

Nothing here uses mouse keys, media keys, key overrides, Auto Shift, console or command, and QMK leaves those off. Magic, space cadet and grave escape aren't used either, but QMK turns them on, so `users/cjohnson714/rules.mk` turns them off.

## Build

GitHub Actions builds against the newest QMK on every push and once a day. It only makes a release when the firmware changes, so flash whenever a new one shows up. Releases hold no email address: the email key types just `@gmail.com` there.

To build locally with your full addresses, put them in `users/cjohnson714/secrets.h` (see `secrets.example.h`), run `qmk config user.overlay_dir="$(realpath .)"` in this folder, then run `qmk compile -kb lily58/rev1 -km cjohnson714`.
