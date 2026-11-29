#!/bin/bash
# 参数化重链接 purgatory：$1=基地址 $2=输出头文件路径 $3=blob 目录
set -o pipefail
BASE=$1
OUT=$2
W=${3:-/home/builder/thor-mainline/purg}
D=/home/builder/thor-mainline/kexec/kexec-tools-2.0.29
mkdir -p "$W"; cd "$W" || exit 1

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
aarch64-linux-gnu-ld -T link.ld -o purg.elf "$D/purgatory/purgatory.ro.sym" 2>/dev/null || exit 1
aarch64-linux-gnu-objcopy -O binary purg.elf purg.bin
echo "blob: $(stat -c%s purg.bin) bytes @ $BASE"

python3 - "$BASE" "$W" "$OUT" <<'PY'
import re, subprocess, sys
base = int(sys.argv[1], 0)
work = sys.argv[2]
out = sys.argv[3]
elf = work + "/purg.elf"
binp = work + "/purg.bin"
s = subprocess.check_output(["aarch64-linux-gnu-readelf","-sW",elf], text=True)
syms = {}
for line in s.splitlines():
    m = re.match(r"\s*\d+:\s+([0-9a-f]+)\s+(\d+)\s+(\w+)\s+\w+\s+\w+\s+\d+\s+(\S+)$", line)
    if m: syms[m.group(4)] = int(m.group(1),16)
data = open(binp,"rb").read()
for n in ("purgatory_start","arm64_kernel_entry","arm64_dtb_addr"):
    if n not in syms: sys.exit("缺符号 "+n)
L=["/* 自动生成 BASE=%s */" % hex(base),
   "#define PURG_BASE 0x%xUL" % base,
   "#define PURG_SIZE %d" % len(data),
   "#define PURG_START_OFF 0x%x" % (syms["purgatory_start"]-base),
   "#define PURG_ENTRY_OFF 0x%x" % (syms["arm64_kernel_entry"]-base),
   "#define PURG_DTB_OFF 0x%x" % (syms["arm64_dtb_addr"]-base),
   "static const unsigned char purg_blob[] = {"]
for i in range(0,len(data),12):
    L.append("    "+",".join("0x%02x"%b for b in data[i:i+12])+",")
L.append("};")
open(out,"w").write("\n".join(L)+"\n")
print("写出", out, "start=0x%x entry=0x%x dtb=0x%x" % (syms["purgatory_start"]-base, syms["arm64_kernel_entry"]-base, syms["arm64_dtb_addr"]-base))
PY