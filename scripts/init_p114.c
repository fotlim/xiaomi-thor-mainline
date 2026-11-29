/*
 * probe114: 心跳探针（用 p113 已经验证过的写法：open 一次、lseek+write+fsync）
 *
 * 目的：完全不碰 printk / sysrq，回答"到底是机器冻死，还是 b→kmsg_dump 死锁"。
 *   每秒把 /proc/uptime 的秒数写进 /dev/sda 的 47.0 MiB（= sda15 内 +15 MiB，slot7），
 *   每 10 秒再写一份到 43.5 MiB（slot5，防 Android 下一次启动擦掉其中一个）。
 *   循环跑完后（约 136 s）再做一次回读校验，然后用 sysrq-b 立即重启：
 *     T=20 -> 回读一致（该 boot 的写盘通道是好的）
 *     T=40 -> 回读不一致
 *   看门狗 WD=170（若 b 路径又死锁，看门狗 180.7 s 兜底）。
 *
 * 读回后怎么看（Android 侧，root）：
 *   dd if=/dev/block/sda bs=4096 skip=12032 count=1 | od -A n -t x4 -N 16
 *     第 0 个 word = 54485258 ("XRHT" magic)
 *     第 1 个 word = 内核最后活着的 uptime 秒数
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

#define OFF_A 49283072L		/* 47.0 MiB */
#define OFF_B 45613056L		/* 43.5 MiB */

#ifndef LIMIT_S
#define LIMIT_S 130
#endif

static u32 buf[1024];
static u32 rb[1024];
static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static s64 uptime_s(void)
{
	char b[32];
	s64 fd, n, v = 0;
	int i;

	fd = sc4(SYS_openat, -100, (s64)"/proc/uptime", O_RDONLY, 0);
	if (fd < 0)
		return -1;
	n = sc3(SYS_read, fd, (s64)b, 32);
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

static void mkbeat(u32 up, u32 tag)
{
	int i;

	for (i = 4; i < 1024; i++)
		buf[i] = 0x31425a52u;
	buf[0] = 0x54485258u;		/* "XRHT" magic */
	buf[1] = up;			/* uptime 秒 */
	buf[2] = up ^ 0xa5a5a5a5u;
	buf[3] = tag;
}

static int put(s64 fd, s64 off)
{
	if (sc3(SYS_lseek, fd, off, SEEK_SET) < 0)
		return -1;
	if (sc3(SYS_write, fd, (s64)buf, 4096) != 4096)
		return -1;
	return sc1(SYS_fsync, fd) < 0 ? -1 : 0;
}

void _start(void)
{
	s64 fd, up, T;
	int i, errs = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(6);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		T = 10;
		goto done;
	}

	for (i = 0; i < LIMIT_S; i++) {
		up = uptime_s();
		if (up < 0)
			up = 0;
		mkbeat((u32)up, 1);
		if (put(fd, OFF_A) < 0)
			errs++;
		if ((i % 10) == 0) {
			mkbeat((u32)up, 2);
			put(fd, OFF_B);
		}
		if (up >= LIMIT_S)
			break;
		slp(1);
	}

	/* 回读校验 */
	up = uptime_s();
	mkbeat((u32)(up < 0 ? 0 : up), 1);
	if (sc3(SYS_lseek, fd, OFF_A, SEEK_SET) >= 0 &&
	    sc3(SYS_read, fd, (s64)rb, 4096) == 4096 &&
	    rb[0] == buf[0] && rb[1] == buf[1] && rb[2] == buf[2] && rb[3] == buf[3])
		T = 20;
	else
		T = 40;

	sc1(SYS_close, fd);

done:
	/* 额外延时再触发 b：
	 *   10 = /dev/sda 打不开；20 = 回读一致；40 = 回读不一致
	 * delay = 进 init 到实际重启 ≈ 6+LIMIT_S+T + 13.6
	 *   一致   -> 149.6+20 = 169.6
	 *   不一致 -> 149.6+40 = 189.6
	 *   打不开 -> 6+10+13.6 = 29.6
	 *   卡死   -> 看门狗 200+10.7 = 210.7
	 */
	if (T > 0)
		slp((long)T);
	fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (fd >= 0)
		sc3(SYS_write, fd, (s64)"b", 1);

	for (;;)
		slp(3600);
}