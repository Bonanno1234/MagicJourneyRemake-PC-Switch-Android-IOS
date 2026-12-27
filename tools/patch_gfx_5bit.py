#!/usr/bin/env python3
from PIL import Image, ImageDraw, ImageFont

with open('build/sec0_gfx.bin', 'rb') as f:
    raw = f.read()

n_words = len(raw) // 2
px = bytearray(n_words * 3)
for i in range(n_words):
    w = raw[i*2] | (raw[i*2+1] << 8)
    px[i*3]   = w & 0x1F
    px[i*3+1] = (w >> 5) & 0x1F
    px[i*3+2] = (w >> 10) & 0x1F

font_banner = ImageFont.truetype('build/font_vi.ttf', 15)
font_hud = ImageFont.truetype('build/font_vi.ttf', 12)

def paint_text(buf, base_px, stride, rx, ry, rw, rh, text, font, bg_idx=29, fg_idx=18, shadow_idx=20, outline_idx=5):
    for y in range(ry, ry + rh):
        row = base_px + y * stride
        for x in range(rx, rx + rw):
            buf[row + x] = bg_idx

    img = Image.new('L', (rw, rh), 0)
    draw = ImageDraw.Draw(img)
    bbox = draw.textbbox((0, 0), text, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    tx = (rw - tw) // 2 - bbox[0]
    ty = (rh - th) // 2 - bbox[1]
    draw.text((tx, ty), text, fill=255, font=font)
    ipx = img.load()

    # 1px crisp black outline
    for y in range(rh):
        for x in range(rw):
            if ipx[x, y] >= 110:
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        nx, ny = x + dx, y + dy
                        if 0 <= nx < rw and 0 <= ny < rh and ipx[nx, ny] < 110:
                            buf[base_px + (ry + ny) * stride + (rx + nx)] = outline_idx
    # Lower warm orange bevel
    for y in range(rh - 1):
        for x in range(rw):
            if ipx[x, y] >= 110 and ipx[x, y + 1] < 110:
                buf[base_px + (ry + y + 1) * stride + (rx + x)] = shadow_idx
    # Bright gold-yellow fill
    for y in range(rh):
        for x in range(rw):
            if ipx[x, y] >= 110:
                buf[base_px + (ry + y) * stride + (rx + x)] = fg_idx

# Top banner: LỊCH SỬ 8 VÁN GẦN NHẤT (clear full height y=1..22, x=170..430)
for woff in (0x061223, 0x041376):
    paint_text(px, woff * 3, 513, 170, 1, 260, 21, "LỊCH SỬ 8 VÁN GẦN NHẤT", font_banner, bg_idx=29)

# Bottom HUD bar: ĐIỂM | THẮNG | CƯỢC (leave 138..198 untouched for character icons)
hud_boxes = [
    (4,   68, "ĐIỂM"),
    (270, 64, "THẮNG"),
    (386, 62, "CƯỢC"),
]
for woff in (0x04becd, 0x05cf65):
    for rx, rw, lbl in hud_boxes:
        paint_text(px, woff * 3, 513, rx, 0, rw, 15, lbl, font_hud, bg_idx=29)

# Dedicated PAID label sprite (0x0505a7, stride 51) -> TRẢ
paint_text(px, 0x0505a7 * 3, 51, 2, 0, 47, 14, "TRẢ", font_hud, bg_idx=29)

# Repack 6MB -> 4MB
out = bytearray(n_words * 2)
for i in range(n_words):
    w = (px[i*3] & 0x1F) | ((px[i*3+1] & 0x1F) << 5) | ((px[i*3+2] & 0x1F) << 10)
    out[i*2]   = w & 0xFF
    out[i*2+1] = (w >> 8) & 0xFF

with open('build/sec0_gfx_vi.bin', 'wb') as f:
    f.write(out)
print("Repacked 10/10 gold-on-teal Vietnamese GFX ROM -> build/sec0_gfx_vi.bin")
