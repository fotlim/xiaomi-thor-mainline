#!/bin/bash
C=/home/builder/thor-mainline/linux/build/.config
for k in SOFTLOCKUP_DETECTOR HARDLOCKUP_DETECTOR HARDLOCKUP_DETECTOR_PERF LOCKUP_DETECTOR_ALWAYS_ON DETECT_HUNG_TASK BOOTPARAM_SOFTLOCKUP_PANIC BOOTPARAM_HARDLOCKUP_PANIC BOOTPARAM_HUNG_TASK_PANIC WQ_WATCHDOG PANIC_TIMEOUT PANIC_ON_OOPS MAGIC_SYSRQ_DEFAULT_ENABLE DEBUG_BUGVERBOSE QCOM_WDT ARM_SDE_INTERFACE; do
  a=$(grep -E "^CONFIG_${k}=" "$C" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$C" | head -1)
  if [ -n "$a" ]; then echo "  $a"; elif [ -n "$b" ]; then echo "  $b"; else echo "  (absent) $k"; fi
done