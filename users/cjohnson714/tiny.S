; The Pro Micro's autocorrect lookup and letter drawing, by hand, because they decide how many words fit.
; tools/pack_autocorrect.py and art/outlines.py write the data and explain its format; both can read it back.
;
; Tricks worth knowing before changing anything:
;  - The chip jumps through a table of 43 interrupt vectors, 4 bytes each, and this keyboard uses 6 of them. The
;    unused ones hold the tables below, which puts every table in the first 256 bytes of flash: one register is
;    enough to point at any of them.
;  - Both halves of the data come out of one decoder, `sym`, 24 instructions long (tools/rans.py has the theory).
;  - The buffers sit together in RAM, so moving between them only changes the low byte of a pointer. `fix` starts on
;    a 16-byte line, so a place in the word is the low 4 bits of its address.
#include <avr/io.h>
#include "tiny.h"
#include "autocorrect_promicro.inc"
#include "oled_art_promicro.inc"

; ---- the vectors, with the tables in the gaps -----------------------------------------------------------------------
        .macro VECTOR n                 ; vector n, at its place (an error here: the table before it has grown too long)
        .org \n * 4
        .global __vector_\n
        jmp  __vector_\n
        .endm

.section .vectors, "ax", @progbits
.global __vectors
__vectors:
        jmp  __init
T_SLIP1: WORDS_SLIP1
        VECTOR 3                        ; the cable between the halves
T_SLIP: WORDS_SLIP
T_AT:   WORDS_AT
        VECTOR 10                       ; USB
        VECTOR 11
        VECTOR 12                       ; watchdog: the jump to the bootloader
.global KEYS
KEYS:   WORDS_KEYS                      ; each letter's keycode, and in the top 2 bits its group
        VECTOR 21                       ; the millisecond clock
T_KEEP: WORDS_KEEP
T_AT1:  WORDS_AT1
T_NEAR: WORDS_NEAR
T_LETTERS: WORDS_LETTERS                ; one table of 32 for each group
T_EDGE: OUTLINES_EDGE
.global TABLES_END
TABLES_END:
; If QMK ever uses another interrupt its handler would never run: claim the other names, so that fails to link instead.
        .irp n, 1,2,4,5,6,7,8,9,13,14,15,16,17,18,19,20,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42
        .global __vector_\n
        .set __vector_\n, 0
        .endr

.section .progmem.data.tiny, "a", @progbits
DRAWERS: WORDS_DRAWERS
DATA:   WORDS_DATA
        .byte 0                         ; the packers count on a 0 after each stream
LETTER_LENGTHS: OUTLINES_LENGTHS
LETTERS: OUTLINES_DATA
        .byte 0

; ---- the start, which GCC's own file would bring along with its vectors ---------------------------------------------
.section .init2, "ax", @progbits
.global __init
__init:
        clr  r1
        out  _SFR_IO_ADDR(SREG), r1
        ldi  r28, lo8(RAMEND)
        ldi  r29, hi8(RAMEND)
        out  _SFR_IO_ADDR(SPH), r29
        out  _SFR_IO_ADDR(SPL), r28
.section .init9, "ax", @progbits
        jmp  main

; ---- RAM ------------------------------------------------------------------------------------------------------------
.section .bss.tiny, "aw", @nobits
.balign 16                              ; tiny.ld puts all this first and checks that it stays within 256 bytes
        .skip 15
word:   .skip 1                         ; always END: what comes before the first letter
.global fix
fix:    .skip 17                        ; the right word
out:    .skip 24                        ; the typo made from it
slots:  .skip 6                         ; the edges of a letter being drawn, as rows
ink:    .skip 12                        ; one column of it, from 32 rows above the screen to 32 below
.global TINY_RAM_END
TINY_RAM_END:

; ---- the decoder ----------------------------------------------------------------------------------------------------
#define X_LO r18                        /* its state */
#define X_HI r19
#define AT_LO r20                       /* the next byte of data */
#define AT_HI r21
#define BITS r22                        /* the bits of the last one still to come, then a 1 */

; ---- uint8_t draw_letter(uint8_t letter, uint8_t x, int8_t y) -------------------------------------------------------
; Draws into `buf` with the pen at x and the top of its capitals in row y. Returns the pen after it.
#define COL r16
#define WIDTH r23
#define LAST_SLOT r17
.section .text.draw_letter, "ax", @progbits
.global draw_letter
draw_letter:
        push r16
        push r17
        push r28
        push r29
        mov  COL, r22
        mov  r25, r20                   ; the row of its top, counted from 32 above the screen so it is never negative
        subi r25, -32
        ldi  r30, lo8(LETTER_LENGTHS)
        ldi  r31, hi8(LETTER_LENGTHS)
        ldi  AT_LO, lo8(LETTERS)
        ldi  AT_HI, hi8(LETTERS)
        ldi  r26, 21                    ; the big type's baseline
        cpi  r24, SMALL
        brcs 1f
        ldi  r26, 11                    ; the small type's
        rjmp 1f
2:      lpm  r0, Z+                     ; step over the letters before it
        add  AT_LO, r0
        adc  AT_HI, r1
1:      subi r24, 1
        brcc 2b
        movw r30, AT_LO
        lpm  WIDTH, Z+                  ; its width, and half its number of edges in the top 3 bits
        movw AT_LO, r30
        ldi  r28, lo8(ink + 12)
        ldi  r29, hi8(ink + 12)
3:      st   -Y, r1
        cpi  r28, lo8(ink)
        brne 3b
        ldi  r28, lo8(slots)
        mov  r27, WIDTH
        swap r27
        lsr  r27
        andi r27, 3
        mov  LAST_SLOT, r27
3:      st   Y+, r25                    ; half the edges start at the top, half at the baseline
        dec  LAST_SLOT
        brne 3b
        mov  LAST_SLOT, r25
4:      mov  r25, LAST_SLOT
        mov  r24, r26
        add  r25, r24
        st   Y+, r25
        sub  r25, r24
        push r27
        rcall flip                      ; and the ink between each pair
        pop  r27
        dec  r27
        brne 4b
        mov  LAST_SLOT, r28
        andi WIDTH, 31
        ldi  X_LO, 1
        ldi  X_HI, 0
        ldi  BITS, 0x80
        rcall fill
        rcall bearing
column:
        ldi  r28, lo8(slots)
slot:   cpi  X_LO, EDGE_STILL           ; most edges stay where they are, so that symbol gets a short way through `sym`
        brcc moves
        ldi  r24, EDGE_STILL
        mov  r25, X_LO
        mul  r24, X_HI
        movw X_LO, r0
        clr  r1
        add  X_LO, r25
        adc  X_HI, r1
        brmi 6f                         ; it is so likely that one bit always fills the state up again
        lsl  BITS
        brne 5f
        rcall load
5:      rol  X_LO
        rol  X_HI
        rjmp 6f
moves:  rcall edge
        mov  r26, r24
        ld   r25, Y                     ; flip the ink between the old place and the new
        add  r24, r25
        st   Y, r24
        sbrc r26, 7
        mov  r25, r24
        mov  r24, r26
        sbrc r26, 7
        neg  r24
        rcall flip
        cpi  r26, 8
        breq moves                      ; 8 or -8: there is more
        cpi  r26, -8
        breq moves
6:      adiw r28, 1
        cp   r28, LAST_SLOT
        brne slot
        sbrc COL, 7                     ; past either side of the screen: the pen still moves
        rjmp 8f
        ldi  r26, lo8(buf)
        ldi  r27, hi8(buf)
        add  r26, COL
        adc  r27, r1
        ldi  r30, lo8(ink + 4)          ; the 4 bytes on the screen: what is above and below it falls away
        ldi  r31, hi8(ink)
7:      ld   r24, Z+
        ld   r0, X
        or   r0, r24
        st   X, r0
        subi r26, 0x80                  ; the next 8 rows: + 128
        sbci r27, 0xFF
        cpi  r30, lo8(ink + 8)
        brne 7b
8:      inc  COL
        dec  WIDTH
        brne column
        rcall bearing
        mov  r24, COL
        pop  r29
        pop  r28
        pop  r17
        pop  r16
        ret
flip:                                   ; r24 rows of ink, from row r25 down
        tst  r24
        breq 10f
        ldi  r27, 1                     ; 1 << (row & 7)
        sbrc r25, 1
        ldi  r27, 4
        sbrc r25, 0
        lsl  r27
        sbrc r25, 2
        swap r27
        lsr  r25
        lsr  r25
        lsr  r25
        ldi  r30, lo8(ink)
        ldi  r31, hi8(ink)
        add  r30, r25
8:      ld   r0, Z
9:      eor  r0, r27
        dec  r24
        breq 9f
        lsl  r27
        brcc 9b
        st   Z+, r0
        ldi  r27, 1
        rjmp 8b
9:      st   Z, r0
10:     ret
bearing:                                ; the blank columns beside a letter, usually 1
        rcall edge
        add  COL, r24
        inc  COL
        ret
edge:   ldi  r30, T_EDGE
        rcall sym
        lsr  r24                        ; 0, 1, 2, 3, 4... is 0, -1, 1, -2, 2...
        brcc 7f
        com  r24
7:      ret

; ---- const uint8_t *find_typo(uint8_t drawer, uint8_t first) --------------------------------------------------------
; Makes every typo in the drawer and compares it with the end of `typed`. Returns where in `typed` the one that matches
; starts, with the right word in `fix`, or NULL. Every word in the drawer starts with `first`, if it keeps any letter.
#define KIND r23
#define AT r16                          /* where in the word the last slip was, as the low byte of a pointer into fix */
#define DRAWER r17
#define JOIN 6                          /* tools/pack_autocorrect.py: SLIPS and NEARBY */
#define NEARBY 10
.section .text.find_typo, "ax", @progbits
none:   clr  r25
done:   pop  r29
        pop  r28
        pop  r17
        pop  r16
        ret
.global find_typo
find_typo:
        push r16
        push r17
        push r28
        push r29
        mov  DRAWER, r24
        sts  fix, r22
        mov  r30, r24
        ldi  r31, 0
        lsl  r30
        subi r30, lo8(-(DRAWERS))
        sbci r31, hi8(-(DRAWERS))
        lpm  AT_LO, Z+
        lpm  AT_HI, Z
        ldi  X_LO, 1
        ldi  X_HI, 0
        ldi  BITS, 0x80
        rcall fill
next_word:
        ldi  r30, T_KEEP
        rcall sym
        breq none
        ldi  r28, lo8(word)
        ldi  r29, hi8(word)
        add  r28, r24
1:      rcall letter
        st   Y+, r24
        brne 1b
        ldi  AT, lo8(fix)
        ldi  r30, T_SLIP1
next_typo:
        rcall sym
        breq next_word
        ldi  r26, lo8(out)
        ldi  r27, hi8(out)
        ldi  r28, lo8(fix)
slip:   clt                             ; T: another slip follows in the same typo
        cpi  r24, JOIN
        brne 2f
        set
        ldi  r30, T_SLIP
        rcall sym
2:      mov  KIND, r24
        ldi  r30, T_AT1
        cpi  AT, lo8(fix)
        breq 3f
        ldi  r30, T_AT
3:      rcall sym
        add  AT, r24                    ; wraps round within 16, so a slip may also be further left
        andi AT, 15
        ori  AT, lo8(fix)
4:      cp   r28, AT                    ; the letters before it are as in the word
        brcc 5f
        ld   r24, Y+
        st   X+, r24
        rjmp 4b
5:      dec  KIND
        breq drop
        dec  KIND
        breq replace
        dec  KIND
        breq add_
        ld   r24, Y
        dec  KIND
        breq put                        ; double
        ldd  r25, Y+1                   ; swap
        st   X+, r25
        adiw r28, 1
        rjmp put_drop
replace:
        ldi  r30, T_NEAR
        rcall sym
        ld   r25, Y
        subi r24, NEARBY
        add  r24, r25
put_drop:
        st   X+, r24
drop:   adiw r28, 1
        rjmp 6f
add_:   rcall letter
put:    st   X+, r24
6:      ldi  r30, T_SLIP
        brtc rest
        rcall sym
        rjmp slip
rest:   ld   r24, Y+                    ; and the rest of the word
        st   X+, r24
        tst  r24
        brne rest
        sbiw r26, 1
        ldi  r30, lo8(typed + KEEP + 1) ; is that what was typed? from the end back
        ldi  r31, hi8(typed + KEEP + 1)
7:      cpi  r26, lo8(out)
        breq same
        ld   r24, -X
        ld   r25, -Z
        cp   r24, r25
        breq 7b
no:     ldi  r30, T_SLIP
        rjmp next_typo
same:   tst  DRAWER                     ; and a word starts there, unless the typo counts inside one too
        breq 8f
        ld   r25, -Z
        cpi  r25, SPACE + 1
        brcc no
        adiw r30, 1
8:      movw r24, r30
        rjmp done

letter: ld   r30, -Y                    ; a letter, guessed from the one before it
        adiw r28, 1
        subi r30, lo8(-(KEYS))
        ldi  r31, 0
        lpm  r30, Z
        lsr  r30
        andi r30, 0x60                  ; its group * 32
        subi r30, lo8(-(T_LETTERS))
sym:    ldi  r31, 0                     ; the next symbol by the table at r30, in r24; Z says whether it is 0
        mov  r24, r30
        mov  r25, X_LO
1:      lpm  r0, Z+                     ; whose share of 0-255 is it in? Two looks a round, because this is where the
        sub  r25, r0                    ; time goes
        brcs 2f
        lpm  r0, Z+
        sub  r25, r0
        brcc 1b
2:      add  r25, r0
        com  r24                        ; how far Z went, less 1
        add  r24, r30
        mul  r0, X_HI                   ; state = its share * (state / 256) + how far into the share
        movw X_LO, r0
        clr  r1
        add  X_LO, r25
        adc  X_HI, r1
fill:   tst  X_HI                       ; then take in bits until the top one is set again
        brmi 4f
2:      lsl  BITS
        brne 3f
        rcall load
3:      rol  X_LO
        rol  X_HI
        brpl 2b
4:      tst  r24
        ret
load:   movw r30, AT_LO                 ; only the 1 that marks the end was left: the next byte
        lpm  BITS, Z+
        movw AT_LO, r30
        rol  BITS
        ret
