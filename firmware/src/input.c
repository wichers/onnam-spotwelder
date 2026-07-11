/**
 * @file    input.c
 * @brief   Quadrature rotary encoder + debounced button inputs.
 *
 *   Pins:  P43 = encoder S2,  P44 = encoder S1,  P45 = encoder KEY (active LOW)
 *          P42 = activation / trigger button (active LOW)
 *
 *   Encoder uses a 2-bit Gray-code lookup table that tracks the full
 *   quadrature sequence — direction stays correct even at high rotation
 *   speeds (unlike simple S1-edge detection).
 *
 *   Buttons are debounced with a 5-sample stable-count mechanism.
 *   KEY tracks press duration for short (< 500 ms) vs long (≥ 1000 ms)
 *   detection.
 */

#include "spotwelder.h"
#include "timer.h"
#include "input.h"

/* ---- quadrature state machine (PJRC Encoder algorithm) ---------------
   S1 = P44, S2 = P43.  State bits [1:0] = old (S1,S2).
   Full 4-bit state = [new_S2, new_S1, old_S2, old_S1].
   4 edges per detent → ±4 per click.  ±2 for skipped states at speed.
   -------------------------------------------------------------------- */
static unsigned char enc_state;      /* bits[1:0] = old (S1,S2) */
static signed short  enc_accum;      /* accumulated edge count */

/* KEY button state */
static unsigned char key_pressed;       /* 1 = currently pressed (debounced) */
static unsigned char key_prev;          /* previous debounced state */
static unsigned int  key_press_start;   /* timer_ms() when press began */
static unsigned char key_debounce;      /* stable-sample counter */
static unsigned char key_short_flag;    /* latched short-press event */
static unsigned char key_long_flag;     /* latched long-press event */

/* P42 trigger state */
static unsigned char trig_debounce;
static unsigned char trig_pressed;     /* current debounced state */
static unsigned char trig_flag;        /* latched trigger event */

#define DEBOUNCE_COUNT  5
#define SHORT_MS      500
#define LONG_MS      1000

/* ---- public --------------------------------------------------------- */

void input_init(void)
{
    /* P42 = activation button — input with pull-up */
    P4CR2 = PORT_INPUT;   P4PU |= 0x04;

    /* P43 = encoder S2, P44 = encoder S1, P45 = encoder KEY */
    P4CR3 = PORT_INPUT;   P4PU |= 0x08;
    P4CR4 = PORT_INPUT;   P4PU |= 0x10;
    P4CR5 = PORT_INPUT;   P4PU |= 0x20;

    enc_state     = (unsigned char)((((P4PRD >> 4) & 1) << 1) | ((P4PRD >> 3) & 1));
    enc_state    &= 3;
    enc_accum     = 0;
    key_pressed   = 0;
    key_prev      = 0;
    key_debounce  = 0;
    key_short_flag = 0;
    key_long_flag  = 0;
    trig_debounce = 0;
    trig_pressed  = 0;
    trig_flag     = 0;
}

void input_poll(void)
{
    unsigned char k;
    unsigned int  now;

    /* ---- encoder quadrature (PJRC state machine) ------------ */
    {
        unsigned char s, s1, s2;
        s1 = (unsigned char)((P4PRD >> 4) & 1);    /* P44 = S1 */
        s2 = (unsigned char)((P4PRD >> 3) & 1);    /* P43 = S2 */

        s = enc_state & 3;        /* bits[1:0] = old (S1,S2) */
        if (s1) s |= 4;           /* bit 2 = new S1 */
        if (s2) s |= 8;           /* bit 3 = new S2 */
        enc_state = (unsigned char)(s >> 2);       /* new becomes old */

        switch (s) {
            case 1: case 7: case 8: case 14:
                enc_accum++;  break;           /* +1 step */
            case 2: case 4: case 11: case 13:
                enc_accum--;  break;           /* -1 step */
            case 3: case 12:
                enc_accum += 2;  break;        /* +2 (skipped state) */
            case 6: case 9:
                enc_accum -= 2;  break;        /* -2 (skipped state) */
            /* 0,5,10,15: no movement */
        }
    }

    /* ---- encoder KEY (P45) ---------------------------------- */
    now = timer_ms();
    k   = (unsigned char)((P4PRD >> 5) & 1);   /* 0 = pressed (active LOW) */

    if (k == 0) {
        if (key_debounce < DEBOUNCE_COUNT) {
            key_debounce++;
        }
        if (key_debounce >= DEBOUNCE_COUNT && !key_pressed) {
            /* just pressed */
            key_pressed     = 1;
            key_press_start = now;
        }
    } else {
        if (key_debounce > 0) {
            key_debounce--;
        }
        if (key_debounce == 0 && key_pressed) {
            /* just released */
            if ((unsigned int)(now - key_press_start) >= LONG_MS) {
                key_long_flag = 1;
            } else {
                key_short_flag = 1;
            }
            key_pressed = 0;
        }
    }
    key_prev = key_pressed;

    /* ---- P42 trigger button --------------------------------- */
    k = (unsigned char)((P4PRD >> 2) & 1);     /* 0 = pressed */
    if (k == 0) {
        if (trig_debounce < DEBOUNCE_COUNT) {
            trig_debounce++;
        }
        if (trig_debounce >= DEBOUNCE_COUNT && !trig_pressed) {
            trig_flag    = 1;         /* edge: just pressed */
            trig_pressed = 1;
        }
    } else {
        if (trig_debounce > 0) {
            trig_debounce--;
        }
        trig_pressed = 0;
    }
}

/* ---- query functions — read & clear ---------------------------- */

signed char input_enc_dir(void)
{
    /* PJRC algorithm counts 4 edges per detent — divide by 4.
       CW rotation produces +4, CCW produces -4 per click. */
    if (enc_accum >= 4) {
        enc_accum -= 4;
        return 1;
    } else if (enc_accum <= -4) {
        enc_accum += 4;
        return -1;
    }
    return 0;
}

unsigned char input_enc_turned(void)
{
    return (enc_accum != 0) ? 1 : 0;
}

unsigned char input_key_short(void)
{
    unsigned char v = key_short_flag;
    key_short_flag = 0;
    return v;
}

unsigned char input_key_long(void)
{
    unsigned char v = key_long_flag;
    key_long_flag = 0;
    return v;
}

unsigned char input_key_held(void)
{
    return key_pressed;
}

unsigned char input_trigger(void)
{
    unsigned char v = trig_flag;
    trig_flag = 0;
    return v;
}

unsigned char input_trigger_held(void)
{
    return trig_pressed;
}
