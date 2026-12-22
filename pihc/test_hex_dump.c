
/*
 * PIhC - Protocol Independent Header Compression
 *
 * Copyright (C) 2026 Hans Carlos Hofmann / carlos@hchs.de
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */



#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include "pihc.h"

#define COL_RESET      "\033[0m"
#define COL_MODE       "\033[1;35m"
#define COL_SELECTOR   "\033[1;33m"
#define COL_SPECIAL    "\033[1;91m"
#define COL_REG_DATA   "\033[0;36m"
#define COL_IRREG_DATA "\033[0;32m"
#define COL_PAYLOAD    "\033[0;37m"
#define COL_ERR_BG     "\033[1;41m"
#define COL_OK         "\033[1;32m"

static volatile sig_atomic_t keep_running = 1;
void handle_sigint(int sig) { (void)sig; keep_running = 0; }

void build_consensus_for_dump(PIhC_status_cp Status, uint8_t first_byte, bool consensus_ok[maxheaderlen]) {
    int best_level = (first_byte & 0xC0) >> 6;
    int best_index = first_byte & 0x3F;
    uint8_cp referenz_ptr = &Status->lines[best_index][0];
    uint64_t select = 0;
    if (best_level == 0) {
        select = (1ULL << best_index);
    } else {
        int uebereinstimmung_status[maxindex + 1];
        int top0 = -1, top1 = -1, top2 = -1, top3 = -1;
        uint8_cp status_ptr = &Status->lines[0][0];
        for (int i = 0; i <= maxindex; i++) {
            uint8_cp p_in = referenz_ptr;
            int treffer = 0, j = maxheaderlen;
            while (j-- > 0) if (*p_in++ == *status_ptr++) treffer++;
            uebereinstimmung_status[i] = treffer;
            if (treffer > top0) { top3 = top2; top2 = top1; top1 = top0; top0 = treffer; }
            else if (treffer < top0 && treffer > top1) { top3 = top2; top2 = top1; top1 = treffer; }
            else if (treffer < top1 && treffer > top2) { top3 = top2; top2 = treffer; }
            else if (treffer < top2 && treffer > top3) { top3 = treffer; }
        }
        int cmp_level = (best_level == 1) ? top1 : (best_level == 2) ? top2 : top3;
        for (int i = 0; i <= maxindex; i++) if (uebereinstimmung_status[i] >= cmp_level) select |= (1ULL << i);
    }
    for (int i = 0; i < maxheaderlen; i++) {
        uint8_t ref = Status->lines[best_index][i];
        bool all_equal = true;
        for (int r = 0; r <= maxindex; r++) {
            if ((select & (1ULL << r)) && Status->lines[r][i] != ref) { all_equal = false; break; }
        }
        consensus_ok[i] = all_equal;
    }
}

void print_colored_compressed(FILE *out_fp, PIhC_status_cp Status, const uint8_t *comp, int c_len) {
    if (c_len <= 0) return;
    bool consensus_ok[maxheaderlen];
    build_consensus_for_dump(Status, comp[0], consensus_ok);
    int pos = 0, out = 0;
    fprintf(out_fp, COL_MODE "%02X" COL_RESET, comp[pos++]);
    while (pos < c_len) {
        uint8_t desc = comp[pos++];
        if (desc == 0xFF) {
            fprintf(out_fp, COL_SPECIAL "%02X" COL_RESET, desc);
            if (pos < c_len) {
                int anz_trail = comp[pos++];
                fprintf(out_fp, COL_SPECIAL "%02X" COL_RESET, (uint8_t)anz_trail);
                while (anz_trail-- > 0 && out < maxheaderlen) {
                    if (consensus_ok[out]) { /* fprintf(out_fp, "* ") ; */ out++ ;}
                    else if (pos < c_len) { fprintf(out_fp, COL_REG_DATA "%02X" COL_RESET, comp[pos++]); out++; }
                }
            }
            while (pos < c_len) fprintf(out_fp, COL_PAYLOAD "%02X" COL_RESET, comp[pos++]);
            break;
        } else if (desc == 0x00) {
            fprintf(out_fp, COL_SPECIAL "%02X" COL_RESET, desc);
            while (pos < c_len) fprintf(out_fp, COL_PAYLOAD "%02X" COL_RESET, comp[pos++]);
            break;
        } else {
            fprintf(out_fp, COL_SELECTOR "%02X" COL_RESET, desc);
            int anz_reg = desc & 0x1F, anz_irreg = (desc & 0xE0) >> 5;
            while (anz_reg-- > 0 && out < maxheaderlen) {
                if (consensus_ok[out]) { /* fprintf(out_fp, "* ") ; */ out++ ; } 
                else if (pos < c_len) { fprintf(out_fp, COL_REG_DATA "%02X" COL_RESET, comp[pos++]); out++; }
            }
            while (anz_irreg-- > 0 && pos < c_len) {
                fprintf(out_fp, COL_IRREG_DATA "%02X" COL_RESET, comp[pos++]);
                out++;
            }
        }
    }
    fprintf(out_fp, "\n");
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

int main(int argc, char *argv[]) {
    signal(SIGINT, handle_sigint);
    FILE *in_fp = stdin, *out_fp = stdout;
    if (argc >= 2 && strcmp(argv[1], "-") != 0) {
        in_fp = fopen(argv[1], "r");
        if (!in_fp) { perror("Eingabedatei"); return 1; }
    }
    if (argc >= 3 && strcmp(argv[2], "-") != 0) {
        out_fp = fopen(argv[2], "w");
        if (!out_fp) { perror("Ausgabedatei"); if (in_fp != stdin) fclose(in_fp); return 1; }
    }
    fprintf(out_fp, "PIhC: " COL_MODE "Mode|Idx " COL_RESET COL_SELECTOR "Sel " COL_RESET COL_SPECIAL "00/FF " COL_RESET COL_REG_DATA "Reg " COL_RESET COL_IRREG_DATA "Irreg " COL_RESET COL_PAYLOAD "Pay " COL_RESET COL_ERR_BG "Err" COL_RESET "\n");
    PIhC_status_t status;
    PIhC_StatusReset(&status);
    char line_buf[16384];
    uint8_t orig_pkt[4096], comp_pkt[4150], decomp_pkt[4096];
    long paket_nr = 0, fehler_pakete = 0;
    long long gesamt_orig_bytes = 0, gesamt_comp_bytes = 0;
    while (keep_running && fgets(line_buf, sizeof(line_buf), in_fp) != NULL) {
        int orig_len = parse_hex_line(line_buf, orig_pkt, sizeof(orig_pkt));
        if (orig_len <= 0) continue;
        paket_nr++;
        fprintf(out_fp, "#%ld  IN(%d):", paket_nr, orig_len);
        for (int i = 0; i < orig_len; i++) fprintf(out_fp, "%02X", orig_pkt[i]);
        fprintf(out_fp, "\n");
        int comp_len = PIhC_Compress(&status, orig_pkt, orig_len, comp_pkt, sizeof(comp_pkt));
        if (comp_len < 0) { fprintf(out_fp, COL_ERR_BG "PIC_ERR:%d" COL_RESET "\n", comp_len); fehler_pakete++; continue; }
        gesamt_orig_bytes += orig_len;
        gesamt_comp_bytes += comp_len;
        fprintf(out_fp, "#%ld CMP(%d,%+d):", paket_nr, comp_len, comp_len - orig_len);
        print_colored_compressed(out_fp, &status, comp_pkt, comp_len);
        memset(decomp_pkt, 0, sizeof(decomp_pkt));
        int decomp_len = PIhC_Decompress(&status, comp_pkt, comp_len, decomp_pkt, sizeof(decomp_pkt));
        fprintf(out_fp, "#%ld OUT(%d):", paket_nr, decomp_len);
        bool hat_fehler = (decomp_len != orig_len);
        int max_cmp = (decomp_len > orig_len) ? decomp_len : orig_len;
        for (int i = 0; i < max_cmp; i++) {
            if (i < decomp_len && i < orig_len && decomp_pkt[i] == orig_pkt[i]) fprintf(out_fp, "%02X", decomp_pkt[i]);
            else if (i < decomp_len) { fprintf(out_fp, COL_ERR_BG "%02X" COL_RESET, decomp_pkt[i]); hat_fehler = true; }
            else { fprintf(out_fp, COL_ERR_BG "__" COL_RESET); hat_fehler = true; }
        }
        if (hat_fehler) { fprintf(out_fp, COL_ERR_BG "[ERR:%d]" COL_RESET "\n", decomp_len); fehler_pakete++; }
        else fprintf(out_fp, COL_OK "[OK]" COL_RESET "\n");
        PIhC_StatusUpdate(&status, orig_pkt, orig_len);
    }
    if (in_fp != stdin) fclose(in_fp);
    fprintf(out_fp, "--- Pkts:%ld Err:%ld", paket_nr, fehler_pakete);
    if (paket_nr > 0 && gesamt_orig_bytes > 0) {
        long long delta = gesamt_orig_bytes - gesamt_comp_bytes;
        double avg = (double)delta / (double)paket_nr;
        double pct = ((double)delta / (double)gesamt_orig_bytes) * 100.0;
        fprintf(out_fp, " Orig:%lldB Cmp:%lldB %s:%lldB(%.1f%%) Avg:%.2fB/Pkt",
                gesamt_orig_bytes, gesamt_comp_bytes, (delta >= 0) ? "Saved" : "Added",
                (delta >= 0) ? delta : -delta, (delta >= 0) ? pct : -pct, (delta >= 0) ? avg : -avg);
    }
    fprintf(out_fp, " ---\n");
    if (out_fp != stdout) fclose(out_fp);
    return (fehler_pakete > 0) ? 1 : 0;
}
