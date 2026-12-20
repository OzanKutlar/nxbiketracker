"""Generate a 256x256 baseline JFIF JPEG icon for Zone 2 Bike Timer (zero external deps)."""

import math
from pathlib import Path
import struct
import sys

WIDTH = 256
HEIGHT = 256

# Standard ITU-T T.81 Annex K quantization tables (row-major).
STD_LUM_QT = (
    16, 11, 10, 16, 24, 40, 51, 61,
    12, 12, 14, 19, 26, 58, 60, 55,
    14, 13, 16, 24, 40, 57, 69, 56,
    14, 17, 22, 29, 51, 87, 80, 62,
    18, 22, 37, 56, 68, 109, 103, 77,
    24, 35, 55, 64, 81, 104, 113, 92,
    49, 64, 78, 87, 103, 121, 120, 101,
    72, 92, 95, 98, 112, 100, 103, 99,
)
STD_CHR_QT = (
    17, 18, 24, 47, 99, 99, 99, 99,
    18, 21, 26, 66, 99, 99, 99, 99,
    24, 26, 56, 99, 99, 99, 99, 99,
    47, 66, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
)

ZIGZAG = (
     0,  1,  8, 16,  9,  2,  3, 10,
    17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63,
)

# Standard Annex K.3 / K.4 DC Huffman specs (Kraft sum < 1, never assigns all-1s).
DC_LUM_BITS = (0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0)
DC_CHR_BITS = (0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0)
DC_VALS = tuple(range(12))

# Complete prefix-free 162-symbol AC Huffman table (Kraft sum = 3994/4096 < 1).
_AC_FAST = (0x00, 0x01, 0x02, 0x11, 0x03, 0x04, 0x12, 0x21)
_AC_ALL = [0x00, 0xF0] + [(r << 4) | s for r in range(16) for s in range(1, 11)]
AC_VALS = _AC_FAST + tuple(v for v in _AC_ALL if v not in _AC_FAST)
AC_BITS = (0, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, len(AC_VALS) - len(_AC_FAST), 0, 0, 0, 0)

_DCT_MAT = tuple(
    tuple(
        (1.0 / math.sqrt(8.0) if u == 0 else 0.5) * math.cos((2 * x + 1) * u * math.pi / 16.0)
        for x in range(8)
    )
    for u in range(8)
)


def _scale_qt(base, quality):
    scale = (5000 // quality) if quality < 50 else (200 - 2 * quality)
    return tuple(max(1, min(255, (q * scale + 50) // 100)) for q in base)


def _build_huff(bits, vals):
    table = {}
    code = 0
    idx = 0
    for length in range(1, 17):
        for _ in range(bits[length - 1]):
            table[vals[idx]] = (code, length)
            code += 1
            idx += 1
        code <<= 1
    return table


def _vli(val):
    if val == 0:
        return 0, 0
    nbits = (-val if val < 0 else val).bit_length()
    bits = val if val > 0 else val + (1 << nbits) - 1
    return nbits, bits


class _BitWriter:
    def __init__(self):
        self.buf = bytearray()
        self.acc = 0
        self.nbits = 0

    def put(self, code, nbits):
        if nbits == 0:
            return
        self.acc = (self.acc << nbits) | code
        self.nbits += nbits
        while self.nbits >= 8:
            self.nbits -= 8
            byte = (self.acc >> self.nbits) & 0xFF
            self.buf.append(byte)
            if byte == 0xFF:
                self.buf.append(0x00)
        self.acc &= (1 << self.nbits) - 1

    def flush(self):
        if self.nbits > 0:
            pad = 8 - self.nbits
            self.put((1 << pad) - 1, pad)
        return bytes(self.buf)


def _dct_8x8(block):
    # Separable 2D FDCT: C * block * C^T
    tmp = [0.0] * 64
    for r in range(8):
        ro = r * 8
        for u in range(8):
            cu = _DCT_MAT[u]
            tmp[ro + u] = (
                block[ro + 0] * cu[0] + block[ro + 1] * cu[1]
                + block[ro + 2] * cu[2] + block[ro + 3] * cu[3]
                + block[ro + 4] * cu[4] + block[ro + 5] * cu[5]
                + block[ro + 6] * cu[6] + block[ro + 7] * cu[7]
            )
    out = [0.0] * 64
    for u in range(8):
        for v in range(8):
            cv = _DCT_MAT[v]
            out[v * 8 + u] = (
                tmp[0 + u] * cv[0] + tmp[8 + u] * cv[1]
                + tmp[16 + u] * cv[2] + tmp[24 + u] * cv[3]
                + tmp[32 + u] * cv[4] + tmp[40 + u] * cv[5]
                + tmp[48 + u] * cv[6] + tmp[56 + u] * cv[7]
            )
    return out


def _encode_block(bw, block, qt_zz, dc_huff, ac_huff, prev_dc):
    coeffs = _dct_8x8(block)
    zz = [int(round(coeffs[ZIGZAG[i]] / qt_zz[i])) for i in range(64)]
    dc = zz[0]
    diff = max(-2047, min(2047, dc - prev_dc))
    nb, bits = _vli(diff)
    bw.put(*dc_huff[nb])
    bw.put(bits, nb)

    last_nz = 0
    for k in range(63, 0, -1):
        if zz[k] != 0:
            last_nz = k
            break
    zeros = 0
    for k in range(1, last_nz + 1):
        val = zz[k]
        if val == 0:
            zeros += 1
            continue
        while zeros >= 16:
            bw.put(*ac_huff[0xF0])
            zeros -= 16
        val = max(-1023, min(1023, val))
        nb, bits = _vli(val)
        bw.put(*ac_huff[(zeros << 4) | nb])
        bw.put(bits, nb)
        zeros = 0
    if last_nz < 63:
        bw.put(*ac_huff[0x00])
    return dc


def encode_jpeg(rgb, width, height, quality=92):
    """Encode an RGB bytearray (width*height*3) into a baseline 4:4:4 JFIF JPEG."""
    lum_qt = _scale_qt(STD_LUM_QT, quality)
    chr_qt = _scale_qt(STD_CHR_QT, quality)
    lum_qt_zz = tuple(lum_qt[ZIGZAG[i]] for i in range(64))
    chr_qt_zz = tuple(chr_qt[ZIGZAG[i]] for i in range(64))
    dc_lum = _build_huff(DC_LUM_BITS, DC_VALS)
    dc_chr = _build_huff(DC_CHR_BITS, DC_VALS)
    ac_huff = _build_huff(AC_BITS, AC_VALS)

    bw = _BitWriter()
    prev_y = prev_cb = prev_cr = 0
    for by in range(0, height, 8):
        for bx in range(0, width, 8):
            yb = [0.0] * 64
            cbb = [0.0] * 64
            crb = [0.0] * 64
            for dy in range(8):
                row_off = (by + dy) * width * 3
                bo = dy * 8
                for dx in range(8):
                    o = row_off + (bx + dx) * 3
                    r = rgb[o]
                    g = rgb[o + 1]
                    b = rgb[o + 2]
                    y = 0.299 * r + 0.587 * g + 0.114 * b - 128.0
                    cb = -0.168736 * r - 0.331264 * g + 0.5 * b
                    cr = 0.5 * r - 0.418688 * g - 0.081312 * b
                    yb[bo + dx] = -128.0 if y < -128.0 else (127.0 if y > 127.0 else y)
                    cbb[bo + dx] = -128.0 if cb < -128.0 else (127.0 if cb > 127.0 else cb)
                    crb[bo + dx] = -128.0 if cr < -128.0 else (127.0 if cr > 127.0 else cr)
            prev_y = _encode_block(bw, yb, lum_qt_zz, dc_lum, ac_huff, prev_y)
            prev_cb = _encode_block(bw, cbb, chr_qt_zz, dc_chr, ac_huff, prev_cb)
            prev_cr = _encode_block(bw, crb, chr_qt_zz, dc_chr, ac_huff, prev_cr)

    out = bytearray()
    out += b"\xFF\xD8"  # SOI
    out += b"\xFF\xE0\x00\x10JFIF\x00\x01\x01\x00\x00\x01\x00\x01\x00\x00"  # APP0 JFIF 1.01
    for tid, qt in ((0, lum_qt_zz), (1, chr_qt_zz)):
        out += b"\xFF\xDB" + struct.pack(">HB", 67, tid) + bytes(qt)
    out += b"\xFF\xC0" + struct.pack(">HBHHB", 17, 8, height, width, 3)
    out += bytes((1, 0x11, 0, 2, 0x11, 1, 3, 0x11, 1))
    for tc_th, bits, vals in (
        (0x00, DC_LUM_BITS, DC_VALS),
        (0x01, DC_CHR_BITS, DC_VALS),
        (0x10, AC_BITS, AC_VALS),
        (0x11, AC_BITS, AC_VALS),
    ):
        out += b"\xFF\xC4" + struct.pack(">HB", 3 + 16 + len(vals), tc_th) + bytes(bits) + bytes(vals)
    out += b"\xFF\xDA" + struct.pack(">HB", 12, 3) + bytes((1, 0x00, 2, 0x11, 3, 0x11, 0, 63, 0))
    out += bw.flush()
    out += b"\xFF\xD9"  # EOI
    return bytes(out)


def _clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def _dist_seg(px, py, x0, y0, x1, y1):
    vx, vy = x1 - x0, y1 - y0
    wx, wy = px - x0, py - y0
    l2 = vx * vx + vy * vy
    t = _clamp((wx * vx + wy * vy) / l2, 0.0, 1.0) if l2 > 1e-6 else 0.0
    return math.hypot(wx - t * vx, wy - t * vy)


def _blend(rgb, x, y, cr, cg, cb, alpha):
    if alpha <= 0.002 or x < 0 or y < 0 or x >= WIDTH or y >= HEIGHT:
        return
    a = 1.0 if alpha > 1.0 else alpha
    inv = 1.0 - a
    o = (y * WIDTH + x) * 3
    rgb[o] = int(cr * a + rgb[o] * inv + 0.5)
    rgb[o + 1] = int(cg * a + rgb[o + 1] * inv + 0.5)
    rgb[o + 2] = int(cb * a + rgb[o + 2] * inv + 0.5)


def _draw_polyline(rgb, pts, radius, col, alpha=1.0):
    cr, cg, cb = col
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    x0 = max(0, int(min(xs) - radius - 2))
    x1 = min(WIDTH - 1, int(max(xs) + radius + 2))
    y0 = max(0, int(min(ys) - radius - 2))
    y1 = min(HEIGHT - 1, int(max(ys) + radius + 2))
    segs = [(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1]) for i in range(len(pts) - 1)]
    for y in range(y0, y1 + 1):
        fy = y + 0.5
        for x in range(x0, x1 + 1):
            fx = x + 0.5
            d = min(_dist_seg(fx, fy, *s) for s in segs)
            cov = _clamp(0.5 - (d - radius), 0.0, 1.0)
            if cov > 0.002:
                _blend(rgb, x, y, cr, cg, cb, cov * alpha)


def render_icon_rgb():
    """Draw the ride screen's sun, ridges and road bike at menu icon size."""
    rgb = bytearray(WIDTH * HEIGHT * 3)
    snow, mint = (246, 249, 255), (35, 229, 207)
    for y in range(HEIGHT):
        for x in range(WIDTH):
            sky = (16, 25 + y // 4, 51 + y // 3)
            _blend(rgb, x, y, *sky, 1)
            radius = math.hypot(x - 174, y - 72)
            _blend(rgb, x, y, 255, 212, 92, 0.13 * _clamp(61 - radius, 0, 1))
            if y < 76 or y % 10 >= 3:
                _blend(rgb, x, y, 255, 212, 92, _clamp(48 - radius, 0, 1))
            rear = min(42 + abs(72 - x) * 0.85, 69 + abs(241 - x) * 0.64)
            _blend(rgb, x, y, 69, 112, 169, _clamp(y - rear, 0, 1))
            front = min(88 + abs(14 - x) * 0.39, 102 + abs(231 - x) * 0.34)
            _blend(rgb, x, y, 23, 46, 77, _clamp(y - front, 0, 1))
            _blend(rgb, x, y, 11, 16, 32, _clamp((y - 110) / 98, 0, 1))
            for cx in (63, 193):
                d = abs(math.hypot(x - cx, y - 172) - 42)
                _blend(rgb, x, y, *snow, _clamp(6 - d, 0, 1))
    _draw_polyline(rgb, [(63, 172), (101, 115), (121, 172), (63, 172)], 6, mint)
    _draw_polyline(rgb, [(101, 115), (168, 111), (121, 172)], 6, mint)
    _draw_polyline(rgb, [(193, 172), (160, 93), (181, 93)], 6, mint)
    _draw_polyline(rgb, [(101, 115), (95, 97)], 6, mint)
    _draw_polyline(rgb, [(79, 97), (108, 97)], 7, snow)
    _draw_polyline(rgb, [(120, 172), (122, 172)], 10, snow)
    return rgb


def generate_icon(out_path):
    path = Path(out_path)
    path.parent.mkdir(parents=True, exist_ok=True)
    rgb = render_icon_rgb()
    jpeg = encode_jpeg(rgb, WIDTH, HEIGHT, quality=92)
    temp = path.with_name(path.name + ".tmp")
    temp.write_bytes(jpeg)
    temp.replace(path)
    return path


def main(argv=None):
    args = sys.argv[1:] if argv is None else argv
    target = Path(args[0]) if args else Path(__file__).resolve().parents[1] / "build/icon.jpg"
    out = generate_icon(target)
    print(f"Generated {out} ({out.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
