#!/usr/bin/env python3
"""合成一张"模拟照片"用来自测 decode_screen.py（不需要真机）。"""
import numpy as np
from PIL import Image

W_PX, H_PX = 1440, 3200
CELL = 8
GW, GH = 180, 400
BORDER, MK = 2, 6


def is_marker(cy, cx):
    lo, hi_x, hi_y = BORDER, GW - BORDER - MK, GH - BORDER - MK
    if lo <= cy < lo + MK and (lo <= cx < lo + MK or hi_x <= cx < hi_x + MK):
        return True
    if hi_y <= cy < hi_y + MK and (lo <= cx < lo + MK or hi_x <= cx < hi_x + MK):
        return True
    return False


def crc32(b):
    c = 0xFFFFFFFF
    for byte in b:
        c ^= byte
        for _ in range(8):
            c = (c >> 1) ^ (0xEDB88320 & (0xFFFFFFFF if (c & 1) else 0))
    return (~c) & 0xFFFFFFFF


def build_payload(text):
    body = text.encode()
    return b'THLK' + len(body).to_bytes(2, 'little') + crc32(body).to_bytes(4, 'little') + body


def solve_h(srcpts, dstpts):
    A, b = [], []
    for (x, y), (X, Y) in zip(srcpts, dstpts):
        A.append([x, y, 1, 0, 0, 0, -X * x, -X * y]); b.append(X)
        A.append([0, 0, 0, x, y, 1, -Y * x, -Y * y]); b.append(Y)
    sol = np.linalg.solve(np.array(A, float), np.array(b, float))
    return np.array([[sol[0], sol[1], sol[2]], [sol[3], sol[4], sol[5]], [sol[6], sol[7], 1.0]])


def main():
    text = ("[fake] deferred probe pending: 100000.clock-controller\n"
            "[fake] deferred probe pending: 1d80000.phy qmp-ufs\n"
            "[fake] ufs_qcom_probe failed, ret=-517\n") * 40
    data = build_payload(text)

    bits = np.zeros(GW * GH, dtype=np.uint8)
    i, nb = 0, len(data) * 8
    for cy in range(GH):
        for cx in range(GW):
            if cy < BORDER or cy >= GH - BORDER or cx < BORDER or cx >= GW - BORDER:
                continue
            if is_marker(cy, cx):
                continue
            if i < nb:
                bits[cy * GW + cx] = (data[i >> 3] >> (7 - (i & 7))) & 1
                i += 1

    screen = np.zeros((H_PX, W_PX), dtype=np.uint8)
    for cy in range(GH):
        for cx in range(GW):
            if cy < BORDER or cy >= GH - BORDER or cx < BORDER or cx >= GW - BORDER:
                v = 255
            elif is_marker(cy, cx):
                v = 255
            else:
                v = 255 if bits[cy * GW + cx] else 0
            screen[cy * CELL:(cy + 1) * CELL, cx * CELL:(cx + 1) * CELL] = v

    photo = np.full((1895, 1280), 18, dtype=np.uint8)
    dst = [(300, 120), (1080, 210), (1040, 1750), (270, 1660)]
    src = [(0, 0), (W_PX, 0), (W_PX, H_PX), (0, H_PX)]
    H = solve_h(src, dst)
    Hinv = np.linalg.inv(H)

    ys, xs = np.mgrid[0:1895, 0:1280]
    v = np.stack([xs, ys, np.ones_like(xs, dtype=float)], axis=-1) @ Hinv.T
    sx = (v[..., 0] / v[..., 2]).round().astype(int)
    sy = (v[..., 1] / v[..., 2]).round().astype(int)
    inside = (sx >= 0) & (sx < W_PX) & (sy >= 0) & (sy < H_PX)
    photo[inside] = screen[sy[inside], sx[inside]]

    photo = np.clip(photo + np.random.normal(0, 12, photo.shape), 0, 255).astype(np.uint8)
    Image.fromarray(photo).save('/mnt/f/thor/work/dts-mainline/out/fake_screen.jpg', quality=88)
    print('wrote fake_screen.jpg, payload len =', len(data) - 10)


main()