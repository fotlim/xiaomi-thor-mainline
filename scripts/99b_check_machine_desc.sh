#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== setup_machine_fdt (arm64) 170-215 ==="
sed -n '165,215p' "$K/arch/arm64/kernel/setup.c"
echo
echo "=== of_flat_dt_match_machine 尾部 ==="
sed -n '/unrecognized device tree list/,/^}/p' "$K/drivers/of/fdt.c"
echo
echo "=== arm64 arch_get_next_mach / mdesc_best ==="
grep -rn "arch_get_next_mach\|mdesc_best\|__dt_machine_start\|dt_machine" "$K/arch/arm64/kernel/setup.c" | head -20