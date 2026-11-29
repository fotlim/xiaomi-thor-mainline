/*
 * 探针8：编码 (n_scsi, n_block) 到重启时刻
 *   重启时刻 d = 12 + 10*n_scsi + min(n_block, 9)
 *   解码：n_scsi = (d-12)/10 ; n_block_flag = (d-12)%10
 *   其中 n_block_flag: 0 = 没有块设备, 9 = 有很多(>=9)
 */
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

#define SYS_getdents64 61
#define SYS_openat     56
#define SYS_close      57
#define SYS_nanosleep  101
#define SYS_reboot     142

#define O_RDONLY    0
#define O_DIRECTORY 0x10000

static char dbuf[2048];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int count_entries(const char *path)
{
	s64 fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY | O_DIRECTORY, 0);
	int n = 0;

	if (fd < 0)
		return 0;
	for (;;) {
		s64 r = sc3(SYS_getdents64, fd, (s64)dbuf, sizeof(dbuf));
		int off = 0;

		if (r <= 0)
			break;
		while (off < (int)r) {
			unsigned short reclen = *(unsigned short *)(dbuf + off + 16);
			const char *nm = dbuf + off + 19;

			if (!reclen)
				break;
			if (!(nm[0] == '.' && (nm[1] == 0 || (nm[1] == '.' && nm[2] == 0))))
				n++;
			off += reclen;
		}
	}
	sc1(SYS_close, fd);
	return n;
}

void _start(void)
{
	int nscsi = count_entries("/sys/class/scsi_host");
	int nblock = count_entries("/sys/class/block");
	int d;

	if (nscsi > 4)
		nscsi = 4;
	if (nblock > 9)
		nblock = 9;

	d = 12 + 10 * nscsi + nblock;
	slp(d);
	sc4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;)
		slp(3600);
}