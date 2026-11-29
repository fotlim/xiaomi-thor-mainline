/*
 * probe110: 心跳探针 —— 回答"到底是机器冻死了，还是我们自己的 b 触发路径死了"
 *
 * 动机：
 *   到现在每一次"挂死"都是 看门狗(delay ≈ WD + 10.7)。
 *   但 sysrq 'c'/'d'(大段 printk) 早就实测会把整机锁死，而 'b' 走的是
 *   emergency_restart() → kmsg_dump(KMSG_DUMP_EMERG)（kernel/reboot.c:90），
 *   printk 既然在 0.21 s 之后就不再进 ring buffer，这条路径一样可能死锁。
 *   若如此，那"随机冻死"就只是测量通道的假象。
 *
 * 做法：
 *   完全不碰 printk / sysrq / kmsg_dump。
 *   每秒把 /proc/uptime 的秒数写进 UFS 裸块并 fsync（三个冗余位置），写到 190 s；
 *   看门狗(WD=200)在另一个核上到点自己 SYSTEM_RESET。
 *   回 Android 后 dd 读回：
 *     序号 = 内核最后活着的 uptime 秒数
 *     一直写到 190 = 内核根本没死过，之前全是 b/kmsg_dump 通道的锅
 *
 * 注1: p99 里有个 bug（把数组地址当偏移 lseek），所以那次的"心跳"其实只跑了一次
 *      且失败。这里是修正版。
 * 注2: 6.13 那棵树上 /dev/sda 可能压根没出现（UFS 没绑），所以先等设备。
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
#define O_RDWR   2
#define SEEK_SET 0

#define HB_COUNT 3
static const s64 hb_off[HB_COUNT] = {
	49283072L,		/* 47.0 MiB = sda15 内 +15 MiB (slot7) */
	45613056L,		/* 43.5 MiB = sda15 内 +11.5 MiB (slot5) */
	34603008L,		/* 33.0 MiB = sda15 内 +1 MiB (slot0) */
};

#ifndef LIMIT_S
#define LIMIT_S 190
#endif

static u32 beat[1024];
static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

/* /proc/uptime 的整数秒；失败返回 -1 */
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

/* 三个位置全写一遍；返回 0 = 三个都成功 */
static int beat_all(u32 val)
{
	int k, ok = 0;

	for (k = 0; k < HB_COUNT; k++) {
		s64 fd, n;

		beat[0] = 0x54485258u;		/* THRX */
		beat[1] = val;
		beat[2] = val ^ 0xa5a5a5a5u;
		beat[3] = (u32)k;

		fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
		if (fd < 0)
			continue;
		if (sc3(SYS_lseek, fd, hb_off[k], SEEK_SET) < 0) {
			sc1(SYS_close, fd);
			continue;
		}
		n = sc3(SYS_write, fd, (s64)beat, 4096);
		if (n != 4096) {
			sc1(SYS_close, fd);
			continue;
		}
		sc1(SYS_fsync, fd);
		sc1(SYS_close, fd);
		ok++;
	}
	return ok == HB_COUNT ? 0 : -1;
}

void _start(void)
{
	s64 fd, up;
	int i, waited = 0, ever = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(4);

	/* 等 /dev/sda 出现（UFS 探测可能晚）——最多 60 s */
	for (;;) {
		fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
		if (fd >= 0) {
			sc1(SYS_close, fd);
			ever = 1;
			break;
		}
		if (waited >= 60)
			break;
		waited++;
		slp(1);
	}

	/* 清零三个位置，避免旧值骗人 */
	for (i = 0; i < 1024; i++)
		beat[i] = 0;
	for (i = 0; i < HB_COUNT; i++) {
		fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
		if (fd < 0)
			break;
		if (sc3(SYS_lseek, fd, hb_off[i], SEEK_SET) >= 0)
			sc3(SYS_write, fd, (s64)beat, 4096);
		sc1(SYS_fsync, fd);
		sc1(SYS_close, fd);
	}

	/* 心跳：值 = 内核 uptime 秒数 */
	up = 0;
	for (i = 0; i < LIMIT_S; i++) {
		up = uptime_s();
		if (up < 0)
			up = 0;
		if (!ever)
			break;
		if (beat_all((u32)up) < 0 && i > 140)
			break;		/* 写盘彻底坏了就收摊 */
		if (up >= LIMIT_S)
			break;
		slp(1);
	}
	/* 收尾：写一个"跑完了"的哨兵（高 16 位是 0xBEEF） */
	if (ever)
		beat_all(0xbeef0000u | (u32)(up & 0xffff));

	/* 什么都不做，等看门狗 */
	for (;;)
		slp(3600);
}