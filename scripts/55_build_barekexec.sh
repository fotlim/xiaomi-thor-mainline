#!/bin/bash
# 打包裸机 kexec 方案：/init(裸机加载器) + /Image + /thor-kexec.dtb
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/barekexec
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp}
cd "$K" || exit 1

echo "=== 生成给第二级内核用的 DTB（bootargs 带 panic=10）==="
sed 's|bootargs = "PMOS_NOSPLASH console=tty0";|bootargs = "console=tty0 loglevel=7 ignore_loglevel PMOS_NOSPLASH panic=10";|' \
    "$O/local/thor-local.dts" > "$O/local/thor-kexec.dts"
grep -n 'bootargs' "$O/local/thor-kexec.dts" | head -2
gcc -E -nostdinc -I include -I arch/arm64/boot/dts/qcom -I arch/arm64/include \
    -undef -D__DTS__ -x assembler-with-cpp "$O/local/thor-kexec.dts" -o /tmp/thor-kexec.pre.dts 2>/tmp/thor-kexec.cpp.err
echo "cpp exit=$?"
build/scripts/dtc/dtc -I dts -O dtb -o "$W/root/thor-kexec.dtb" /tmp/thor-kexec.pre.dts 2>/tmp/thor-kexec.dtc.err
echo "dtc exit=$? size=$(stat -c%s "$W/root/thor-kexec.dtb" 2>/dev/null)"
build/scripts/dtc/dtc -I dtb -O dts "$W/root/thor-kexec.dtb" 2>/dev/null | grep -m1 'bootargs'

echo "=== 编译裸机加载器 ==="
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector \
    -I "$S" -o "$W/root/init" "$S/54_init_kexec_bare.c" 2>&1 | head -10
echo "gcc exit=$?  size=$(stat -c%s "$W/root/init" 2>/dev/null)"

echo "=== 组装 initramfs ==="
cp -f "$O/boot/Image-thor" "$W/root/Image"
chmod +x "$W/root/init"
ls -la "$W/root"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"
gzip -9 -f -k "$W/ir.cpio"
echo "initramfs gz: $(stat -c%s "$W/ir.cpio.gz") 字节"

echo "=== 打 boot 镜像 ==="
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-thor" --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-barekexec.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-barekexec.img" | tail -3