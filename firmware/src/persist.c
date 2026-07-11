/**
 * @file    persist.c
 * @brief   Wear-levelled parameter store in flash sector 0xE000-0xEFFF.
 *
 *   Record format (4 bytes):
 *     [0] marker 0xA5   — written LAST so a reset mid-write leaves an
 *                         invalid (skipped) record, never a false one
 *     [1] P.1  value_table index (0-25)
 *     [2] dLAy value_table index (0-25)
 *     [3] P.2  value_table index (0-25)
 *
 *   Erased flash reads 0xFF.  Records are appended into the 4 KB
 *   sector (1024 slots); when no fully-erased slot remains the sector
 *   is erased (30 ms) and writing restarts at slot 0.  At ~100
 *   guaranteed erase cycles that is >100k saves.
 *
 *   Flash writes use the BOOTROM API (datasheet §21.5.2.2 / §21.6):
 *     .BTWrite    CALL (0x1010)  C=addr[16], WA=addr[15:0], E=data,
 *                                (SP-)=0xD5 enable code
 *     .BTEraseSec CALL (0x1012)  A=sector (0x0E → 0xE000-0xEFFF),
 *                                C=0xD5 enable code
 *   The API executes from BOOTROM (separate ROM), so the flash array
 *   may be busy while it runs.  BOOTROM is mapped at 0x1000-0x17FF via
 *   FLSCR1<BAREA>=1 — no conflict with RAM (0x0040-0x083F).
 *
 *   Interrupts are disabled around the operation: ISR code lives in
 *   flash, which is unreadable while busy.  The watchdog is disabled
 *   in StartUp.C and no SWI/undefined opcodes exist in normal
 *   operation, so no RAM-resident NMI stubs are installed.
 */

#include "spotwelder.h"
#include "persist.h"

#define SECTOR_BASE   0xE000u
#define SECTOR_SIZE   0x1000u
#define REC_SIZE      4u
#define REC_COUNT     (SECTOR_SIZE / REC_SIZE)   /* 1024 slots */
#define REC_MARKER    0xA5u
#define IDX_MAX       25u                        /* value_table bound */

/* Arguments for the BOOTROM API asm glue.
   Non-static: referenced from __asm as _fls_addr / _fls_data.        */
unsigned int  fls_addr;
unsigned char fls_data;

/* ---- flash access helpers ------------------------------------------ */

static const unsigned char *slot_ptr(unsigned int slot)
{
    return (const unsigned char *)(SECTOR_BASE + slot * REC_SIZE);
}

/* Map BOOTROM at 0x1000-0x17FF (BAREA=1) so the API is callable. */
static void flash_api_open(void)
{
    FLSCR1 = 0x50;      /* FLSMD=010 (protected), BAREA=1 */
    FLSCR2 = 0xD5;      /* commit FLSCR1                  */
}

/* Hide BOOTROM again (back to reset mapping). */
static void flash_api_close(void)
{
    FLSCR1 = 0x40;      /* FLSMD=010, BAREA=0 */
    FLSCR2 = 0xD5;
}

/* Erase sector 0xE000-0xEFFF via .BTEraseSec.
   The API polls until the erase completes (~30 ms max).              */
static void flash_erase_sector(void)
{
    __asm(" LD A,0x0E");        /* sector 0xE000-0xEFFF          */
    __asm(" LD C,0xD5");        /* enable code                   */
    __asm(" CALL (0x1012)");    /* .BTEraseSec                   */
}

/* Program one byte (fls_addr, fls_data) via .BTWrite.
   The API polls until the write completes (~40 µs max).              */
static void flash_write_byte(void)
{
    __asm(" LD C,0x00");            /* address bit 16 = 0        */
    __asm(" LD WA,(_fls_addr)");    /* address bits 15:0         */
    __asm(" LD E,(_fls_data)");     /* data byte                 */
    __asm(" LD (SP-),0xD5");        /* enable code on stack      */
    __asm(" CALL (0x1010)");        /* .BTWrite (consumes 0xD5)  */
}

/* ---- record scanning ------------------------------------------------ */

static unsigned char record_valid(const unsigned char *r)
{
    return (r[0] == REC_MARKER &&
            r[1] <= IDX_MAX && r[2] <= IDX_MAX && r[3] <= IDX_MAX);
}

static unsigned char slot_erased(const unsigned char *r)
{
    return (r[0] == 0xFF && r[1] == 0xFF && r[2] == 0xFF && r[3] == 0xFF);
}

/* Scan the sector once.  Returns 1 and fills last[3] if a valid
   record exists.  *free_slot = first fully-erased slot index, or
   REC_COUNT if the sector is full.                                    */
static unsigned char scan(unsigned char last[3], unsigned int *free_slot)
{
    unsigned int  i;
    unsigned char found = 0;
    unsigned char free_found = 0;

    *free_slot = REC_COUNT;

    for (i = 0; i < REC_COUNT; i++) {
        const unsigned char *r = slot_ptr(i);

        if (!free_found && slot_erased(r)) {
            *free_slot = i;
            free_found = 1;
            /* records are appended in order — nothing follows a
               fully-erased slot except erased/partial slots          */
            break;
        }
        if (record_valid(r)) {
            last[0] = r[1];
            last[1] = r[2];
            last[2] = r[3];
            found = 1;
        }
        /* invalid non-erased slot (partial write) — skip it */
    }
    return found;
}

/* ---- public --------------------------------------------------------- */

unsigned char persist_load(unsigned char idx[3])
{
    unsigned int dummy;
    return scan(idx, &dummy);
}

unsigned char persist_save(const unsigned char idx[3])
{
    unsigned char last[3];
    unsigned int  slot = REC_COUNT;
    unsigned int  base;
    const unsigned char *r;

    /* skip the write if nothing changed */
    if (scan(last, &slot)) {
        if (last[0] == idx[0] && last[1] == idx[1] && last[2] == idx[2]) {
            return 1;
        }
    }

    __asm(" DI");
    flash_api_open();

    if (slot >= REC_COUNT) {
        flash_erase_sector();          /* full → start over (30 ms) */
        slot = 0;
    }

    base = SECTOR_BASE + slot * REC_SIZE;

    /* data bytes first, marker LAST (reset-safe ordering) */
    fls_addr = base + 1;  fls_data = idx[0];  flash_write_byte();
    fls_addr = base + 2;  fls_data = idx[1];  flash_write_byte();
    fls_addr = base + 3;  fls_data = idx[2];  flash_write_byte();
    fls_addr = base;      fls_data = REC_MARKER;  flash_write_byte();

    flash_api_close();
    __asm(" EI");

    /* verify by read-back */
    r = (const unsigned char *)base;
    return (record_valid(r) &&
            r[1] == idx[0] && r[2] == idx[1] && r[3] == idx[2]) ? 1 : 0;
}
