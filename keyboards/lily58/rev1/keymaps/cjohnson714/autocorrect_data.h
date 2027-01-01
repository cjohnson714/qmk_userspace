// Picks the autocorrect dictionary for the chip. The Pro Micro (AVR) has 28 KB of flash, so it gets the short
// list in autocorrect_dictionary.txt; an RP2040 has room for the long one in autocorrect_dictionary_rp2040.txt.
// After editing a list, regenerate its data file:
//   qmk generate-autocorrect-data autocorrect_dictionary.txt -o autocorrect_data_promicro.h
//   qmk generate-autocorrect-data autocorrect_dictionary_rp2040.txt -o autocorrect_data_rp2040.h
// Then shrink each one: python3 tools/squeeze.py path/to/the/header.h
#pragma once
#if defined(__AVR__)
#    include "autocorrect_data_promicro.h"
#else
#    include "autocorrect_data_rp2040.h"
#endif
