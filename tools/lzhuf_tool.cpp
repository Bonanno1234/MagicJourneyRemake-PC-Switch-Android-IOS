// Exact Haruyasu Yoshizaki LZHUF (N=4096, F=60, THRESHOLD=2) + PEACH.PC Unpacker/Packer
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>

static constexpr int N = 4096;
static constexpr int F = 60;
static constexpr int THRESHOLD = 2;
static constexpr int NIL = N;
static constexpr int N_CHAR = 256 - THRESHOLD + F; // 314
static constexpr int T = N_CHAR * 2 - 1;           // 627
static constexpr int R = T - 1;                    // 626
static constexpr int MAX_FREQ = 0x8000;

static const uint8_t p_len[64] = {
    0x03, 0x04, 0x04, 0x04, 0x05, 0x05, 0x05, 0x05,
    0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06,
    0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06,
    0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
    0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
    0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
    0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
    0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08
};
static const uint8_t p_code[64] = {
    0x00, 0x20, 0x30, 0x40, 0x50, 0x58, 0x60, 0x68,
    0x70, 0x78, 0x80, 0x88, 0x90, 0x94, 0x98, 0x9C,
    0xA0, 0xA4, 0xA8, 0xAC, 0xB0, 0xB4, 0xB8, 0xBC,
    0xC0, 0xC2, 0xC4, 0xC6, 0xC8, 0xCA, 0xCC, 0xCE,
    0xD0, 0xD2, 0xD4, 0xD6, 0xD8, 0xDA, 0xDC, 0xDE,
    0xE0, 0xE2, 0xE4, 0xE6, 0xE8, 0xEA, 0xEC, 0xEE,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7,
    0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF
};
static const uint8_t d_code[256] = {
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
    0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,
    0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,
    0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x05,0x05,0x05,0x05,0x05,0x05,0x05,0x05,
    0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x06,0x07,0x07,0x07,0x07,0x07,0x07,0x07,0x07,
    0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x09,0x09,0x09,0x09,0x09,0x09,0x09,0x09,
    0x0A,0x0A,0x0A,0x0A,0x0A,0x0A,0x0A,0x0A,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,
    0x0C,0x0C,0x0C,0x0C,0x0D,0x0D,0x0D,0x0D,0x0E,0x0E,0x0E,0x0E,0x0F,0x0F,0x0F,0x0F,
    0x10,0x10,0x10,0x10,0x11,0x11,0x11,0x11,0x12,0x12,0x12,0x12,0x13,0x13,0x13,0x13,
    0x14,0x14,0x14,0x14,0x15,0x15,0x15,0x15,0x16,0x16,0x16,0x16,0x17,0x17,0x17,0x17,
    0x18,0x18,0x19,0x19,0x1A,0x1A,0x1B,0x1B,0x1C,0x1C,0x1D,0x1D,0x1E,0x1E,0x1F,0x1F,
    0x20,0x20,0x21,0x21,0x22,0x22,0x23,0x23,0x24,0x24,0x25,0x25,0x26,0x26,0x27,0x27,
    0x28,0x28,0x29,0x29,0x2A,0x2A,0x2B,0x2B,0x2C,0x2C,0x2D,0x2D,0x2E,0x2E,0x2F,0x2F,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,0x3F
};
static const uint8_t d_len[256] = {
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3, 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4, 4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
    4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4, 5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,
    5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5, 5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,
    5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5, 6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
    6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7, 7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7, 8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8
};

struct Lzhuf {
    uint8_t text_buf[N + F - 1];
    int match_position, match_length;
    int lson[N + 1], rson[N + 257], dad[N + 1];
    uint16_t freq[T + 1];
    int prnt[T + N_CHAR];
    int son[T];
    uint16_t getbuf = 0, putbuf = 0;
    uint8_t getlen = 0, putlen = 0;

    void StartHuff() {
        for (int i = 0; i < N_CHAR; i++) {
            freq[i] = 1;
            son[i] = i + T;
            prnt[i + T] = i;
        }
        int i = 0, j = N_CHAR;
        while (j <= R) {
            freq[j] = freq[i] + freq[i + 1];
            son[j] = i;
            prnt[i] = prnt[i + 1] = j;
            i += 2; j++;
        }
        freq[T] = 0xffff;
        prnt[R] = 0;
    }

    void reconst() {
        int j = 0;
        for (int i = 0; i < T; i++) {
            if (son[i] >= T) {
                freq[j] = (freq[i] + 1) / 2;
                son[j] = son[i];
                j++;
            }
        }
        for (int i = 0, k = N_CHAR; k < T; i += 2, k++) {
            int l = i + 1;
            uint16_t f = freq[k] = freq[i] + freq[l];
            for (j = k - 1; f < freq[j]; j--);
            j++;
            int m = (k - j) * sizeof(uint16_t);
            memmove(&freq[j + 1], &freq[j], m);
            freq[j] = f;
            m = (k - j) * sizeof(int);
            memmove(&son[j + 1], &son[j], m);
            son[j] = i;
        }
        for (int i = 0; i < T; i++) {
            int k = son[i];
            if (k >= T) prnt[k] = i;
            else prnt[k] = prnt[k + 1] = i;
        }
    }

    void update(int c) {
        if (freq[R] == MAX_FREQ) reconst();
        c = prnt[c + T];
        do {
            uint16_t k = ++freq[c];
            int l = c + 1;
            if (k > freq[l]) {
                while (k > freq[++l]);
                l--;
                freq[c] = freq[l];
                freq[l] = k;
                int i = son[c];
                prnt[i] = l;
                if (i < T) prnt[i + 1] = l;
                int j = son[l];
                son[l] = i;
                prnt[j] = c;
                if (j < T) prnt[j + 1] = c;
                son[c] = j;
                c = l;
            }
        } while ((c = prnt[c]) != 0);
    }

    // Decoding
    const uint8_t* in_ptr = nullptr;
    size_t in_pos = 0, in_len = 0;

    int GetBit() {
        while (getlen <= 8) {
            uint8_t b = (in_pos < in_len) ? in_ptr[in_pos++] : 0;
            getbuf |= (uint16_t)b << (8 - getlen);
            getlen += 8;
        }
        int i = getbuf;
        getbuf <<= 1;
        getlen--;
        return (i < 0 || (i & 0x8000)) ? 1 : 0;
    }

    int GetByte() {
        while (getlen <= 8) {
            uint8_t b = (in_pos < in_len) ? in_ptr[in_pos++] : 0;
            getbuf |= (uint16_t)b << (8 - getlen);
            getlen += 8;
        }
        int i = getbuf >> 8;
        getbuf <<= 8;
        getlen -= 8;
        return i & 0xff;
    }

    int DecodeChar() {
        int c = son[R];
        while (c < T) {
            c += GetBit();
            c = son[c];
        }
        c -= T;
        update(c);
        return c;
    }

    int DecodePosition() {
        int i = GetByte();
        int c = (int)d_code[i] << 6;
        int j = d_len[i];
        j -= 2;
        while (j--) i = (i << 1) + GetBit();
        return c | (i & 0x3f);
    }

    size_t Decode(const uint8_t* src, size_t src_max, std::vector<uint8_t>& dst) {
        in_ptr = src; in_pos = 4; in_len = src_max;
        uint32_t textsize = (uint32_t)src[0] | ((uint32_t)src[1] << 8) |
                            ((uint32_t)src[2] << 16) | ((uint32_t)src[3] << 24);
        dst.clear();
        dst.reserve(textsize);
        getbuf = 0; getlen = 0;
        StartHuff();
        memset(text_buf, ' ', N - F);
        int r = N - F;
        uint32_t count = 0;
        while (count < textsize) {
            int c = DecodeChar();
            if (c < 256) {
                dst.push_back((uint8_t)c);
                text_buf[r++] = (uint8_t)c;
                r &= (N - 1);
                count++;
            } else {
                int i = (r - DecodePosition() - 1) & (N - 1);
                int j = c - 255 + THRESHOLD;
                for (int k = 0; k < j && count < textsize; k++) {
                    uint8_t ch = text_buf[(i + k) & (N - 1)];
                    dst.push_back(ch);
                    text_buf[r++] = ch;
                    r &= (N - 1);
                    count++;
                }
            }
        }
        return ((in_pos - (getlen >> 3)) + 3) & ~3;
    }

    // Encoding
    std::vector<uint8_t>* out_vec = nullptr;

    void Putcode(int l, uint16_t c) {
        putbuf |= c >> putlen;
        if ((putlen += l) >= 8) {
            out_vec->push_back((uint8_t)(putbuf >> 8));
            if ((putlen -= 8) >= 8) {
                out_vec->push_back((uint8_t)(putbuf & 0xff));
                putlen -= 8;
                putbuf = c << (l - putlen);
            } else {
                putbuf <<= 8;
            }
        }
    }

    void InitTree() {
        for (int i = N + 1; i <= N + 256; i++) rson[i] = NIL;
        for (int i = 0; i < N; i++) dad[i] = NIL;
    }

    void InsertNode(int r) {
        int cmp = 1;
        uint8_t* key = &text_buf[r];
        int p = N + 1 + key[0];
        rson[r] = lson[r] = NIL;
        match_length = 0;
        for (;;) {
            if (cmp >= 0) {
                if (rson[p] != NIL) p = rson[p];
                else { rson[p] = r; dad[r] = p; return; }
            } else {
                if (lson[p] != NIL) p = lson[p];
                else { lson[p] = r; dad[r] = p; return; }
            }
            int i;
            for (i = 1; i < F; i++)
                if ((cmp = key[i] - text_buf[p + i]) != 0) break;
            if (i > THRESHOLD) {
                if (i > match_length) {
                    match_position = ((r - p) & (N - 1)) - 1;
                    if ((match_length = i) >= F) break;
                }
                if (i == match_length) {
                    int c = ((r - p) & (N - 1)) - 1;
                    if (c < match_position) match_position = c;
                }
            }
        }
        dad[r] = dad[p]; lson[r] = lson[p]; rson[r] = rson[p];
        dad[lson[p]] = r; dad[rson[p]] = r;
        if (rson[dad[p]] == p) rson[dad[p]] = r;
        else lson[dad[p]] = r;
        dad[p] = NIL;
    }

    void DeleteNode(int p) {
        if (dad[p] == NIL) return;
        int q;
        if (rson[p] == NIL) q = lson[p];
        else if (lson[p] == NIL) q = rson[p];
        else {
            q = lson[p];
            if (rson[q] != NIL) {
                do { q = rson[q]; } while (rson[q] != NIL);
                rson[dad[q]] = lson[q];
                dad[lson[q]] = dad[q];
                lson[q] = lson[p];
                dad[lson[p]] = q;
            }
            rson[q] = rson[p];
            dad[rson[p]] = q;
        }
        dad[q] = dad[p];
        if (rson[dad[p]] == p) rson[dad[p]] = q;
        else lson[dad[p]] = q;
        dad[p] = NIL;
    }

    void EncodeChar(uint16_t c) {
        uint16_t i = 0; int j = 0;
        int k = prnt[c + T];
        do {
            i >>= 1;
            if (k & 1) i += 0x8000;
            j++;
        } while ((k = prnt[k]) != R);
        Putcode(j, i);
        update(c);
    }

    void EncodePosition(uint16_t c) {
        uint16_t i = c >> 6;
        Putcode(p_len[i], (uint16_t)p_code[i] << 8);
        Putcode(6, (c & 0x3f) << 10);
    }

    void Encode(const std::vector<uint8_t>& src, std::vector<uint8_t>& dst) {
        dst.clear();
        out_vec = &dst;
        uint32_t textsize = (uint32_t)src.size();
        dst.push_back(textsize & 0xff);
        dst.push_back((textsize >> 8) & 0xff);
        dst.push_back((textsize >> 16) & 0xff);
        dst.push_back((textsize >> 24) & 0xff);
        if (textsize == 0) return;

        putbuf = 0; putlen = 0;
        StartHuff();
        InitTree();
        int s = 0, r = N - F;
        memset(text_buf, ' ', r);
        size_t pos = 0;
        int len = 0;
        for (; len < F && pos < src.size(); len++)
            text_buf[r + len] = src[pos++];
        for (int i = 1; i <= F; i++) InsertNode(r - i);
        InsertNode(r);
        do {
            if (match_length > len) match_length = len;
            if (match_length <= THRESHOLD) {
                match_length = 1;
                EncodeChar(text_buf[r]);
            } else {
                EncodeChar(255 - THRESHOLD + match_length);
                EncodePosition(match_position);
            }
            int last_match_length = match_length;
            int i = 0;
            for (; i < last_match_length && pos < src.size(); i++) {
                DeleteNode(s);
                uint8_t c = src[pos++];
                text_buf[s] = c;
                if (s < F - 1) text_buf[s + N] = c;
                s = (s + 1) & (N - 1);
                r = (r + 1) & (N - 1);
                InsertNode(r);
            }
            while (i++ < last_match_length) {
                DeleteNode(s);
                s = (s + 1) & (N - 1);
                r = (r + 1) & (N - 1);
                if (--len) InsertNode(r);
            }
        } while (len > 0);
        if (putlen) out_vec->push_back((uint8_t)(putbuf >> 8));
    }
};

// Self-inverse PAL/GAL CPU ROM descrambler/scrambler (exact match to PEACH.EXE 0x4037c0)
static void scramble_cpu_rom(std::vector<uint8_t>& buf) {
    for (size_t addr = 0; addr < buf.size(); addr++) {
        uint8_t a[20];
        for (int i = 0; i < 20; i++) a[i] = (addr >> i) & 1;
        uint8_t d = buf[addr];
        uint8_t b0 = (d >> 0) & 1, b1 = (d >> 1) & 1, b2 = (d >> 2) & 1, b3 = (d >> 3) & 1;
        uint8_t b4 = (d >> 4) & 1, b5 = (d >> 5) & 1, b6 = (d >> 6) & 1, b7 = (d >> 7) & 1;

        uint8_t m0 = ((a[14] & a[7]) | a[11] | a[13]) & 1;
        uint8_t m1 = ((~(a[8] & a[11])) | a[0] | a[14]) & 1;
        uint8_t m2 = (((a[12] | a[9]) & a[2]) & a[6]) & 1;
        uint8_t m3 = ((~(a[6] & a[9])) & (a[5] | a[7]) & a[12]) & 1;
        uint8_t m4 = ((~(a[2] & a[14])) | a[10] | a[1] | a[3]) & 1;
        uint8_t m5 = (~((a[10] ^ a[9]) & (a[3] ^ a[6]))) & 1;
        uint8_t m6 = (~((~(a[1] & a[2])) & (a[9] ^ a[7]))) & 1;
        uint8_t m7 = (~((~(a[4] | a[11])) | (~(a[2] & a[9])) | a[10])) & 1;

        uint8_t out = ((b0 ^ m0) << 0) | ((b1 ^ m1) << 1) | ((b2 ^ m2) << 2) | ((b3 ^ m3) << 3) |
                      ((b4 ^ m4) << 4) | ((b5 ^ m5) << 5) | ((b6 ^ m6) << 6) | ((b7 ^ m7) << 7);
        buf[addr] = out;
    }
}

static uint32_t byte_sum(const uint8_t* p, size_t n) {
    uint32_t s = 0;
    for (size_t i = 0; i < n; i++) s += p[i];
    return s;
}

static std::vector<uint8_t> read_file(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { fprintf(stderr, "Cannot open %s\n", path.c_str()); exit(1); }
    fseek(f, 0, SEEK_END);
    size_t sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::vector<uint8_t> v(sz);
    if (sz) fread(v.data(), 1, sz, f);
    fclose(f);
    return v;
}

static void write_file(const std::string& path, const std::vector<uint8_t>& v) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) { fprintf(stderr, "Cannot write %s\n", path.c_str()); exit(1); }
    if (!v.empty()) fwrite(v.data(), 1, v.size(), f);
    fclose(f);
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage:\n  %s --unpack PEACH.PC out_dir\n  %s --pack sec0.bin sec1.bin sec2_plain.bin out_PEACH.PC\n", argv[0], argv[0]);
        return 1;
    }
    std::string mode = argv[1];
    if (mode == "--unpack") {
        auto pc = read_file(argv[2]);
        std::string out_dir = argv[3];
        uint32_t hdr[5];
        memcpy(hdr, pc.data(), 20);
        uint32_t key = hdr[0];
        uint32_t total_chk = byte_sum(pc.data(), pc.size() - 4);
        uint32_t stored_chk;
        memcpy(&stored_chk, pc.data() + pc.size() - 4, 4);
        printf("PEACH.PC key=0x%08x total_chk=0x%08x stored=0x%08x match=%d\n",
               key, total_chk, stored_chk, total_chk == stored_chk);

        const char* names[3] = {"sec0_gfx.bin", "sec1_snd.bin", "sec2_cpu.bin"};
        for (int i = 0; i < 3; i++) {
            uint32_t off = hdr[2 + i] ^ key;
            Lzhuf lz;
            std::vector<uint8_t> dec;
            size_t comp_len = lz.Decode(pc.data() + off, pc.size() - off, dec);
            uint32_t sec_chk;
            memcpy(&sec_chk, pc.data() + off + comp_len, 4);
            uint32_t calc_chk = byte_sum(dec.data(), dec.size());
            printf("  sec%d: off=0x%x comp=%zu dec=%zu chk=0x%08x (stored=0x%08x) match=%d\n",
                   i, off, comp_len, dec.size(), calc_chk, sec_chk, calc_chk == sec_chk);
            if (i == 2) scramble_cpu_rom(dec);
            write_file(out_dir + "/" + names[i], dec);
        }
    } else if (mode == "--pack") {
        auto s0 = read_file(argv[2]);
        auto s1 = read_file(argv[3]);
        auto s2 = read_file(argv[4]);
        std::string out_pc = argv[5];

        // Scramble CPU ROM before compressing
        scramble_cpu_rom(s2);

        Lzhuf lz;
        std::vector<uint8_t> c0, c1, c2;
        printf("Compressing sec0 (%zu)...\n", s0.size()); lz.Encode(s0, c0);
        printf("Compressing sec1 (%zu)...\n", s1.size()); lz.Encode(s1, c1);
        printf("Compressing sec2 (%zu)...\n", s2.size()); lz.Encode(s2, c2);
        printf("Compressed sizes: c0=%zu c1=%zu c2=%zu\n", c0.size(), c1.size(), c2.size());

        std::vector<uint8_t> pc(0x400000, 0);
        uint32_t key = 0xd495d595;
        uint32_t off0 = 0x14;
        auto al4 = [](size_t n) -> uint32_t { return (uint32_t)((n + 3) & ~3); };
        uint32_t off1 = off0 + al4(c0.size()) + 4;
        uint32_t off2 = off1 + al4(c1.size()) + 4;
        uint32_t end_off = off2 + al4(c2.size()) + 4;
        if (end_off + 4 > pc.size()) {
            fprintf(stderr, "ERROR: packed size %u exceeds 4MB!\n", end_off);
            return 1;
        }

        uint32_t hdr[5] = { key, key ^ 0x400000, key ^ off0, key ^ off1, key ^ off2 };
        memcpy(pc.data(), hdr, 20);

        auto put_sec = [&](uint32_t off, const std::vector<uint8_t>& comp, const std::vector<uint8_t>& raw) {
            memcpy(pc.data() + off, comp.data(), comp.size());
            uint32_t chk = byte_sum(raw.data(), raw.size());
            memcpy(pc.data() + off + ((comp.size() + 3) & ~3), &chk, 4);
        };
        put_sec(off0, c0, s0);
        put_sec(off1, c1, s1);
        put_sec(off2, c2, s2);

        // Write exact 32-bit byte-sum checksum at last 4 bytes (0x3ffffc)
        uint32_t total_chk = byte_sum(pc.data(), pc.size() - 4);
        memcpy(pc.data() + pc.size() - 4, &total_chk, 4);
        write_file(out_pc, pc);
        printf("Packed %s (4MB), total_chk=0x%08x\n", out_pc.c_str(), total_chk);
    }
    return 0;
}
