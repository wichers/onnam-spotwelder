/*****************************************************************
;*        Type Definitions for TMP89FM42UG (TLCS-870/C1)
;*---------------------------------------------------------------*
;*  Adapted from Toshiba typ89_96.h template + PORT example
;*****************************************************************/

#ifndef CMN_TYPE_H
#define CMN_TYPE_H

/*======= Standard Integer Types ========*/
typedef unsigned char       UINT8_t;
typedef signed char         INT8_t;
typedef unsigned short      UINT16_t;
typedef signed short        INT16_t;
typedef unsigned long       UINT32_t;
typedef signed long         INT32_t;

/*======= Boolean Constants ========*/
#define SET                 1
#define CLEAR               0

/*======= Port Constants (from PORT example) ========*/
#define PORT_OFF            ((UINT8_t)0x00)
#define PORT_ON             ((UINT8_t)0x01)
#define PORT_OUTPUT         ((UINT8_t)0x01)
#define PORT_INPUT          ((UINT8_t)0x00)

/*======= BYTE FIELD (for bit access) ========*/
typedef struct {
    unsigned char b7:1;
    unsigned char b6:1;
    unsigned char b5:1;
    unsigned char b4:1;
    unsigned char b3:1;
    unsigned char b2:1;
    unsigned char b1:1;
    unsigned char b0:1;
} BYTE_FIELD;

/*======= BYTE IO (union for byte + bit access) ========*/
typedef union {
    unsigned char   byte;
    BYTE_FIELD      bit;
} TYPE_BYTE;

/*======= WORD FIELD (for bit access) ========*/
typedef struct {
    unsigned int b15:1;
    unsigned int b14:1;
    unsigned int b13:1;
    unsigned int b12:1;
    unsigned int b11:1;
    unsigned int b10:1;
    unsigned int b9:1;
    unsigned int b8:1;
    unsigned int b7:1;
    unsigned int b6:1;
    unsigned int b5:1;
    unsigned int b4:1;
    unsigned int b3:1;
    unsigned int b2:1;
    unsigned int b1:1;
    unsigned int b0:1;
} WORD_FIELD;

/*======= WORD IO (union for word + byte[2] + bit access) ========*/
typedef union {
    unsigned int    word;
    unsigned char   byte[2];
    WORD_FIELD      bit;
} TYPE_WORD;

#endif /* CMN_TYPE_H */
