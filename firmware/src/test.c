/**
 * @file    test.c
 * @brief   Test harness: relay timing + timer validation.
 *
 *   Relay test  — auto-starts on boot (2 s delay), fires P25 relay
 *                 for a configurable time, counts down on display.
 *                 Encoder adjusts on-time, P42 re-triggers.
 *
 *   Timer test  — live ms counter on display, P74 piezo toggles
 *                 at 1 Hz (scope-verifiable), colon blinks at 2 Hz,
 *                 P42 toggles P25 relay as a scope marker.
 */

#include "spotwelder.h"
#include "timer.h"
#include "display.h"
#include "input.h"
#include "test.h"

/* ---- shared value table (same as menu.c) -------------------------- */
static const unsigned int value_table[26] = {
      0,   10,   20,   30,   40,   50,   60,   80,  100,  120,
    150,  200,  250,  300,  400,  500,  600,  800, 1000, 1200,
   1500, 2000, 2500, 3000, 4000, 5000
};
#define VALUE_COUNT  26

/* ================================================================== */
/*  RELAY TIMING TEST  (P13 big relay, P12 arm chain)                  */
/* ================================================================== */

/* Delay between trigger (button press) and relay firing.
   The switch/safety must be enabled before the relay actually fires. */
#define FIRE_DELAY_MS  1000

/* ---- Zero-cross synchronised switching ----------------------------
   Relay: operate time 15 ms, release time 5 ms (excl. bounce).
   Mains 50 Hz → ZC every 10 ms.  Both P11 edges are zero crossings.

   Close at a ZC:  energise at edge+5 ms → contacts close at edge+20 ms
   Open  at a ZC:  de-energise at edge+5 ms → contacts open at edge+10 ms

   ZC_SYNC_FIRE 0 reverts to immediate (unsynchronised) switching.    */
#define ZC_SYNC_FIRE       1
#define ZC_ON_OFFSET_US    5000UL   /* edge → coil energise            */
#define ZC_OFF_OFFSET_US   5000UL   /* edge → coil de-energise         */
#define ZC_SYNC_TIMEOUT_MS 100      /* no edge → no mains              */

typedef enum {
    TR_IDLE = 0,         /* show on-time, wait for trigger             */
    TR_FIRE_WAIT,        /* trigger received — delay before firing     */
    TR_SYNC_ON,          /* armed — wait for ZC edge + offset, then ON */
    TR_FIRING,           /* relay ON, display counts down              */
    TR_SYNC_OFF,         /* wait for ZC edge + offset, then OFF        */
    TR_BEEP              /* relay OFF, show "donE", beep               */
} RelayTestState;

static RelayTestState tr_state;
static unsigned int   tr_state_ms;     /* entry timestamp              */
static unsigned int   tr_on_time;      /* configured on-time (ms)      */
static unsigned char  tr_value_idx;    /* index into value_table       */
static unsigned int   tr_beep_end;     /* beep end timestamp           */
static unsigned char  tr_beep_on;      /* beep toggle phase            */
static unsigned char  tr_need_hold;    /* 1 = button must stay held    */
static unsigned char  tr_sync_prev;    /* P11 sample for edge detect   */
static unsigned char  tr_sync_seen;    /* 1 = edge captured            */
static unsigned long  tr_sync_edge_us; /* timer_us() at captured edge  */

void test_relay_init(void)
{
    tr_state      = TR_IDLE;
    tr_state_ms   = timer_ms();
    tr_value_idx  = 23;                 /* value_table[23] = 3000 ms   */
    tr_on_time    = value_table[tr_value_idx];
    tr_beep_end   = 0;
    tr_beep_on    = 0;

    /* Big relay OFF, arm chain disarmed */
    P13 = PORT_OFF;
    P12 = PORT_ON;     /* HIGH = PNP OFF = disarmed */

    display_colon(0);
    display_number(tr_on_time);
}

/* ---- short busy-wait for relay arm pulse (~1 ms @ 2 MHz) ---------- */
static void arm_delay(void)
{
    volatile unsigned int i;
    for (i = 0; i < 330; i++) {
        /* ~1 ms */
    }
}

/* ---- arm the KRC246 chain (P12 pulse sequence) -------------------- */
static void arm_p12(void)
{
    P12 = PORT_OFF;    /* LOW  = PNP ON, start charging 1 µF cap      */
    arm_delay();
    P12 = PORT_ON;     /* HIGH = PNP OFF                               */
    arm_delay();
    P12 = PORT_OFF;    /* LOW  = KRC246 chain armed                    */
}

/* ---- relay-test beep (non-blocking, ~500 Hz toggle) --------------- */
static void tr_beep_start(unsigned int duration_ms)
{
    tr_beep_end = timer_ms() + duration_ms;
    tr_beep_on  = 0;
    P74         = PORT_OFF;
}

static void tr_beep_update(void)
{
    unsigned int now;
    if (tr_beep_end == 0) return;

    now = timer_ms();
    if ((signed int)(now - tr_beep_end) >= 0) {
        P74         = PORT_OFF;
        tr_beep_end = 0;
        return;
    }
    /* Toggle at ~500 Hz: flip every 1 ms (LSB of timer_ms) */
    if ((unsigned char)(now & 1) != (tr_beep_on & 1)) {
        tr_beep_on = (unsigned char)(now & 1);
        if (tr_beep_on) {
            P74 = PORT_ON;
        } else {
            P74 = PORT_OFF;
        }
    }
}

void test_relay_run(void)
{
    unsigned int  now, elapsed;
    signed char   enc;

    tr_beep_update();
    now     = timer_ms();
    elapsed = (unsigned int)(now - tr_state_ms);

    switch (tr_state) {

    /* ---- idle: show on-time, adjust with encoder, wait for P42 -- */
    case TR_IDLE:
        display_number(tr_on_time);

        /* encoder adjusts on-time */
        enc = input_enc_dir();
        if (enc != 0) {
            signed short idx = (signed short)tr_value_idx + enc;
            if (idx < 0) idx = VALUE_COUNT - 1;
            else if (idx >= (signed short)VALUE_COUNT) idx = 0;
            tr_value_idx = (unsigned char)idx;
            tr_on_time   = value_table[tr_value_idx];
            display_number(tr_on_time);
        }

        /* P42 → delay, then fire relay (button must stay held) */
        if (input_trigger()) {
            tr_need_hold = 1;
            tr_state    = TR_FIRE_WAIT;
            tr_state_ms = now;
            display_colon(3);            /* colon ON = delay phase */
        }
        break;

    /* ---- pre-fire delay: count down, then arm + fire -------------- */
    case TR_FIRE_WAIT:
        {
            unsigned int remaining;
            if (elapsed >= FIRE_DELAY_MS) {
                remaining = 0;
            } else {
                remaining = FIRE_DELAY_MS - elapsed;
            }
            display_number(remaining);

            /* cancel if button released, or on KEY press */
            if ((tr_need_hold && !input_trigger_held()) ||
                input_key_short() || input_key_long()) {
                display_colon(0);
                tr_state    = TR_IDLE;
                tr_state_ms = now;
                display_number(tr_on_time);
                break;
            }

            if (remaining == 0) {
                display_colon(0);
                arm_p12();               /* arm KRC246 chain          */
#if ZC_SYNC_FIRE
                tr_state       = TR_SYNC_ON;
                tr_state_ms    = timer_ms();
                tr_sync_seen   = 0;
                tr_sync_prev   = P1PRD & 0x02;
#else
                tr_state    = TR_FIRING;
                tr_state_ms = timer_ms();
                P13         = PORT_ON;   /* big relay ON              */
#endif
                display_number(tr_on_time);
            }
        }
        break;

    /* ---- wait for ZC edge + offset, then energise coil ------------ */
    case TR_SYNC_ON:
        /* keep the arming cap pumped while we wait */
        P12 = (unsigned char)((now & 1) ? PORT_ON : PORT_OFF);

        /* button released → abort before firing */
        if ((tr_need_hold && !input_trigger_held()) ||
            input_key_short() || input_key_long()) {
            P13 = PORT_OFF;
            P12 = PORT_ON;               /* disarm                    */
            tr_state    = TR_IDLE;
            tr_state_ms = now;
            display_number(tr_on_time);
            break;
        }

        if (!tr_sync_seen) {
            unsigned char cur = P1PRD & 0x02;
            if (cur != tr_sync_prev) {
                tr_sync_seen    = 1;
                tr_sync_edge_us = timer_us();
            }
            tr_sync_prev = cur;

            /* no edge → no mains → abort without firing */
            if (elapsed >= ZC_SYNC_TIMEOUT_MS) {
                P13 = PORT_OFF;
                P12 = PORT_ON;           /* disarm                    */
                tr_state    = TR_IDLE;
                tr_state_ms = now;
                display_number(tr_on_time);
            }
        } else {
            if ((timer_us() - tr_sync_edge_us) >= ZC_ON_OFFSET_US) {
                P13         = PORT_ON;   /* coil ON — contacts close
                                            ~15 ms later, at a ZC     */
                tr_state    = TR_FIRING;
                tr_state_ms = timer_ms();
                display_number(tr_on_time);
            }
        }
        break;

    /* ---- firing: relay ON, count down on display ----------------- */
    case TR_FIRING:
        {
            unsigned int remaining;
            if (elapsed >= tr_on_time) {
                remaining = 0;
            } else {
                remaining = tr_on_time - elapsed;
            }
            display_number(remaining);

            /* Charge pump: keep toggling P12 to recharge the 1 µF cap
               so the KRC246 chain stays energised while firing.
               Toggle every 1 ms (LSB of timer_ms).                    */
            P12 = (unsigned char)((now & 1) ? PORT_ON : PORT_OFF);

            /* end cycle when button is released (safety), or on KEY */
            if ((tr_need_hold && !input_trigger_held()) ||
                input_key_short() || input_key_long()) {
                remaining = 0;   /* force done */
            }

            if (remaining == 0) {
#if ZC_SYNC_FIRE
                /* de-energise synchronised to a ZC edge */
                tr_state       = TR_SYNC_OFF;
                tr_state_ms    = now;
                tr_sync_seen   = 0;
                tr_sync_prev   = P1PRD & 0x02;
#else
                P13           = PORT_OFF;
                P12           = PORT_ON;    /* disarm (HIGH = PNP OFF) */
                tr_state      = TR_BEEP;
                tr_state_ms   = now;
                tr_beep_start(200);             /* 200 ms beep        */
                /* show "donE" */
                {
                    unsigned char msg[4] = { CHAR_d, CHAR_o, CHAR_n, CHAR_E };
                    display_string(msg, 0);
                }
#endif
            }
        }
        break;

    /* ---- wait for ZC edge + offset, then de-energise coil --------- */
    case TR_SYNC_OFF:
        /* relay must stay held until the synchronised switch-off */
        P12 = (unsigned char)((now & 1) ? PORT_ON : PORT_OFF);

        {
            unsigned char done_off = 0;

            if (!tr_sync_seen) {
                unsigned char cur = P1PRD & 0x02;
                if (cur != tr_sync_prev) {
                    tr_sync_seen    = 1;
                    tr_sync_edge_us = timer_us();
                }
                tr_sync_prev = cur;

                /* no edge (no mains?) → force off anyway */
                if (elapsed >= ZC_SYNC_TIMEOUT_MS) {
                    done_off = 1;
                }
            } else {
                if ((timer_us() - tr_sync_edge_us) >= ZC_OFF_OFFSET_US) {
                    done_off = 1;    /* coil OFF — contacts open
                                        ~5 ms later, at a ZC          */
                }
            }

            if (done_off) {
                P13           = PORT_OFF;
                P12           = PORT_ON;    /* disarm (HIGH = PNP OFF) */
                tr_state      = TR_BEEP;
                tr_state_ms   = now;
                tr_beep_start(200);             /* 200 ms beep        */
                /* show "donE" */
                {
                    unsigned char msg[4] = { CHAR_d, CHAR_o, CHAR_n, CHAR_E };
                    display_string(msg, 0);
                }
            }
        }
        break;

    /* ---- done: show "donE" + beep for 1 s, then back to idle ----- */
    case TR_BEEP:
        if (elapsed >= 1000) {
            tr_state    = TR_IDLE;
            tr_state_ms = now;
            /* drain any stale press edge — a new cycle needs a fresh
               press in IDLE (prevents auto-restart after abort)      */
            input_trigger();
            display_number(tr_on_time);
        }
        break;

    } /* switch */
}


/* ================================================================== */
/*  TIMER VALIDATION  (P25 as scope marker)                            */
/* ================================================================== */

static unsigned int  tt_last_toggle;   /* last P25 toggle timestamp     */
static unsigned int  tt_last_beep;     /* last piezo edge timestamp     */
static unsigned char tt_p25_state;     /* 0=off, 1=on                   */
static unsigned char tt_piezo_state;   /* 0=off, 1=on                   */
static unsigned char tt_disp_mode;     /* encoder-selected display      */

void test_timer_init(void)
{
    tt_last_toggle = timer_ms();
    tt_last_beep   = timer_ms();
    tt_p25_state   = 0;
    tt_piezo_state = 0;
    tt_disp_mode   = 0;
    P25 = PORT_OFF;
    P74 = PORT_OFF;
}

void test_timer_run(void)
{
    unsigned int now, elapsed;

    now = timer_ms();

    /* ---- Piezo toggles at 1 Hz (500 ms on, 500 ms off) ----------- */
    elapsed = (unsigned int)(now - tt_last_beep);
    if (elapsed >= 500) {
        tt_last_beep   = now;
        tt_piezo_state = !tt_piezo_state;
        if (tt_piezo_state) {
            P74 = PORT_ON;
        } else {
            P74 = PORT_OFF;
        }
    }

    /* ---- P42 toggles P25 (scope marker) -------------------------- */
    if (input_trigger()) {
        tt_p25_state = !tt_p25_state;
        if (tt_p25_state) {
            P25 = PORT_ON;
        } else {
            P25 = PORT_OFF;
        }
    }

    /* ---- Display: encoder cycles diagnostic views ----------------
       0: timer_ms   (decimal, wraps at 9999)
       1: timer_us/1000 (decimal — must track view 0; frozen = TCA0 bug)
       2: raw TA0DRB capture (hex — static 0000 = timer stopped,
          static FFFF = auto-capture not enabled)
       3: INTTCA0 overflow count (hex — must increment ~15/s)
       4: TA0CR:TA0MOD readback (hex — expect 0x0118: TA0S=1, timer
          mode CK=fcgck/2.  0x40xx = TA0CR write ignored; xx5E =
          boot-ROM TA0MOD still locked in)
       5: POFFCR0:EIRH readback (hex — expect 0x0340)                */
    {
        signed char enc = input_enc_dir();
        if (enc != 0) {
            if (enc > 0) {
                tt_disp_mode = (unsigned char)((tt_disp_mode >= 5) ? 0 : (tt_disp_mode + 1));
            } else {
                tt_disp_mode = (unsigned char)((tt_disp_mode == 0) ? 5 : (tt_disp_mode - 1));
            }
        }
    }

    switch (tt_disp_mode) {
        case 0:
            display_number(now % 10000);
            break;
        case 1:
            display_number((unsigned int)((timer_us() / 1000UL) % 10000UL));
            break;
        case 2:
            {
                unsigned char lo = _TA0DRB.byte[0];  /* capture trigger */
                unsigned char hi = _TA0DRB.byte[1];
                display_hex16(((unsigned int)hi << 8) | lo);
            }
            break;
        case 3:
            display_hex16(timer_debug_ovf());
            break;
        case 4:
            display_hex16(((unsigned int)TA0CR << 8) | TA0MOD);
            break;
        case 5:
            display_hex16(((unsigned int)POFFCR0 << 8) | EIRH);
            break;
    }

    /* ---- Colon blinks at 2 Hz (~250 ms toggle) ------------------- */
    display_colon((unsigned char)(((now >> 8) & 1) ? 3 : 0));
}


/* ================================================================== */
/*  ZERO-CROSS MONITOR                                                 */
/*                                                                     */
/*  PC817 output on P11: LOW while mains conducts the opto LED,        */
/*  HIGH (20k pull-up) around the mains zero crossing.                 */
/*                                                                     */
/*  Display: P11 rising edges per second.                              */
/*    ~50  = half-wave detection (one pulse per cycle @ 50 Hz)         */
/*    ~100 = full-wave detection (one pulse per half-cycle)            */
/*    0    = no signal (check wiring / mains present)                  */
/*  Colon: live P11 level (on = HIGH = zero-cross window).             */
/* ================================================================== */

/* Opto output bounces at transitions (slow edge through the input
   threshold with the 20k pull-up).  Accept an edge, then ignore any
   further edges for ZC_LOCKOUT_US — real edges are >= 8 ms apart.    */
#define ZC_LOCKOUT_US  3000UL

static unsigned char  zc_prev;         /* previous P11 sample           */
static unsigned int   zc_edges;        /* rising edges this window      */
static unsigned int   zc_window_ms;    /* 1 s window start              */
static unsigned int   zc_count;        /* last completed window count   */
static unsigned long  zc_t_rise;       /* timer_us() at last rising edge  */
static unsigned long  zc_t_fall;       /* timer_us() at last falling edge */
static unsigned long  zc_t_edge;       /* timer_us() at last accepted edge */
static unsigned int   zc_high_01ms;    /* live HIGH width (0.1 ms)       */
static unsigned int   zc_low_01ms;     /* live LOW  width (0.1 ms)       */
static unsigned int   zc_high_disp;    /* published 1x/s for readability */
static unsigned int   zc_low_disp;     /* published 1x/s for readability */
static unsigned char  zc_disp_mode;    /* 0=edges/s, 1=HIGH w, 2=LOW w   */

void test_zc_init(void)
{
    zc_prev      = P1PRD & 0x02;
    zc_edges     = 0;
    zc_window_ms = timer_ms();
    zc_count     = 0;
    zc_t_rise    = 0;
    zc_t_fall    = 0;
    zc_t_edge    = 0;
    zc_high_01ms = 0;
    zc_low_01ms  = 0;
    zc_disp_mode = 0;

    /* Relays safely off */
    P13 = PORT_OFF;
    P12 = PORT_ON;      /* disarmed */
    P25 = PORT_OFF;

    display_colon(0);
    display_number(0);
}

void test_zc_run(void)
{
    unsigned char cur;
    unsigned int  now;
    signed char   enc;
    unsigned long t = 0;

    cur = P1PRD & 0x02;
    now = timer_ms();

    /* edge detection with µs width measurement + bounce lockout */
    t = timer_us();
    if ((t - zc_t_edge) < ZC_LOCKOUT_US) {
        /* inside lockout: absorb bounce silently, track the level */
        zc_prev = cur;
    } else if (cur != zc_prev) {
        if (cur) {
            /* rising edge: LOW phase just ended */
            zc_edges++;
            if (zc_t_fall != 0) {
                zc_low_01ms = (unsigned int)((t - zc_t_fall) / 100UL);
            }
            zc_t_rise = t;
        } else {
            /* falling edge: HIGH phase just ended */
            if (zc_t_rise != 0) {
                zc_high_01ms = (unsigned int)((t - zc_t_rise) / 100UL);
            }
            zc_t_fall = t;
        }
        zc_t_edge = t;
        zc_prev   = cur;
    }

    /* encoder cycles display: edges/s → HIGH width → LOW width */
    enc = input_enc_dir();
    if (enc != 0) {
        if (enc > 0) {
            zc_disp_mode = (unsigned char)((zc_disp_mode >= 2) ? 0 : (zc_disp_mode + 1));
        } else {
            zc_disp_mode = (unsigned char)((zc_disp_mode == 0) ? 2 : (zc_disp_mode - 1));
        }
    }

    /* once per second: publish edge count + widths, restart window */
    if ((unsigned int)(now - zc_window_ms) >= 1000) {
        zc_count     = zc_edges;
        zc_edges     = 0;
        zc_high_disp = zc_high_01ms;
        zc_low_disp  = zc_low_01ms;
        zc_window_ms = now;
    }

    /* Display per mode.  Colon marks the mode:
       off        = edges per second
       upper dot  = HIGH width (0.1 ms units, 100 = 10.0 ms)
       lower dot  = LOW  width (0.1 ms units)                          */
    switch (zc_disp_mode) {
        case 0:
            display_number(zc_count);
            display_colon(0);
            break;
        case 1:
            display_number(zc_high_disp);
            display_colon(1);
            break;
        case 2:
            display_number(zc_low_disp);
            display_colon(2);
            break;
    }
}
