/* spitest v4: probe ST-FTS thoroughly.
 * - control GPIO20 reset via TLMM (/dev/mem), try both polarities
 * - read GPIO21 (irq) input level
 * - SPI reads with command-byte (0x80) AND 2-byte-address framing, modes 0 & 3
 */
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

#define TLMM_BASE   0xf100000UL
#define GPIO20_OFF  0x14000UL
#define GPIO21_OFF  0x15000UL

static volatile uint32_t *tl;
static int spifd;
static uint32_t spd = 1000000;

static void g20_out(int high)
{
	if (high) tl[GPIO20_OFF/4 + 1] |= 2u;
	else      tl[GPIO20_OFF/4 + 1] &= ~2u;
}
static void g20_dir_out(void) { tl[GPIO20_OFF/4 + 0] = 0x2c0; } /* func0 drive3 pull-none OE */
static uint32_t g21_in(void)  { return tl[GPIO21_OFF/4 + 1] & 1u; }

static void xfer(int mode, const uint8_t *tx, int len, const char *tag)
{
	uint8_t m = mode, rx[32];
	struct spi_ioc_transfer tr;
	int r;
	if (len > 32) len = 32;
	memset(rx, 0xEE, sizeof rx);
	ioctl(spifd, SPI_IOC_WR_MODE, &m);
	memset(&tr, 0, sizeof tr);
	tr.tx_buf = (unsigned long)tx; tr.rx_buf = (unsigned long)rx;
	tr.len = len; tr.speed_hz = spd; tr.bits_per_word = 8;
	r = ioctl(spifd, SPI_IOC_MESSAGE(1), &tr);
	printf("%s m%d r=%d RX:", tag, mode, r);
	for (int i = 0; i < (len < 12 ? len : 12); i++) printf(" %02x", rx[i]);
	printf("\n");
}

int main(void)
{
	int mfd = open("/dev/mem", O_RDWR);
	if (mfd < 0) { printf("no /dev/mem\n"); return 1; }
	tl = mmap(0, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED, mfd, TLMM_BASE);
	if (tl == MAP_FAILED) { printf("mmap tlmm fail\n"); return 1; }

	{ glob_t g; if (glob("/dev/spidev*", 0, 0, &g)) { printf("no spidev\n"); return 1; }
	  spifd = open(g.gl_pathv[0], O_RDWR); if (spifd < 0) { printf("spidev open fail\n"); return 1; } }
	uint8_t bits = 8; ioctl(spifd, SPI_IOC_WR_BITS_PER_WORD, &bits);
	ioctl(spifd, SPI_IOC_WR_MAX_SPEED_HZ, &spd);

	g20_dir_out();
	printf("GPIO20 ctl=%08x io=%08x  GPIO21 io=%08x\n",
	       tl[GPIO20_OFF/4], tl[GPIO20_OFF/4+1], tl[GPIO21_OFF/4+1]);

	uint8_t cmd[]  = {0x80,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
	uint8_t adr0[] = {0x00,0x00,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
	uint8_t adrA[] = {0x00,0xA0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

	/* polarity A: reset LOW (assert) -> HIGH (release) */
	g20_out(0); usleep(50000);
	printf("after reset-LOW: GPIO21 in=%u\n", g21_in());
	g20_out(1); usleep(200000);
	printf("after reset-HIGH: GPIO21 in=%u\n", g21_in());
	xfer(0, cmd, 16, "cmd80");
	xfer(3, cmd, 16, "cmd80");
	xfer(0, adr0, 16, "adr00");
	xfer(0, adrA, 16, "adrA0");

	printf("DONE\n");
	(void)errno;
	return 0;
}
