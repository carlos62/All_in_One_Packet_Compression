# PIhC – Protocol Independent Header Compression

**PIhC** is a lightweight, zero-allocation C11 library for lossless, protocol-independent compression of network packet headers. Designed for bandwidth-constrained links (such as LoRaLAN, serial tunnels, VPNs, and embedded microcontrollers like the ESP32), PIhC compresses arbitrary packet headers without requiring protocol-specific parsers for Ethernet, VLAN, STP, ARP, Appletalk, IPv4, IPv6, OSPF, PIM, TCP, UDP, IGMP, ICMP ……… what ever else.

---

## Key Features

- **100% Protocol Independent:** Operates purely on byte-level statistical consensus across recent packet headers—works seamlessly with Ethernet (TAP), IP (TUN), VLAN tags, or custom proprietary headers.
- **Zero Dynamic Memory (`malloc`-free):** Uses a fixed-size ring buffer (`status_t`, 64 entries × 100 bytes = ~6.4 KB RAM), making it deterministic and safe for microcontrollers (ESP32, STM32, etc.).
- **Multi-Level Consensus Bitmasks:** Evaluates up to 4 similarity levels (`uint64_t` bitmasks) per packet to automatically distinguish static header fields from dynamic fields (checksums, sequence numbers, IP IDs) and picks the most compact encoding.
- **Payload-Safe (No Stream Compression Side-Channels):** Only the configurable header window (`maxheaderlen`, default `100` bytes) is compressed; payload data is passed through untouched.
- **100% Lossless & Bounds-Checked:** Strict buffer boundary checks in both encoder (`PIC`) and decoder (`PID`).

---

## Benchmark Results

Evaluated on a real-world downstream network trace of (analyzing the first ~100 bytes per frame):

| Metric | Value |
| :--- | :--- |
| Single Computer | |
| **Total Packets Tested** | `154,077` |
| **Decompression Errors** | `0` (100% bit-exact) |
| **Original Header Volume** | `15,151,804 Bytes` |
| **Compressed Volume** | `8,245,905 Bytes` |
| **Total Bandwidth Saved** | `6,905,899 Bytes` (**45.6%**) |
| **Average Savings per Packet** | **`44.82 Bytes / Packet`** |
| | |
| IOT Network 200 Devices | |
| **Total Packets Tested** | `3,998,239` |
| **Decompression Errors** | `0` (100% bit-exact) |
| **Original Header Volume** | `397,731,513 Bytes` |
| **Compressed Volume** | `238,455,838 Bytes` |
| **Total Bandwidth Saved** | `159,275,675 Bytes` (**40.0%**) |
| **Average Savings per Packet** | **`39.84 Bytes / Packet`** |
| | |
| Entire Companie with more than 100 employes| |
| **Total Packets Tested** | `1,205,084` |
| **Decompression Errors** | `0` (100% bit-exact) |
| **Original Header Volume** | `115,553,838 Bytes` |
| **Compressed Volume** | `61,619,786 Bytes` |
| **Total Bandwidth Saved** | `53,934,052 Bytes` (**46,7%**) |
| **Average Savings per Packet** | **`44.76 Bytes / Packet`** |

Evaluated on a real-world network trace of (analyzing the full 1500 bytes per frame):
2 Streams on Youtube, SSH to work on otherDevices, 
Downstream 1500 Bytes MTU

| Metric | Value |
| :--- | :--- |
| Single Computer | |
| **Total Packets Tested** | `2,053,870` |
| **Decompression Errors** | `0` (100% bit-exact) |
| **Original Volume** | `2,483,215,151 Bytes` |
| **Compressed Volume** | `2,389,482,933 Bytes` |
| **Total Bandwidth Saved** | `93,732,218 Bytes` (**3,8%**) |
| **Average Savings per Packet** | **`45.64 Bytes / Packet`** |
|

Upstream 1500 Bytes MTU

| Metric | Value |
| :--- | :--- |
| Single Computer | |
| **Total Packets Tested** | `1,105,925` |
| **Decompression Errors** | `0` (100% bit-exact) |
| **Original Volume** | `99,633,066 Bytes` |
| **Compressed Volume** | `43,617,003 Bytes` |
| **Total Bandwidth Saved** | `56,016,063 Bytes` (**50.65**) |
| **Average Savings per Packet** | **`50.65 Bytes / Packet`** |
|

---

## How It Works

1. **History Matching:** `PIC` scans the 64-entry ring buffer (`Status->lines`) to find the entry (`best_index`, 6 bits) with the highest byte-level match against the incoming packet.
2. **Consensus Levels (`select[0..3]`):** Using `best_index` as a reference, `PIC` builds four 64-bit bitmasks representing the top 4 similarity tiers among stored headers. Byte positions where all active rows in a tier agree form a **consensus**.
3. **Descriptor Encoding:**
   - **Byte 0:** `[2-bit Level | 6-bit Best Index]`
   - **Regular Descriptors:** `[3-bit Irregular Literal Count (0..7) | 5-bit Regular Count (0..31)]`
     - *Regular bytes* omit consensus matches and emit only non-consensus header bytes.
     - *Irregular bytes* explicitly inject unexpected deviations (e.g., changed TOS/DSCP bits) without breaking the consensus state.
   - **`0xFF` Fast-Path:** Encodes a continuous regular run to the end of the header (`0xFF` + trail length + non-consensus bytes).
   - **`0x00` Early Termination:** Dynamically evaluated before every descriptor block; if raw transmission becomes cheaper than further header encoding, `0x00` terminates compression and appends the remaining bytes verbatim.

---

## API Overview (`pihc.h`)

```c
// Initialize or clear the compression state
void StatusReset(status_p Status);

// Append a packet header to the 64-entry ring buffer (must be called identically on both sides)
void StatusUpdate(status_p Status, uint8_p datensatz, int anzahl);

// Compress 'eingabe' (length 'anzahl') into 'ausgabe' (capacity 'max_speicher')
// Returns compressed byte length on success, or negative error code on failure
int PIC(status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);

// Decompress 'eingabe' (length 'anzahl') into 'ausgabe' (capacity 'max_speicher')
// Returns original byte length on success, or negative error code on failure
int PID(status_cp Status, uint8_cp eingabe, int anzahl, uint8_p ausgabe, size_t max_speicher);
```

### Synchronization Requirement
`Status` acts as a shared dictionary between sender and receiver. Both sides must call `StatusReset()` at initialization and `StatusUpdate()` in the exact same packet order. On unreliable links (such as UDP or raw LoRa), ensure `StatusUpdate()` is only committed for acknowledged packets or synchronized via sequence numbers.

---

## Building & Running the Hex Analyzer

```bash
make
./test_hex_dump your_capture.hex
```

Or via standard input/output:
```bash
cat your_capture.hex | ./test_hex_dump
```

Press `Ctrl+C` at any time during a run to stop processing and print cumulative compression statistics.

---

## Too Do: 

** Optimazion of execution speed by acces of Status via pointers instead of Arrays ** 

---

## License

GPLv2
