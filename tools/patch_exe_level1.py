#!/usr/bin/env python3
"""
Magic Journey (仙桃演義 / Tiên Đào Diễn Nghĩa) — Level 1 Binary Patcher v1.9
Remade by Bonano

Patches the original 2001 PC executable (PEACH.EXE) & NVRAM (PEACH.DAT) to:
  - Replace the 2001 fake IE5 browser border with a 640x480 Arcade Cabinet Bezel
  - Localize bottom 4 buttons (unpressed + pressed) and window strings (VI or EN)
  - Lock Z80 NVRAM 0xE00E bit 0 = 1 every frame (permanent VI/EN mode, zero CN)
  - Fix Alt+Tab instant exit & black screen via full DirectDraw 7 re-initialization
  - Disable the legacy F2 Boss Key
  - Map DirectInput hotkeys: F1 (Settings/Test), 9/Num9 (Coin), Enter/Space (Start),
    Left/Right Arrows, Backspace (Cancel), alongside native F8+F9, F8+F12, ESC
"""
import argparse
import os
import shutil
import struct
import subprocess
import tempfile
from PIL import Image, ImageDraw, ImageFont

LANG_CONFIG = {
    "vi": {
        "marquee_title": "TIÊN ĐÀO DIỄN NGHĨA",
        "marquee_sub": "Bản làm lại bởi Bonano",
        "left_keys": [("F1", "CÀI ĐẶT"), ("ENTER", "BẮT ĐẦU"), ("ESC", "THOÁT")],
        "right_keys": [("F8+F9", "NẠP"), ("F8+F12", "RÚT"), ("PHÍM 9", "THẢ XU")],
        "buttons_4": ["TRÁI", "PHẢI", "HỦY CƯỢC", "BẮT ĐẦU / DỪNG"],
        "exe_strings": [
            (0x3cf20, 17, b'Giai tri lanhmanh'),
            (0x3d0d4, 23, b'Dang khoi dong...      '),
            (0x3d3d3, 12, b'Viet Hoa v19'),
            (0x3d3e0, 11, b' - VietHoa '),
            (0x3d3ec,  8, b'Tien Dao'),
            (0x3d3f8, 13, b'TIEN DAO     '),
        ],
    },
    "en": {
        "marquee_title": "MAGIC JOURNEY",
        "marquee_sub": "Remastered by Bonano",
        "left_keys": [("F1", "SETTINGS"), ("ENTER", "START"), ("ESC", "EXIT")],
        "right_keys": [("F8+F9", "KEY IN"), ("F8+F12", "KEY OUT"), ("KEY 9", "COIN")],
        "buttons_4": ["LEFT", "RIGHT", "CANCEL", "START / STOP"],
        "exe_strings": [
            (0x3cf20, 17, b'Magic Journey En '),
            (0x3d0d4, 23, b'Loading Magic Journey..'),
            (0x3d3d3, 12, b'English v1.9'),
            (0x3d3e0, 11, b' - Remake  '),
            (0x3d3ec,  8, b'MAGIC J.'),
            (0x3d3f8, 13, b'MAGIC JOURNEY'),
        ],
    },
}

# Custom 8-Color Arcade Cabinet Palette at 0x3c130..0x3c150 (VA 0x43c130)
# Slots mapped via 0x43c150: idx 0..7 -> 0x00, 0x20, 0x40, 0x60, 0x80, 0xa0, 0xc0, 0xe0
ARCADE_PAL = [
    (0, 0, 0),         # idx 0 (0x00): game viewport cutout
    (14, 17, 23),      # idx 1 (0x20): obsidian black
    (43, 52, 69),      # idx 2 (0x40): gunmetal slate (also unpressed button text)
    (198, 207, 217),   # idx 3 (0x60): metallic silver (A..R & unpressed button face)
    (245, 248, 252),   # idx 4 (0x80): crisp white highlight & subtitle
    (34, 211, 238),    # idx 5 (0xa0): glowing arcade cyan LED accent
    (255, 210, 63),    # idx 6 (0xc0): arcade gold title & pressed button text
    (23, 33, 54),      # idx 7 (0xe0): deep midnight navy cabinet & pressed face
]


def rel32(src_va, dst_va, instr_len=5):
    return struct.pack('<i', dst_va - (src_va + instr_len))


def find_lzhuf_blob(explicit_path=None):
    candidates = [explicit_path] if explicit_path else []
    candidates += [
        os.path.join(os.path.dirname(__file__), 'lzhuf_blob'),
        os.path.join(os.path.dirname(__file__), 'lzhuf_blob.exe'),
        '/tmp/lzhuf_blob',
    ]
    for c in candidates:
        if c and os.path.isfile(c):
            return c
    raise FileNotFoundError("lzhuf_blob binary not found. Compile tools/lzhuf_blob.cpp first.")


def find_font(explicit_path=None):
    candidates = [explicit_path] if explicit_path else []
    candidates += [
        os.path.join(os.path.dirname(__file__), '..', 'assets', 'font_vi.ttf'),
        'assets/font_vi.ttf',
        'build/font_vi.ttf',
    ]
    for c in candidates:
        if c and os.path.isfile(c):
            return c
    raise FileNotFoundError("Font TTF not found (expected assets/font_vi.ttf or build/font_vi.ttf).")


def patch_edition(lang, orig_dir, out_dir, font_path, lzhuf_bin, pc_override=None):
    cfg = LANG_CONFIG[lang]
    os.makedirs(out_dir, exist_ok=True)

    with open(os.path.join(orig_dir, 'PEACH.EXE'), 'rb') as f:
        exe = bytearray(f.read())

    # 1. Write 8-color Arcade Cabinet Palette
    for i, (r, g, b) in enumerate(ARCADE_PAL):
        exe[0x3c130 + i*4 : 0x3c134 + i*4] = bytes([r, g, b, 0])

    # 2. Generate 640x480 Arcade Cabinet Bezel
    BW, BH = 640, 480
    bezel = Image.new('P', (BW, BH), 1)
    flat_pal = []
    for r, g, b in ARCADE_PAL:
        flat_pal.extend([r, g, b])
    flat_pal.extend([0, 0, 0] * (256 - len(ARCADE_PAL)))
    bezel.putpalette(flat_pal)
    d = ImageDraw.Draw(bezel)

    # Outer metallic cabinet shell
    d.rectangle([0, 0, BW-1, BH-1], fill=1)
    d.rectangle([2, 2, BW-3, BH-3], outline=2)
    d.rectangle([4, 4, BW-5, BH-5], fill=7, outline=1)

    # Top Arcade Marquee (y=8..82)
    d.rectangle([12, 8, BW-13, 82], fill=1, outline=6)
    d.rectangle([14, 10, BW-15, 80], fill=7, outline=5)
    d.rectangle([16, 12, BW-17, 78], fill=7, outline=2)

    for rx in (22, BW-25):
        for ry in (18, 70):
            d.rectangle([rx, ry, rx+3, ry+3], fill=3, outline=1)
            d.point((rx+1, ry+1), fill=4)

    font_title = ImageFont.truetype(font_path, 28)
    font_sub   = ImageFont.truetype(font_path, 12)
    font_key   = ImageFont.truetype(font_path, 10)
    font_lbl   = ImageFont.truetype(font_path, 9)

    def draw_text_crisp(canvas, text, cx, cy, font, fill_idx, shadow_idx=None, thresh=115):
        tmp = Image.new('L', (BW, BH), 0)
        td = ImageDraw.Draw(tmp)
        bbox = td.textbbox((0, 0), text, font=font)
        tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
        tx = int(cx - tw // 2 - bbox[0])
        ty = int(cy - th // 2 - bbox[1])
        td.text((tx, ty), text, fill=255, font=font)
        tpx = tmp.load()
        cpx = canvas.load()
        y0, y1 = max(0, ty - 2), min(BH, ty + th + 6)
        x0, x1 = max(0, tx - 2), min(BW, tx + tw + 6)
        if shadow_idx is not None:
            for y in range(y0, y1):
                for x in range(x0, x1):
                    if tpx[x, y] >= thresh and x+2 < BW and y+2 < BH:
                        cpx[x+2, y+2] = shadow_idx
        for y in range(y0, y1):
            for x in range(x0, x1):
                if tpx[x, y] >= thresh:
                    cpx[x, y] = fill_idx

    draw_text_crisp(bezel, cfg["marquee_title"], BW // 2, 34, font_title, fill_idx=6, shadow_idx=1)
    d.line([(130, 55), (BW - 131, 55)], fill=5)
    d.line([(160, 56), (BW - 161, 56)], fill=2)
    draw_text_crisp(bezel, cfg["marquee_sub"], BW // 2, 67, font_sub, fill_idx=4, shadow_idx=1)

    # Left & Right Arcade Pillars
    for px0, px1 in ((8, 56), (583, 631)):
        d.rectangle([px0, 90, px1, 473], fill=2, outline=1)
        d.rectangle([px0+2, 92, px1-2, 471], fill=7, outline=1)
        for sy in range(106, 206, 8):
            d.rectangle([px0+8, sy, px1-8, sy+3], fill=1)
            d.line([(px0+8, sy+4), (px1-8, sy+4)], fill=2)
        d.rectangle([px0+8, 224, px1-8, 227], fill=6)
        d.rectangle([px0+12, 231, px1-12, 232], fill=5)

    # Glowing neon CRT frame strips
    d.rectangle([58, 86, 61, 476], fill=1)
    d.line([(59, 88), (59, 475)], fill=5)
    d.line([(62, 88), (62, 475)], fill=6)
    d.line([(63, 89), (63, 474)], fill=1)

    d.rectangle([578, 86, 581, 476], fill=1)
    d.line([(576, 89), (576, 474)], fill=1)
    d.line([(577, 88), (577, 475)], fill=6)
    d.line([(580, 88), (580, 475)], fill=5)

    d.line([(62, 88), (577, 88)], fill=6)
    d.line([(63, 89), (576, 89)], fill=1)
    d.line([(63, 474), (576, 474)], fill=1)
    d.line([(62, 475), (577, 475)], fill=6)
    d.line([(59, 477), (580, 477)], fill=5)

    # Side shortcut keycaps
    for col_idx, items in enumerate((cfg["left_keys"], cfg["right_keys"])):
        bx0 = 10 if col_idx == 0 else 585
        bx1 = 54 if col_idx == 0 else 629
        cx = (bx0 + bx1) // 2
        for i, (k_txt, l_txt) in enumerate(items):
            by0 = 330 + i * 46
            by1 = by0 + 38
            d.rectangle([bx0, by0, bx1, by1], fill=1, outline=2)
            d.rectangle([bx0+1, by0+1, bx1-1, by0+18], fill=2)
            draw_text_crisp(bezel, k_txt, cx, by0 + 10, font_key, fill_idx=6, thresh=110)
            draw_text_crisp(bezel, l_txt, cx, by0 + 28, font_lbl, fill_idx=4, thresh=110)

    # Exact 512x384 game viewport cutout (index 0)
    d.rectangle([64, 90, 575, 473], fill=0)

    raw_bezel = struct.pack('<II', BW, BH) + bezel.tobytes()
    chk_bezel = sum(raw_bezel) & 0xFFFFFFFF
    with tempfile.TemporaryDirectory() as tmpd:
        raw_p = os.path.join(tmpd, 'bezel.raw')
        lzh_p = os.path.join(tmpd, 'bezel.lzh')
        with open(raw_p, 'wb') as f:
            f.write(raw_bezel)
        subprocess.run([lzhuf_bin, 'e', raw_p, lzh_p], check=True)
        with open(lzh_p, 'rb') as f:
            comp_bezel = f.read()

    # 4-byte align compressed stream before appending 4-byte checksum (matches 0x401530)
    pad = ((len(comp_bezel) + 3) & ~3) - len(comp_bezel)
    blob_bezel = comp_bezel + (b'\x00' * pad) + struct.pack('<I', chk_bezel)
    print(f"[{lang.upper()}] Arcade bezel compressed={len(comp_bezel)}B + pad={pad}B + 4B chk = {len(blob_bezel)}B (chk={hex(chk_bezel)})")

    assert len(blob_bezel) <= (0x365b4 - 0x33e60), "Bezel exceeds mode0 budget!"
    assert len(blob_bezel) <= (0x3ca80 - 0x39d28), "Bezel exceeds mode2 budget!"
    exe[0x33e60 : 0x33e60 + len(blob_bezel)] = blob_bezel
    exe[0x39d28 : 0x39d28 + len(blob_bezel)] = blob_bezel

    # 3. Patch Unpressed (0x16500 & 0x1cfd0) + Pressed (0x1ab80..0x2318c) Bottom 4 Buttons
    font_btn = ImageFont.truetype(font_path, 11)
    labels_4 = cfg["buttons_4"]

    def render_btn_pixels(label, bw, bh, face_val, text_val, shadow_val=None):
        buf = bytearray([face_val] * (bw * bh))
        img = Image.new('L', (bw, bh), 0)
        draw = ImageDraw.Draw(img)
        bbox = draw.textbbox((0, 0), label, font=font_btn)
        tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
        tx = (bw - tw) // 2 - bbox[0]
        ty = (bh - th) // 2 - bbox[1]
        draw.text((tx, ty), label, fill=255, font=font_btn)
        px = img.load()
        if shadow_val is not None:
            for y in range(bh - 1):
                for x in range(bw - 1):
                    if px[x, y] >= 120:
                        buf[(y + 1) * bw + (x + 1)] = shadow_val
        for y in range(bh):
            for x in range(bw):
                if px[x, y] >= 120:
                    buf[y * bw + x] = text_val
        return buf

    UNPRESSED_X = [11, 135, 259, 383]
    for bar_off in (0x16500, 0x1cfd0):
        for bx, label in zip(UNPRESSED_X, labels_4):
            pix = render_btn_pixels(label, 118, 16, face_val=0x60, text_val=0x40, shadow_val=0x80)
            for y in range(16):
                row_dst = bar_off + (16 + y) * 512 + bx
                exe[row_dst : row_dst + 118] = pix[y * 118 : (y + 1) * 118]

    PRESSED_OFFS = [
        0x1ab80, 0x1b494, 0x1bda8, 0x1c6bc,
        0x21650, 0x21f64, 0x22878, 0x2318c,
    ]
    W, H = 122, 18
    for idx, off in enumerate(PRESSED_OFFS):
        label = labels_4[idx % 4]
        for y in range(H):
            for x in range(W):
                exe[off + y * W + x] = 0xa0 if (y == 0 or y == H - 1 or x == 0 or x == W - 1) else 0xe0
        pix = render_btn_pixels(label, W - 4, H - 4, face_val=0xe0, text_val=0xc0, shadow_val=0x20)
        for y in range(H - 4):
            row_dst = off + (y + 2) * W + 2
            exe[row_dst : row_dst + (W - 4)] = pix[y * (W - 4) : (y + 1) * (W - 4)]

    # 4. Patch Window Title & Strings
    for off, max_len, new_b in cfg["exe_strings"]:
        assert len(new_b) <= max_len
        exe[off:off+max_len] = new_b.ljust(max_len, b'\x00')

    # 5. Binary Code Caves & Patches (.text VA 0x401000 -> raw 0x1000)
    # Helper (0x413a80): check_and_restore(eax = IDirectDrawSurface7*)
    helper_va = 0x413a80
    helper = bytearray()
    helper += bytes([0x85, 0xc0])                     # test eax, eax
    j_null = len(helper)
    helper += bytes([0x74, 0x00])                     # je done
    helper += bytes([0x56, 0x89, 0xc6])               # push esi; mov esi, eax
    helper += bytes([0x56, 0x8b, 0x06, 0xff, 0x50, 0x60])  # IsLost()
    helper += bytes([0x85, 0xc0])                     # test eax, eax
    j_ok = len(helper)
    helper += bytes([0x7d, 0x00])                     # jge done_pop
    helper += bytes([0x56, 0x8b, 0x06, 0xff, 0x50, 0x6c])  # Restore()
    helper[j_ok + 1] = len(helper) - (j_ok + 2)
    helper += bytes([0x5e])                           # pop esi
    helper[j_null + 1] = len(helper) - (j_null + 2)
    helper += bytes([0xc3])                           # ret

    # Cave 1 (0x413aa0): restore primary + backbuf[0..1] when primary->IsLost() < 0
    cave1_va = 0x413aa0
    cave1 = bytearray()
    cave1 += bytes([0xa1, 0x80, 0x43, 0xf1, 0x00])    # primary
    cave1 += bytes([0xe8]) + rel32(cave1_va + len(cave1), helper_va, 5)
    cave1 += bytes([0xa1, 0x40, 0x4a, 0xb1, 0x01])    # backbuf[0]
    cave1 += bytes([0xe8]) + rel32(cave1_va + len(cave1), helper_va, 5)
    cave1 += bytes([0xa1, 0x44, 0x4a, 0xb1, 0x01])    # backbuf[1]
    cave1 += bytes([0xe8]) + rel32(cave1_va + len(cave1), helper_va, 5)
    cave1 += bytes([0xc7, 0x05, 0x7c, 0x43, 0xf1, 0x00, 0x01, 0x00, 0x00, 0x00])  # palette_dirty = 1
    cave1 += bytes([0xc7, 0x05, 0x2c, 0xc1, 0x43, 0x00, 0x03, 0x00, 0x00, 0x00])  # border_redraw = 3
    cave1 += bytes([0xc3])

    # Cave 2 (0x413ae0): WM_ACTIVATEAPP hook — schedule 5-frame DDraw7 re-init on Alt+Tab back
    cave2_va = 0x413ae0
    cave2 = bytearray()
    cave2 += bytes([0x83, 0x7c, 0x24, 0x0c, 0x00])
    j_out = len(cave2)
    cave2 += bytes([0x74, 0x00])
    cave2 += bytes([0xc7, 0x05, 0x7c, 0x2b, 0x44, 0x00, 0x05, 0x00, 0x00, 0x00])
    j_end = len(cave2)
    cave2 += bytes([0xeb, 0x00])
    cave2[j_out + 1] = len(cave2) - (j_out + 2)
    cave2 += bytes([0xc7, 0x05, 0x7c, 0x2b, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00])
    cave2[j_end + 1] = len(cave2) - (j_end + 2)
    cave2 += bytes([0xe9]) + rel32(cave2_va + len(cave2), 0x40db92, 5)

    # Cave 3 (0x413b20): restore surfaces & re-attach palette before SetEntries
    cave3_va = 0x413b20
    cave3 = bytearray()
    cave3 += bytes([0xa1, 0x80, 0x43, 0xf1, 0x00])
    cave3 += bytes([0xe8]) + rel32(cave3_va + len(cave3), helper_va, 5)
    cave3 += bytes([0xa1, 0x40, 0x4a, 0xb1, 0x01])
    cave3 += bytes([0xe8]) + rel32(cave3_va + len(cave3), helper_va, 5)
    cave3 += bytes([0xa1, 0x44, 0x4a, 0xb1, 0x01])
    cave3 += bytes([0xe8]) + rel32(cave3_va + len(cave3), helper_va, 5)
    cave3 += bytes([0xa1, 0x80, 0x43, 0xf1, 0x00])
    cave3 += bytes([0x85, 0xc0])
    j_skip1 = len(cave3)
    cave3 += bytes([0x74, 0x00])
    cave3 += bytes([0x8b, 0x15, 0x2c, 0x4a, 0xb1, 0x01])
    cave3 += bytes([0x85, 0xd2])
    j_skip2 = len(cave3)
    cave3 += bytes([0x74, 0x00])
    cave3 += bytes([0x52, 0x50, 0x8b, 0x08, 0xff, 0x51, 0x7c])  # primary->SetPalette(pal)
    skip_target = len(cave3)
    cave3[j_skip1 + 1] = skip_target - (j_skip1 + 2)
    cave3[j_skip2 + 1] = skip_target - (j_skip2 + 2)
    cave3 += bytes([0xe9]) + rel32(cave3_va + len(cave3), 0x405750, 5)

    # Cave 4 (0x413b70): lock NVRAM 0xE00E bit 0 = 1 + Alt+Tab full DDraw7 re-init on render thread
    cave4_va = 0x413b70
    cave4 = bytearray()
    cave4 += bytes([0x80, 0x0d, 0xee, 0xbe, 0x45, 0x00, 0x01])  # or BYTE PTR ds:0x45beee, 1
    cave4 += bytes([0xa1, 0x7c, 0x2b, 0x44, 0x00])
    cave4 += bytes([0x85, 0xc0])
    j_done1 = len(cave4)
    cave4 += bytes([0x74, 0x00])
    cave4 += bytes([0x48])
    cave4 += bytes([0xa3, 0x7c, 0x2b, 0x44, 0x00])
    j_done2 = len(cave4)
    cave4 += bytes([0x75, 0x00])
    cave4 += bytes([0xe8]) + rel32(cave4_va + len(cave4), 0x404870, 5)
    cave4 += bytes([0xe8]) + rel32(cave4_va + len(cave4), 0x404500, 5)
    cave4 += bytes([0xc7, 0x05, 0x3c, 0xe4, 0xcc, 0x00, 0x00, 0x00, 0x00, 0x00])
    cave4 += bytes([0xc7, 0x05, 0x7c, 0x43, 0xf1, 0x00, 0x01, 0x00, 0x00, 0x00])
    cave4 += bytes([0xc7, 0x05, 0x2c, 0xc1, 0x43, 0x00, 0x03, 0x00, 0x00, 0x00])
    done_pos = len(cave4)
    cave4[j_done1 + 1] = done_pos - (j_done1 + 2)
    cave4[j_done2 + 1] = done_pos - (j_done2 + 2)
    cave4 += bytes([0xa1, 0x7c, 0x43, 0xf1, 0x00])
    cave4 += bytes([0xc3])

    # Cave 5 (0x413be0): DirectInput keyboard shortcuts (F1, 9, Num9, Enter, NumEnter, Space, Arrows, Backspace)
    cave5_va = 0x413be0
    cave5 = bytearray()
    cave5 += bytes([0x83, 0x3d, 0xa4, 0x2c, 0x44, 0x00, 0x00])
    j_skip_keys = len(cave5)
    cave5 += bytes([0x0f, 0x85, 0x00, 0x00, 0x00, 0x00])
    key_maps = [
        (0x3B, 0x00f1436d, 0xFD),  # DIK_F1          -> TEST (Settings)
        (0x0A, 0x00f1436d, 0xEF),  # DIK_9           -> COIN
        (0x49, 0x00f1436d, 0xEF),  # DIK_NUMPAD9     -> COIN
        (0x1C, 0x00cce57c, 0xDF),  # DIK_RETURN      -> START
        (0x9C, 0x00cce57c, 0xDF),  # DIK_NUMPADENTER -> START
        (0x39, 0x00cce57c, 0xDF),  # DIK_SPACE       -> START
        (0xCB, 0x00cce599, 0xEF),  # DIK_LEFT        -> LEFT
        (0xCD, 0x00cce599, 0xDF),  # DIK_RIGHT       -> RIGHT
        (0x0E, 0x00cce584, 0xF7),  # DIK_BACK        -> CANCEL
    ]
    for dik, addr, mask in key_maps:
        cave5 += bytes([0xf6, 0x05]) + struct.pack('<I', 0x01b14b00 + dik) + bytes([0x80])
        cave5 += bytes([0x74, 0x07])
        cave5 += bytes([0x80, 0x25]) + struct.pack('<I', addr) + bytes([mask])
    skip_keys_pos = len(cave5)
    struct.pack_into('<i', cave5, j_skip_keys + 2, skip_keys_pos - (j_skip_keys + 6))
    cave5 += bytes([0x83, 0x3d, 0x48, 0xf7, 0xec, 0x00, 0x01])
    cave5 += bytes([0xc3])

    # Cave 6 (0x413c90): Smooth 32-slot (320ms) DirectSound ring-buffer cursor sync
    #   Eliminates periodic 10.24s resync crackles & WASAPI underrun clicks on Windows 10/11.
    #   Input:  ecx = IDirectSoundBuffer* (ds:0xcce580, non-null)
    #   Output: ecx = ds:0xcce580, edx = write_slot before inc (0..31)
    cave6_va = 0x413c90
    cave6 = bytearray()
    cave6 += bytes([0x83, 0xec, 0x04])                          # sub esp, 4 (DWORD play_pos)
    cave6 += bytes([0x8b, 0x01])                                # mov eax, [ecx]
    cave6 += bytes([0x6a, 0x00])                                # push 0
    cave6 += bytes([0x8d, 0x54, 0x24, 0x04])                    # lea edx, [esp+4]
    cave6 += bytes([0x52, 0x51])                                # push edx; push ecx
    cave6 += bytes([0xff, 0x50, 0x10])                          # call [eax+0x10] (GetCurrentPosition)
    cave6 += bytes([0x8b, 0x0d, 0x80, 0xe5, 0xcc, 0x00])        # mov ecx, ds:0xcce580
    cave6 += bytes([0xb8, 0x6f, 0xc9, 0x4d, 0x4a])              # mov eax, 0x4a4dc96f (magic / 882)
    cave6 += bytes([0xf7, 0x24, 0x24])                          # mul DWORD PTR [esp]
    cave6 += bytes([0x83, 0xc4, 0x04])                          # add esp, 4
    cave6 += bytes([0xc1, 0xea, 0x08])                          # shr edx, 8 (play_slot 0..31)
    cave6 += bytes([0xa1, 0x64, 0xe5, 0xcc, 0x00])              # mov eax, ds:0xcce564
    cave6 += bytes([0x83, 0xe0, 0x1f])                          # and eax, 0x1f
    cave6 += bytes([0x50])                                      # push eax (save write_slot)
    cave6 += bytes([0x2b, 0xc2])                                # sub eax, edx
    cave6 += bytes([0x83, 0xe0, 0x1f])                          # and eax, 0x1f (ahead 0..31)
    cave6 += bytes([0x83, 0xf8, 0x03])                          # cmp eax, 3
    j_resync1 = len(cave6)
    cave6 += bytes([0x72, 0x00])                                # jb resync
    cave6 += bytes([0x83, 0xf8, 0x1a])                          # cmp eax, 26
    j_resync2 = len(cave6)
    cave6 += bytes([0x77, 0x00])                                # ja resync
    cave6 += bytes([0x5a, 0xc3])                                # pop edx; ret (keep continuous write_slot)
    resync_pos = len(cave6)
    cave6[j_resync1 + 1] = resync_pos - (j_resync1 + 2)
    cave6[j_resync2 + 1] = resync_pos - (j_resync2 + 2)
    cave6 += bytes([0x58])                                      # pop eax (discard old write_slot)
    cave6 += bytes([0x83, 0xc2, 0x07])                          # add edx, 7 (+1 after ret = 8 slots / 80ms ahead)
    cave6 += bytes([0x83, 0xe2, 0x1f])                          # and edx, 0x1f
    cave6 += bytes([0xc3])                                      # ret

    assert all(b == 0 for b in exe[0x13a80:0x13e00]), "Code cave area is not empty!"
    exe[0x13a80:0x13a80+len(helper)] = helper
    exe[0x13aa0:0x13aa0+len(cave1)]  = cave1
    exe[0x13ae0:0x13ae0+len(cave2)]  = cave2
    exe[0x13b20:0x13b20+len(cave3)]  = cave3
    exe[0x13b70:0x13b70+len(cave4)]  = cave4
    exe[0x13be0:0x13be0+len(cave5)]  = cave5
    exe[0x13c90:0x13c90+len(cave6)]  = cave6

    # Expand .text VirtualSize to 0x12e00 (within SizeOfRawData = 0x13000)
    pe_off = struct.unpack_from('<I', exe, 0x3c)[0]
    opt_sz = struct.unpack_from('<H', exe, pe_off + 20)[0]
    sec0_off = pe_off + 24 + opt_sz
    assert exe[sec0_off:sec0_off+8] == b'.text\x00\x00\x00'
    struct.pack_into('<I', exe, sec0_off + 8, 0x12e00)

    # Patch sites 1..9
    assert exe[0x03e42:0x03e4d] == bytes([0xa1, 0x80, 0x43, 0xf1, 0x00, 0x50, 0x8b, 0x10, 0xff, 0x52, 0x6c])
    exe[0x03e42:0x03e4d] = bytes([0xe8]) + rel32(0x403e42, cave1_va, 5) + bytes([0x90] * 6)

    assert exe[0x03e4d:0x03e52] == bytes([0xa1, 0x7c, 0x43, 0xf1, 0x00])
    exe[0x03e4d:0x03e52] = bytes([0xe8]) + rel32(0x403e4d, cave4_va, 5)

    assert exe[0x03e56:0x03e5b] == bytes([0xe8, 0xf5, 0x18, 0x00, 0x00])
    exe[0x03e56:0x03e5b] = bytes([0xe8]) + rel32(0x403e56, cave3_va, 5)

    assert exe[0x0db51:0x0db56] == bytes([0xa1, 0x9c, 0xe5, 0xcc, 0x00])
    exe[0x0db51:0x0db56] = bytes([0xe9]) + rel32(0x40db51, cave2_va, 5)

    assert exe[0x0db90:0x0db92] == bytes([0x74, 0x4c])
    exe[0x0db90:0x0db92] = bytes([0x90, 0x90])

    assert exe[0x0dc93:0x0dc98] == bytes([0x68, 0x00, 0x00, 0x00, 0x80])
    assert exe[0x0dcbb:0x0dcc0] == bytes([0x68, 0x00, 0x00, 0x00, 0x80])
    exe[0x0dc94:0x0dc98] = bytes([0x00, 0x00, 0x0a, 0x80])
    exe[0x0dcbc:0x0dcc0] = bytes([0x00, 0x00, 0x0a, 0x80])

    assert exe[0x02aa0:0x02aa5] == bytes([0xa1, 0x7c, 0x2b, 0x44, 0x00])
    exe[0x02aa0:0x02aa2] = bytes([0xeb, 0x4c])

    assert exe[0x02b8b:0x02b90] == bytes([0x33, 0xc0, 0x85, 0xed, 0x7e])
    exe[0x02b8b:0x02b90] = bytes([0xe9]) + rel32(0x402b8b, 0x403103, 5)

    assert exe[0x05f85:0x05f8c] == bytes([0x83, 0x3d, 0x48, 0xf7, 0xec, 0x00, 0x01])
    exe[0x05f85:0x05f8c] = bytes([0xe8]) + rel32(0x405f85, cave5_va, 5) + bytes([0x90, 0x90])

    # Patch site 10: VA 0x404bdd (`shl eax, 3`) -> `shl eax, 5` (32 slots = 28,224B = 320ms DirectSound buffer)
    assert exe[0x04bdd:0x04be0] == bytes([0xc1, 0xe0, 0x03])
    exe[0x04bdf] = 0x05

    # Patch site 11: VA 0x40570b (`add edx, 4`) -> `add edx, 8` (initial 80ms lead)
    assert exe[0x0570b:0x0570e] == bytes([0x83, 0xc2, 0x04])
    exe[0x0570d] = 0x08

    # Patch site 12: VA 0x403441..0x403473 (50 bytes) -> `call cave6` + NOPs
    assert exe[0x03441:0x03447] == bytes([0x8b, 0x15, 0x64, 0xe5, 0xcc, 0x00])
    assert exe[0x03470:0x03473] == bytes([0x83, 0xc2, 0x04])
    exe[0x03441:0x03473] = bytes([0xe8]) + rel32(0x403441, cave6_va, 5) + bytes([0x90] * (0x403473 - 0x403441 - 5))

    # Patch site 13: VA 0x403489 (`and edx, 7`) -> `and edx, 0x1f` (32-slot wrap)
    assert exe[0x03489:0x0348c] == bytes([0x83, 0xe2, 0x07])
    exe[0x0348b] = 0x1f

    exe_out = os.path.join(out_dir, 'PEACH.EXE')
    with open(exe_out, 'wb') as f:
        f.write(exe)

    # 6. Build encrypted PEACH.DAT with NVRAM 0x0E bit 0 = 1 (EN/VI mode)
    enc_lut = exe[0x16280:0x16380]
    dec_lut = exe[0x16380:0x16480]
    with open(os.path.join(orig_dir, 'PEACH.DAT'), 'rb') as f:
        dat_plain = bytearray(dec_lut[b] for b in f.read())
    dat_plain[0x0E] |= 0x01
    with open(os.path.join(out_dir, 'PEACH.DAT'), 'wb') as f:
        f.write(bytes(enc_lut[b] for b in dat_plain))

    # 7. Copy appropriate PEACH.PC
    pc_src = pc_override if pc_override else os.path.join(orig_dir, 'PEACH.PC')
    if os.path.isfile(pc_src):
        shutil.copy2(pc_src, os.path.join(out_dir, 'PEACH.PC'))

    print(f"[{lang.upper()}] Built successfully -> {out_dir}")


def main():
    p = argparse.ArgumentParser(description="Magic Journey (PEACH.EXE) Level 1 Patcher v1.9")
    p.add_argument('--lang', choices=['vi', 'en'], default='vi', help='Target language (vi or en)')
    p.add_argument('--orig-dir', default='orig', help='Directory containing original PEACH.EXE, PEACH.PC, PEACH.DAT')
    p.add_argument('--out-dir', default=None, help='Output directory')
    p.add_argument('--font', default=None, help='Path to TTF font file')
    p.add_argument('--lzhuf', default=None, help='Path to compiled lzhuf_blob binary')
    p.add_argument('--pc-override', default=None, help='Optional pre-patched PEACH.PC (e.g. Vietnamese ROM)')
    args = p.parse_args()

    out_dir = args.out_dir or os.path.join('build', args.lang)
    font_path = find_font(args.font)
    lzhuf_bin = find_lzhuf_blob(args.lzhuf)
    patch_edition(args.lang, args.orig_dir, out_dir, font_path, lzhuf_bin, args.pc_override)


if __name__ == '__main__':
    main()
