#!/bin/bash
# 打第二个 initramfs：/init + /kexec + /Image + /thor-local.dtb，然后重打 boot 镜像
set -o pipefail
W=/home/builder/thor-mainline/kexecbuild
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts
KEXEC_BIN=/home/builder/thor-mainline/kexec/kexec-tools-2.0.29/build/sbin/kexec
rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp,etc}

echo "=== 编译 init ==="
aarch64-linux-gnu-gcc -static -O2 -fno-stack-protector \
    -o "$W/root/init" "$S/41_init_kexec.c" 2>&1 | head -20
echo "gcc exit=$?"
file "$W/root/init" | cut -c1-100

echo "=== 组装 initramfs ==="
cp -f "$KEXEC_BIN" "$W/root/kexec"
cp -f "$O/boot/Image-thor" "$W/root/Image"
cp -f "$O/local/thor-local.dtb" "$W/root/thor-local.dtb"
chmod +x "$W/root/init" "$W/root/kexec"
ls -la "$W/root"

python3 "$S/mkcpio.py" "$W/root" "$W/initramfs-kexec.cpio"
gzip -9 -f -k "$W/initramfs-kexec.cpio"
cp -f "$W/initramfs-kexec.cpio.gz" "$O/boot/initramfs-kexec.cpio.gz"
echo "initramfs: $(stat -c%s "$O/boot/initramfs-kexec.cpio.gz") 字节 (gz)"

echo "=== 重打 boot v4（内核 + 大 initramfs）==="
python3 "$S/bootimg_pack.py" \
  --kernel "$O/boot/Image-thor" \
  --ramdisk "$O/boot/initramfs-kexec.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 \
  --output "$O/boot/thor-boot-kexec.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-kexec.img" | tail -4
ls -la "$O/boot/thor-boot-kexec.img"