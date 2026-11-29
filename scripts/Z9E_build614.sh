#!/bin/bash
# Z9E: build linux-6.14 with the ported config + THOR ufshcd patch.
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
OUT=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

echo "=== force console off again (olddefconfig re-enabled VT_CONSOLE) ==="
python3 - <<'PY'
import re
p = '.config'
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
setval('CONFIG_VT_CONSOLE', 'n')
setval('CONFIG_VT_CONSOLE_SLEEP', 'n')
setval('CONFIG_VT_HW_CONSOLE_BINDING', 'n')
setval('CONFIG_FRAMEBUFFER_CONSOLE', 'n')
setval('CONFIG_SOFTLOCKUP_DETECTOR', 'n')
setval('CONFIG_HARDLOCKUP_DETECTOR', 'n')
open(p, 'w').write(s)
PY

export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
make olddefconfig 2>&1 | tail -3

grep -E '^# CONFIG_VT_CONSOLE|^# CONFIG_FRAMEBUFFER_CONSOLE|^CONFIG_SCSI_UFS_QCOM|^CONFIG_CLK_SM8450' .config

echo "=== build Image (this takes a while on F:) ==="
date
make -j16 Image 2>&1 | tail -25
date
cp -f arch/arm64/boot/Image "$OUT/boot/Image-thor-614"
ls -l "$OUT/boot/Image-thor-614"