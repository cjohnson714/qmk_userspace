# Copyright 2019 Manna Harbour
# https://github.com/manna-harbour/miryoku

AUTOCORRECT_ENABLE = yes
LTO_ENABLE = yes
AUTO_SHIFT_ENABLE = no

MIRYOKU_ALPHAS = QWERTY
MIRYOKU_NAV = VI

# Space savers: the Pro Micro is nearly full, and QMK grows a little each release.
# None of these features are used here.
MAGIC_ENABLE = no
SPACE_CADET_ENABLE = no
GRAVE_ESC_ENABLE = no
CONSOLE_ENABLE = no
COMMAND_ENABLE = no
KEY_OVERRIDE_ENABLE = no   # Shift+Caps Word is handled in process_record_user
MOUSEKEY_ENABLE = no       # no mouse keys: a real mouse is used
EXTRAKEY_ENABLE = no       # no media keys (volume, play/pause, mute)
