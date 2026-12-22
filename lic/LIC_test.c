#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include "LIC.h"
#include "Transfer_Rapit_MIA.h"

#define COL_RESET      "\033[0m"
#define COL_MODE       "\033[1;35m"
#define COL_EXT_PRE    "\033[1;33m"
#define COL_PRE_POST   "\033[0;37m"
#define COL_BITSTREAM  "\033[0;36m"
#define COL_RAW_FALLB  "\033[0;37m"
#define COL_ERR_BG     "\033[1;41m"
#define COL_OK         "\033[1;32m"
#define COL_DC0_BG_YEL "\033[30;43m"
#define COL_DC1_NIB    "\033[0;32m"
#define COL_DC2_RAW    "\033[1;36m"
#define COL_DC3_2ND    "\033[0;34m"
#define COL_DC4_3RD    "\033[0;35m"
#define COL_PAD_GRAY   "\033[0;90m"

static volatile sig_atomic_t keep_running = 1;
void handle_sigint(int sig) { (void)sig; keep_running = 0; }

static inline int read_bit(const uint8_t *buf, int *bitpos, int max_bits) {
    if (*bitpos >= max_bits) return -1;
    int b = (buf[*bitpos >> 3] >> (7 - (*bitpos & 7))) & 1;
    (*bitpos)++;
    return b;
}

void dump_lic_bitstream(FILE *out_fp, const LIC_status_t *base_status, const uint8_t *bitbuf, int byte_len) {
    LIC_status_t sim = *base_status;
    sim.PackCount = 0;
    sim.SuperPack = 0;
    int bitpos = 0, max_bits = byte_len * 8;

    fprintf(out_fp, "\n {");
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

void print_colored_lic(FILE *out_fp, const LIC_status_t *status, const uint8_t *comp, int c_len) {
    if (c_len <= 0) return;
    int pos = 0;
    uint8_t raw_mode = comp[pos++];
    bool is_lic = (raw_mode & 0x80) != 0;
    int mode = raw_mode & 0x7F;
    fprintf(out_fp, COL_MODE "%02X" COL_RESET, raw_mode);

    if (!is_lic) {
        while (pos < c_len) fprintf(out_fp, COL_RAW_FALLB "%02X" COL_RESET, comp[pos++]);
        fprintf(out_fp, " [RAW/Fallback]\n");
        return;
    }
    int pre = 0, post = 0;
    const char *typ_str = "RAW";
    if (mode > 0) {
        int m = mode - 1, typ = m % 3;
        m /= 3;
        pre = m % 10;
        post = m / 10;
        typ_str = (typ == 0) ? "UTF8" : (typ == 1) ? "UTF16BE" : "UTF16LE";
        if (pre == 9 && pos < c_len) {
            uint8_t ext = comp[pos++];
            pre += (int)ext;
            fprintf(out_fp, COL_EXT_PRE "%02X" COL_RESET, ext);
        }
    }
    for (int i = 0; i < pre && pos < c_len; i++) fprintf(out_fp, COL_PRE_POST "%02X" COL_RESET, comp[pos++]);
    for (int i = 0; i < post && pos < c_len; i++) fprintf(out_fp, COL_PRE_POST "%02X" COL_RESET, comp[pos++]);
    int bit_start = pos, bit_len = c_len - bit_start;
    while (pos < c_len) fprintf(out_fp, COL_BITSTREAM "%02X" COL_RESET, comp[pos++]);
    if (status != NULL && bit_len > 0) dump_lic_bitstream(out_fp, status, &comp[bit_start], bit_len);
    fprintf(out_fp, " [LIC/%s pre:%d post:%d]\n", typ_str, pre, post);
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
    if (argc >= 2 && strcmp(argv[1], "-") != 0 && !(in_fp = fopen(argv[1], "r"))) { perror("In"); return 1; }
    if (argc >= 3 && strcmp(argv[2], "-") != 0 && !(out_fp = fopen(argv[2], "w"))) { perror("Out"); return 1; }

    LIC_status_p enc_status = malloc(sizeof(LIC_status_t)), dec_status = malloc(sizeof(LIC_status_t));
    if (!enc_status || !dec_status) return 1;
    LIC_StatusReset(enc_status);
    LIC_StatusReset(dec_status);

    char line_buf[16384];
    uint8_t raw_line[4096], orig_pkt[4097], comp_pkt[4500], decomp_pkt[4500];
    long paket_nr = 0, fehler_pakete = 0;
    long long gesamt_orig = 0, gesamt_comp = 0;

    while (keep_running && fgets(line_buf, sizeof(line_buf), in_fp) != NULL) {
        if (memcmp(enc_status, dec_status, offsetof(LIC_status_t, prng_status)) != 0) {
            fprintf(out_fp, COL_ERR_BG "[SYNC_ERR vor Pkt #%ld]" COL_RESET "\n", paket_nr + 1);
            
            if (enc_status->csave != dec_status->csave) {
                fprintf(out_fp, "  -> csave:     ENC=0x%08X  DEC=0x%08X\n",
                        enc_status->csave, dec_status->csave);
            }
            if (enc_status->PackCount != dec_status->PackCount) {
                fprintf(out_fp, "  -> PackCount: ENC=%u  DEC=%u\n",
                        enc_status->PackCount, dec_status->PackCount);
            }
            if (enc_status->Dummy != dec_status->Dummy) {
                fprintf(out_fp, "  -> Dummy:     ENC=0x%02X  DEC=0x%02X\n",
                        enc_status->Dummy, dec_status->Dummy);
            }
            if (enc_status->StartCode != dec_status->StartCode) {
                fprintf(out_fp, "  -> StartCode: ENC=0x%02X  DEC=0x%02X\n",
                        enc_status->StartCode, dec_status->StartCode);
            }
            if (enc_status->SuperPack != dec_status->SuperPack) {
                fprintf(out_fp, "  -> SuperPack: ENC=%u  DEC=%u\n",
                        enc_status->SuperPack, dec_status->SuperPack);
            }
            if (memcmp(enc_status->zeichen, dec_status->zeichen, sizeof(enc_status->zeichen)) != 0) {
                for (int r = 0; r < 256; r++) {
                    for (int c = 0; c < 17; c++) {
                        if (enc_status->zeichen[r][c] != dec_status->zeichen[r][c]) {
                            fprintf(out_fp, "  -> zeichen[%d][%d]: ENC=0x%02X  DEC=0x%02X\n",
                                    r, c, enc_status->zeichen[r][c], dec_status->zeichen[r][c]);
                            break;
                        }
                    }
                }
            }
            if (memcmp(enc_status->cache, dec_status->cache, sizeof(enc_status->cache)) != 0) {
                int diff_cnt = 0;
                for (int idx = 0; idx < 48894; idx++) {
                    if (enc_status->cache[idx] != dec_status->cache[idx]) {
                        if (diff_cnt < 5) {
                            fprintf(out_fp, "  -> cache[%d]: ENC=0x%04X  DEC=0x%04X\n",
                                    idx, enc_status->cache[idx], dec_status->cache[idx]);
                        }
                        diff_cnt++;
                    }
                }
                if (diff_cnt > 5) {
                    fprintf(out_fp, "  -> ... und %d weitere Abweichungen in cache[]\n", diff_cnt - 5);
                }
            }
           
            fehler_pakete++;
            break;
        } ;

        int raw_len = parse_hex_line(line_buf, raw_line, sizeof(raw_line));
        if (raw_len <= 0) continue;
        paket_nr++;
        orig_pkt[0] = 0x00;
        memcpy(&orig_pkt[1], raw_line, (size_t)raw_len);
        int orig_len = raw_len + 1;
        
        
        int comp_len = LIC_Compress(enc_status, orig_pkt, orig_len, comp_pkt, sizeof(comp_pkt));
        if (comp_len < 0) { fehler_pakete++; break; }
        gesamt_orig += orig_len;
        gesamt_comp += comp_len;

        memset(decomp_pkt, 0, sizeof(decomp_pkt));
        int decomp_len = LIC_Decompress(dec_status, comp_pkt, comp_len, decomp_pkt, sizeof(decomp_pkt));

        bool hat_fehler = (decomp_len != orig_len);
        int max_cmp = (decomp_len > orig_len) ? decomp_len : orig_len;
        for (int i = 0; i < max_cmp; i++)
            hat_fehler |= !(i < decomp_len && i < orig_len && decomp_pkt[i] == orig_pkt[i]);

        if (hat_fehler) {
            fprintf(out_fp, "#%ld  IN(%d):\n" COL_MODE "%02X" COL_RESET, paket_nr, orig_len, orig_pkt[0]);
            for (int i = 1; i < orig_len; i++) fprintf(out_fp, "%02X", orig_pkt[i]);
            fprintf(out_fp, "\n#%ld CMP(%d,%+d):", paket_nr, comp_len, comp_len - orig_len);
            print_colored_lic(out_fp, dec_status, comp_pkt, comp_len);
        }
        fprintf(out_fp, "#%ld OUT(%d):", paket_nr, decomp_len);
        if (hat_fehler) fprintf(out_fp,"\n");
        for (int i = 0; i < max_cmp; i++) {
            if (i < decomp_len && i < orig_len && decomp_pkt[i] == orig_pkt[i])
                fprintf(out_fp, i == 0 ? COL_MODE "%02X" COL_RESET : "%02X", decomp_pkt[i]);
            else if (i < decomp_len) { fprintf(out_fp, COL_ERR_BG "%02X" COL_RESET, decomp_pkt[i]); hat_fehler = true; }
            else { fprintf(out_fp, COL_ERR_BG "__" COL_RESET); hat_fehler = true; }
        }
        if (hat_fehler) { keep_running = 0; fprintf(out_fp, COL_ERR_BG "[ERR:%d]" COL_RESET "\n", decomp_len); fehler_pakete++; 
            fprintf(out_fp, "LIC: "
            COL_MODE "Mode(8x=LIC) " COL_RESET
            COL_EXT_PRE "ExtPre " COL_RESET
            COL_PRE_POST "Pre/Post/Raw " COL_RESET
            COL_BITSTREAM "Bitstream " COL_RESET
            "{" "\x1b[30;43m" "1st" "\x1b[0m" " "
            "\x1b[0;32m" "Nib" "\x1b[0m" " "
            "\x1b[1;36m" "Raw/EOB/SP" "\x1b[0m" " "
            "\x1b[0;34m" "2nd" "\x1b[0m" " "
            "\x1b[0;35m" "3rd" "\x1b[0m" " "
            "\x1b[0;90m" "Pad" "\x1b[0m" "} "
            COL_ERR_BG "Err" COL_RESET "\n");
        }
        else {
            fprintf(out_fp, COL_OK "[OK]" COL_RESET "\n");
            if ((orig_len !=  decomp_len) ||                       
                (memcmp(orig_pkt, decomp_pkt, orig_len) != 0)) {
               fprintf(out_fp, "Catastrophic diagnostic Error\n");
               break ;
            } ;
            LIC_StatusUpdate(enc_status, orig_pkt, orig_len);
            LIC_StatusUpdate(dec_status, decomp_pkt, decomp_len);
        }
    }
    free(enc_status); free(dec_status);
    if (in_fp != stdin) fclose(in_fp);
    fprintf(out_fp, "--- Pkts:%ld Err:%ld Orig:%lldB Cmp:%lldB ---\n", paket_nr, fehler_pakete, gesamt_orig, gesamt_comp);
    if (out_fp != stdout) fclose(out_fp);
    return (fehler_pakete > 0) ? 1 : 0;
}

