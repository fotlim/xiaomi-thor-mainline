#!/bin/bash
# Z96: kill the VT console entirely.
#
# So far: FRAMEBUFFER_CONSOLE=n did NOT stop the wedge -- logging still ends at
# the simpledrm fb0 registration, and even our own /dev/kmsg write is lost.
# That smells like the console output path (VT/tty0), not prb itself.
#
# So: CONFIG_VT_CONSOLE=n + CONFIG_VT_HW_CONSOLE_BINDING=n and no console= at
# all on the command line.  With no console driver registered printk can only
# write to the ring buffer, which is exactly what logsnap needs.
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

python3 - <<'PY'
import re
p = 'build/.config'
s = open(p).read()
def setval(cfg, val):
    global s
    pat = re.compile(r'^# %s is not set$' % cfg, re.M)
    if pat.search(s):
        s = pat.sub('%s=%s' % (cfg, val), s)
    elif re.search(r'^%s=' % cfg, s, re.M):
        s = re.sub(r'^%s=.*$' % cfg, '%s=%s' % (cfg, val), s, flags=re.M)
    else:
        s += '\n%s=%s\n' % (cfg, val)

setval('CONFIG_FRAMEBUFFER_CONSOLE', 'n')
setval('CONFIG_VT_CONSOLE', 'n')
setval('CONFIG_VT_CONSOLE_SLEEP', 'n')
setval('CONFIG_VT_HW_CONSOLE_BINDING', 'n')
open(p, 'w').write(s)
PY

make O=build olddefconfig 2>&1 | tail -3 || exit 1
grep -E 'CONFIG_VT|CONFIG_FRAMEBUFFER_CONSOLE' build/.config | head -10

echo "=== build ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -5
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-novt"
ls -l "$O/boot/Image-thor-novt"

echo "=== build logsnap image with no console= at all ==="
export BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed"
bash "$O/../scripts/E4_build_logdump.sh" "$O/boot/Image-thor-novt" \
	"$O/../scripts/init_p93.c" 100 "$O/sm8475-xiaomi-thor-fresh.dtb" "$O/boot/thor-novt.img"
echo "built thor-novt.img"