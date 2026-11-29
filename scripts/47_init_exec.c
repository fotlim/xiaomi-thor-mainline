// 裸机 init：只做一件事 —— exec 一个 glibc 静态程序，失败则原地死等
typedef long s64;

static inline s64 sys4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}

#define SYS_write 64
#define SYS_execve 221
#define SYS_nanosleep 101

static long slen(const char *s) { long n = 0; while (s[n]) n++; return n; }
static void out(const char *s) { sys4(SYS_write, 1, (s64)s, slen(s), 0); }
static void nap(void) { static long ts[2] = { 3600, 0 }; sys4(SYS_nanosleep, (s64)ts, 0, 0, 0); }

void _start(void)
{
	char *argv[] = { "/glibc-hello", 0 };
	char *envp[] = { "PATH=/", 0 };

	out("\n[freestanding-init] executing /glibc-hello ...\n");
	sys4(SYS_execve, (s64) "/glibc-hello", (s64)argv, (s64)envp, 0);

	// execve 返回 = 失败
	out("[freestanding-init] execve FAILED, holding forever\n");
	for (;;)
		nap();
}