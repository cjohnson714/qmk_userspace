# OLED type

- `export.py`   writes `../oled_art.h`: the layer names and digits in Inter Display SemiBold 22 px, rasterised
                1-bit and kerned by the font itself, plus a 3x5 micro-caps set. Rename a layer in `WORDS`, run it.
                Needs Pillow, numpy, and Inter (Debian: `fonts-inter`; elsewhere set INTER=/path/InterDisplay-SemiBold.otf).
- `mockups.py`  pictures and GIFs of both screens, drawn by the real `keymap.c` compiled for a PC (see `sim/`),
                so they match the keyboard pixel for pixel. Needs gcc, numpy, Pillow.

Flash on the Pro Micro is the limit (28672 bytes). This build: 27694, 978 free (with asym_eager_defer_pk debounce).
