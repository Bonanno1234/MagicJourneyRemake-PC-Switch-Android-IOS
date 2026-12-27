#import "PeachBridge.h"
#include <mutex>
#include <memory>
#include <vector>
#include <cstring>
#include "peach_core.h"

static std::mutex g_ios_mtx;
static std::unique_ptr<PeachCore> g_ios_core;

static void apply_hardware_action(PeachCore& c, int action_id) {
    switch (action_id) {
        case 0:   c.key_rows[0] &= ~0x01; break; // A
        case 1:   c.key_rows[1] &= ~0x01; break; // B
        case 2:   c.key_rows[2] &= ~0x01; break; // C
        case 3:   c.key_rows[3] &= ~0x01; break; // D
        case 4:   c.key_rows[0] &= ~0x02; break; // E
        case 5:   c.key_rows[1] &= ~0x02; break; // F
        case 6:   c.key_rows[2] &= ~0x02; break; // G
        case 7:   c.key_rows[3] &= ~0x02; break; // H
        case 8:   c.key_rows[0] &= ~0x04; break; // I
        case 9:   c.key_rows[1] &= ~0x04; break; // J
        case 10:  c.key_rows[2] &= ~0x04; break; // K
        case 11:  c.key_rows[3] &= ~0x04; break; // L
        case 12:  c.key_rows[3] &= ~0x08; break; // M
        case 13:  c.key_rows[2] &= ~0x08; break; // N
        case 14:  c.key_rows[1] &= ~0x10; break; // O
        case 15:  c.key_rows[2] &= ~0x10; break; // R
        case 200: c.key_rows[4] &= ~0x10; break; // LEFT
        case 201: c.key_rows[4] &= ~0x20; break; // RIGHT
        case 202: c.key_rows[1] &= ~0x08; break; // CANCEL
        case 203: c.key_rows[0] &= ~0x20; break; // START
        default: break;
    }
}

@implementation PeachBridge

+ (BOOL)initWithPcPath:(NSString *)pcPath datPath:(NSString *)datPath {
    std::lock_guard<std::mutex> lk(g_ios_mtx);
    g_ios_core = std::make_unique<PeachCore>();
    if (!g_ios_core->load_peach_pc(pcPath.UTF8String, datPath.UTF8String)) {
        g_ios_core.reset();
        return NO;
    }
    g_ios_core->mem[0xE00E] |= 0x01;
    g_ios_core->reset();
    // Skip ~2.5s Z80 power-on self-test silently
    for (int bf = 0; bf < 150; bf++) {
        g_ios_core->mem[0xE00E] |= 0x01;
        g_ios_core->run_frame();
    }
    for (auto& v : g_ios_core->voices) v.playing = false;
    g_ios_core->lp_prev = 0.0f;
    g_ios_core->palette_dirty = true;
    g_ios_core->update_rgba();
    return YES;
}

+ (void)stepFrameIntoRgba:(uint8_t *)outRgba
                 doorMask:(uint32_t)doorMask
                  bigMask:(uint32_t)bigMask
                sys1Clear:(uint8_t)sys1Clear
                sys2Clear:(uint8_t)sys2Clear {
    std::lock_guard<std::mutex> lk(g_ios_mtx);
    if (!g_ios_core || !g_ios_core->loaded) return;

    for (int i = 0; i < 5; i++) g_ios_core->key_rows[i] = 0xFF;
    g_ios_core->sys1 = (uint8_t)(0xFF & ~sys1Clear);
    g_ios_core->sys2 = (uint8_t)(0xFF & ~sys2Clear);

    for (int i = 0; i < 16; i++) {
        if (doorMask & (1u << i)) apply_hardware_action(*g_ios_core, i);
    }
    for (int q = 0; q < 4; q++) {
        if (bigMask & (1u << q)) apply_hardware_action(*g_ios_core, 200 + q);
    }

    g_ios_core->mem[0xE00E] |= 0x01;
    g_ios_core->run_frame();

    // PeachCore::rgba_fb is R,G,B,A in memory (little-endian 0xAABBGGRR),
    // which matches kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big directly!
    memcpy(outRgba, g_ios_core->rgba_fb, PeachCore::FB_W * PeachCore::FB_H * 4);
}

+ (void)mixAudioLeft:(float *)outLeft
               right:(float *)outRight
              frames:(int32_t)frames
              volume:(float)volume
               muted:(BOOL)muted {
    std::lock_guard<std::mutex> lk(g_ios_mtx);
    if (!g_ios_core || !g_ios_core->loaded || frames <= 0) {
        if (outLeft) memset(outLeft, 0, frames * sizeof(float));
        if (outRight) memset(outRight, 0, frames * sizeof(float));
        return;
    }
    static std::vector<int16_t> tmp;
    if ((int32_t)tmp.size() < frames * 2) tmp.resize(frames * 2);
    g_ios_core->mix_audio(tmp.data(), frames, volume, muted ? true : false);
    constexpr float INV = 1.0f / 32768.0f;
    for (int32_t i = 0; i < frames; i++) {
        float l = tmp[i * 2] * INV;
        float r = tmp[i * 2 + 1] * INV;
        if (outLeft) outLeft[i] = l;
        if (outRight) outRight[i] = r;
    }
}

+ (void)saveNvram {
    std::lock_guard<std::mutex> lk(g_ios_mtx);
    if (g_ios_core && g_ios_core->loaded) g_ios_core->save_nvram();
}

+ (void)shutdown {
    std::lock_guard<std::mutex> lk(g_ios_mtx);
    if (g_ios_core && g_ios_core->loaded) g_ios_core->save_nvram();
    g_ios_core.reset();
}

@end
