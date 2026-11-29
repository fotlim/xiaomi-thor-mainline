#!/bin/bash
# 压缩版：initramfs 里放 Image.deflate（~12MB），加载器用 puff 自己解压
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/barekexec3
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG_BASE=0xa600000000
DTB_ADDR=0xa603000000
INITRD_ADDR=0xa610000000

rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp} "$W/s2"
cd "$K" || exit 1

echo "=== ① 第二级 initramfs ==="
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -o "$W/s2/init" "$S/58_stage2_init.c" || exit 1
chmod +x "$W/s2/init"
python3 "$S/mkcpio.py" "$W/s2" "$W/s2.cpio"
gzip -9 -f "$W/s2.cpio"
S2SZ=$(stat -c%s "$W/s2.cpio.gz")
echo "  stage2 initramfs: $S2SZ 字节"

echo "=== ② 把 Image 压成 raw deflate ==="
python3 - "$O/boot/Image-thor" "$W/root/Image.deflate" <<'PY'
import sys, zlib
src, dst = sys.argv[1], sys.argv[2]
d = open(src, "rb").read()
c = zlib.compressobj(9, zlib.DEFLATED, -15)   # raw deflate（无 gzip/zlib 头）
out = c.compress(d) + c.flush()
open(dst, "wb").write(out)
print("  Image %d -> %d 字节 (%.1f%%)" % (len(d), len(out), 100.0*len(out)/len(d)))
PY

echo "=== ③ 生成 DTB（initrd = stage2 initramfs）==="
I_HI=$(printf '%x' $(( (INITRD_ADDR >> 32) & 0xffffffff ))); I_LO=$(printf '%x' $(( INITRD_ADDR & 0xffffffff )))
E_HI=$(printf '%x' $(( ((INITRD_ADDR + S2SZ) >> 32) & 0xffffffff ))); E_LO=$(printf '%x' $(( (INITRD_ADDR + S2SZ) & 0xffffffff )))
sed "s|bootargs = \"PMOS_NOSPLASH console=tty0\";|bootargs = \"console=tty0 loglevel=7 ignore_loglevel PMOS_NOSPLASH panic=0\";\n\t\tlinux,initrd-start = <0x$I_HI 0x$I_LO>;\n\t\tlinux,initrd-end = <0x$E_HI 0x$E_LO>;|" \
    "$O/local/thor-local.dts" > "$O/local/thor-kexec.dts"
gcc -E -nostdinc -I include -I arch/arm64/boot/dts/qcom -I arch/arm64/include \
    -undef -D__DTS__ -x assembler-with-cpp "$O/local/thor-kexec.dts" -o /tmp/tk3.pre.dts 2>/dev/null
build/scripts/dtc/dtc -I dts -O dtb -o "$W/root/thor-kexec.dtb" /tmp/tk3.pre.dts 2>/dev/null
echo "  dtb: $(stat -c%s "$W/root/thor-kexec.dtb") 字节"

echo "=== ④ 编译加载器（含 puff 解压）==="
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -I "$S" \
    -DINITRD_ADDR_UL=0xa610000000UL -DINITRD_MAX=0x2000000UL \
    -o "$W/root/init" "$S/54_init_kexec_bare.c" "$S/puff.c" "$S/puff_stubs.c" 2>&1 | head -12
echo "  gcc exit=$? size=$(stat -c%s "$W/root/init" 2>/dev/null)"

echo "=== ⑤ 组装 ==="
cp -f "$W/s2.cpio.gz" "$W/root/stage2.cpio.gz"
chmod +x "$W/root/init"
ls -la "$W/root"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"
gzip -9 -f "$W/ir.cpio"
echo "  stage1 initramfs(解压后 $(stat -c%s "$W/ir.cpio") 字节, gz $(stat -c%s "$W/ir.cpio.gz"))"

echo "=== ⑥ 打 boot 镜像 ==="
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-thor" --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-barekexec3.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-barekexec3.img" | tail -3