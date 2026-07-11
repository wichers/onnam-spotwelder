/**
 * @file    timer.h
 * @brief   Interrupt-driven hardware timers: TCA0 (µs) + TBT (display refresh).
 *
 *   TCA0 runs at 1 MHz (1 tick = 1 µs) with INTTCA0 interrupt for 32-bit
 *   extension.  TBT drives display_refresh() via INTTBT at ~2 kHz.
 *   No software polling — all timing is hardware-interrupt-driven.
 */

#ifndef TIMER_H
#define TIMER_H

void timer_init(void);

unsigned long timer_us(void);                 /* microseconds since boot (32-bit) */
unsigned int  timer_ms(void);                 /* milliseconds (wraps ~65 s)       */

unsigned long timer_elapsed_us(unsigned long start);
unsigned int  timer_elapsed_ms(unsigned int start);

unsigned int  timer_debug_ovf(void);   /* INTTCA0 overflow count (low 16) */

#endif /* TIMER_H */
