/*
 * probe130: 同 p129，但
 *   1) 缓冲 512 KiB（log_buf_len=4M 时 ring 可能装得下很多）
 *   2) 写到两个不同 slot（47 MiB 与 43.5 MiB），Android 每次启动只擦一个 slot
 *   3) 开头写一行 "# p130 bytes=<n>" 方便判断抓没抓到
 *
 * 读回（root）：
 *   dd if=/dev/block/sda bs=4096 skip=12032 count=128 2>/dev/null | strings | head -60
 *   dd if=/dev/block/sda bs=4096 skip=11136 count=128 2>/dev/null | strings | head -60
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

#define OFF_A 49283072L
#define OFF_B 45613056L
#define BUFSZ (512 * 1024)
#define HDR   256

static char buf[BUFSZ];
static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int put(s64 off, long len)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0)
		return -1;
	if (sc3(SYS_lseek, fd, off, 0) < 0) {
		sc1(SYS_close, fd);
		return -1;
	}
	n = sc3(SYS_write, fd, (s64)buf, len);
	if (n != len) {
		sc1(SYS_close, fd);
		return -1;
	}
	n = sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
	return n < 0 ? -1 : 0;
}

static void putn(char **p, s64 v)
{
	char b[24];
	int i = 0, j;

	do {
		b[i++] = '0' + (v % 10);
		v /= 10;
	} while (v && i < 20);
	for (j = i - 1; j >= 0; j--)
		*(*p)++ = b[j];
}

void _start(void)
{
	s64 fd, n, total = 0;
	long body;
	char *h;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(18);

	/* 留 256 字节给头部，日志从 256 开始 */
	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd >= 0) {
		for (;;) {
			long room = BUFSZ - HDR - total;

			if (room > 16384)
				room = 16384;
			if (room <= 0)
				break;
			n = sc3(SYS_read, fd, (s64)(buf + HDR + total), room);
			if (n <= 0)
				break;
			total += n;
		}
		sc1(SYS_close, fd);
	}

	h = buf;
	*h++ = '#';
	*h++ = ' ';
	*h++ = 'p';
	*h++ = '1';
	*h++ = '3';
	*h++ = '0';
	*h++ = ' ';
	*h++ = 'b';
	*h++ = 'y';
	*h++ = 't';
	*h++ = 'e';
	*h++ = 's';
	*h++ = '=';
	putn(&h, total);
	*h++ = '\n';
	while ((long)h < HDR) {
		*h++ = 0;
	}

	body = HDR + total;
	body = (body + 4095) & ~4095L;
	if (body < 4096)
		body = 4096;

	put(OFF_A, body);
	put(OFF_B, body);

	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp(3600);
}