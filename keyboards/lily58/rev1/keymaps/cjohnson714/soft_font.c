// The OLED driver wants a font even though these screens draw their own type (see oled_art.h).
// One blank glyph keeps it from storing a whole character set.
#pragma once
#include "progmem.h"
static const unsigned char font[] PROGMEM = {0, 0, 0, 0, 0, 0};
