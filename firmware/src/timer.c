/**
 * @file    timer.c
 * @brief   Interrupt-driven hardware timers: TCA0 (µs counter) + TBT (ms tick + display).
 *
 *   TCA0 — Free-running 16-bit µs counter, extended to 32-bit via INTTCA0 ISR.
 *     Clock:  fcgck/2 = 2 MHz / 2 = 1 MHz  (1 tick = 1 µs)
 *     Mode:   timer mode  (TA0M = 00), match at 0xFFFF
 *     Period: 65.536 ms  (INTTCA0 fires on match, counter auto-clears)
 *
 *   TBT  — Millisecond tick + display multiplex refresh via INTTBT ISR.
 *     Clock:  fcgck/2^10 = 1953 Hz  (512 µs period)
 *     Accumulates 512 µs per tick → 1 ms carry → ms_counter.
 *     Each ISR also advances one display digit; full refresh at ~488 Hz.
 *
 *   No software polling — all timing is hardware-interrupt-driven.
 */

#include "spotwelder.h"
#include "timer.h"
#include "display.h"

/* ---- Interrupt enable bits ---------------------------------------
   Mapping confirmed via INTTBT: bit = (0xFFFE - vector) / 2.
   Sources 0-7 → EIRL, 8-15 → EIRH.
     INTTBT   vector 0xFFF4 → source  5 → EIRL bit 5  (confirmed)
     INTTCA0  vector 0xFFE2 → source 14 → EIRH bit 6
     INT5     vector 0xFFEE → source  8 → EIRH bit 0                  */
#define EIRL_INTTBT    0x20   /* EIRL bit 5 — INTTBT enable            */
#define EIRH_INTTCA0   0x40   /* EIRH bit 6 — INTTCA0 enable           */

/* ---- ISR-shared variables (volatile — accessed from ISR + main) ---- */
static volatile unsigned long overflow_count;  /* INTTCA0 ISR: 32-bit µs extension */
static volatile unsigned int  ms_counter;      /* INTTBT  ISR: milliseconds          */

/* ---- timer_init -------------------------------------------------------
   Configures both TCA0 and TBT, enables their interrupts in EIRL.
   Must be called once before any other timer function.
   -------------------------------------------------------------------- */
void timer_init(void)
{
    /* (1) Enable TCA0 peripheral clock.
       REAL FM42 layout (datasheet p.149): TCA0EN = POFFCR0 bit 0
       (bits 3/2 are reserved — the excerpt that said bit 2 was wrong). */
    POFFCR0 = 0x03;    /* TCA0EN + TCA1EN */

    /* (2) STOP the timer first.  The serial boot ROM uses TCA0 for
       baud-rate detection (TA0MOD=0x5E, pulse width mode) and leaves
       it RUNNING — and TA0MOD is write-locked while TA0S=1.           */
    TA0CR = 0x00;

    /* (3) TA0MOD: timer mode, clock = fcgck/2 = 1 MHz.
       REAL bit layout (proven by boot-ROM example, datasheet p.345):
       DBE(7) TED(6) MCAP/METT(5) CK(4:3) M(2:0)
       DBE=0, TED=0, MCAP=0, CK=11 (fcgck/2), M=000 (timer mode)
       Value: 0b00011000 = 0x18                                        */
    TA0MOD = 0x18;

    /* (4) TA0DRA = 0xFFFF — match at 65535, INTTCA0 fires, counter
       clears.  Explicit byte order: low first (temp buffer), then
       high (commits both) — required by §13.4.1.4.                    */
    _TA0DRA.byte[0] = 0xFF;
    _TA0DRA.byte[1] = 0xFF;

    /* (5) TA0CR: TA0ACAP=1 + TA0S=1 (start).
       REAL bit layout (datasheet p.151, verified by PDF column x-coords):
       OVE(7) TFF(6) NC(5:4) -(3) -(2) ACAP/MPPG(1, shared) S(0).
       ACAP shares bit 1 with MPPG (mode-dependent); bits 3/2 reserved.
       Auto capture is REQUIRED for timer_us(): reading TA0DRBL latches
       the live counter (§13.4.1.3).
       Value: 0b00000011 = 0x03                                        */
    TA0CR = 0x03;

    /* (6) Software state init */
    overflow_count = 0;
    ms_counter     = 0;

    /* (7) TBT: TBTCK=110 → fcgck/2^10 = 1953 Hz (per datasheet table:
       000=2^22, 001=2^20, 010=2^15, 011=2^13, 100=2^12, 101=2^11,
       110=2^10, 111=2^8).
       Set frequency first with TBTEN=0, then enable (datasheet note 3). */
    TBTCR = 0x06;      /* TBTCK=110, TBTEN=0 */
    TBTCR = 0x0E;      /* TBTCK=110, TBTEN=1 */

    /* (8) Enable timer interrupts: INTTBT in EIRL, INTTCA0 in EIRH */
    EIRL |= EIRL_INTTBT;
    EIRH |= EIRH_INTTCA0;
}

/* ---- INTTCA0 ISR (vector 0xFFE2) -----------------------------------
   Fires every 65.536 ms when TCA0 counter matches TA0DRA (0xFFFF).
   Extends the 16-bit hardware counter to 32-bit range for timer_us().
   -------------------------------------------------------------------- */
void __interrupt isr_tca0(void)
{
    /* Read TA0SR to clear match/overflow flags (side effect).
       In timer mode, the counter auto-clears on match.                 */
    if (TA0SR) {
        /* read-and-clear: flags are cleared, value discarded */
    }

    overflow_count++;
}

/* ---- INTTBT ISR (vector 0xFFF4) -----------------------------------
   Fires at ~1953 Hz (every 512 µs).
   Accumulates sub-ms ticks into ms_counter, and advances one digit
   of the multiplexed display.
   -------------------------------------------------------------------- */
void __interrupt isr_tbt(void)
{
    static unsigned int tbt_accum;  /* µs accumulator, 0-999 */

    tbt_accum += 512;               /* 512 µs per TBT tick */
    while (tbt_accum >= 1000) {
        tbt_accum -= 1000;
        ms_counter++;
    }

    display_refresh();
}

/* ---- timer_us -------------------------------------------------------
   Returns a 32-bit microsecond timestamp.
   Reads the live 16-bit TCA0 counter via TA0DRB auto-capture,
   combined with the overflow count from the INTTCA0 ISR.

   IMPORTANT (§13.4.1.3): the capture is triggered by the 8-bit read
   of TA0DRBL; TA0DRBH is latched at that same moment.  The bytes MUST
   be read as TA0DRBL first, then TA0DRBH — a 16-bit word access does
   not guarantee this order, so read the bytes explicitly.

   Race-safe: re-reads until overflow_count is stable around the
   capture (an INTTCA0 between the reads restarts the sample).
   Range: ~71 minutes before wraparound.
   -------------------------------------------------------------------- */
unsigned long timer_us(void)
{
    unsigned char lo;
    unsigned char hi;
    unsigned long ovf1;
    unsigned long ovf2;

    do {
        ovf1 = overflow_count;
        if (TA0SR) {
            /* read clears capture-completion flags — required so the
               next TA0DRBL read latches a fresh capture              */
        }
        lo   = _TA0DRB.byte[0];  /* capture: counter latched on this read */
        hi   = _TA0DRB.byte[1];  /* high byte latched at the same moment  */
        ovf2 = overflow_count;
    } while (ovf1 != ovf2);

    return (ovf2 << 16) | ((unsigned long)hi << 8) | (unsigned long)lo;
}

/* ---- timer_ms -------------------------------------------------------
   Returns milliseconds since boot (wraps every ~65 seconds).
   Maintained by the TBT ISR at 1953 Hz — accurate to ~0.5 ms.
   Double-read provides atomic access on 8-bit CPU.
   -------------------------------------------------------------------- */
unsigned int timer_ms(void)
{
    unsigned int ms1;
    unsigned int ms2;

    do {
        ms1 = ms_counter;
        ms2 = ms_counter;
    } while (ms1 != ms2);

    return ms2;
}

/* ---- timer_elapsed_us / timer_elapsed_ms ---------------------------
   Convenience wrappers for measuring elapsed time.
   -------------------------------------------------------------------- */

unsigned long timer_elapsed_us(unsigned long start)
{
    return timer_us() - start;
}

/* Diagnostic: how often has INTTCA0 fired?  Expect +15/s (65.5 ms). */
unsigned int timer_debug_ovf(void)
{
    return (unsigned int)overflow_count;
}

unsigned int timer_elapsed_ms(unsigned int start)
{
    return timer_ms() - start;
}
