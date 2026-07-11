/**
 * @file    persist.h
 * @brief   Parameter persistence in flash sector 0xE000-0xEFFF.
 *
 *   Wear-levelled record store: 4-byte records are appended into the
 *   sector (1024 slots); the sector is erased only when full.
 *   Records hold the three menu value_table indices (P.1, dLAy, P.2).
 */

#ifndef PERSIST_H
#define PERSIST_H

/* Load the most recent saved indices into idx[3].
   Returns 1 if a valid record was found, 0 if the store is empty.    */
unsigned char persist_load(unsigned char idx[3]);

/* Append idx[3] as a new record (erases the sector first when full).
   Skips the write if the values equal the last saved record.
   Returns 1 on success (verified by read-back), 0 on failure.        */
unsigned char persist_save(const unsigned char idx[3]);

#endif /* PERSIST_H */
