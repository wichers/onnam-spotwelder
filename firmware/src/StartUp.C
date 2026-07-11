/**
 *******************************************************************************
 * @file    StartUp.C
 * @brief   TMP89FM42UG Minimal Startup
 *          fc: 8MHz, fcgck: 2MHz, RAM: 2KB (0x0040-0x083F)
 *******************************************************************************
 */

#define IO_MEM

#include <stdlib.h>
#include "spotwelder.h"

/* TMP89FM42UG: 2KB RAM at 0x0040-0x083F, stack at 0x083F */
#define _BaseSP              0x083F
#define _BYTE_OF_CLEAR       0x0800   /* 2KB RAM */
#define _RAM_TOP_ADDRESS     0x0040

extern INT8_t    _NDataAddr[];
extern INT8_t    _NDataOrg[];
extern INT16_t   _NDataSize;

extern void main(void);

/* Timer ISRs defined in timer.c */
extern void __interrupt isr_tca0(void);
extern void __interrupt isr_tbt(void);

/* Zero-cross detection is polled (welder.c) — INT5 ISR not used. */

void STARTUP( void )
{
    __DI();
    __SP = _BaseSP;

    /* Clear RAM (2KB: 0x0040-0x083E, leave stack byte 0x083F) */
    __HL = _RAM_TOP_ADDRESS;
    __BC = _BYTE_OF_CLEAR - 1;
    __asm(" LD A,0x00");
    __asm("CLR_RAM:");
    __asm(" LD (HL),A");
    __asm(" INC HL");
    __asm(" DEC BC");
    __asm(" JRS F,CLR_RAM");

    /* Initialize n_data section */
    __asm("  LD  IX,__NDataOrg");
    __asm("  LD  IY,__NDataAddr");
    __asm("  LD  WA,__NDataSize");
    __asm("  DEC WA");
    __asm("  J   T,non_n_data");
    __asm("move_n_data:");
    __asm("  LD  C,(IX)");
    __asm("  LD  (IY),C");
    __asm("  INC IX");
    __asm("  INC IY");
    __asm("  DEC WA");
    __asm("  J   F,move_n_data");
    __asm("non_n_data:");

    /* Warm-up counter: stabilize 8MHz oscillator */
    WUCCR = 0x80;
    WUCDR = 0x26;

    /* CPU clock: fcgck = fc/4 = 2MHz */
    CGCR = 0x00;

    /* Disable watchdog */
    WDCTR = 0x00;
    WDCDR = 0xB1;

    /* Clear interrupt latches */
    ILL = 0;
    ILH = 0;
    ILE = 0;
    ILD = 0;

    __EI();
    main();

    for (;;) { ; }
}

void __interrupt OnlyReti(void)   { __asm("NOP"); }
void __interrupt_n OnlyRetn(void) { __asm("NOP"); }

#pragma section const _BaseIntTbl

void * const _ivect[] = {
    OnlyReti,               /* 0xFFC8 INTTXD2             */
    OnlyReti,               /* 0xFFCA INTRXD2             */
    OnlyReti,               /* 0xFFCC INTTC03             */
    OnlyReti,               /* 0xFFCE INTTC02             */
    OnlyReti,               /* 0xFFD0 INTTXD1             */
    OnlyReti,               /* 0xFFD2 INTRXD1/INTSIO1     */
    OnlyReti,               /* 0xFFD4 INTTCA1             */
    OnlyReti,               /* 0xFFD6 INT4                */
    OnlyReti,               /* 0xFFD8 INT3                */
    OnlyReti,               /* 0xFFDA INT2                */
    OnlyReti,               /* 0xFFDC INT1                */
    OnlyReti,               /* 0xFFDE INT0                */
    OnlyReti,               /* 0xFFE0 INTSBI0/INTSIO0     */
    isr_tca0,               /* 0xFFE2 INTTCA0             */
    OnlyReti,               /* 0xFFE4 INTTC01             */
    OnlyReti,               /* 0xFFE6 INTTC00             */
    OnlyReti,               /* 0xFFE8 INTRTC              */
    OnlyReti,               /* 0xFFEA INTADC              */
    OnlyReti,               /* 0xFFEC INTVLTD             */
    OnlyReti,               /* 0xFFEE INT5 (ZC is polled) */
    OnlyReti,               /* 0xFFF0 INTTXD0             */
    OnlyReti,               /* 0xFFF2 INTRXD0/INTSIO0     */
    isr_tbt,                /* 0xFFF4 INTTBT              */
    OnlyReti,               /* 0xFFF6 INTWUC              */
    OnlyRetn,               /* 0xFFF8 INTWDT (NMI)        */
    (void *)0xFFFF,         /* 0xFFFA Option Code          */
    OnlyRetn,               /* 0xFFFC INTUNDEF/INTSWI      */
    STARTUP                 /* 0xFFFE RESET                */
};
