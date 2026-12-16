# OLED type

- `export.py`   writes `../oled_art.h`: one typeface in two sizes, Inter Display SemiBold rasterised 1-bit
                and kerned by the font itself. 28 px for the layer names, their full stop and the speed (the
                biggest that fits "Navigate." with the capitals centred), 15 px for the notes. Rename a layer
                in `WORDS` or a note in `NOTES` (it also writes the NOTE_* names keymap.c uses), run it. Needs Pillow, numpy, and Inter (Debian: `fonts-inter`;
                elsewhere set INTER=/path/InterDisplay-SemiBold.otf).
- `mockups.py`  pictures and GIFs of both screens, drawn by the real `keymap.c` compiled for a PC (see `sim/`),
                so they match the keyboard pixel for pixel. Needs gcc, numpy, Pillow.

Flash on the Pro Micro is the limit (28,672 bytes). This build (no secrets.h, as on GitHub): 28,372, 300 free, with a 201-word dictionary; a local build with two full addresses in secrets.h has 244 free (asym_eager_defer_pk debounce, no Button layer; WoW reading Game's keys instead of storing a copy, the 36-key layers stored as 36 keys each, LAYER_STATE_8BIT, two GCC size flags in rules.mk and a computed Chordal Hold handedness pay for it). RAM: 1,705 of 2,560 bytes, with a second 512-byte copy of the screen in keymap.c. A dictionary entry costs about 15 bytes. Spare flash goes to the dictionary: its last section is ordered most useful first, so when something needs room, cut from the bottom.
