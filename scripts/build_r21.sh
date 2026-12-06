#!/bin/bash
# Reproduce the experimental kernel in the prepared thor 6.14 build tree.
# This must already contain the known-good thor-full display/ADSP/USB patches.
set -euo pipefail
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
repo=$(cd "$(dirname "$0")/.." && pwd); cd /var/tmp/kbuild
stage=$repo/out/validation/r21; mkdir -p "$stage"
cp .config "$stage/config-before-$(date +%s)"
python3 - <<'PY'
from pathlib import Path
p=Path('drivers/input/touchscreen/Kconfig'); s=p.read_text()
if 'config TOUCHSCREEN_FTS5\n' not in s:
    before,end,after=s.rpartition('\nendif'); assert end and not after.strip()
    p.write_text(before+'\n\nconfig TOUCHSCREEN_FTS5\n\ttristate "ST FingerTipS SPI on Xiaomi thor"\n\tdepends on SPI && OF && GPIOLIB && REGULATOR\n'+end+after)
p=Path('drivers/input/touchscreen/Makefile'); s=p.read_text()
if '$(CONFIG_TOUCHSCREEN_FTS5)' not in s:
    with p.open('a') as stream: stream.write('obj-$(CONFIG_TOUCHSCREEN_FTS5) += fts5.o\n')
PY
if git apply --check "$repo/patches/geni-spi-gpi-message-status.patch" 2>/dev/null; then
    git apply "$repo/patches/geni-spi-gpi-message-status.patch"
else
    git apply --reverse --check "$repo/patches/geni-spi-gpi-message-status.patch" || exit 1
fi
cp "$repo/patches/fts5.c" drivers/input/touchscreen/fts5.c
cp "$repo/patches/config-614bn2-working.txt" .config
./scripts/config --enable QCOM_GPI_DMA --enable TOUCHSCREEN_FTS5
make olddefconfig
./scripts/diffconfig "$repo/patches/config-614bn2-working.txt" .config | tee "$stage/config.diff"
for k in DRM_MSM DRM_PANEL_XIAOMI_L138 DRM_DISPLAY_DSC_HELPER TOUCHSCREEN_FTS5 QCOM_GPI_DMA SPI_QCOM_GENI PINCTRL_SM8450; do [[ $(scripts/config -s "$k") == y ]]; done
for k in BT BT_QCA BT_HCIUART QCOM_APR SND_SOC_QDSP6; do [[ $(scripts/config -s "$k") == m ]]; done
make -j12 Image
cp arch/arm64/boot/Image "$repo/out/boot/Image-thor-r21"
bash "$repo/scripts/prepare_bt_modules.sh"
