# OLED type

- `export.py`   writes `../oled_art.h`: one typeface in two sizes, Inter Display SemiBold rasterised 1-bit
                and kerned by the font itself. 28 px for the layer names, their full stop and the speed (the
                biggest that fits "Navigate." with the capitals centred), 15 px for the notes. Rename a layer
                in `WORDS` or a note in `NOTES` (it also writes the NOTE_* names keymap.c uses), run it. Needs Pillow, numpy, and Inter (Debian: `fonts-inter`;
                elsewhere set INTER=/path/InterDisplay-SemiBold.otf).
- `mockups.py`  pictures and GIFs of both screens, drawn by the real `keymap.c` compiled for a PC (see `sim/`),
                so they match the keyboard pixel for pixel. Needs gcc, numpy, Pillow.

Flash on the Pro Micro is the limit (28,672 bytes). This build: 28,664, 8 free, with a 204-word dictionary filled to the brim on purpose and ranked by how often each mistake is made per byte (the email key was taken out to make room; asym_eager_defer_pk debounce, no Button layer; WoW reading Game's keys instead of storing a copy, the 36-key layers stored as 36 keys each, LAYER_STATE_8BIT, two GCC size flags in rules.mk and a computed Chordal Hold handedness pay for it). RAM: 1,713 of 2,560 bytes, with a second 512-byte copy of the screen in keymap.c. A dictionary entry costs about 10 to 17 bytes, and a QMK release has added up to 48. Spare flash goes to the dictionary: its last section is ordered most useful first, so when something needs room, cut from the bottom. An RP2040 build uses the 1,779-word autocorrect_dictionary_rp2040.txt instead (about 29 KB of data); autocorrect_data.h picks the list by chip. Both boards draw the screens at about 62 frames a second instead of 33 (`SMOOTH_SCREENS`, set in users/cjohnson714/rules.mk; 8 bytes on the Pro Micro): each move keeps its length and curve and gets twice the steps. Caps Word's 5 s idle timeout costs the Pro Micro 102 bytes; the two together cost the last 10 words. The simulator in `sim/` takes `-DSMOOTH_SCREENS` to show that version.
