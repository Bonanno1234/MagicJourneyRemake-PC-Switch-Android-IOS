#pragma once
#include <cstdint>
#include <string>
#include <vector>

extern "C" {
#include "z80.h"
}

struct OkiVoice {
    bool playing = false;
    uint32_t cur_addr = 0;
    uint32_t end_addr = 0;
    uint8_t nibble_hi = 0;
    int32_t signal = 0;
    int32_t step = 0;
    uint8_t volume = 0;
    uint32_t phase = 0;
};

struct PeachCore {
    static constexpr int FB_W = 512;
    static constexpr int FB_H = 275;
    static constexpr int AUDIO_RATE = 44100;

    z80 cpu{};
    std::vector<uint8_t> mem;     // 512 KB (0x80000): ROM + palette RAM (0x78000) + NVRAM (0xE000..0xFFFF)
    std::vector<uint8_t> gfx_rom; // 4 MB
    std::vector<uint8_t> snd_rom; // 512 KB

    uint8_t prot_ram[128]{};
    uint8_t prot_hi = 0x70;
    uint32_t prot_last_addr = 0x7000;
    uint32_t bank_offset = 0;

    uint8_t fb[2][FB_W * FB_H]{};
    int fb_idx = 1;
    uint32_t rgba_fb[FB_W * FB_H]{};
    uint32_t palette[256]{};
    bool palette_dirty = true;

    // I/O registers
    uint8_t port_180 = 0xFF;
    uint8_t port_200 = 0xFF;
    uint8_t port_380 = 0;
    uint8_t sys1 = 0xFF;
    uint8_t sys2 = 0xFF;
    uint8_t key_rows[5] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t dip[4] = {0x3F, 0x42, 0xF5, 0xFF}; // Exact PEACH.EXE 0x404090 default (16-button panel mode!)

    // OKI MSM6295 ADPCM
    OkiVoice voices[4]{};
    int oki_cmd = -1;
    uint32_t oki_bank = 0;
    uint32_t oki_rate_step = 0; // fixed-point 16.16 step per output sample
    float lp_prev = 0.0f;

    std::string dat_path;
    bool loaded = false;

    bool load_peach_pc(const std::string& pc_path, const std::string& nvram_path);
    void reset();
    void save_nvram();
    void run_frame();
    void mix_audio(int16_t* out_stereo, int num_frames, float volume, bool muted);
    void update_rgba();

    bool save_state(const std::string& path);
    bool load_state(const std::string& path);

    // Internal callbacks
    uint8_t mem_read(uint16_t addr);
    void mem_write(uint16_t addr, uint8_t val);
    uint8_t port_in(uint16_t port);
    void port_out(uint16_t port, uint8_t val);
    void do_blitter();
    void oki_write(uint8_t val);
    uint8_t oki_status() const;
};
