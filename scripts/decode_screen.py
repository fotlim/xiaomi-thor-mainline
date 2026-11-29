#!/usr/bin/env python3
"""把「屏幕点阵」照片解码成内核日志。

用法: decode_screen.py <photo.jpg> [--out out.txt]

点阵规格（与 scripts/init_p13.c 完全对应）:
  屏幕 1440x3200，格子 8x8 像素 -> 180 列 x 400 行
  边框 2 格全白；四角各 6x6 白块；
  其余格子行优先承载位流：
    'THLK' | u16 len | u32 crc32 | len 字节数据
"""
import sys
import numpy as np
from PIL import Image

W_PX, H_PX = 1440, 3200
CELL = 8
GW, GH = 180, 400
BORDER, MK = 2, 6


def is_marker(cy, cx):
    lo = BORDER
    hi_x = GW - BORDER - MK
    hi_y = GH - BORDER - MK
    if lo <= cy < lo + MK and (lo <= cx < lo + MK or hi_x <= cx < hi_x + MK):
        return True
    if hi_y <= cy < hi_y + MK and (lo <= cx < lo + MK or hi_x <= cx < hi_x + MK):
        return True
    return False


def usable_cells():
    out = []
    for cy in range(GH):
        for cx in range(GW):
            if cy < BORDER or cy >= GH - BORDER or cx < BORDER or cx >= GW - BORDER:
                continue
            if is_marker(cy, cx):
                continue
            out.append((cy, cx))
    return out


def solve_h(src, dst):
    """四点透视变换: 把 src(4x2) 映射到 dst(4x2)，返回 3x3 矩阵。"""
    A = []
    b = []
    for (x, y), (X, Y) in zip(src, dst):
        A.append([x, y, 1, 0, 0, 0, -X * x, -X * y])
        b.append(X)
        A.append([0, 0, 0, x, y, 1, -Y * x, -Y * y])
        b.append(Y)
    sol = np.linalg.solve(np.array(A, dtype=float), np.array(b, dtype=float))
    return np.array([[sol[0], sol[1], sol[2]],
                     [sol[3], sol[4], sol[5]],
                     [sol[6], sol[7], 1.0]])


def apply_h(H, pts):
    pts = np.asarray(pts, dtype=float)
    ones = np.ones((len(pts), 1))
    v = np.hstack([pts, ones]) @ H.T
    v[:, 0] /= v[:, 2]
    v[:, 1] /= v[:, 2]
    return v[:, :2]


def find_quad(gray, thr):
    ys, xs = np.nonzero(gray > thr)
    if len(xs) < 100:
        return None
    s = xs + ys
    d = xs - ys
    tl = (xs[np.argmin(s)], ys[np.argmin(s)])
    br = (xs[np.argmax(s)], ys[np.argmax(s)])
    tr = (xs[np.argmax(d)], ys[np.argmax(d)])
    bl = (xs[np.argmin(d)], ys[np.argmin(d)])
    return [tl, tr, br, bl]


def decode_once(gray, thr, thresh_val, sample_off=(0, 0)):
    quad = find_quad(gray, thr)
    if quad is None:
        return None, 'no bright region'

    dst = [(0, 0), (W_PX - 1, 0), (W_PX - 1, H_PX - 1), (0, H_PX - 1)]
    # H: 屏幕坐标 -> 照片坐标
    H = solve_h(dst, quad)

    cells = usable_cells()
    nbits = len(cells)
    pts = np.array([[(cx * CELL + CELL / 2 + sample_off[0],
                      cy * CELL + CELL / 2 + sample_off[1])] for cy, cx in cells]).reshape(-1, 2)
    mapped = apply_h(H, pts)
    xs = mapped[:, 0].round().astype(int)
    ys = mapped[:, 1].round().astype(int)
    ih, iw = gray.shape
    ok = (xs >= 0) & (xs < iw) & (ys >= 0) & (ys < ih)
    if ok.sum() < 0.9 * nbits:
        return None, 'grid outside photo'

    bits = np.zeros(nbits, dtype=np.uint8)
    bits[ok] = (gray[ys[ok], xs[ok]] > thresh_val).astype(np.uint8)

    nbytes = nbits // 8
    data = np.packbits(bits[:nbytes * 8]).tobytes()

    if data[0:4] != b'THLK':
        return None, f'bad magic {data[0:4]!r}'
    ln = data[4] | (data[5] << 8)
    crc = data[6] | (data[7] << 8) | (data[8] << 16) | (data[9] << 24)
    if ln == 0 or ln > 8600 or 10 + ln > len(data):
        return None, f'bad len {ln}'
    body = data[10:10 + ln]
    calc = 0xFFFFFFFF
    for byte in body:
        calc ^= byte
        for _ in range(8):
            calc = (calc >> 1) ^ (0xEDB88320 & (0xFFFFFFFF if (calc & 1) else 0))
    calc = (~calc) & 0xFFFFFFFF
    if calc != crc:
        return None, f'crc mismatch (got {calc:08x} want {crc:08x})'
    return body, None


def main():
    path = sys.argv[1]
    out = None
    if '--out' in sys.argv:
        out = sys.argv[sys.argv.index('--out') + 1]

    img = Image.open(path).convert('L')
    if img.width > 1600:
        img = img.resize((1600, int(img.height * 1600 / img.width)), Image.LANCZOS)
    gray0 = np.asarray(img, dtype=np.uint8)

    tried = []
    for rot in (0, 90, 180, 270):
        g = np.rot90(gray0, rot // 90)
        mx = int(g.max())
        for frac in (0.55, 0.5, 0.45, 0.6, 0.4):
            thr = frac * mx
            for off in ((0, 0), (1, 0), (0, 1), (-1, 0), (0, -1)):
                body, err = decode_once(g, thr, thr * 0.75, off)
                tried.append(f'rot={rot} thr={thr:.0f} off={off} -> {err or "OK"}')
                if body is not None:
                    print(f'[OK] rot={rot} thr={thr:.0f} off={off}  len={len(body)}')
                    if out:
                        open(out, 'wb').write(body)
                        print('written', out)
                    else:
                        print('--- 前 3000 字节 ---')
                        sys.stdout.write(body[:3000].decode('utf-8', 'replace'))
                        print('\n--- end ---')
                    return 0

    print('[FAIL] 没有成功解码，尝试记录：')
    for t in tried[:40]:
        print('  ', t)
    return 1


sys.exit(main())