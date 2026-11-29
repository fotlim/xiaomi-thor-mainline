#!/bin/bash
# K6：为「把日志搬到屏幕/内存」铺路的内核配置
#   1) STRICT_DEVMEM=n      -> 用户态 /dev/mem 可以读写任意物理内存（存日志到高位 RAM）
#   2) SYSFB_SIMPLEFB=y     -> simple-framebuffer 的 DT 节点真的会被 simpledrm 绑定，/dev/fb0 有保证
#   3) PSTORE_RAM=y         -> 以后要用 ramoops 时不用再重编
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
CFG="$K/build/.config"
cd "$K" || exit 1
S=scripts/config

echo "=== 打开 ==="
"$S" --file "$CFG" --enable SYSFB
"$S" --file "$CFG" --enable SYSFB_SIMPLEFB
"$S" --file "$CFG" --enable DRM_SIMPLEDRM
"$S" --file "$CFG" --enable DEVMEM
"$S" --file "$CFG" --disable STRICT_DEVMEM
"$S" --file "$CFG" --enable PSTORE_RAM
"$S" --file "$CFG" --enable PSTORE_CONSOLE
make O=build olddefconfig 2>&1 | tail -2

echo "=== 确认 ==="
for k in STRICT_DEVMEM SYSFB SYSFB_SIMPLEFB DRM_SIMPLEDRM DEVMEM PSTORE_RAM PSTORE_CONSOLE FB FRAMEBUFFER_CONSOLE REGULATOR_RPMH SCSI_UFS_QCOM; do
  a=$(grep -E "^CONFIG_${k}=" "$CFG" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$CFG" | head -1)
  echo "  ${a:-${b:-（缺失）}}"
done

echo "=== 编译 ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -4
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-devmem"
ls -l "$O/boot/Image-thor-devmem"