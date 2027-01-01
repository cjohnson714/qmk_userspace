// QMK's name for the autocorrect data, which only the RP2040 build reads. After editing the list, make it again:
//   qmk generate-autocorrect-data autocorrect_dictionary_rp2040.txt -o autocorrect_data_rp2040.h
//   python3 tools/squeeze.py path/to/autocorrect_data_rp2040.h
// The Pro Micro's list is autocorrect_dictionary.txt, in a format of its own: python3 tools/pack_autocorrect.py
#pragma once
#include "autocorrect_data_rp2040.h"
