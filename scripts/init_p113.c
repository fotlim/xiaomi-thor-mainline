/*
 * probe113: 把"写盘通道到底通不通、写到了哪个设备"这件事一次问清
 *
 * 背景：心跳/日志都写 /dev/sda 的 33~47 MiB，可 Android 侧在
 *       /dev/block/mtdblock0（= block2mtd over sda15，16 MiB）里搜不到我们的 magic。
 *       所以要么 /dev/sda 不是 Android 的 sda(LUN0)，要么写根本没落地。
 *
 * 结论编码（delay = T + 13.6，T 见下）：
 *   12                                        -> /dev/sda 打不开
 *   18                                        -> 读不到设备尺寸
 *   20 + 10*matches                           -> matches = 三个偏移里回读一致的个数(0..3)
 *   25                                        -> 设备 < 400 GiB（不是 LUN0，只读不写）
 *
 *   T=50 -> delay 63.6  = 通道完全正常
 *   T=20 -> delay 33.6  = 写入/回读全都不成
 *   T=25 -> delay 38.6  = /dev/sda 不是 LUN0
 *
 * 安全：只有确认是 >=400 GiB 的大盘(LUN0)才允许写；否则只读不写。
 *       LUN0 的 33~47 MiB 全在 sda15(32~48 MiB) 里，就是 mtdoops 分区。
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

#define SYS_mkdir     34
#define SYS_mount     40
#define SYS_openat    56
#define SYS_close     57
#define SYS_lseek     62
#define SYS_read      63
#define SYS_write     64
#define SYS_fsync     82
#define SYS_nanosleep 101

#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define SEEK_SET 0

static const s64 offs[3] = { 49283072L, 45613056L, 34603008L };

static u32 buf[1024];
static u32 rb[1024];
static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

/* 读 /sys/class/block/sda/size（512B 扇区数）；返回 -1 失败 */
static s64 dev_sectors(void)
{
	char b[40];
	s64 fd, n, v = 0;
	int i;

	fd = sc4(SYS_openat, -100, (s64)"/sys/class/block/sda/size", O_RDONLY, 0);
	if (fd < 0)
		return -1;
	n = sc3(SYS_read, fd, (s64)b, 40);
	sc1(SYS_close, fd);
	if (n <= 0)
		return -1;
	for (i = 0; i < n; i++) {
		if (b[i] < '0' || b[i] > '9')
			break;
		v = v * 10 + (b[i] - '0');
	}
	return v;
}

void _start(void)
{
	s64 fd, sec, T;
	int i, k, matches = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);

	slp(6);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		T = 12;
		goto done;
	}

	sec = dev_sectors();
	if (sec < 0)
		sec = sc3(SYS_lseek, fd, 0, 2 /* SEEK_END */);
	if (sec < 0) {
		sc1(SYS_close, fd);
		T = 18;
		goto done;
	}

	/* sec 是 512B 扇区数；统一成 GiB */
	if (((sec * 512) >> 30) >= 400) {
		/* 是 LUN0：写三个偏移、fsync、再回读比对 */
		for (i = 0; i < 1024; i++)
			buf[i] = 0x31425a52u;		/* 填充 */
		buf[0] = 0x54485258u;			/* "XRHT" magic */
		buf[1] = (u32)sec;			/* 设备扇区数 */
		buf[2] = ('T') | ('H' << 8) | ('O' << 16) | ('R' << 24);
		buf[3] = ('Z') | ('B' << 8) | ('0' << 16) | ('1' << 24);

		for (k = 0; k < 3; k++) {
			if (sc3(SYS_lseek, fd, offs[k], SEEK_SET) < 0)
				continue;
			if (sc3(SYS_write, fd, (s64)buf, 4096) != 4096)
				continue;
			sc1(SYS_fsync, fd);
		}
		for (k = 0; k < 3; k++) {
			s64 n;

			if (sc3(SYS_lseek, fd, offs[k], SEEK_SET) < 0)
				continue;
			n = sc3(SYS_read, fd, (s64)rb, 4096);
			if (n != 4096)
				continue;
			if (rb[0] == buf[0] && rb[1] == buf[1] &&
			    rb[2] == buf[2] && rb[3] == buf[3])
				matches++;
		}
		sc1(SYS_close, fd);
		T = 20 + 10 * matches;
	} else {
		/* 不是 LUN0：只读不写 */
		sc1(SYS_close, fd);
		T = 25;
	}

done:
	{
		int rest = (int)T - 6;

		if (rest > 0)
			slp(rest);
	}
	fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (fd >= 0)
		sc3(SYS_write, fd, (s64)"b", 1);

	for (;;)
		slp(3600);
}