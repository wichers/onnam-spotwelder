/**
 * @file    welder.c
 * @brief   Non-blocking weld-cycle state machine, zero-cross synchronised.
 *
 *   Hardware:
 *     P12 = arm/protection (KRC246 chain via PNP; needs pulse sequence
 *           to charge the 1 µF cap, then continuous pumping to hold)
 *     P13 = big relay / weld fire (HIGH = coil ON)
 *           relay: operate 15 ms, release 5 ms (excl. bounce)
 *     P11 = zero-cross detect input (PC817: HIGH around mains zero)
 *     P74 = piezo beeper
 *     P42 = trigger — must be HELD for the whole cycle (safety switch
 *           is in the AC path; releasing it opens the load anyway)
 *
 *   Sequence (per pulse, ZC enabled):
 *     wait ZC edge + 5 ms → coil ON  → contacts close at a zero (+15 ms)
 *     wait ZC edge + 5 ms → coil OFF → contacts open  at a zero (+5 ms)
 *
 *   Full cycle:
 *     IDLE → FIRE_WAIT (1 s) → [SYNC_ON → FIRE(P.1) → SYNC_OFF] →
 *     PAUSE (dLAy) → [SYNC_ON → FIRE(P.2) → SYNC_OFF] → DONE (beep)
 *
 *   Releasing P42 at any point ends the cycle safely.
 */

#include "spotwelder.h"
#include "timer.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "welder.h"

/* ---- timing constants ---------------------------------------------- */
#define FIRE_DELAY_MS       1000    /* trigger → first pulse            */
#define ZC_ON_OFFSET_US     5000UL  /* ZC edge → coil energise          */
#define ZC_OFF_OFFSET_US    5000UL  /* ZC edge → coil de-energise       */
#define ZC_SYNC_TIMEOUT_MS  100     /* no ZC edge → no mains → abort    */
#define ZC_LOCKOUT_US       3000UL  /* opto bounce lockout              */
#define DONE_BEEP_MS        200     /* end-of-cycle beep                */

/* ------------------------------------------------------------------ */
typedef enum {
    WS_IDLE = 0,
    WS_FIRE_WAIT,        /* hold-to-fire delay before first pulse      */
    WS_SYNC_ON,          /* armed — wait ZC edge + offset → coil ON    */
    WS_FIRE,             /* coil ON, count down pulse duration         */
    WS_SYNC_OFF,         /* wait ZC edge + offset → coil OFF           */
    WS_PAUSE,            /* between preweld and weld pulses            */
    WS_DONE              /* disarm, beep, back to idle                 */
} WelderState;

static WelderState   ws;
static unsigned int  state_start_ms;  /* ms when current state entered  */
static unsigned char pulse_idx;       /* 0 = preweld (P.1), 1 = weld (P.2) */

#if ZERO_CROSS_ENABLED
static unsigned char zc_prev;         /* P11 sample for edge detection  */
static unsigned char zc_seen;         /* 1 = edge captured this sync    */
static unsigned long zc_edge_us;      /* timer_us() at captured edge    */
#endif

/* ---- beep (non-blocking, ~500 Hz piezo toggle) --------------------- */
static unsigned int  beep_end_ms;
static unsigned char beep_on;

static void beep_start(unsigned int duration_ms)
{
    beep_end_ms = timer_ms() + duration_ms;
    beep_on     = 0;
    P74         = PORT_OFF;
}

static void beep_update(void)
{
    unsigned int now;
    if (beep_end_ms == 0) return;

    now = timer_ms();
    if ((signed int)(now - beep_end_ms) >= 0) {
        P74         = PORT_OFF;
        beep_end_ms = 0;
        return;
    }
    if ((unsigned char)(now & 1) != (beep_on & 1)) {
        beep_on = (unsigned char)(now & 1);
        if (beep_on) {
            P74 = PORT_ON;
        } else {
            P74 = PORT_OFF;
        }
    }
}

/* ---- arm chain helpers --------------------------------------------- */

/* ~1 ms busy-wait @ 2 MHz for the arm pulse */
static void arm_delay(void)
{
    volatile unsigned int i;
    for (i = 0; i < 330; i++) {
    }
}

/* Charge the KRC246 arming cap: LOW → 1 ms → HIGH → 1 ms → LOW */
static void arm_p12(void)
{
    P12 = PORT_OFF;
    arm_delay();
    P12 = PORT_ON;
    arm_delay();
    P12 = PORT_OFF;
}

/* Keep the 1 µF arming cap topped up while the relay must hold.
   Toggle every 1 ms (~500 Hz pump).                                   */
static void arm_pump(unsigned int now)
{
    P12 = (unsigned char)((now & 1) ? PORT_ON : PORT_OFF);
}

/* ---- pulse duration for the current pulse -------------------------- */
static unsigned int pulse_duration(void)
{
    return (pulse_idx == 0) ? menu_get_preweld() : menu_get_weld();
}

/* ---- everything off, back to idle ---------------------------------- */
static void all_off(void)
{
    P13 = PORT_OFF;
    P12 = PORT_ON;      /* disarm (HIGH = PNP OFF) */
    display_colon(0);
}

/* ---- public --------------------------------------------------------- */

void welder_init(void)
{
    /* P03 LOW → 12V mode on output transformer (LNK564P feedback) */
    P0FC.byte &= (unsigned char)~0x08;   /* P03 = GPIO */
    P0CR3 = PORT_OUTPUT;
    P03   = PORT_OFF;          /* 12V mode */

    /* ADC off → Port 1 = digital GPIO */
    ADCCR1 = 0x00;
    ADCCR2 = 0x00;

    /* P12 = arm, P13 = big relay — outputs, safe state */
    P1CR2 = PORT_OUTPUT;   P12 = PORT_ON;    /* HIGH = disarmed        */
    P1CR3 = PORT_OUTPUT;   P13 = PORT_OFF;   /* LOW  = relay off       */

    /* P11 = zero-cross input (no pull-up — PC817 + 20k drives it) */
    P1CR1 = PORT_INPUT;

    /* P25 small relay — push-pull output (main.c turns it ON at boot) */
    P2FC.byte &= (unsigned char)~0x20;   /* GPIO */
    P2OUTCR   &= (unsigned char)~0x20;   /* push-pull */
    P2CR5 = PORT_OUTPUT;
    P25   = PORT_OFF;

    /* P74 piezo output */
    P7CR4 = PORT_OUTPUT;
    P74   = PORT_OFF;

    ws          = WS_IDLE;
    beep_end_ms = 0;
}

void welder_start(void)
{
    if (ws != WS_IDLE) return;
    ws             = WS_FIRE_WAIT;
    state_start_ms = timer_ms();
    display_colon(3);              /* colon ON = pre-fire delay */
}

void welder_abort(void)
{
    all_off();
    ws = WS_IDLE;
}

unsigned char welder_is_active(void)
{
    return (ws != WS_IDLE);
}

/* ---- state machine --------------------------------------------------
   Called every main-loop iteration.  Non-blocking.
   -------------------------------------------------------------------- */
void welder_run(void)
{
    unsigned int now, elapsed;

    beep_update();

    if (ws == WS_IDLE) return;

    now     = timer_ms();
    elapsed = (unsigned int)(now - state_start_ms);

    /* Safety: releasing the trigger ends the cycle at any point.
       (During WS_SYNC_OFF the relay must still switch off cleanly —
        handled below; here we only guard the earlier states.)          */
    if (ws != WS_SYNC_OFF && ws != WS_DONE && !input_trigger_held()) {
        all_off();
        ws = WS_DONE;
        state_start_ms = now;
    }

    switch (ws) {

    case WS_IDLE:
        break;

    /* ---- hold-to-fire delay ------------------------------------ */
    case WS_FIRE_WAIT:
        {
            unsigned int remaining;
            if (elapsed >= FIRE_DELAY_MS) {
                remaining = 0;
            } else {
                remaining = FIRE_DELAY_MS - elapsed;
            }
            display_number(remaining);

            if (remaining == 0) {
                display_colon(0);
                pulse_idx = 0;
                /* P.1 = 0 → skip preweld entirely */
                if (pulse_duration() == 0) {
                    pulse_idx = 1;
                }
                arm_p12();                 /* charge the arm cap      */
#if ZERO_CROSS_ENABLED
                ws             = WS_SYNC_ON;
                state_start_ms = timer_ms();
                zc_seen        = 0;
                zc_prev        = P1PRD & 0x02;
#else
                P13            = PORT_ON;
                ws             = WS_FIRE;
                state_start_ms = timer_ms();
#endif
            }
        }
        break;

#if ZERO_CROSS_ENABLED
    /* ---- wait for ZC edge + offset, then energise coil ---------- */
    case WS_SYNC_ON:
        arm_pump(now);

        if (!zc_seen) {
            unsigned char cur = P1PRD & 0x02;
            if (cur != zc_prev) {
                zc_seen    = 1;
                zc_edge_us = timer_us();
            }
            zc_prev = cur;

            /* no edge → no mains → abort without firing */
            if (elapsed >= ZC_SYNC_TIMEOUT_MS) {
                all_off();
                ws             = WS_DONE;
                state_start_ms = now;
            }
        } else {
            if ((timer_us() - zc_edge_us) >= ZC_ON_OFFSET_US) {
                P13            = PORT_ON;  /* contacts close ~15 ms
                                              later, at a zero        */
                ws             = WS_FIRE;
                state_start_ms = timer_ms();
            }
        }
        break;
#endif

    /* ---- pulse: coil ON, count down ----------------------------- */
    case WS_FIRE:
        {
            unsigned int dur = pulse_duration();
            unsigned int remaining;

            arm_pump(now);

            if (elapsed >= dur) {
                remaining = 0;
            } else {
                remaining = dur - elapsed;
            }
            display_number(remaining);

            if (remaining == 0) {
#if ZERO_CROSS_ENABLED
                ws             = WS_SYNC_OFF;
                state_start_ms = now;
                zc_seen        = 0;
                zc_prev        = P1PRD & 0x02;
#else
                P13 = PORT_OFF;
                if (pulse_idx == 0) {
                    pulse_idx      = 1;
                    ws             = WS_PAUSE;
                } else {
                    all_off();
                    ws             = WS_DONE;
                }
                state_start_ms = now;
#endif
            }
        }
        break;

#if ZERO_CROSS_ENABLED
    /* ---- wait for ZC edge + offset, then de-energise coil -------- */
    case WS_SYNC_OFF:
        arm_pump(now);

        {
            unsigned char done_off = 0;

            if (!zc_seen) {
                unsigned char cur = P1PRD & 0x02;
                if (cur != zc_prev) {
                    zc_seen    = 1;
                    zc_edge_us = timer_us();
                }
                zc_prev = cur;

                if (elapsed >= ZC_SYNC_TIMEOUT_MS) {
                    done_off = 1;          /* no edge → force off     */
                }
            } else {
                if ((timer_us() - zc_edge_us) >= ZC_OFF_OFFSET_US) {
                    done_off = 1;          /* contacts open ~5 ms
                                              later, at a zero        */
                }
            }

            if (done_off) {
                P13 = PORT_OFF;
                if (pulse_idx == 0 && input_trigger_held()) {
                    pulse_idx      = 1;
                    ws             = WS_PAUSE;
                } else {
                    all_off();
                    ws             = WS_DONE;
                }
                state_start_ms = now;
            }
        }
        break;
#endif

    /* ---- pause between preweld and weld pulses ------------------ */
    case WS_PAUSE:
        arm_pump(now);                     /* keep armed through pause */

        if (elapsed >= menu_get_delay()) {
#if ZERO_CROSS_ENABLED
            ws             = WS_SYNC_ON;
            state_start_ms = now;
            zc_seen        = 0;
            zc_prev        = P1PRD & 0x02;
#else
            P13            = PORT_ON;
            ws             = WS_FIRE;
            state_start_ms = now;
#endif
        }
        break;

    /* ---- disarm and finish -------------------------------------- */
    case WS_DONE:
        all_off();                         /* guarantee safe state    */
        beep_start(DONE_BEEP_MS);
        input_trigger();                   /* drain stale press edge  */
        ws = WS_IDLE;
        break;

    } /* switch */
}
