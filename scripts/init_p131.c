/*
 * probe131: 把 gadget 建起来之后，再把内核日志落盘 —— 这样 USB 那一堆
 *           内核消息（dwc3 / udc-core / configfs）就能看到。
 *
 * 流程：等 UDC(≤30 s) → configfs 搭 ACM → 绑 UDC → 等 3 s → 读 /dev/kmsg
 *       → 写 /dev/sda 47.0/43.5 MiB → sysrq-b
 * 配合 nodrm DTB + 无 console 的 bootargs，printk 是通的。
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
#define SYS_symlinkat  36
#define SYS_mount      40
#define SYS_faccessat  48
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2
#define O_NONBLOCK  0x800
#define O_DIRECTORY 0x10000

#define OFF_A 49283072L
#define OFF_B 45613056L
#define BUFSZ (512 * 1024)
#define HDR   256

static char buf[BUFSZ];
static long ts[2];

static void slp_ms(long ms)
{
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static s64 slen(const char *s)
{
	s64 n = 0;

	while (s[n])
		n++;
	return n;
}

static int wfile(const char *path, const char *val)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_WRONLY, 0);
	if (fd < 0)
		return -1;
	n = sc3(SYS_write, fd, (s64)val, slen(val));
	sc1(SYS_close, fd);
	return n < 0 ? -1 : 0;
}

static int read_udc(char *out, int max)
{
	static char db[1024];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)"/sys/class/udc", O_RDONLY | O_DIRECTORY, 0);
	if (fd < 0)
		return -1;
	n = sc3(SYS_getdents64, fd, (s64)db, 1024);
	sc1(SYS_close, fd);
	if (n <= 0)
		return -1;
	{
		long off = 0;

		while (off < n) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;
			int i = 0;

			if (nm[0] != '.') {
				while (nm[i] && i < max - 1) {
					out[i] = nm[i];
					i++;
				}
				out[i] = 0;
				return 0;
			}
			off += reclen;
		}
	}
	return -1;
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
	char udc[64];
	s64 fd, n, total = 0;
	long body;
	char *h;
	int tries;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config", 0755);
	sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0);

	/* 等 UDC */
	udc[0] = 0;
	for (tries = 0; tries < 60; tries++) {
		if (read_udc(udc, sizeof(udc)) == 0 && udc[0])
			break;
		slp_ms(500);
	}

	if (udc[0]) {
		/* 搭 ACM gadget */
		sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1", 0755);
		wfile("/sys/kernel/config/usb_gadget/g1/idVendor", "1d6b");
		wfile("/sys/kernel/config/usb_gadget/g1/idProduct", "0104");
		sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings", 0755);
		sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings/0x409", 0755);
		wfile("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001");
		sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs", 0755);
		sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1", 0755);
		sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions", 0755);
		sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0", 0755);
		sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
		    -100, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0");
		wfile("/sys/kernel/config/usb_gadget/g1/UDC", udc);
		slp_ms(3000);
	}

	/* 抓日志 */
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
	*h++ = '1';
	*h++ = ' ';
	*h++ = 'u';
	*h++ = 'd';
	*h++ = 'c';
	*h++ = '=';
	{
		int i = 0;

		while (udc[i])
			*h++ = udc[i++];
	}
	*h++ = ' ';
	*h++ = 'b';
	*h++ = 'y';
	*h++ = 't';
	*h++ = 'e';
	*h++ = 's';
	*h++ = '=';
	putn(&h, total);
	*h++ = '\n';
	while ((long)h < HDR)
		*h++ = 0;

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
		slp_ms(1000);
}