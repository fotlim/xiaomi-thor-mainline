#!/bin/bash
# dump_fts2.sh: 用十六进制打印 FTS / SPI 节点关键属性（大端 cell）
D=/tmp/livedt/soc
hx() { if [ -f "$1" ]; then echo -n "$(basename "$1") = 0x"; xxd -p "$1" | tr -d '\n'; echo; fi; }

echo "=== spi@990000 ==="
for f in "reg" "interrupts" "interrupt-names" "spi-max-frequency" "#address-cells" "#size-cells" "dmas" "dma-names" "clock-names"; do
	hx "$D/spi@990000/$f"
done

echo
echo "=== fts@0 ==="
F="$D/spi@990000/fts@0"
for f in "reg" "interrupts" "interrupt-parent" "spi-max-frequency" "fts,irq-gpio" "fts,reset-gpio" "fts,irq-gpio-name" "fts,reset-gpio-name" "fts,irq-flags" "fts,bus-reg-name" "fts,pwr-reg-name" "fts,default-fw-name" "fts,config-array-size"; do
	hx "$F/$f"
done
echo
echo "--- avdd-supply phandle ---"
if [ -f "$F/avdd-supply" ]; then xxd -p "$F/avdd-supply"; fi
echo
echo "--- fts,cfg_0 字符串 ---"
for g in "$F/fts,cfg_0"/*; do
	echo -n "$(basename "$g") = "; tr -d '\0' < "$g"; echo
done 2>/dev/null | head -10