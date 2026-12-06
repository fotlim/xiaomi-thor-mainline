#!/bin/bash
set -euo pipefail
p=$(cd "$(dirname "$0")/.." && pwd)
cd "$p"
echo -n "BT max-speed="
fdtget out/thor-r21-native.dtb /soc@0/geniqup@8c0000/serial@894000/bluetooth max-speed
read -r THOR_BT_MODULE_DIR < out/validation/r21/module-dir
export THOR_BT_MODULE_DIR
bash -e scripts/E5_build_adsp.sh "$p/out/boot/Image-thor-r21-gpi" "$p/scripts/init_p186.c" 300 "$p/out/thor-r21-native.dtb" "$p/out/boot/thor-r21-gpi3.img" > out/validation/r21/pack-fix3.log
python3 scripts/verify_bootimg.py out/boot/thor-r21-gpi3.img | tail -2
cd /var/tmp/kbuild
git diff drivers/bluetooth/btqca.c > "$p/patches/btqca-segment-logging.patch"
wc -l "$p/patches/btqca-segment-logging.patch"
