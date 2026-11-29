#!/bin/bash
cd /home/builder/thor-mainline/linux/build || exit 1

echo "=== ufshcd_init 地址 ==="
SYM=$(aarch64-linux-gnu-nm vmlinux | awk '/ ufshcd_init$/{print $1}')
echo "sym=$SYM"
[ -z "$SYM" ] && exit 1

python3 - "$SYM" <<'PY'
import sys
print("base =", int(sys.argv[1], 16))
print("+0x1c7 =", hex(int(sys.argv[1], 16) + 0x1c7))
PY
START=$SYM
END=$(printf '%x' $((16#$SYM + 0x2c0)))
aarch64-linux-gnu-objdump -d --start-address=0x$START --stop-address=0x$END vmlinux | sed -n '1,90p'