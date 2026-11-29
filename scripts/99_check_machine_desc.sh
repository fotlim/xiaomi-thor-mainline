#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== setup_machine_fdt / 无匹配行为 ==="
grep -n "unrecognized\|machine_desc\|of_flat_dt_match_machine" "$K/arch/arm64/kernel/setup.c" | head -20
echo
echo "=== parse_early_param 调用位置（arm64 setup_arch 顺序）==="
grep -n "setup_machine_fdt\|setup_machine_tags\|parse_early_param\|early_fixmap_init" "$K/arch/arm64/kernel/setup.c" | head -20
echo
echo "=== ARCH_QCOM 的 machine_desc ==="
grep -rn "DT_MACHINE_START" "$K/arch/arm64/kernel/" | head
grep -n "QCOM" "$K/arch/arm64/Kconfig.platforms" | head -20
echo
echo "=== of_flat_dt_match_machine 返回值 ==="
sed -n '/of_flat_dt_match_machine/,/^}/p' "$K/drivers/of/fdt.c" | head -40