#!/bin/bash
# ZGK_mkdeliv.sh: 编译交付 DTS -> DTB
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT=${1:-sm8475-xiaomi-thor-614c.dtb}
SRC=${2:-$O/sm8475-xiaomi-thor.dts}

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp \
	-o /tmp/deliv.cpp.dts "$SRC" 2>&1 | head -3

dtc -q -I dts -O dtb -o "$O/$OUT" /tmp/deliv.cpp.dts 2>&1 | head -5
ls -l "$O/$OUT"