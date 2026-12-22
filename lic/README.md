# LIC — Language Interdependent Compression

**Real-Time Adaptive Markov Compression for Packet Networks & Embedded Systems**

## Overview

**LIC (Language Interdependent Compression)** is a lightweight, zero-allocation C11 library implementing a real-time, byte-level adaptive Markov compression engine tailored for **packet-switched and wireless networks** (such as LoRa / LoRaLAN, IP tunnels, and resource-constrained microcontrollers).

Originally designed in the late 1980s as the **TransferRapid (SPEEDY)** real-time compressor for the **Gepard (Cheetah)** computer system under **OS/Science** (where it continuously compressed live scientific telemetry on Motorola 68030 hardware until 2019), LIC adapts this battle-tested algorithm for modern unreliable packet links.

### Key Features

* **Zero Dynamic Memory Allocation:** Uses a fixed ~102 KB `LIC_status_t` state buffer (`48,894` 2nd/3rd-order Markov hash entries + `256 × 17` short-code cache), completely free of `malloc`/`free` during runtime.
* **Packet-Loss Resilient (Decoupled State Updates):** Unlike stream compressors that break when a packet is dropped, LIC separates encoding (`LIC_Compress`) from model adaptation (`LIC_StatusUpdate`). Encoder and decoder states only advance once an acknowledgment (ACK) confirms delivery.
* **CRIME / BREACH Side-Channel Resistant:** Because the Markov model remains static within an individual packet and only adapts for *subsequent* packets, single-packet chosen-plaintext compression oracle attacks are mitigated by design.
* **Anti-Leak PRNG Padding:** Appends 0 to 2 Xoshiro128++ pseudo-random bytes after the in-band End-of-Buffer (EOB) marker to eliminate odd/even length parity leaks and obscure exact payload sizes against passive traffic analysis.
* **Two-Mode Run-Length Extension (SuperPack):** Automatically switches from standard Huffman-like prefix coding (Version 0) to recursive run-length compression (Version 1) on repetitive data streams.
* **Automatic Uncompressible Fallback:** If a packet cannot be compressed below its original size (e.g., encrypted TLS/QUIC payloads), LIC seamlessly falls back to raw pass-through with zero expansion.

---

## Protocol Stack Integration (`PIhC -> UTFC -> LIC`)

LIC is designed to act as the final compression stage in a three-layer wireless/tunnel pipeline:

```text
  Raw IP / Mesh Packet
          |
          v
+-------------------+

|       PIhC        |  1. Protocol-Independent Header Compression
+---------+---------+     (Strips redundant IP/TCP/UDP header overhead)
          |
          v
+-------------------+

|       UTFC        |  2. UTF Pre-Compression & Normalization
+---------+---------+     (Normalizes UTF-8/16 text & frames pre/post bytes)
          |
          v
+-------------------+

|        LIC        |  3. Adaptive Markov Compression + Anti-Leak Padding
+---------+---------+     (Compresses normalized payload, pads tail)
          |
          v
   Encrypted / Radio Link (e.g., LoRaLAN / VPN)
```

---

## Repository Structure

| File | Description |
| :--- | :--- |
| `LIC.h` | Public C11 API definitions and `LIC_status_t` state structure |
| `LIC.c` | Packet framing (`LIC_Compress`, `LIC_Decompress`), UTFC boundary parser, Chi-Square pre-check, and PRNG padding |
| `Transfer_Rapit_MIA.h` | Core 68020/68030-derived Markov engine (`CryptChar`, `DeCryptChar`, `CloseBuffer`, `ReCodeChar`, `SuperPack`) |
| `prng.h` | Fast `Xoshiro128++` & `SplitMix64` PRNG for anti-leak tail padding |
| `LIC_test.c` | Interactive ANSI-colored hex-dump test runner & bitstream visualizer |
| `Makefile` | Build targets for release (`-O3`), object file (`LIC.o`), and sanitizer debug builds |

---

## Quick Start

### Build

```bash
# Build release binary (LIC_test) and object file (LIC.o)
make

# Build with AddressSanitizer & UndefinedBehaviorSanitizer
make debug
```

### Run Interactive Hex-Dump Test

```bash
./LIC_test
```

Paste hex-encoded payloads (or pipe a `.hex` trace file into `./LIC_test`). The runner automatically prepends a `0x00` UTFC mode byte, compresses and decompresses each packet using separate encoder/decoder instances, verifies bit-exact state synchronization, and visualizes the compressed bitstream.

---

## API Usage

### 1. Initialization

```c
#include "LIC.h"

LIC_status_t enc_state;
LIC_status_t dec_state;

LIC_StatusReset(&enc_state);
LIC_StatusReset(&dec_state);
```

### 2. Sender Side (Compress & Update on ACK)

```c
uint8_t comp_buf[2048];

/* Compress packet (input must carry a valid UTFC mode header byte) */
int comp_len = LIC_Compress(&enc_state, pkt_in, pkt_len, comp_buf, sizeof(comp_buf));

if (comp_len > 0) {
    transmit_packet(comp_buf, comp_len);

    /* Advance Markov model ONLY after receiver acknowledges delivery */
    if (wait_for_ack()) {
        LIC_StatusUpdate(&enc_state, pkt_in, pkt_len);
    }
}
```

### 3. Receiver Side (Decompress & Update)

```c
uint8_t decomp_buf[2048];

int orig_len = LIC_Decompress(&dec_state, rx_buf, rx_len, decomp_buf, sizeof(decomp_buf));

if (orig_len > 0) {
    /* Update receiver model immediately and send ACK */
    LIC_StatusUpdate(&dec_state, decomp_buf, orig_len);
    send_ack();
    deliver_to_upper_layer(decomp_buf, orig_len);
}
```

---

## Bitstream Encoding Summary

| Prefix | Payload | Meaning |
| :--- | :--- | :--- |
| `1` | — | **1st** most probable symbol (`D0`) or SuperPack repeat |
| `01` | `nnnn` (4 bits) | Match in 16-entry context short-code cache (`zeichen[H3]`) |
| `001` | `bbbbbbbb` (8 bits) | Literal byte, End-of-Buffer (`D0`), or SuperPack escape (`D2`) |
| `0001` | — | **2nd** most probable symbol (`D2`) |
| `0000` | — / `nnnn` / `16-bit` | **3rd** most probable symbol (`D3`, Version 0) or SuperPack run length (Version 1) |

---

## Author & License

* **Author:** Hans Carlos Hofmann (`carlos@hchs.de`)
* **License:** GNU General Public License v2.0 (GPL-2.0)
