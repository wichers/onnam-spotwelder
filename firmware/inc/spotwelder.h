/*****************************************************************
;*        Main Header for TMP89FM42UG Spotwelder Firmware
;*---------------------------------------------------------------*
;*  Includes SFR definitions and provides single-bit pin macros
;*  for all known hardware connections.
;*****************************************************************/

#ifndef TMP89FM42_H
#define TMP89FM42_H

#include "cmn_type.h"
#include "io89FM42.h"

/*======= Sub-Clock / Function Pin Bits ========*/
/* XTEN: sub-clock (32.768kHz) oscillator enable — SYSCR2 bit 3 */
#define XTEN    SYSCR2.bit.b3

/* P0FC2: Port 0 function control bit 2 — used in startup for clock output */
#define P0FC2   P0FC.bit.b2

/*======= Port 0 Single-Bit Macros ========*/
#define P00     P0DR.bit.b0
#define P01     P0DR.bit.b1
#define P02     P0DR.bit.b2
#define P03     P0DR.bit.b3         /* Unknown output */
#define P04     P0DR.bit.b4
#define P05     P0DR.bit.b5
#define P06     P0DR.bit.b6
#define P07     P0DR.bit.b7

#define P0CR0   P0CR.bit.b0
#define P0CR1   P0CR.bit.b1
#define P0CR2   P0CR.bit.b2
#define P0CR3   P0CR.bit.b3
#define P0CR4   P0CR.bit.b4
#define P0CR5   P0CR.bit.b5
#define P0CR6   P0CR.bit.b6
#define P0CR7   P0CR.bit.b7

/*======= Port 1 Single-Bit Macros ========*/
#define P10     P1DR.bit.b0
#define P11     P1DR.bit.b1         /* Zero-cross detect input */
#define P12     P1DR.bit.b2         /* General purpose output */
#define P13     P1DR.bit.b3         /* General purpose output */
#define P14     P1DR.bit.b4
#define P15     P1DR.bit.b5
#define P16     P1DR.bit.b6
#define P17     P1DR.bit.b7

#define P1CR0   P1CR.bit.b0
#define P1CR1   P1CR.bit.b1
#define P1CR2   P1CR.bit.b2
#define P1CR3   P1CR.bit.b3
#define P1CR4   P1CR.bit.b4
#define P1CR5   P1CR.bit.b5
#define P1CR6   P1CR.bit.b6
#define P1CR7   P1CR.bit.b7

/*======= Port 2 Single-Bit Macros ========*/
#define P20     P2DR.bit.b0
#define P21     P2DR.bit.b1
#define P22     P2DR.bit.b2
#define P23     P2DR.bit.b3
#define P24     P2DR.bit.b4
#define P25     P2DR.bit.b5         /* Unknown output */
#define P26     P2DR.bit.b6
#define P27     P2DR.bit.b7

#define P2CR0   P2CR.bit.b0
#define P2CR1   P2CR.bit.b1
#define P2CR2   P2CR.bit.b2
#define P2CR3   P2CR.bit.b3
#define P2CR4   P2CR.bit.b4
#define P2CR5   P2CR.bit.b5
#define P2CR6   P2CR.bit.b6
#define P2CR7   P2CR.bit.b7

/*======= Port 4 Single-Bit Macros ========*/
#define P40     P4DR.bit.b0
#define P41     P4DR.bit.b1
#define P42     P4DR.bit.b2         /* Button input */
#define P43     P4DR.bit.b3
#define P44     P4DR.bit.b4
#define P45     P4DR.bit.b5
#define P46     P4DR.bit.b6
#define P47     P4DR.bit.b7

#define P4CR2   P4CR.bit.b2
#define P4CR3   P4CR.bit.b3         /* Encoder S2 */
#define P4CR4   P4CR.bit.b4         /* Encoder S1 */
#define P4CR5   P4CR.bit.b5         /* Encoder KEY */
#define P4PU2   P4PU.bit.b2
#define P4PU3   P4PU.bit.b3
#define P4PU4   P4PU.bit.b4
#define P4PU5   P4PU.bit.b5

/*======= Port 7 Single-Bit Macros ========*/
/* P70-P73: Display #6-#9 (direct segment drive) */
/* P74: Piezo speaker (direct) */
/* P75-P76: Unassigned (available) */
/* P77: Display #5 (via KRA230 pre-driver) */

#define P70     P7DR.bit.b0
#define P71     P7DR.bit.b1
#define P72     P7DR.bit.b2
#define P73     P7DR.bit.b3
#define P74     P7DR.bit.b4         /* Piezo speaker */
#define P75     P7DR.bit.b5
#define P76     P7DR.bit.b6
#define P77     P7DR.bit.b7         /* Display #5 (KRA230) */

#define P7CR0   P7CR.bit.b0
#define P7CR1   P7CR.bit.b1
#define P7CR2   P7CR.bit.b2
#define P7CR3   P7CR.bit.b3
#define P7CR4   P7CR.bit.b4         /* Piezo direction */
#define P7CR5   P7CR.bit.b5
#define P7CR6   P7CR.bit.b6
#define P7CR7   P7CR.bit.b7         /* Display #5 direction */

/*======= Port 8 Single-Bit Macros ========*/
/* P80: Display #2 (KRA226), P81: Display #1 (KRA227) */

#define P80     P8DR.bit.b0         /* Display #2 (KRA226) */
#define P81     P8DR.bit.b1         /* Display #1 (KRA227) */
#define P82     P8DR.bit.b2
#define P83     P8DR.bit.b3
#define P84     P8DR.bit.b4
#define P85     P8DR.bit.b5
#define P86     P8DR.bit.b6
#define P87     P8DR.bit.b7

#define P8CR0   P8CR.bit.b0         /* Display #2 direction */
#define P8CR1   P8CR.bit.b1         /* Display #1 direction */
#define P8CR2   P8CR.bit.b2
#define P8CR3   P8CR.bit.b3
#define P8CR4   P8CR.bit.b4
#define P8CR5   P8CR.bit.b5
#define P8CR6   P8CR.bit.b6
#define P8CR7   P8CR.bit.b7

/*======= Port 9 Single-Bit Macros ========*/
/* P90: Display #4 (KRA228), P91: Display #3 (KRA229) */

#define P90     P9DR.bit.b0         /* Display #4 (KRA228) */
#define P91     P9DR.bit.b1         /* Display #3 (KRA229) */
#define P92     P9DR.bit.b2
#define P93     P9DR.bit.b3
#define P94     P9DR.bit.b4
#define P95     P9DR.bit.b5
#define P96     P9DR.bit.b6
#define P97     P9DR.bit.b7

#define P9CR0   P9CR.bit.b0         /* Display #4 direction */
#define P9CR1   P9CR.bit.b1         /* Display #3 direction */
#define P9CR2   P9CR.bit.b2
#define P9CR3   P9CR.bit.b3
#define P9CR4   P9CR.bit.b4
#define P9CR5   P9CR.bit.b5
#define P9CR6   P9CR.bit.b6
#define P9CR7   P9CR.bit.b7

/*======= Port B Single-Bit Macros ========*/
/* PB4-PB7: Display #10-#13 (direct segment drive) */

#define PB0     PBDR.bit.b0
#define PB1     PBDR.bit.b1
#define PB2     PBDR.bit.b2
#define PB3     PBDR.bit.b3
#define PB4     PBDR.bit.b4         /* Display #10 */
#define PB5     PBDR.bit.b5         /* Display #11 */
#define PB6     PBDR.bit.b6         /* Display #12 */
#define PB7     PBDR.bit.b7         /* Display #13 */

#define PBCR0   PBCR.bit.b0
#define PBCR1   PBCR.bit.b1
#define PBCR2   PBCR.bit.b2
#define PBCR3   PBCR.bit.b3
#define PBCR4   PBCR.bit.b4         /* Display #10 direction */
#define PBCR5   PBCR.bit.b5         /* Display #11 direction */
#define PBCR6   PBCR.bit.b6         /* Display #12 direction */
#define PBCR7   PBCR.bit.b7         /* Display #13 direction */

/*======= Application Pin Aliases ========*/
#define PIEZO_PIN       P74
#define PIEZO_CR        P7CR4

/* Display digit select pins (KRA22x pre-drivers) */
#define DSP_DIGIT1      P81     /* Display #1 via KRA227 */
#define DSP_DIGIT2      P80     /* Display #2 via KRA226 */
#define DSP_DIGIT3      P91     /* Display #3 via KRA229 */
#define DSP_DIGIT4      P90     /* Display #4 via KRA228 */
#define DSP_DIGIT5      P77     /* Display #5 via KRA230 */
#define DSP_DIGIT1_CR   P8CR1
#define DSP_DIGIT2_CR   P8CR0
#define DSP_DIGIT3_CR   P9CR1
#define DSP_DIGIT4_CR   P9CR0
#define DSP_DIGIT5_CR   P7CR7

/* Display segment pins (direct drive) */
#define DSP_SEG_LO_MASK 0x0F    /* P70-P73 = lower nibble of P7DR */
#define DSP_SEG_HI_MASK 0xF0    /* PB4-PB7 = upper nibble of PBDR */

#endif /* TMP89FM42_H */
