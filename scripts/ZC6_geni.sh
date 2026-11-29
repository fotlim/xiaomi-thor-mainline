#!/bin/bash
K=/mnt/f/thor/work/kernels/linux-6.14
echo "=== geniqup@9c0000 的 compatible ==="
grep -n -A8 'qupv3_id_2: geniqup@9c0000' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | head -14
echo "=== i2c@994000 节点 ==="
sed -n '/i2c5: i2c@994000/,/};/p' "$K/arch/arm64/boot/dts/qcom/sm8450.dtsi" | head -20
echo "=== 谁在驱动 geni-se-qup ==="
grep -rln 'geni-se-qup' "$K/drivers" | head -5
echo "=== 配置 ==="
grep -nE 'CONFIG_(SERIAL_MSM_GENI|I2C_QCOM_GENI|SPI_QCOM_GENI|QCOM_GENI|GENI)' "$K/.config"
echo "=== i2c-qcom-geni.c 里的 EPROBE_DEFER ==="
grep -n 'EPROBE_DEFER\|pinctrl' "$K/drivers/i2c/busses/i2c-qcom-geni.c" | head -10