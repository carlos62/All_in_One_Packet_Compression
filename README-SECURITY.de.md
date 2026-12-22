# Sicherheitsarchitektur & Seitenkanal-Analyse (`AiOC`)

**Warum Längen-Seitenkanalangriffe (*Packet-Length Side Channels*) auf eine nachgeschaltete Verschlüsselung bei `AiOC` massiv erschwert werden**

---

## 1. Das Grundproblem: Warum Kompression vor Verschlüsselung oft gefährlich ist

Kryptografische Verfahren (wie AES-GCM, ChaCha20-Poly1305 oder WireGuard) schützen zwar den **Inhalt** eines Pakets, verbergen aber nicht dessen **exakte Byte-Länge** und den **Sendezeitpunkt**. Wird vor der Verschlüsselung ein klassischer Kompressor (wie DEFLATE, LZ77, GZIP oder Brotli) eingesetzt, entstehen drei bekannte Seitenkanal-Risiken:

1. **Intra-Packet Compression Oracles (CRIME / BREACH):**
   Kann ein Angreifer eigenen Klartext in dasselbe Paket einschleusen, in dem auch ein Geheimnis (z. B. ein Session-Token oder Passwort) steckt, passt ein LZ77-Kompressor sein Wörterbuch *noch innerhalb desselben Pakets* dynamisch an. Stimmt der geratene Text mit dem Geheimnis überein, schrumpft die Paketlänge sofort um wenige Bytes – der Angreifer kann das Geheimnis Byte für Byte aus der Paketlänge ablesen.
2. **VoIP- & Echtzeit-Codec-Fingerprinting (Phonem-Rekonstruktion):**
   Komprimierte Sprachpakete (z. B. VBR-Opus/Speex) sind klein (< 256 Bytes) und schwanken in ihrer Länge direkt mit der akustischen Entropie der gesprochenen Laute. Ein passiver Lauscher kann allein aus der Längenfolge gesprochener Pakete Wörter und Sätze rekonstruieren.
3. **Statistische Traffic-Analyse & Paritäts-Leaks:**
   Kurze Steuerbefehle, Statusmeldungen oder HTTP-Antworten lassen sich oft anhand ihrer exakten Byte-Länge oder ihrer ungeraden/geraden Längenparität unterscheiden.

---

## 2. Die 6 Hürden für einen Angreifer bei `AiOC` (`PIhC → UTFC → LIC`)

Ein Angreifer, der den verschlüsselten Funk- oder Tunnelstrom mitschneidet und über die Paketlängen Rückschlüsse auf den Klartext ziehen will, stößt bei `AiOC` auf sechs gestaffelte Verteidigungslinien:


![AiOC Security Pipeline](Pipeline.de.svg)


### Hürde 1: Keine Intra-Packet-Adaption (Schutz gegen CRIME / BREACH)
* **Mechanismus:** Sowohl `PIhC_sys_Compress` als auch `LIC_Compress` arbeiten während der Verarbeitung eines Pakets auf einem **eingefrorenen Zustand** (`SaveVersion` / `SaveMarkovBuffer`). Die Aktualisierung der Markov- und Cache-Tabellen (`AiOC_StatusUpdate` / `ReCodeChar`) erfolgt erst **nach** dem Versand und nach Empfang der Bestätigung (ACK) für die *nachfolgenden* Pakete.
* **Problem für den Angreifer:** Injiziert ein Angreifer einen Rateversuch zusammen mit einem Geheimnis in ein Paket, findet innerhalb dieses Pakets **keinerlei Wörterbuch-Aufbau** statt. Ein Treffer führt zu keiner dynamischen Längenänderung innerhalb desselben Pakets – das klassische CRIME/BREACH-Orakel funktioniert nicht.

### Hürde 2: Strikter Schutz kleiner Pakete (`< 256 Bytes` Bypass gegen VoIP-Leaks)
* **Mechanismus:** Der Vorfilter `LIC_fast_can_be_compressed_Test` gibt für alle Payloads unter **256 Bytes** grundsätzlich `false` zurück. Solche Pakete werden ohne Payload-Kompression über den `0x7F`-Bypass geleitet.
* **Problem für den Angreifer:** Kleine Echtzeit-Frames – insbesondere **VoIP-Sprachpakete**, Tastenanschläge oder kurze Kommandos – durchlaufen keinerlei inhaltsabhängige Längenveränderung durch UTFC oder LIC. Eine Rekonstruktion von Sprachlauten über komprimierte Paketlängen ist ausgeschlossen.

### Hürde 3: Mehrstufige Entropie-Überlagerung (`PIhC` + `UTFC` + `LIC`)
* **Mechanismus:** Bevor LIC überhaupt greift, verändern zwei vorgeschaltete Stufen die Byte-Struktur:
  * **PIhC** ersetzt variable L2/L3/L4-Header durch kompakte, zustandsabhängige Konsens-Deltas.
  * **UTFC** wandelt mehrbytige UTF-8- und UTF-16-Sequenzen (z. B. Umlaute, Kyrillisch, Emoji, Sonderzeichen) in Codepage-umgeschaltete 1-Byte-Folgen um und trennt nicht-komprimierbare Präfix-/Suffix-Blöcke ab.
* **Problem für den Angreifer:** Die resultierende Paketlänge hängt nicht linear von einem einzelnen Klartextfeld ab, sondern ist eine nicht-triviale Überlagerung aus Header-Historie (`PIhC`), Unicode-Seitenwechseln (`UTFC`) und dem 102-KB-Markov-Zustand (`LIC`).

### Hürde 4: Langzeit-Zustandsabhängigkeit über den gesamten Verbindungsverlauf
* **Mechanismus:** Das 102-KB-Modell von LIC (`48.894` 2./3.-Ordnungs-Kontexte + `256 × 17` Kurzzeichen-Ringpuffer) sowie die 64-Zeilen-Historie von PIhC hängen vom **gesamten bisherigen Datenstrom** seit Verbindungsaufbau ab.
* **Problem für den Angreifer:** Selbst wenn ein Angreifer ein identisches Klartext-Paket zweimal zu unterschiedlichen Zeitpunkten über die Leitung schickt, erzeugt `AiOC` zwei völlig unterschiedliche komprimierte Längen, weil sich das Markov-Modell dazwischen weiterentwickelt hat. Eine Offline-Wörterbuchattacke („Welcher Klartext ergibt exakt 417 Bytes?“) ist ohne Kenntnis des gesamten bisherigen Verbindungsverlaufs unmöglich.

### Hürde 5: Stochastisches Anti-Leak-Padding (`Xoshiro128++`)
* **Mechanismus:** Am Ende jedes LIC-komprimierten Pakets (hinter der In-Band-Endemarke `EOB`) hängt `LIC_Compress` – sofern Platz unterhalb der Originalpaketgröße vorhanden ist – pseudo-zufälliges Rauschen an:
  1. **Paritäts-Ausgleich:** Bei ungerader Byte-Länge wird 1 Zufallsbyte angehängt (beseitigt Odd/Even-Längen-Fingerprints).
  2. **Zufalls-Jitter:** Mit 50 % Wahrscheinlichkeit (`prng_next() & 1`) wird ein weiteres Zufallsbyte angehängt.
* **Problem für den Angreifer:** Die beobachtete Paketlänge unterliegt einem stochastischen Jitter von bis zu **+2 Bytes**, der kryptografisch nicht vom Nutzdatenstrom trennbar ist. Fein aufgelöste Längen-Signaturen (z. B. 1-Byte-Unterschiede bei Statuscodes oder Boolean-Antworten) verschwimmen im Rauschen.

### Hürde 6: Automatischer Unkomprimierbarkeits-Fallback
* **Mechanismus:** Erreicht die Kompression keine echte Verkleinerung gegenüber dem Originalpaket (oder schlägt der Chi-Quadrat-Test an), verwirft `AiOC` den komprimierten Bitstrom vollständig und überträgt das Paket unkomprimiert (`0x7F`-Bypass bzw. Mode-Bit `0`).
* **Problem für den Angreifer:** Hoch-entropische oder bereits komprimierte Daten blähen das Paket nicht auf und verraten keine internen Strukturmerkmale.

---

## 3. Grenzen & Empfehlungen für den Einsatz

Trotz dieser Schutzmechanismen ersetzt Kompression keine Kryptografie:

* **Immer *Compress-then-Encrypt* mit Authentifizierung:** `AiOC` muss stets **vor** einer authentifizierten Verschlüsselung (AEAD wie `ChaCha20-Poly1305` oder `AES-256-GCM`) angewendet werden.
* **Grobe Verkehrsfluss-Analyse (Traffic Volume):** Große Datei-Downloads unterscheiden sich in ihrer Paketanzahl und Gesamt-Bandbreite weiterhin von kurzen Textnachrichten. Wo auch grobe Verkehrsprofile verborgen bleiben müssen, sollte auf der Transportschicht zusätzlich konstantes Dummy-Traffic-Pacing eingesetzt werden.
* **Keine kontrollierte Angreifer-Injektion über viele Pakete hinweg:** Obwohl Intra-Packet-Angriffe (CRIME/BREACH) durch die verzögerte Zustandsaktualisierung verhindert werden, sollte eine Anwendung einem nicht vertrauenswürdigen Dritten nicht erlauben, automatisiert tausende adaptiv gewählte Klartexte in denselben langlebigen `AiOC`-Kontext einzuspeisen.
