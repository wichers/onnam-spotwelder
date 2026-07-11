/**
 * @file    display.c
 * @brief   4-digit 7-segment multiplexed display driver (common anode).
 *
 *   Digit selects via KRA22x NPN pre-drivers (inverters):
 *     MCU LOW  → transistor OFF → anode HIGH → digit ON
 *     MCU HIGH → transistor ON  → anode LOW  → digit OFF
 *
 *   Segments (cathodes via resistors):
 *     MCU LOW  → cathode LOW  → segment ON
 *     MCU HIGH → cathode HIGH → segment OFF
 */

#include "display.h"

/* Segment patterns for digits 0-9.
   Bit mapping: 7=seg_A(PB7), 6=seg_B(PB6), 5=seg_C(PB5), 4=seg_D(PB4),
                3=seg_E(P73), 2=seg_F(P72), 1=seg_G(P71), 0=seg_H(P70).
   1=segment ON, 0=segment OFF. H (DP) always 0 here (handled separately). */
static const unsigned char seg_pattern[10] = {
    0xFC,  /* 0: ABCDEF  = 1111_1100 */
    0x60,  /* 1: BC      = 0110_0000 */
    0xDA,  /* 2: ABDEG   = 1101_1010 */
    0xF2,  /* 3: ABCDG   = 1111_0010 */
    0x66,  /* 4: BCFG    = 0110_0110 */
    0xB6,  /* 5: ACDFG   = 1011_0110 */
    0xBE,  /* 6: ACDEFG  = 1011_1110 */
    0xE0,  /* 7: ABC     = 1110_0000 */
    0xFE,  /* 8: ABCDEFG = 1111_1110 */
    0xF6,  /* 9: ABCDFG  = 1111_0110 */
};

/* Letter segment patterns (1 = segment ON).
   Indexed by character code - CHAR_P (10). */
static const unsigned char letter_patterns[15] = {
    0xCE,  /*  0: CHAR_P   (10): A+B+E+F+G             */
    0x7A,  /*  1: CHAR_d   (11): B+C+D+E+G             */
    0x1C,  /*  2: CHAR_L   (12): D+E+F                 */
    0xEE,  /*  3: CHAR_A   (13): A+B+C+E+F+G           */
    0x76,  /*  4: CHAR_y   (14): B+C+D+F+G             */
    0x02,  /*  5: CHAR_DASH(15): G only (middle bar)    */
    0xB6,  /*  6: CHAR_S   (16): A+C+D+F+G (same as 5) */
    0x9E,  /*  7: CHAR_E   (17): A+D+E+F+G             */
    0x1E,  /*  8: CHAR_t   (18): D+E+F+G               */
    0x38,  /*  9: CHAR_v   (19): C+D+E                 */
    0x3E,  /* 10: CHAR_b   (20): C+D+E+F+G             */
    0x9C,  /* 11: CHAR_C   (21): A+D+E+F               */
    0x8E,  /* 12: CHAR_F   (22): A+E+F+G               */
    0x2A,  /* 13: CHAR_n   (23): C+E+G                 */
    0x3A,  /* 14: CHAR_o   (24): C+D+E+G               */
};

/* Display buffer: values for digits 0-3 (DIGIT2-5).
   volatile — written by main loop, read by TBT ISR (display_refresh). */
static volatile unsigned char disp_digits[4] = {0xFF, 0xFF, 0xFF, 0xFF};
static volatile unsigned char disp_colon = 0;    /* 0=off, 1=upper, 2=lower, 3=both */
static unsigned char current_pos = 0;   /* 0-3: which digit is currently lit */

void display_init(void)
{
    /* Digit selects: outputs, all OFF initially (HIGH = digit OFF) */
    P8CR0 = PORT_OUTPUT;    /* P80 = DIGIT2 */
    P9CR1 = PORT_OUTPUT;    /* P91 = DIGIT3 */
    P9CR0 = PORT_OUTPUT;    /* P90 = DIGIT4 */
    P7CR7 = PORT_OUTPUT;    /* P77 = DIGIT5 */

    DSP_DIGIT2 = PORT_ON;
    DSP_DIGIT3 = PORT_ON;
    DSP_DIGIT4 = PORT_ON;
    DSP_DIGIT5 = PORT_ON;

    /* Segment cathodes: outputs, all OFF (HIGH = segment OFF) */
    P7CR0 = PORT_OUTPUT;    /* P70 = seg_H */
    P7CR1 = PORT_OUTPUT;    /* P71 = seg_G */
    P7CR2 = PORT_OUTPUT;    /* P72 = seg_F */
    P7CR3 = PORT_OUTPUT;    /* P73 = seg_E */
    PBCR4 = PORT_OUTPUT;    /* PB4 = seg_D */
    PBCR5 = PORT_OUTPUT;    /* PB5 = seg_C */
    PBCR6 = PORT_OUTPUT;    /* PB6 = seg_B */
    PBCR7 = PORT_OUTPUT;    /* PB7 = seg_A */

    /* All segments OFF */
    P7DR.byte = (P7DR.byte & 0xF0) | 0x0F;   /* P70-P73 HIGH */
    PBDR.byte = (PBDR.byte & 0x0F) | 0xF0;   /* PB4-PB7 HIGH */
}

/* Set segment pins from pattern byte.
   Pattern bits: HGFEDCBA (0x80..0x01). 1=segment ON, 0=segment OFF.
   Inverted at hardware because MCU LOW = segment ON. */
static void set_segments(unsigned char pattern)
{
    unsigned char lo, hi;

    /* P70-P73 = seg_H, G, F, E = bits 3,2,1,0 of pattern inverted */
    lo = (unsigned char)((~pattern) & 0x0F);   /* invert: 0=ON=LOW, 1=OFF=HIGH */
    P7DR.byte = (P7DR.byte & 0xF0) | lo;

    /* PB4-PB7 = seg_D, C, B, A = bits 7,6,5,4 of pattern inverted */
    hi = (unsigned char)((~pattern) & 0xF0);
    PBDR.byte = (PBDR.byte & 0x0F) | hi;
}

/* Turn all digits OFF */
static void all_digits_off(void)
{
    DSP_DIGIT2 = PORT_ON;
    DSP_DIGIT3 = PORT_ON;
    DSP_DIGIT4 = PORT_ON;
    DSP_DIGIT5 = PORT_ON;
}

void display_refresh(void)
{
    unsigned char val = disp_digits[current_pos];
    unsigned char pattern;

    all_digits_off();

    /* Decode stored value to segment pattern:
       0-9     → digit lookup
       10-14   → letter lookup (CHAR_P .. CHAR_y)
       0x80+   → raw segment pattern (used by display_string for custom chars)
       other   → blank */
    if (val <= 9) {
        pattern = seg_pattern[val];
    } else if (val >= CHAR_P && val <= CHAR_o) {
        pattern = letter_patterns[val - CHAR_P];
    } else {
        pattern = 0x00;  /* 0x00 → ~0x00=0xFF → all HIGH → all segments OFF */
    }

    /* Handle colon dots: upper=DIGIT4+seg_H, lower=DIGIT5+seg_H
       Set bit 0 in pattern → inverted to LOW → seg_H = ON */
    if (current_pos == 2 && (disp_colon & 1)) {
        pattern |= 0x01;   /* upper colon dot */
    }
    if (current_pos == 3 && (disp_colon & 2)) {
        pattern |= 0x01;   /* lower colon dot */
    }

    set_segments(pattern);

    /* Activate current digit */
    switch (current_pos) {
        case 0: DSP_DIGIT2 = PORT_OFF; break;  /* Digit 1 */
        case 1: DSP_DIGIT3 = PORT_OFF; break;  /* Digit 2 */
        case 2: DSP_DIGIT4 = PORT_OFF; break;  /* Digit 3 */
        case 3: DSP_DIGIT5 = PORT_OFF; break;  /* Digit 4 */
    }

    /* Advance to next position */
    current_pos++;
    if (current_pos >= 4) current_pos = 0;
}

void display_raw(const unsigned char digits[4], unsigned char colon)
{
    unsigned char i;
    for (i = 0; i < 4; i++) {
        disp_digits[i] = digits[i];
    }
    disp_colon = colon;
}

void display_number(unsigned int value)
{
    unsigned char digits[4];
    unsigned char leading = 1;
    int i;

    if (value > 9999) value = 9999;

    /* Extract all 4 digits (LSB first → digits[3..0]) */
    for (i = 3; i >= 0; i--) {
        digits[i] = (unsigned char)(value % 10);
        value /= 10;
    }

    /* Blank leading zeros left-to-right (never blank rightmost) */
    for (i = 0; i < 3; i++) {
        if (digits[i] == 0 && leading) {
            digits[i] = CHAR_BLANK;
        } else {
            leading = 0;
        }
    }

    display_raw(digits, 0);
}

void display_string(const unsigned char chars[4], unsigned char dp)
{
    unsigned char i;

    for (i = 0; i < 4; i++) {
        disp_digits[i] = chars[i];
    }
    disp_colon = dp;
}

void display_colon(unsigned char colon)
{
    disp_colon = colon;
}

/* ---- hex debug display ----------------------------------------------
   Show a 16-bit value as 4 hex digits on the multiplexed display.
   Uses the letter patterns for A-F.
   -------------------------------------------------------------------- */
void display_hex16(unsigned int value)
{
    /* Hex nibble → display character code lookup */
    static const unsigned char hex_map[16] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
        CHAR_A, CHAR_b, CHAR_C, CHAR_d, CHAR_E, CHAR_F
    };
    unsigned char digits[4];

    digits[0] = hex_map[(value >> 12) & 0x0F];
    digits[1] = hex_map[(value >> 8) & 0x0F];
    digits[2] = hex_map[(value >> 4) & 0x0F];
    digits[3] = hex_map[value & 0x0F];

    display_raw(digits, 0);
}
