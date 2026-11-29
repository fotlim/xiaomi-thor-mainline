/*
 * thor initramfs init：把内核日志写进闪存 + 用"重启时刻"编码扫描结论。
 *
 * 结论编码（相对 init 启动，init 约在内核启动后 4 秒运行）：
 *   A 找到 4MB 分区(misc) 并写入成功      -> 等 50 秒再重启  => 复位约 +54 秒
 *   B 只找到 16MB 分区并写入成功          -> 等 60 秒再重启  => 复位约 +64 秒
 *   C 看到块设备但没有 4MB/16MB 分区      -> 等 80 秒再重启  => 复位约 +84 秒
 *   D 完全没看到任何块设备（UFS 未探测）  -> 等 100 秒再重启 => 复位约 +104 秒
 *
 * 记录格式（写在目标分区 大小/2 偏移处）：
 *   magic "THORLOG1"(8B) | version u32 | log_len u32 | ndev u32 | flags u32
 *   设备表 ndev × 8B：lun u8 | part u8 | pad u16 | size_kb u32
 *   内核日志原文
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
#define SYS_reboot    142

#define O_RDONLY 0
#define O_WRONLY 1
#define SEEK_SET 0
#define SEEK_END 2
#define SYSLOG_ACTION_READ_ALL 3

#define LOG_MAX  (512UL * 1024)
#define MISC_SZ  (4UL * 1024 * 1024)
#define MTD_SZ   (16UL * 1024 * 1024)

static char logbuf[LOG_MAX];
static char pathbuf[24];

struct dent {
	unsigned char lun;
	unsigned char part;	/* 0 = 整盘 */
	unsigned short pad;
	unsigned int kb;
} __attribute__((packed));

static struct dent devtab[32];
static int ndev;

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

/* part == 0 表示整盘 "/dev/sdX"，否则 "/dev/sdX<N>" */
static void mkpath(int lun, int part)
{
	int i = 0, d = 0;
	char num[4];

	pathbuf[0] = '/';
	pathbuf[1] = 'd';
	pathbuf[2] = 'e';
	pathbuf[3] = 'v';
	pathbuf[4] = '/';
	pathbuf[5] = 's';
	pathbuf[6] = 'd';
	pathbuf[7] = (char)('a' + lun);
	i = 8;
	if (part == 0) {
		pathbuf[i] = 0;
		return;
	}
	if (part >= 10) {
		num[0] = (char)('0' + part / 10);
		num[1] = (char)('0' + part % 10);
		d = 2;
	} else {
		num[0] = (char)('0' + part);
		d = 1;
	}
	for (int j = 0; j < d; j++)
		pathbuf[i + j] = num[j];
	pathbuf[i + d] = 0;
}

static unsigned long dev_size(const char *p)
{
	s64 fd = op(p, O_RDONLY);
	s64 sz;

	if (fd < 0)
		return 0;
	sz = sc3(SYS_lseek, fd, 0, SEEK_END);
	sc1(SYS_close, fd);
	return (sz > 0) ? (unsigned long)sz : 0;
}

void _start(void)
{
	unsigned long sz;
	int lun, part, i, tries;
	int tlun = -1, tpart = -1, target_kb = 0, wrote = 0;

	/* ① 扫描：整盘 + 分区，最多等 45 秒 */
	for (tries = 0; tries < 45; tries++) {
		ndev = 0;
		tlun = tpart = -1;
		target_kb = 0;
		for (lun = 0; lun < 6; lun++) {
			for (part = 0; part <= 40; part++) {
				mkpath(lun, part);
				sz = dev_size(pathbuf);
				if (!sz)
					continue;
				if (ndev < 32) {
					devtab[ndev].lun = (unsigned char)lun;
					devtab[ndev].part = (unsigned char)part;
					devtab[ndev].pad = 0;
					devtab[ndev].kb = (unsigned int)(sz / 1024);
					ndev++;
				}
				if (tlun < 0 && sz == MISC_SZ) {
					tlun = lun; tpart = part; target_kb = 4096;
				}
			}
		}
		if (tlun >= 0 || ndev)
			break;
		slp(1);
	}

	/* ② 没有 4MB 就退一步找 16MB */
	if (tlun < 0) {
		for (i = 0; i < ndev; i++) {
			if ((unsigned long)devtab[i].kb * 1024 == MTD_SZ) {
				tlun = devtab[i].lun;
				tpart = devtab[i].part;
				target_kb = 16384;
				break;
			}
		}
	}

	/* ③ 取日志并写盘 */
	{
		s64 got = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)logbuf, LOG_MAX, 0);
		u32 len = (got < 0) ? 0 : (u32)got;

		if (len > LOG_MAX)
			len = LOG_MAX;

		if (tlun >= 0) {
			s64 fd;

			mkpath(tlun, tpart);
			fd = op(pathbuf, O_WRONLY);
			if (fd >= 0) {
				char hdr[24];
				const char *m = "THORLOG1";
				int k;

				for (k = 0; k < 8; k++)
					hdr[k] = m[k];
				*(u32 *)(hdr + 8) = 1;
				*(u32 *)(hdr + 12) = len;
				*(u32 *)(hdr + 16) = (u32)ndev;
				*(u32 *)(hdr + 20) = (u32)target_kb;

				sc3(SYS_lseek, fd, (s64)(target_kb * 1024UL / 2), SEEK_SET);
				sc3(SYS_write, fd, (s64)hdr, 24);
				if (ndev)
					sc3(SYS_write, fd, (s64)devtab, ndev * 8);
				if (len)
					sc3(SYS_write, fd, (s64)logbuf, (s64)len);
				sc1(SYS_close, fd);
				wrote = 1;
			}
		}
	}

	/* ④ 用不同的重启时刻编码结论（扫描到设备时很快 break，D 情况固定耗 45 秒） */
	if (wrote && target_kb == 4096)
		slp(45);		/* A: 写入 misc 成功      -> 约 +50s */
	else if (wrote)
		slp(60);		/* B: 只写入 16MB 分区    -> 约 +65s */
	else if (ndev)
		slp(75);		/* C: 有设备但无可写目标  -> 约 +80s */
	else
		slp(65);		/* D: 无块设备(45s 扫描后) -> 约 +114s */

	sc4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;)
		slp(3600);
}