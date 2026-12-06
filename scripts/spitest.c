/* spitest v6: FTM5 chip-id probe. Sends FTM5 register-read (0xFA + 32-bit BE addr) over SPI.
 * Chip ID at reg 0x20000000, SYSTEM_RESET at 0x20000024=0x81. Data returns after the 5-byte cmd.
 * Relies on GPIO20(reset) already deasserted (gpio-hog high) + rails on. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <glob.h>
#include <linux/spi/spidev.h>

static int spifd; static uint32_t spd = 1000000;

static void xfer(uint8_t mode, uint8_t *tx, int len, uint8_t *rx, const char *tag)
{
	uint8_t m = mode; struct spi_ioc_transfer tr; int r;
	ioctl(spifd, SPI_IOC_WR_MODE, &m);
	memset(&tr, 0, sizeof tr);
	tr.tx_buf = (unsigned long)tx; tr.rx_buf = (unsigned long)rx; tr.len = len;
	tr.speed_hz = spd; tr.bits_per_word = 8;
	r = ioctl(spifd, SPI_IOC_MESSAGE(1), &tr);
	printf("%s m%d r=%d RX:", tag, mode, r);
	for (int i = 0; i < len && i < 16; i++) printf(" %02x", rx[i]);
	printf("\n");
}

int main(void)
{
	glob_t g;
	if (glob("/dev/spidev*", 0, 0, &g) != 0) { printf("no spidev\n"); return 1; }
	spifd = open(g.gl_pathv[0], O_RDWR);
	if (spifd < 0) { printf("open spidev: %s\n", strerror(errno)); return 1; }
	uint8_t bits = 8;
	ioctl(spifd, SPI_IOC_WR_BITS_PER_WORD, &bits);
	ioctl(spifd, SPI_IOC_WR_MAX_SPEED_HZ, &spd);

	/* chip-id read: 0xFA + addr 0x20000000 (BE) + pad; data at [5:] */
	uint8_t tx[16], rx[16];
	for (int k = 0; k < 2; k++) {
		uint8_t mode = k ? 3 : 0;
		memset(tx, 0, sizeof tx); memset(rx, 0xEE, sizeof rx);
		tx[0] = 0xFA; tx[1] = 0x20; tx[2] = 0x00; tx[3] = 0x00; tx[4] = 0x00;
		xfer(mode, tx, 16, rx, "chipid");
	}
	/* system reset: 0xFA + addr 0x20000024 + val 0x81 */
	memset(tx, 0, sizeof tx); memset(rx, 0, sizeof rx);
	tx[0] = 0xFA; tx[1] = 0x20; tx[2] = 0x00; tx[3] = 0x00; tx[4] = 0x24; tx[5] = 0x81;
	xfer(0, tx, 8, rx, "sysrst");
	usleep(160000);
	/* re-read chip id after reset */
	memset(tx, 0, sizeof tx); memset(rx, 0xEE, sizeof rx);
	tx[0] = 0xFA; tx[1] = 0x20; tx[2] = 0x00; tx[3] = 0x00; tx[4] = 0x00;
	xfer(0, tx, 16, rx, "chipid2");
	printf("DONE\n");
	return 0;
}
