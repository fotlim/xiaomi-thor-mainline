#!/bin/bash
# 完整实验构建：内核(内建UFS) + 我们的 DTB(真内存图+initrd指针) + initramfs(写日志版)
# 用法: E4_build_logdump.sh [IMAGE] [INIT_SRC] [WD_SECONDS]
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
S=/mnt/f/thor/work/dts-mainline/scripts
L="$S/loader"
O=/mnt/f/thor/work/dts-mainline/out
W=/home/builder/thor-mainline/logdump
CC=aarch64-linux-gnu-gcc
LD=aarch64-linux-gnu-ld
OC=aarch64-linux-gnu-objcopy
IMG="${1:-$O/boot/Image-thor-ufs}"
INIT_SRC="${2:-$S/init_logdump.c}"
WD="${3:-90}"
SRCDTB="${4:-$O/sm8475-xiaomi-thor.dtb}"
INITRD_ADDR=0xd8000000
OUT="${5:-$O/boot/thor-boot-logdump.img}"
ACT="${6:-7}"

rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp}
mkdir -p "$W/root/lib/firmware/qcom/sm8450"
echo "=== ⓪ 固件：ADSP ==="
cp -f /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/* "$W/root/lib/firmware/qcom/sm8450/" || exit 1
du -sh "$W/root/lib/firmware/qcom/sm8450"
mkdir -p "$W/root/lib/firmware/ath11k/WCN6855/hw2.0"
cp -f /mnt/f/thor/work/dts-mainline/firmware/ath11k/WCN6855/hw2.0/* "$W/root/lib/firmware/ath11k/WCN6855/hw2.0/" || exit 1
# WCN6855 on thor reports hw2.1; ath11k requests ath11k/WCN6855/hw2.1/*. Vendor fw is 2.1 content.
mkdir -p "$W/root/lib/firmware/ath11k/WCN6855/hw2.1"
cp -f /mnt/f/thor/work/dts-mainline/firmware/ath11k/WCN6855/hw2.0/* "$W/root/lib/firmware/ath11k/WCN6855/hw2.1/" || exit 1
du -sh "$W/root/lib/firmware/ath11k"
# GPU 固件：驱动按 qcom/<name> 查找，放到扁平 /lib/firmware/qcom/
mkdir -p "$W/root/lib/firmware/qcom"
cp -f /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/a730_zap.* /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/a730_sqe.fw /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/gmu_gen70000.bin "$W/root/lib/firmware/qcom/" || exit 1
ls "$W/root/lib/firmware/qcom/" | head
# BT 固件：hci_qca 对 wcn6855 会加 "qca/" 前缀，实测请求 qca/qcom/qca6490/<name>，故落盘到该路径
mkdir -p "$W/root/lib/firmware/qca/qcom/qca6490" "$W/root/lib/firmware/qcom/qca6490" "$W/root/lib/firmware/qca"
cp -f /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/hpbtfw20.tlv /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/hpnv20.bin "$W/root/lib/firmware/qca/qcom/qca6490/" || exit 1
cp -f /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/hpbtfw20.tlv /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/hpnv20.bin "$W/root/lib/firmware/qcom/qca6490/" || exit 1
# 上游 WCN6855 正式命名（ROM 0x201 匹配）：qca/hpbtfw21.tlv + qca/hpnv21.bin
cp -f /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/hpbtfw21.tlv /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/hpnv21.bin "$W/root/lib/firmware/qca/" || exit 1
# WCN6855 的 GF 版本需要 hpnv21g.bin（soc_id 带 QCA_HSP_GF_SOC_ID 时驱动自动选 g 变体）
cp -f /mnt/f/thor/work/dts-mainline/firmware/qcom/sm8450/hpnv21g.bin "$W/root/lib/firmware/qca/" || exit 1
ls -l "$W/root/lib/firmware/qca/"
# regulatory.db (wireless-regdb) -> /lib/firmware (cfg80211 world/country rules)
cp -f /mnt/f/thor/work/dts-mainline/firmware/regdb/regulatory.db /mnt/f/thor/work/dts-mainline/firmware/regdb/regulatory.db.p7s "$W/root/lib/firmware/" || exit 1
ls -l "$W/root/lib/firmware/regulatory.db"
# MPSS modem firmware (modem.mdt + modem.bXX) -> /lib/firmware (PAS default "modem.mdt")
# THOR_SKIP_MODEM=1 可跳过（fastboot boot 有 ~114MB 上限，只做持久化/显示等测试时不需要 modem）
if [[ "${THOR_SKIP_MODEM:-0}" != "1" ]]; then
  mkdir -p "$W/root/lib/firmware"
  cp -f /mnt/f/thor/work/dts-mainline/firmware/modems/* "$W/root/lib/firmware/" || exit 1
  ls "$W/root/lib/firmware/"modem.mdt >/dev/null 2>&1 && echo "modem fw staged: $(ls /mnt/f/thor/work/dts-mainline/firmware/modems | wc -l) files"
else
  echo "  [skip] modem firmware (THOR_SKIP_MODEM=1)"
fi

if [[ -n ${THOR_AUDIO_ROOT:-} ]]; then
  echo "=== ⓪b 音频运行时（fastrpc/adsprpcd）==="
  cp -a "$THOR_AUDIO_ROOT/." "$W/root/"
  du -sh "$W/root/usr" "$W/root/lib" | tail -5
fi
if [[ -n ${THOR_AUDIO_MODULE_DIR:-} ]]; then
  echo "=== ⓪c 音频 QDSP6 模块 ==="
  test -s "$THOR_AUDIO_MODULE_DIR/order" || exit 1
  mkdir -p "$W/root/lib/thor-audio" || exit 1
  cp "$THOR_AUDIO_MODULE_DIR"/*.ko "$THOR_AUDIO_MODULE_DIR/order" "$W/root/lib/thor-audio/" || exit 1
  du -sh "$W/root/lib/thor-audio"
fi

echo "=== ① init: $INIT_SRC ==="
$CC -nostdlib -static -O2 -fno-stack-protector -fno-builtin -o "$W/root/init" "$INIT_SRC" || exit 1
chmod +x "$W/root/init"
ls -l "$W/root/init"
if [ -f "$S/drmtest.c" ]; then
  echo "=== ①b drmtest ==="
  if $CC -static -O2 -o "$W/root/drmtest" "$S/drmtest.c" -I/var/tmp/kbuild/include/uapi -I/var/tmp/kbuild/include 2>/dev/null; then
    chmod +x "$W/root/drmtest"; ls -l "$W/root/drmtest"
  else echo "  drmtest build FAILED"; fi
fi
if [ -f "$S/attach.c" ]; then
  echo "=== ①d attach ==="
  if $CC -static -O2 -o "$W/root/attach" "$S/attach.c" 2>/dev/null; then
    chmod +x "$W/root/attach"; ls -l "$W/root/attach"
  else echo "  attach build FAILED (skipped)"; fi
fi
if [ -f "$S/hcitest.c" ]; then
  echo "=== ①e hcitest ==="
  if $CC -static -O2 -o "$W/root/hcitest" "$S/hcitest.c" 2>/dev/null; then
    chmod +x "$W/root/hcitest"; ls -l "$W/root/hcitest"
  else echo "  hcitest build FAILED (skipped)"; fi
fi
if [ -f "$S/evread.c" ]; then
  echo "=== ①f evread ==="
  if $CC -static -O2 -Wall -o "$W/root/evread" "$S/evread.c" 2>/dev/null; then
    chmod +x "$W/root/evread"; ls -l "$W/root/evread"
  else echo "  evread build FAILED (skipped)"; fi
fi
if [[ -f "$S/load_bt_modules.c" ]]; then
  echo "=== ①g modload ==="
  if $CC -static -O2 -Wall -Werror -o "$W/root/btload" "$S/load_bt_modules.c"; then
    chmod +x "$W/root/btload"; ls -l "$W/root/btload"
  else echo "  btload build FAILED"; exit 1; fi
fi
if [[ -n ${THOR_BT_MODULE_DIR:-} ]]; then
  test -s "$THOR_BT_MODULE_DIR/order" || exit 1
  mkdir -p "$W/root/lib/thor-bt" || exit 1
  cp "$THOR_BT_MODULE_DIR"/*.ko "$THOR_BT_MODULE_DIR/order" "$W/root/lib/thor-bt/" || exit 1
fi
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio" || exit 1
gzip -9 -f "$W/ir.cpio"
ISZ=$(stat -c%s "$W/ir.cpio.gz")
echo "  initramfs = $ISZ 字节"

echo "=== ② DTB: 真内存图 + initrd 指针 + 参数 ==="
python3 "$S/dtb_setmem.py" "$SRCDTB" "$W/dtb1.dtb" || exit 1
python3 - "$W/dtb1.dtb" "$W/dtb2.dtb" "$INITRD_ADDR" "$ISZ" <<'PY'
import sys, struct, libfdt
src, dst, addr, size = sys.argv[1], sys.argv[2], int(sys.argv[3], 0), int(sys.argv[4])
fdt = libfdt.Fdt(bytearray(open(src, 'rb').read()))
ch = fdt.path_offset('/chosen')
for p in ('linux,initrd-start', 'linux,initrd-end'):
    try: fdt.delprop(ch, p)
    except Exception: pass
fdt.setprop(ch, 'linux,initrd-start', struct.pack('>2I', addr >> 32, addr & 0xffffffff))
fdt.setprop(ch, 'linux,initrd-end',   struct.pack('>2I', (addr+size) >> 32, (addr+size) & 0xffffffff))
fdt.setprop_str(ch, 'bootargs',
    __import__('os').environ.get('BOOTARGS',
    'console=tty0 loglevel=8 ignore_loglevel panic=30 iomem=relaxed fbcon=font:TER16x32 no_console_suspend'))
open(dst, 'wb').write(bytes(fdt.as_bytearray()))
print('  wrote', dst)
PY

echo "=== ③ 载荷（内核 + DTB + initramfs）==="
$CC -c -o "$W/head.o" "$L/loader_head.S" \
    "-DIMG_FILE=\"$IMG\"" "-DDTB_FILE=\"$W/dtb2.dtb\"" "-DINITRD_FILE=\"$W/ir.cpio.gz\"" || exit 1
$CC -c -O2 -o "$W/loader.o" "$L/loader.c" -DACT="$ACT" -DWD_SECONDS="$WD" \
    -ffreestanding -fno-builtin -fno-stack-protector \
    -mgeneral-regs-only -march=armv8-a -mno-outline-atomics \
    -fno-pic -fno-common ${EXTRA_LOADER_CFLAGS} || exit 1
$LD -T "$L/loader.ld" -nostdlib -static -o "$W/stage0.elf" "$W/head.o" "$W/loader.o" || exit 1
$OC -O binary "$W/stage0.elf" "$W/stage0.bin" || exit 1
BLOB=$((16#$(aarch64-linux-gnu-nm "$W/stage0.elf" | awk '/__blob_size/{print $1}')))
truncate -s "$BLOB" "$W/stage0.bin"
echo "  载荷 = $(stat -c%s "$W/stage0.bin") 字节 (内核 $(stat -c%s "$IMG"))"

echo "=== ④ 打镜像 ==="
python3 "$S/bootimg_pack.py" --kernel "$W/stage0.bin" \
  --ramdisk "$W/ir.cpio.gz" --cmdline "console=tty0" \
  --header-version 4 --page-size 4096 --output "$OUT" || exit 1
python3 "$S/verify_bootimg.py" "$OUT" | tail -3
ls -l "$OUT"