#!/bin/bash
# 把 purgatory 重链接到固定地址，导出可"直接贴"的二进制 + 符号偏移
set -o pipefail
D=/home/builder/thor-mainline/kexec/kexec-tools-2.0.29
W=/home/builder/thor-mainline/purg
O=/mnt/f/thor/work/dts-mainline/out/kexec-src
BASE=0xa604000000
rm -rf "$W"; mkdir -p "$W"; cd "$W" || exit 1

cat > link.ld <<EOF
SECTIONS
{
  . = $BASE;
  .text : { *(.text .text.*) }
  .rodata : { *(.rodata .rodata.*) }
  .data : { *(.data .data.*) }
  .bss : { *(.bss .bss.*) }
}
EOF

aarch64-linux-gnu-ld -T link.ld -o purg.elf "$D/purgatory/purgatory.ro.sym" 2>&1 | head -5
echo "ld exit=$?"
aarch64-linux-gnu-objcopy -O binary purg.elf purg.bin
echo "blob: $(stat -c%s purg.bin) bytes"

echo "=== 重链接后的符号偏移（相对 blob 起点）==="
aarch64-linux-gnu-readelf -sW purg.elf | grep -E 'purgatory_start|arm64_kernel_entry|arm64_dtb_addr' | \
  while read -r a b val c d e f g name; do
    printf "  %-22s 0x%x\n" "$name" $((val - BASE))
  done

echo
echo "=== 校验：反汇编开头几条指令 ==="
aarch64-linux-gnu-objdump -d --start-address=0x0 --stop-address=0x30 <(dd if=purg.bin bs=1 count=64 2>/dev/null) 2>/dev/null || \
  aarch64-linux-gnu-objdump -D -b binary -m aarch64 --start-address=0 --stop-address=0x40 purg.bin | tail -12

echo
echo "=== 顺带看 arm64 Image 头 ==="
python3 - <<'PY'
import struct
img = open('/mnt/f/thor/work/dts-mainline/out/boot/Image-thor','rb').read(64)
print(" code0/1  = %08x %08x" % struct.unpack_from("<II", img, 0))
print(" text_off = 0x%x" % struct.unpack_from("<Q", img, 8)[0])
print(" image_sz = 0x%x (%d)" % struct.unpack_from("<Q", img, 0x10)[0], struct.unpack_from("<Q", img, 0x10)[0])
print(" flags    = 0x%x" % struct.unpack_from("<Q", img, 0x18)[0])
print(" magic    = %r" % img[0x38:0x3c])
PY