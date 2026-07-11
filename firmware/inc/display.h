/**
 * @file    display.h
 * @brief   4-digit 7-segment multiplexed display driver (common anode).
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include "spotwelder.h"

/* Initialise all display GPIOs */
void display_init(void);

/* Show a 4-digit number (0-9999). Leading zeros blanked. */
void display_number(unsigned int value);

/* Show raw digits with colon control.
   digits[0..3] = values for digit positions 1-4 (0-9 = digit, 0xFF = blank)
   colon: 0=off, 1=upper dot, 2=lower dot, 3=both */
void display_raw(const unsigned char digits[4], unsigned char colon);

/* Call from main loop or timer interrupt to refresh multiplexed display.
   Must be called at >= 200Hz for flicker-free display. */
void display_refresh(void);

/* ---- Letter / string support ---- */

/* Character codes for display_string() — stored in disp_digits[].
   0-9 = digits, 10-14 = letters, 0xFF = blank. */
#define CHAR_P      10
#define CHAR_d      11
#define CHAR_L      12
#define CHAR_A      13
#define CHAR_y      14
#define CHAR_DASH   15       /* middle bar = '-' */
#define CHAR_S      16       /* S, same shape as '5' */
#define CHAR_E      17       /* E */
#define CHAR_t      18       /* lowercase t */
#define CHAR_v      19       /* lowercase v/U */
#define CHAR_b      20       /* lowercase b (for hex) */
#define CHAR_C      21       /* uppercase C (for hex) */
#define CHAR_F      22       /* uppercase F (for hex) */
#define CHAR_n      23       /* lowercase n */
#define CHAR_o      24       /* lowercase o */
#define CHAR_BLANK  0xFF

/* Show a 4-character string with per-digit decimal-point control.
   chars[4]: character codes (0-9, CHAR_P..CHAR_y, CHAR_BLANK).
   dp:      bitmask — bit N = decimal point on digit N.
            Only positions 2 and 3 have hardware DP (upper/lower colon dots). */
void display_string(const unsigned char chars[4], unsigned char dp);

/* Set colon dots independently (for welding indicator). */
void display_colon(unsigned char colon);

/* Show a 16-bit value as 4 hex digits (for debugging). */
void display_hex16(unsigned int value);

#endif /* DISPLAY_H */
