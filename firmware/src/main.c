/**
 * @file    main.c
 * @brief   Spotwelder firmware — main loop and module initialisation.
 *
 *   Modules:
 *     timer    — interrupt-driven µs/ms counter (TCA0 + TBT ISRs)
 *     display  — 4-digit 7-seg multiplexed display + letter patterns
 *     input    — quadrature encoder + debounced KEY + P42 trigger
 *     menu     — 3-parameter menu (P.1 / dLAy / P.2) with flash & alternate
 *     welder   — non-blocking weld-cycle state machine (P11 ZC + P12/P13)
 *     test     — relay timing test + timer validation (TEST_MODE only)
 *
 *   Display refresh is driven by the TBT ISR (timer.c) — no polling needed.
 *
 *   TEST_MODE: 0 = normal production, 1 = relay test, 2 = timer validate
 *
 *   Top-level dispatch:
 *     If menu active  → menu_run()
 *     Else            → welder_run() + poll for trigger / menu-enter
 *
 *   P42  — start weld cycle
 *   KEY  — long press (>=1 s) enters menu / exits menu
 *          short press advances menu parameter
 */
#include "spotwelder.h"
#include "timer.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "welder.h"
#include "test.h"

/* ---- Build-mode selection ----------------------------------------- */
#define TEST_MODE  0   /* 0=normal, 1=relay test, 2=timer validate,
                          3=zero-cross monitor                         */

/* ---- busy-wait delay for startup relay (timer not needed) ---- */
static void delay_ms_init(unsigned int ms)
{
    volatile unsigned int i;
    volatile unsigned int j;
    for (j = 0; j < ms; j++) {
        for (i = 0; i < 330; i++) {
            /* ~1 ms @ 2 MHz */
        }
    }
}

/* ---- main --------------------------------------------------------- */

void main(void)
{
    unsigned int last_input_ms;

    /* ---- hardware init -------------------------------------------- */
    display_init();
    timer_init();
    input_init();
    welder_init();
    menu_init();

    /* Small-relay startup delay (500 ms) — blocking, one-time */
    delay_ms_init(500);
    P25 = PORT_ON;

    /* Start in navigation mode (production) or test mode */
#if TEST_MODE == 0
    menu_enter();
#elif TEST_MODE == 1
    test_relay_init();
#elif TEST_MODE == 2
    test_timer_init();
#elif TEST_MODE == 3
    test_zc_init();
#endif

    last_input_ms = 0;

    /* ---- main loop ------------------------------------------------ */
    for (;;) {
        /* Poll inputs at ~1 ms intervals (debounce needs stable samples
           spread over time — 1 ms gives 5 ms for 5-sample debounce).   */
        if ((unsigned int)(timer_ms() - last_input_ms) >= 1) {
            input_poll();
            last_input_ms = timer_ms();
        }

#if TEST_MODE == 0
        /* ======== Production welder ================================ */

        /* Always run the welder — drives the state machine while a
           cycle is active and the end-of-cycle beep afterwards.      */
        welder_run();

        if (menu_is_active()) {
            menu_run();

            /* P42 trigger during menu → exit menu and start weld */
            if (input_trigger() && !welder_is_active()) {
                menu_exit();
                welder_start();
            }
        } else if (!welder_is_active()) {
            /* weld cycle finished → back to menu navigation */
            menu_enter();
        }

        /* (colon is controlled by the welder during a cycle:
            ON = pre-fire delay, OFF = firing/countdown)               */

#elif TEST_MODE == 1
        /* ======== Relay timing test ================================ */
        if (menu_is_active()) {
            menu_run();

            /* P42 trigger during menu → exit menu, return to test */
            if (input_trigger()) {
                menu_exit();
            }
            /* KEY long → exit menu */
            if (input_key_long()) {
                menu_exit();
            }
        } else {
            test_relay_run();

            /* KEY long → enter menu to adjust parameters */
            if (input_key_long()) {
                menu_enter();
            }
        }

#elif TEST_MODE == 2
        /* ======== Timer validation ================================= */
        if (menu_is_active()) {
            menu_run();

            /* KEY long → exit menu */
            if (input_key_long()) {
                menu_exit();
            }
        } else {
            test_timer_run();

            /* KEY long → enter menu to adjust params */
            if (input_key_long()) {
                menu_enter();
            }
        }

#elif TEST_MODE == 3
        /* ======== Zero-cross monitor =============================== */
        test_zc_run();
#endif
    }
}
