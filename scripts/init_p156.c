/*
 * probe156: 屏幕上画四个色块 —— 验证 mainline 里 framebuffer 到底能不能写、屏幕会不会变。
 *
 * 背景：ABL 留下的 splash framebuffer 在 0xb8000000，DTB 里是 splash_region(no-map) +
 *       /chosen/framebuffer，所以 mainline 的 simpledrm 会拿它当 fb0，而 DSI 一直在扫这块内存。
 *       于是"用户态往 fb0 写"就应该能直接改屏幕内容。
 *
 * 画法：整屏分成 4 个横条，红/绿/蓝/白。写 20 s 后 sysrq-b 回 Android。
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
#define SYS_lseek      62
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
static u32 line[1440];

static void slp(long s)
{
	ts[0] = s;
	ts[1] = 0;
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
	ap(" ret=");
	apn(v);
	apnl();
	flush();
}

void _start(void)
{
	s64 fd, n;
	int band, y, x;
	u32 colors[4];

	rl = 0;
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/dev", 0755);
	sc3(SYS_mkdirat, AT_FDCWD, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("# p156 fb paint\n");
	flush();
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	/* 等 fb0 出现 */
	fd = -1;
	for (y = 0; y < 40; y++) {
		fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
		if (fd >= 0)
			break;
		slp(1);
	}
	step("open fb0", fd);
	if (fd < 0)
		goto out;

	colors[0] = 0x00ff0000;	/* 红 (XRGB8888) */
	colors[1] = 0x0000ff00;	/* 绿 */
	colors[2] = 0x000000ff;	/* 蓝 */
	colors[3] = 0x00ffffff;	/* 白 */

	/* 1440x3200，每条 800 行 */
	for (band = 0; band < 4; band++) {
		s64 off = (s64)band * 800 * 1440 * 4;

		for (x = 0; x < 1440; x++)
			line[x] = colors[band];

		if (sc3(SYS_lseek, fd, off, 0) < 0) {
			step("seek", -1);
			goto out;
		}
		for (y = 0; y < 800; y++) {
			n = sc3(SYS_write, fd, (s64)line, 1440 * 4);
			if (n != 1440 * 4) {
				step("write short", n);
				break;
			}
		}
		ap("band ");
		apn(band);
		apnl();
		flush();
	}
	sc1(SYS_fsync, fd);
	step("paint done", 0);
	sc1(SYS_close, fd);

	step("hold 240s", 0);
	slp(240);

out:
	step("DONE", 0);
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp(3600);
}