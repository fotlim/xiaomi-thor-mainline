// 对照实验：大 initramfs + 最简 init（只打印并停住）
typedef long s64;
static inline s64 sys3(s64 n, s64 a, s64 b, s64 c)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
static long slen(const char *s) { long n = 0; while (s[n]) n++; return n; }
static void out(const char *s) { sys3(64, 1, (s64)s, slen(s)); }
void _start(void)
{
	out("\n[big-initramfs-test] init alive, initramfs with 47MB Image unpacked OK\n");
	for (;;) {
		static long ts[2] = { 3600, 0 };
		sys3(101, (s64)ts, 0, 0);
	}
}