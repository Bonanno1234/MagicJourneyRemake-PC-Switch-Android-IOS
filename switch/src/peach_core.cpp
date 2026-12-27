#include "peach_core.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>

namespace {
// Exact LZHUF decoder matching PEACH.EXE
constexpr int N = 4096, F = 60, THRESHOLD = 2;
constexpr int N_CHAR = 256 - THRESHOLD + F;
constexpr int T = N_CHAR * 2 - 1;
constexpr int R = T - 1;
constexpr int MAX_FREQ = 0x8000;

const uint8_t d_code[256] = {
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
const uint8_t d_len[256] = {
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3, 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4, 4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
    4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4, 5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,
    5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5, 5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,
    5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5, 6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
    6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7, 7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7, 8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8
};

struct LzhufDec {
    uint8_t text_buf[N + F - 1];
    uint16_t freq[T + 1];
    int prnt[T + N_CHAR], son[T];
    uint16_t getbuf = 0;
    uint8_t getlen = 0;
    const uint8_t* ptr = nullptr;
    size_t pos = 0, len = 0;

    void StartHuff() {
        for (int i = 0; i < N_CHAR; i++) { freq[i] = 1; son[i] = i + T; prnt[i + T] = i; }
        int i = 0, j = N_CHAR;
        while (j <= R) { freq[j] = freq[i] + freq[i + 1]; son[j] = i; prnt[i] = prnt[i + 1] = j; i += 2; j++; }
        freq[T] = 0xffff; prnt[R] = 0;
    }
    void reconst() {
        int j = 0;
        for (int i = 0; i < T; i++) if (son[i] >= T) { freq[j] = (freq[i] + 1) / 2; son[j] = son[i]; j++; }
        for (int i = 0, k = N_CHAR; k < T; i += 2, k++) {
            uint16_t f = freq[k] = freq[i] + freq[i + 1];
            for (j = k - 1; f < freq[j]; j--);
            j++;
            memmove(&freq[j + 1], &freq[j], (k - j) * sizeof(uint16_t));
            freq[j] = f;
            memmove(&son[j + 1], &son[j], (k - j) * sizeof(int));
            son[j] = i;
        }
        for (int i = 0; i < T; i++) { int k = son[i]; if (k >= T) prnt[k] = i; else prnt[k] = prnt[k + 1] = i; }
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
                freq[c] = freq[l]; freq[l] = k;
                int i = son[c]; prnt[i] = l; if (i < T) prnt[i + 1] = l;
                int j = son[l]; son[l] = i; prnt[j] = c; if (j < T) prnt[j + 1] = c;
                son[c] = j; c = l;
            }
        } while ((c = prnt[c]) != 0);
    }
    int GetBit() {
        while (getlen <= 8) {
            uint8_t b = (pos < len) ? ptr[pos++] : 0;
            getbuf |= (uint16_t)b << (8 - getlen);
            getlen += 8;
        }
        int i = (getbuf & 0x8000) ? 1 : 0;
        getbuf <<= 1; getlen--;
        return i;
    }
    int GetByte() {
        while (getlen <= 8) {
            uint8_t b = (pos < len) ? ptr[pos++] : 0;
            getbuf |= (uint16_t)b << (8 - getlen);
            getlen += 8;
        }
        int i = getbuf >> 8;
        getbuf <<= 8; getlen -= 8;
        return i & 0xff;
    }
    void decode(const uint8_t* src, size_t src_max, std::vector<uint8_t>& dst) {
        ptr = src; pos = 4; len = src_max; getbuf = 0; getlen = 0;
        uint32_t textsize = (uint32_t)src[0] | ((uint32_t)src[1] << 8) | ((uint32_t)src[2] << 16) | ((uint32_t)src[3] << 24);
        dst.clear(); dst.reserve(textsize);
        StartHuff();
        memset(text_buf, ' ', N - F);
        int r = N - F;
        uint32_t count = 0;
        while (count < textsize) {
            int c = son[R];
            while (c < T) { c += GetBit(); c = son[c]; }
            c -= T; update(c);
            if (c < 256) {
                dst.push_back((uint8_t)c);
                text_buf[r++] = (uint8_t)c;
                r &= (N - 1);
                count++;
            } else {
                int i = GetByte();
                int p = ((int)d_code[i] << 6);
                int j = d_len[i] - 2;
                while (j--) i = (i << 1) + GetBit();
                int dp = (r - (p | (i & 0x3f)) - 1) & (N - 1);
                int ml = c - 255 + THRESHOLD;
                for (int k = 0; k < ml && count < textsize; k++) {
                    uint8_t ch = text_buf[(dp + k) & (N - 1)];
                    dst.push_back(ch);
                    text_buf[r++] = ch;
                    r &= (N - 1);
                    count++;
                }
            }
        }
    }
};

void descramble_cpu(uint8_t* buf, size_t sz) {
    for (size_t addr = 0; addr < sz; addr++) {
        uint8_t a[20];
        for (int i = 0; i < 20; i++) a[i] = (addr >> i) & 1;
        uint8_t d = buf[addr];
        uint8_t m0 = ((a[14] & a[7]) | a[11] | a[13]) & 1;
        uint8_t m1 = ((~(a[8] & a[11])) | a[0] | a[14]) & 1;
        uint8_t m2 = (((a[12] | a[9]) & a[2]) & a[6]) & 1;
        uint8_t m3 = ((~(a[6] & a[9])) & (a[5] | a[7]) & a[12]) & 1;
        uint8_t m4 = ((~(a[2] & a[14])) | a[10] | a[1] | a[3]) & 1;
        uint8_t m5 = (~((a[10] ^ a[9]) & (a[3] ^ a[6]))) & 1;
        uint8_t m6 = (~((~(a[1] & a[2])) & (a[9] ^ a[7]))) & 1;
        uint8_t m7 = (~((~(a[4] | a[11])) | (~(a[2] & a[9])) | a[10])) & 1;
        uint8_t mask = (m0) | (m1 << 1) | (m2 << 2) | (m3 << 3) | (m4 << 4) | (m5 << 5) | (m6 << 6) | (m7 << 7);
        buf[addr] = d ^ mask;
    }
}

const uint8_t RGB5_TO_8[32] = {
    0, 8, 16, 24, 32, 41, 49, 57, 65, 74, 82, 90, 98, 106, 115, 123,
    131, 139, 148, 156, 164, 172, 180, 189, 197, 205, 213, 222, 230, 238, 246, 255
};

// Standard OKI MSM6295 ADPCM tables
const int OKI_STEP_ADJ[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
const int OKI_STEP_SIZE[49] = {
    16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
    73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253,
    279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876,
    963, 1060, 1166, 1282, 1411, 1552
};
const float OKI_VOL[16] = {
    1.0f, 0.707f, 0.50f, 0.354f, 0.25f, 0.177f, 0.125f, 0.088f, 0.0625f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
};

uint8_t cb_read_byte(void* ud, uint16_t addr) { return static_cast<PeachCore*>(ud)->mem_read(addr); }
void cb_write_byte(void* ud, uint16_t addr, uint8_t val) { static_cast<PeachCore*>(ud)->mem_write(addr, val); }
uint8_t cb_port_in(z80* z, uint8_t port) {
    uint16_t full = ((uint16_t)z->b << 8) | port;
    return static_cast<PeachCore*>(z->userdata)->port_in(full);
}
void cb_port_out(z80* z, uint8_t port, uint8_t val) {
    uint16_t full = ((uint16_t)z->b << 8) | port;
    static_cast<PeachCore*>(z->userdata)->port_out(full, val);
}
} // namespace

bool PeachCore::load_peach_pc(const std::string& pc_path, const std::string& nvram_path) {
    FILE* f = fopen(pc_path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    size_t sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 24) { fclose(f); return false; }
    std::vector<uint8_t> pc(sz);
    fread(pc.data(), 1, sz, f);
    fclose(f);

    uint32_t hdr[5];
    memcpy(hdr, pc.data(), 20);
    uint32_t key = hdr[0];

    LzhufDec dec;
    std::vector<uint8_t> cpu_rom;
    std::vector<uint8_t> gfx_packed;
    dec.decode(pc.data() + (hdr[2] ^ key), sz - (hdr[2] ^ key), gfx_packed);
    // Unpack 16-bit LE words (3 pixels x 5-bit each) into 6 MB 8-bit pixel buffer (PEACH.EXE 0x40439f)
    size_t num_words = gfx_packed.size() / 2;
    gfx_rom.resize(num_words * 3);
    for (size_t i = 0; i < num_words; i++) {
        uint16_t w = (uint16_t)gfx_packed[i * 2] | ((uint16_t)gfx_packed[i * 2 + 1] << 8);
        gfx_rom[i * 3 + 0] = (uint8_t)(w & 0x1F);
        gfx_rom[i * 3 + 1] = (uint8_t)((w >> 5) & 0x1F);
        gfx_rom[i * 3 + 2] = (uint8_t)((w >> 10) & 0x1F);
    }
    dec.decode(pc.data() + (hdr[3] ^ key), sz - (hdr[3] ^ key), snd_rom);
    dec.decode(pc.data() + (hdr[4] ^ key), sz - (hdr[4] ^ key), cpu_rom);
    descramble_cpu(cpu_rom.data(), cpu_rom.size());

    mem.assign(0x80000, 0);
    memcpy(mem.data(), cpu_rom.data(), std::min(cpu_rom.size(), (size_t)0x40000));

    dat_path = nvram_path;
    FILE* nf = fopen(dat_path.c_str(), "rb");
    if (nf) {
        fread(mem.data() + 0xE000, 1, 0x2000, nf);
        fclose(nf);
    }
    // Always ensure Vietnamese mode bit 0 at 0xE00E is set
    mem[0xE00E] |= 0x01;

    loaded = true;
    reset();
    return true;
}

void PeachCore::reset() {
    z80_init(&cpu);
    cpu.userdata = this;
    cpu.read_byte = cb_read_byte;
    cpu.write_byte = cb_write_byte;
    cpu.port_in = cb_port_in;
    cpu.port_out = cb_port_out;

    memset(prot_ram, 0, sizeof(prot_ram));
    prot_hi = 0x70;
    prot_last_addr = 0x7000;
    bank_offset = 0;
    memset(fb, 0, sizeof(fb));
    fb_idx = 1;
    palette_dirty = true;
    port_180 = 0xFF;
    port_200 = 0xFF;
    port_380 = 0;
    for (auto& v : voices) v = OkiVoice{};
    oki_cmd = -1;
    oki_bank = 0;
    oki_rate_step = (uint32_t)(((1000000.0 / 165.0) / AUDIO_RATE) * 65536.0);
    lp_prev = 0.0f;
}

void PeachCore::save_nvram() {
    if (dat_path.empty() || mem.size() < 0x10000) return;
    FILE* f = fopen(dat_path.c_str(), "wb");
    if (f) {
        fwrite(mem.data() + 0xE000, 1, 0x2000, f);
        fclose(f);
    }
}

uint8_t PeachCore::mem_read(uint16_t addr) {
    if ((addr >> 8) == prot_hi && (addr & 0xFF) < 0x80) {
        return prot_ram[addr & 0x7F];
    }
    uint32_t full = addr;
    if (addr >= 0x8000 && addr < 0xE000) full += bank_offset;
    return mem[full & 0x7FFFF];
}

void PeachCore::mem_write(uint16_t addr, uint8_t val) {
    if ((addr >> 8) == prot_hi && (addr & 0xFF) < 0x80) {
        prot_last_addr = addr;
        prot_ram[addr & 0x7F] = val;
    }
    if (addr >= 0xFFF0) {
        if (addr == 0xFFFA) {
            val = (val & 0xEF) | (mem[0xFFFA] & 0x10);
        }
        mem[addr] = val;
        if (addr == 0xFFF9) {
            do_blitter();
        } else if (addr == 0xFFFB) {
            bank_offset = ((uint32_t)(val & 0x0F)) << 15;
        } else if (addr == 0xFFFC) {
            prot_hi = val;
            prot_last_addr = (prot_last_addr & 0xFF) | ((uint32_t)val << 8);
        }
        return;
    }
    if (addr >= 0xE000) {
        mem[addr] = val;
        return;
    }
    uint32_t full = addr;
    if (addr >= 0x8000) full += bank_offset;
    if (full >= 0x78000 && full < 0x80000) {
        mem[full] = val;
        palette_dirty = true;
    }
}

uint8_t PeachCore::port_in(uint16_t port) {
    uint16_t p = port & 0xFF80;
    if (p == 0x0080) {
        uint8_t r = 0xFF;
        if (!(port_200 & 0x01)) r = key_rows[0];
        else if (!(port_200 & 0x02)) r = key_rows[1];
        else if (!(port_200 & 0x04)) r = key_rows[2];
        else if (!(port_200 & 0x08)) r = key_rows[3];
        else if (!(port_200 & 0x10)) r = key_rows[4];
        else r = sys1;
        return r;
    }
    if (p == 0x0000) return sys1;
    if (p == 0x0100) return sys2;
    if (p == 0x0280) {
        if (!(port_180 & 0x80)) return dip[0];
        if (!(port_180 & 0x40)) return dip[1];
        if (!(port_180 & 0x20)) return dip[2];
        if (!(port_180 & 0x10)) return dip[3];
        return 0xFF;
    }
    if (p == 0x0300) return oki_status();
    return 0xFF;
}

void PeachCore::port_out(uint16_t port, uint8_t val) {
    if (port == 0x0201) {
        save_nvram();
        return;
    }
    uint16_t p = port & 0xFF80;
    if (p == 0x0180) {
        port_180 = (port_180 & 0x08) | (val & 0xF0) | (val & 0x07);
        if (val & 0x04) port_200 |= 0x80; else port_200 &= 0x7F;
    } else if (p == 0x0200) {
        port_200 = (port_200 & 0x80) | (val & 0x7F);
        oki_bank = (val & 0x20) ? 0x40000 : 0x00000;
        double rate = (val & 0x40) ? (1000000.0 / 132.0) : (1000000.0 / 165.0);
        oki_rate_step = (uint32_t)((rate / AUDIO_RATE) * 65536.0);
    } else if (p == 0x0300) {
        oki_write(val);
    } else if (p == 0x0380) {
        port_380 = val;
    }
}

void PeachCore::do_blitter() {
    int w = (mem[0xFFF0] + 1) * 3;
    int h = mem[0xFFF1] + 1;
    uint32_t src = ((uint32_t)mem[0xFFF2] | ((uint32_t)mem[0xFFF3] << 8) | ((uint32_t)mem[0xFFF4] << 16)) & 0x3FFFFF;
    src *= 3;
    uint8_t flags = mem[0xFFF5];
    int x = mem[0xFFF6] | ((mem[0xFFF7] & 0x07) << 8);
    if (x & 0x400) x |= ~0x3FF;
    int y = mem[0xFFF8] | ((mem[0xFFF7] & 0x18) << 5);
    if (y & 0x200) y |= ~0x1FF;

    uint8_t* dst_fb = fb[fb_idx & 1];

    if (flags & 0x10) {
        // Clear rectangle
        int x0 = std::max(0, x), y0 = std::max(0, y);
        int x1 = std::min(FB_W, x + w), y1 = std::min(FB_H, y + h);
        for (int yy = y0; yy < y1; yy++) {
            if (x1 > x0) memset(dst_fb + yy * FB_W + x0, 0, x1 - x0);
        }
        return;
    }

    uint8_t pal_or = (flags & 0x07) << 5;
    bool opaque = (flags & 0x08) != 0;
    size_t gfx_sz = gfx_rom.size();

    for (int row = 0; row < h; row++) {
        int dy = y + row;
        if (dy < 0 || dy >= FB_H) continue;
        uint32_t srow = src + (uint32_t)row * (uint32_t)w;
        uint8_t* drow = dst_fb + dy * FB_W;
        for (int col = 0; col < w; col++) {
            int dx = x + col;
            if (dx < 0 || dx >= FB_W) continue;
            uint32_t sidx = srow + (uint32_t)col;
            if (sidx >= gfx_sz) continue;
            uint8_t px = gfx_rom[sidx];
            if (opaque || px != 0) {
                drow[dx] = px | pal_or;
            }
        }
    }
}

void PeachCore::oki_write(uint8_t val) {
    if (oki_cmd != -1) {
        int ch_mask = (val >> 4) & 0x0F;
        uint8_t vol = val & 0x0F;
        int phrase = oki_cmd & 0x7F;
        oki_cmd = -1;
        uint32_t base = oki_bank;
        uint32_t hdr_off = base + phrase * 8;
        if (hdr_off + 6 <= snd_rom.size()) {
            uint32_t start = ((uint32_t)snd_rom[hdr_off] << 16) | ((uint32_t)snd_rom[hdr_off + 1] << 8) | snd_rom[hdr_off + 2];
            uint32_t stop  = ((uint32_t)snd_rom[hdr_off + 3] << 16) | ((uint32_t)snd_rom[hdr_off + 4] << 8) | snd_rom[hdr_off + 5];
            start &= 0x3FFFF; stop &= 0x3FFFF;
            for (int i = 0; i < 4; i++) {
                if (ch_mask & (1 << i)) {
                    voices[i].playing = (start < stop);
                    voices[i].cur_addr = base + start;
                    voices[i].end_addr = base + stop;
                    voices[i].nibble_hi = 1;
                    voices[i].signal = 0;
                    voices[i].step = 0;
                    voices[i].volume = vol;
                    voices[i].phase = 0;
                }
            }
        }
        return;
    }
    if (val & 0x80) {
        oki_cmd = val & 0x7F;
    } else {
        int stop_mask = (val >> 3) & 0x0F;
        for (int i = 0; i < 4; i++) {
            if (stop_mask & (1 << i)) voices[i].playing = false;
        }
    }
}

uint8_t PeachCore::oki_status() const {
    uint8_t st = 0xF0;
    for (int i = 0; i < 4; i++) {
        if (voices[i].playing) st |= (1 << i);
    }
    return st;
}

void PeachCore::run_frame() {
    if (!loaded) return;
    mem[0xE00E] |= 0x01; // VI
    // Double-buffer swap & VBlank flag (exact match to PEACH.EXE 0x405ff1)
    int disp_idx = mem[0xFFFA] & 1;
    mem[0xFFFA] = (mem[0xFFFA] & 0xEF) | (uint8_t)(disp_idx << 4);
    fb_idx = disp_idx ^ 1;

    // 16 slices per frame (~7,500 cycles each = 120,000 cycles/frame, exact match to PEACH.EXE 0x405c0e..0x40623a)
    // Slice 0: VBlank INT 0x46 (if mem[0xFFFA] & 0x04)
    // Slices 2, 6, 10, 14 ((slice & 3) == 2): Timer INT 0x42 (if mem[0xFFFA] & 0x02) -> scans all 5 key rows every frame!
    for (int slice = 0; slice < 16; slice++) {
        if (slice == 0 && (mem[0xFFFA] & 0x04)) z80_gen_int(&cpu, 0x46);
        if ((slice & 3) == 2 && (mem[0xFFFA] & 0x02)) z80_gen_int(&cpu, 0x42);
        unsigned long target = cpu.cyc + 7500;
        while (cpu.cyc < target) {
            z80_step(&cpu);
        }
    }
    update_rgba();
}

void PeachCore::update_rgba() {
    if (palette_dirty) {
        const uint8_t* pram = mem.data() + 0x78000;
        for (int i = 0; i < 256; i++) {
            uint16_t c = (uint16_t)pram[i * 2] | ((uint16_t)pram[i * 2 + 1] << 8);
            uint8_t r = RGB5_TO_8[c & 0x1F];
            uint8_t g = RGB5_TO_8[(c >> 5) & 0x1F];
            uint8_t b = RGB5_TO_8[(c >> 10) & 0x1F];
            palette[i] = 0xFF000000u | ((uint32_t)b << 16) | ((uint32_t)g << 8) | r;
        }
        palette_dirty = false;
    }
    const uint8_t* src = fb[(fb_idx ^ 1) & 1];
    for (int i = 0; i < FB_W * FB_H; i++) {
        rgba_fb[i] = palette[src[i]];
    }
}

void PeachCore::mix_audio(int16_t* out_stereo, int num_frames, float volume, bool muted) {
    for (int f = 0; f < num_frames; f++) {
        float mix = 0.0f;
        for (int c = 0; c < 4; c++) {
            auto& v = voices[c];
            if (!v.playing) continue;
            v.phase += oki_rate_step;
            while (v.phase >= 65536) {
                v.phase -= 65536;
                if (v.cur_addr >= v.end_addr || v.cur_addr >= snd_rom.size()) {
                    v.playing = false;
                    break;
                }
                uint8_t byte = snd_rom[v.cur_addr];
                uint8_t nib = v.nibble_hi ? (byte >> 4) : (byte & 0x0F);
                if (v.nibble_hi) v.nibble_hi = 0;
                else { v.nibble_hi = 1; v.cur_addr++; }

                int ss = OKI_STEP_SIZE[v.step];
                int diff = ss >> 3;
                if (nib & 1) diff += ss >> 2;
                if (nib & 2) diff += ss >> 1;
                if (nib & 4) diff += ss;
                if (nib & 8) diff = -diff;
                v.signal = std::clamp(v.signal + diff, -2048, 2047);
                v.step = std::clamp(v.step + OKI_STEP_ADJ[nib & 7], 0, 48);
            }
            if (v.playing) {
                mix += (v.signal / 2048.0f) * OKI_VOL[v.volume & 0x0F];
            }
        }
        // Gentle 1-pole low-pass filter to remove ADPCM stair-stepping
        lp_prev += 0.35f * (mix - lp_prev);
        float s = muted ? 0.0f : std::clamp(lp_prev * volume * 0.55f, -1.0f, 1.0f);
        int16_t pcm = (int16_t)(s * 32767.0f);
        out_stereo[f * 2 + 0] = pcm;
        out_stereo[f * 2 + 1] = pcm;
    }
}

bool PeachCore::save_state(const std::string& path) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    const char magic[8] = {'P','C','H','S','T','A','T','1'};
    fwrite(magic, 1, 8, f);
    fwrite(&cpu, sizeof(z80), 1, f);
    fwrite(mem.data() + 0xE000, 1, 0x2000, f);   // NVRAM/RAM
    fwrite(mem.data() + 0x78000, 1, 0x8000, f);  // Palette RAM
    fwrite(prot_ram, 1, sizeof(prot_ram), f);
    fwrite(&prot_hi, 1, 1, f);
    fwrite(&prot_last_addr, sizeof(prot_last_addr), 1, f);
    fwrite(&bank_offset, sizeof(bank_offset), 1, f);
    fwrite(fb, 1, sizeof(fb), f);
    fwrite(&fb_idx, sizeof(fb_idx), 1, f);
    fwrite(&port_180, 1, 1, f);
    fwrite(&port_200, 1, 1, f);
    fwrite(&port_380, 1, 1, f);
    fwrite(dip, 1, 4, f);
    fwrite(voices, sizeof(voices), 1, f);
    fwrite(&oki_cmd, sizeof(oki_cmd), 1, f);
    fwrite(&oki_bank, sizeof(oki_bank), 1, f);
    fwrite(&oki_rate_step, sizeof(oki_rate_step), 1, f);
    fclose(f);
    return true;
}

bool PeachCore::load_state(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    char magic[8]{};
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, "PCHSTAT1", 8) != 0) {
        fclose(f); return false;
    }
    z80 loaded_cpu{};
    fread(&loaded_cpu, sizeof(z80), 1, f);
    cpu = loaded_cpu;
    cpu.userdata = this;
    cpu.read_byte = cb_read_byte;
    cpu.write_byte = cb_write_byte;
    cpu.port_in = cb_port_in;
    cpu.port_out = cb_port_out;

    fread(mem.data() + 0xE000, 1, 0x2000, f);
    fread(mem.data() + 0x78000, 1, 0x8000, f);
    fread(prot_ram, 1, sizeof(prot_ram), f);
    fread(&prot_hi, 1, 1, f);
    fread(&prot_last_addr, sizeof(prot_last_addr), 1, f);
    fread(&bank_offset, sizeof(bank_offset), 1, f);
    fread(fb, 1, sizeof(fb), f);
    fread(&fb_idx, sizeof(fb_idx), 1, f);
    fread(&port_180, 1, 1, f);
    fread(&port_200, 1, 1, f);
    fread(&port_380, 1, 1, f);
    fread(dip, 1, 4, f);
    fread(voices, sizeof(voices), 1, f);
    fread(&oki_cmd, sizeof(oki_cmd), 1, f);
    fread(&oki_bank, sizeof(oki_bank), 1, f);
    fread(&oki_rate_step, sizeof(oki_rate_step), 1, f);
    fclose(f);
    palette_dirty = true;
    update_rgba();
    return true;
}
