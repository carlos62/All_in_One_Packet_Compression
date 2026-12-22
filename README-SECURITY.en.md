# Security Architecture & Side-Channel Analysis (`AiOC`)

**Why Packet-Length Side-Channel Attacks Against Downstream Encryption Are Severely Mitigated in `AiOC`**

---

## 1. The Core Problem: Why Compression Before Encryption Is Usually Risky

Authenticated encryption schemes (such as `AES-GCM`, `ChaCha20-Poly1305`, or `WireGuard`) protect the **contents** of a network packet, but they do not hide its **exact byte length** or **transmission timing**. Placing a conventional stream compressor (such as DEFLATE, LZ77, GZIP, or Brotli) in front of encryption introduces three well-known side-channel vulnerabilities:

1. **Intra-Packet Compression Oracles (CRIME / BREACH):**
   If an attacker can inject chosen plaintext into the same packet as a secret (such as a session token or password), an LZ77 compressor dynamically updates its dictionary *within that same packet*. When the guessed string matches the secret, the compressed packet shrinks immediately by a few bytes—allowing the attacker to recover the secret byte by byte from observed packet sizes.
2. **VoIP & Real-Time Codec Fingerprinting (Phoneme Reconstruction):**
   Compressed voice frames (e.g., variable-bitrate Opus or Speex) are small (< 256 bytes) and vary directly in size with the acoustic entropy of spoken phonemes. A passive eavesdropper can reconstruct spoken words and phrases purely from the sequence of encrypted packet lengths.
3. **Statistical Traffic Analysis & Parity Leaks:**
   Short control commands, status responses, or API replies can often be fingerprinted by their exact byte length or odd/even length parity.

---

## 2. Six Layers of Defense Against Length-Based Attacks in `AiOC`

An adversary sniffing the encrypted radio or VPN tunnel stream and attempting to infer plaintext from packet sizes faces six cumulative obstacles in `AiOC` (`PIhC → UTFC → LIC`):

![AiOC Security Pipeline](Pipeline.en.svg)

### Obstacle 1: Zero Intra-Packet Adaptation (CRIME / BREACH Mitigation)
* **Mechanism:** Both `PIhC_sys_Compress` and `LIC_Compress` operate on a **frozen state snapshot** (`SaveVersion` / `SaveMarkovBuffer`) while encoding an individual packet. Updates to the Markov and short-code tables (`AiOC_StatusUpdate` / `ReCodeChar`) occur strictly **after** the packet has been transmitted and acknowledged, affecting only *subsequent* packets.
* **Impact on the Attacker:** Even if an attacker injects a chosen-plaintext guess alongside a secret into a packet, no dictionary learning takes place inside that packet. A matching guess causes zero dynamic intra-packet shrinkage, neutralizing classic CRIME/BREACH compression oracles.

### Obstacle 2: Strict Protection of Small Frames (`< 256 Bytes` VoIP Bypass)
* **Mechanism:** The pre-filter `LIC_fast_can_be_compressed_Test` unconditionally returns `false` for all payloads smaller than **256 bytes**, routing them through the raw `0x7F` pass-through path without payload compression.
* **Impact on the Attacker:** Small real-time frames—specifically **VoIP audio packets**, interactive keystrokes, and short control messages—undergo no content-dependent length transformation in UTFC or LIC. Phoneme reconstruction via compressed packet sizes is eliminated.

### Obstacle 3: Multi-Stage Entropy & Structural Layering (`PIhC` + `UTFC` + `LIC`)
* **Mechanism:** Before LIC encodes a single bit, two preceding stages reshape the packet structure:
  * **PIhC** strips deterministic L2/L3/L4 headers and replaces them with stateful flow-consensus deltas.
  * **UTFC** converts multi-byte UTF-8 and UTF-16 character sequences (accents, Cyrillic, emojis, special characters) into codepage-switched single-byte streams while isolating uncompressible prefix/suffix framing.
* **Impact on the Attacker:** The resulting packet length is not a linear function of a single plaintext field, but a non-trivial superposition of header flow history (`PIhC`), Unicode page switches (`UTFC`), and the 102 KB Markov state (`LIC`).

### Obstacle 4: Long-Term Session State Dependency
* **Mechanism:** LIC's 102 KB model (`48,894` 2nd/3rd-order Markov contexts plus a `256 × 17` short-code ring buffer) and PIhC's 64-entry flow table evolve continuously across the **entire lifetime of the connection**.
* **Impact on the Attacker:** Submitting the exact same plaintext packet at two different points in time produces two different compressed lengths because the underlying Markov state has shifted in between. Offline dictionary attacks (*"Which plaintext produces a 417-byte ciphertext?"*) are infeasible without reconstructing the entire session history from packet zero.

### Obstacle 5: Stochastic Anti-Leak Padding (`Xoshiro128++`)
* **Mechanism:** At the tail of every LIC-compressed packet—immediately following the in-band End-of-Buffer (`EOB`) marker—`LIC_Compress` appends pseudo-random padding whenever spare bytes remain below the original packet size:
  1. **Parity Alignment:** If the compressed length is odd, 1 random byte is appended (eliminating odd/even length parity leaks).
  2. **Random Jitter:** With 50% probability (`prng_next() & 1`), 1 additional random byte is appended.
* **Impact on the Attacker:** Observed wire lengths exhibit up to **+2 bytes** of cryptographically indistinguishable stochastic jitter, blurring fine-grained 1-byte length signatures (such as status codes or boolean responses).

### Obstacle 6: Automatic Uncompressible Fallback
* **Mechanism:** Whenever data fails the Chi-Square entropy pre-check or cannot be compressed strictly below its original size, `AiOC` discards the compressed output and transmits the payload verbatim (`0x7F` bypass or Mode bit `0`).
* **Impact on the Attacker:** High-entropy or already-compressed payloads never suffer expansion and leak no internal structural metadata.

---

## 3. Scope & Deployment Recommendations

While `AiOC` significantly raises the bar against packet-length side channels, compression is not a substitute for cryptography:

* **Always Use *Compress-then-Encrypt* with AEAD:** `AiOC` MUST always be applied **prior** to authenticated encryption (such as `ChaCha20-Poly1305` or `AES-256-GCM`).
* **Coarse Traffic-Volume Analysis:** Large file transfers still differ in packet count and total bandwidth from brief text messages. Where coarse traffic volume must also be concealed, pair `AiOC` with constant-rate link-layer pacing or dummy traffic.
* **Multi-Packet Chosen-Plaintext Rate Limiting:** Although intra-packet CRIME/BREACH oracles are prevented by deferred state updates, applications should not allow an untrusted party to inject thousands of adaptively chosen plaintexts across consecutive packets within the same long-lived `AiOC` session.
