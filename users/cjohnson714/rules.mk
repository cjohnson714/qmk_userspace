# Copyright 2019 Manna Harbour
# https://github.com/manna-harbour/miryoku

CAPS_WORD_ENABLE = yes
AUTOCORRECT_ENABLE = yes
LTO_ENABLE = yes

INTROSPECTION_KEYMAP_C = manna-harbour_miryoku.c # keymaps

# Space savers: QMK turns these on by default, and nothing here uses them.
MAGIC_ENABLE = no
SPACE_CADET_ENABLE = no
GRAVE_ESC_ENABLE = no

# RP2040 only, since the Pro Micro has no room: switch to WoW or Game when a game window is in front
# (game_focus.c), send every held key (NKRO), and draw the screens at twice the frame rate (keymap.c).
# The Pro Micro build (no CONVERT_TO) leaves all of this out.
ifneq ($(strip $(CONVERT_TO)),)
    NKRO_ENABLE = yes
    OPT_DEFS += -DSMOOTH_SCREENS
    RAW_ENABLE = yes
    OPT_DEFS += -DGAME_FOCUS_ENABLE
    VPATH += $(USER_PATH)/../../modules/dabstractor/qmk_notifier
    SRC += game_focus.c notifier.c
endif
