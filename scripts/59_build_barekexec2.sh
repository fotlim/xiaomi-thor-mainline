#!/bin/bash
# 完整方案：stage1(裸机加载器) 把 Image + 我们的 DTB + stage2 initramfs 一起 kexec 过去
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/barekexec2
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
IMG_BASE=0xa600000000
DTB_ADDR=0xa603000000
INITRD_ADDR=0xa610000000

rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp} "$W/s2"/{proc,dev}
cd "$K" || exit 1

echo "=== ① 第二级 initramfs（裸机 init，打印后停住）==="
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector \
    -o "$W/s2/init" "$S/58_stage2_init.c" || exit 1
chmod +x "$W/s2/init"
python3 "$S/mkcpio.py" "$W/s2" "$W/s2.cpio"
gzip -9 -f "$W/s2.cpio"
S2SZ=$(stat -c%s "$W/s2.cpio.gz")
echo "stage2 initramfs: $S2SZ 字节"

echo "=== ② 生成 DTB（带 initrd 地址 + stage2 bootargs）==="
INITRD_HEX=$(printf '%x' $((INITRD_ADDR)))
S2_END=$(printf '0x%x' $((INITRD_ADDR + S2SZ)))
S2_END_HEX=$(printf '%x' $((INITRD_ADDR + S2SZ)))
I_HI=$(printf '%x' $(( (INITRD_ADDR >> 32) & 0xffffffff )))
I_LO=$(printf '%x' $(( INITRD_ADDR & 0xffffffff )))
E_HI=$(printf '%x' $(( ((INITRD_ADDR + S2SZ) >> 32) & 0xffffffff )))
E_LO=$(printf '%x' $(( (INITRD_ADDR + S2SZ) & 0xffffffff )))
echo "  initrd: 0x$INITRD_HEX .. 0x$S2_END_HEX  (cells: $I_HI/$I_LO .. $E_HI/$E_LO)"
sed "s|bootargs = \"PMOS_NOSPLASH console=tty0\";|bootargs = \"console=tty0 loglevel=7 ignore_loglevel PMOS_NOSPLASH panic=0\";\n\t\tlinux,initrd-start = <0x$I_HI 0x$I_LO>;\n\t\tlinux,initrd-end = <0x$E_HI 0x$E_LO>;|" \
    "$O/local/thor-local.dts" > "$O/local/thor-kexec.dts"
grep -n -A3 'chosen' "$O/local/thor-kexec.dts" | head -6
gcc -E -nostdinc -I include -I arch/arm64/boot/dts/qcom -I arch/arm64/include \
    -undef -D__DTS__ -x assembler-with-cpp "$O/local/thor-kexec.dts" -o /tmp/tk.pre.dts 2>/dev/null
build/scripts/dtc/dtc -I dts -O dtb -o "$W/root/thor-kexec.dtb" /tmp/tk.pre.dts 2>/dev/null
echo "dtb: $(stat -c%s "$W/root/thor-kexec.dtb") 字节"
build/scripts/dtc/dtc -I dtb -O dts "$W/root/thor-kexec.dtb" 2>/dev/null | grep -E 'bootargs|initrd-' | head -5

echo "=== ③ 编译 stage1 裸机加载器（含 stage2 initramfs 段）==="
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -I "$S" \
    -DINITRD_ADDR_UL="0x$(printf '%x' $INITRD_ADDR)UL" -DINITRD_MAX="0x2000000UL" \
    -o "$W/root/init" "$S/54_init_kexec_bare.c" 2>&1 | head -10
echo "gcc exit=$? size=$(stat -c%s "$W/root/init" 2>/dev/null)"

echo "=== ④ 组装 stage1 initramfs ==="
cp -f "$O/boot/Image-thor" "$W/root/Image"
cp -f "$W/s2.cpio.gz" "$W/root/stage2.cpio.gz"
chmod +x "$W/root/init"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"
gzip -9 -f "$W/ir.cpio"
echo "stage1 initramfs gz: $(stat -c%s "$W/ir.cpio.gz") 字节"

echo "=== ⑤ 打 boot 镜像 ==="
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-thor" --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-barekexec2.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-barekexec2.img" | tail -3