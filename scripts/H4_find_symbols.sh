#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== 稳压器相关 Kconfig 符号 ==="
grep -rn "^config REGULATOR_.*RPMH\|^config REGULATOR_QCOM\|^config REGULATOR_RPMH" "$K/drivers/regulator/Kconfig" | head
echo
echo "=== 所有含 RPMH 的 Kconfig 符号（前 20）==="
grep -rn "^config .*RPMH" "$K/drivers/regulator/Kconfig" "$K/drivers/soc/qcom/Kconfig" "$K/drivers/clk/qcom/Kconfig" 2>/dev/null | head -20
echo
echo "=== PMIC GPIO / pinctrl 符号 ==="
grep -rn "^config .*SPMI.*GPIO\|^config PINCTRL_SPMI\|^config .*PMIC_GPIO" "$K/drivers/pinctrl/qcom/Kconfig" "$K/drivers/pinctrl/Kconfig" 2>/dev/null | head
echo
echo "=== 当前 config 里 rpmh 相关的既有项 ==="
grep -E "RPMH" "$K/build/.config" | head -20