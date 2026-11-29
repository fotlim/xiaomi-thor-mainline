/*
 * probe129: 把 /dev/kmsg 现在的全部内容落盘（不用 console，所以理论上 printk 不会卡）
 *
 * 配合：
 *   DTB 去掉 /chosen/framebuffer@b8000000（没有 simpledrm → 没有 fbcon → 没有 console）
 *   bootargs 不带 console=，并给 log_buf_len=4M
 * 这样如果"printk 停在 233 ms"是 console 写路径卡住导致的，现在就应该能看到完整启动日志。
 *
 * 落盘：47.0 MiB 起，写 64 KiB（16 个 4096 块）
 * 读回：dd if=/dev/block/sda bs=4096 skip=12032 count=16 2>/dev/null | strings
 */
typedef unsigned long u64;
typedef unsigned int u32;
typedef long s64;

static inline s64 sc1(s64 n, s64 a)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory");
	return x0;
}
static inline s64 sc2(s64 n, s64 a, s64 b)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory");
	return x0;
}
static inline s64 sc3(s64 n, s64 a, s64 b, s64 c)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
static inline s64 sc4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}
static inline s64 sc5(s64 n, s64 a, s64 b, s64 c, s64 d, s64 e)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	register s64 x4 asm("x4") = e;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory");
	return x0;
}

#define SYS_mkdir      34
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2
#define O_NONBLOCK  0x800

#define OFF   49283072L
#define BUFSZ 65536

static char buf[BUFSZ];
static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

void _start(void)
{
	s64 fd, n, total = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(18);

	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd >= 0) {
		for (;;) {
			long room = BUFSZ - total;

			if (room > 8192)
				room = 8192;
			if (room <= 0)
				break;
			n = sc3(SYS_read, fd, (s64)(buf + total), room);
			if (n <= 0)
				break;
			total += n;
		}
		sc1(SYS_close, fd);
	}

	/* 落盘 */
	{
		long len = (total + 4095) & ~4095L;
		s64 wfd;

		if (len < 4096)
			len = 4096;
		if (len > BUFSZ)
			len = BUFSZ;
		/* 尾部补齐 0，避免写出去的是旧数据 */
		{
			long i;

			for (i = total; i < len; i++)
				buf[i] = 0;
		}

		wfd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
		if (wfd >= 0) {
			if (sc3(SYS_lseek, wfd, OFF, 0) >= 0) {
				sc3(SYS_write, wfd, (s64)buf, len);
				sc1(SYS_fsync, wfd);
			}
			sc1(SYS_close, wfd);
		}
	}

	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp(3600);
}