/*
 * 探针13：把内核日志尾部编码成黑白点阵，直接画到屏幕上（不依赖任何存储）。
 *
 * 屏幕 1440x3200，ARGB8888，stride 5760 字节。
 * 格子 8x8 像素 -> 180 列 x 400 行。
 *   边框 2 格全白；
 *   四角各一个 6x6 白方块（解码时用来纠正透视）；
 *   其余格子 = 1 个 bit（白=1，黑=0），按行优先顺序承载：
 *     u32 magic 'THLK' | u16 len | u32 crc32 | len 字节数据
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
#define SYS_lseek     62
#define SYS_write     64
#define SYS_nanosleep 101
#define SYS_syslog    116

#define O_RDWR 2
#define SEEK_SET 0
#define SYSLOG_ACTION_READ_ALL 3

#define FB_ADDR   0xb8000000ULL
#define W_PX      1440
#define H_PX      3200
#define STRIDE_B  5760
#define CELL      8
#define GW        180
#define GH        400
#define BORDER    2
#define MK        6
#define PAY_MAX   8000
#define HDR_BYTES 10

static u32 bits[(GW * GH) / 8 + 8];	/* 位图 */
static u32 rowbuf[W_PX];		/* 一行像素 */
static char payload[HDR_BYTES + PAY_MAX];

static const u32 WHITE = 0xffffffffu;
static const u32 BLACK = 0xff000000u;

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static s64 op(const char *p, int flag)
{
	return sc4(SYS_openat, -100, (s64)p, flag, 0);
}

static void setbit(int idx, int val)
{
	u32 *w = &bits[idx >> 5];
	u32 m = 1u << (idx & 31);

	if (val)
		*w |= m;
	else
		*w &= ~m;
}

static int getbit(int idx)
{
	return (bits[idx >> 5] >> (idx & 31)) & 1;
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

/* 该格子是否是四个角的标记块 */
static int is_marker(int cy, int cx)
{
	int lo = BORDER, hi_x = GW - BORDER - MK, hi_y = GH - BORDER - MK;

	if (cy >= lo && cy < lo + MK) {
		if (cx >= lo && cx < lo + MK)
			return 1;
		if (cx >= hi_x && cx < hi_x + MK)
			return 1;
	}
	if (cy >= hi_y && cy < hi_y + MK) {
		if (cx >= lo && cx < lo + MK)
			return 1;
		if (cx >= hi_x && cx < hi_x + MK)
			return 1;
	}
	return 0;
}

static int cell_usable(int cy, int cx)
{
	if (cy < BORDER || cy >= GH - BORDER || cx < BORDER || cx >= GW - BORDER)
		return 0;
	return !is_marker(cy, cx);
}

void _start(void)
{
	s64 fd, got;
	int i, bitidx, nbits, nb, cy, cx, b;
	int len, total;
	u32 crc;

	/* ① 取内核日志尾部 */
	got = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)payload + HDR_BYTES, PAY_MAX, 0);
	len = (got <= 0) ? 0 : (int)got;
	if (len > PAY_MAX)
		len = PAY_MAX;

	crc = crc32((const unsigned char *)payload + HDR_BYTES, len);
	payload[0] = 'T';
	payload[1] = 'H';
	payload[2] = 'L';
	payload[3] = 'K';
	payload[4] = (char)(len & 0xff);
	payload[5] = (char)((len >> 8) & 0xff);
	payload[6] = (char)(crc & 0xff);
	payload[7] = (char)((crc >> 8) & 0xff);
	payload[8] = (char)((crc >> 16) & 0xff);
	payload[9] = (char)((crc >> 24) & 0xff);
	total = HDR_BYTES + len;

	/* ② 打包成位流 */
	nb = total * 8;
	for (i = 0; i < (GW * GH + 31) / 32; i++)
		bits[i] = 0;

	bitidx = 0;
	for (cy = 0; cy < GH && bitidx < nb; cy++) {
		for (cx = 0; cx < GW && bitidx < nb; cx++) {
			if (!cell_usable(cy, cx))
				continue;
			b = ((unsigned char *)payload)[bitidx >> 3];
			setbit(cy * GW + cx, (b >> (7 - (bitidx & 7))) & 1);
			bitidx++;
		}
	}

	/* ③ 画到屏幕 */
	fd = op("/dev/mem", O_RDWR);
	if (fd < 0)
		for (;;)
			slp(3600);

	/* 水平方向只写有效区间：[0, GW*CELL) */
	for (cy = 0; cy < GH; cy++) {
		int y0 = cy * CELL;
		int yy;

		for (cx = 0; cx < GW; cx++) {
			u32 color;
			int x0, xx;

			if (cy < BORDER || cy >= GH - BORDER ||
			    cx < BORDER || cx >= GW - BORDER)
				color = WHITE;
			else if (is_marker(cy, cx))
				color = WHITE;
			else
				color = getbit(cy * GW + cx) ? WHITE : BLACK;

			x0 = cx * CELL;
			for (xx = 0; xx < CELL; xx++)
				rowbuf[x0 + xx] = color;
		}

		for (yy = 0; yy < CELL; yy++) {
			sc3(SYS_lseek, fd, (s64)(FB_ADDR + (u64)(y0 + yy) * STRIDE_B), SEEK_SET);
			sc3(SYS_write, fd, (s64)rowbuf, (s64)STRIDE_B);
		}
	}

	sc1(SYS_close, fd);

	/* ④ 停住，等拍照 */
	for (;;)
		slp(3600);
}