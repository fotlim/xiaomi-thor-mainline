/* spitest v5: FTM5/FTS probe. Reset touch (GPIO20 release), then try FTM5 chip-id read
 * (cmd 0xFA + 32-bit addr 0x20000000, several byte orders) + FTS event reads, to see if IC drives MISO. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <glob.h>
#include <linux/spi/spidev.h>

#define TLMM_BASE 0xf100000UL
#define G20_OFF   0x14000UL

static int spifd; static uint32_t spd = 1000000;
static volatile uint32_t *tl;

static void rd(uint8_t mode, uint8_t *tx, int len, const char *tag)
{
	uint8_t m = mode, rx[32]; struct spi_ioc_transfer tr; int r;
	if (len > 32) len = 32;
	memset(rx, 0xEE, sizeof rx);
	ioctl(spifd, SPI_IOC_WR_MODE, &m);
	memset(&tr, 0, sizeof tr);
	tr.tx_buf = (unsigned long)tx; tr.rx_buf = (unsigned long)rx;
	tr.len = len; tr.speed_hz = spd; tr.bits_per_word = 8;
	r = ioctl(spifd, SPI_IOC_MESSAGE(1), &tr);
	printf("%s r=%d RX:", tag, r);
	for (int i = 0; i < 16; i++) printf(" %02x", rx[i]);
	printf("\n");
}

int main(void)
{
	int mfd = open("/dev/mem", O_RDWR);
	if (mfd < 0) { printf("no /dev/mem\n"); return 1; }
	tl = mmap(0, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED, mfd, TLMM_BASE);
	if (tl == MAP_FAILED) { printf("mmap fail\n"); return 1; }
	tl[G20_OFF/4] = 0x2c0;        /* GPIO20 output */
	tl[G20_OFF/4 + 1] &= ~2u; usleep(50000);
	tl[G20_OFF/4 + 1] |= 2u; usleep(200000);   /* release reset */
	printf("reset done; GPIO21 in=%u\n", tl[0x15000/4 + 1] & 1u);

	{ glob_t g; if (glob("/dev/spidev*", 0, 0, &g)) return 1;
	  spifd = open(g.gl_pathv[0], O_RDWR); if (spifd < 0) return 1; }
	uint8_t bits = 8; ioctl(spifd, SPI_IOC_WR_BITS_PER_WORD, &bits);
	ioctl(spifd, SPI_IOC_WR_MAX_SPEED_HZ, &spd);

	/* FTM5 chip-id: 0xFA + addr 0x20000000 (BE / LE), mode 0 */
	uint8_t fa_be[] = {0xFA,0x20,0x00,0x00,0x00, 0,0,0,0,0,0,0,0,0,0,0};
	uint8_t fa_le[] = {0xFA,0x00,0x00,0x00,0x20, 0,0,0,0,0,0,0,0,0,0,0};
	uint8_t fa_a0[] = {0xFA,0x00,0x00,0x00,0x00, 0,0,0,0,0,0,0,0,0,0,0};
	/* FTS4-style */
	uint8_t c86[] = {0x86,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
	uint8_t c80[] = {0x80,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
	/* FTM5 scan-on 0xA0 0x00 */
	uint8_t scan[] = {0xA0,0x00,0x00,0,0,0,0,0,0,0,0,0,0,0,0,0};

	rd(0, fa_be, 16, "FA_be");
	rd(0, fa_le, 16, "FA_le");
	rd(0, fa_a0, 16, "FA_0");
	rd(0, scan, 16, "A0scan");
	rd(0, c86, 16, "c86");
	rd(0, c80, 16, "c80");
	rd(0, fa_be, 16, "FA_be2");
	printf("DONE\n");
	return 0;
}
