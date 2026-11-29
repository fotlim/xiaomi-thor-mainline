#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=300 iomem=relaxed'

echo "=== 找 usb 节点的确切路径 ==="
dtc -q -I dtb -O dts "$O/thor-ramoops.dtb" -o /tmp/b.dts
python3 - <<'PY'
import re
lines = open('/tmp/b.dts').read().split('\n')
stack = []
for l in lines:
    s = l.strip()
    m = re.match(r'^([a-zA-Z0-9,._@+-]+)\s*\{', s)
    if m:
        stack.append(m.group(1))
        name = m.group(1)
        if name.startswith('usb@') or name.startswith('ufshc@'):
            print('/' + '/'.join(stack))
    elif s.startswith('}'):
        if stack:
            stack.pop()
PY

echo "=== X2: ufshc 关 + usb 关 ==="
python3 "$S/dtb_variant.py" "$O/var-x1.dtb" "$O/var-x2.dtb" \
  --set /soc@0/usb@a6f8800/status=disabled || exit 1
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-pin" "$S/init_p7.c" 900 \
  "$O/var-x2.dtb" "$O/boot/thor-x2.img" 7 2>&1 | tail -2
ls -l "$O/boot/thor-ctl.img" "$O/boot/thor-x1.img" "$O/boot/thor-x2.img"