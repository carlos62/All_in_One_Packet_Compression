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



#include "pihc.h"
#include <string.h> // Für memset
#include <stdbool.h>
#include <limits.h>



static int internal_PIhC_Compress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher, bool copybody, size_t *Headersize) {
    // Vermeidet "unused parameter"-Warnungen beim Kompilieren
    
    if (anzahl <= 0) return -6 ; // Leere Packte was soll der Hoax 
    
    int limit = (anzahl < maxheaderlen) ? anzahl : maxheaderlen;
    int skip = maxheaderlen - limit; // Restbytes pro Zeile, falls Paket kürzer als 100 Bytes ist

    int best_referenz = 0;

    for (int top = -1, i = 0; i <= maxindex; i++) {
        uint8_cp status_ptr = &Status->lines[i][0]; // Zeigt auf Byte 0 von Zeile 0 (ganzes Feld lückenlos)
        uint8_cp p_in = eingabe;
        int treffer = 0;
        int j = limit;

        // Alle vergleichbaren Bytes komplett durchpflügen (kein Abbruch bei Unterschieden)
        while (j-- > 0) {
            if (*p_in++ == *status_ptr++) {
                treffer++;
            }
        } 

        if (treffer > top) {
            top = treffer;
            best_referenz = i;
        }

        // Eventuell ungenutzte Bytes am Ende der aktuellen Status-Zeile überspringen
        status_ptr += skip;
    }
    
    int uebereinstimmung_status[maxindex+1];
    int top0 = -1, top1 = -1, top2 = -1, top3 = -1; // Beste bis 4.-beste Punktzahl
    uint8_cp referenz_ptr = &Status->lines[best_referenz][0] ; // Zeigt auf Byte 0 von Zeile 0 (ganzes Feld lückenlos)
    
    // 1.B Durchlauf: Übereinstimmungen zählen & Top-4-Werte en passant mitschreiben
    for (int i = 0; i <= maxindex; i++) {
        uint8_cp status_ptr = &Status->lines[i][0]; // Zeigt auf Byte 0 von Zeile 0 (ganzes Feld lückenlos)
        uint8_cp p_in = referenz_ptr ;
        int treffer = 0;
        int j = maxheaderlen ;

        while (j-- > 0) {
            if (*p_in++ == *status_ptr++) {
                treffer++;
            }
        }
        uebereinstimmung_status[i] = treffer;

        // Top-4-Liste aktualisieren (nur echt verschiedene Punktzahlen einsortieren)
        if (treffer > top0) {
            top3 = top2;
            top2 = top1;
            top1 = top0;
            top0 = treffer;
        } else if (treffer < top0 && treffer > top1) {
            top3 = top2;
            top2 = top1;
            top1 = treffer;
        } else if (treffer < top1 && treffer > top2) {
            top3 = top2;
            top2 = treffer;
        } else if (treffer < top2 && treffer > top3) {
            top3 = treffer;
        }

    }

    // 2. Vier 64-Bit-Bitmasken (wie ARRAY [0..3] OF BITSET64 in Modula-2)
    uint64_t select[4] = { 0, 0, 0, 0 };

    // Level 0: Nur das Bit für best_referenz setzen (1ULL wichtig für 64-Bit-Shift!)
    select[0] = (1ULL << best_referenz);

    // Level 1..3: Bits für alle Indizes mit der 2.-, 3.- und 4.-besten Übereinstimmung setzen
    for (int i = 0; i <= maxindex; i++) {
        int val = uebereinstimmung_status[i];
        if (val >= 0) {
            if (val >= top1) select[1] |= (1ULL << i);
            if (val >= top2) select[2] |= (1ULL << i);
            if (val >= top3) select[3] |= (1ULL << i);
        }
    }
    
    // 3. Lokaler Arbeits-Puffer und Längen-Tracker
    uint8_t temp_buffer[maxheaderlen * 2];
    int best_result_length = INT_MAX; // Bisher beste komprimierte Gesamtlänge (Startwert: größer als unkomprimiert)
    int best_buffer_used = 0;
    int best_payload_start = -1 ;

    
    // 4. Schleife über die 4 Level (0..3)
    for (int level = 0; level < 4; level++) {
        // Wenn für dieses Level keine Kandidaten-Bits gesetzt sind, überspringen
        if (select[level] == 0) {
            continue;
        }

        int temp_buffer_used = 0;

        // --- HIER KOMMT DER COMPRESSION-RUN FÜR 'level' IN 'temp_buffer' REIN ---
        // (Befüllt temp_buffer und setzt temp_buffer_used)


    

    
        // --- COMPRESSION-RUN FÜR 'level' IN 'temp_buffer' ---
        uint64_t mask = select[level];
        bool consensus_ok[maxheaderlen];

        // 1. Konsens für alle Header-Positionen (0 .. limit-1) ermitteln
//        printf ("Enc ") ;
        for (int pos = 0; pos < maxheaderlen ; pos++) {
            uint8_t ref = Status->lines[best_referenz][pos];
            bool all_equal = true;

            for (int r = 0; r <= maxindex; r++) {
                if (mask & (1ULL << r)) {
                    if (Status->lines[r][pos] != ref) {
                        all_equal = false;
                        break;
                    }
                }
            }
            consensus_ok[pos] = all_equal;
//            printf (consensus_ok[pos]?"+":"-") ;
         } ;
//         printf ("\n") ;

        // 2. Byte 0 schreiben: Bits 7..6 = level, Bits 5..0 = best_referenz
        temp_buffer_used = 0;
        temp_buffer[temp_buffer_used++] = (uint8_t)(((level & 0x03) << 6) | (best_referenz & 0x3F));

        int pos = 0;
        int reg_cnt = 0;
        int cur_selector_pos = -1;
        int cur_selector_in = -1;

        // Anker für den aktuell offenen regulären Block (für jederzeitiges 0xFF bis EOI)
        int block_selector_pos = -1;
        int block_start_pos = -1;
        

        // 0x00-Tracker: Was würde ein Abbruch mit 0x00 vor diesem Block kosten?
        int best_0x00_pos = -1;
        int best_0x00_out_idx = -1;
        int best_0x00_selector = -1 ;
        int best_0x00_total = INT_MAX;
        
#define regular_pos(a) (!consensus_ok[(a)] || eingabe[(a)] == Status->lines[best_referenz][(a)])
#define consensus(a) (consensus_ok[(a)] && eingabe[(a)] == Status->lines[best_referenz][(a)])
#define new_selector_and_lock_0x00 do { \
            cur_selector_pos = temp_buffer_used++ ; \
            cur_selector_in = pos ; \
            int final_possible_length = temp_buffer_used + anzahl - pos; \
            if (final_possible_length < best_0x00_total) { \
                best_0x00_total = final_possible_length; \
                best_0x00_pos = pos; \
                best_0x00_out_idx = temp_buffer_used; \
                best_0x00_selector = cur_selector_pos; \
            } ; \
        } while(0) 
#define write_selector(a) do { \
            temp_buffer[cur_selector_pos] = (uint8_t)(((a)&7)<<5 | (reg_cnt&0x1F)) ; \
            if ((a) > 0) { \
                block_selector_pos = -1; \
                block_start_pos = -1; \
            } \
            else if (block_selector_pos < 0) \
            { \
                block_selector_pos = cur_selector_pos ; \
                block_start_pos = cur_selector_in ; \
            } ; \
            reg_cnt = 0; \
        } while(0) 
        
                
   
        new_selector_and_lock_0x00 ;
        
        while (pos < limit) {

            if (regular_pos(pos)) {
                // 31 reguläre Stellen voll -> 0x1F schreiben und neuen Zwischen-Selektor anlegen
                // (block_selector_pos bleibt auf dem Anfang dieses regulären Gesamtlaufs stehen!)
                if (reg_cnt == 31) {
                    write_selector (0) ;
                    new_selector_and_lock_0x00 ;
                } ;

                if (!consensus_ok[pos]) {
                    temp_buffer[temp_buffer_used++] = eingabe[pos];
                }

                reg_cnt++;
                pos++;
            } else {
                // Irreguläres Zeichen (Konsens vorhanden, aber eingabe[pos] != consensus_val[pos])!
                // Falls reg_cnt == 31 war, erst 0x1F abschließen, um 0xFF-Kollision (7<<5 | 31) zu verhindern
                int max_lit = (reg_cnt == 31) ? 6 : 7;
                int lit_cnt = 0;

                // Irreguläre Zeichen sammeln UND vereinzelte reguläre Zeichen OHNE Konsens mitnehmen,
                // solange noch Platz im aktuellen Selektor ist und kein Konsens-Treffer auftritt!
                while (pos < limit) {
                    bool is_consensus_match = consensus(pos) ;
                    
                    if (is_consensus_match) { 
                        if (lit_cnt == max_lit) { break ; } ; // landet eh im nächsten Deskriptor 
                        if (pos+1 < limit && consensus(pos+1)) {                          
                            break; // Hier sparen wir wieder zwei Byte -> zurück in regulären Modus!
                        }
                    }
                    if (lit_cnt == max_lit) {
                        // Aktueller Selektor voll -> abschließen und zum regulären mode
                        break ;
                    } 
                    temp_buffer[temp_buffer_used++] = eingabe[pos];
                    lit_cnt++;
                    pos++;
                }
                write_selector (lit_cnt) ;
                if (pos < limit) new_selector_and_lock_0x00 ;
            }
        }
        if (reg_cnt)
        {
            write_selector (0) ;
        } ;
        
#undef regular_pos
#undef consensus
#undef new_selector_and_lock_0x00 
#undef write_selector
 
        int payload_start = limit;
        int true_buffer_used = temp_buffer_used;
        int total_with_payload = temp_buffer_used + (anzahl - limit);

        if ((best_0x00_selector >0) && (best_0x00_total <= total_with_payload)) { 
            // regelfall das auf den header random müll folgt
            temp_buffer[best_0x00_selector] = 0x00 ;
            pos = best_0x00_pos ;
            true_buffer_used = best_0x00_out_idx ;
            payload_start = pos ;
            temp_buffer_used = best_0x00_total - (anzahl - limit) ;
            // Header-Anteil, damit unten + (anzahl - best_payload_start) exakt best_0x00_total ergibt!
        } else if (block_selector_pos >= 0 ) { // nur header packet …… TCP ACK & Co
            int lenght_byte = 0 ;
            cur_selector_pos = block_selector_pos ;
            temp_buffer_used = cur_selector_pos ;
            temp_buffer[temp_buffer_used++] = 0xFF ;
            int lenght_byte_pos = temp_buffer_used++ ;
            pos = block_start_pos ;
            while (pos < limit) {
                if (!consensus_ok[pos]) {
                    temp_buffer[temp_buffer_used++] = eingabe[pos];
                }
                pos++ ;
                lenght_byte ++ ;
            } ;
            payload_start = pos ;
            temp_buffer[lenght_byte_pos] = (uint8_t)lenght_byte ;
            true_buffer_used = temp_buffer_used ;
        } else {
            temp_buffer[temp_buffer_used++] = 0x00 ;
            true_buffer_used = temp_buffer_used ;
            payload_start = pos ;
        } ;
    
        // Wenn das Ergebnis besser (kürzer) ist als der bisherige Bestwert:
        if (temp_buffer_used > 0 && temp_buffer_used < best_result_length) {
            if ((size_t)temp_buffer_used > max_speicher) { // Prüfen, ob genug Platz im Ausgabepuffer vorhanden ist
                return -3 ;
            } ;
            best_result_length = temp_buffer_used ;
            memcpy(ausgabe, &temp_buffer, (size_t)true_buffer_used);
            best_buffer_used = true_buffer_used ;
            best_payload_start = payload_start ;
        } ;
    } ;
    *Headersize = best_payload_start ; // im Ausgangspuffer ;
    if ((best_payload_start < anzahl) && copybody)
    {
        int payload_length = anzahl-best_payload_start ;
        int result_length = best_buffer_used + payload_length ;
        if ((size_t)result_length > max_speicher) { // Prüfen, ob genug Platz im Ausgabepuffer vorhanden ist
            return -2 ;
        } ;
        memcpy(&(ausgabe[best_buffer_used]), &(eingabe[best_payload_start]), (size_t)payload_length);
        return result_length ;
    } else {
        
        return best_buffer_used ; 
    } ;
}

int PIhC_Compress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
    size_t Headersize ;
    return internal_PIhC_Compress(Status, eingabe, anzahl, ausgabe, max_speicher, true, &Headersize) ;
}

int PIhC_sys_Compress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher, size_t *Headersize ) { // Process without Body
    return internal_PIhC_Compress(Status, eingabe, anzahl, ausgabe, max_speicher, false, Headersize) ;
}


static int internal_PIhC_Decompress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher, bool copybody, size_t *Headersize) {

    if (anzahl <= 2) return -6 ; // Keine Daten was soll der Hoax 

    int pos = 0 ;
    int out = 0 ;
    
    int best_level = (eingabe[pos] & 0xC0) >> 6 ;
    int best_referenz = eingabe[pos++] & 0x3F ;
    uint8_cp referenz_ptr = &Status->lines[best_referenz][0] ; // Zeigt auf Byte 0 von Zeile 0 (ganzes Feld lückenlos)
    
    
//    printf ("BestLevel %i\n", best_level) ;
       
    uint64_t select = 0;

    if (!best_level) {
        select = (1ULL << best_referenz);
        
        
    } else {
    
        int uebereinstimmung_status[maxindex+1];
        int top0 = -1, top1 = -1, top2 = -1, top3 = -1; // Beste bis 4.-beste Punktzahl
   
        // 1.B Durchlauf: Übereinstimmungen zählen & Top-4-Werte en passant mitschreiben
        for (int i = 0; i <= maxindex; i++) {
            uint8_cp status_ptr = &Status->lines[i][0]; // Zeigt auf Byte 0 von Zeile 0 (ganzes Feld lückenlos)
            uint8_cp p_in = referenz_ptr ;
            int treffer = 0;
            int j = maxheaderlen ;
            while (j-- > 0) {
                if (*p_in++ == *status_ptr++) {
                     treffer++;
                } ;
            } ;
            uebereinstimmung_status[i] = treffer;

        // Top-4-Liste aktualisieren (nur echt verschiedene Punktzahlen einsortieren)
            if (treffer > top0) {
                top3 = top2;
                top2 = top1;
                top1 = top0;
                top0 = treffer;
            } else if (treffer < top0 && treffer > top1) {
                top3 = top2;
                top2 = top1;
                top1 = treffer;
            } else if (treffer < top1 && treffer > top2) {
                top3 = top2;
                top2 = treffer;
            } else if (treffer < top2 && treffer > top3) {
                top3 = treffer;
            } ;
        } ;


        int cmp_level = -1 ;
        switch (best_level) {
            case 1 : cmp_level = top1 ; break ;
            case 2 : cmp_level = top2 ; break ;
            case 3 : cmp_level = top3 ; break ;
            default : return -9 ;
        } ;
        for (int i = 0; i <= maxindex; i++) {
            int val = uebereinstimmung_status[i];
            if (val >= cmp_level)  select |= (1ULL << i);
        }
    } ;
  

    // --- COMPRESSION-RUN FÜR 'level' IN 'temp_buffer' ---
    bool consensus_ok[maxheaderlen];

    // 1. Konsens für alle Header-Positionen (0 .. limit-1) ermitteln
//    printf ("Dec ") ;
    for (int i = 0; i < maxheaderlen; i++) {
        uint8_t ref = Status->lines[best_referenz][i];
        bool all_equal = true;

        for (int r = 0; r <= maxindex; r++) {
            if (select & (1ULL << r)) {
                if (Status->lines[r][i] != ref) {
                    all_equal = false;
                    break;
                }
            }
        }
        consensus_ok[i] = all_equal;
//        printf ((consensus_ok[i]?"+":"-")) ;
    } ;
//    printf ("\n") ;
    while (pos < anzahl) {
        
        int descriptor  = eingabe[pos++]  ;
        switch (descriptor) {
            case 0xFF :
                {
                    int anz_trail = eingabe[pos++] ;
                    if ((size_t)(out + anz_trail) > max_speicher) return -8 ;
                    
                    while (anz_trail-- > 0) {
                        if (consensus_ok[out]) {
                            ausgabe[out] = referenz_ptr[out] ;
                            out++ ;
                        } else {
                            ausgabe[out++] = eingabe[pos++] ;
                        } ;
                    } ;
                } ; /* fall through */
            case 0x00 :
                {
                    *Headersize = (size_t)(pos) ;
                    int payload_length = anzahl - pos ;
                    if (payload_length < 0) return -2 ;
                    if ((payload_length > 0) && copybody) {
                        if ((size_t)(out + payload_length) > max_speicher) return -1 ;
                        memcpy(&(ausgabe[out]), &(eingabe[pos]), (size_t)payload_length);
                        pos += payload_length ;
                        out += payload_length ;
                    } ;
                } ;
                return out;               
            default :
                {
                    int anz_regulaer = descriptor & 0x1F ;
                    int anz_irregulaer = (descriptor & 0xE0) >> 5 ;
                    if ((size_t)(out + anz_regulaer + anz_irregulaer) > max_speicher) return -7 ;

                    while (anz_regulaer-- > 0) {
                        if (consensus_ok[out]) {
                            ausgabe[out] = referenz_ptr[out] ;
                            out++ ;
                        } else {
                            ausgabe[out++] = eingabe[pos++]  ;
                        } ;
                    } ;
                
                    while (anz_irregulaer-- > 0) {
                        ausgabe[out++] = eingabe[pos++]  ;
                    } ;
                } ;
                break ;
        } ;
    } ;
    return -3 ;
} 

int PIhC_Decompress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
    size_t Headersize ;
    return internal_PIhC_Decompress(Status, eingabe, anzahl, ausgabe, max_speicher, true, &Headersize) ;
}

int PIhC_sys_Decompress(PIhC_status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher, size_t *Headersize ) { // Process without Body
    return internal_PIhC_Decompress(Status, eingabe, anzahl, ausgabe, max_speicher, false, Headersize) ;
}





void PIhC_StatusUpdate(PIhC_status_p Status, uint8_p datensatz, int anzahl) {
    if (Status == NULL || datensatz == NULL || anzahl < 0) {
        return;
    }

    // 1. Ist index außerhalb [0 .. maxindex], auf 0 korrigieren
    if (Status->index < 0 || Status->index > maxindex) {
        Status->index = 0;
    }

    // 2. Maximal maxheaderlen (oder anzahl, falls kleiner) kopieren
    int kopier_len = (anzahl > maxheaderlen) ? maxheaderlen : anzahl;

    if (kopier_len > 0) {
        memcpy(Status->lines[Status->index], datensatz, (size_t)kopier_len);
    }

    // 3. Restlichen Platz der Zeile mit 0 auffüllen
    if (kopier_len < maxheaderlen) {
        memset(&Status->lines[Status->index][kopier_len], 0, (size_t)(maxheaderlen - kopier_len));
    }

    // 4. Index reihum weitersetzen (nach maxindex kommt wieder 0)
    Status->index++;
    if (Status->index > maxindex) {
        Status->index = 0;
    }
}


void PIhC_StatusReset(PIhC_status_p Status) {
    if (Status == NULL) return;
    memset(Status, 0, sizeof(PIhC_status_t));
}

