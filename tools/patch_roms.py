#!/usr/bin/env python3
import os
import struct
from PIL import Image, ImageDraw, ImageFont

# 1. Patch sec2_cpu.bin (exact length-matched Vietnamese ASCII strings)
with open('build/sec2_cpu.bin', 'rb') as f:
    cpu = bytearray(f.read())

CPU_PATCHES = [
    # In-game prompts (0x74b7..0x754c)
    (0x74b8, b'LAST RECORD', b'VAN TRUOC  '),
    (0x74c8, b'THANK YOU',   b'CAM ON   '),
    (0x74d6, b'TAKE SCORE',  b'NHAN DIEM '),
    (0x74e5, b'LOSE',        b'THUA'),
    (0x74ee, b'GOOD LUCK',   b'MAY MAN  '),
    (0x7510, b'STOP BET',    b'HET CUOC'),
    (0x753d, b'BET NOW',     b'DATCUOC'),
    (0x7549, b'WAIT',        b'CHO '),

    # Service Menu (0x1c3e0..0x1cc60)
    (0x1c3e6, b'<START> EXIT',           b'<BD> THOAT  '),
    (0x1c3f3, b'RECORD',                 b'TRA SO'),
    (0x1c402, b'CURR RECORD',            b'KY HIEN TAI'),
    (0x1c41e, b'LAST GAME RECORD',       b'VAN GAN NHAT    '),
    (0x1c43a, b'SYSTEM ADJUST',          b'CAI DAT MAY  '),
    (0x1c458, b'<START> EXIT',           b'<BD> THOAT  '),
    (0x1c465, b'SYSTEM ADJUST',          b'CAI DAT MAY  '),
    (0x1c47b, b'TOTAL RECORD',           b'TONG SO SACH'),
    (0x1c497, b'WINITEM RECORD',         b'SO O TRUNG    '),
    (0x1c4b3, b'ADJUST PASSWORD',        b'DOI MAT KHAU   '),
    (0x1c4cf, b'SETTING ADJUST',         b'CAI DAT CHUNG '),
    (0x1c4eb, b'CHANCE ADJUST',          b'CHINH TY LE  '),
    (0x1c507, b'WINODDS RECORD',         b'SO HE SO THANG'),
    (0x1c52b, b'SETTING OK',             b'DA LUU OK!'),
    (0x1c53a, b'PERCENTAGE =',           b'TY LE TRA = '),
    (0x1c547, b'CHANCE ADJUST',          b'CHINH TY LE  '),
    (0x1c55d, b'< START > EXIT',         b'< BD > THOAT  '),
    (0x1c56c, b'< BET   > SAVE & EXIT',  b'< CUOC > LUU & THOAT '),
    (0x1c58a, b'< DOWN  >',              b'< GIAM  >'),
    (0x1c594, b'< UP    >',              b'< TANG  >'),
    (0x1c5a6, b'DOWN COUNT',             b'GIAM DIEM '),
    (0x1c5b1, b'UP COUNT',               b'TANGDIEM'),
    (0x1c5ba, b'SETTING ADJUST',         b'CAI DAT CHUNG '),
    (0x1c5d4, b'YES',                    b'CO '),
    (0x1c5e0, b'KEYIN',                  b'NAP  '),
    (0x1c5e6, b'COIN',                   b'XU  '),
    (0x1c5f3, b'KEYOUT',                 b'RUT   '),
    (0x1c5fa, b'PAYOUT',                 b'TRA XU'),
    (0x1c61b, b'ENGLISH',                b'VIETNAM'),
    (0x1c627, b'   NO',                  b'KHONG'),
    (0x1c645, b'MSGMODE',                b'NGONNGU'),
    (0x1c64d, b'DEMO MUSIC',             b'NHAC CHO  '),
    (0x1c658, b'BET TIME',               b'GIO CUOC'),
    (0x1c661, b'BET VALUE',              b'GIA CUOC '),
    (0x1c66b, b'LIMITOVER',              b'GIOI HAN '),
    (0x1c675, b'NUMBER',                 b'SO MAY'),
    (0x1c67c, b'MAXBET',                 b'MAX C.'),
    (0x1c683, b'MINBET',                 b'MIN C.'),
    (0x1c68a, b'MAX KEYIN',              b'MAX NAP  '),
    (0x1c694, b'COIN',                   b'XU  '),
    (0x1c699, b'KEYOUT',                 b'RUT   '),
    (0x1c6a0, b'KEYIN',                  b'NAP  '),
    (0x1c6c2, b'INPUT PASSWORD:',        b'NHAP MAT KHAU: '),
    (0x1c6d2, b'SETUP FAIL!',            b'CAI DAT LOI'),
    (0x1c6de, b'SETUP OK! ',             b'DA LUU OK!'),
    (0x1c6f2, b'PASSWORD2:',             b'MAT KHAU2:'),
    (0x1c706, b'PASSWORD1:',             b'MAT KHAU1:'),
    (0x1c713, b'PASSWORD2:',             b'MAT KHAU2:'),
    (0x1c727, b'PASSWORD1:',             b'MAT KHAU1:'),
    (0x1c732, b'ADJUST PASSWORD',        b'DOI MAT KHAU   '),
    (0x1c744, b'PASSWORD1:',             b'MAT KHAU1:'),
    (0x1c74f, b'ADJUST PASSWORD',        b'DOI MAT KHAU   '),
    (0x1c767, b'WINITEM',                b'O TRUNG'),
    (0x1c784, b'ALLODDS',                b'TONG HS'),
    (0x1c78c, b'WINODDS',                b'HS TRNG'),
    (0x1c874, b'PRESS CANCEL TO CLEAR CURRENT DATA', b'NHAN HUY CUOC DE XOA SO HIEN TAI  '),
    (0x1c89f, b'LAST',                   b'CU  '),
    (0x1c8a4, b'CURRENT',                b'HIEN KY'),
    (0x1c8ac, b'LAST',                   b'CU  '),
    (0x1c8b1, b'CURRENT',                b'HIEN KY'),
    (0x1c8b9, b'TOTAL',                  b'TONG '),
    (0x1c8d7, b'GAME RATE',              b'TY LE TRA'),
    (0x1c8e1, b'WIN TOTAL',              b'TONGTHANG'),
    (0x1c8eb, b'BET TOTAL',              b'TONG CUOC'),
    (0x1c8f5, b'GAME TIMES',             b'SO VAN    '),
    (0x1c900, b'PAYOUT',                 b'TRA XU'),
    (0x1c907, b'COIN',                   b'XU  '),
    (0x1c90c, b'KEYOUT',                 b'RUT   '),
    (0x1c913, b'KEYIN',                  b'NAP  '),
    (0x1c919, b'CREDIT OUT',             b'TONG RUT  '),
    (0x1c924, b'CREDIT IN',              b'TONG NAP '),
    (0x1c971, b'TEST',                   b'KT  '),
    (0x1c9e2, b'SMALL',                  b'NHO  '),
    (0x1c9e8, b'BIG',                    b'LON'),
    (0x1c9f1, b'TAKES',                  b'NHAN '),
    (0x1ca26, b'BET',                    b'C. '),
    (0x1ca3c, b'START',                  b'B.DAU'),
    (0x1cae3, b'KEYOUT',                 b'RUT   '),
    (0x1caea, b'KEYIN',                  b'NAP  '),
    (0x1cafd, b'PAYOUT',                 b'TRA XU'),
    (0x1cb05, b'COIN',                   b'XU  '),
    (0x1cb0c, b'RECORD',                 b'TRA SO'),
    (0x1cb13, b'TEST',                   b'KT  '),
    (0x1cb9f, b'RIGHT',                  b'PHAI '),
    (0x1cba5, b'LEFT',                   b'TRAI'),
    (0x1cbaa, b'DOWN',                   b'XUOG'),
    (0x1cbb2, b'START',                  b'B.DAU'),
    (0x1cbb9, b'PAYOUT',                 b'TRA XU'),
    (0x1cbc1, b'COIN',                   b'XU  '),
    (0x1cbc8, b'RECORD',                 b'TRA SO'),
    (0x1cbcf, b'TEST',                   b'KT  '),
    (0x1cc26, b'OFF',                    b'TAT'),
    (0x1cc32, b'DIPSW 4',                b'CONG  4'),
    (0x1cc3a, b'DIPSW 3',                b'CONG  3'),
    (0x1cc42, b'DIPSW 2',                b'CONG  2'),
    (0x1cc4a, b'DIPSW 1',                b'CONG  1'),
]

patched_cnt = 0
for off, old, new in CPU_PATCHES:
    assert len(old) == len(new), f"Len mismatch at {hex(off)}: {old} vs {new}"
    actual = bytes(cpu[off:off+len(old)])
    assert actual == old, f"Mismatch at {hex(off)}: expected {old!r}, got {actual!r}"
    cpu[off:off+len(old)] = new
    patched_cnt += 1

with open('build/sec2_cpu_vi.bin', 'wb') as f:
    f.write(cpu)
print(f"Patched {patched_cnt} CPU ROM strings -> build/sec2_cpu_vi.bin")

# 2. Patch sec0_gfx.bin (Vietnamese diacritic HUD & banner artwork)
with open('build/sec0_gfx.bin', 'rb') as f:
    gfx = bytearray(f.read())

font_banner = ImageFont.truetype('build/font_vi.ttf', 13)
font_hud = ImageFont.truetype('build/font_vi.ttf', 11)

def paint_text_on_sprite(gfx_buf, base_off, stride, rect_x, rect_y, rect_w, rect_h,
                         text, font, bg_idx, fg_idx, shadow_idx=None, outline_idx=None):
    # Clear rectangle in sprite with bg_idx
    for y in range(rect_y, rect_y + rect_h):
        row_off = base_off + y * stride
        for x in range(rect_x, rect_x + rect_w):
            gfx_buf[row_off + x] = bg_idx

    img = Image.new('L', (rect_w, rect_h), 0)
    draw = ImageDraw.Draw(img)
    bbox = draw.textbbox((0, 0), text, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    tx = (rect_w - tw) // 2 - bbox[0]
    ty = (rect_h - th) // 2 - bbox[1]
    draw.text((tx, ty), text, fill=255, font=font)
    px = img.load()

    if outline_idx is not None:
        for y in range(rect_h):
            for x in range(rect_w):
                if px[x, y] >= 120:
                    for dy in (-1, 0, 1):
                        for dx in (-1, 0, 1):
                            nx, ny = x + dx, y + dy
                            if 0 <= nx < rect_w and 0 <= ny < rect_h and px[nx, ny] < 120:
                                gfx_buf[base_off + (rect_y + ny) * stride + (rect_x + nx)] = outline_idx

    if shadow_idx is not None:
        for y in range(rect_h - 1):
            for x in range(rect_w - 1):
                if px[x, y] >= 120:
                    gfx_buf[base_off + (rect_y + y + 1) * stride + (rect_x + x + 1)] = shadow_idx

    for y in range(rect_h):
        for x in range(rect_w):
            if px[x, y] >= 115:
                gfx_buf[base_off + (rect_y + y) * stride + (rect_x + x)] = fg_idx

# Top banner ("LỊCH SỬ 8 VÁN GẦN NHẤT"): both CN & EN background sprites (stride 513)
# Sample background color & bright gold fg from pal7
for off in (0x061223, 0x041376):
    # Check bg pixel inside banner box (x=176, y=5)
    bg = gfx[off + 5 * 513 + 176]
    # Bright gold/yellow in pal7 is index 0x1e / 0x1f, dark outline is 0x01
    paint_text_on_sprite(gfx, off, 513, 174, 3, 249, 18,
                         "LỊCH SỬ 8 VÁN GẦN NHẤT", font_banner,
                         bg_idx=bg, fg_idx=0x1e, outline_idx=0x01)

# Bottom HUD bar ("ĐIỂM", "TRẢ", "THẮNG", "CƯỢC"): both CN & EN bars (513x16)
hud_labels = [
    (6,   46, "ĐIỂM"),
    (138, 46, "TRẢ"),
    (270, 56, "THẮNG"),
    (402, 48, "CƯỢC"),
]
for off in (0x04becd, 0x05cf65):
    bg = gfx[off + 2 * 513 + 8]
    for rx, rw, lbl in hud_labels:
        paint_text_on_sprite(gfx, off, 513, rx, 1, rw, 14,
                             lbl, font_hud, bg_idx=bg, fg_idx=0x1e, outline_idx=0x01)

# PAID label sprite (0x0505a7, 51x14)
bg_paid = gfx[0x0505a7 + 2 * 51 + 4]
paint_text_on_sprite(gfx, 0x0505a7, 51, 2, 1, 47, 12,
                     "TRẢ", font_hud, bg_idx=bg_paid, fg_idx=0x1e, outline_idx=0x01)

with open('build/sec0_gfx_vi.bin', 'wb') as f:
    f.write(gfx)
print("Patched Vietnamese GFX banners & HUD -> build/sec0_gfx_vi.bin")
