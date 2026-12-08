#!/bin/bash
# Reproducible one-click unified build: 显示 / 触摸 / 音频(CS35L41) / Wi-Fi(WCN6855) / 蓝牙(WCN6855)
# Usage:  BUILD_unified.sh [release|debug] [out_name]
#   release : 关掉 suspend 调试项(PM_DEBUG/PM_SLEEP_DEBUG/DPM_WATCHDOG/EXPERT), 保留 PSTORE/ramoops
#   debug   : 打开上述调试项(用于 Suspend 摸底)
# 产物: out/boot/<out_name>.img  (默认 thor-unified-<mode>.img)
set -e
R=/mnt/f/thor/work/dts-mainline; O=$R/out; K=/var/tmp/kbuild; S=$R/scripts
MODE=${1:-release}
NAME=${2:-thor-unified-$MODE}
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
LOG=$O/build-$MODE.log; : > "$LOG"

echo "[1/4] kernel config ($MODE) ..." | tee -a "$LOG"
cd "$K"
if [ "$MODE" = debug ]; then
    ./scripts/config --enable DEBUG_KERNEL --enable PM_DEBUG --enable PM_SLEEP_DEBUG --enable DPM_WATCHDOG --enable EXPERT --set-val DPM_WATCHDOG_TIMEOUT 20 >>"$LOG" 2>&1
else
    ./scripts/config --disable PM_DEBUG --disable PM_SLEEP_DEBUG --disable DPM_WATCHDOG --disable EXPERT >>"$LOG" 2>&1
fi
make olddefconfig >>"$LOG" 2>&1
grep -E "CONFIG_PM_DEBUG|CONFIG_DPM_WATCHDOG=|CONFIG_PSTORE_RAM|CONFIG_DEBUG_KERNEL=" .config | tee -a "$LOG"

echo "[2/4] build Image ..." | tee -a "$LOG"
make Image -j"$(nproc)" >>"$LOG" 2>&1
cp -f arch/arm64/boot/Image "$O/boot/Image-thor-unified"

echo "[3/4] build DTB (ZR33: base + wifi/usb/audio) ..." | tee -a "$LOG"
cd "$R"
bash "$S/ZR33_audio_card.sh" thor-audio-wifi >>"$LOG" 2>&1

echo "[4/4] initramfs + boot img ($NAME) ..." | tee -a "$LOG"
THOR_AUDIO_ROOT=out/audio-root THOR_AUDIO_MODULE_DIR=out/audio-modules-full \
  BOOTARGS="console=tty0 loglevel=8 ignore_loglevel panic=30 iomem=relaxed fbcon=font=TER16x32 no_console_suspend" \
  bash -e "$S/E5_build_adsp.sh" out/boot/Image-thor-unified scripts/init_p186.c 300 \
       out/thor-audio-wifi.dtb out/boot/$NAME.img >>"$LOG" 2>&1

echo "OK -> out/boot/$NAME.img (log: build-$MODE.log)"
ls -l "$O/boot/$NAME.img"
