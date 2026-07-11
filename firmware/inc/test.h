/**
 * @file    test.h
 * @brief   Test harness: relay timing test + timer validation.
 *
 *   Two standalone, non-blocking state machines for validating
 *   hardware subsystems before running the full welder.
 *
 *   Relay test  — auto-starts on boot, fires relay for configured
 *                 time, counts down on display. Encoder adjusts
 *                 timing, P42 re-triggers.
 *
 *   Timer test  — live ms counter on display, piezo toggles at 1 Hz
 *                 (scope-verifiable), P42 toggles relay as marker.
 */

#ifndef TEST_H
#define TEST_H

/* ---- Relay test --------------------------------------------------- */
void test_relay_init(void);
void test_relay_run(void);

/* ---- Timer validation --------------------------------------------- */
void test_timer_init(void);
void test_timer_run(void);

/* ---- Zero-cross monitor ------------------------------------------- */
void test_zc_init(void);
void test_zc_run(void);

#endif /* TEST_H */
