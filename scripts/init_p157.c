/*
 * probe157: 先解绑 fbcon（免它把画面抢回去），再按 fb0 真实 geometry 画四条横带。
 *
 * 关键: /sys/class/vtconsole/vtconN/bind 写 0 可以解绑 framebuffer console。
 * 然后：
 *   0~25% 红  25~50% 绿  50~75% 蓝  75~100% 白   (XRGB8888)
 * 保持 240 s，方便人眼看。
 *
 * trace 里会写：fb0 的 name/virtual_size/stride/bits_per_pixel、bind 结果、每个 band 的写入结果。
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

#define SYS_mkdirat    34
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define AT_FDCWD (-100)
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2

#define MTD_BASE   33554432L
#define SLOT_SIZE  2097152L
#define NSLOT      8
#define T_OFF      131072L

static char rep[4096];
static long rl;
static long ts[2];
static u32 line[2400];

static void slp_ms(long ms)
{
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void ap(const char *s)
{
	while (*s && rl < 3900)
		rep[rl++] = *s++;
}

static void apn(s64 v)
{
	char b[24];
	int i = 0, j;

	if (v < 0) {
		ap("-");
		v = -v;
	}
	do {
		b[i++] = '0' + (v % 10);
		v /= 10;
	} while (v && i < 20);
	for (j = i - 1; j >= 0; j--)
		if (rl < 3990)
			rep[rl++] = b[j];
}

static void apnl(void)
{
	if (rl < 3990)
		rep[rl++] = '\n';
}

static void flush(void)
{
	s64 fd;
	int i;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		ap("!! no /dev/sda\n");
		return;
	}
	for (i = 0; i < NSLOT; i++) {
		s64 off = MTD_BASE + (s64)i * SLOT_SIZE + T_OFF;

		if (sc3(SYS_lseek, fd, off, 0) < 0)
			continue;
		sc3(SYS_write, fd, (s64)rep, 4096);
	}
	sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
}

static void step(const char *tag, s64 v)
{
	ap(tag);
	ap("=");
	apn(v);
	apnl();
	flush();
}

static s64 wf(const char *path, const char *val)
{
	s64 fd, n, l = 0;

	while (val[l])
		l++;
	fd = sc4(SYS_openat, -100, (s64)path, O_WRONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_write, fd, (s64)val, l);
	sc1(SYS_close, fd);
	return n;
}

static void rfile(const char *tag, const char *path)
{
	char b[64];
	s64 fd, n;

	ap(tag);
	ap("=");
	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		ap("err");
		apn(fd);
		apnl();
		return;
	}
	n = sc3(SYS_read, fd, (s64)b, 60);
	sc1(SYS_close, fd);
	if (n > 0) {
		int i;

		for (i = 0; i < n; i++) {
			char c = b[i];

			if (c == '\n')
				c = ' ';
			if (rl < 3900)
				rep[rl++] = c;
		}
	}
	apnl();
	flush();
}

void _start(void)
{
	s64 fd, n;
	int band, y, x;
	u32 colors[4];
	long W = 1440, H = 3200, STRIDE = 1440 * 4;

	rl = 0;
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/dev", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/proc", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("# p157 fb geometry paint\n");
	flush();
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);

	/* 等 fb0 */
	fd = -1;
	for (y = 0; y < 40; y++) {
		fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
		if (fd >= 0)
			break;
		slp_ms(500);
	}
	step("open fb0", fd);
	if (fd < 0)
		goto out;

	/* 解绑 fbcon（不然它会抢画面） */
	step("unbind vtcon1", wf("/sys/class/vtconsole/vtcon1/bind", "0"));
	step("unbind vtcon0", wf("/sys/class/vtconsole/vtcon0/bind", "0"));
	slp_ms(300);

	rfile("fb_name", "/sys/class/graphics/fb0/name");
	rfile("fb_vsize", "/sys/class/graphics/fb0/virtual_size");
	rfile("fb_stride", "/sys/class/graphics/fb0/stride");
	rfile("fb_bpp", "/sys/class/graphics/fb0/bits_per_pixel");

	colors[0] = 0x00ff0000;
	colors[1] = 0x0000ff00;
	colors[2] = 0x000000ff;
	colors[3] = 0x00ffffff;

	for (band = 0; band < 4; band++) {
		s64 y0 = (s64)band * (H / 4);
		s64 off = y0 * STRIDE;

		for (x = 0; x < W && x < 2400; x++)
			line[x] = colors[band];
		if (sc3(SYS_lseek, fd, off, 0) < 0) {
			step("seek band", band);
			break;
		}
		for (y = 0; y < H / 4; y++) {
			n = sc3(SYS_write, fd, (s64)line, W * 4);
			if (n != W * 4)
				break;
		}
		ap("band");
		apn(band);
		ap(" done, last write=");
		apn(n);
		apnl();
		flush();
	}
	sc1(SYS_fsync, fd);
	step("paint done", 0);
	sc1(SYS_close, fd);

	step("hold 240s", 0);
	slp_ms(240000);

out:
	step("DONE", 0);
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp_ms(1000);
}