/*
 * PIhC - Protocol Independent Header Compression
 *
 * Copyright (C) 2026 Hans Carlos Hofmann / carlos@hchs.de
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */




#ifndef PIhC_H
#define PIhC_H

#include <stdint.h> // Für uint8_t (garantiert 8-Bit unsigned)
#include <stddef.h> // Für size_t

#define maxheaderlen 100
#define maxindex 63


#ifndef HCHS_types
#define HCHS_types
typedef uint8_t *uint8_p;
typedef const uint8_t *uint8_cp;
#endif

typedef struct {
            int index;
            uint8_t lines [maxindex + 1][maxheaderlen]; // Strings -> char
       } PIhC_status_t;
typedef PIhC_status_t* PIhC_status_p ;
typedef const PIhC_status_t* PIhC_status_cp ;

int PIhC_Compress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);

int PIhC_sys_Compress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher , size_t *Headersize ); // Process without Body

int PIhC_Decompress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);

int PIhC_sys_Decompress (PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher , size_t *Headersize ); // Process without Body 


void PIhC_StatusUpdate ( PIhC_status_p Status , uint8_p datensatz, int anzahl ) ;

void PIhC_StatusReset  ( PIhC_status_p Status ) ;

#endif // PIHC_H


/*
 * ============================================================================
 * PIhC Wire Format & Encoding Specification
 * ============================================================================
 *
 * PIhC compresses the first `maxheaderlen` bytes of an arbitrary network frame
 * against a synchronized 64-entry ring buffer (`status_t`) without requiring
 * any protocol-specific knowledge. Remaining payload bytes are appended raw.
 *
 * 1. Header Byte (Byte 0):
 *    +---------------+-------------------------------+
 *    | Bits 7..6 (2) | Bits 5..0 (6)                 |
 *    +---------------+-------------------------------+
 *    | select_level  | best_index (0 .. 63)          |
 *    +---------------+-------------------------------+
 *    - best_index:   Reference row in `Status->lines` with best initial match.
 *    - select_level: Similarity tier (0..3) used to build a 64-bit bitmask
 *                    of history rows compared against `best_index`.
 *                    A header byte position `p` has "consensus" if all active
 *                    rows in that tier hold the exact same value at `p`.
 *
 * 2. Descriptor Stream (Bytes 1..N):
 *    Each block starts with a 1-byte descriptor:
 *
 *    a) Regular Descriptor (0x01 .. 0xFE):
 *       +-------------------+---------------------------+
 *       | Bits 7..5 (3)     | Bits 4..0 (5)             |
 *       +-------------------+---------------------------+
 *       | irreg_count (0..7)| reg_count (0..31)         |
 *       +-------------------+---------------------------+
 *       - First, `reg_count` header positions are processed implicitly:
 *         * If consensus holds at `p`: byte is omitted (reconstructed from
 *           `Status->lines[best_index][p]` by the decoder).
 *         * If no consensus holds at `p`: 1 raw byte follows in the stream.
 *       - Next, `irreg_count` literal bytes follow unconditionally in the
 *         stream (used for unexpected deviations where consensus held, or to
 *         absorb isolated non-consensus bytes without descriptor overhead).
 *       - Note: `irreg_count == 7` with `reg_count == 31` is prevented by the
 *         encoder so regular descriptors never collide with `0xFF`.
 *
 *    b) End-of-Header Fast-Path (0xFF):
 *       [0xFF] [trail_len (1 byte)] [non-consensus bytes...] [raw payload...]
 *       - Indicates uninterrupted regularity up to the end of the header
 *         window (`trail_len` positions). Reconstructs consensus bytes and
 *         reads non-consensus bytes, then falls through directly into raw
 *         payload mode (0x00 behavior) until end of frame.
 *
 *    c) Early Termination / Raw Payload Switch (0x00):
 *       [0x00] [raw remaining bytes...]
 *       - Terminates header compression immediately; all remaining bytes up
 *         to the packet end are copied verbatim.
 *
 * 3. State Synchronization:
 *    Both encoder (`PIC`) and decoder (`PID`) must maintain identical
 *    `status_t` histories by calling `StatusReset()` at startup and
 *    `StatusUpdate()` in identical packet order.
 * ============================================================================
 */



