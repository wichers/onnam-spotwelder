/*****************************************************************
;*        SFR Register Definitions for TMP89FM42UG
;*               TLCS-870/C1 Series, 64K Model
;*---------------------------------------------------------------*
;*  Adapted from Toshiba io89FS60.h (64K model) template.
;*  TYPE_BYTE used only for port registers needing bit access.
;*  All other registers use unsigned char.
;*****************************************************************/

#ifndef IO89FM42_H
#define IO89FM42_H

#ifdef IO_MEM
#define EXTERN
#else
#define EXTERN extern
#endif

#include "cmn_type.h"

/***[SFR1] 0x0000-0x003F ***************************************/

/* Port Data Registers (TYPE_BYTE for single-bit macros) */
EXTERN TYPE_BYTE        __io(0x0000)    P0DR;            /* Port P0 output latch */
EXTERN TYPE_BYTE        __io(0x0001)    P1DR;            /* Port P1 output latch */
EXTERN TYPE_BYTE        __io(0x0002)    P2DR;            /* Port P2 output latch */
/*---   (0x0003)    Reserved ---*/
EXTERN TYPE_BYTE        __io(0x0004)    P4DR;            /* Port P4 output latch */
EXTERN TYPE_BYTE        __io(0x0005)    P5DR;            /* Port P5 output latch */
/*---   (0x0006)    Reserved ---*/
EXTERN TYPE_BYTE        __io(0x0007)    P7DR;            /* Port P7 output latch */
EXTERN TYPE_BYTE        __io(0x0008)    P8DR;            /* Port P8 output latch */
EXTERN TYPE_BYTE        __io(0x0009)    P9DR;            /* Port P9 output latch */
/*---   (0x000A)    Reserved ---*/
EXTERN TYPE_BYTE        __io(0x000B)    PBDR;            /* Port PB output latch */
/*---   (0x000C)    Reserved ---*/

/* Port Input Registers */
EXTERN unsigned char    __io(0x000D)    P0PRD;           /* Port P0 input data */
EXTERN unsigned char    __io(0x000E)    P1PRD;           /* Port P1 input data */
EXTERN unsigned char    __io(0x000F)    P2PRD;           /* Port P2 input data */
/*---   (0x0010)    Reserved ---*/
EXTERN unsigned char    __io(0x0011)    P4PRD;           /* Port P4 input data */
EXTERN unsigned char    __io(0x0012)    P5PRD;           /* Port P5 input data */
/*---   (0x0013)    Reserved ---*/
EXTERN unsigned char    __io(0x0014)    P7PRD;           /* Port P7 input data */
EXTERN unsigned char    __io(0x0015)    P8PRD;           /* Port P8 input data */
EXTERN unsigned char    __io(0x0016)    P9PRD;           /* Port P9 input data */
/*---   (0x0017)    Reserved ---*/
EXTERN unsigned char    __io(0x0018)    PBPRD;           /* Port PB input data */
/*---   (0x0019)    Reserved ---*/

/* UART0 */
EXTERN unsigned char    __io(0x001A)    UART0CR1;        /* UART0 control register 1 */
EXTERN unsigned char    __io(0x001B)    UART0CR2;        /* UART0 control register 2 */
EXTERN unsigned char    __io(0x001C)    UART0DR;         /* UART0 baud rate register */
EXTERN unsigned char    __io(0x001D)    UART0SR;         /* UART0 status register */
EXTERN unsigned char    __io(0x001E)    U0BF;
#define TD0BUF U0BF                                      /* UART0 transmit data buffer */
#define RD0BUF U0BF                                      /* UART0 receive data buffer */

/* SIO0 / SBI0 */
EXTERN unsigned char    __io(0x001F)    SIO0CR;          /* Serial interface 0 control */
EXTERN unsigned char    __io(0x0020)    SIO0SR;          /* Serial interface 0 status */
EXTERN unsigned char    __io(0x0021)    SIO0BUF;         /* Serial interface 0 buffer */
EXTERN unsigned char    __io(0x0022)    SBI0CR1;         /* Serial bus interface 0 control 1 */
EXTERN unsigned char    __io(0x0023)    S0CS;
#define SBI0CR2 S0CS                                     /* SBI0 control register 2 */
#define SBI0SR2 S0CS                                     /* SBI0 status register 2 */
EXTERN unsigned char    __io(0x0024)    I2C0AR;          /* I2C bus address 0 */
EXTERN unsigned char    __io(0x0025)    SBI0DBR;         /* SBI0 data buffer */

/* Timer 00/01 */
EXTERN unsigned char    __io(0x0026)    T00REG;          /* Timer register 00 */
EXTERN unsigned char    __io(0x0027)    T01REG;          /* Timer register 01 */
EXTERN unsigned char    __io(0x0028)    T00PWM;          /* Timer PWM 00 */
EXTERN unsigned char    __io(0x0029)    T01PWM;          /* Timer PWM 01 */
EXTERN unsigned char    __io(0x002A)    T00MOD;          /* TC00 mode register */
EXTERN unsigned char    __io(0x002B)    T01MOD;          /* TC01 mode register */
EXTERN unsigned char    __io(0x002C)    T001CR;          /* TC001 control register */

/* Timer A0 */
EXTERN TYPE_WORD        __io(0x002D)    _TA0DRA;
#define TA0DRA _TA0DRA.word
#define TA0DRAL TA0DRA.byte[0]
#define TA0DRAH TA0DRA.byte[1]
EXTERN TYPE_WORD        __io(0x002F)    _TA0DRB;
#define TA0DRB _TA0DRB.word
#define TA0DRBL TA0DRB.byte[0]
#define TA0DRBH TA0DRB.byte[1]
EXTERN unsigned char    __io(0x0031)    TA0MOD;          /* TCA0 mode register */
EXTERN unsigned char    __io(0x0032)    TA0CR;           /* TCA0 control register */
EXTERN unsigned char    __io(0x0033)    TA0SR;           /* TCA0 status register */

/* ADC */
EXTERN unsigned char    __io(0x0034)    ADCCR1;          /* ADC control register 1 */
EXTERN unsigned char    __io(0x0035)    ADCCR2;          /* ADC control register 2 */
EXTERN unsigned char    __io(0x0036)    ADCDRL;          /* ADC value (low) */
EXTERN unsigned char    __io(0x0037)    ADCDRH;          /* ADC value (high) */

/* Divider / Time Base / Interrupt Enable */
EXTERN unsigned char    __io(0x0038)    DVOCR;           /* Divider output control */
EXTERN unsigned char    __io(0x0039)    TBTCR;           /* Time base timer control */
EXTERN unsigned char    __io(0x003A)    EIRL;            /* Interrupt enable (L) */
EXTERN unsigned char    __io(0x003B)    EIRH;            /* Interrupt enable (H) */
EXTERN unsigned char    __io(0x003C)    EIRE;            /* Interrupt enable (E) */
EXTERN unsigned char    __io(0x003D)    EIRD;            /* Interrupt enable (D) */
/*---   (0x003E)    Reserved ---*/
EXTERN unsigned char    __io(0x003F)    PSW;             /* Program status word */

/***[SFR3] 0x0E40-0x0EFF — All reserved on 64K model *********/
/* Port control registers (PxCR, PxPU, PxFC) are in SFR2 */

/***[SFR2] 0x0F00-0x0FFF *************************************/

/* Port Direction Control — TYPE_BYTE for single-bit macros */
EXTERN TYPE_BYTE        __io(0x0F1A)    P0CR;            /* Port P0 direction */
EXTERN TYPE_BYTE        __io(0x0F1B)    P1CR;            /* Port P1 direction */
EXTERN TYPE_BYTE        __io(0x0F1C)    P2CR;            /* Port P2 direction */
/*---   (0x0F1D)    Reserved ---*/
EXTERN TYPE_BYTE        __io(0x0F1E)    P4CR;            /* Port P4 direction */
EXTERN TYPE_BYTE        __io(0x0F1F)    P5CR;            /* Port P5 direction */
/*---   (0x0F20)    Reserved ---*/
EXTERN TYPE_BYTE        __io(0x0F21)    P7CR;            /* Port P7 direction */
EXTERN TYPE_BYTE        __io(0x0F22)    P8CR;            /* Port P8 direction */
EXTERN TYPE_BYTE        __io(0x0F23)    P9CR;            /* Port P9 direction */
/*---   (0x0F24)    Reserved ---*/
EXTERN TYPE_BYTE        __io(0x0F25)    PBCR;            /* Port PB direction */
/*---   (0x0F26)    Reserved ---*/

/* Pull-up Control */
EXTERN unsigned char    __io(0x0F27)    P0PU;            /* Port P0 pull-up */
EXTERN unsigned char    __io(0x0F28)    P1PU;            /* Port P1 pull-up */
EXTERN unsigned char    __io(0x0F29)    P2PU;            /* Port P2 pull-up */
/*---   (0x0F2A)    Reserved ---*/
EXTERN unsigned char    __io(0x0F2B)    P4PU;            /* Port P4 pull-up */
/*---   (0x0F2C-0x0F2F) Reserved ---*/
EXTERN unsigned char    __io(0x0F30)    P9PU;            /* Port P9 pull-up */
/*---   (0x0F31-0x0F33) Reserved ---*/

/* Function Control — TYPE_BYTE for P0FC2 bit access */
EXTERN TYPE_BYTE        __io(0x0F34)    P0FC;            /* Port P0 function control */
/*---   (0x0F35)    Reserved ---*/
EXTERN TYPE_BYTE        __io(0x0F36)    P2FC;            /* Port P2 function control */
/*---   (0x0F37)    Reserved ---*/
EXTERN unsigned char    __io(0x0F38)    P4FC;            /* Port P4 function control */
EXTERN unsigned char    __io(0x0F39)    P5FC;            /* Port P5 function control */
/*---   (0x0F3A)    Reserved ---*/
EXTERN unsigned char    __io(0x0F3B)    P7FC;            /* Port P7 function control */
EXTERN unsigned char    __io(0x0F3C)    P8FC;            /* Port P8 function control */
EXTERN unsigned char    __io(0x0F3D)    P9FC;            /* Port P9 function control */
/*---   (0x0F3E-0x0F42) Reserved ---*/

/* Output Control */
EXTERN unsigned char    __io(0x0F43)    P2OUTCR;         /* Port P2 output control */
/*---   (0x0F44-0x0F49) Reserved ---*/
EXTERN unsigned char    __io(0x0F4A)    P9OUTCR;         /* Port P9 output control */
/*---   (0x0F4B-0x0F53) Reserved ---*/

/* UART1 */
EXTERN unsigned char    __io(0x0F54)    UART1CR1;        /* UART1 control 1 */
EXTERN unsigned char    __io(0x0F55)    UART1CR2;        /* UART1 control 2 */
EXTERN unsigned char    __io(0x0F56)    UART1DR;         /* UART1 baud rate */
EXTERN unsigned char    __io(0x0F57)    UART1SR;         /* UART1 status */
EXTERN unsigned char    __io(0x0F58)    U1BF;
#define TD1BUF U1BF                                      /* UART1 TX buffer */
#define RD1BUF U1BF                                      /* UART1 RX buffer */
/*---   (0x0F59)    Reserved ---*/

/* UART2 */
EXTERN unsigned char    __io(0x0F5A)    UART2CR1;        /* UART2 control 1 */
EXTERN unsigned char    __io(0x0F5B)    UART2CR2;        /* UART2 control 2 */
EXTERN unsigned char    __io(0x0F5C)    UART2DR;         /* UART2 baud rate */
EXTERN unsigned char    __io(0x0F5D)    UART2SR;         /* UART2 status */
EXTERN unsigned char    __io(0x0F5E)    U2BF;
#define TD2BUF U2BF                                      /* UART2 TX buffer */
#define RD2BUF U2BF                                      /* UART2 RX buffer */
/*---   (0x0F5F-0x0F6F) Reserved ---*/

/* SIO1 */
EXTERN unsigned char    __io(0x0F70)    SIO1CR;          /* SIO1 control */
EXTERN unsigned char    __io(0x0F71)    SIO1SR;          /* SIO1 status */
EXTERN unsigned char    __io(0x0F72)    SIO1BUF;         /* SIO1 buffer */
/*---   (0x0F73)    Reserved ---*/

/* Low Power */
EXTERN unsigned char    __io(0x0F74)    POFFCR0;         /* Low power control 0 */
EXTERN unsigned char    __io(0x0F75)    POFFCR1;         /* Low power control 1 */
EXTERN unsigned char    __io(0x0F76)    POFFCR2;         /* Low power control 2 */
EXTERN unsigned char    __io(0x0F77)    POFFCR3;         /* Low power control 3 */
/*---   (0x0F78-0x0F87) Reserved ---*/

/* Timer 02/03 (8-bit TC) */
EXTERN unsigned char    __io(0x0F88)    T02REG;          /* TC02 register */
EXTERN unsigned char    __io(0x0F89)    T03REG;          /* TC03 register */
EXTERN unsigned char    __io(0x0F8A)    T02PWM;          /* TC02 PWM */
EXTERN unsigned char    __io(0x0F8B)    T03PWM;          /* TC03 PWM */
EXTERN unsigned char    __io(0x0F8C)    T02MOD;          /* TC02 mode */
EXTERN unsigned char    __io(0x0F8D)    T03MOD;          /* TC03 mode */
EXTERN unsigned char    __io(0x0F8E)    T023CR;          /* TC023 control */
/*---   (0x0F8F-0x0FA7) Reserved ---*/

/* Timer A1 (16-bit TCA) */
EXTERN TYPE_WORD        __io(0x0FA8)    _TA1DRA;
#define TA1DRA _TA1DRA.word
#define TA1DRAL TA1DRA.byte[0]
#define TA1DRAH TA1DRA.byte[1]
EXTERN TYPE_WORD        __io(0x0FAA)    _TA1DRB;
#define TA1DRB _TA1DRB.word
#define TA1DRBL TA1DRB.byte[0]
#define TA1DRBH TA1DRB.byte[1]
EXTERN unsigned char    __io(0x0FAC)    TA1MOD;          /* TCA1 mode */
EXTERN unsigned char    __io(0x0FAD)    TA1CR;           /* TCA1 control */
EXTERN unsigned char    __io(0x0FAE)    TA1SR;           /* TCA1 status */
/*---   (0x0FAF-0x0FC3) Reserved ---*/

/* Wakeup / Voltage Detect / RTC */
EXTERN unsigned char    __io(0x0FC4)    KWUCR0;          /* Key wakeup control 0 */
EXTERN unsigned char    __io(0x0FC5)    KWUCR1;          /* Key wakeup control 1 */
EXTERN unsigned char    __io(0x0FC6)    VDCR1;           /* Voltage detect control 1 */
EXTERN unsigned char    __io(0x0FC7)    VDCR2;           /* Voltage detect control 2 */
EXTERN unsigned char    __io(0x0FC8)    RTCCR;           /* RTC control */
/*---   (0x0FC9-0x0FCA) Reserved ---*/
EXTERN unsigned char    __io(0x0FCB)    SERSEL;          /* Serial interface select */
EXTERN unsigned char    __io(0x0FCC)    IRSTSR;          /* Internal reset detection */

/* Clock & System Control */
EXTERN unsigned char    __io(0x0FCD)    WUCCR;           /* Warm-up counter control */
EXTERN unsigned char    __io(0x0FCE)    WUCDR;           /* Warm-up counter data */
EXTERN unsigned char    __io(0x0FCF)    CGCR;            /* Clock gear control */

/* Flash Control */
EXTERN unsigned char    __io(0x0FD0)    FLSCR1;          /* Flash control 1 */
EXTERN unsigned char    __io(0x0FD1)    FLCM;
#define FLSCR2 FLCM                                      /* Flash control 2 */
#define FLSCRM FLCM                                      /* Flash control 1 monitor */
EXTERN unsigned char    __io(0x0FD2)    FLSSTB;          /* Flash standby control */
EXTERN unsigned char    __io(0x0FD3)    SPCR;            /* Port input control */

/* Watchdog */
EXTERN unsigned char    __io(0x0FD4)    WDCTR;           /* WDT control */
EXTERN unsigned char    __io(0x0FD5)    WDCDR;           /* WDT control code */
EXTERN unsigned char    __io(0x0FD6)    WDCNT;           /* WDT counter monitor */
EXTERN unsigned char    __io(0x0FD7)    WDST;            /* WDT status */

/* External Interrupts */
EXTERN unsigned char    __io(0x0FD8)    EINTCR1;         /* Ext. INT control 1 */
EXTERN unsigned char    __io(0x0FD9)    EINTCR2;         /* Ext. INT control 2 */
EXTERN unsigned char    __io(0x0FDA)    EINTCR3;         /* Ext. INT control 3 */
EXTERN unsigned char    __io(0x0FDB)    EINTCR4;         /* Ext. INT control 4 */

/* System Control — SYSCR2 kept as TYPE_BYTE for XTEN bit access */
EXTERN unsigned char    __io(0x0FDC)    SYSCR1;          /* System control 1 */
EXTERN TYPE_BYTE        __io(0x0FDD)    SYSCR2;          /* System control 2 (XTEN=b3) */
EXTERN unsigned char    __io(0x0FDE)    SYSCR3;          /* System control 3 */
EXTERN unsigned char    __io(0x0FDF)    SYS4;
#define SYSCR4 SYS4                                      /* System control 4 */
#define SYSSR4 SYS4                                      /* System status 4 */

/* Interrupt Latches */
EXTERN unsigned char    __io(0x0FE0)    ILL;             /* Interrupt latch L */
EXTERN unsigned char    __io(0x0FE1)    ILH;             /* Interrupt latch H */
EXTERN unsigned char    __io(0x0FE2)    ILE;             /* Interrupt latch E */
EXTERN unsigned char    __io(0x0FE3)    ILD;             /* Interrupt latch D */
/*---   (0x0FE4-0x0FEF) Reserved ---*/

/* Interrupt Priority */
EXTERN unsigned char    __io(0x0FF0)    ILPRS1;          /* Int priority 1 */
EXTERN unsigned char    __io(0x0FF1)    ILPRS2;          /* Int priority 2 */
EXTERN unsigned char    __io(0x0FF2)    ILPRS3;          /* Int priority 3 */
EXTERN unsigned char    __io(0x0FF3)    ILPRS4;          /* Int priority 4 */
EXTERN unsigned char    __io(0x0FF4)    ILPRS5;          /* Int priority 5 */
EXTERN unsigned char    __io(0x0FF5)    ILPRS6;          /* Int priority 6 */

#endif /* IO89FM42_H */
