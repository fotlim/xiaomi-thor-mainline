/* 探针3：只做 syslog(READ_ALL) 到 512KB 缓冲区，再 sleep/reboot（验证取日志） */
typedef long s64;
static inline s64 sc2(s64 n, s64 a, s64 b)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory");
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
#define LOG_MAX (512 * 1024)
static char logbuf[LOG_MAX];
static volatile unsigned int loglen;

static void slp(long s)
{
	static long ts[2];

	ts[0] = s;
	ts[1] = 0;
	sc2(101, (s64)ts, 0);
}
void _start(void)
{
	s64 got = sc4(116, 3, (s64)logbuf, LOG_MAX, 0);	/* syslog READ_ALL */

	loglen = (got < 0) ? 0 : (unsigned int)got;
	slp(5);
	sc4(142, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;)
		slp(3600);
}