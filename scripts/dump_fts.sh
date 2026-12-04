#!/bin/bash
# dump_fts.sh: 打印 vendor live DT 里 SPI / FTS 触摸节点的属性
D=/tmp/livedt/soc
echo "=== spi@990000 ==="
for f in compatible reg interrupts interrupt-names status num-cs label; do
	if [ -f "$D/spi@990000/$f" ]; then
		echo -n "$f = "; tr '\0' ' ' < "$D/spi@990000/$f"; echo
	fi
done
echo "phev = $(cat "$D/spi@990000/phandle" 2>/dev/null)"

echo
echo "=== spi@990000/fts@0 ==="
F=$D/spi@990000/fts@0
for f in compatible reg status interrupt-parent interrupts spi-max-frequency gpios reset-gpios irq-gpios; do
	if [ -f "$F/$f" ]; then
		echo -n "$f = "; tr '\0' ' ' < "$F/$f"; echo
	fi
done
echo
echo "--- fts@0 全部属性名 ---"
ls "$F" | grep -v '^fts,cfg' | head -40
echo
echo "--- pinctrl ---"
ls "$D/spi@990000/fts@0" | grep -i pin