#!/bin/bash
# Z83: rebuild kernel with softlockup + hardlockup detectors that PANIC.
#
# The box freezes while merely sleeping.  A freeze is either
#   - an RCU stall          (kernel.panic_on_rcu_stall=1 handles it), or
#   - a soft lockup         (a task hogging a CPU in kernel mode > 20 s), or
#   - a hard lockup         (a CPU stuck with interrupts off).
# Turning both lockup detectors on WITH panic turns "silent hang, watchdog
# reboot at 150 s" into "panic at ~20-40 s", which the delay channel measures.
#
# SCSI_LOGGING is switched OFF again: it is proven irrelevant and only slows
# everything down.
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
cd "$K" || exit 1

echo "=== config ==="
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

setval('CONFIG_SCSI_LOGGING', 'n')
setval('CONFIG_SOFTLOCKUP_DETECTOR', 'y')
setval('CONFIG_BOOTPARAM_SOFTLOCKUP_PANIC', 'y')
setval('CONFIG_BOOTPARAM_SOFTLOCKUP_PANIC_VALUE', '1')
setval('CONFIG_HARDLOCKUP_DETECTOR', 'y')
setval('CONFIG_BOOTPARAM_HARDLOCKUP_PANIC', 'y')
setval('CONFIG_BOOTPARAM_HARDLOCKUP_PANIC_VALUE', '1')
setval('CONFIG_DETECT_HUNG_TASK', 'y')
setval('CONFIG_DEFAULT_HUNG_TASK_TIMEOUT', '20')
setval('CONFIG_BOOTPARAM_HUNG_TASK_PANIC', 'y')
setval('CONFIG_BOOTPARAM_HUNG_TASK_PANIC_VALUE', '1')
open(p, 'w').write(s)
PY

make O=build olddefconfig 2>&1 | tail -3 || exit 1
grep -E 'CONFIG_(SOFTLOCKUP|HARDLOCKUP|DETECT_HUNG|SCSI_LOGGING)' build/.config

echo "=== build ==="
make O=build -j"$(nproc)" Image 2>&1 | tail -6
cp -f build/arch/arm64/boot/Image "$O/boot/Image-thor-lk"
ls -l "$O/boot/Image-thor-lk"