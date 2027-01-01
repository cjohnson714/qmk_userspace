// What tiny.S and tiny_autocorrect.c share, and tools/pack_autocorrect.py reads. Pro Micro only.
#pragma once
// Letter numbers: 0 ends a word, 1 is a space, then the keyboard row by row, then ' and a capital I. Neighbours are
// close, so a slip onto the next key is a small number.
#define END 0
#define SPACE 1
#define QUOTE 28
#define CAPITAL_I 29
#define INSIDE 0           // the drawer of typos that count inside a word too
#define SHORTEST_INSIDE 5  // letters in the shortest of them
#define KEEP 15            // how many typed letters are remembered, like QMK with this list: the longest typo and a space
