/*
 * AiOC - All in One Compression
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


#ifndef aioc_h
#define aioc_h

#include <stdint.h> // Für uint8_t (garantiert 8-Bit unsigned)
#include <stddef.h> // Für size_t
#include <stdbool.h>

#ifndef HCHS_types
#define HCHS_types
typedef uint8_t* uint8_p;
typedef const uint8_t* uint8_cp;
#endif




#include "pihc/pihc.h"
#include "utfc/utfc.h"
#include "lic/LIC.h"

#define scrach_size 10000


typedef struct {
            uint8_t scratch[scrach_size] ;
            bool LIC_Status_Update_Pending ;
            int Last_Metacode_Size ;
            PIhC_status_t PIhC_status ;
            size_t Last_Header_Size ;
            size_t Last_Body_Size ;
            int64_t Anzahl_Uncompressed_Bytes ;
            int64_t Anzahl_Compressed_Bytes ;
            int64_t Anzahl_PIhC_Compressed_Packets ;
            int64_t Anzahl_UtfC_Compressed_Packets ;
            int64_t Anzahl_LIC_Compressed_Packets ;
            int64_t Anzahl_Bypass_Packets ;
            int64_t Anzahl_No_Utf_Packets ;
            int64_t Anzahl_No_LIC_Packets ;
            int64_t PIhC_Performance ;
            int64_t UtfC_Performance ;
            int64_t LIC_Performance ;
            int64_t PIhC_Processed ;
            int64_t UtfC_Processed ;
            int64_t LIC_Processed ;
            LIC_status_t LIC_status ;
       } AiOC_status_t;
typedef AiOC_status_t *AiOC_status_p ;

int AiOC_Compress(AiOC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);
/* 
 *  >0 Anzahl der Ergebnisbytes 
 *  <0 insufficient storage 
 */

void AiOC_StatusUpdate ( AiOC_status_p Status , uint8_p datensatz, int anzahl) ;


int AiOC_Decompress_and_Status_Update(AiOC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);
/*
 *  Anzahl der Dekomprimierten Bytes 
 *  <0 insufficient storage 
 */

void AiOC_StatusReset  ( AiOC_status_p Status ) ;


int AiOC_Stream_Compress_and_Status_Update (AiOC_status_p Status , uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) ;

int AiOC_Stream_Decompress_and_Status_Update (AiOC_status_p Status , uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) ;

#define AiOC_MAXSTREAM_BLOCK 8415

static inline int AiOC_read_stream_length ( uint8_p *buffer , int anzahl ) {
     if (buffer == NULL) return -1 ;
     if (*buffer ==NULL) return -2 ;
     int data ;
     if (anzahl < 1) return -3 ;
     if ((data = *(*buffer)++) < 0xE0) return data ;
     if (anzahl < 2) {
          (*buffer)-- ;
          return -4 ;
     } ;
     return 0xE0 + (int)*(*buffer)++ + ((data & 0x1F) << 8) ;
}

static inline bool AiOC_write_stream_length ( uint8_p *buffer , int len) {
     if (buffer == NULL) return false ;
     if (*buffer ==NULL) return false ;
     if (len<0 || len > AiOC_MAXSTREAM_BLOCK) return false ;
     if (len<0xE0) {
          *(*buffer)++ = len ;
     } else {
          len -= 0xE0 ;
          *(*buffer)++ = (uint8_t)(0xE0 | (len >> 8)) ;
          *(*buffer)++ = (uint8_t)(len & 0xFF) ;
     } 
     return true ;
} 
     
static inline bool AiOC_write_stream_length_backward ( uint8_p *buffer , int len) {
     if (buffer == NULL) return false ;
     if (*buffer ==NULL) return false ;
     if (len<0 || len > AiOC_MAXSTREAM_BLOCK) return false ;
     if (len<0xE0) {
          *--(*buffer) = len ;
     } else {
          len -= 0xE0 ;
          *--(*buffer) = (uint8_t)(len & 0xFF) ;
          *--(*buffer) = (uint8_t)(0xE0 | (len >> 8)) ;
     } 
     return true ;
} 
    


#endif // aioc_h

