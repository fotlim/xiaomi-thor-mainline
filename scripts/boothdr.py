# -*- coding: utf-8 -*-
"""解析 Android boot image 头（只读前几 KB，不整份读入）"""
import struct
import sys

BOOT_MAGIC = b"ANDROID!"
VENDOR_MAGIC = b"VNDRBOOT"

path = sys.argv[1]
with open(path, "rb") as f:
    hdr = f.read(4096)

print("file:", path)

if hdr[:8] == VENDOR_MAGIC:
    ver, psize, osver = struct.unpack_from("<III", hdr, 8)
    print("== vendor_boot v%d, page=%d" % (ver, psize))
    sys.exit(0)

if hdr[:8] != BOOT_MAGIC:
    print("not a boot image:", hdr[:16])
    sys.exit(1)

# header v0/v1/v2 布局
kernel_size, kernel_addr, ramdisk_size, ramdisk_addr, second_size, second_addr, \
    tags_addr, page_size = struct.unpack_from("<IIIIIIII", hdr, 8)
os_version, name, cmdline, id_ = struct.unpack_from("<I16s512s32s", hdr, 40)
hdr_version = ("v0/v1/v2(从名字猜)")
# v3/v4 的版本字段在偏移 40 的位置上（向后兼容）
ver = struct.unpack_from("<I", hdr, 40)[0]
print("page_size          :", page_size)
print("kernel_size        :", kernel_size)
print("ramdisk_size       :", ramdisk_size)
print("second_size        :", second_size)
print("tags_addr          : 0x%x" % tags_addr)
print("offset40(header_ver候选): %d" % ver)
print("product name       :", name.split(b"\x00")[0].decode(errors="replace"))
print("cmdline            :", cmdline.split(b"\x00")[0].decode(errors="replace")[:200])
if ver in (3, 4):
    hver = ver
    ksize, rsize = struct.unpack_from("<II", hdr, 8)
    print("-> 判定为 header v%d" % hver)
    if hver == 4:
        # v4 在 offset 1580 附近有个 signature_size / 或 mkbootimg 尾部字段
        print("   v4: dtb 不在 boot.img 里（在 vendor_boot），需要检查是否有额外字段")
elif ver == 0:
    print("-> header v0（老式，支持内嵌 dtb）")