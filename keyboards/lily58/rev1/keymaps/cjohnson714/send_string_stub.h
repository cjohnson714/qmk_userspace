// Pro Micro only (rules.mk): QMK's Send String is left out for keymap.c's smaller one, but Select Word and
// autocorrect still need its declarations and SS_TAP() codes.
#ifndef __ASSEMBLER__
#    include "send_string.h"
#endif
