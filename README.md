# AiOC — All-in-One Packet Compression

**Three-Stage Real-Time Network Packet Compression (`PIhC → UTFC → LIC`) for Wireless Links, VPN Tunnels & Embedded Systems**

[![License: GPL v2](https://shields.io)](https://gnu.org)
[![Language: C11](https://shields.io)](https://cppreference.com)
[![Platform: Linux | ESP32 | Embedded](https://shields.io)]()

---

## Overview

**AiOC (All-in-One Packet Compression)** unifies three specialized, zero-allocation C11 compression engines into a single shared library (`libAiOC.so`) designed for **packet-switched networks, VPN tunnels, and narrowband wireless links** (such as LoRa / LoRaLAN):

1. **PIhC (Protocol-Independent Header Compression):** Eliminates ~75% of Ethernet, IPv4/IPv6, and TCP/UDP header overhead using a 64-entry stateful flow consensus table—without requiring protocol-specific header parsers.
2. **UTFC (UTF Pre-Compression & Normalization):** Detects and normalizes UTF-8, UTF-16BE, and UTF-16LE character streams into dense single-byte representations while preserving non-UTF prefix/suffix framing.
3. **LIC (Language Interdependent Compression):** Applies real-time 2nd/3rd-order adaptive Markov compression with recursive SuperPack run-length encoding (derived from Gepard OS/Science *TransferRapid*) and randomized anti-leak PRNG tail padding.

### Key Architectural Highlights

* **Packet-Loss Resilient (ACK-Decoupled Adaptation):** State updates (`AiOC_StatusUpdate`) on the sender are decoupled from `AiOC_Compress` and executed only upon acknowledgment, keeping encoder and decoder synchronized even over lossy radio links.
* **Fast Entropy Bypass (`0x7F` Fast-Path):** A Chi-Square entropy pre-filter detects encrypted (`TLS`, `QUIC`, `SSH`, `WireGuard`) or pre-compressed payloads before invoking UTFC/LIC, routing them through a 1-byte `0x7F` bypass with near-zero CPU overhead.
* **Side-Channel Hardened:** Small packets (< 256 bytes, e.g., VoIP frames) bypass payload compression to prevent length-based voice/traffic leakage; Markov tables update strictly *after* transmission (mitigating intra-packet CRIME/BREACH compression oracles), and LIC appends Xoshiro128++ anti-leak padding.
* **Modular Shared Library (`libAiOC.so`):** Exports clean public symbols for both the unified `AiOC_*` pipeline and the individual standalone engines (`PIhC_*`, `UtfC_*`, `LIC_*`).

---

## Processing Pipeline

```text
                  Incoming Raw Network Frame
                              │
                              ▼
                  ┌───────────────────────┐
                  │   1. PIhC (Headers)   │  Compresses L2/L3/L4 headers (~75% reduction)
                  └───────────┬───────────┘
                              │
                              ▼
                   Entropy & Size Pre-Check
                      ╱               ╲
          Uncompressible /           Compressible
           Encrypted (<256B)           Payload
                  │                       │
                  ▼                       ▼
          ┌───────────────┐       ┌───────────────┐
          │  0x7F Bypass  │       │ 2. UTFC Stage │  Normalizes UTF-8 / UTF-16
          │  (Raw Copy)   │       └───────┬───────┘
          └───────┬───────┘               │
                  │                       ▼
                  │               ┌───────────────┐
                  │               │  3. LIC Stage │  Adaptive Markov + SuperPack + PRNG Pad
                  │               └───────┬───────┘
                  │                       │
                  └───────────┬───────────┘
                              ▼
                 Compressed Wire Packet Output
```

---

## Live Production Benchmarks (`tap0` VPN Interface)

Tested on **1,497,044 live network packets (~1.47 GB)** captured from an active Linux `tap0` VPN tunnel with bit-exact roundtrip verification (**0 errors**):

### Download Direction (1,207,762 Packets — 1.40 GB)

| Metric / Stage | Result | Details |
| :--- | :--- | :--- |
| **Total Packets / Errors** | **1,207,762 / 0** | 100% bit-exact reconstruction (`1,339,196,069 B -> 1,404,534,941 B`) |
| **1. PIhC (Header Compression)** | **-59,481,642 Bytes** | **75.79%** header reduction (**-49.25 B/pkt** across all packets) |
| **2. UTFC (Unicode Normalization)** | **-19,862 Bytes** | **3.61%** reduction on matched UTF packets (**-39.49 B/pkt**, 503 pkts) |
| **3. LIC (Adaptive Markov)** | **-6,993,441 Bytes** | **60.75%** reduction on compressible payloads (**-621.20 B/pkt**, 11,258 pkts) |
| **Encrypted / Bypassed (`0x7F`)** | **1,144,805 Packets** | Instantly bypassed via Chi-Square pre-filter |
| **Net Total Savings** | **+65,338,872 Bytes** | **+4.65%** overall (**+54.10 B/pkt** on 1162.9 B avg MTU traffic) |

### Upload Direction (289,282 Packets — 62.6 MB)

| Metric / Stage | Result | Details |
| :--- | :--- | :--- |
| **Total Packets / Errors** | **289,282 / 0** | 100% bit-exact reconstruction (`45,203,670 B -> 62,627,531 B`) |
| **1. PIhC (Header Compression)** | **-16,203,714 Bytes** | **74.48%** header reduction (**-56.01 B/pkt** across all packets) |
| **2. UTFC (Unicode Normalization)** | **-6,054 Bytes** | **36.66%** reduction on matched UTF packets (**-356.12 B/pkt**, 17 pkts) |
| **3. LIC (Adaptive Markov)** | **-1,428,181 Bytes** | **25.88%** reduction on compressible payloads (**-544.28 B/pkt**, 2,624 pkts) |
| **Encrypted / Bypassed (`0x7F`)** | **210,202 Packets** | Instantly bypassed via Chi-Square pre-filter |
| **Net Total Savings** | **+17,423,861 Bytes** | **+27.82%** overall (**+60.23 B/pkt** on 216.5 B avg uplink traffic) |

---

## Repository Structure

| File | Description |
| :--- | :--- |
| `aioc.h` | Public C11 API header, `AiOC_status_t` state & per-stage statistics structure |
| `aioc.c` | Three-stage compression/decompression orchestrator, `0x7F` fast-path & telemetry counters |
| `libAiOC.map` | Linker version script restricting exported symbols to the clean public API |
| `Makefile` | Builds `libAiOC.so`, release binary `aioc_test`, and AddressSanitizer debug builds |
| `aioc_test.c` | Live hex-dump test runner with multi-stage ANSI color visualization & statistics |
| `pihc/` | Submodule / link to **Protocol-Independent Header Compression** |
| `utfc/` | Submodule / link to **UTF-8 / UTF-16 Pre-Compression** |
| `lic/` | Submodule / link to **Language Interdependent Compression (TransferRapid)** |

---

## Build & Usage

### Build Shared Library & Test Runner

```bash
# Build libAiOC.so and aioc_test
make

# Build only the shared library libAiOC.so
make lib

# Build with AddressSanitizer & UndefinedBehaviorSanitizer
make debug
```

### Run Live Packet Benchmark

```bash
# Silent benchmark mode (prints errors only; outputs full 3-stage statistics on Ctrl+C)
./tcpindump tap0 | ./aioc_test

# Verbose mode (displays color-coded PIhC, UTFC, LIC bitstream & decoded output per packet)
./tcpindump tap0 | ./aioc_test -v
```

### C API Integration Example

```c
#include "aioc.h"

AiOC_status_t enc_state;
AiOC_status_t dec_state;

AiOC_StatusReset(&enc_state);
AiOC_StatusReset(&dec_state);

/* 1. Sender: Compress packet */
uint8_t comp_buf[2048];
int comp_len = AiOC_Compress(&enc_state, pkt_in, pkt_len, comp_buf, sizeof(comp_buf));

/* 2. Receiver: Decompress & immediately update receiver state */
uint8_t decomp_buf[2048];
int orig_len = AiOC_Decompress_and_Status_Update(&dec_state, comp_buf, comp_len, decomp_buf, sizeof(decomp_buf));

/* 3. Sender: Advance state once ACK is received */
if (ack_received) {
    AiOC_StatusUpdate(&enc_state, pkt_in, pkt_len);
}
```

---

## Author & License

* **Author:** Hans Carlos Hofmann (`carlos@hchs.de`)
* **License:** GNU General Public License v2.0 (GPL-2.0)

