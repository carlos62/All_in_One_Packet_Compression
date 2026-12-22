/*
DEFINITION MODULE TransferRapid;

(*
**
** Datenreduktion
**
** Version: V#0005
**
*)

(*

                         Spezifikation des

                Datenreduktionsalgorithmus SPEEDY
        Implementation in 68000 Assembler, eingebunden in das
                       GEPARD Modula−2 System

                              von
      Hans Carlos Hofmann, Friedensstr. 8, 6334 Asslar Berghausen



     Zweck des Algorithmus ist es, eine Zeichensequenz in ihrer Länge
     zu reduzieren. Der Algorithmus ist transparent für 8−Bit Zeichen,
     so daß multinationale Zeichensätze übertragen werden können.
     Dazu werden die 8−Bit Zeichen verschlüsselt, wobei die Codierung
     von den vorangegangenen Zeichen und der Startcodierung abhängt.
     Damit wird erreicht, daß der Algorithmus in der Lage ist, sich
     selbst−optimierend der vorgegebenen Zeichensequenz anzupassen
     und er damit sehr flexibel ist.

     Bei der Benutzung der spezifizierten Routinen aus einem Assambler−
     programm heraus sind die Parameter in bestimmten Registern
     zu übergeben, welche im Implementations−Modul dokumentiert sind.

     Die Ausführungszeiten wurden auf einem 68010−System mit 10MHz
     Takt bestimmt. Deshalb müssen die Zeiten einer Umrechnung
     auf das Geschwindigkeitsniveau der 68000 CPU unterzogen werden.
     Die von mir garantierten Ausfürungszeiten gelten unter der
     Voraussetzung, daß eine 68000 CPU mit 10MHz Taktfrequenz benutzt
     wird, welche keine Wait−Zyklen im Zugriff auf RAM und ROM ausführt.

     Der Kompressions−Faktor ist nicht eindeutig festgelegt, da sie von der
     Struktur des Textes abhängt :

         Normaler Text : 2−2.3
         Programmcode : 2.4−2.9
         Full Screen :   bis über 3.3

     Diese Werte sind auf eine 64 Byte Blockung bezogen !

     Wird der Algorithmus mit einer Zeichenfolge konfrontiert, welche
     statistisch gleichverteilt und paarweise unabhängig ist, so
     sinkt die Kompression auf 0.7, ihren niedrigst möglichen Wert.
*)

TYPE
   CodeBuffer;
   (*
   ** 32−Bit Pointer auf einen Speicherbereich von 100kByte Größe,
   ** welcher die augenblickliche Codierung definiert.
   *)


PROCEDURE Initialize (VAR code : CodeBuffer);
(*
** Zweck dieser Routine ist es, den Codespeicher von dem Betriebs−
** system anzufordern und ihn mit Nullen vorzubesetzen. Der Wert
** von <code> wird auf die Anfangsadresse des Speichers gesetzt.
*)

PROCEDURE FreeMemory (VAR code : CodeBuffer);
(*
** Zweck dieser Routine ist es, den Codespeicher dem Betriebssystem
** zurückzugeben. Der Wert von <code> wird auf NIL gesetzt.
*)


PROCEDURE Load (code : CodeBuffer; FileName : STRING);
(*
** Diese Routine holt eine Codierung von einem File. Diese Routine
** kann optional zwischen der Routine ’Initialize’ und einer der
** Routinen zur Verschlüsselung oder Entschlüsselung gerufen
** werden. Damit ist es möglich, den Algorithmus mit einer
** Codierung zu starten, die für die angestrebte Applikation
** optimal ist. Dadurch kann man für kurze Anwendungen die
** Lernzeit des Algorithmus sparen.
*)

PROCEDURE Save (code : CodeBuffer; FileName : STRING);
(*
** Diese Routine ist das Gegenteil der Routine ’load’. Will man
** eine Startcodierung für eine bestimmte Sprache erzeugen,
** so muß man eine große Zeichensequenz mit der Sprache als Inhalt
** verschlüsseln, um dann die entstandene Codierung mit der
** Routine ’save’ abzuspeichern.
*)


PROCEDURE CryptChar (    zeichen   : CHAR;
                     VAR bufferpos : CARDINAL;
                     VAR buffer    : ARRAY OF WORD;
                         code      : CodeBuffer;
                     VAR full      : BOOLEAN);
(*
** Zweck dieser Routine ist es, ein Zeichen in einen Puffer
** auszugeben. Das auszugebende Zeichen befindet sich in der
** Variablen <Zeichen>. Der Puffer, in den das Zeichen abgelegt
** werden soll, ist ein Speicherbereich beliebiger Länge,** jedoch nicht mehr als 4kByte Größe. Die CARDINAL Variable
** <bufferpos> gibt an, bis zu welchem Bit der Puffer
** gefüllt worden ist. Sie muß zu Beginn des Schreibens in
** einen noch leeren Puffer mit 0 besetzt werden.
** Die Variable <code> gibt den Verweis auf die zu benutzende
** Codierung. Mit der logischen Variablen <full> wird mitgeteilt,
** ob das Zeichen noch in dem Puffer untergebracht werden konnte
** oder ob der Puffer abgeschlossen worden ist. Ist das Zeichen
** in den Puffer gebracht worden, d.h. <full> ist FALSE, so wird
** der Code gemäß dem Zeichen geändert. Ist <full> TRUE, so
** unterbleibt das, so daß der Aufruf der Routine mit einem
** neuen, leeren Puffer wiederholt werden kann.
**
** Die Ausführungszeit der Routine beträgt:
**    Im Mittel :        < 0.270 msec
**    Im Maximum :       < 0.500 msec
**    Meine Garantie :   < 0.600 msec
**
** Die Ausführungszeit, um einen 64Byte Puffer zu füllen, beträgt:
**    Im Mittel :      < 44.800 msec
**    Im Maximum :     < 108.800 msec
**    Meine Garantie : < 128.000 msec
** Auf ein einzelnes Byte umgerechnet:
**    Im Mittel :        < 0.740 msec
**    Im Maximum :       < 1.700 msec
**    Meine Garantie :   < 2.000 msec
*)


PROCEDURE CloseBuffer (VAR bufferpos : CARDINAL;
                       VAR buffer    : ARRAY OF WORD;
                           code      : CodeBuffer);
(*
** Soll ein Puffer nur zum Teil gefüllt werden, um zum Beispiel
** den letzten Puffer eines Textes zu bilden, so ist die Routine
** ’closebuffer’ zu benutzen. Beim Lesen des Puffers wird diese
** Endemarke dann erkannt. Die in <code> gespeicherte Codierung
** wird nicht geändert.
**
**
** Die Ausführungszeit der Routine beträgt:
**    Im Mittel :        < 0.270 msec
**    Im Maximum :       < 0.500 msec
**    Meine Garantie :   < 0.600 msec
*)


PROCEDURE DeCryptChar (VAR zeichen   : CHAR;
                       VAR bufferpos : CARDINAL;
                       VAR buffer : ARRAY OF WORD;
                           code : CodeBuffer;
                       VAR empty : BOOLEAN);
(*
** Zweck dieser Routine ist es, ein Zeichen aus einem Puffer
** auszulesen. In <buffer> wird der Routine der Puffer übergeben,
** wobei es für die Funktion essentiell ist, daß der Puffer
** in der gleichen Länge übergeben wird, wie er beim Schreiben
** ’cryptchar’ übergeben wurde. <Bufferpos> gibt an, wie viele
** Bits aus dem Puffer ausgewertet wurden. Bei Beginn eines neuen
** Puffers ist diese Variable mit 0 zu besetzen. Die Variable <code>
** enthält die augenblickliche Codierung, die natürlich mit
** der bei der Codierung benutzten übereinstimmen muß.
** Ist noch ein Zeichen im Puffer vorhanden, so wird es in
** der Variablen <Zeichen> zurückgegeben. In der Variablen
** <empty> wird in diesem Fall FALSE zurückgegeben, <code>
** wird gemäß dem Zeichen geändert. Ist kein Zeichen mehr
** im Puffer oder wird eine von ’closebuffer’ geschriebene Endemarke
** erkannt, so ist <empty> TRUE. Die Codierung wird in diesem Fall
** nicht geändert, die Variable <Zeichen> ist undefiniert.
**
** Die Ausführungszeit der Routine beträgt:
**    Im Mittel :        < 0.270 msec
**    Im Maximum :       < 0.450 msec
**    Meine Garantie :   < 0.550 msec
** Die Ausführungszeit, um einen 64Byte Puffer zu lesen, beträgt:
**    Im Mittel :       < 44.800 msec
**    Im Maximum :      < 115.200 msec
**    Meine Garantie : < 128.000 msec
** Auf ein einzelnes Byte umgerechnet:
**    Im Mittel :        < 0.700 msec
**    Im Maximum :       < 1.800 msec
**    Meine Garantie :   < 2.000 msec
*)

(*
** Programmierbeispiel:
**
** Deklarationen:
**
**    const bufflen=60;
**    var fi,fo : file;
**    code : CodeBuffer;
**    buffer : Array [0..31] of word;
**    pos : cardinal;
**    c : char;
**    full,empty : boolean;
**
** Befehle um eine Datei zu entschluesseln:
**
**    fileopen(fi,data,typed,fReadOnly,bufflen);
**    filecreate(fo,asci,Text,fReadAndWrite,bufflen);
**    Initialize(code);
**    load(code,’TCB.Data’); (* für den Fall einer speziellen Startcodierung *)
**    while not eof(fi) do
**       pos := 0;
**       fget(fi,buffer);
**       loop
**          decryptchar(c,pos,buffer,code,empty);
**          if empty then
**             exit;**          else
**             fwrite(fo,c);
**          end;
**       end;
**    end;
**    freememory(code);
**    fileclose(fo,lock);
**    fileclose(fi,normal);
**
** Befehle um eine Datei zu verschluesseln:
**
**    fileopen(fi,asci,Text,fReadOnly,bufflen);
**    filecreate(fo,data,Typed,fReadAndWrite,bufflen);
**    Initialize(code);
**    load(code,’TCB.Data’); (* für den Fall einer speziellen Startcodierung *)
**    pos := 0;
**    while not eof(fi) do
**       fread(fi,c);
**       cryptchar(c,pos,buffer,code,full);
**       if full then
**          fput(fo,buffer);
**          pos := 0;
**          cryptchar(c,pos,buffer,code,full);
**       end;
**    end;
**    closebuffer(pos,buffer,code);
**    fput(fo,buffer);
**    save(code,’TCE.Data’); (* für den Fall, daß die Endcodierung als Start−
**                              codierung benutzt werden soll *)
**    freememory(code);
**    fileclose(fo,lock);
**    fileclose(fi,normal);
**
*)

END TransferRapid
*/




#include <stdint.h> // Für uint8_t (garantiert 8-Bit unsigned)
#include "LIC.h"
#include <stddef.h>
#include <stdbool.h>


/*
 * 
Procedure SetUpPosition ;
    (* Zweck der subroutine ist es, die register A4 − A6 auf die
       gueltigen Werte zu setzen, sowie D7 mit false zu initialiesieren   *)

begin
  ASSEMBLER
    moveq.l #1,D7                ; D7 wird auf true gesetzt
    move.l D3,A4                 ; Vorbesetzen des Adressregister
    move.l D3,A5                 ; Vorbesetzen des Adressregister
    clr.l D0                     ; Nullsetzen von D0
    move.b 3(A0),D0              ; Holen des lezten uebertragenen Zeichen
    eori.b #$60,D0               ; umdrehen von Bits
    clr.l D1                     ; Nullsetzen von D1
    move.b 2(A0),D1              ; Holen des vorlezten Zeichens
    eori.b #$60,D1               ; umdrehen von Bits
    mulu #181,D1                 ; Stellenwert multipliezieren
    add.l D1,D0                  ; Summe
    move.l D0,D1                 ; copieren von D0 nach D1
    divu #48894,D1               ; Divison zur Berechnung des Rests
    lsr.l #8,D1                  ; Rest nach unten Schieben oeben Teil Loeschen
    lsr.l #8,D1
    adda.l D1,A4
    adda.l D1,A4
    clr.l D1                     ; Nullsetzen von D1
    move.b 1(A0),D1              ; Holen des vorvorlezten Zeichens
    eori.b #$60,D1               ; umdrehen von Bits
    mulu #22201,D1               ; Stellenwert multipliezieren
    add.l D1,D0                  ; Summe
    divu #48894,D0               ; Divison zur Berechnung des Rests
    lsr.l #8,D0                  ; Rest nach unten Schieben oeben Teil
    lsr.l #8,D0                  ; Loeschen
    adda.l D0,A5
    adda.l D0,A5
    move.l D2,A6                 ; Vorbesetzen des Adressregister
    clr.l D0                     ; Nullsetzen von D0
    move.b 3(A0),D0              ; Holen des lezten uebertragenen Zeichen
    mulu #18,D0                  ; Multiplizieren des Zeichenoffset
    adda.l D0,A6                 ; Addresse Berechnen
  END;
end SetUpPosition ;

 */


#define SetUpPosition \
            D7=1 ; \
            A4=A0+offsetof(LIC_status_t,cache) ; \
            A5=A4 ; \
            D0=*(A0+3) ; \
            D0^=0x60 ; \
            D1=*(A0+2) ; \
            D1^=0x60 ; \
            D1*=181 ; \
            D0+=D1 ; \
            D1=D0 ; \
            D1%=48894 ; \
            A4+=D1<<1 ; \
            D1=*(A0+1) ; \
            D1^=0x60 ; \
            D1*=22201 ; \
            D0+=D1 ; \
            D0%=48894 ; \
            A5+=D0<<1 ; \
            A6=A0+offsetof(LIC_status_t,zeichen) ; \
            D0=*(A0+3) ; \
            D0*=17 ; \
            A6+=D0  

/*
 * 
procedure UpdateCasch ;
    (* Zweck der Subroutine Updatecasch ist es, das Caschfeld und die
       Vergangenheit upzudaten, sowie D7 auf True zu setzen *)

begin
  ASSEMBLER
    moveq #0,D7                  ; D7 auf false setzen
    cmp.b 1(A5),D6               ; Testen ob das gegewertige Zeichen mit
                                 ; dem Slvezeichen2 uebereinstimmt
   bne Slave2                    ; Sprung fals slavezeichen geaendert wird
   move.b D6,(A5)                ; Aendern des Masterzeichens
   bra endif1                    ; Sprung zum ende des ifs
 Slave2
   move.b D6,1(A5)               ; Aendern des Slavezeichens
 endif2
   cmp.b 1(A4),D6                ; Testen ob das gegewertige Zeichen mit
                                 ; dem Slvezeichen1 uebereinstimmt
    bne Slave1                   ; Sprung fals slavezeichen geaendert wird
    move.b D6,(A4)               ; Aendern des Masterzeichens
    bra endif1                   ; Sprung zum ende des ifs
  Slave1
    move.b D6,1(A4)              ; Aendern des Slavezeichens
  endif1
    move.l (A0),D0               ; Holen der Vergangenheit
    lsl.l #8,D0                  ; Weiterschieben der Zeichen
    move.b D6,D0                 ; Eintragen des Gegenwaertigen Zeichens
    move.l D0,(A0)               ; Zuruekspeichern
  END;
end UpdateCasch ;
 * 
 */
            
            
#define UpdateMarkov \
            D7=0 ; \
            *(A0)=*(A0+1) ; \
            *(A0+1)=*(A0+2) ; \
            *(A0+2)=*(A0+3) ; \
            *(A0+3)=D6 
#define UpdateCache \
            if (D6==*(A5+1)) { \
            *(A5)=D6 ; \
            } else { \
            *(A5+1)=D6 ; } ; \
            if (D6==*(A4+1)) { \
            *(A4)=D6 ; \
            } else { \
            *(A4+1)=D6 ; } ; \
            UpdateMarkov 
            
/*
 * 
procedure UpdateZeichen ;
    (* Zweck der subroutine UpdateZeichen ist es, im Falle das
       ein Fail auftritt, die Zeichensatztabelle zu aendern *)

begin
  ASSEMBLER
    move.w (A6),D0               ; Holen des overwritepointers
    move.b D6,2(A6,D0.W)         ; Eintragen des Zeichens
    addq.w #1,D0                 ; Um eins Erhoehen
    andi.w #15,D0                ; Modulu 16
    move.w D0,(A6)               ; Abspeichern
  END;
end UpdateZeichen ;
 * 
 */

#define UpdateZeichen \
            D0=*(A6) ; \
            *(A6+D0+1)=D6 ; \
            D0++; \
            D0&=0x0F; \
            *(A6)=D0 ; 

/*
 * 
procedure CalculateZeichen ;
    (* Zweck der Subroutine CalculateZeichen ist es, das Wahrschein−
       lichste Zeichen zu Ermitteln und es in D0 zurueckzugeben *)

begin
  ASSEMBLER
    clr.l D0                     ; Nullsetzen von D0
    move.b 1(A5),D0              ; Holen des dreiwertigen Slavezeichens
    cmp.b (A5),D0                ; Test auf gleiheit von Master1 und Slave1
    beq endcz1
    move.b 1(A4),D0              ; Eintragen des zweiwertigen Slavezeichens
    move.b (A5),D2               ; Eintragen des dreiwertigen Masterzeichen
    move.b 1(A5),D3              ; Eintragen des dreiwertigen Slavezeichens    Cmp.b D0,D2
    bne endcz2
    move.b (A4),D2               ; Überschreiben mit zweiwertigen Masterzeichen
    bra endcz
  endcz2
    Cmp.b D0,D3
    bne endcz
    move.b (A4),D3               ; Überschreiben mit zweiwertigen Masterzeichen
    bra endcz
  endcz1
    move.b 1(A4),D2
    move.b (A4),D3
  endcz
  END;
end CalculateZeichen ;
 * 
 */

            
#define CalculateZeichen \
            do { \
            D0 = *(A5+1) ; \
            if (D0 != *(A5)) { \
            D0 = *(A4+1) ; \
            D2 = *(A5) ; \
            D3 = *(A5+1) ; \
            if (D0 == D2) { \
            D2 = *(A4) ; \
            break ; \
            } else if (D0 == D3) { \
            D3 = *(A4) ; \
            break ; \
            } ; \
            } else { \
            D2 = *(A4+1) ; \
            D3 = *(A4) ; \
            break ; \
            } ; \
            } while(0) ;
            

/*
Procedure Out1 ;
    (* Zweck der Subroutine Out1 ist es, eine 1 in den Puffer auszugeben.
       Nach Verlassen der Routine Hat das C bit folgende Werte:
       C = 0 : der Puffer ist voll, es konnte nichts mehr audgegeben
               werden
       C = 1 : alles OK *)

begin
  ASSEMBLER
    cmp.l D5,D4                  ; Testen ob noch ein Bit in den Puffer Passt
    bcc out1end
    BFSet (A1){D4:1}
    addq.l #1,D4                 ; Bitpointer um eins Weitersetzen
    ori.b #1,ccr                 ; Carry bit setzen
  out1end
  END;
end Out1 ;
*/

#define Out1 \
            ccr &= 0xFE ; \
            if (D4<D5) { \
            *(A1+(D4>>3))|=(0x80>>(D4&7)) ; \
            D4++ ; \
            ccr |= 1 ; } 


/*
procedure Out0 ;
    (* Zweck der Subroutine Out0 ist es, eine 0 in den Puffer auszugeben.
       Nach Verlassen der Routine Hat das C bit folgende Werte:
       C = 0 : der Puffer ist voll, es konnte nichts mehr audgegeben
               werden
       C = 1 : alles OK *)

begin
  ASSEMBLER
    cmp.l D5,D4                  ; Testen ob noch ein Bit in den Puffer Passt
    bcc out0end
    BFClr (A1){D4:1}
    addq.l #1,D4                 ; Bitpointer um eins Weitersetzen
    ori.b #1,ccr                 ; Carry bit setzen
  out0end
  END;
end Out0 ;
*/

#define Out0 \
            ccr &= 0xFE ; \
            if (D4<D5) { \
            *(A1+(D4>>3))&=~(0x80>>(D4&7)) ; \
            D4++ ; \
            ccr |= 1 ; } 

            
/*
 procedure OutFeld ;
    (* Zweck der Subroutine OutFeld ist es, eine Bitfeld auszugeben.
       D0.L ist die Länge, D1.L der Wert des Feldes
       C = 0 : der Puffer ist voll, es konnte nichts mehr audgegeben
               werden
       C = 1 : alles OK *)

begin
  ASSEMBLER
    Add.L D4,D0
    cmp.l D0,D5                  ; Testen ob noch ein Bit in den Puffer Passt
    bcs   BufferFull
    Sub.L D4,D0
    BFins D1,(A1){D4:D0}
    add.l D0,D4                  ; Bitpointer Weitersetzen
    ori.b #1,ccr                 ; Carry bit setzen
    Bra   OutFeldEnd
  BufferFull
    Sub.L D5,D0
    Lsr.L D0,D1
    Move.L D5,D0
    Sub.L D4,D0
    Beq OutFeldEnd
    Bcs Fehler
    BFins D1,(A1){D4:D0}
  Fehler
    Move.L D5,D4
  OutFeldEnd
  END;
end OutFeld ;
*/


/*
procedure OutZeichen ;
    (* Zweck der Subroutine OutZeichen ist es, das aktuelle Zeichen
       Bitweise in den Puffer auszugeben. D1 und D0 werden zerstoert.
       Nach Verlassen der Routine Hat das C bit folgende Werte:
       C = 0 : der Puffer ist voll, es konnte nichts mehr audgegeben
               werden
       C = 1 : alles OK *)

begin
  ASSEMBLER
    Move.L D4,D0                 ; Bitpointer Copieren und
    addq.l #7,D0                 ; um acht Weitersetzen
    cmp.l D5,D0                  ; Testen ob noch ein Bit in den Puffer Passt
    bcc BufferFull
    BFins D6,(A1){D4:8}
    addq.l #8,D4                 ; um acht Weitersetzen
    ori.b #1,ccr                 ; Carry bit setzen
  BufferFull
  END;
end OutZeichen ;
*/
           
#define OutZeichen \
            for (int i = 0 ; i <= 7 ; i++) { \
            if ((0x80>>i) & D6) { \
            Out1 ; \
            } else { \
            Out0 ; } } 
           
           
/*
procedure OutNibble ;
    (* Zweck der Subroutine OutNibble ist es, das Nibble in D1
       Bitweise in den Puffer auszugeben. D1 und D0 werden zerstoert.
       Nach Verlassen der Routine Hat das C bit folgende Werte:
       C = 0 : der Puffer ist voll, es konnte nichts mehr audgegeben
               werden
       C = 1 : alles OK *)

begin
  ASSEMBLER
    Move.L D4,D0                 ; Bitpointer Copieren und
    addq.l #3,D0                 ; um acht Weitersetzen
    cmp.l D5,D0                  ; Testen ob noch ein Bit in den Puffer Passt
    bcc BufferFull
    BFins D1,(A1){D4:4}
    addq.l #4,D4                 ; um vier Weitersetzen    ori.b #1,ccr                 ; Carry bit setzen
  BufferFull
  END;
end OutNibble ;
 */

#define OutNibble \
            for (int i = 0 ; i <= 3 ; i++) { \
            if ((8>>i) & D1) { \
            Out1 ; \
            } else { \
            Out0 ; } }

            
            
            
#define InBit \
            ccr &= 0xFE ; \
            if (D4<D5) { \
            if (*(A1+(D4>>3))&(0x80>>(D4&7))) { \
            ccr = 17 ; \
            } else { \
            ccr = 5 ; } ; \
            D4++ ; \
            } ; \
            

            
/*
procedure InZeichen ;
    (* Zweck der Subroutine InZeichen ist es, eine Zeichen aus den Puffer
       zu holen. Nach Verlassen der Routine Hat das C bit folgende Werte:
       C = 0 : der Puffer ist leer, es konnte nichts mehr gelesen
               werden
       C = 1 : alles OK *)

begin
  ASSEMBLER
    Move.L D4,D0                 ; Bitpointer Copieren und
    addq.l #7,D0                 ; um acht Weitersetzen
    cmp.l D5,D0                  ; Testen ob noch ein Bit in den Puffer Passt
    bcc BufferFull
    BFExtU (A1){D4:8},D6
    addq.l #8,D4                 ; um acht Weitersetzen
    ori.b #1,ccr                 ; Carry bit setzen
  BufferFull
  END;
end InZeichen ;
*/            

#define INZeichen \
            ccr |= 1 ; \
            D6 = 0 ; \
            for (int i_iz = 0 ; (i_iz <= 7) && (ccr & 1) ; i_iz++) { \
            InBit ; \
            if ((ccr & 1) != 0) { \
            D6 = ((D6<<1) | ((ccr & 0x10) ? 1 : 0)) ; }}
  
  
/*
procedure InNibble ;
    (* Zweck der Subroutine InNibble ist es, eine Nibble aus den Puffer
       zu holen. Nach Verlassen der Routine Hat das C bit folgende Werte:
       C = 0 : der Puffer ist leer, es konnte nichts mehr gelesen
               werden
       C = 1 : alles OK *)

begin
  ASSEMBLER
    Move.L D4,D0                 ; Bitpointer Copieren und
    addq.l #3,D0                 ; um acht Weitersetzen
    cmp.l D5,D0                  ; Testen ob noch ein Bit in den Puffer Passt
    bcc BufferFull
    BFExtU (A1){D4:4},D1
    addq.l #4,D4                 ; um vier Weitersetzen
    ori.b #1,ccr                 ; Carry bit setzen
  BufferFull
  END;
end InNibble ;
*/

#define InNibble \
            ccr |= 1 ; \
            D1 = 0 ; \
            for (int i_in = 0 ; (i_in <= 3) && (ccr & 1) ; i_in++) { \
            InBit ; \
            if ((ccr & 1) != 0) { \
            D1 = ((D1<<1) | ((ccr & 0x10) ? 1 : 0)) ; }} 


/*
PROCEDURE FlushCode ;          (* *** ... *)
BEGIN
  ASSEMBLER
    Tst.W 4(A0)
    Beq.W NoPendingCode
    MoveM.L D1/D0/D6,−(A7)
SecondPartition
    Clr.L D0
    Move.W 4(A0),D0
    Tst.W 8(A0)
    Beq NoSuperPack
    Cmpi.W #9,D0
    Bcs OutPutOnes
    MoveQ #4,D0                  ; Das Zeichen muss im Klartext uebermittelt
    MoveQ #0,D1                  ; werden
    Jsr OutFeld
    bcs BufferOk4
    Trap #5
BufferOk4
    Bra SuperPackOut
NoSuperPack
    Cmpi.W #16,D0
    Bcc LongRepeatFeld
OutPutOnes
    MoveQ #−1,D1                  ; werden
    Jsr OutFeld
    bcs BufferOk3
    Trap #5
BufferOk3
    Bra.W FlushReady
LongRepeatFeld
    MoveQ #3,D0                  ; Das Zeichen muss im Klartext uebermittelt
    MoveQ #1,D1                  ; werden
    Jsr OutFeld
    bcs BufferOk1
    Trap #5
BufferOk1
    Move.W 6(A0),D6
    jsr OutZeichen               ; Ausgabe des Zeichens im Klartext
    bcs BufferOk2
    Trap #5
BufferOk2
SuperPackOut
    Move.W 4(A0),D1
    Subi.W #$9,D1
    Cmpi.W #$26,D1
    Bcc LongOut
    Cmpi.W #$F,D1
    Bcc DoubleOut
    jsr OutNibble
    bcs BufferOk
    Trap #5
BufferOk
    Bra AusgabeFertig
DoubleOut
    MoveQ #$E,D1
    jsr OutNibble
    SubI.W #23,4(A0)
    Move.W #True,8(A0)
    Bra SecondPartition
LongOut
    ST D1    
    jsr OutNibble
    bcs BufferOkA
    Trap #5
BufferOkA
    Move.B 4(A0),D6
    jsr OutZeichen
    bcs BufferOkB
    Trap #5
BufferOkB
    Move.B 5(A0),D6
    jsr OutZeichen
    bcs BufferOkC
    Trap #5
BufferOkC
AusgabeFertig
    Move.W #True,8(A0)
FlushReady
    Clr.W 4(A0)
    MoveM.L (A7)+,D1/D0/D6
NoPendingCode
  END;
END FlushCode ;                    (* ... *** *)            
*/


#define CONCAT_IMPL(a, b) a##b
#define CONCAT(a, b) CONCAT_IMPL(a, b)
#define FlushCode_IMPL(id)  \
            if (!*((uint16_t*)(A0+offsetof(LIC_status_t,PackCount)))) goto CONCAT(NoPendingCode,id) ; \
            D0x = D0 ; \
            D1x = D1 ; \
            D6x = D6 ; \
CONCAT(SecondPartition,id): \
            D0 =*((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) ; \
            if (!*((uint16_t*)(A0+offsetof(LIC_status_t,SuperPack)))) goto CONCAT(NoSuperPack,id) ; \
            if (D0 <= 8) goto CONCAT(OutPutOnes,id) ; \
            D1 = 0 ; \
            OutNibble ; \
            goto CONCAT(SuperPackOut,id) ; \
CONCAT(NoSuperPack,id): \
            if (D0 >= 16) goto CONCAT(LongRepeatFeld,id) ; \
            for (size_t i_fl=0; i_fl<D0; i_fl++) { \
            Out1 ; } ; \
            goto CONCAT(FlushReady,id) ; \
CONCAT(LongRepeatFeld,id): \
            Out0 ; \
            Out0 ; \
            Out1 ; \
            D6 = *(A0+offsetof(LIC_status_t,Dummy)) ; \
            OutZeichen ; \
CONCAT(SuperPackOut,id): \
            D1 = *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) ; \
            D1 -= 0x09 ; \
            if (D1 >= 0x26) goto CONCAT(LongOut,id) ; \
            if (D1 >= 0x0F) goto CONCAT(DoubleOut,id) ; \
            OutNibble ; \
            goto CONCAT(AusgabeFertig,id) ; \
CONCAT(OutPutOnes,id) : \
            for (size_t i_1out = 1 ; i_1out <= D0 ; i_1out++) { Out1 } ; \
            goto CONCAT(AusgabeFertig,id) ; \
CONCAT(DoubleOut,id): \
            D1 = 0x0E ; \
            OutNibble ; \
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) -= 23 ; \
            *((uint16_t*)(A0+offsetof(LIC_status_t,SuperPack))) = 1 ; \
            goto CONCAT(SecondPartition,id) ; \
CONCAT(LongOut,id): \
            D1 = 0x0F ; \
            OutNibble ; \
            D6 = *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) >> 8 ; \
            OutZeichen ; \
            D6 = *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) & 0xFF ; \
            OutZeichen ; \
CONCAT(AusgabeFertig,id): \
            *((uint16_t*)(A0+offsetof(LIC_status_t,SuperPack))) = 1 ; \
CONCAT(FlushReady,id): \
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = 0 ; \
            D0 = D0x ; \
            D1 = D1x ; \
            D6 = D6x ; \
CONCAT(NoPendingCode,id) : ;
#define FlushCode FlushCode_IMPL(__COUNTER__)           
           
            
        
         
/*
procedure CryptChar         (      Zeichen : Char ;
                                var bufferposition : cardinal ;
                                var buffer : array of word ;
                                    code : codebuffer ;
                                var full : boolean ) ;


begin
  ASSEMBLER
    movem.l A0/A1/A2/A4/D7,−(A7)     ; Retten der Signifikanten Register
    move.l −(A3),−(A7)               ; adresse von full von Daten auf
                                     ; den System−Stack
     move.l −(A3),A0                 ; laden von A0,D2,D3
     move.l A0,D2
     addq.l #8,D2
     addq.l #2,D2
     move.l D2,D3
     add.l #4608,D3
     move.w −(A3),D5                 ; holen der Buffergroesse
     addq.w #1,D5
     ext.l D5
     lsl.l #4,D5
     move.l −(A3),A1                 ; holen der Bufferadresse
     move.l −(A3),A2                 ; holen der Adresse der Position
     move.l A2,−(A7)                 ; Adresse zum zurueckscreiben auf den
                                     ; Systemstack Retten
     clr.L d4                        ; Brauchen wir für 68020
     move.w (A2),D4                  ; holen des Werts
     move.w −(A3),D6                 ; holen des Zeichens von Datenstack

 ;                      Ende des Gepardinterface                           −

     jsr SetUpPosition               ; Setzen von A4−A6,D7
     jsr CalculateZeichen            ; Ermitteln des Wahrscheinlichsten Zeichens
     cmp.b D0,D6                     ; Testen ob das zu uebertragende Zeichen
                                     ; das Wahrscheinlichste ist
   bne CC1
   Tst.W 4(A0)                       ; *** ... Haben wir schon welche
   bne Akkumulate
 NormalOut
   Tst.W 8(A0)
   Bne SuperPack
   Cmp.B D0,D2
   Beq ImposibleToSend

     Move.L D4,D0                    ; Bitpointer Copieren und
     addi.l #31,D0                   ; um 31 Weitersetzen
     cmp.l D5,D0                     ; Testen ob noch ein Bit in den Puffer Passt
     Bcc ImposibleToSend

AusgabeViaLoop
   Move.W #1,4(A0)
   Move.W D2,6(A0)
   bra.W UCCD                        ; Zeichen gesendet

 SuperPack
   Move.L D4,D0                      ; Bitpointer Copieren und
   addi.l #24,D0                     ; um 24 Weitersetzen
   cmp.l D5,D0                       ; Testen ob noch ein Bit in den Puffer Passt
   Bcs AusgabeViaLoop

 ImposibleToSend                     ; ... ***
   jsr Out1                          ; eine 1 ausgeben
   bra UCC                           ; Zeichen gesendet

 Akkumulate                          ; *** ...
   AddQ.W #1,4(A0)
   Bcc UCCD                          ; Zeichen gesendet
   SubQ.W #1,4(A0)
   jsr FlushCode                     ; Hängende Zählung ausgeben
   bra NormalOut                     ; ... ***


 CC1
   jsr FlushCode                     ; Hängende Zählung ausgeben ***
   cmp.b D2,D6                       ; Testen ob das zu uebertragende Zeichen
                                     ; mit dem 2−wharscheinlichsten Übereinstimmt
   bne CC2
   MoveQ #1,D1
 OutTheZeros
   MoveQ #4,D0
   Jsr OutFeld
   bra UCC                           ; Zeichen gesendet CC2
  
  CC2
      cmp.b D3,D6                      ; Testen ob das zu uebertragende Zeichen
                                    ; mit dem 3−wharscheinlichsten Übereinstimmt
     bne CC3
     Tst.W 8(A0)                    ; ***
     Bne CC3                        ; ***

   Clr.L D1
   Bra OutTheZeros
 CC3
   moveq #15,D1                     ; D1 fuer Suchschleife Laden
 CCL4
   cmp.b 2(A6,D1.w),D6              ; Testen ob das zu uebertragende Zeichen
                                    ; mit dem D1−ten Kurzzeichen ueber−
                                    ; einstimmt
     dbeq D1,CCL4
     bne CC4                        ; Zeichen wurde nicht gefunden

     MoveM.W D1/D0,−(A7)
     MoveQ #2,D0
     MoveQ #1,D1
     Jsr OutFeld
     MoveM.W (A7)+,D1/D0
     bcc ECC                        ; wenn Puffer voll, dann Exit

     jsr OutNibble                 ; Ausgabe des Nibles in D1

 UCC
   bcc ECC                          ; wenn Puffer voll, dann Exit
   bra UCCD

 CC4
   MoveQ #3,D0                      ; Das Zeichen muss im Klartext uebermittelt
   MoveQ #1,D1                      ; werden
   Jsr OutFeld
   bcc ECC                          ; wenn Puffer voll, dann Exit
   jsr OutZeichen                   ; Ausgabe des Zeichens im Klartext
   bcc ECC                          ; wenn Puffer voll, dann Exit
   jsr UpdateZeichen                ; Eintragen des Zeichens als Kurzzeichen
 UCCD
   jsr UpdateCasch                  ; Updaten des Caschspeichers Volzug eintragen
 ECC                                ; Ausgang aus der subroutine

 ;                      Endebehandlung fuer Gepard                        −

    move.l (A7)+,A2                 ; zurueckholen der Adresse der Bufferposition
    move.w D4,(A2)                  ; eintragen des Wertes
    move.l (A7)+,A2                 ; zurueckholen der Adresse des Fullflags
    move.w D7,(A2)                  ; eintragen des Wertes
    movem.l (A7)+,A0/A1/A2/A4/D7    ; Widerherstellen der RegisterRoger
  END;
end CryptChar;
*/



static inline void CryptChar ( uint8_t Zeichen, int *BufferPos, uint8_p Buffer, size_t Anzahl_Bytes, LIC_status_cp Status, bool *full ) {
/*
** Zweck dieser Routine ist es, ein Zeichen in einen Puffer
** auszugeben. Das auszugebende Zeichen befindet sich in der
** Variablen <Zeichen>. Der Puffer, in den das Zeichen abgelegt
** werden soll, ist ein Speicherbereich beliebiger Länge,
** jedoch nicht mehr als 4kByte Größe. Die CARDINAL Variable
** <bufferpos> gibt an, bis zu welchem Bit der Puffer
** gefüllt worden ist. Sie muß zu Beginn des Schreibens in
** einen noch leeren Puffer mit 0 besetzt werden.
** Die Variable <code> gibt den Verweis auf die zu benutzende
** Codierung. Mit der logischen Variablen <full> wird mitgeteilt,
** ob das Zeichen noch in dem Puffer untergebracht werden konnte
** oder ob der Puffer abgeschlossen worden ist. 
*/

            if (BufferPos == NULL) return ;
            if (Status == NULL) return ; 
            if (full == NULL) return ;
            if (Buffer == NULL) return ;


            
            uint8_p A0 = NULL;      //Register des 68020 bzw. 68030
            uint8_p A1 = NULL;
            uint8_p A4 = NULL;
            uint8_p A5 = NULL;
            uint8_p A6 = NULL;
            
            uint32_t D0 = 0 ;
            uint32_t D1 = 0 ;
            uint32_t D2 = 0 ;
            uint32_t D3 = 0 ;
            uint32_t D4 = 0 ;
            uint32_t D5 = 0 ;
            uint32_t D6 = 0 ;
            uint32_t D7 = 0 ;
   
            uint8_t ccr = 0 ;
            
            uint32_t D0x = D0 ;                      // Ersatzregister wegen FlushCode weil wir keinen Stack haben 
            uint32_t D1x = D1 ;
            uint32_t D6x = D6 ;

            A0 = (uint8_p)Status ;        
            D5 = Anzahl_Bytes<<3 ;
            D4 = *BufferPos ;
            A1 = Buffer ;
            D6 = Zeichen ;
            
            SetUpPosition ;
            CalculateZeichen ;

            if (D0!=D6) goto CC1 ;
                
            if (*((uint16_t*)(A0+offsetof(LIC_status_t,PackCount)))) goto Akkumulate ;
        NormalOut:

            if (*((uint16_t*)(A0+offsetof(LIC_status_t,SuperPack)))) goto SuperPack ;
            
            if (D2 == D0) goto ImposibleToSend ;
       
            D0 = D4 ;
            D0 += 31 ;
            
            if (D5 <= D0) goto ImposibleToSend ;
                
         AusgabeViaLoop:
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = 1 ;
            *(A0+offsetof(LIC_status_t,Dummy)) = D2 ;
            goto UCCD ;
            
        SuperPack:
            D0=D4 ;
            D0+=24 ;
            if (D0 < D5) goto AusgabeViaLoop;
        
        ImposibleToSend:
            Out1 ;
            goto UCC ;
            
        Akkumulate:
            D0x = *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) ;
            D0x++ ;
            if (D0x <= 0xFFFF) goto UCCDR ;
            D0x-- ;
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = D0x ;
            FlushCode ;
            goto NormalOut ;
        UCCDR:
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = D0x ;
            goto UCCD;
        
        CC1:
            FlushCode;
            if (D6!=D2) goto CC2 ;
            D1=1 ;
        OutTheZeros:
            OutNibble ;
            goto UCC ;

        CC2:
            if (D6!=D3) goto CC3 ;
            if (0<*((uint16_t*)(A0+offsetof(LIC_status_t,SuperPack)))) goto CC3 ;
            D1=0 ;
            goto OutTheZeros ;
            
        CC3:
            for (D1=0;(D1<16)&&(*(A6+D1+1)!=D6);D1++) {} ;
            if (D1>=16) goto CC4 ;
            Out0 ;
            Out1 ;                  // da voller als voll nicht passiert brauchen wir nicht überall abfragen 
            OutNibble ;             // Ausgabe des Nibbles in D1

        UCC:
            if (!(ccr & 1)) goto ECC ;
            goto UCCD ;
    
        CC4:
            Out0 ;
            Out0 ;
            Out1 ;                  // da voller als voll nicht passiert brauchen wir nicht überall abfragen 
            OutZeichen ;
            if (!(ccr & 1)) goto ECC ;
            // UpdateZeichen        hier war UpdateZeichen …… machen wir jetzt separat 
        UCCD:
            UpdateMarkov ;          // hier war UpdateCasche …… machen wir jetzt auch separat wegen wireless Anwendungen;
        ECC:
            *BufferPos = D4 ;
            *full = D7 ;
} 



/*
procedure CloseBuffer       ( var bufferposition : cardinal ;
                               var buffer : array of word ;
                                   code : codebuffer ) ;

begin
  ASSEMBLER
    movem.l A0/A1/A2/A4/D7,−(A7)    ; Retten der Signifikanten Register
    move.l −(A3),A0                 ; laden von A0,D2,D3
    move.l A0,D2
    addq.l #8,D2
    addq.l #2,D2
    move.l D2,D3
    add.l #4608,D3
    move.w −(A3),D5                 ; holen der Buffergroesse
    addq.w #1,D5
    ext.l D5
    lsl.l #4,D5
    move.l −(A3),A1                 ; holen der Bufferadresse
    move.l −(A3),A2                 ; holen der Adresse der Position
    move.l A2,−(A7)                 ; Adresse zum zurueckscreiben auf den
                                    ; Systemstack Retten
     clr.L d4                       ; Brauchen wir für 68020
     move.w (A2),D4                 ; holen des Werts

 ;                      Ende des Gepardinterface                          −

     jsr SetUpPosition              ; Setzen von A4−A6,D7
     jsr CalculateZeichen           ; Ermitteln des Wahrscheinlichsten
                                    ; Zeichen
     jsr FlushCode                  ; Hängende Zählung ausgeben ***
     move.b D0,D6                   ; Abspeichern als Zeichen
                                    ; und Ausgabe im Klartext als Endemarke
   MoveQ #3,D0                      ; Das Zeichen muss im Klartext uebermittelt
   MoveQ #1,D1                      ; werden
   Jsr OutFeld
   bcc ECB                          ; wenn Puffer voll, dann Exit
   jsr OutZeichen                   ; Ausgabe des Zeichens im Klartext
 ECB                                ; Ausgang aus der subroutine

 ;                      Endebehandlung fuer Gepard                        −

    move.l (A7)+,A2                 ; zurueckholen der Adresse der Bufferposition
    move.w D4,(A2)                  ; eintragen des Wertes
    movem.l (A7)+,A0/A1/A2/A4/D7    ; Widerherstellen der Register
  END;
end CloseBuffer;
*/

static inline void CloseBuffer (int *BufferPos, uint8_p Buffer, size_t Anzahl_Bytes, LIC_status_cp Status) {
/*
** Soll ein Puffer nur zum Teil gefüllt werden, um zum Beispiel
** den letzten Puffer eines Textes zu bilden, so ist die Routine
** ’closebuffer’ zu benutzen. Beim Lesen des Puffers wird diese
** Endemarke dann erkannt. Die in <code> gespeicherte Codierung
** wird nicht geändert.
*/
            if (BufferPos == NULL) return ;
            if (Status == NULL) return ; 
            if (Buffer == NULL) return ;

            uint8_p A0 = NULL;      //Register des 68020 bzw. 68030
            uint8_p A1 = NULL;
            uint8_p A4 = NULL;
            uint8_p A5 = NULL;
            uint8_p A6 = NULL;
            
            uint32_t D0 = 0 ;
            uint32_t D1 = 0 ;
            uint32_t D2 = 0 ;
            uint32_t D3 = 0 ;
            uint32_t D4 = 0 ;
            uint32_t D5 = 0 ;
            uint32_t D6 = 0 ;
            uint32_t D7 = 0 ;
     
            uint8_t ccr = 0 ;

            uint32_t D0x = D0 ;                      // Ersatzregister wegen FlushCode weil wir keinen Stack haben 
            uint32_t D1x = D1 ;
            uint32_t D6x = D6 ;
 
            
            A0 = (uint8_p)Status ;        
            D5 = Anzahl_Bytes<<3 ;
            D4 = *BufferPos ;
            A1 = Buffer ;
            // Ende C Prolog


            SetUpPosition ;
            CalculateZeichen ;
            FlushCode ;                
     
            D6=D0 ;
            Out0 ;
            Out0 ;
            Out1 ;
            OutZeichen ;

            // Begin C Epilog 
            *BufferPos = D4 ;
            
            (void) ccr ;
            (void) D7 ;
            (void) A6 ;
}



/*
procedure DeCryptChar       ( var Zeichen : Char ;
                               var bufferposition : cardinal ;
                               var buffer : array of word ;
                                   code : codebuffer ;
                               var empty : boolean ) ;

begin
  ASSEMBLER    movem.l A0/A1/A2/A4/D7,−(A7)   ; Retten der Signifikanten Register
    move.l −(A3),−(A7)             ; adresse von full von Daten auf
                                   ; den System−Stack
    move.l −(A3),A0                ; laden von A0,D2,D3
    move.l A0,D2
    addq.l #8,D2
    addq.l #2,D2
    move.l D2,D3
    add.l #4608,D3
    move.w −(A3),D5                ; holen der Buffergroesse
    addq.w #1,D5
    ext.l D5
    lsl.l #4,D5
    move.l −(A3),A1                ; holen der Bufferadresse
    move.l −(A3),A2                ; holen der Adresse der Position
    move.l A2,−(A7)                ; Adresse zum zurueckscreiben auf den
                                   ; Systemstack Retten
    clr.L d4                       ; Brauchen wir für 68020
    move.w (A2),D4                 ; holen des Werts
    move.l −(A3),−(A7)             ; holen der Adresse des Zeichens und ablegen
                                   ; auf den Systemstack zum Zureuckschreiben

;                        Ende des Gepardinterface                        −

  clr.w D6                         ; Loeschen von D6
  jsr SetUpPosition                ; Setzen von A4−A6,D7
DecodeCount                        ; *** ...
  Move.W 4(A0),D0
  Beq NormalDecode
  SubQ.W #1,D0
  Move.W D0,4(A0)
  Bra DC0

NormalDecode                       ; ... ***
  BFFFO (A1){D4:4},D0              ; Erstes gesetztes Bit Benutzen
  Beq.W Dc4
  Cmp.L D5,D0
  Bcc.W EDC
  Sub.L D4,D0
  Add.L D0,D4
  AddQ.L #1,D4
  Lsl.L #1,D0
  Jmp Label(Pc,D0.L)
Label
  Bra DC0
  Bra DC1
  Bra DC2
  Bra DC3
DC0
  jsr CalculateZeichen             ; Berechnen des Wahrscheinlichsten Zeichens
  move.b D0,D6                     ; Abspeichern in D6
  bra.W UDC
DC1
  jsr InNibble                     ; Einlesen des Nibels
  bcc.W EDC                        ; Kein Bit mehr vorhanden
  move.b 2(A6,D1.w),D6             ; Holen des Selektierten Zeichens
  bra.W UDC
DC2
  jsr INZeichen                    ; Einlesen des vollen Zeichens
  bcc.W EDC                        ; Kein Bit mehr vorhanden
  jsr CalculateZeichen             ; Berechnen des Wahrscheinlichsten Zeichens
  cmp.b D0,D6                      ; Auf Gleichet testen
  beq Roger                        ; EOB Sequenz gelesen
  cmp.b D2,D6                      ; *** ...
  bne NormalCharIn
SuperPackLinkPack
  jsr InNibble
  bcc EDC                          ; Kein Bit mehr vorhanden
  Move.W #True,8(A0)               ; Erkennen des Superpackers
  Cmpi.W #$F,D1
  Bne ShortRepeat
  jsr InZeichen
  bcc EDCA                         ; Kein Bit mehr vorhanden
  Move.B D6,4(A0)                  ; Speichern des RepeatCount
  jsr InZeichen
  bcc EDCA                         ; Kein Bit mehr vorhanden
  Move.B D6,5(A0)                  ; Speichern des RepeatCount
  Bra DecodeCount

ShortRepeat
  AddI.W #9,D1
  Move.W D1,4(A0)                  ; Speichern des RepeatCount
  Bra DecodeCount


NormalCharIn                       ; ... ***
  jsr UpdateZeichen                ; Notieren das sich Kurzkodierung aendert
  bra UDC
DC3
  jsr CalculateZeichen             ; Berechnen des 2−Wahrscheinlichsten Zeichens
  move.b D2,D6                     ; Abspeichern in D6
  bra UDC
DC4
  Move.L D0,D4
  Cmp.L D5,D4                      ; Hat zu weit gelesen
  BHI EDC
  Tst.W 8(A0)                      ; *** ...
  Bne SuperPackLinkPack            ; ... ***
  jsr CalculateZeichen             ; Berechnen des 3−Wahrscheinlichsten Zeichens
  move.b D3,D6                     ; Abspeichern in D6
UDC
  jsr UpdateCasch                  ; Updaten des Caschspeichers
  bra Roger
EDCA
  Clr.W 4(A0)                      ; Zähler wieder auf Null
EDC                                ; Ausgang aus der subroutine
  Move.L D5,D4                     ; Skip to eob
Roger

;                        Endebehandlung fuer Gepard                      −   
    move.l (A7)+,A2                ; zurueckholen der Adresse der Zeichenvariable
    move.w D6,(A2)                 ; eintragen des Wertes
    move.l (A7)+,A2                ; zurueckholen der Adresse der Bufferposition
    move.w D4,(A2)                 ; eintragen des Wertes
    move.l (A7)+,A2                ; zurueckholen der Adresse des Fullflags
    move.w D7,(A2)                 ; eintragen des Wertes
    movem.l (A7)+,A0/A1/A2/A4/D7   ; Widerherstellen der Register
  END;
end DeCryptChar;
*/


static inline void DeCryptChar (uint8_p Zeichen, int *BufferPos, uint8_cp Buffer, size_t Anzahl_Bytes, LIC_status_cp Status, bool *leer ) {
/*
** Zweck dieser Routine ist es, ein Zeichen aus einem Puffer
** auszulesen. In <buffer> wird der Routine der Puffer übergeben,
** wobei es für die Funktion essentiell ist, daß der Puffer
** in der gleichen Länge übergeben wird, wie er beim Schreiben
** ’cryptchar’ übergeben wurde. <Bufferpos> gibt an, wie viele
** Bits aus dem Puffer ausgewertet wurden. Bei Beginn eines neuen
** Puffers ist diese Variable mit 0 zu besetzen. Die Variable <code>
** enthält die augenblickliche Codierung, die natürlich mit
** der bei der Codierung benutzten übereinstimmen muß.
** Ist noch ein Zeichen im Puffer vorhanden, so wird es in
** der Variablen <Zeichen> zurückgegeben. In der Variablen
** <empty> wird in diesem Fall FALSE zurückgegeben, Ist kein Zeichen 
** mehr im Puffer oder wird eine von ’closebuffer’ geschriebene 
** Endemarke erkannt, so ist <empty> TRUE. Die Variable <Zeichen> 
** ist undefiniert.
*/
            if (BufferPos == NULL) return ;
            if (Status == NULL) return ; 
            if (Buffer == NULL) return ;
            if (Zeichen == NULL) return ;
            if (leer == NULL) return ;

            uint8_p A0 = NULL;      //Register des 68020 bzw. 68030
            uint8_cp A1 = NULL;
            uint8_p A4 = NULL;
            uint8_p A5 = NULL;
            uint8_p A6 = NULL;
            
            uint32_t D0 = 0 ;
            uint32_t D1 = 0 ;
            uint32_t D2 = 0 ;
            uint32_t D3 = 0 ;
            uint32_t D4 = 0 ;
            uint32_t D5 = 0 ;
            uint32_t D6 = 0 ;
            uint32_t D7 = 0 ;
   
            uint8_t ccr = 0 ;
            
            
            uint32_t D6H ;
            
            
            
            A0 = (uint8_p)Status ;        
            D5 = Anzahl_Bytes<<3 ;
            D4 = *BufferPos ;
            A1 = Buffer ;
            // Ende C Prolog


            D6 = 0 ;
            SetUpPosition ;
            
    DecodeCount:
            D0 = *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) ;
            if (!D0) goto NormalDecode ;
            
            D0-- ;
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = D0 ;
            goto DC0 ;
            
    NormalDecode:
            InBit ; 
            if (!(ccr & 1)) goto NoData ;
            if (ccr & 0x10) goto DC0 ;
            InBit ; 
            if (!(ccr & 1)) goto NoData ;
            if (ccr & 0x10) goto DC1 ;
            InBit ; 
            if (!(ccr & 1)) goto NoData ;
            if (ccr & 0x10) goto DC2 ;
            InBit ; 
            if (!(ccr & 1)) goto NoData ;
            if (ccr & 0x10) goto DC3 ;
            goto DC4 ;
    
    DC0:    CalculateZeichen ;
            D6 = D0 ;
            goto UDC ;
            
    DC1:    InNibble ;
            if (!(ccr & 1)) goto NoData ;
            D6 = *(A6+D1+1) ;
            goto UDC ;
            
    DC2:    INZeichen ;
            if (!(ccr & 1)) goto NoData ;
            CalculateZeichen ;
            if (D6==D0) goto Rodger ;
            if (D6!=D2) goto NormalCharIn ;

  SuperPackLinkPack:
            InNibble ;
            if (!(ccr & 1)) goto NoData ;
            *((uint16_t*)(A0+offsetof(LIC_status_t,SuperPack))) = 1 ;
            if (D1!=15) goto ShortRepeat ;
            
            INZeichen ;
            if (!(ccr & 1)) goto NoData ;
            D6H = D6 ;
            INZeichen ;
            if (!(ccr & 1)) goto NoData ;
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = D6H<<8 | D6 ;
            goto DecodeCount ;
    
    ShortRepeat:
            D1+=9 ;
            *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = D1 ;
            goto DecodeCount ;
            
    NormalCharIn: 
            // Hier war mal UpdateZeichen …… das machen wir wegen Wireless Apps jetzt extra
            goto UDC ;
            
    DC3:    CalculateZeichen ;
            D6=D2 ;
            goto UDC ;
            
    DC4:    
            if (0<*((uint16_t*)(A0+offsetof(LIC_status_t,SuperPack)))) goto SuperPackLinkPack ;     
            CalculateZeichen ;
            D6=D3 ;

    UDC:    UpdateMarkov ;   // hier war UpdateCache …… machen wir jetzt auch separat wegen wireless Anwendungen;
            goto Rodger ;
            
    NoData: *((uint16_t*)(A0+offsetof(LIC_status_t,PackCount))) = 0 ;
            D4=D5 ;
    
    // Begin C Epilog 
    Rodger: *Zeichen = D6 ;
            *BufferPos = D4 ;
            *leer = D7 ;
}


// Die nächten 2 Routinen arbeiten NUR TRANSIEND um den Status wieder an den Anfang eines 
// Buffer zurückzusetzen 
static inline uint32_t SaveMarkovBuffer (LIC_status_p Status) {
    if (Status == NULL) return 0 ;
    return Status->csave ;
}

static inline void SetMarkovBuffer (LIC_status_p Status, uint32_t Value) {
    if (Status == NULL) return ;
    Status->csave = Value ;
}

static inline uint16_t SaveVersion (LIC_status_p Status) {
    if (Status == NULL) return 0 ;
    return Status->SuperPack;
}

static inline void SetVersion (LIC_status_p Status, uint16_t Value) {
    if (Status == NULL) return ;
    Status->SuperPack = Value ;
}

static inline void ReCodeChar (uint8_cp Zeichen, int Anzahl, LIC_status_p Status) {
/*
** Verglichen mit dem Original aus dem OS/Sceince Betriebsystem des Gepard Computer System wurde diese Funktion aus den 
** Routinen CryptChar und DeCryptChar herausgenommen, um Anwendungen mit Funkprotokollen zu erleichtern. Wenn eine Übertragung 
** nicht funktioniert kann das Anpassen der Codierung unterbleiben und eine andere, wichtigere Nachricht damit vorgezogen 
** werden. Außerdem kann so das Aufblähen im ungünstigsten Fall von 11/8 auf 1 Bit reduziert werden 
*/
            if (Status == NULL) return ;
            if (Zeichen == NULL) return ;
            if (Anzahl <= 0) return ;

            uint8_p A0 = NULL;      //Register des 68020 bzw. 68030
            uint8_p A4 = NULL;
            uint8_p A5 = NULL;
            uint8_p A6 = NULL;
            
            uint32_t D0 = 0 ;
            uint32_t D1 = 0 ;
            uint32_t D2 = 0 ;
            uint32_t D3 = 0 ;
            uint32_t D6 = 0 ;
            uint32_t D7 = 0 ;
    
 
            A0 = (uint8_p)Status ; 
            
            while (D6=*Zeichen++,--Anzahl>=0) {
                
            SetUpPosition ;
            CalculateZeichen ;

            if (D0==D6) goto UCCD ;
                
            if (D6==D2) goto UCCD ;
 
            if (D6==D3) goto UCCD ;
                 
            for (D1=0;(D1<16)&&(*(A6+D1+1)!=D6);D1++) {} ;
            if (D1<16) goto UCCD ;
    
            UpdateZeichen ;          // nur wenn ein Zeichen mit 11 Bit codiert werden muss nibble code anpassen ……
 
        UCCD:
            UpdateCache ;  
            (void) D7 ;
 
            } ; // Alle Zeichen durchklappern 
}


#ifdef Need_OOS_Emulation
// Nachstellung des Originaldesigns
static inline void OSS_CryptChar ( uint8_t Zeichen, int *BufferPos, uint8_p Buffer, size_t Anzahl_Bytes, LIC_status_p Status, bool *full ) {
    if (Status == NULL) return ;
    uint16_t Version = SaveVersion (Status) ;
    uint32_t Value = SaveMarkovBuffer (Status) ;
    CryptChar ( Zeichen, BufferPos, Buffer, Anzahl_Bytes, Status, full ) ;
    SetVersion (Status, Version) ;
    SetMarkovBuffer (Status,Value) ;
    if (!*full) ReCodeChar (&Zeichen, 1, Status) ;
}
static inline void OSS_DeCryptChar (uint8_p Zeichen, int *BufferPos, uint8_p Buffer, size_t Anzahl_Bytes, LIC_status_p Status, bool *leer ) {
    if (Status == NULL) return ;
    uint16_t Version = SaveVersion (Status) ;
    uint32_t Value = SaveMarkovBuffer (Status) ;
    DeCryptChar ( Zeichen, BufferPos, Buffer, Anzahl_Bytes, Status, leer ) ;
    SetVersion (Status, Version) ;
    SetMarkovBuffer (Status,Value) ;
    if (!*leer) ReCodeChar (Zeichen, 1, Status) ;
}
#endif
