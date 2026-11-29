#!/bin/bash
# Z74: rebuild kernel with SCSI_LOGGING + DETECT_HUNG_TASK so that a stuck
# UFS write prints the offending scsi command and a Call trace to fbcon.
# Also keeps the THORSTEP markers in ufs-qcom.c (same base as Image-thor-step).
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

F=drivers/ufs/host/ufs-qcom.c
if [ -f "$F.orig-thor" ]; then
	cp -f "$F.orig-thor" "$F"
	python3 /mnt/f/thor/work/dts-mainline/scripts/Z32_marksteps.py "$F" || exit 1
fi

echo "=== config: SCSI_LOGGING + DETECT_HUNG_TASK ==="
python3 - <<'PY'
import re
p = 'build/.config'
s = open(p).read()
def enable(cfg, val='y'):
    global s
    pat = re.compile(r'^# %s is not set$' % cfg, re.M)
    if pat.search(s):
        s = pat.sub('%s=%s' % (cfg, val), s)
    elif re.search(r'^%s=' % cfg, s, re.M):
        s = re.sub(r'^%s=.*$' % cfg, '%s=%s' % (cfg, val), s, flags=re.M)
    else:
        s += '\n%s=%s\n' % (cfg, val)
enable('CONFIG_SCSI_LOGGING')
enable('CONFIG_DETECT_HUNG_TASK')
enable('CONFIG_DEFAULT_HUNG_TASK_TIMEOUT', '20')
enable('CONFIG_MAGIC_SYSRQ')
enable('CONFIG_PSTORE_CONSOLE')
open(p, 'w').write(s)
PY

make O=build olddefconfig 2>&1 | tail -3 || exit 1
grep -E 'CONFIG_SCSI_LOGGING|CONFIG_DETECT_HUNG_TASK|CONFIG_DEFAULT_HUNG_TASK_TIMEOUT' build/.config

echo "=== build ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -6
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-hung"
ls -l "$O/boot/Image-thor-hung"