/*
 * probe115: 关键时刻心跳 —— 只问一个问题："挂死"是机器死了，还是 b→kmsg_dump 死了
 *
 * 和 p83 的基线尽量一致（进 init 后基本就是睡，T=60 触发 sysrq-b），
 * 只在关键时刻插少量心跳（每 5 s 一次，一次 4 KiB + fsync，扰动很小）：
 *   t≈4 s  清两个位置（防止旧值骗人）
 *   t≈9..59 s 每 5 s 一次心跳，值 = 内核 uptime 秒数
 *   t≈59.5 s 最后再心跳一次，**紧接着**就写 sysrq-trigger("b")
 *
 * 读回后（root）：
 *   dd if=/dev/block/sda bs=4096 skip=12032 count=1 | od -A n -t x4 -N 16
 *
 *   正常完成 (delay≈73.6)  : 最后一值 ≈59，b 生效
 *   挂死     (delay≈110.7) : 最后一值 ≈59 -> 整机到 b 那一刻都活着
 *                             => 死的是 b 这条路（emergency_restart → kmsg_dump）
 *                            最后一值 ≈K<59 -> 内核在 uptime K 就真的死了
 *   没有 magic             : 这个 boot 里写盘就没成功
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

#ifndef TRIG_S
#define TRIG_S 60
#endif
#ifndef STEP_S
#define STEP_S 5
#endif
#define FIRST_S 4

static u32 buf[1024];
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

static void mkbeat(u32 val, u32 tag)
{
	int i;

	for (i = 4; i < 1024; i++)
		buf[i] = 0x31425a52u;
	buf[0] = 0x54485258u;
	buf[1] = val;
	buf[2] = val ^ 0xa5a5a5a5u;
	buf[3] = tag;
}

static int put(s64 fd, s64 off, u32 val, u32 tag)
{
	mkbeat(val, tag);
	if (sc3(SYS_lseek, fd, off, SEEK_SET) < 0)
		return -1;
	if (sc3(SYS_write, fd, (s64)buf, 4096) != 4096)
		return -1;
	return sc1(SYS_fsync, fd) < 0 ? -1 : 0;
}

void _start(void)
{
	s64 fd, up, T = TRIG_S;
	int i, n_ok = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(FIRST_S);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd >= 0) {
		/* 清零，避免上一次的旧值 */
		for (i = 0; i < 1024; i++)
			buf[i] = 0;
		if (sc3(SYS_lseek, fd, OFF_A, SEEK_SET) >= 0) {
			sc3(SYS_write, fd, (s64)buf, 4096);
			sc1(SYS_fsync, fd);
		}
		if (sc3(SYS_lseek, fd, OFF_B, SEEK_SET) >= 0) {
			sc3(SYS_write, fd, (s64)buf, 4096);
			sc1(SYS_fsync, fd);
		}

		/* 心跳：从 FIRST_S+STEP_S 开始，每 STEP_S 一次，一直到 TRIG_S-1 */
		for (i = FIRST_S + STEP_S; i < TRIG_S; i += STEP_S) {
			up = uptime_s();
			if (up < 0)
				up = 0;
			if (put(fd, OFF_A, (u32)up, 1) == 0)
				n_ok++;
			if (put(fd, OFF_B, (u32)up, 2) == 0)
				n_ok++;
			/* 睡到下一个刻度 */
			{
				int cur = i;
				int nxt = i + STEP_S;

				if (nxt > TRIG_S)
					nxt = TRIG_S;
				slp(nxt - cur);
			}
		}

		/* 最后一下：紧贴 b */
		up = uptime_s();
		put(fd, OFF_A, (u32)(up < 0 ? 0 : up), 0x11);
		put(fd, OFF_B, (u32)(up < 0 ? 0 : up), 0x12);
		sc1(SYS_close, fd);
	}

	/* 睡到 T 再触发 b（b 是唯一走 printk/kmsg_dump 的一步） */
	{
		int spent = TRIG_S;

		if (spent < T)
			slp(T - spent);
	}
	fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (fd >= 0)
		sc3(SYS_write, fd, (s64)"b", 1);

	for (;;)
		slp(3600);
}