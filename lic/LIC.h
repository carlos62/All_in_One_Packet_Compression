/*
 * lic - Langauge interdependent Compression#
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
 * 
 * This is the legendary real-time compression algorithm—based on Markov 
 * theory—that I developed in the late 1980s for my operating system, 
 * OS/Science. It ran on "Gepard" (Cheetah) type computers, which collected
 * and compressed scientific data in real time right up until the end of
 * 2019... all without ever receiving a processor upgrade beyond the 68030!
 * 
 * Using a 128KB status buffer, it processes all forms of natural language
 * as well as every type of machine language—including processor code, 
 * printer codes, plotter codes, measured data, XML, HTML, and combinations
 * thereof.
 *
 *  
 */


#ifndef LIC_H
#define LIC_H

#include <stdint.h> // Für uint8_t (garantiert 8-Bit unsigned)
#include <stddef.h> // Für size_t
#include "prng.h"
#include <stdbool.h>



#ifndef HCHS_types
#define HCHS_types
typedef uint8_t *uint8_p;
typedef const uint8_t *uint8_cp;
#endif


typedef struct {
          // Ab hier die Originalen Daten aus dem Gepard OS/Science
          uint32_t       csave ; 
          uint16_t       PackCount ;
          uint8_t        Dummy ;
          uint8_t        StartCode ;
          uint16_t       SuperPack ;
          uint8_t        zeichen [256][17] ; // Änderung gegenüber dem Orginal um 256 Byte Ram zu sparen …… das konnte der Compiler damals nicht anderes.
          uint16_t       cache [48894] ;  // hat zahlentheoretische Gründe nicht ändern!  
         // Neu Erzeugung Salt für Längenschnüffler
          prng_state_t   prng_status ;
      } LIC_status_t;
typedef LIC_status_t* LIC_status_p ;
typedef const LIC_status_t* LIC_status_cp ;



bool LIC_fast_can_be_compressed_Test(uint8_cp eingabe, int anzahl)  ;
/*
 * Fast Precheck aubour compressibiliry
 */

bool Buffer_Has_Lic_Compression (uint8_cp eingabe, int anzahl) ;


int LIC_Compress(LIC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);
/* 
 *  >0 Anzahl der Ergebnisbytes 
 *  <0 insufficient storage 
 * 
 * Der Puffer MUSS vorher mit UTFC uncodiert worden sein 
 */


int LIC_Decompress(LIC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);
/*
 *  Anzahl der Dekomprimierten Bytes 
 *  <0 insufficient storage 
 */

void LIC_StatusUpdate ( LIC_status_p Status , uint8_cp datensatz, int anzahl ) ;

void LIC_StatusReset  ( LIC_status_p Status ) ;





#endif // LIC_H

