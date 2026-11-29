/* 探针2：openat + lseek 若干设备，再 sleep/reboot（验证块设备访问路径） */
typedef long s64;
#define O_RDONLY 0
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
static void slp(long s)
{
	static long ts[2];

	ts[0] = s;
	ts[1] = 0;
	sc2(101, (s64)ts, 0);
}
void _start(void)
{
	static const char *paths[4] = {
		"/dev/sda11", "/dev/sda", "/dev/block/sda11", "/dev/null"
	};
	int i;
	s64 fd;

	for (i = 0; i < 4; i++) {
		fd = sc4(56, -100, (s64)paths[i], O_RDONLY, 0);
		if (fd >= 0) {
			sc3(62, fd, 0, 2);	/* lseek END */
			sc1(57, fd);
		}
	}
	slp(5);
	sc4(142, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;)
		slp(3600);
}