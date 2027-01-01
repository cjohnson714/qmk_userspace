# OLED type

## Files

- `export.py`   writes `../oled_art.h`: one typeface in two sizes, Inter Display SemiBold rasterised 1-bit
                and kerned by the font itself, with a few letters touched up pixel by pixel in `FIX` (same widths,
                so no flash cost). 28 px for the layer names, their full stop and the speed (the
                biggest that fits "Navigate." with the capitals centred), 15 px for the notes. Rename a layer
                in `WORDS` or a note in `NOTES` (it also writes the NOTE_* names keymap.c uses), run it. Needs Pillow, numpy, and Inter (Debian: `fonts-inter`;
                elsewhere set INTER=/path/InterDisplay-SemiBold.otf).
- `mockups.py`  pictures and GIFs of both screens, drawn by the real `keymap.c` compiled for a PC (see `sim/`),
                so they match the keyboard pixel for pixel. Needs gcc, numpy, Pillow.

## Flash and RAM

Flash on the Pro Micro is the limit (28,672 bytes). This build: 28,594, 78 free (QMK 6edd6171), with a 380-word dictionary filled to the brim on purpose and ranked by how often each mistype is likely per byte (the email key was taken out to make room; asym_eager_defer_pk debounce, no Button layer; WoW reading Game's keys instead of storing a copy, the 36-key layers stored as 36 keys each, LAYER_STATE_8BIT, two GCC size flags in rules.mk and a computed Chordal Hold handedness pay for it).

RAM: 1,693 of 2,560 bytes, with a second 512-byte copy of the screen in keymap.c.

## Autocorrect space

A dictionary entry costs about 10 to 17 bytes (less once `tools/squeeze.py` has stored shared endings once), and a QMK release has added up to 48. Spare flash goes to the dictionary: the list is ordered most useful first, so when something needs room, cut from the bottom. An RP2040 build uses the 3,496-word autocorrect_dictionary_rp2040.txt instead (about 42 KB of data); autocorrect_data.h picks the list by chip. `tools/make_dictionary.py` builds the RP2040 list; the Pro Micro list is its top.

## Screen motion

Screen moves run on the clock (250 ms each, a cubic ease-out that lands exactly in place, each name moving as one piece) and frames come up to every 8 ms, about 125 a second, with the bus above the panel's rated 400 kHz (1 MHz RP2040, 800 kHz Pro Micro, set in the keymap's config.h).

Caps Word's 5 s idle timeout costs the Pro Micro 102 bytes; that and the clock-based moves cost the last 20 words. The simulator in `sim/` takes SIM_STEP=1 and SIM_BUS=30 (about 1 MHz) or 22 (about 800 kHz) to show frame timing.
