# Copyright 2019 Manna Harbour
# https://github.com/manna-harbour/miryoku

CAPS_WORD_ENABLE = yes
LTO_ENABLE = yes

INTROSPECTION_KEYMAP_C = manna-harbour_miryoku.c # keymaps

# Space savers: QMK turns these on by default, and nothing here uses them.
MAGIC_ENABLE = no
SPACE_CADET_ENABLE = no
GRAVE_ESC_ENABLE = no

# RP2040 only, since the Pro Micro has no room: switch to WoW or Game when a game window is in front
# (game_focus.c) and send every held key (NKRO). The Pro Micro build (no CONVERT_TO) leaves these out.
ifneq ($(strip $(CONVERT_TO)),)
    NKRO_ENABLE = yes
    RAW_ENABLE = yes
    OPT_DEFS += -DGAME_FOCUS_ENABLE
    VPATH += $(USER_PATH)/../../modules/dabstractor/qmk_notifier
    SRC += game_focus.c notifier.c
    AUTOCORRECT_ENABLE = yes
else
    # The Pro Micro's autocorrect is its own, with room for six times the words: tiny_autocorrect.c, tiny.S, tiny.ld.
    OPT_DEFS += -DAUTOCORRECT_ENABLE
    SRC += tiny_autocorrect.c tiny.S
    LDFLAGS += -nostartfiles -Wl,-T,$(USER_PATH)/tiny.ld
    $(INTERMEDIATE_OUTPUT)/tiny.o: $(wildcard $(KEYMAP_PATH)/*_promicro.inc)  # build it again when its data changes
endif
