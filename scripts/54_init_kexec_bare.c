// thor 裸机 kexec 加载器（无 libc，直接 syscall）
// 做四件事：读 Image / 读我们的 DTB / 把 purgatory 贴到固定地址并改两个符号 / kexec_load + reboot
#ifndef PURG_BASE
#include "purg_blob.h"
#endif
#include "puff.h"

typedef long s64;
typedef unsigned long u64;

static inline s64 sys6(s64 n, s64 a, s64 b, s64 c, s64 d, s64 e, s64 f)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	register s64 x4 asm("x4") = e;
	register s64 x5 asm("x5") = f;
	asm volatile("svc #0"
		     : "+r"(x0)
		     : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5)
		     : "memory");
	return x0;
}

#define SYS_write 64
#define SYS_openat 56
#define SYS_read 63
#define SYS_close 57
#define SYS_mmap 222
#define SYS_kexec_load 104
#define SYS_reboot 142
#define SYS_nanosleep 101

#define AT_FDCWD (-100)
#define PROT_RW 3
#define MAP_PRIV_ANON 0x22
#define LINUX_REBOOT_CMD_KEXEC 0x45584543

/* 目标物理地址（默认给 thor：ROM DT 报告的第 4 个 bank 0x900000000 + 6 GiB） */
#ifndef IMG_BASE
#define IMG_BASE   0xa600000000UL
#endif
#ifndef DTB_ADDR
#define DTB_ADDR   0xa603000000UL
#endif
#ifndef INITRD_ADDR_UL
#define INITRD_ADDR_UL 0xa610000000UL
#endif
#ifndef INITRD_MAX
#define INITRD_MAX 0x2000000UL
#endif
#define SCRATCH    0x8000000UL          /* 128 MiB 读文件用的临时内存 */

struct kseg {
	u64 buf;
	u64 bufsz;
	u64 mem;
	u64 memsz;
};

static long slen(const char *s)
{
	long n = 0;
	while (s[n])
		n++;
	return n;
}

static void out(const char *s) { sys6(SYS_write, 1, (s64)s, slen(s), 0, 0, 0); }

static void hex(u64 v)
{
	char b[19];
	int i;
	b[0] = '0';
	b[1] = 'x';
	for (i = 0; i < 16; i++) {
		int d = (v >> ((15 - i) * 4)) & 0xf;
		b[2 + i] = (d < 10) ? ('0' + d) : ('a' + d - 10);
	}
	b[18] = 0;
	out(b);
}

static void nap(void)
{
	static long ts[2] = { 3600, 0 };
	sys6(SYS_nanosleep, (s64)ts, 0, 0, 0, 0, 0);
}

static s64 open_ro(const char *path)
{
	return sys6(SYS_openat, AT_FDCWD, (s64)path, 0 /* O_RDONLY */, 0, 0, 0);
}

static s64 read_full(s64 fd, void *buf, u64 max)
{
	u64 got = 0;
	while (got < max) {
		s64 n = sys6(SYS_read, fd, (s64)buf + (s64)got, (s64)(max - got), 0, 0, 0);
		if (n <= 0)
			break;
		got += n;
	}
	return got;
}

static u64 get_u64(const unsigned char *p)
{
	u64 v = 0;
	int i;
	for (i = 7; i >= 0; i--)
		v = (v << 8) | p[i];
	return v;
}

void _start(void)
{
	s64 r;
	unsigned char *img;
	unsigned char *dtb;
	unsigned char *ird;
	unsigned char *purg;
	u64 img_len, dtb_len, ird_len, text_off, image_size, entry;
	s64 fd;

	out("\n[bare-kexec] start\n");

	img = (unsigned char *)sys6(SYS_mmap, 0, SCRATCH, PROT_RW, MAP_PRIV_ANON, -1, 0);
	if ((s64)img < 0) {
		out("[bare-kexec] mmap 失败\n");
		for (;;)
			nap();
	}

	/* 读 Image：优先读 deflate 压缩版，用 puff 就地解压到缓冲区开头 */
	fd = open_ro("/Image.deflate");
	if (fd >= 0) {
		unsigned char *src = img + (SCRATCH / 2);
		u64 csz = read_full(fd, src, INITRD_MAX);
		unsigned long outlen = SCRATCH / 2;   /* 解压后用前半段放 Image */
		unsigned long inlen = csz;
		int rc;

		sys6(SYS_close, fd, 0, 0, 0, 0, 0);
		out("[bare-kexec] Image.deflate 读到 "); hex(csz); out("\n");
		rc = puff(img, &outlen, src, &inlen);
		out("[bare-kexec] puff 返回 "); hex((u64)rc);
		out("  解压出 "); hex((u64)outlen); out("\n");
		if (rc != 0) {
			out("[bare-kexec] 解压失败\n");
			for (;;)
				nap();
		}
		img_len = outlen;
	} else {
		fd = open_ro("/Image");
		if (fd < 0) {
			out("[bare-kexec] 打不开 /Image 或 /Image.deflate\n");
			for (;;)
				nap();
		}
		img_len = read_full(fd, img, SCRATCH / 2 - 0x1000);
		sys6(SYS_close, fd, 0, 0, 0, 0, 0);
		out("[bare-kexec] Image(未压缩) 读到 "); hex(img_len); out("\n");
	}

	/* arm64 Image 头：offset 8 = text_offset，0x10 = image_size，0x38 = "ARM\\x64" */
	if (img[0x38] != 'A' || img[0x39] != 'R' || img[0x3a] != 'M' || img[0x3b] != 0x64) {
		out("[bare-kexec] Image magic 不对\n");
		for (;;)
			nap();
	}
	text_off = get_u64(img + 0x08);
	image_size = get_u64(img + 0x10);
	out("[bare-kexec] text_off="); hex(text_off); out("  image_size="); hex(image_size); out("\n");
	if (image_size < img_len)
		image_size = img_len;

	/* 读 DTB（放在临时区后半段） */
	dtb = img + (SCRATCH / 2);
	fd = open_ro("/thor-kexec.dtb");
	if (fd < 0) {
		out("[bare-kexec] 打不开 /thor-kexec.dtb\n");
		for (;;)
			nap();
	}
	dtb_len = read_full(fd, dtb, SCRATCH / 2 - 0x1000);
	sys6(SYS_close, fd, 0, 0, 0, 0, 0);
	out("[bare-kexec] DTB 读到 "); hex(dtb_len); out("\n");
	if (dtb[0] != 0xd0 || dtb[1] != 0x0d || dtb[2] != 0xfe || dtb[3] != 0xed) {
		out("[bare-kexec] DTB magic 不对\n");
		for (;;)
			nap();
	}

	/* purgatory：拷一份到临时区尾部、改符号 */
	purg = img + SCRATCH - 0x4000;
	{
		int i;
		for (i = 0; i < PURG_SIZE; i++)
			purg[i] = purg_blob[i];
	}
	entry = IMG_BASE + text_off;
	*(u64 *)(purg + PURG_ENTRY_OFF) = entry;
	*(u64 *)(purg + PURG_DTB_OFF) = DTB_ADDR;
	out("[bare-kexec] purgatory @ "); hex(PURG_BASE); out("  entry="); hex(entry);
	out("  dtb="); hex(DTB_ADDR); out("\n");

	/* 读 stage2 的 initramfs（放在临时区 3/4 处） */
	ird = img + (SCRATCH / 4) * 3;
	fd = open_ro("/stage2.cpio.gz");
	if (fd >= 0) {
		ird_len = read_full(fd, ird, INITRD_MAX);
		sys6(SYS_close, fd, 0, 0, 0, 0, 0);
		out("[bare-kexec] stage2 initramfs 读到 "); hex(ird_len); out("\n");
	} else {
		ird_len = 0;
		out("[bare-kexec] 没有 stage2 initramfs（第二级会 panic）\n");
	}

	/* 组段 */
	{
		struct kseg segs[4];
		u64 nr = 3;

		segs[0].buf = (u64)purg;
		segs[0].bufsz = PURG_SIZE;
		segs[0].mem = PURG_BASE;
		segs[0].memsz = (PURG_SIZE + 4095) & ~4095UL;

		segs[1].buf = (u64)img;
		segs[1].bufsz = img_len;
		segs[1].mem = IMG_BASE + text_off;
		segs[1].memsz = image_size;

		segs[2].buf = (u64)dtb;
		segs[2].bufsz = dtb_len;
		segs[2].mem = DTB_ADDR;
		segs[2].memsz = (dtb_len + 4095) & ~4095UL;

		if (ird_len) {
			segs[3].buf = (u64)ird;
			segs[3].bufsz = ird_len;
			segs[3].mem = INITRD_ADDR_UL;
			segs[3].memsz = (ird_len + 4095) & ~4095UL;
			nr = 4;
		}

		out("[bare-kexec] kexec_load ...\n");
		r = sys6(SYS_kexec_load, (s64)(PURG_BASE + PURG_START_OFF), (s64)nr, (s64)segs, 0, 0, 0);
		out("[bare-kexec] kexec_load 返回 "); hex((u64)r); out("\n");
		if (r < 0) {
			/* 失败就等 20 秒后重启：这样"失败"会表现为"设备 ~35 秒回 Android"，
			 * 而"成功但第二级挂住"则是"一直不回来"，用时间就能区分 */
			out("[bare-kexec] 失败，20 秒后重启以便观测\n");
			{
				static long ts[2] = { 20, 0 };
				sys6(SYS_nanosleep, (s64)ts, 0, 0, 0, 0, 0);
			}
			sys6(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, 0, 0, 0);
			for (;;)
				nap();
		}
	}

#ifdef NO_JUMP
	out("[bare-kexec] NO_JUMP=1：加载成功但故意不跳，原地停住\n");
	for (;;)
		nap();
#endif

	out("[bare-kexec] reboot(KEXEC) -> 跳转到我们的内核 + 我们的 DTB\n");
	{
		static const char *reason = "thor-mainline";
		r = sys6(SYS_reboot, 0xfee1dead, 672274793, LINUX_REBOOT_CMD_KEXEC,
			 (s64)reason, 0, 0);
		out("[bare-kexec] reboot 返回 "); hex((u64)r); out("（应该不会回来）\n");
	}
	for (;;)
		nap();
}