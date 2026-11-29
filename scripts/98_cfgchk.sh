#!/bin/bash
C=/home/builder/thor-mainline/build-slim/.config
echo "size=$(stat -c%s "$C" 2>/dev/null)"
for k in DEVMEM STRICT_DEVMEM DEVTMPFS DEVTMPFS_MOUNT PROC_FS SYSFS TMPFS ARM_PSCI_FW ARM_GIC ARM_GIC_V3 ARM_ARCH_TIMER ARCH_QCOM SIMPLE_FRAMEBUFFER FRAMEBUFFER_CONSOLE DRM PRINTK PSTORE PSTORE_RAM PSTORE_CONSOLE SERIAL_AMBA_PL011 TTY MAGIC_SYSRQ BINFMT_ELF BLK_DEV_INITRD RD_GZIP KEXEC KEXEC_CORE PM_SLEEP_SMP SUSPEND ARM64_4K_PAGES ARM64_VA_BITS; do
  a=$(grep -E "^CONFIG_${k}=" "$C" | head -1)
  b=$(grep -E "^# CONFIG_${k} is not set" "$C" | head -1)
  if [ -n "$a" ]; then echo "  $a"; elif [ -n "$b" ]; then echo "  $b"; else echo "  (absent) $k"; fi
done