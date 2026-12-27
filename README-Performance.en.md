# AiOC (`libAiOC.so.0`) — Dual-WAN Live Production Performance Benchmarks

## Test Environment & Workload Scenario

This benchmark captures a real-world dual-WAN production session across two concurrent uplinks (**Line A: 5G Cellular** and **Line B: Starlink 150 Mbit/s**) running full dual-stack dynamic routing (**OSPF, OSPF6, PIM, PIM6**) over two **`openvpn-pihc++`** instances dynamically linked against `libAiOC.so.0`.

### Active Concurrent Network Workload
* **Live HD Television:** Zattoo HD stream over TCP
* **4K Video Streaming:** YouTube 4K playback on a laptop
* **Audio/Video Streaming:** YouTube music videos on a boombox
* **Voice Assistants:** 8× Amazon Alexa devices active
* **IoT / Smart Home:** ~200 Tuya SmartHome devices (telemetry, keep-alives, MQTT/HTTP)
* **Mobile Devices:** 2 smartphones in idle/background sync
* **Routing & Multicast Control Plane:** Active OSPF, OSPFv3, PIM-SM, and PIMv6 across both tunnels

---

## Combined Dual-WAN Traffic Summary (9,635,409 Packets)

| Link & Direction | Uncompressed (Original) | Over Tunnel (`wire`) | Net Saved | Reduction (%) |
| :--- | ---: | ---: | ---: | ---: |
| **Line A (5G) — Uplink (TX)** | 3,474,420 B (3.31 MiB) | 1,074,941 B (1.03 MiB) | **2,399,479 B (2.29 MiB)** | **-69.06%** |
| **Line A (5G) — Downlink (RX)** | 4,436,563,366 B (4.13 GiB) | 4,271,042,690 B (3.98 GiB) | **165,520,676 B (157.85 MiB)** | **-3.73%** |
| **Line B (Starlink) — Uplink (TX)** | 245,771,201 B (234.39 MiB) | 117,788,849 B (112.33 MiB) | **127,982,352 B (122.05 MiB)** | **-52.07%** |
| **Line B (Starlink) — Downlink (RX)** | 4,738,083,727 B (4.41 GiB) | 4,523,348,870 B (4.21 GiB) | **214,734,857 B (204.79 MiB)** | **-4.53%** |
| **Total Uplink (TX Combined)** | **249,245,621 B (237.70 MiB)** | **118,863,790 B (113.36 MiB)** | **130,381,831 B (124.34 MiB)** | **-52.31%** |
| **Total Downlink (RX Combined)** | **9,174,647,093 B (8.54 GiB)** | **8,794,391,560 B (8.19 GiB)** | **380,255,533 B (362.64 MiB)** | **-4.14%** |
| **Grand Total (Dual-WAN TX + RX)** | **9,423,892,714 B (8.78 GiB)** | **8,913,255,350 B (8.30 GiB)** | **510,637,364 B (486.98 MiB)** | **-5.42%** |

---

## Per-Stage Breakdown (`PIhC` → `UTFC` → `LIC` + `0x7F` Bypass)

### Total Savings by Pipeline Stage Across Both Links
* **Stage 1 — PIhC (Header Compression):** Saved **507,773,616 bytes (484.25 MiB)** of protocol headers across 9,635,409 packets (**52.70 bytes/packet** average).
* **Stage 2 — UTFC (Unicode Normalization):** Saved **27,996 bytes (27.34 KiB)** across 457 matched UTF packets (**61.26 bytes/packet**).
* **Stage 3 — LIC (Adaptive Markov Coding):** Saved **11,430,091 bytes (10.90 MiB)** across 17,771 compressible payloads (**643.19 bytes/packet**).
* **Entropy & Small-Packet Bypass (`0x7F`):** **8,575,791 packets** (89.00%) were routed through the 1-byte `0x7F` fast-path with near-zero CPU overhead.

---

### Detailed Metrics: Line A — 5G Cellular (3,588,669 Packets)

#### Raw `OpenVPN STATISTICS`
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

* **Uplink (TX — 35,248 packets):** PIhC saved **2,407,669 bytes** (68.31 bytes/packet), LIC saved **9,104 bytes** across 28 packets; 17,260 packets took the `0x7F` bypass. Net 5G uplink reduction: **-69.06%**.
* **Downlink (RX — 3,553,421 packets):** PIhC saved **160,020,806 bytes** (152.61 MiB), UTFC saved **564 bytes** (47 packets), LIC saved **9,001,044 bytes** (8.58 MiB) across 13,166 packets (**683.66 bytes/packet**); 3,488,586 video/TLS packets took the `0x7F` bypass.

---

### Detailed Metrics: Line B — Starlink 150 Mbit/s (6,046,740 Packets)

#### Raw `OpenVPN STATISTICS`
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

* **Uplink (TX — 2,335,354 packets):** PIhC saved **127,130,191 bytes** (121.24 MiB), UTFC saved **26,315 bytes** (401 packets), LIC saved **2,206,731 bytes** (2.10 MiB) across 4,041 packets; 1,376,052 packets took the `0x7F` bypass. Net Starlink uplink reduction: **-52.07%**.
* **Downlink (RX — 3,711,386 packets):** PIhC saved **218,214,950 bytes** (208.11 MiB), UTFC saved **1,117 bytes** (8 packets), LIC saved **213,212 bytes** (536 packets); 3,693,893 video/TLS packets took the `0x7F` bypass.

---

## Key Takeaways for Dual-WAN, Cellular & Satellite Links

1. **52.31% Combined Uplink Reduction (-69.06% on 5G, -52.07% on Starlink):** On asymmetric cellular and LEO satellite links, `libAiOC` cuts outbound traffic in half despite ~200 IoT devices, active `OSPF`/`PIM` routing control traffic, and continuous TCP ACKs for 4K/HD video streams.
2. **Nearly Half a Gigabyte (486.98 MiB) Saved on the Wire:** Even with ~90% encrypted 4K/HD video and TLS streams, `libAiOC` strips **484.25 MiB** of redundant protocol headers and **10.90 MiB** of compressible payloads.
3. **Near-Zero CPU Overhead on 4K/HD Video:** 89.00% of all frames are classified as high-entropy in nanoseconds by the Chi-Square pre-filter and routed via the `0x7F` fast-path.
