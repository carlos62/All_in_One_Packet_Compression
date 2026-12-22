# Real-World Performance & Architecture Benefits (PIhC in OpenVPN)

## Production Benchmarks

The following metrics were captured from two live production TCP TAP tunnels running `openvpn-pihc` over several gigabytes of real-world mixed traffic (bulk downloads, SSH/interactive sessions, VoIP/UDP, and TCP acknowledgments).

### Line 1: Asymmetric Bulk Download (~7.7 GiB Downstream)
* **TX (Upstream / Control & TCP ACKs):**
  * Uncompressed (`pre-compress`): `12,626,848 bytes` (12.04 MiB)
  * Compressed (`post-compress`): `3,728,122 bytes` (3.56 MiB)
  * **Header Compression Savings: `8,898,726 bytes` (8.49 MiB / 70.47% reduction)**
  * *Wire Impact:* Even after adding full OpenVPN TLS/AEAD encryption and framing overhead (`TCP/UDP write bytes`: `9,186,194 bytes`), total wire transmission remained **27.3% smaller** than the raw, unencrypted TAP input (`12,635,910 bytes`).
* **RX (Downstream / Large Payload Frames):**
  * Compressed (`pre-decompress`): `7,991,269,178 bytes` (7,621.07 MiB)
  * Decompressed (`post-decompress`): `8,279,660,303 bytes` (7,896.10 MiB)
  * **Header Compression Savings: `288,391,125 bytes` (275.03 MiB / 3.48% reduction)** — achieved purely by shrinking packet headers while leaving 100% of the payload untouched.
  * *Wire Impact:* Total encrypted wire bytes received (`8,267,260,403 bytes`) were **11.82 MiB less** than the raw decrypted TAP output (`8,279,660,180 bytes`), meaning PIhC completely absorbed the entire OpenVPN cryptographic overhead.

### Line 2: Bidirectional Mixed Traffic (~3.4 GiB Downstream / ~374 MiB Upstream)
* **TX (Upstream):**
  * Uncompressed (`pre-compress`): `391,736,058 bytes` (373.59 MiB)
  * Compressed (`post-compress`): `229,005,903 bytes` (218.40 MiB)
  * **Header Compression Savings: `162,730,155 bytes` (155.19 MiB / 41.54% reduction)**
* **RX (Downstream):**
  * Compressed (`pre-decompress`): `3,454,571,303 bytes` (3,294.54 MiB)
  * Decompressed (`post-decompress`): `3,642,450,331 bytes` (3,473.71 MiB)
  * **Header Compression Savings: `187,879,028 bytes` (179.18 MiB / 5.16% reduction)**

| Metric | Line 1 (TX) | Line 1 (RX) | Line 2 (TX) | Line 2 (RX) |
| :--- | :--- | :--- | :--- | :--- |
| **Raw Header+Payload** | 12.04 MiB | 7,896.10 MiB | 373.59 MiB | 3,473.71 MiB |
| **After PIhC** | 3.56 MiB | 7,621.07 MiB | 218.40 MiB | 3,294.54 MiB |
| **Bytes Saved** | **8.49 MiB** | **275.03 MiB** | **155.19 MiB** | **179.18 MiB** |
| **Reduction** | **70.47%** | **3.48%** | **41.54%** | **5.16%** |

---

## Why PIhC Matters for VPN Providers & Network Operators

### 1. Eliminating Upstream Congestion (Bufferbloat) on Asymmetric Links (ADSL / VDSL / LTE / Satellite)
Traditional stateless compressors (LZO, LZ4) fail on modern encrypted internet traffic (HTTPS/TLS) and cannot compress packet headers across consecutive packets. On asymmetric connections such as ADSL, VDSL, cable (DOCSIS), or cellular links, downstream throughput frequently collapses because the narrow upstream channel becomes saturated with 40-to-66-byte TCP ACK packets.
* PIhC compresses repetitive Ethernet, IPv4/IPv6, and TCP/UDP headers down to **2–4 bytes** using a 64-entry stateful history window.
* Even in Layer-3 (`TUN`) deployments where Ethernet headers are absent, shrinking 40-to-60-byte IP+TCP ACK headers by ~85% frees up critical upstream bandwidth, preventing ACK starvation and keeping downstream latency low under heavy load.

### 2. Disrupting Packet-Size Fingerprinting & DPI Traffic Shaping
State-level firewalls and Deep Packet Inspection (DPI) systems often detect and throttle VPN tunnels without decrypting payloads by analyzing **packet length distributions** and **inter-arrival patterns**—most notably the steady stream of fixed-size TCP ACK packets generated during downloads.
* By compressing headers prior to TLS encryption, PIhC alters the wire length of every packet based on stateful header deltas rather than fixed protocol header sizes.
* Combined with TCP stream framing, multiple small compressed control/ACK packets coalesce into variable-length TCP segments, obfuscating standard OpenVPN packet-size signatures against statistical traffic analysis and automated throttling.

### 3. Immune to Compression Side-Channel Attacks (VORACLE / CRIME)
Unlike LZO or LZ4, PIhC strictly bounds compression to the configurable header window (`maxheaderlen`, default 100 bytes) and **never touches payload data**. Application-layer secrets (HTTP headers, session cookies, URLs, or TLS records) are never fed into the dictionary, eliminating compression-oracle side channels by design.
