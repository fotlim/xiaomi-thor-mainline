#!/bin/bash
# Z93: rebuild the kernel WITHOUT CONFIG_FRAMEBUFFER_CONSOLE.
#
# The kmsg snapshots stop exactly at "Console: switching to colour frame buffer
# device" -- fbcon takes over tty0, its draw path wedges, and one printk record
# never gets committed, which wedges the reader too.  We do not need a screen
# console any more (logsnap writes dmesg to the UFS and we read it from Android),
# so drop fbcon entirely: tty0 falls back to dummycon, printk stays clean.
#
# DRM/simpledrm is kept so a framebuffer device still exists for later work.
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
setval('CONFIG_SOFTLOCKUP_DETECTOR', 'n')
setval('CONFIG_HARDLOCKUP_DETECTOR', 'n')
setval('CONFIG_BOOTPARAM_HUNG_TASK_PANIC', 'n')
open(p, 'w').write(s)
PY

make O=build olddefconfig 2>&1 | tail -3 || exit 1
grep -E 'CONFIG_FRAMEBUFFER_CONSOLE|CONFIG_DRM_SIMPLEDRM|CONFIG_VT_CONSOLE' build/.config

echo "=== build ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -5
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-nofb"
ls -l "$O/boot/Image-thor-nofb"