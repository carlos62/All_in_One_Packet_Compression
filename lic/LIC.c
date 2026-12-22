#include <stdint.h>



#include <stdint.h>
#include <stddef.h>
#include <time.h>
#include "prng.h"
#include <stdbool.h>
#include <string.h>
#include "LIC.h"


static void init_rng_by_time(prng_state_t *rng)
{
    /* Sekundengenaue Systemzeit (funktioniert unter Linux & ESP32 Arduino) */
    uint64_t t_sec = (uint64_t)time(NULL);

    /* Hochauflösender CPU-Taktzähler als Feinanteil (falls innerhalb derselben Sekunde mehrfach gestartet wird) */
    uint64_t t_clk = (uint64_t)clock();

    uint64_t seed = (t_sec << 32) ^ t_clk;
    prng_seed(rng, seed);
}



// Gibt den Chi-Quadrat-Wert > chi_sq_limit zurück. 
// Bereich ~200..310 deutet stark auf Verschlüsselung (oder extrem dichte Kompression) hin.
// Χ² > limit Test …… aber mit integern 
#define freicheitsgrade 256
bool LIC_fast_can_be_compressed_Test(uint8_cp eingabe, int anzahl)  { 

    if (anzahl < freicheitsgrade) return false; // Bei zu kleinen Paketen statistisch ungenau Ausserdem schutz vor Legth spy und delay on voip 

    uint32_t counts[freicheitsgrade] = {0};
    for (int i = 0; i < anzahl; i++) {
        counts[eingabe[i]]++;
    }
    const int chi_sq_limit = 1200 ;
    int expected_times_freicheitsgrade = anzahl  ;
    int64_t chi_sq = 0;
    int limit = chi_sq_limit*freicheitsgrade*expected_times_freicheitsgrade ;

    for (int i = 0; i < freicheitsgrade; i++) {
        int diff = counts[i] * freicheitsgrade - expected_times_freicheitsgrade;
        int64_t sq = diff * diff ;
        if (sq > limit) return true ;
        chi_sq += sq ;
        if (chi_sq  > limit) return true  ;
    }
    return false ;
}


// Entspricht exakt: ROL.L #n, D0 (32-Bit Rotate Left)
static inline uint32_t rol32(uint32_t val, unsigned int shift) {
    shift &= 31; // Verhindert Undefined Behavior bei shift == 0 oder >= 32
    return (val << shift) | (val >> ((32 - shift) & 31));
}

// Entspricht exakt: ROR.L #n, D0 (32-Bit Rotate Right)
static inline uint32_t ror32(uint32_t val, unsigned int shift) {
    shift &= 31;
    return (val >> shift) | (val << ((32 - shift) & 31));
}


#include "Transfer_Rapit_MIA.h" 


static int find_basis_data (uint8_cp eingabe, int anzahl, uint8_cp *anfang, uint8_cp *ende) {
    if (anzahl <= 0) return -1 ;
    int mode = 0x7F & *eingabe++ ; // Oberstes Bit und 0x7F sind reserviert für einen Nachbrenner ……… 
    anzahl -- ;
    *anfang = eingabe ;
    *ende = eingabe + anzahl ;
    if (mode) {
        mode -- ;
        mode /= 3 ;
        int pre = (mode % 10);               // Anzahl non utf character ohne das mode byte 
        int post = (mode / 10);
        if (pre == 9)
        {
            if (anzahl-- < 1) return -1 ;
            pre += (int) *(*anfang)++ ;
        } ;
        if (anzahl < post + pre) return -2 ; // Wenn weniger Daten als head und tail zusammen dann passt was definitiv nicht 
        *anfang += pre ;
        *ende -= post ;
    } ;
    return (int)(*ende - *anfang) ;          // Anzahl der UTF normalisierten Byte
}

bool Buffer_Has_Lic_Compression (uint8_cp eingabe, int anzahl) {
    return (anzahl > 0) && (0 != (*eingabe & 0x80)) ;
}

void LIC_StatusUpdate ( LIC_status_p Status , uint8_cp eingabe, int anzahl ) {
    if (Status == NULL) return ;
    if (anzahl <= 0) return ;
    if (Buffer_Has_Lic_Compression(eingabe,anzahl)) return ; // wie jetzt …… das muss dekomprimiert sein!
    uint8_cp Anfang ;
    uint8_cp Ende ;
    if (find_basis_data (eingabe, anzahl, &Anfang, &Ende) <0) return  ; // Hä ?
    ReCodeChar (Anfang, (int)(Ende-Anfang), Status) ;
}

int LIC_Compress(LIC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
/* 
 *  >0 Anzahl der Ergebnisbytes 
 *  <0 insufficient storage 
 * 
 * Der Puffer MUSS vorher mit UTFC uncodiert worden sein 
 */
    if (Status == NULL) return -1;
    if (eingabe == NULL) return -11;
    if (anzahl <= 0) return -12;
    if (ausgabe == NULL) return -13;
    if (Buffer_Has_Lic_Compression(eingabe,anzahl)) return -2 ; // wie jetzt 2 x komprimieren ist bullshit ;
    if (max_speicher< (size_t) anzahl) return -3 ;
    do {
        uint8_cp Lesezeiger = eingabe ;
        uint8_p  Schreibzeiger = ausgabe ;
        uint8_cp Anfang ;
        uint8_cp Ende ;
        if (find_basis_data (eingabe, anzahl, &Anfang, &Ende) <0) break  ;
        *Schreibzeiger++ = *Lesezeiger++ | 0x80 ; // Markierung das LIC verwendet wurde
        while (Lesezeiger < Anfang) *Schreibzeiger++ = *Lesezeiger++ ; // Pre Bytes aus UTF8C
        
        uint8_cp Lesezeiger2 = Ende ; // Post Bytes aus utfC Muss ich schon hier übertragen wegen padding 
        while (Lesezeiger2 < eingabe + (size_t)anzahl) *Schreibzeiger++ = *Lesezeiger2++ ;
        
        size_t Anzahl_Bytes = (Ende-Anfang) ;
        int BufferPos = 0 ;
        uint16_t Version = SaveVersion (Status) ;
        uint32_t Value = SaveMarkovBuffer (Status) ;
        bool full = false ;
        while (Lesezeiger < Ende) {
            CryptChar (*Lesezeiger++, &BufferPos, Schreibzeiger, Anzahl_Bytes, Status, &full) ; 
            if (full) break ;
        } ;
        CloseBuffer (&BufferPos, Schreibzeiger, Anzahl_Bytes, Status) ;
        SetVersion (Status, Version) ;
        SetMarkovBuffer (Status,Value) ;
        Status->Dummy=0 ;
        if (full) {break ; } ;
        
        
        Schreibzeiger += (BufferPos + 7) >> 3 ;
        if (Schreibzeiger > ausgabe + max_speicher) return -4 ;
        if (Schreibzeiger >= ausgabe + (size_t)anzahl) break ; //Fallback
        int result = Schreibzeiger - ausgabe ;
        if (result & 1) {   // Hier kümmern wir uns um lengenleaks …… erstmal löschen wir die information in der hälfte der fälle komplett aus ………
            if (Schreibzeiger >= ausgabe + (size_t)anzahl) break ; //Fallback
            *Schreibzeiger++ = prng_next(&Status->prng_status) & 0xFF ;
            result ++ ;
        } ;
        if (prng_next(&Status->prng_status) & 1) {   // dann sorgen wir wieder dafür das die Verteilung unauffällig ist ……… damit die Schnullerbacken möglichst viel Lebenszeit verschwenden ………
             if (Schreibzeiger >= ausgabe + (size_t)anzahl) break ; //Fallback
            *Schreibzeiger++ = prng_next(&Status->prng_status) & 0xFF ;
            result ++ ;
        } ;
        return result ;
    } while(0) ;
    
/*
 * Ok hat nicht funktioniert …… wir gehen in den Fallback
 */
    memcpy (ausgabe, eingabe, (size_t)anzahl) ;
    return anzahl ;
}




int LIC_Decompress(LIC_status_p Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher) {
/*
 *  Anzahl der Dekomprimierten Bytes 
 *  <0 insufficient storage 
 */
    if (Status == NULL) return -1;
    if (eingabe == NULL) return -11;
    if (anzahl <= 0) return -12;
    if (ausgabe == NULL) return -13;
    if (Buffer_Has_Lic_Compression(eingabe,anzahl)) {
        uint8_cp Lesezeiger = eingabe ;
        uint8_p  Schreibzeiger = ausgabe ;
        uint8_cp Anfang ;
        uint8_cp Ende ;
        if (find_basis_data (eingabe, anzahl, &Anfang, &Ende) <0) return -2  ; // Der Buffer ist Abfall
        // Umstellen da das Bitarray am ende steht damit ich das anti Leak Padding umsetzen kann 
        size_t post_bytes = eingabe+anzahl-Ende ; 
        uint8_cp Anfang2 = Anfang+post_bytes ;
        uint8_cp Limit = Schreibzeiger+max_speicher ;
        Ende = eingabe+anzahl ;
        *Schreibzeiger++ = *Lesezeiger++ & 0x7F ; // Markierung das LIC verwendet wurde entfernen
        while (Lesezeiger < Anfang) *Schreibzeiger++ = *Lesezeiger++ ; // Pre Bytes aus UTF8C
        int BufferPos = 0 ;
        size_t Anzahl_Bytes = ((eingabe+anzahl)-Anfang2) ;
        
        uint16_t Version = SaveVersion (Status) ;
        uint32_t Value = SaveMarkovBuffer (Status) ;
        bool leer = false ;
        while (!leer) {
            DeCryptChar ( Schreibzeiger++, &BufferPos, Anfang2, Anzahl_Bytes, Status, &leer ) ;
            if (Schreibzeiger >= Limit) return -3 ; // Kann an sich nicht sein 
        } ;
        Schreibzeiger -- ; // Null Byte geschrieben wegen Aufruf der leer setzt
        SetVersion (Status, Version) ;
        SetMarkovBuffer (Status,Value) ;
        
        
        while (Lesezeiger < Anfang2) 
        {
            if (Schreibzeiger >= Limit) return -3 ; // Kann an sich nicht sein 
            *Schreibzeiger++ = *Lesezeiger++ ; // Post Bytes aus UTF8C
        } ;
        // Die Padbytes fallen hier hinten runter weil diese hinter dem EOI Symbol stehen.
        // Deswegen ist der Bitstring am Ende des Paketes
        return  (int)(Schreibzeiger-ausgabe) ;
    } ;
/*
 * Hier läuft was suboptimal …… sollte eigentlich nie hier aufschlagen …… Bitte Buffer_Has_Lic_Compression verwenden um unnötiges Geschaufele zu vermeiden.
 */
    if ((size_t)anzahl > max_speicher) return -2 ;
    memcpy (ausgabe, eingabe, (size_t)anzahl) ;
    return anzahl ;
}


void LIC_StatusReset  ( LIC_status_p Status ) {
    if (Status == NULL) return;
    memset(Status, 0, sizeof(LIC_status_t));
    init_rng_by_time(&Status->prng_status) ;
}

