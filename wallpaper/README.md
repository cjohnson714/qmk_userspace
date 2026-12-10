# Keymap wallpaper

Generates the Lily58 / Miryoku reference wallpaper straight from `users/<you>/custom_config.h`,
so it can't drift from the keymap.

    pip install playwright && playwright install chromium
    python wallpaper/wallpaper.py                       # finds users/*/custom_config.h next to this folder
    python wallpaper/wallpaper.py path/to/custom_config.h out_dir

Writes `lily58-miryoku-wallpaper.png` (1920x1080), `...-2560x1440.png`, `...-3840x2160.png` (4K) and `...-2560x1600.png` (16:10, the extra height as margin).

* `keymap.py`  reads the layer macros and names every key. A key it doesn't know is shown by its raw name, never dropped:
  add it to `SPECIAL` there.
* `wallpaper.py` builds the page: Game, the shared "every layer" panel, one panel per layer (only the hand you use, the
  holding thumb across a divider), plus Typing and Macros.
* The Typing and Macros text is written by hand in `wallpaper.py` (TYPING, MACROS): update it when you change a chord.
* `wallpaper.css` holds the colors (Catppuccin Mocha), sizes and positions. Type: Inter (`inter/`, SIL OFL), the same family as the keyboard's screens.
