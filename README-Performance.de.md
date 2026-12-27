# AiOC (`libAiOC.so.0`) — Dual-WAN Live-Performance-Messung im Produktivbetrieb

## Testumgebung & Lastszenario

Diese Messung stammt aus einer realen Dual-WAN-Produktiv-Session über zwei parallele Uplink-Leitungen (**Line A: 5G Mobilfunk** und **Line B: Starlink 150 MBit**) mit aktivem Dual-Stack-Dynamic-Routing (**OSPF, OSPF6, PIM, PIM6**) über zwei **`openvpn-pihc++`**-Instanzen (dynamisch gelinkt gegen `libAiOC.so.0`).

### Aktiver Traffic-Mix während der Messung
* **Live-HD-TV:** Zattoo-Stream über TCP
* **4K-Video-Streaming:** YouTube-4K-Wiedergabe auf dem Laptop
* **Audio-/Video-Streaming:** YouTube-Musikvideos auf dem Ghettoblaster
* **Sprachassistenten:** 8× Amazon Alexa im Dauerbetrieb
* **IoT / Smart Home:** ~200 Tuya-SmartHome-Geräte (Status-Telemetrie, Keep-Alives, MQTT/HTTP)
* **Mobile Endgeräte:** 2 Smartphones im Standby/Hintergrundbetrieb
* **Routing- & Multicast-Control-Plane:** Laufendes OSPF, OSPFv3, PIM-SM und PIMv6 über beide Tunnel

---

## Gesamtbilanz über beide Leitungen (9.635.409 Pakete)

| Leitung & Richtung | Unkomprimiert (Original) | Über Tunnel (`wire`) | Netto eingespart | Ersparnis (%) |
| :--- | ---: | ---: | ---: | ---: |
| **Line A (5G) — Uplink (TX)** | 3.474.420 B (3,31 MiB) | 1.074.941 B (1,03 MiB) | **2.399.479 B (2,29 MiB)** | **-69,06 %** |
| **Line A (5G) — Downlink (RX)** | 4.436.563.366 B (4,13 GiB) | 4.271.042.690 B (3,98 GiB) | **165.520.676 B (157,85 MiB)** | **-3,73 %** |
| **Line B (Starlink) — Uplink (TX)** | 245.771.201 B (234,39 MiB) | 117.788.849 B (112,33 MiB) | **127.982.352 B (122,05 MiB)** | **-52,07 %** |
| **Line B (Starlink) — Downlink (RX)** | 4.738.083.727 B (4,41 GiB) | 4.523.348.870 B (4,21 GiB) | **214.734.857 B (204,79 MiB)** | **-4,53 %** |
| **Summe Uplink (TX gesamt)** | **249.245.621 B (237,70 MiB)** | **118.863.790 B (113,36 MiB)** | **130.381.831 B (124,34 MiB)** | **-52,31 %** |
| **Summe Downlink (RX gesamt)** | **9.174.647.093 B (8,54 GiB)** | **8.794.391.560 B (8,19 GiB)** | **380.255.533 B (362,64 MiB)** | **-4,14 %** |
| **Gesamt (Dual-WAN TX + RX)** | **9.423.892.714 B (8,78 GiB)** | **8.913.255.350 B (8,30 GiB)** | **510.637.364 B (486,98 MiB)** | **-5,42 %** |

---

## Aufschlüsselung nach Pipeline-Stufe (`PIhC` → `UTFC` → `LIC` + `0x7F`-Bypass)

### Gesamtbeitrag der einzelnen Stufen über beide Leitungen
* **Stufe 1 — PIhC (Header-Kompression):** **507.773.616 Bytes (484,25 MiB)** reine Protokoll-Header eingespart über 9.635.409 Pakete (**52,70 Bytes/Paket** im Schnitt).
* **Stufe 2 — UTFC (Unicode-Normalisierung):** **27.996 Bytes (27,34 KiB)** eingespart auf 457 erkannten UTF-Paketen (**61,26 Bytes/Paket**).
* **Stufe 3 — LIC (Adaptive Markov-Kompression):** **11.430.091 Bytes (10,90 MiB)** eingespart auf 17.771 komprimierbaren Payloads (**643,19 Bytes/Paket**).
* **Entropie- & Kleinstpaket-Bypass (`0x7F`):** **8.575.791 Pakete** (89,00 %) wurden vom Chi-Quadrat-Vorfilter bzw. `< 256 B`-Schutz sofort erkannt und ohne CPU-Last durchgereicht.

---

### Detaildaten: Line A — 5G Mobilfunk (3.588.669 Pakete)

#### Rohdaten (`OpenVPN STATISTICS`)
```text
pre-compress bytes,3474420
post-compress bytes,1074941
pre-decompress bytes,4271042690
post-decompress bytes,4436563366
AIOC TX PIhC saved bytes,2407669
AIOC TX UTFC saved bytes,0
AIOC TX LIC saved bytes,9104
AIOC TX PIhC packets,35248
AIOC TX UTFC packets,1
AIOC TX LIC packets,28
AIOC TX bypassed packets,17260
AIOC RX PIhC saved bytes,160020806
AIOC RX UTFC saved bytes,564
AIOC RX LIC saved bytes,9001044
AIOC RX PIhC packets,3553421
AIOC RX UTFC packets,47
AIOC RX LIC packets,13166
AIOC RX bypassed packets,3488586
```

* **Uplink (TX — 35.248 Pakete):** PIhC spart **2.407.669 Bytes** (68,31 Bytes/Paket), LIC spart **9.104 Bytes** auf 28 Paketen; 17.260 Pakete im `0x7F`-Bypass. Gesamtersparnis im 5G-Uplink: **-69,06 %**.
* **Downlink (RX — 3.553.421 Pakete):** PIhC spart **160.020.806 Bytes** (152,61 MiB), UTFC spart **564 Bytes** (47 Pakete), LIC spart **9.001.044 Bytes** (8,58 MiB) auf 13.166 Paketen (**683,66 Bytes/Paket**); 3.488.586 Video-/TLS-Pakete im `0x7F`-Bypass.

---

### Detaildaten: Line B — Starlink 150 MBit (6.046.740 Pakete)

#### Rohdaten (`OpenVPN STATISTICS`)
```text
pre-compress bytes,245771201
post-compress bytes,117788849
pre-decompress bytes,4523348870
post-decompress bytes,4738083727
AIOC TX PIhC saved bytes,127130191
AIOC TX UTFC saved bytes,26315
AIOC TX LIC saved bytes,2206731
AIOC TX PIhC packets,2335354
AIOC TX UTFC packets,401
AIOC TX LIC packets,4041
AIOC TX bypassed packets,1376052
AIOC RX PIhC saved bytes,218214950
AIOC RX UTFC saved bytes,1117
AIOC RX LIC saved bytes,213212
AIOC RX PIhC packets,3711386
AIOC RX UTFC packets,8
AIOC RX LIC packets,536
AIOC RX bypassed packets,3693893
```

* **Uplink (TX — 2.335.354 Pakete):** PIhC spart **127.130.191 Bytes** (121,24 MiB), UTFC spart **26.315 Bytes** (401 Pakete), LIC spart **2.206.731 Bytes** (2,10 MiB) auf 4.041 Paketen; 1.376.052 Pakete im `0x7F`-Bypass. Gesamtersparnis im Starlink-Uplink: **-52,07 %**.
* **Downlink (RX — 3.711.386 Pakete):** PIhC spart **218.214.950 Bytes** (208,11 MiB), UTFC spart **1.117 Bytes** (8 Pakete), LIC spart **213.212 Bytes** (536 Pakete); 3.693.893 Video-/TLS-Pakete im `0x7F`-Bypass.

---

## Fazit für Dual-WAN-, Mobilfunk- & Satelliten-Netze

1. **Über 52 % Gesamtersparnis im Uplink (-69,06 % auf 5G, -52,07 % auf Starlink):** Auf asymmetrischen Mobilfunk- und Satelliten-Uplinks halbiert `libAiOC` das Sendevolumen trotz ~200 IoT-Geräten, laufenden `OSPF`/`PIM`-Routing-Protokollen und TCP-ACKs für 4K-/HD-Streams.
2. **Fast ein halbes Gigabyte (486,98 MiB) weniger Wire-Traffic:** Trotz ~90 % verschlüsselter 4K-/HD-Video- und TLS-Ströme eliminiert `libAiOC` **484,25 MiB** an Protokoll-Headern und **10,90 MiB** an komprimierbaren Payloads.
3. **Nahezu null CPU-Overhead bei 4K/HD-Streams:** 89,00 % aller Pakete werden vom Chi-Quadrat-Vorfilter im Nanosekundenbereich als hoch-entropisch erkannt und über den `0x7F`-Fast-Path durchgeleitet.
