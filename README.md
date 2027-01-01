# Lily58 Miryoku (cjohnson714)

A QWERTY Miryoku keymap for the Lily58, with the USB cable plugged into the right half. There's no flash key, so flash each half by pressing its reset switch. On an RP2040, double-tap the reset switch instead: the half shows up as a drive called RPI-RP2, and you drop the `.uf2` on it.

## Layers

| Screen | In code | Get there | What's on it |
|---|---|---|---|
| Qwerty | `BASE` | the default; double-tap the right outer thumb to leave a game | letters, home-row mods |
| Game | `TAP` | hold a layer thumb, then double-tap T (left-thumb layers) or Y (right-thumb layers) | the whole board, with SOCD on W/S and A/D |
| WoW | `WOW` | same as Game, but double-tap B or N | Game's keys, with SOCD on E/D and S/F |
| Navigate | `NAV` | hold Space | arrows, Home/End, PgUp/PgDn, Insert, undo, cut, copy, paste, redo, Caps Word |
| Window | `MOUSE` | hold Tab | Windows shortcuts (snap, desktops, task view, Alt-Tab, screenshot, clipboard, other monitor, lock, Task Manager, File Explorer, emoji) |
| Number | `NUM` | hold Backspace | numbers, under the left hand |
| Symbol | `SYM` | hold Enter | symbols, under the left hand |
| Function | `FUN` | hold Delete, or the right outer thumb in a game | F1-F12, PrtSc, ScrLk, Pause, Menu, SOCD on/off |

Every held layer puts the same keys under the hand that's holding it: the mods, select word, line and all, the Autocorrect and Sentence Case toggles, and the double-taps (Game, Lock, WoW). The wallpaper shows every key, and `wallpaper/wallpaper.py` draws it from `users/cjohnson714/custom_config.h`.

Both boards end Caps Word after 5 seconds idle as well as on space or punctuation. Sentence Case forgets the sentence after 2 seconds without a key, so a click elsewhere after a full stop rarely gives you a stray capital. The cost is that a sentence you pause that long over starts in lowercase (`SENTENCE_CASE_TIMEOUT` in `users/cjohnson714/config.h`).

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

Both screens use Inter in two sizes, and the text on both sits on the same baseline; a few letters are touched up by hand where the 1-bit pixels let the shapes down. The wallpaper is set in Inter too.

While you type, the screens are at full brightness. After 30 seconds idle they fade as dim as the panel goes, and after 5 minutes they go dark. Everything drifts by a pixel every few minutes. A screen also dims after a minute with nothing new on it, even while you're typing, and comes back as soon as something changes, because text held bright for hours would burn in. Typing again after a 30-second pause counts as a change. The right screen stays bright while it shows only your speed.

Screen moves run on the clock: each takes 250 ms, starting fast and slowing evenly to an exact stop, the whole name moving as one piece, and is drawn as often as the screens' bus allows, up to 125 frames a second. The screens fade up over about 150 ms when they wake. To get there the keymap's `config.h` runs that bus at 1 MHz on the RP2040 and 800 kHz on the Pro Micro, above the screens' rated 400 kHz. Short wires usually manage it; if a screen shows garbage or freezes, delete those lines to go back to 400 kHz (moves keep their timing, with fewer steps).

The type lives in `keyboards/lily58/rev1/keymaps/cjohnson714/art/`. Run `export.py` after renaming a layer and `mockups.py` to see both screens, then rebuild.

## Firmware size

The Pro Micro holds 28,672 bytes, and whatever the code leaves free goes to autocorrect words (`keyboards/lily58/rev1/keymaps/cjohnson714/art/README.md` keeps the count). QMK grows a little with each release, so one day the daily build will say the firmware is too large. When that happens, first let the tool below put the functions in order again. If that isn't enough, delete a few words from the bottom of `keyboards/lily58/rev1/keymaps/cjohnson714/autocorrect_dictionary.txt` (the whole list is ordered most useful first) and run `python3 tools/pack_autocorrect.py`.

An RP2040 build uses the long list in `autocorrect_dictionary_rp2040.txt`, in QMK's own format. After editing that one, run `qmk generate-autocorrect-data` on it with `-o` pointing at `autocorrect_data_rp2040.h` next to it, then `python3 tools/squeeze.py` on that header, which stores repeated word endings once.

### How 2,425 words fit where 380 did

None of this changes what the keyboard does. It only changes how it is written down, and only on the Pro Micro: the RP2040 build is the same file as before.

- **Words as slips.** A typo isn't stored. Its right word is, plus the slip that makes it, like "swap letters 2 and 3". Everything is then coded so that likely things cost a fraction of a bit. A word takes 2.4 bytes instead of about 10 (`tools/pack_autocorrect.py`, `tools/rans.py`).
- **Tables in the interrupt vectors.** The first 172 bytes of the chip are a list of 43 places to jump to when something happens. The keyboard uses 6, so the unused ones hold the decoder's tables (`users/cjohnson714/tiny.S`).
- **Letters as outlines.** The screens' type is stored as how its edges move from column to column and filled with ink as it's drawn, by the same decoder as the words (`art/outlines.py`).
- **Functions in the right order.** A call to something within 4 KB is 2 bytes shorter, so `tools/order_code.py` shuffles the whole program until nearly every call is short. After a build, run `python3 tools/order_code.py path/to/qmk_firmware/.build/lily58_rev1_cjohnson714` and build again.
- **Layers that share.** The hand holding a layer has the same keys on all five, and Sym is Num with Shift, so both are stored once. If you change one of those keys on a single layer, the build stops and says so (`users/cjohnson714/manna-harbour_miryoku.c`).

What it costs: looking a word up takes longer, up to 6 ms after a key where it used to be a fraction of one. Across a page of typing that comes to about 0.8 ms a key. Games aren't affected, because they pause Autocorrect.

Three of these lean on details: the interrupt list, the program's own linker script (`users/cjohnson714/tiny.ld`) and the word format. If a QMK update ever needs something they don't allow for, the build fails with a message instead of making a bad file.

Nothing here uses mouse keys, media keys, key overrides, Auto Shift, console or command, and QMK leaves those off. Magic, space cadet and grave escape aren't used either, but QMK turns them on, so `users/cjohnson714/rules.mk` turns them off.

## RP2040 extras

Besides the longer autocorrect list and Game focus (see Firmware size and Game focus), the RP2040 build adds two things the Pro Micro build leaves out, set in `users/cjohnson714/rules.mk` and `config.h` and in the keymap's `config.h`:

- **Double-tap reset to flash:** the Pro Micro already opens its bootloader on one press. On the RP2040, one press restarts the half, two presses within half a second open the RPI-RP2 drive. Every start waits that half second first, to see whether a second press comes.
- **Every held key reaches the computer (NKRO):** the Pro Micro sends six at most. QMK falls back to six by itself where a BIOS asks for it.

## Game focus (RP2040 only)

On the RP2040 build, the board switches to WoW when World of Warcraft comes to the front, to Game when another WASD game does, and back to Base when you leave. It waits until no key or modifier is held (so Alt+Tab finishes first), waits 300 ms before going back to Base so a popup doesn't flip it, and only undoes a switch it made itself: a layer you picked by hand stays put. The Pro Micro build leaves all of this out, because it has no room.

It needs [QMKonnect](https://github.com/dabstractor/qmkonnect) running on the PC. QMKonnect reads which window is in front and tells the board through Raw HID. The board side is the `qmk_notifier` module, copied into `modules/dabstractor/qmk_notifier/` (see `PINNED.md` there).

The games live in QMKonnect's `rules.toml` (the **Edit rules** tray item opens it), so adding one needs no reflash. The board offers two switches, `wow` and `game`:

```toml
[[rule]]
match = ["*", "World of Warcraft"]   # [window class, window title]
enable = ["wow"]

[[rule]]
match = ["*", "Some Other Game"]
enable = ["game"]
```

Run `qmkonnect -v` and click into the game to see its real window class and title, then copy them into the rule. Check the file with `qmkonnect --validate-rules`.

## Build

GitHub Actions builds against the newest QMK on every push and once a day. It only makes a release when the firmware changes, so flash whenever a new one shows up.

To build locally, run `qmk config user.overlay_dir="$(realpath .)"` in this folder, then run `qmk compile -kb lily58/rev1 -km cjohnson714`. Add `-e CONVERT_TO=rp2040_ce` for the RP2040 `.uf2`.

## Checks

`python3 tests/check.py` (needs gcc) checks that both autocorrect data files match their word lists and decode to them, that the Pro Micro list is the top of the RP2040 list, that the Pro Micro's code fixes every word on its list, that its outlines draw the same letters as the RP2040's font, that the left screen dims and wakes when it should, and that capitals, layer lock and Alt-Tab behave. The build workflow runs it first, and only the default branch publishes a release.

## Autocorrect lists

`tools/make_dictionary.py` builds the RP2040 list from `tools/hand_picked.txt` plus mistakes real typists made. The Pro Micro list is its top, without six entries that turn two words typed as one into only the first ("thisis" into "this"). `tools/score_dictionary.py` reports how many held-back mistakes each list fixes. Both read `aalto_summary.json.gz`, made by `tools/aalto_summary.py`; keep your copy, it isn't in the repo.

Typing data: Dhakal, Feit, Kristensson and Oulasvirta, "Observations on Typing from 136 Million Keystrokes", CHI 2018.
