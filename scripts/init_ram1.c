/*
 * 探针 R1：跨重启的 RAM 记忆测试
 *
 * 目的：判断「PSCI SYSTEM_RESET 热重启后，高位物理内存里的数据还在不在」。
 * 如果还在，就能把内核日志存进 RAM、下次开机由 loader 读出来画成点阵，
 * 彻底绕开「面板只有几秒可看」和「UFS 不出块设备」两座大山。
 *
 * 做法：
 *   ① 开机先在 /dev/mem 的 PA_RAM 读 16 字节（写之前先读，才能看出上一次的痕迹）
 *   ② 魔数对上 -> 计数器 +1，屏幕顶部涂【绿】；没对上 -> 计数器 = 1，涂【红】
 *   ③ 记录写回 PA_RAM，然后停机（loader 的看门狗会在 WD 秒后自动重启）
 *
 * 判读：第二次开机看到【绿条】= RAM 跨重启保留，通道成立。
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

#define SYS_openat    56
#define SYS_close     57
#define SYS_read      63
#define SYS_lseek     62
#define SYS_write     64
#define SYS_nanosleep 101

#define O_RDWR    2
#define SEEK_SET  0

/* 记忆槽：6 GiB 处，正常内核几乎不会碰的高位 */
#define PA_RAM    0x180000000ULL
/* 屏幕：ABL 留下的 splash framebuffer */
#define FB_ADDR   0xb8000000ULL
#define W_PX      1440
#define STRIDE_B  5760
#define BAND_ROWS 200		/* 只涂顶部 200 行，别搅乱内核数据 */

#define REC_SIZE  16
#define RED       0xffff0000u
#define GREEN     0xff00ff00u

static u32 rowbuf[W_PX];
static unsigned char rec[REC_SIZE];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static s64 open_mem(void)
{
	return sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
}

static int magic_ok(void)
{
	return rec[0] == 'T' && rec[1] == 'H' && rec[2] == 'O' && rec[3] == 'R' &&
	       rec[4] == 'R' && rec[5] == 'A' && rec[6] == 'M' && rec[7] == '1';
}

static void put32(int off, u32 v)
{
	rec[off] = (unsigned char)(v & 0xff);
	rec[off + 1] = (unsigned char)((v >> 8) & 0xff);
	rec[off + 2] = (unsigned char)((v >> 16) & 0xff);
	rec[off + 3] = (unsigned char)((v >> 24) & 0xff);
}

static u32 get32(int off)
{
	return (u32)rec[off] | ((u32)rec[off + 1] << 8) |
	       ((u32)rec[off + 2] << 16) | ((u32)rec[off + 3] << 24);
}

static u32 crc32(const unsigned char *p, int n)
{
	u32 crc = 0xffffffffu;
	int i, k;

	for (i = 0; i < n; i++) {
		crc ^= p[i];
		for (k = 0; k < 8; k++)
			crc = (crc >> 1) ^ (0xedb88320u & (0 - (crc & 1)));
	}
	return ~crc;
}

static void paint(u32 color)
{
	s64 fd = open_mem();
	int y, x;

	if (fd < 0)
		return;
	for (x = 0; x < W_PX; x++)
		rowbuf[x] = color;
	for (y = 0; y < BAND_ROWS; y++) {
		sc3(SYS_lseek, fd, (s64)(FB_ADDR + (u64)y * STRIDE_B), SEEK_SET);
		sc3(SYS_write, fd, (s64)rowbuf, (s64)STRIDE_B);
	}
	sc1(SYS_close, fd);
}

void _start(void)
{
	s64 fd, n;
	u32 cnt;
	int found;
	int i;

	/* ① 先读旧痕迹（必须在写之前） */
	fd = open_mem();
	if (fd < 0) {
		/* 连 /dev/mem 都打不开：涂红 + 停住 */
		paint(RED);
		for (;;)
			slp(3600);
	}

	sc3(SYS_lseek, fd, (s64)PA_RAM, SEEK_SET);
	n = sc3(SYS_read, fd, (s64)rec, REC_SIZE);
	if (n != REC_SIZE)
		for (i = 0; i < REC_SIZE; i++)
			rec[i] = 0;

	found = magic_ok();
	cnt = found ? (get32(8) + 1) : 1;

	/* ② 写回新记录 */
	put32(8, cnt);
	put32(12, crc32(rec, 12));
	sc3(SYS_lseek, fd, (s64)PA_RAM, SEEK_SET);
	sc3(SYS_write, fd, (s64)rec, REC_SIZE);
	sc1(SYS_close, fd);

	/* ③ 绿 = 上次的痕迹还在；红 = 全新的 RAM */
	paint(found ? GREEN : RED);

	/* ④ 停住，等看门狗重启 */
	for (;;)
		slp(3600);
}