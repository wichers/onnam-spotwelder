/**
 * @file    input.h
 * @brief   Encoder (quadrature), KEY button, and P42 trigger input.
 */

#ifndef INPUT_H
#define INPUT_H

void input_init(void);
void input_poll(void);               /* call every main loop iteration */

unsigned char input_enc_turned(void);  /* encoder moved this poll */
signed char   input_enc_dir(void);     /* +1 CW, -1 CCW, 0 no move */

unsigned char input_key_short(void);   /* KEY released after < 500 ms */
unsigned char input_key_long(void);    /* KEY held ≥ 1000 ms */
unsigned char input_key_held(void);    /* KEY currently pressed (raw) */

unsigned char input_trigger(void);      /* P42 pressed (edge, latched)  */
unsigned char input_trigger_held(void); /* P42 currently held (level)   */

#endif /* INPUT_H */
