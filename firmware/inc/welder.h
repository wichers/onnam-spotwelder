/**
 * @file    welder.h
 * @brief   Non-blocking weld-cycle state machine with P11 zero-cross sync.
 */

#ifndef WELDER_H
#define WELDER_H

/* ---- Compile-time feature flags ----------------------------------- */
/* 1 = synchronise relay switching to mains zero crossings (polled P11).
   0 = switch immediately (no mains needed — bench testing).           */
#define ZERO_CROSS_ENABLED  1

void welder_init(void);
void welder_run(void);

void welder_start(void);             /* begin a weld cycle */
void welder_abort(void);             /* emergency stop */

unsigned char welder_is_active(void);

#endif /* WELDER_H */
