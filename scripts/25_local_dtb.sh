#!/bin/bash
# 建"本地测试版" dtb：在进上游的 DTS 上补两个厂商私有属性（ABL 认机用）
#   qcom,msm-id / qcom,board-id —— 取自真机 FDT，不进上游提交
set -o pipefail
K=/home/builder/thor-mainline/linux
O=/mnt/f/thor/work/dts-mainline/out
mkdir -p "$O/local"
cd "$K" || exit 1

SRC="$O/sm8475-xiaomi-thor.dts"
TMP="$O/local/thor-local.dts"

# 1) 末尾追加厂商属性（/ { ... }; 会与前面的根节点合并）
cp -f "$SRC" "$TMP"
cat >> "$TMP" <<'EOF'

/*
 * ===== 本地测试专用（不进上游提交）=====
 * 真机 FDT (AviumUI ROM) 实测：
 *   qcom,msm-id   = <0x213 0x10000 0x21c 0x10000 0x212 0x10000>
 *   qcom,board-id = <0x10008 0x00>
 * Qualcomm ABL 在 fastboot boot 时会用这两个属性判断 DT 是否属于本机；
 * 缺了就会被直接踢回 bootloader。上游 DTS 里不该出现它们。
 */
/ {
	qcom,msm-id = <0x213 0x10000>, <0x21c 0x10000>, <0x212 0x10000>;
	qcom,board-id = <0x10008 0x0>;
};

/*
 * /memory 也是本地测试专用：厂商 DT 里本来就有一个 "memory" 节点（reg 全 0 占位），
 * ABL 会把真实 DDR 图写进去。这里直接把真机 FDT 里 ABL 注入后的结果抄过来，
 * 这样无论 ABL 补不补，内核都能拿到正确的内存。
 */
/ {
	memory {
		device_type = "memory";
		reg = <0x00 0x80000000 0x00 0x6a000000>,
		      <0x00 0xf4600000 0x00 0xba00000>,
		      <0x08 0x00000000 0x00 0x37500000>,
		      <0x09 0x00000000 0x01 0x80000000>,
		      <0x08 0x40000000 0x00 0xc000000>,
		      <0x08 0x37b00000 0x00 0x1e00000>;
	};
};
EOF

# 2) 用内核自己的 headers 做 cpp + dtc（等价于内核构建时的编译方式）
echo "=== 预处理 + 编译测试 dtb ==="
gcc -E -nostdinc -I include -I arch/arm64/boot/dts/qcom -I arch/arm64/include \
    -undef -D__DTS__ -x assembler-with-cpp "$TMP" -o /tmp/thor-local.pre.dts 2>/tmp/thor-local.cpp.err
echo "cpp exit=$?  err=$(wc -l < /tmp/thor-local.cpp.err)"
build/scripts/dtc/dtc -I dts -O dtb -o "$O/local/thor-local.dtb" /tmp/thor-local.pre.dts 2>/tmp/thor-local.dtc.err
echo "dtc exit=$?  size=$(stat -c%s "$O/local/thor-local.dtb" 2>/dev/null)"
grep -c Warning /tmp/thor-local.dtc.err

echo "=== 回读验证厂商属性确实写进去了 ==="
build/scripts/dtc/dtc -I dtb -O dts "$O/local/thor-local.dtb" 2>/dev/null | \
    grep -E 'qcom,msm-id|qcom,board-id|model =' | head -5

echo "=== 顺便核对：stdout-path 是我们的 uart7 吗 ==="
build/scripts/dtc/dtc -I dtb -O dts "$O/local/thor-local.dtb" 2>/dev/null | \
    grep -m2 -E 'serial0|stdout-path|chosen' | head -3