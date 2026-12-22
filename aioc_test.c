/*
 * aioc_test - All-in-One Compression (PIhC + UTFC + LIC) Test & Statistics Runner
 *
 * Copyright (C) 2026 Hans Carlos Hofmann / carlos@hchs.de
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include "aioc.h"
#include "lic/Transfer_Rapit_MIA.h"

#define COL_RESET      "\x1b[0m"
#define COL_BOLD       "\x1b[1m"
#define COL_ERR_BG     "\x1b[1;41m"
#define COL_OK         "\x1b[1;32m"

/* PIhC Header Farben */
#define COL_PIHC_MODE  "\x1b[1;35m"
#define COL_PIHC_SEL   "\x1b[1;33m"
#define COL_PIHC_ZERO  "\x1b[1;91m"
#define COL_PIHC_REG   "\x1b[0;36m"
#define COL_PIHC_IRREG "\x1b[0;32m"
#define COL_PIHC_PAY   "\x1b[0;37m"

/* UTFC Farben */
#define COL_UTFC_MODE  "\x1b[1;35m"
#define COL_UTFC_EXT   "\x1b[1;33m"
#define COL_UTFC_PAGE  "\x1b[0;31m"
#define COL_UTFC_CHAR  "\x1b[0;32m"
#define COL_UTFC_RAW   "\x1b[0;37m"

/* LIC Bitstream Farben */
#define COL_LIC_BIT    "\x1b[0;36m"
#define COL_DC0_BG_YEL "\x1b[30;43m"
#define COL_DC1_NIB    "\x1b[0;32m"
#define COL_DC2_RAW    "\x1b[1;36m"
#define COL_DC3_2ND    "\x1b[0;34m"
#define COL_DC4_3RD    "\x1b[0;35m"
#define COL_PAD_GRAY   "\x1b[0;90m"

static volatile sig_atomic_t keep_running = 1;
void handle_sigint(int sig) { (void)sig; keep_running = 0; }

static inline int read_bit(const uint8_t *buf, int *bitpos, int max_bits) {
    if (*bitpos >= max_bits) return -1;
    int b = (buf[*bitpos >> 3] >> (7 - (*bitpos & 7))) & 1;
    (*bitpos)++;
    return b;
}

void print_legend(FILE *out_fp) {
    fprintf(out_fp, "=== AiOC Farblegende ===\n");
    fprintf(out_fp, "PIhC: " COL_PIHC_MODE "Mode|Idx " COL_PIHC_SEL "Sel " COL_PIHC_ZERO "00/FF "
                    COL_PIHC_REG "Reg " COL_PIHC_IRREG "Irreg " COL_PIHC_PAY "Pay" COL_RESET "\n");
    fprintf(out_fp, "UTFC: " COL_UTFC_MODE "Mode " COL_UTFC_EXT "ExtPre " COL_UTFC_PAGE "Page(8x) "
                    COL_UTFC_CHAR "Char(0..7F) " COL_UTFC_RAW "Pre/Post/7F-Bypass" COL_RESET "\n");
    fprintf(out_fp, "LIC : " COL_LIC_BIT "Bitstream " COL_RESET "{"
                    COL_DC0_BG_YEL "1st" COL_RESET " " COL_DC1_NIB "Nib" COL_RESET " "
                    COL_DC2_RAW "Raw/EOB/SP" COL_RESET " " COL_DC3_2ND "2nd" COL_RESET " "
                    COL_DC4_3RD "3rd" COL_RESET " " COL_PAD_GRAY "Pad" COL_RESET "} "
                    COL_ERR_BG "Err" COL_RESET "\n");
}

void dump_lic_bitstream(FILE *out_fp, const LIC_status_t *base_status, const uint8_t *bitbuf, int byte_len) {
    LIC_status_t sim = *base_status;
    sim.PackCount = 0;
    sim.SuperPack = 0;
    int bitpos = 0, max_bits = byte_len * 8;

    fprintf(out_fp, "\n    LIC-Decode {");
    while (bitpos < max_bits) {
        int start_bit = bitpos;
        uint8_t ch = 0;
        bool leer = false;
        DeCryptChar(&ch, &bitpos, (uint8_p)bitbuf, (size_t)byte_len, &sim, &leer);
        int consumed = bitpos - start_bit;

        if (leer) {
            if (consumed >= 11) fprintf(out_fp, COL_DC2_RAW "[EOB:%02X]" COL_RESET, ch);
            else fprintf(out_fp, COL_PAD_GRAY "[EOF]" COL_RESET);
            break;
        }
        int tmp = start_bit;
        int b0 = read_bit(bitbuf, &tmp, max_bits);
        if (consumed == 0 || b0 == 1) {
            fprintf(out_fp, COL_DC0_BG_YEL "%02X" COL_RESET, ch);
        } else if (read_bit(bitbuf, &tmp, max_bits) == 1) {
            fprintf(out_fp, COL_DC1_NIB "%02X" COL_RESET, ch);
        } else if (read_bit(bitbuf, &tmp, max_bits) == 1) {
            if (consumed > 11) fprintf(out_fp, COL_DC2_RAW "[SP:%02X]" COL_RESET, ch);
            else fprintf(out_fp, COL_DC2_RAW "%02X" COL_RESET, ch);
        } else if (read_bit(bitbuf, &tmp, max_bits) == 1) {
            fprintf(out_fp, COL_DC3_2ND "%02X" COL_RESET, ch);
        } else {
            fprintf(out_fp, COL_DC4_3RD "%02X" COL_RESET, ch);
        }
    }
    int rem_bytes = (max_bits - bitpos) / 8;
    if (rem_bytes > 0) fprintf(out_fp, COL_PAD_GRAY "+%dPadB" COL_RESET, rem_bytes);
    fprintf(out_fp, "}");
}

void print_colored_aioc(FILE *out_fp, const AiOC_status_t *dec_st, const uint8_t *comp, int c_len, int orig_hdr_len) {
    if (c_len <= 0) return;

    /* 1. PIhC-Header farbig ausgeben (bis zum Beginn des Body-Teils) */
    int body_offset = orig_hdr_len;
    if (dec_st != NULL && (int)dec_st->Last_Header_Size > 0) {
        body_offset = (int)dec_st->Last_Header_Size;
    }
    if (body_offset > c_len) body_offset = c_len;

    fprintf(out_fp, COL_PIHC_MODE "%02X" COL_RESET, comp[0]);
    for (int i = 1; i < body_offset; i++) {
        if (comp[i] == 0x00 || comp[i] == 0xFF) fprintf(out_fp, COL_PIHC_ZERO "%02X" COL_RESET, comp[i]);
        else fprintf(out_fp, COL_PIHC_REG "%02X" COL_RESET, comp[i]);
    }

    if (body_offset >= c_len) {
        fprintf(out_fp, " [PIhC-Only]\n");
        return;
    }

    /* 2. Body-Teil analysieren (0x7F Bypass, UTFC oder LIC+UTFC) */
    const uint8_t *body = comp + body_offset;
    int b_len = c_len - body_offset;
    int pos = 0;
    uint8_t raw_mode = body[pos++];

    if (raw_mode == 0x7F) {
        fprintf(out_fp, COL_PIHC_ZERO "7F" COL_RESET);
        while (pos < b_len) fprintf(out_fp, COL_UTFC_RAW "%02X" COL_RESET, body[pos++]);
        fprintf(out_fp, " [7F-Bypass/Uncompressible]\n");
        return;
    }

    bool is_lic = (raw_mode & 0x80) != 0;
    int mode = raw_mode & 0x7F;
    fprintf(out_fp, COL_UTFC_MODE "%02X" COL_RESET, raw_mode);

    int pre = 0, post = 0;
    const char *typ_str = "RAW";
    if (mode > 0) {
        int m = mode - 1, typ = m % 3;
        m /= 3;
        pre = m % 10;
        post = m / 10;
        typ_str = (typ == 0) ? "UTF8" : (typ == 1) ? "UTF16BE" : "UTF16LE";
        if (pre == 9 && pos < b_len) {
            uint8_t ext = body[pos++];
            pre += (int)ext;
            fprintf(out_fp, COL_UTFC_EXT "%02X" COL_RESET, ext);
        }
    }

    for (int i = 0; i < pre && pos < b_len; i++) fprintf(out_fp, COL_UTFC_RAW "%02X" COL_RESET, body[pos++]);

    if (is_lic) {
        /* Bei LIC stehen Post-Bytes vor dem Bitstream */
        for (int i = 0; i < post && pos < b_len; i++) fprintf(out_fp, COL_UTFC_RAW "%02X" COL_RESET, body[pos++]);
        int bit_start = pos, bit_len = b_len - bit_start;
        while (pos < b_len) fprintf(out_fp, COL_LIC_BIT "%02X" COL_RESET, body[pos++]);
        fprintf(out_fp, " [LIC+%s pre:%d post:%d]", typ_str, pre, post);
        if (dec_st != NULL && bit_len > 0) {
            dump_lic_bitstream(out_fp, &dec_st->LIC_status, &body[bit_start], bit_len);
        }
        fprintf(out_fp, "\n");
    } else {
        /* Reiner UTFC-Stream (ohne LIC) */
        int payload_end = b_len - post;
        if (payload_end < pos) payload_end = pos;
        while (pos < payload_end) {
            uint8_t b = body[pos++];
            if (b & 0x80) fprintf(out_fp, COL_UTFC_PAGE "%02X" COL_RESET, b);
            else          fprintf(out_fp, COL_UTFC_CHAR "%02X" COL_RESET, b);
        }
        while (pos < b_len) fprintf(out_fp, COL_UTFC_RAW "%02X" COL_RESET, body[pos++]);
        fprintf(out_fp, " [UTFC/%s pre:%d post:%d]\n", typ_str, pre, post);
    }
}


int parse_hex_line(const char *line, uint8_t *buf, int max_bytes) {
    int count = 0;
    const char *p = line;
    while (*p != '\0') {
        while (*p && (isspace((unsigned char)*p) || *p == ':' || *p == ',' || *p == '-')) p++;
        if (*p == '\0' || *p == '#' || (*p == '/' && *(p + 1) == '/')) break;
        if (isxdigit((unsigned char)p[0]) && isxdigit((unsigned char)p[1])) {
            if (count >= max_bytes) break;
            char hex_pair[3] = { p[0], p[1], '\0' };
            buf[count++] = (uint8_t)strtol(hex_pair, NULL, 16);
            p += 2;
        } else break;
    }
    return count;
}

void print_statistics(FILE *out_fp, long pkts, long errs, const AiOC_status_t *enc, const AiOC_status_t *dec) {
    fprintf(out_fp, "\n==================== AiOC STATISTIK ====================\n");
    fprintf(out_fp, "Pakete gesamt : %ld | Fehler : %ld\n", pkts, errs);
    if (pkts > 0 && enc->Anzahl_Uncompressed_Bytes > 0) {
        int64_t orig = enc->Anzahl_Uncompressed_Bytes;
        int64_t comp = enc->Anzahl_Compressed_Bytes;
        int64_t saved = orig - comp;
        double pct_total = ((double)saved / (double)orig) * 100.0;
        double pct_pihc  = ((double)enc->PIhC_Performance / (double)orig) * 100.0;
        double pct_utfc  = ((double)enc->UtfC_Performance / (double)orig) * 100.0;
        double pct_lic   = ((double)enc->LIC_Performance  / (double)orig) * 100.0;

        fprintf(out_fp, "Original      : %lld Bytes (Avg %.1f B/Pkt)\n",
                (long long)orig, (double)orig / (double)pkts);
        fprintf(out_fp, "Komprimiert   : %lld Bytes (Avg %.1f B/Pkt)\n",
                (long long)comp, (double)comp / (double)pkts);
        fprintf(out_fp, "--------------------------------------------------------\n");
        fprintf(out_fp, "  1. PIhC (Header) : %+lld Bytes (%+.2f%%)\n", -(long long)enc->PIhC_Performance, pct_pihc);
        fprintf(out_fp, "  2. UTFC (Unicode): %+lld Bytes (%+.2f%%)\n", -(long long)enc->UtfC_Performance, pct_utfc);
        fprintf(out_fp, "  3. LIC  (Markov) : %+lld Bytes (%+.2f%%)\n", -(long long)enc->LIC_Performance,  pct_lic);
        pct_pihc  = ((double)enc->PIhC_Performance / (double)enc->Anzahl_PIhC_Compressed_Packets) ;
        pct_utfc  = ((double)enc->UtfC_Performance / (double)enc->Anzahl_UtfC_Compressed_Packets) ;
        pct_lic   = ((double)enc->LIC_Performance  / (double)enc->Anzahl_LIC_Compressed_Packets) ;
        fprintf(out_fp, "--------------------------------------------------------\n");
        fprintf(out_fp, "  4. PIhC (Header) : Bytes/Packet (%+.2f)\n", -pct_pihc);
        fprintf(out_fp, "  5. UTFC (Unicode): Bytes/Packet (%+.2f)\n", -pct_utfc);
        fprintf(out_fp, "  6. LIC  (Markov) : Bytes/Packet (%+.2f)\n", -pct_lic);
        fprintf(out_fp, "--------------------------------------------------------\n");
        pct_pihc  = ((double)enc->PIhC_Performance / (double)enc->PIhC_Processed) * 100.0 ;
        pct_utfc  = ((double)enc->UtfC_Performance / (double)enc->UtfC_Processed) * 100.0 ;
        pct_lic   = ((double)enc->LIC_Performance  / (double)enc->LIC_Processed) * 100.0 ;
        fprintf(out_fp, "  7. PIhC (Header) : Compression (%+.2f%%)\n", pct_pihc);
        fprintf(out_fp, "  8. UTFC (Unicode): Compression (%+.2f%%)\n", pct_utfc);
        fprintf(out_fp, "  9. LIC  (Markov) : Compression (%+.2f%%)\n", pct_lic);
        fprintf(out_fp, "--------------------------------------------------------\n");
        fprintf(out_fp, " 10. PIhC (Header) Compressions:  %+lld Packets\n", (long long)enc->Anzahl_PIhC_Compressed_Packets);
        fprintf(out_fp, " 11. UTFC (Unicode) Compressions: %+lld Packets\n", (long long)enc->Anzahl_UtfC_Compressed_Packets);
        fprintf(out_fp, " 12. UTFC (Unicode) Skipped:      %+lld Packets\n", (long long)enc->Anzahl_No_Utf_Packets);
        fprintf(out_fp, " 13. LIC  (Markov) Compressions:  %+lld Packets\n", (long long)enc->Anzahl_LIC_Compressed_Packets);
        fprintf(out_fp, " 14. LIC  (Markov) Skipped:       %+lld Packets\n", (long long)enc->Anzahl_No_LIC_Packets);
        fprintf(out_fp, " 15. Encrypted/Precompressed:     %+lld Packets\n", (long long)enc->Anzahl_Bypass_Packets);
        fprintf(out_fp, "--------------------------------------------------------\n");
        fprintf(out_fp, "Gesamt-Ersparnis   : %+lld Bytes (%+.2f%% | Avg %+.2f B/Pkt)\n",
                (long long)saved, pct_total, (double)saved / (double)pkts);
        if (dec != NULL) {
            fprintf(out_fp, "Decoder-Check      : %lld B in -> %lld B out\n",
                    (long long)dec->Anzahl_Compressed_Bytes, (long long)dec->Anzahl_Uncompressed_Bytes);
        }
    }
    fprintf(out_fp, "========================================================\n");
}

int main(int argc, char *argv[]) {
    signal(SIGINT, handle_sigint);
    FILE *in_fp = stdin, *out_fp = stdout;
    bool verbose = false;
    const char *in_name = NULL, *out_name = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
        } else if (!in_name) {
            in_name = argv[i];
        } else if (!out_name) {
            out_name = argv[i];
        }
    }

    if (in_name && strcmp(in_name, "-") != 0 && !(in_fp = fopen(in_name, "r"))) { perror("In"); return 1; }
    if (out_name && strcmp(out_name, "-") != 0 && !(out_fp = fopen(out_name, "w"))) { perror("Out"); return 1; }

    AiOC_status_p enc_status = malloc(sizeof(AiOC_status_t));
    AiOC_status_p dec_status = malloc(sizeof(AiOC_status_t));
    if (!enc_status || !dec_status) {
        fprintf(stderr, "Speicherfehler bei AiOC_status_t\n");
        free(enc_status); free(dec_status);
        return 1;
    }
    AiOC_StatusReset(enc_status);
    AiOC_StatusReset(dec_status);

    if (verbose) print_legend(out_fp);

    char line_buf[32768];
    uint8_t orig_pkt[8192], comp_pkt[9000], decomp_pkt[9000];
    long paket_nr = 0, fehler_pakete = 0;

    while (keep_running && fgets(line_buf, sizeof(line_buf), in_fp) != NULL) {
        int orig_len = parse_hex_line(line_buf, orig_pkt, sizeof(orig_pkt));
        if (orig_len <= 0) continue;

        /* Sync-Check vor jedem Paket (PIhC-Status + LIC-Markov-Status bis prng_status) */
        if (memcmp(&enc_status->PIhC_status, &dec_status->PIhC_status, sizeof(PIhC_status_t)) != 0 ||
            memcmp(&enc_status->LIC_status, &dec_status->LIC_status, offsetof(LIC_status_t, prng_status)) != 0) {
            fprintf(out_fp, COL_ERR_BG "[SYNC_ERR vor Pkt #%ld: ENC und DEC Status weichen ab!]" COL_RESET "\n", paket_nr + 1);
            fehler_pakete++;
            break;
        }

        paket_nr++;
        AiOC_status_t dec_before = *dec_status; /* Snapshot fuer Bitstream-Dump im Fehlerfall */

        int comp_len = AiOC_Compress(enc_status, orig_pkt, orig_len, comp_pkt, sizeof(comp_pkt));
        if (comp_len < 0) {
            fprintf(out_fp, COL_ERR_BG "#%ld AIOC_CMP_ERR:%d" COL_RESET "\n", paket_nr, comp_len);
            fehler_pakete++;
            break;
        }
        
        /* Sender-Status nach erfolgreicher Uebertragung nachfuehren */
        AiOC_StatusUpdate(enc_status, orig_pkt, orig_len);
        
        memset(decomp_pkt, 0, sizeof(decomp_pkt));
        int decomp_len = AiOC_Decompress_and_Status_Update(dec_status, comp_pkt, comp_len, decomp_pkt, sizeof(decomp_pkt));

        bool hat_fehler = (decomp_len != orig_len);
        int max_cmp = (decomp_len > orig_len) ? decomp_len : orig_len;
        for (int i = 0; i < max_cmp; i++) {
            hat_fehler |= !(i < decomp_len && i < orig_len && decomp_pkt[i] == orig_pkt[i]);
        }

        if (hat_fehler || verbose) {
            if (hat_fehler && !verbose) print_legend(out_fp);

            fprintf(out_fp, "#%ld  IN(%d):\n", paket_nr, orig_len);
            for (int i = 0; i < orig_len; i++) fprintf(out_fp, "%02X", orig_pkt[i]);
            fprintf(out_fp, "\n");

            fprintf(out_fp, "#%ld CMP(%d,%+d):", paket_nr, comp_len, comp_len - orig_len);
            print_colored_aioc(out_fp, &dec_before, comp_pkt, comp_len, (int)enc_status->Last_Header_Size);

            fprintf(out_fp, "#%ld OUT(%d):", paket_nr, decomp_len);
            if (hat_fehler) fprintf(out_fp, "\n");
            for (int i = 0; i < max_cmp; i++) {
                if (i < decomp_len && i < orig_len && decomp_pkt[i] == orig_pkt[i]) {
                    fprintf(out_fp, "%02X", decomp_pkt[i]);
                } else if (i < decomp_len) {
                    fprintf(out_fp, COL_ERR_BG "%02X" COL_RESET, decomp_pkt[i]);
                } else {
                    fprintf(out_fp, COL_ERR_BG "__" COL_RESET);
                }
            }
            if (hat_fehler) {
                fprintf(out_fp, COL_ERR_BG "[ERR:%d]" COL_RESET "\n", decomp_len);
            } else {
                fprintf(out_fp, COL_OK "[OK]" COL_RESET "\n");
            }
        }

        if (hat_fehler) {
            fehler_pakete++;
            break;
        }

    }

    print_statistics(out_fp, paket_nr, fehler_pakete, enc_status, dec_status);

    free(enc_status);
    free(dec_status);
    if (in_fp != stdin) fclose(in_fp);
    if (out_fp != stdout) fclose(out_fp);
    return (fehler_pakete > 0) ? 1 : 0;
}

