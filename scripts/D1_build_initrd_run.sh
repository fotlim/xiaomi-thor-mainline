#!/bin/bash
# 构建带 initramfs 的完整实验：内核 + 我们的 DTB（真内存图 + initrd 指针）+ 迷你 initramfs
# init 行为：等 60 秒然后 reboot(RESTART)
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
L="$S/loader"
O=/mnt/f/thor/work/dts-mainline/out
W=/home/builder/thor-mainline/initrdexp
CC=aarch64-linux-gnu-gcc
LD=aarch64-linux-gnu-ld
OC=aarch64-linux-gnu-objcopy
IMG="$O/boot/Image-thor"
SRCDTB="$O/sm8475-xiaomi-thor.dtb"
INITRD_ADDR=0xd2000000
OUT="$O/boot/thor-boot-s0-initrd.img"

rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp}

echo "=== ① freestanding init（60 秒后 reboot）==="
cat > "$W/init.c" <<'EOF'
typedef long s64;
static inline s64 sys3(s64 n, s64 a, s64 b, s64 c)
{
	register s64 x8 asm("x8") = n; register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b; register s64 x2 asm("x2") = c;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
static inline s64 sys4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n; register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b; register s64 x2 asm("x2") = c; register s64 x3 asm("x3") = d;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}
void _start(void)
{
	static long ts[2] = {30, 0};	/* 先等 30 秒，让 fbcon 把日志都刷出来 */
	static long ts2[2] = {30, 0};

	sys3(101, (s64)ts, 0, 0);	/* +30s */
	sys3(101, (s64)ts2, 0, 0);	/* +60s，共 60 秒 */
	sys4(142, 0xfee1dead, 672274793, 0x01234567, 0);	/* reboot(RESTART) */
	for (;;) sys3(101, (s64)ts, 0, 0);
}
EOF
$CC -nostdlib -static -O2 -fno-stack-protector -o "$W/root/init" "$W/init.c" || exit 1
chmod +x "$W/root/init"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio" || exit 1
gzip -9 -f "$W/ir.cpio"
ISZ=$(stat -c%s "$W/ir.cpio.gz")
echo "  initramfs = $ISZ 字节"

echo "=== ② DTB：真内存图 + initrd 指针 + panic=10 / iomem=relaxed ==="
python3 "$S/dtb_setmem.py" "$SRCDTB" "$W/dtb1.dtb" || exit 1
python3 - "$W/dtb1.dtb" "$W/dtb2.dtb" "$INITRD_ADDR" "$ISZ" <<'PY'
import sys, struct, libfdt
src, dst, addr, size = sys.argv[1], sys.argv[2], int(sys.argv[3], 0), int(sys.argv[4])
fdt = libfdt.Fdt(bytearray(open(src, 'rb').read()))
ch = fdt.path_offset('/chosen')
for p in ('linux,initrd-start', 'linux,initrd-end'):
    try:
        fdt.delprop(ch, p)
    except Exception:
        pass
# libfdt 的 setprop 需要 8 字节大端两个 cell
fdt.setprop(ch, 'linux,initrd-start', struct.pack('>2I', addr >> 32, addr & 0xffffffff))
fdt.setprop(ch, 'linux,initrd-end',   struct.pack('>2I', (addr+size) >> 32, (addr+size) & 0xffffffff))
fdt.setprop_str(ch, 'bootargs',
    'console=tty0 loglevel=8 ignore_loglevel panic=10 iomem=relaxed')
open(dst, 'wb').write(bytes(fdt.as_bytearray()))
print('  wrote', dst)
PY
echo "  回读:"
python3 - "$W/dtb2.dtb" <<'PY'
import sys, struct, libfdt
fdt = libfdt.Fdt(bytearray(open(sys.argv[1], 'rb').read()))
ch = fdt.path_offset('/chosen')
print('   bootargs =', fdt.getprop(ch, 'bootargs').as_str())
for p in ('linux,initrd-start', 'linux,initrd-end'):
    b = bytes(fdt.getprop(ch, p))
    hi, lo = struct.unpack('>2I', b)
    print(f'   {p} = 0x{(hi<<32)|lo:x}')
PY

echo "=== ③ 组装载荷（Image + DTB + initramfs）==="
$CC -c -o "$W/head.o" "$L/loader_head.S" \
    "-DIMG_FILE=\"$IMG\"" "-DDTB_FILE=\"$W/dtb2.dtb\"" "-DINITRD_FILE=\"$W/ir.cpio.gz\"" || exit 1
$CC -c -O2 -o "$W/loader.o" "$L/loader.c" -DACT=7 -DWD_SECONDS=${WD:-150} \
    -ffreestanding -fno-builtin -fno-stack-protector \
    -mgeneral-regs-only -march=armv8-a -mno-outline-atomics \
    -fno-pic -fno-common || exit 1
$LD -T "$L/loader.ld" -nostdlib -static -o "$W/stage0.elf" "$W/head.o" "$W/loader.o" || exit 1
$OC -O binary "$W/stage0.elf" "$W/stage0.bin" || exit 1
BLOB=$((16#$(aarch64-linux-gnu-nm "$W/stage0.elf" | awk '/__blob_size/{print $1}')))
truncate -s "$BLOB" "$W/stage0.bin"
echo "  载荷 = $(stat -c%s "$W/stage0.bin") 字节"

echo "=== ④ 打镜像 ==="
python3 "$S/bootimg_pack.py" --kernel "$W/stage0.bin" \
  --ramdisk "$W/ir.cpio.gz" --cmdline "console=tty0" \
  --header-version 4 --page-size 4096 --output "$OUT" || exit 1
python3 "$S/verify_bootimg.py" "$OUT" | tail -4
ls -l "$OUT"