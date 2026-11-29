/*
 * 探针7：什么都不做，永久停住。
 * 目的：让内核自己把启动日志（含晚期 initcall 的 UFS/PHY/regulator 报错）
 *       留在屏幕上，用户在窗口期内拍照即可。
 * 配合 loader ACT=3（不启看门狗）。
 */
typedef long s64;
static inline s64 sc2(s64 n, s64 a, s64 b)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory");
	return x0;
}
static void slp(long s)
{
	static long ts[2];

	ts[0] = s;
	ts[1] = 0;
	sc2(101, (s64)ts, 0);
}
void _start(void)
{
	for (;;)
		slp(3600);
}