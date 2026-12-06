/* spitest: open /dev/spidev*, do a few SPI transfers, dump MISO to see if a device responds.
 * For thor touch (ST FTS over SPI4 / spi@990000) pre-mux gamble probe. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <glob.h>
#include <linux/spi/spidev.h>

static void dump(const char *t, const uint8_t *b, int n) {
	int i;
	printf("%s:", t);
	for (i = 0; i < n; i++)
		printf(" %02x", b[i]);
	printf("\n");
}

int main(int argc, char **argv)
{
	glob_t g;
	uint8_t mode = 0, bits = 8;
	uint32_t spd = 1000000;
	int fd, pat;

	if (glob("/dev/spidev*", 0, 0, &g) != 0) {
		printf("NO /dev/spidev*\n");
		return 1;
	}
	for (size_t i = 0; i < g.gl_pathc; i++)
		printf("node %s\n", g.gl_pathv[i]);
	fd = open(g.gl_pathv[0], O_RDWR);
	if (fd < 0) {
		printf("open %s: %s\n", g.gl_pathv[0], strerror(errno));
		return 1;
	}
	if (ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0)
		printf("wrmode: %s\n", strerror(errno));
	if (ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0)
		printf("wrbits: %s\n", strerror(errno));
	if (ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &spd) < 0)
		printf("wrspeed: %s\n", strerror(errno));

	for (pat = 0; pat < 3; pat++) {
		uint8_t tx[64], rx[64];
		struct spi_ioc_transfer tr;
		int r;

		memset(tx, 0, sizeof tx);
		memset(rx, 0xAA, sizeof rx);
		if (pat == 1)
			memset(tx, 0xFF, sizeof tx);
		if (pat == 2) {
			tx[0] = 0x00;
			tx[1] = 0x00;
		}
		memset(&tr, 0, sizeof tr);
		tr.tx_buf = (unsigned long)tx;
		tr.rx_buf = (unsigned long)rx;
		tr.len = 32;
		tr.speed_hz = spd;
		tr.bits_per_word = 8;
		r = ioctl(fd, SPI_IOC_MESSAGE(1), &tr);
		printf("pat%d xfer=%d %s\n", pat, r, r < 0 ? strerror(errno) : "ok");
		dump(" TX", tx, 16);
		dump(" RX", rx, 16);
	}
	close(fd);
	printf("SPITEST_DONE\n");
	return 0;
}
