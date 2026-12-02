# -*- coding: utf-8 -*-
"""生成工作台图标 assets/app.ico（纯标准库，无第三方依赖）。

图形：深青绿渐变圆角方块 + 三条白色圆角横条（对应 版本 / 大学 / 学院 三层目录）。
多尺寸 16~256，小尺寸自动简化为两条，保证任务栏和桌面都认得出。

用法：python tools/make_icon.py
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_ICO = os.path.join(ROOT, 'assets', 'app.ico')
OUT_PNG = os.path.join(ROOT, 'assets', 'app-icon.png')

TOP = (10, 92, 102)      # 深青
BOTTOM = (20, 184, 166)  # 亮青
WHITE = (255, 255, 255)

SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]
SS = 4  # 超采样倍数，用于抗锯齿


def inside_round_rect(px, py, x0, y0, x1, y1, r):
    if px < x0 or px > x1 or py < y0 or py > y1:
        return False
    r = min(r, (x1 - x0) / 2.0, (y1 - y0) / 2.0)
    if r <= 0:
        return True
    cx = min(max(px, x0 + r), x1 - r)
    cy = min(max(py, y0 + r), y1 - r)
    dx = px - cx
    dy = py - cy
    return dx * dx + dy * dy <= r * r


def bars_for(n):
    """返回 [(x0,y0,x1,y1,r,alpha)]，坐标已换算为像素。"""
    left = 0.235 * n
    right = 0.765 * n
    width = right - left
    if n <= 20:
        # 小尺寸：两条粗条，避免糊成一团
        h = 0.150 * n
        rows = [(0.40, 1.00), (0.63, 0.66)]
    else:
        h = 0.135 * n
        rows = [(0.325, 1.00), (0.500, 0.74), (0.675, 0.48)]
    out = []
    center = n / 2.0
    for cy_r, len_r in rows:
        cy = cy_r * n
        w = width * len_r
        # 居中对齐，形成自上而下收敛的层级感
        out.append((center - w / 2.0, cy - h / 2.0, center + w / 2.0, cy + h / 2.0, h / 2.0))
    return out


def render(n):
    radius = 0.225 * n
    bars = bars_for(n)
    alphas = [1.0, 0.86, 0.70] if len(bars) == 3 else [1.0, 0.72]
    inside = 0.5
    span = n - 1.0
    total = SS * SS
    pix = []
    for y in range(n):
        row = []
        for x in range(n):
            acc_r = acc_g = acc_b = 0.0
            hit = 0
            for sy in range(SS):
                py = y + (sy + 0.5) / SS
                for sx in range(SS):
                    px = x + (sx + 0.5) / SS
                    if not inside_round_rect(px, py, inside, inside, n - inside, n - inside, radius):
                        continue
                    t = (py - inside) / span * 1.0
                    t = 0.0 if t < 0 else (1.0 if t > 1 else t)
                    cr = TOP[0] + (BOTTOM[0] - TOP[0]) * t
                    cg = TOP[1] + (BOTTOM[1] - TOP[1]) * t
                    cb = TOP[2] + (BOTTOM[2] - TOP[2]) * t
                    for i, (x0, y0, x1, y1, r) in enumerate(bars):
                        if inside_round_rect(px, py, x0, y0, x1, y1, r):
                            a = alphas[i]
                            cr = cr + (WHITE[0] - cr) * a
                            cg = cg + (WHITE[1] - cg) * a
                            cb = cb + (WHITE[2] - cb) * a
                    acc_r += cr
                    acc_g += cg
                    acc_b += cb
                    hit += 1
            if not hit:
                row.append((0, 0, 0, 0))
                continue
            row.append((
                int(round(acc_r / hit)),
                int(round(acc_g / hit)),
                int(round(acc_b / hit)),
                int(round(255.0 * hit / total)),
            ))
        pix.append(row)
    return pix


def bmp_for(pix, n):
    hdr = struct.pack('<IiiHHIIiiII', 40, n, n * 2, 1, 32, 0, n * n * 4, 0, 0, 0, 0)
    xor = bytearray()
    for y in range(n - 1, -1, -1):
        for (r, g, b, a) in pix[y]:
            xor += bytes((b, g, r, a))
    mask_stride = ((n + 31) // 32) * 4
    and_mask = bytes(mask_stride * n)
    return hdr + bytes(xor) + and_mask


def write_ico(images):
    count = len(images)
    header = struct.pack('<HHH', 0, 1, count)
    entries = b''
    blobs = b''
    offset = 6 + 16 * count
    for n in SIZES:
        data = images[n]
        bw = 0 if n >= 256 else n
        entries += struct.pack('<BBBBHHII', bw, bw, 0, 0, 1, 32, len(data), offset)
        blobs += data
        offset += len(data)
    with open(OUT_ICO, 'wb') as f:
        f.write(header + entries + blobs)


def png_for(pix, n):
    raw = bytearray()
    for y in range(n):
        raw.append(0)
        for (r, g, b, a) in pix[y]:
            raw += bytes((r, g, b, a))

    def chunk(tag, data):
        c = struct.pack('>I', len(data)) + tag + data
        return c + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack('>IIBBBBB', n, n, 8, 6, 0, 0, 0)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) +
            chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b''))


def main():
    os.makedirs(os.path.dirname(OUT_ICO), exist_ok=True)
    images = {}
    for n in SIZES:
        images[n] = bmp_for(render(n), n)
    write_ico(images)
    big = render(256)
    with open(OUT_PNG, 'wb') as f:
        f.write(png_for(big, 256))
    print('icon written:', OUT_ICO, os.path.getsize(OUT_ICO), 'bytes')
    print('preview png:', OUT_PNG, os.path.getsize(OUT_PNG), 'bytes')


if __name__ == '__main__':
    main()
