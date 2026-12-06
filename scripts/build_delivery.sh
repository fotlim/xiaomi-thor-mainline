#!/bin/bash
# One-command reproduction of the BT+touch delivery image.
# Repo tree must already carry the verified thor display/ADSP/USB patches.
set -euo pipefail
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
repo=$(cd "$(dirname "$0")/.." && pwd)
cd /var/tmp/kbuild

# 1) config: exactly the validated 614bn2 recipe, plus the three deltas.
cp "$repo/patches/config-614bn2-working.txt" .config
./scripts/config --enable QCOM_GPI_DMA --enable TOUCHSCREEN_FTS5 \
                 --enable BT --enable BT_HCIUART --enable BT_QCA
make olddefconfig
for k in QCOM_GPI_DMA TOUCHSCREEN_FTS5 BT BT_HCIUART BT_QCA; do
	[[ $(scripts/config -s "$k") == y ]] || { echo "bad symbol $k"; exit 1; }
done
for k in QCOM_APR SND_SOC_QDSP6; do
	[[ $(scripts/config -s "$k") == m ]] || { echo "audio must stay =m: $k"; exit 1; }
done

# 2) driver + its Kconfig/Makefile hooks + the geni-spi GPI fix.
python3 - <<'PY'
from pathlib import Path
p = Path('drivers/input/touchscreen/Kconfig')
s = p.read_text()
if 'config TOUCHSCREEN_FTS5\n' not in s:
    head, end, tail = s.rpartition('\nendif')
    assert end and not tail.strip()
    p.write_text(head + '\n\nconfig TOUCHSCREEN_FTS5\n\ttristate "ST FingerTipS SPI on Xiaomi thor"\n'
                 '\tdepends on SPI && OF && GPIOLIB && REGULATOR\n' + end + tail)
m = Path('drivers/input/touchscreen/Makefile')
s = m.read_text()
if '$(CONFIG_TOUCHSCREEN_FTS5)' not in s:
    with m.open('a') as f:
        f.write('obj-$(CONFIG_TOUCHSCREEN_FTS5) += fts5.o\n')
PY
cp "$repo/patches/fts5.c" drivers/input/touchscreen/fts5.c
if git apply --check "$repo/patches/geni-spi-gpi-message-status.patch" 2>/dev/null; then
	git apply "$repo/patches/geni-spi-gpi-message-status.patch"
else
	git apply --reverse --check "$repo/patches/geni-spi-gpi-message-status.patch"
fi

# 3) build + package.
make -j12 Image
cp arch/arm64/boot/Image "$repo/out/boot/Image-thor-delivery"
cd "$repo"
THOR_BT_ADDR=${THOR_BT_ADDR:-02:e8:fa:bb:ed:5f} bash scripts/ZR20_final.sh thor-delivery
bash -e scripts/E5_build_adsp.sh out/boot/Image-thor-delivery scripts/init_p186.c 300 \
	out/thor-delivery.dtb out/boot/thor-full-bt-touch.img
python3 scripts/verify_bootimg.py out/boot/thor-full-bt-touch.img | tail -3
sha256sum out/boot/thor-full-bt-touch.img
