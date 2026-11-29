#!/bin/bash
# QEMU 全链路验证：地址都在 1GB RAM 内，第二个内核应该能起来（串口会再打一遍 Booting Linux）
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
W=/home/builder/thor-mainline/qemukexec
LOG=/mnt/f/thor/work/dts-mainline/out/qemu-full-kexec.log

bash "$S/62_relink_param.sh" 0x4a000000 "$S/purg_blob_qemu.h" /home/builder/thor-mainline/purg-qemu || exit 1

rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp}
# 第二级 initramfs
mkdir -p "$W/s2"
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -o "$W/s2/init" "$S/58_stage2_init.c" || exit 1
chmod +x "$W/s2/init"
python3 "$S/mkcpio.py" "$W/s2" "$W/s2.cpio"
gzip -9 -f "$W/s2.cpio"
S2SZ=$(stat -c%s "$W/s2.cpio.gz")

# DTB：initrd 放在 0x4c000000
I_HI=$(printf '%x' $(( (0x4c000000 >> 32) & 0xffffffff )))
I_LO=$(printf '%x' $(( 0x4c000000 & 0xffffffff )))
E_HI=$(printf '%x' $(( ((0x4c000000 + S2SZ) >> 32) & 0xffffffff )))
E_LO=$(printf '%x' $(( (0x4c000000 + S2SZ) & 0xffffffff )))
sed "s|bootargs = \"PMOS_NOSPLASH console=tty0\";|bootargs = \"console=ttyAMA0 loglevel=7 ignore_loglevel panic=0\";\n\t\tlinux,initrd-start = <0x$I_HI 0x$I_LO>;\n\t\tlinux,initrd-end = <0x$E_HI 0x$E_LO>;|" \
    "$O/local/thor-local.dts" > "$W/thor-qemu.dts"
gcc -E -nostdinc -I /home/builder/thor-mainline/linux/include \
    -I /home/builder/thor-mainline/linux/arch/arm64/boot/dts/qcom \
    -I /home/builder/thor-mainline/linux/arch/arm64/include \
    -undef -D__DTS__ -x assembler-with-cpp "$W/thor-qemu.dts" -o /tmp/tq.pre.dts 2>/dev/null
/home/builder/thor-mainline/linux/build/scripts/dtc/dtc -I dts -O dtb -o "$W/root/thor-kexec.dtb" /tmp/tq.pre.dts 2>/dev/null
echo "dtb: $(stat -c%s "$W/root/thor-kexec.dtb")"

# 裸机加载器（QEMU 地址）
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -I "$S" \
    -include "$S/purg_blob_qemu.h" \
    -DIMG_BASE=0x40000000UL -DDTB_ADDR=0x48000000UL \
    -DINITRD_ADDR_UL=0x4c000000UL \
    -o "$W/root/init" "$S/54_init_kexec_bare.c" 2>&1 | head -5
echo "gcc exit=$? size=$(stat -c%s "$W/root/init" 2>/dev/null)"
cp -f "$O/boot/Image-thor" "$W/root/Image"
cp -f "$W/s2.cpio.gz" "$W/root/stage2.cpio.gz"
chmod +x "$W/root/init"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"
gzip -9 -f "$W/ir.cpio"

echo "=== QEMU: -m 1024, 地址 0x40000000/0x48000000/0x4a000000/0x4c000000 ==="
timeout 90 qemu-system-aarch64 -machine virt -cpu cortex-a57 -m 1024 \
    -nographic -no-reboot \
    -kernel "$O/boot/Image-thor" -initrd "$W/ir.cpio.gz" \
    -append "console=ttyAMA0 loglevel=7 ignore_loglevel panic=-1" > "$LOG" 2>&1
echo "qemu exit=$?"
echo "=== 找第二级内核的痕迹 ==="
grep -n "STAGE 2\|mainline Linux on OUR\|Booting Linux" "$LOG" | tail -10
echo "=== 尾部 30 行 ==="
tail -30 "$LOG"