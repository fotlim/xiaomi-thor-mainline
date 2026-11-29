#!/bin/bash
# 打上游需要的 4 个补丁（3 个 binding 缺口 + 1 个平台 dtsi bug），并留原始副本用于出 diff
set -o pipefail
K=/home/builder/thor-mainline/linux
D=/mnt/f/thor/work/dts-mainline/out/patches
mkdir -p "$D"
cd "$K" || exit 1

# 保存原始文件（只存一次）
for f in arch/arm64/boot/dts/qcom/sm8475.dtsi \
         Documentation/devicetree/bindings/arm/qcom.yaml \
         Documentation/devicetree/bindings/phy/qcom,snps-eusb2-phy.yaml ; do
  b=$(basename "$f")
  [ -f "$D/$b.orig" ] || cp "$f" "$D/$b.orig"
done

python3 - "$K" <<'PY'
import sys, os
K = sys.argv[1]

# 1) qcom.yaml: 注册 sm8475 家族（本树里已有 diting / pong 两个设备）
p = os.path.join(K, "Documentation/devicetree/bindings/arm/qcom.yaml")
s = open(p, encoding="utf-8").read()
anchor = """      - items:
          - enum:
              - qcom,sm8450-hdk
              - qcom,sm8450-qrd
              - sony,pdx223
              - sony,pdx224
          - const: qcom,sm8450
"""
add = """
      - items:
          - enum:
              - nothing,pong
              - xiaomi,diting
              - xiaomi,thor
          - const: qcom,sm8475
"""
if "qcom,sm8475" not in s:
    assert anchor in s, "qcom.yaml anchor not found"
    s = s.replace(anchor, anchor + add, 1)
    open(p, "w", encoding="utf-8").write(s)
    print("[patch] qcom.yaml: +qcom,sm8475 (nothing,pong / xiaomi,diting / xiaomi,thor)")

# 2) eUSB2 PHY binding: sm8475 用的是和 sm8550 相同的 IP，补进 compatible 枚举
p = os.path.join(K, "Documentation/devicetree/bindings/phy/qcom,snps-eusb2-phy.yaml")
s = open(p, encoding="utf-8").read()
old = """              - qcom,sar2130p-snps-eusb2-phy
              - qcom,sdx75-snps-eusb2-phy
              - qcom,sm8650-snps-eusb2-phy
"""
new = """              - qcom,sar2130p-snps-eusb2-phy
              - qcom,sdx75-snps-eusb2-phy
              - qcom,sm8475-snps-eusb2-phy
              - qcom,sm8650-snps-eusb2-phy
"""
if "qcom,sm8475-snps-eusb2-phy" not in s:
    assert old in s, "eusb2 phy yaml anchor not found"
    open(p, "w", encoding="utf-8").write(s.replace(old, new, 1))
    print("[patch] qcom,snps-eusb2-phy.yaml: +qcom,sm8475-snps-eusb2-phy")

# 3) sm8475.dtsi: 重定义 QMP UFS PHY 时漏掉了 power-domains（sm8450.dtsi 有）
p = os.path.join(K, "arch/arm64/boot/dts/qcom/sm8475.dtsi")
s = open(p, encoding="utf-8").read()
old = """		clock-names = "ref",
			      "ref_aux",
			      "qref";

		resets = <&ufs_mem_hc 0>;"""
new = """		clock-names = "ref",
			      "ref_aux",
			      "qref";

		power-domains = <&gcc UFS_PHY_GDSC>;

		resets = <&ufs_mem_hc 0>;"""
if "power-domains = <&gcc UFS_PHY_GDSC>;" not in s:
    assert old in s, "sm8475.dtsi anchor not found"
    open(p, "w", encoding="utf-8").write(s.replace(old, new, 1))
    print("[patch] sm8475.dtsi: ufs_mem_phy + power-domains")
PY

# 4) 新建 nxp,eusb2-repeater binding（本树只有驱动、没有 schema）
cat > Documentation/devicetree/bindings/phy/nxp,eusb2-repeater.yaml <<'YAML'
# SPDX-License-Identifier: (GPL-2.0 OR BSD-2-Clause)
%YAML 1.2
---
$id: http://devicetree.org/schemas/phy/nxp,eusb2-repeater.yaml#
$schema: http://devicetree.org/meta-schemas/core.yaml#

title: NXP eUSB2 to USB 2.0 repeater

description: |
  The NXP eUSB2 repeater converts between eUSB2 and USB 2.0 signalling
  levels and lets an eUSB2-only PHY drive a legacy USB 2.0 connector. It is
  controlled over I2C and is modelled as a PHY provider so that the eUSB2
  PHY can reference it through the "phys" property.

properties:
  compatible:
    const: nxp,eusb2-repeater

  reg:
    maxItems: 1

  "#phy-cells":
    const: 0

  vdd18-supply:
    description: 1.8 V supply

  vdd3-supply:
    description: 3.0 V supply

  reset-gpios:
    description: GPIO connected to the RESET_N line of the repeater
    maxItems: 1

  qcom,param-override-seq:
    description: |
      Optional sequence of (register, value) pairs, given as an even number
      of cells, written to the repeater when it is set up in peripheral mode.
    $ref: /schemas/types.yaml#/definitions/uint32-array
    minItems: 2
    maxItems: 8

  qcom,param-override-seq-host:
    description: |
      Optional sequence of (register, value) pairs, given as an even number
      of cells, written to the repeater when it is set up in host mode.
    $ref: /schemas/types.yaml#/definitions/uint32-array
    minItems: 2
    maxItems: 8

required:
  - compatible
  - reg
  - "#phy-cells"
  - vdd18-supply
  - vdd3-supply

additionalProperties: false

examples:
  - |
    i2c {
        #address-cells = <1>;
        #size-cells = <0>;

        repeater@4f {
            compatible = "nxp,eusb2-repeater";
            reg = <0x4f>;
            #phy-cells = <0>;

            vdd18-supply = <&vdd18_1p8>;
            vdd3-supply = <&vdd3_3p0>;

            reset-gpios = <&gpio 7 GPIO_ACTIVE_HIGH>;

            qcom,param-override-seq = <0x62 0x08 0x00 0x07>;
            qcom,param-override-seq-host = <0x63 0x08 0x22 0x07>;
        };
    };
...
YAML
echo "[patch] bindings/phy/nxp,eusb2-repeater.yaml: created"

echo
echo "=== 生成的 5 个补丁文件 ==="
for f in arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts \
         Documentation/devicetree/bindings/arm/qcom.yaml \
         Documentation/devicetree/bindings/phy/qcom,snps-eusb2-phy.yaml \
         Documentation/devicetree/bindings/phy/nxp,eusb2-repeater.yaml \
         arch/arm64/boot/dts/qcom/sm8475.dtsi \
         arch/arm64/boot/dts/qcom/Makefile ; do
  case "$f" in
    *qcom.yaml|*eusb2-phy.yaml|*sm8475.dtsi) o="$D/$(basename "$f").orig";;
    *) o=/dev/null;;
  esac
  a="$D/$(basename "$f").new"
  cp "$f" "$a"
done
ls -la "$D"