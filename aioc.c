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



#include "aioc.h"
#include "pihc/pihc.h"
#include "utfc/utfc.h"
#include "lic/LIC.h"

#include <string.h>
#include <stdbool.h>


      


static int sys_AiOC_Compress(AiOC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher, int mode) {
/* 
 *  >0 Anzahl der Ergebnisbytes 
 *  <0 insufficient storage 
 */
    if (Status == NULL) return 5 ;
    if (eingabe == NULL) return -7 ;
    if (ausgabe == NULL) return -8 ;
    if (anzahl <= 0) return -9 ;
    Status->Anzahl_Uncompressed_Bytes += anzahl ;
    Status->LIC_Status_Update_Pending = false ;
    int result = 0 ;
    size_t Body_Size = 0 ;
    size_t Headersize = 0 ;
    if ((result = mode) && ((result = PIhC_sys_Compress(&Status->PIhC_status, eingabe, anzahl, ausgabe, max_speicher, &Headersize )) < 0)) return result-100 ;
    Status->PIhC_Processed += Headersize ;
    Status->PIhC_Performance += (int)Headersize - result ;
    Status->Anzahl_PIhC_Compressed_Packets += mode ;
    size_t NewHeaderSize = result ;
    if (Headersize > (size_t)anzahl) return -1 ;
    int body_anzahl = anzahl - (int)Headersize ;
    if (NewHeaderSize > max_speicher) return -2 ;
    uint8_p body_ausgabe = ausgabe + NewHeaderSize ;
    size_t body_max_speicher = max_speicher - NewHeaderSize ;
    if (body_anzahl > 0) {
        if (LIC_fast_can_be_compressed_Test( eingabe+Headersize, body_anzahl)) { // für Pakete < 256 Byte immer falsch -> VOIP Kompression Leak entschärft …… UTF ist auch nur in dem Fall wirksam ………
            if ((result = UtfC_Compress(eingabe+Headersize, body_anzahl, &Status->scratch[0], scrach_size)) < 0) return result-200 ;
            if (!Status->scratch[0]) {
                Status->Anzahl_No_Utf_Packets++ ;
            } else {
                Status->UtfC_Performance += body_anzahl - result ;
                Status->Anzahl_UtfC_Compressed_Packets ++ ;
                Status->UtfC_Processed+=body_anzahl ;
            } ;
            Body_Size = result ;
            if (Body_Size > scrach_size) return -4 ;
            Status->Last_Metacode_Size = Body_Size ;
            if ((result = LIC_Compress(&Status->LIC_status, &Status->scratch[0], Body_Size, body_ausgabe, body_max_speicher)) < 0) return result-300 ;
            if (!(body_ausgabe[0]&0x80)) {
                Status->Anzahl_No_LIC_Packets ++ ;
            } else {
                Status->Anzahl_LIC_Compressed_Packets ++ ;
                Status->LIC_Performance += Body_Size - result  ;
                Status->LIC_Processed += Body_Size ;
            } ;
            Body_Size = result ;
            if (!mode) {
                LIC_StatusUpdate ( &Status->LIC_status, &Status->scratch[0], Status->Last_Metacode_Size) ; // nur bei mode 0 …… bei mode 1 extra nach ack 
            } else {    
                Status->LIC_Status_Update_Pending = true ;
            } ;
        } else { // Hier machen wir uns zunutze das UtfC_Compress immer im Ersten Byte einen Wert Schreibt der < 0x7F ist 
            Status->Anzahl_Bypass_Packets++ ;
            Body_Size = body_anzahl + 1 ;
            if (Body_Size > body_max_speicher) return -6 ;
            *body_ausgabe = 0x7F ;
            memcpy(body_ausgabe+1, eingabe+Headersize, body_anzahl) ;
        } ;
    } ;
    Status->Last_Header_Size = Headersize ;
    Status->Last_Body_Size = Body_Size ;
    Status->Anzahl_Compressed_Bytes +=  (int)(NewHeaderSize+Body_Size) ;
    return (int)(NewHeaderSize+Body_Size) ;
} 

int AiOC_Compress(AiOC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
    return sys_AiOC_Compress(Status, eingabe, anzahl, ausgabe, max_speicher,1) ;
}

void AiOC_StatusUpdate ( AiOC_status_p Status , uint8_p datensatz, int anzahl) {
    if (Status == NULL) return ;
    PIhC_StatusUpdate ( &Status->PIhC_status, datensatz, anzahl ) ;
    if (Status->LIC_Status_Update_Pending) {
        LIC_StatusUpdate ( &Status->LIC_status, &Status->scratch[0], Status->Last_Metacode_Size) ;
        Status->Last_Metacode_Size = 0 ;
        Status->LIC_Status_Update_Pending = false ;
    } ;
} 


static int sys_AiOC_Decompress_and_Status_Update(AiOC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher, int mode) {
/*
 *  Anzahl der Dekomprimierten Bytes 
 *  <0 insufficient storage 
 */
    if (Status == NULL) return 5 ;
    if (eingabe == NULL) return -7 ;
    if (ausgabe == NULL) return -8 ;
    if (anzahl <= 0) return -9 ;
    int result ;
    size_t Body_Size = 0 ;
    Status->Anzahl_Compressed_Bytes +=  anzahl ;
    size_t Headersize = 0 ;
    if ((result = mode) && ((result = PIhC_sys_Decompress(&Status->PIhC_status, eingabe, anzahl, ausgabe, max_speicher, &Headersize )) < 0)) return result-100 ;
    Status->PIhC_Processed+=result ;
    Status->PIhC_Performance += result - (int)Headersize ;
    Status->Anzahl_PIhC_Compressed_Packets += mode ;
    size_t NewHeaderSize = result ;
    if (Headersize > (size_t)anzahl) return -1 ;
    int body_anzahl = anzahl - (int)Headersize ;
    if (NewHeaderSize > max_speicher) return -2 ;
    uint8_p body_ausgabe = ausgabe + NewHeaderSize ;
    size_t body_max_speicher = max_speicher - NewHeaderSize ;
    if (body_anzahl > 0) {
        if (*(eingabe+Headersize) == 0x7F) { // Was encrypted stuff
            Status->Anzahl_Bypass_Packets++ ;
            Body_Size = body_anzahl - 1 ;
            if (NewHeaderSize+body_anzahl-1 > max_speicher) return -3 ;
            memcpy(body_ausgabe, eingabe+Headersize+1, Body_Size) ;
        } else {
            if (Buffer_Has_Lic_Compression (eingabe+Headersize, body_anzahl)) {
                if ((result = LIC_Decompress(&Status->LIC_status, eingabe+Headersize, body_anzahl, &Status->scratch[0], scrach_size)) < 0) return result-300 ;
                Status->LIC_Performance += result - body_anzahl ;
                Status->Anzahl_LIC_Compressed_Packets ++ ;
                Status->LIC_Processed += result ;
                Body_Size = result ;
                LIC_StatusUpdate ( &Status->LIC_status, &Status->scratch[0], Body_Size) ; // wird bei mode 0 und mode 1 gebraucht 
                bool do_utf = Status->scratch[0] ;
                if ((result = UtfC_Decompress( &Status->scratch[0], Body_Size, body_ausgabe, body_max_speicher)) < 0) return result-200 ;
                if (!do_utf) {
                    Status->Anzahl_No_Utf_Packets ++ ;
                } else {
                    Status->UtfC_Performance += result - (int)Body_Size ;
                    Status->Anzahl_UtfC_Compressed_Packets++ ;
                    Status->UtfC_Processed+=result ;
                } ;
                Body_Size = result ;
            } else {
                Status->Anzahl_No_LIC_Packets++ ;
                LIC_StatusUpdate ( &Status->LIC_status, eingabe+Headersize, body_anzahl) ; // wird bei mode 0 und mode 1 gebraucht 
                bool do_utf = Status->scratch[0] ;
                if ((result = UtfC_Decompress( eingabe+Headersize, body_anzahl, body_ausgabe, body_max_speicher)) < 0) return result-400 ;
                if (!do_utf) {
                    Status->Anzahl_No_Utf_Packets ++ ;
                } else {
                    Status->UtfC_Performance += result - body_anzahl ;
                    Status->Anzahl_UtfC_Compressed_Packets++ ;
                    Status->UtfC_Processed+=result ;
                } ;
                Body_Size = result ;
            } ;
        } ;
    } else {
        Body_Size = 0 ;
    } ;
    Status->Last_Header_Size = Headersize ;
    Status->Last_Body_Size = Body_Size ;
    Status->Anzahl_Uncompressed_Bytes +=  (int)(NewHeaderSize+Body_Size) ;
    PIhC_StatusUpdate ( &Status->PIhC_status, ausgabe, (int)(NewHeaderSize+Body_Size)) ;
    Status->Last_Metacode_Size = 0 ;
    Status->LIC_Status_Update_Pending = false ;
    return (int)(NewHeaderSize+Body_Size) ;
} 

int AiOC_Decompress_and_Status_Update(AiOC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
    return sys_AiOC_Decompress_and_Status_Update(Status, eingabe, anzahl, ausgabe, max_speicher, 1) ;
}


int AiOC_Stream_Compress_and_Status_Update (AiOC_status_p Status , uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
    return sys_AiOC_Compress(Status, eingabe, anzahl, ausgabe, max_speicher,0) ;
}

int AiOC_Stream_Decompress_and_Status_Update (AiOC_status_p Status , uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
    return sys_AiOC_Decompress_and_Status_Update(Status, eingabe, anzahl, ausgabe, max_speicher, 0) ;
}

void AiOC_StatusReset  ( AiOC_status_p Status ) {
    if (Status == NULL) return;
    memset(Status, 0, sizeof(AiOC_status_t));
    PIhC_StatusReset  ( &Status->PIhC_status ) ;
    LIC_StatusReset  ( &Status->LIC_status ) ;
} 


