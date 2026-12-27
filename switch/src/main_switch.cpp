// ============================================================================
// Magic Journey / Tiên Đào Diễn Nghĩa — Native Nintendo Switch Port v1.9
// Remade by Bonano
//
// 100% pure libnx (zero external portlibs):
//   - 1280x720 linear RGBA8888 framebuffer (60fps VSync, Handheld + Docked)
//   - Native audout 48kHz stereo PCM (exact 735->800 linear resample per 60Hz frame)
//   - Joy-Con / Pro Controller (PadState) + Switch Touchscreen (HidTouchScreenState)
//   - Compile with -DLANG_EN for pure English (MagicJourney_EN.nro)
//   - Compile without -DLANG_EN for pure Vietnamese (TienDaoDienNghia_VI.nro)
// ============================================================================
#include "peach_core.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include <switch.h>
#include <sys/stat.h>
#include <malloc.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <array>
#include <unordered_map>
#include <algorithm>

static constexpr int WIN_W  = 1280;
static constexpr int WIN_H  = 720;
static constexpr int VIEW_X = 128;
static constexpr int VIEW_Y = 58;
static constexpr int VIEW_W = 1024;
static constexpr int VIEW_H = 550;

static inline uint32_t rgba32(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)a << 24);
}

struct Rect { int x, y, w, h; };

static const char* BET_LABELS[16] = {
    "A","B","C","D","E","F","G","H","I","J","K","L","O","P","Q","R"
};

#ifdef LANG_EN
static constexpr const char* MARQUEE_TITLE   = "MAGIC JOURNEY";
static constexpr const char* MARQUEE_SUB     = "Remastered by Bonano  •  Nintendo Switch";
static constexpr const char* BOOT_TOAST      = "Magic Journey • Remastered by Bonano";
static constexpr const char* TOAST_MUTED     = "Audio Muted";
static constexpr const char* TOAST_UNMUTED   = "Audio On";
static constexpr const char* SAVE_DIR_SDMC   = "sdmc:/switch/MagicJourney";
static constexpr const char* SAVE_DAT_SDMC   = "sdmc:/switch/MagicJourney/PEACH.DAT";
static constexpr const char* FALLBACK_ROM_SD = "sdmc:/switch/MagicJourney/PEACH.PC";
static constexpr const char* BIG_LABELS[4]   = { "LEFT (L)", "RIGHT (R)", "CANCEL (B)", "START / STOP (X)" };
static constexpr const char* LEFT_LEGEND[4]  = { "D-Pad: Select", "A: Place Bet", "B: Cancel", "X/+: Start" };
static constexpr const char* RIGHT_LEGEND[4] = { "L/R: Left/Right", "ZL: Coin", "ZR: Key In", "Touch: Direct" };
#else
static constexpr const char* MARQUEE_TITLE   = "TIÊN ĐÀO DIỄN NGHĨA";
static constexpr const char* MARQUEE_SUB     = "Bản làm lại bởi Bonano  •  Nintendo Switch";
static constexpr const char* BOOT_TOAST      = "Tiên Đào Diễn Nghĩa • Bản làm lại bởi Bonano";
static constexpr const char* TOAST_MUTED     = "Đã tắt âm thanh";
static constexpr const char* TOAST_UNMUTED   = "Đã bật âm thanh";
static constexpr const char* SAVE_DIR_SDMC   = "sdmc:/switch/TienDaoDienNghia";
static constexpr const char* SAVE_DAT_SDMC   = "sdmc:/switch/TienDaoDienNghia/PEACH.DAT";
static constexpr const char* FALLBACK_ROM_SD = "sdmc:/switch/TienDaoDienNghia/PEACH.PC";
static constexpr const char* BIG_LABELS[4]   = { "TRÁI (L)", "PHẢI (R)", "HỦY CƯỢC (B)", "BẮT ĐẦU / DỪNG (X)" };
static constexpr const char* LEFT_LEGEND[4]  = { "D-Pad: Chọn cửa", "A: Đặt cược", "B: Hủy cược", "X/+: Bắt đầu" };
static constexpr const char* RIGHT_LEGEND[4] = { "L/R: Trái/Phải", "ZL: Thả xu", "ZR: Nạp điểm", "Cảm ứng: Chạm" };
#endif

struct SideBtn {
    Rect rect;
    const char* key_hint;
    const char* label;
    int action_id; // 300=COIN, 301=KEYIN, 302=KEYOUT, 303=TEST, 401=MUTE, 402=EXIT
};

static const SideBtn SIDE_BTNS[6] = {
#ifdef LANG_EN
    {{ 10, 120, 108, 66 }, "ZL",   "COIN",     300},
    {{ 10, 206, 108, 66 }, "ZR",   "KEY IN",   301},
    {{ 10, 292, 108, 66 }, "Y",    "SETTINGS", 303},
    {{1162, 120, 108, 66}, "R3",   "KEY OUT",  302},
    {{1162, 206, 108, 66}, "L3",   "AUDIO",    401},
    {{1162, 292, 108, 66}, "EXIT", "EXIT",     402},
#else
    {{ 10, 120, 108, 66 }, "ZL",   "THẢ XU",   300},
    {{ 10, 206, 108, 66 }, "ZR",   "NẠP ĐIỂM", 301},
    {{ 10, 292, 108, 66 }, "Y",    "CÀI ĐẶT",  303},
    {{1162, 120, 108, 66}, "R3",   "RÚT ĐIỂM", 302},
    {{1162, 206, 108, 66}, "L3",   "ÂM THANH", 401},
    {{1162, 292, 108, 66}, "THOÁT","THOÁT",    402},
#endif
};

// ============================================================================
// Pure Software UTF-8 Font Renderer using stb_truetype (cached alpha bitmaps)
// ============================================================================
struct SoftFont {
    std::vector<uint8_t> ttf;
    stbtt_fontinfo info{};
    bool valid = false;

    struct CachedText {
        int w = 0, h = 0;
        std::vector<uint8_t> alpha;
    };
    std::unordered_map<std::string, CachedText> cache;

    bool load(const std::string& path) {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz <= 0) { fclose(f); return false; }
        ttf.resize((size_t)sz);
        fread(ttf.data(), 1, (size_t)sz, f);
        fclose(f);
        valid = stbtt_InitFont(&info, ttf.data(), stbtt_GetFontOffsetForIndex(ttf.data(), 0)) != 0;
        return valid;
    }

    static std::vector<uint32_t> utf8_decode(const std::string& s) {
        std::vector<uint32_t> out;
        size_t i = 0;
        while (i < s.size()) {
            uint8_t c = (uint8_t)s[i];
            if (c < 0x80) { out.push_back(c); i++; }
            else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
                out.push_back(((c & 0x1F) << 6) | ((uint8_t)s[i+1] & 0x3F)); i += 2;
            } else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) {
                out.push_back(((c & 0x0F) << 12) | (((uint8_t)s[i+1] & 0x3F) << 6) | ((uint8_t)s[i+2] & 0x3F)); i += 3;
            } else if ((c & 0xF8) == 0xF0 && i + 3 < s.size()) {
                out.push_back(((c & 0x07) << 18) | (((uint8_t)s[i+1] & 0x3F) << 12) | (((uint8_t)s[i+2] & 0x3F) << 6) | ((uint8_t)s[i+3] & 0x3F)); i += 4;
            } else { i++; }
        }
        return out;
    }

    const CachedText& get_bitmap(const std::string& text, int px_size) {
        std::string key = std::to_string(px_size) + "|" + text;
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;

        CachedText ct;
        if (valid && !text.empty()) {
            float scale = stbtt_ScaleForPixelHeight(&info, (float)px_size);
            int ascent, descent, lineGap;
            stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
            int baseline = (int)(ascent * scale + 0.5f);
            int h = (int)((ascent - descent) * scale + 4.5f);
            if (h < 2) h = 2;
            auto cps = utf8_decode(text);
            int total_w = 2;
            for (size_t i = 0; i < cps.size(); i++) {
                int adv, lsb;
                stbtt_GetCodepointHMetrics(&info, (int)cps[i], &adv, &lsb);
                total_w += (int)(adv * scale + 0.5f);
                if (i + 1 < cps.size())
                    total_w += (int)(stbtt_GetCodepointKernAdvance(&info, (int)cps[i], (int)cps[i+1]) * scale);
            }
            if (total_w < 2) total_w = 2;
            ct.w = total_w;
            ct.h = h;
            ct.alpha.assign((size_t)(total_w * h), 0);
            int pen_x = 1;
            for (size_t i = 0; i < cps.size(); i++) {
                int gw, gh, xoff, yoff;
                unsigned char* bmp = stbtt_GetCodepointBitmap(&info, 0, scale, (int)cps[i], &gw, &gh, &xoff, &yoff);
                if (bmp) {
                    for (int y = 0; y < gh; y++) {
                        int dy = baseline + yoff + y + 1;
                        if (dy < 0 || dy >= h) continue;
                        for (int x = 0; x < gw; x++) {
                            int dx = pen_x + xoff + x;
                            if (dx < 0 || dx >= total_w) continue;
                            uint8_t a = bmp[y * gw + x];
                            uint8_t& dst = ct.alpha[dy * total_w + dx];
                            if (a > dst) dst = a;
                        }
                    }
                    stbtt_FreeBitmap(bmp, nullptr);
                }
                int adv, lsb;
                stbtt_GetCodepointHMetrics(&info, (int)cps[i], &adv, &lsb);
                pen_x += (int)(adv * scale + 0.5f);
                if (i + 1 < cps.size())
                    pen_x += (int)(stbtt_GetCodepointKernAdvance(&info, (int)cps[i], (int)cps[i+1]) * scale);
            }
        }
        auto res = cache.emplace(key, std::move(ct));
        return res.first->second;
    }

    void draw_centered(uint32_t* fb, uint32_t stride_px, const std::string& text,
                       int cx, int y, int px_size, uint8_t r, uint8_t g, uint8_t b) {
        if (!valid || text.empty()) return;
        const CachedText& ct = get_bitmap(text, px_size);
        if (ct.w <= 0 || ct.h <= 0) return;
        int sx = cx - ct.w / 2;
        for (int row = 0; row < ct.h; row++) {
            int dy = y + row;
            if (dy < 0 || dy >= WIN_H) continue;
            uint32_t* dst_row = fb + dy * stride_px;
            const uint8_t* src_row = ct.alpha.data() + row * ct.w;
            for (int col = 0; col < ct.w; col++) {
                uint8_t a = src_row[col];
                if (a < 8) continue;
                int dx = sx + col;
                if (dx < 0 || dx >= WIN_W) continue;
                if (a >= 248) {
                    dst_row[dx] = rgba32(r, g, b, 255);
                } else {
                    uint32_t bg = dst_row[dx];
                    uint32_t br = bg & 0xFF, bgc = (bg >> 8) & 0xFF, bb = (bg >> 16) & 0xFF;
                    uint32_t ia = 255 - a;
                    uint8_t nr = (uint8_t)((r * a + br * ia) >> 8);
                    uint8_t ng = (uint8_t)((g * a + bgc * ia) >> 8);
                    uint8_t nb = (uint8_t)((b * a + bb * ia) >> 8);
                    dst_row[dx] = rgba32(nr, ng, nb, 255);
                }
            }
        }
    }
};

static inline void fill_rect(uint32_t* fb, uint32_t stride_px, Rect r, uint32_t col) {
    int x0 = std::max(0, r.x), y0 = std::max(0, r.y);
    int x1 = std::min(WIN_W, r.x + r.w), y1 = std::min(WIN_H, r.y + r.h);
    for (int y = y0; y < y1; y++) {
        uint32_t* row = fb + y * stride_px;
        for (int x = x0; x < x1; x++) row[x] = col;
    }
}

static inline void draw_border(uint32_t* fb, uint32_t stride_px, Rect r, uint32_t col) {
    fill_rect(fb, stride_px, {r.x, r.y, r.w, 1}, col);
    fill_rect(fb, stride_px, {r.x, r.y + r.h - 1, r.w, 1}, col);
    fill_rect(fb, stride_px, {r.x, r.y, 1, r.h}, col);
    fill_rect(fb, stride_px, {r.x + r.w - 1, r.y, 1, r.h}, col);
}

static Rect get_bottom_bet_rect(int idx) {
    static const int group_x[4] = { 10, 135, 260, 385 };
    int x = VIEW_X + (group_x[idx / 4] + (idx % 4) * 30) * 2;
    return Rect{ x, 614, 54, 38 };
}

static Rect get_screen_bet_rect(int idx) {
    static const int group_x[4] = { 10, 135, 260, 385 };
    return Rect{ VIEW_X + (group_x[idx / 4] + (idx % 4) * 30) * 2, VIEW_Y + 150 * 2, 26 * 2, 52 * 2 };
}

static Rect get_big_btn_rect(int q) {
    return Rect{ VIEW_X + 12 + q * 252, 658, 244, 52 };
}

static inline uint64_t now_ms() {
    return armTicksToNs(armGetSystemTick()) / 1000000ULL;
}

struct SwitchApp {
    PeachCore core;
    SoftFont font;
    bool muted = false;
    float volume = 0.88f;

    int selected_door = 0;
    std::array<bool, 26> active_now{};

    int touch_action = -1;
    bool touch_down = false;
    uint64_t touch_min_until = 0;

    uint64_t pulse_sys1_until = 0;
    uint8_t  pulse_sys1_mask = 0;
    uint64_t pulse_sys2_until = 0;
    uint8_t  pulse_sys2_mask = 0;

    uint64_t nav_next_ms = 0;
    int nav_last_dir = 0;

    std::string toast_msg;
    uint64_t toast_until = 0;
    bool running = true;
};

static void show_toast(SwitchApp& app, const std::string& msg, uint64_t ms = 1800) {
    app.toast_msg = msg;
    app.toast_until = now_ms() + ms;
}

static void apply_hardware_action(PeachCore& c, int action_id) {
    switch (action_id) {
        case 0:   c.key_rows[0] &= ~0x01; break;
        case 1:   c.key_rows[1] &= ~0x01; break;
        case 2:   c.key_rows[2] &= ~0x01; break;
        case 3:   c.key_rows[3] &= ~0x01; break;
        case 4:   c.key_rows[0] &= ~0x02; break;
        case 5:   c.key_rows[1] &= ~0x02; break;
        case 6:   c.key_rows[2] &= ~0x02; break;
        case 7:   c.key_rows[3] &= ~0x02; break;
        case 8:   c.key_rows[0] &= ~0x04; break;
        case 9:   c.key_rows[1] &= ~0x04; break;
        case 10:  c.key_rows[2] &= ~0x04; break;
        case 11:  c.key_rows[3] &= ~0x04; break;
        case 12:  c.key_rows[3] &= ~0x08; break;
        case 13:  c.key_rows[2] &= ~0x08; break;
        case 14:  c.key_rows[1] &= ~0x10; break;
        case 15:  c.key_rows[2] &= ~0x10; break;
        case 200: c.key_rows[4] &= ~0x10; break;
        case 201: c.key_rows[4] &= ~0x20; break;
        case 202: c.key_rows[1] &= ~0x08; break;
        case 203: c.key_rows[0] &= ~0x20; break;
        default: break;
    }
}

static int action_to_visual_slot(int action_id) {
    if (action_id >= 0 && action_id < 16) return action_id;
    if (action_id >= 200 && action_id <= 203) return 16 + (action_id - 200);
    if (action_id == 300) return 20;
    if (action_id == 301) return 21;
    if (action_id == 302) return 22;
    if (action_id == 303) return 23;
    if (action_id == 401) return 24;
    if (action_id == 402) return 25;
    return -1;
}

static void trigger_side_action(SwitchApp& app, int action_id) {
    uint64_t now = now_ms();
    if (action_id == 300) {
        app.pulse_sys1_mask = 0x10; app.pulse_sys1_until = now + 110;
    } else if (action_id == 301) {
        app.pulse_sys2_mask = 0x10; app.pulse_sys2_until = now + 110;
    } else if (action_id == 302) {
        app.pulse_sys2_mask = 0x20; app.pulse_sys2_until = now + 110;
    } else if (action_id == 303) {
        app.pulse_sys1_mask = 0x02; app.pulse_sys1_until = now + 120;
    } else if (action_id == 401) {
        app.muted = !app.muted;
        show_toast(app, app.muted ? TOAST_MUTED : TOAST_UNMUTED);
    } else if (action_id == 402) {
        app.running = false;
    }
}

static int hit_test_ui(int x, int y) {
    for (int i = 0; i < 6; i++) {
        const Rect& r = SIDE_BTNS[i].rect;
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return SIDE_BTNS[i].action_id;
    }
    for (int q = 0; q < 4; q++) {
        Rect r = get_big_btn_rect(q);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return 200 + q;
    }
    for (int i = 0; i < 16; i++) {
        Rect r = get_bottom_bet_rect(i);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return i;
    }
    for (int i = 0; i < 16; i++) {
        Rect r = get_screen_bet_rect(i);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return i;
    }
    if (y >= VIEW_Y + 512 && y < VIEW_Y + 550 && x >= VIEW_X + 18 && x < VIEW_X + 1006) {
        int q = (x - (VIEW_X + 18)) / 247;
        if (q >= 0 && q < 4) return 200 + q;
    }
    return -1;
}

static bool file_exists(const std::string& p) {
    FILE* f = fopen(p.c_str(), "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

static void render_frame(uint32_t* fb, uint32_t stride_px, SwitchApp& app) {
    // 1. Cabinet outer shell
    fill_rect(fb, stride_px, {0, 0, WIN_W, WIN_H}, rgba32(14, 17, 23));
    fill_rect(fb, stride_px, {4, 4, WIN_W - 8, WIN_H - 8}, rgba32(23, 33, 54));
    draw_border(fb, stride_px, {4, 4, WIN_W - 8, WIN_H - 8}, rgba32(43, 52, 69));

    // 2. Top Marquee
    fill_rect(fb, stride_px, {12, 6, WIN_W - 24, 46}, rgba32(14, 17, 23));
    draw_border(fb, stride_px, {12, 6, WIN_W - 24, 46}, rgba32(255, 210, 63));
    draw_border(fb, stride_px, {14, 8, WIN_W - 28, 42}, rgba32(34, 211, 238));
    app.font.draw_centered(fb, stride_px, MARQUEE_TITLE, WIN_W / 2, 9,  22, 255, 210, 63);
    app.font.draw_centered(fb, stride_px, MARQUEE_SUB,   WIN_W / 2, 33, 13, 235, 242, 252);

    // 3. Neon CRT Game Frame + 2x integer blit of 512x275 -> 1024x550
    fill_rect(fb, stride_px, {VIEW_X - 4, VIEW_Y - 4, VIEW_W + 8, VIEW_H + 8}, rgba32(14, 17, 23));
    draw_border(fb, stride_px, {VIEW_X - 4, VIEW_Y - 4, VIEW_W + 8, VIEW_H + 8}, rgba32(34, 211, 238));
    draw_border(fb, stride_px, {VIEW_X - 2, VIEW_Y - 2, VIEW_W + 4, VIEW_H + 4}, rgba32(255, 210, 63));

    const uint32_t* src = app.core.rgba_fb;
    for (int y = 0; y < PeachCore::FB_H; y++) {
        const uint32_t* srow = src + y * PeachCore::FB_W;
        uint32_t* drow0 = fb + (VIEW_Y + y * 2) * stride_px + VIEW_X;
        uint32_t* drow1 = drow0 + stride_px;
        for (int x = 0; x < PeachCore::FB_W; x++) {
            uint32_t px = srow[x];
            drow0[x * 2]     = px;
            drow0[x * 2 + 1] = px;
            drow1[x * 2]     = px;
            drow1[x * 2 + 1] = px;
        }
    }

    // Highlight selected door inside viewport
    Rect sel_scr = get_screen_bet_rect(app.selected_door);
    uint32_t sel_col = app.active_now[app.selected_door] ? rgba32(34, 211, 238) : rgba32(255, 210, 63);
    draw_border(fb, stride_px, {sel_scr.x - 2, sel_scr.y - 2, sel_scr.w + 4, sel_scr.h + 4}, sel_col);
    draw_border(fb, stride_px, {sel_scr.x - 1, sel_scr.y - 1, sel_scr.w + 2, sel_scr.h + 2}, sel_col);

    // 4. Side Arcade Control Buttons
    for (int i = 0; i < 6; i++) {
        const SideBtn& sb = SIDE_BTNS[i];
        int slot = action_to_visual_slot(sb.action_id);
        bool pressed = (slot >= 0 && app.active_now[slot]);
        Rect r = sb.rect;
        if (pressed) r.y += 2;
        uint32_t bg = pressed ? rgba32(34, 211, 238) : rgba32(14, 17, 23);
        uint32_t bd = pressed ? rgba32(255, 210, 63) : rgba32(56, 70, 96);
        fill_rect(fb, stride_px, r, bg);
        draw_border(fb, stride_px, r, bd);
        if (!pressed) fill_rect(fb, stride_px, {r.x + 1, r.y + 1, r.w - 2, 24}, rgba32(36, 46, 66));
        if (pressed) {
            app.font.draw_centered(fb, stride_px, sb.key_hint, r.x + r.w / 2, r.y + 5,  14, 14, 17, 23);
            app.font.draw_centered(fb, stride_px, sb.label,    r.x + r.w / 2, r.y + 36, 14, 14, 17, 23);
        } else {
            app.font.draw_centered(fb, stride_px, sb.key_hint, r.x + r.w / 2, r.y + 5,  14, 255, 210, 63);
            app.font.draw_centered(fb, stride_px, sb.label,    r.x + r.w / 2, r.y + 36, 14, 240, 246, 252);
        }
    }

    for (int i = 0; i < 4; i++) {
        app.font.draw_centered(fb, stride_px, LEFT_LEGEND[i],  64,   400 + i * 26, 12, 180, 195, 215);
        app.font.draw_centered(fb, stride_px, RIGHT_LEGEND[i], 1216, 400 + i * 26, 12, 180, 195, 215);
    }

    // 5. Bottom 16 Bet Doors
    for (int i = 0; i < 16; i++) {
        Rect r = get_bottom_bet_rect(i);
        bool sel = (i == app.selected_door);
        bool prs = app.active_now[i];
        if (prs) r.y += 2;
        uint32_t bg = prs ? rgba32(34, 211, 238) : (sel ? rgba32(55, 72, 108) : rgba32(28, 37, 56));
        uint32_t bd = prs ? rgba32(255, 255, 255) : (sel ? rgba32(255, 210, 63) : rgba32(75, 90, 120));
        fill_rect(fb, stride_px, r, bg);
        draw_border(fb, stride_px, r, bd);
        if (sel && !prs) draw_border(fb, stride_px, {r.x + 1, r.y + 1, r.w - 2, r.h - 2}, bd);
        uint8_t fr = prs ? 14 : (sel ? 255 : 225);
        uint8_t fg = prs ? 17 : (sel ? 210 : 232);
        uint8_t fb_c = prs ? 23 : (sel ? 63 : 245);
        app.font.draw_centered(fb, stride_px, BET_LABELS[i], r.x + r.w / 2, r.y + 9, 18, fr, fg, fb_c);
    }

    // 6. Bottom 4 Big Arcade Buttons
    for (int q = 0; q < 4; q++) {
        Rect r = get_big_btn_rect(q);
        bool prs = app.active_now[16 + q];
        if (prs) r.y += 2;
        uint32_t bg = prs
            ? (q == 3 ? rgba32(255, 210, 63) : rgba32(34, 211, 238))
            : (q == 3 ? rgba32(36, 78, 62)   : rgba32(30, 42, 68));
        uint32_t bd = prs
            ? rgba32(255, 255, 255)
            : (q == 3 ? rgba32(255, 210, 63) : rgba32(34, 211, 238));
        fill_rect(fb, stride_px, r, bg);
        draw_border(fb, stride_px, r, bd);
        if (prs) app.font.draw_centered(fb, stride_px, BIG_LABELS[q], r.x + r.w / 2, r.y + 16, 18, 14, 17, 23);
        else     app.font.draw_centered(fb, stride_px, BIG_LABELS[q], r.x + r.w / 2, r.y + 16, 18, 245, 248, 252);
    }

    // 7. Toast notification
    if (now_ms() < app.toast_until && !app.toast_msg.empty()) {
        Rect tr{ WIN_W / 2 - 210, VIEW_Y + 12, 420, 38 };
        fill_rect(fb, stride_px, tr, rgba32(14, 17, 23));
        draw_border(fb, stride_px, tr, rgba32(255, 210, 63));
        app.font.draw_centered(fb, stride_px, app.toast_msg, WIN_W / 2, tr.y + 9, 18, 255, 210, 63);
    }
}

// Fill one 800-sample (48kHz, 16.67ms) stereo audout buffer from 735-sample (44.1kHz) PeachCore mix
static void fill_audout_buffer(SwitchApp& app, AudioOutBuffer* abuf) {
    static int16_t src44[736 * 2];
    app.core.mix_audio(src44, 735, app.volume, app.muted);
    src44[735 * 2]     = src44[734 * 2];
    src44[735 * 2 + 1] = src44[734 * 2 + 1];

    int16_t* dst48 = reinterpret_cast<int16_t*>(abuf->buffer);
    // Exact linear resample 735 -> 800 (step = 735.0 / 800.0)
    for (int i = 0; i < 800; i++) {
        uint32_t fp = (uint32_t)((uint64_t)i * 735ULL * 65536ULL / 800ULL);
        uint32_t idx = fp >> 16;
        uint32_t frac = fp & 0xFFFF;
        int32_t l0 = src44[idx * 2],     l1 = src44[(idx + 1) * 2];
        int32_t r0 = src44[idx * 2 + 1], r1 = src44[(idx + 1) * 2 + 1];
        dst48[i * 2]     = (int16_t)(l0 + (((l1 - l0) * (int32_t)frac) >> 16));
        dst48[i * 2 + 1] = (int16_t)(r0 + (((r1 - r0) * (int32_t)frac) >> 16));
    }
    abuf->data_size = 800 * 4;
}

int main(int argc, char** argv) {
    romfsInit();
    mkdir("sdmc:/switch", 0777);
    mkdir(SAVE_DIR_SDMC, 0777);

    // Seed NVRAM from RomFS if not present on SD yet
    if (!file_exists(SAVE_DAT_SDMC)) {
        if (FILE* src_f = fopen("romfs:/peach_default.dat", "rb")) {
            if (FILE* dst_f = fopen(SAVE_DAT_SDMC, "wb")) {
                uint8_t buf[8192];
                size_t n = fread(buf, 1, sizeof(buf), src_f);
                if (n > 0) fwrite(buf, 1, n, dst_f);
                fclose(dst_f);
            }
            fclose(src_f);
        }
    }

    SwitchApp app;
    std::string rom_path = file_exists("romfs:/peach.pc") ? "romfs:/peach.pc" : FALLBACK_ROM_SD;
    if (!app.core.load_peach_pc(rom_path, SAVE_DAT_SDMC)) {
        romfsExit();
        return 1;
    }
    app.core.mem[0xE00E] |= 0x01;
    app.core.reset();
    // Skip ~2.5s Z80 power-on self-test silently so first displayed frame is the complete game screen
    for (int bf = 0; bf < 150; bf++) {
        app.core.mem[0xE00E] |= 0x01;
        app.core.run_frame();
    }
    for (auto& v : app.core.voices) v.playing = false;
    app.core.lp_prev = 0.0f;
    app.core.palette_dirty = true;
    app.core.update_rgba();
    app.font.load("romfs:/font_vi.ttf");

    // Video: 1280x720 RGBA8888 linear framebuffer
    NWindow* win = nwindowGetDefault();
    Framebuffer fb_obj;
    framebufferCreate(&fb_obj, win, WIN_W, WIN_H, PIXEL_FORMAT_RGBA_8888, 2);
    framebufferMakeLinear(&fb_obj);

    // Input: Joy-Con / Pro Controller + Touchscreen
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    hidInitializeTouchScreen();

    // Audio: Native 48kHz stereo audout with 4 ring buffers (66.7ms total)
    bool audio_ok = R_SUCCEEDED(audoutInitialize()) && R_SUCCEEDED(audoutStartAudioOut());
    constexpr int NUM_ABUFS = 4;
    AudioOutBuffer abufs[NUM_ABUFS]{};
    if (audio_ok) {
        for (int i = 0; i < NUM_ABUFS; i++) {
            abufs[i].next = nullptr;
            abufs[i].buffer = memalign(0x1000, 0x1000);
            abufs[i].buffer_size = 0x1000;
            abufs[i].data_size = 800 * 4;
            abufs[i].data_offset = 0;
            memset(abufs[i].buffer, 0, 0x1000);
            audoutAppendAudioOutBuffer(&abufs[i]);
        }
    }

    uint64_t last_save = now_ms();
    bool prev_touch = false;
    show_toast(app, BOOT_TOAST, 2500);

    while (app.running && appletMainLoop()) {
        padUpdate(&pad);
        uint64_t kDown = padGetButtonsDown(&pad);
        uint64_t kHeld = padGetButtons(&pad);
        HidAnalogStickState stick = padGetStickPos(&pad, 0);

        for (int i = 0; i < 5; i++) app.core.key_rows[i] = 0xFF;
        app.core.sys1 = 0xFF;
        app.core.sys2 = 0xFF;
        app.active_now.fill(false);

        auto press = [&](int act) {
            apply_hardware_action(app.core, act);
            int s = action_to_visual_slot(act);
            if (s >= 0 && s < (int)app.active_now.size()) app.active_now[s] = true;
        };

        uint64_t now = now_ms();

        // Exit combo: L + R + Plus + Minus
        if ((kHeld & HidNpadButton_L) && (kHeld & HidNpadButton_R) &&
            (kHeld & HidNpadButton_Plus) && (kHeld & HidNpadButton_Minus)) {
            app.running = false;
            break;
        }
        if (kDown & HidNpadButton_StickL) {
            trigger_side_action(app, 401);
        }

        // D-Pad & Left Stick door navigation
        int nav_dir = 0;
        if ((kHeld & HidNpadButton_Left)  || stick.x < -16000) nav_dir = 1;
        else if ((kHeld & HidNpadButton_Right) || stick.x > 16000) nav_dir = 2;
        else if ((kHeld & HidNpadButton_Up)    || stick.y > 16000) nav_dir = 3;
        else if ((kHeld & HidNpadButton_Down)  || stick.y < -16000) nav_dir = 4;

        if (nav_dir != 0) {
            if (nav_dir != app.nav_last_dir || now >= app.nav_next_ms) {
                if (nav_dir == 1) app.selected_door = (app.selected_door + 15) % 16;
                if (nav_dir == 2) app.selected_door = (app.selected_door + 1) % 16;
                if (nav_dir == 3) app.selected_door = (app.selected_door + 12) % 16;
                if (nav_dir == 4) app.selected_door = (app.selected_door + 4) % 16;
                app.nav_next_ms = now + (nav_dir != app.nav_last_dir ? 220 : 95);
                app.nav_last_dir = nav_dir;
            }
        } else {
            app.nav_last_dir = 0;
        }

        // Physical Switch Buttons
        if (kHeld & HidNpadButton_A) press(app.selected_door);
        if (kHeld & HidNpadButton_B) press(202);
        if ((kHeld & HidNpadButton_X) || (kHeld & HidNpadButton_Plus)) press(203);
        if (kHeld & HidNpadButton_Y) { app.core.sys1 &= ~0x02; app.active_now[23] = true; }
        if (kHeld & HidNpadButton_L) press(200);
        if (kHeld & HidNpadButton_R) press(201);
        if (kHeld & HidNpadButton_ZL) { app.core.sys1 &= ~0x10; app.active_now[20] = true; }
        if (kHeld & HidNpadButton_ZR) { app.core.sys2 &= ~0x10; app.active_now[21] = true; }
        if (kHeld & HidNpadButton_StickR) { app.core.sys2 &= ~0x20; app.active_now[22] = true; }

        // Touchscreen
        HidTouchScreenState tstate{};
        hidGetTouchScreenStates(&tstate, 1);
        if (tstate.count > 0) {
            int tx = (int)tstate.touches[0].x;
            int ty = (int)tstate.touches[0].y;
            if (!prev_touch) {
                int act = hit_test_ui(tx, ty);
                if (act >= 300) {
                    trigger_side_action(app, act);
                } else if (act >= 0) {
                    if (act < 16) app.selected_door = act;
                    app.touch_action = act;
                    app.touch_down = true;
                    app.touch_min_until = now + 90;
                }
            }
            prev_touch = true;
        } else {
            app.touch_down = false;
            prev_touch = false;
        }

        if (app.touch_action >= 0) {
            if (app.touch_down || now < app.touch_min_until) {
                if (app.touch_action < 204) press(app.touch_action);
            } else {
                app.touch_action = -1;
            }
        }

        if (now < app.pulse_sys1_until) {
            app.core.sys1 &= ~app.pulse_sys1_mask;
            if (app.pulse_sys1_mask & 0x10) app.active_now[20] = true;
            if (app.pulse_sys1_mask & 0x02) app.active_now[23] = true;
        }
        if (now < app.pulse_sys2_until) {
            app.core.sys2 &= ~app.pulse_sys2_mask;
            if (app.pulse_sys2_mask & 0x10) app.active_now[21] = true;
            if (app.pulse_sys2_mask & 0x20) app.active_now[22] = true;
        }

        // Emulate 1 Z80 frame
        app.core.mem[0xE00E] |= 0x01;
        app.core.run_frame();

        // Feed any released audout buffers
        if (audio_ok) {
            AudioOutBuffer* rel = nullptr;
            u32 rel_count = 0;
            while (R_SUCCEEDED(audoutGetReleasedAudioOutBuffer(&rel, &rel_count)) && rel != nullptr && rel_count > 0) {
                fill_audout_buffer(app, rel);
                audoutAppendAudioOutBuffer(rel);
                rel = nullptr;
            }
        }

        // Render & Present (VSync 60fps)
        u32 stride_bytes = 0;
        uint32_t* fb_ptr = reinterpret_cast<uint32_t*>(framebufferBegin(&fb_obj, &stride_bytes));
        if (fb_ptr) {
            render_frame(fb_ptr, stride_bytes / 4, app);
            framebufferEnd(&fb_obj);
        }

        if (now - last_save > 10000) {
            app.core.save_nvram();
            last_save = now;
        }
    }

    app.core.save_nvram();
    if (audio_ok) {
        audoutStopAudioOut();
        audoutExit();
        for (int i = 0; i < NUM_ABUFS; i++) free(abufs[i].buffer);
    }
    framebufferClose(&fb_obj);
    romfsExit();
    return 0;
}
