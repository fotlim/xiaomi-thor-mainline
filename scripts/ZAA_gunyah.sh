#!/bin/bash
V=/mnt/f/thor/work/dts-mainline/dt/device/thor-fdt.dts
echo "=== tlmm-vm-mem-access node ==="
sed -n '12558,12575p' "$V"
echo
echo "=== gunyah / hypervisor nodes in vendor DT ==="
grep -n -i 'gunyah\|hypervisor\|hvc-allowed' "$V" | head -15
echo
echo "=== our boot: any hypervisor hints in the early kmsg we captured ==="
grep -i 'gunyah\|hypervisor\|hvc' /mnt/f/thor/work/dts-mainline/out/kmsg-seg0.txt | head -10