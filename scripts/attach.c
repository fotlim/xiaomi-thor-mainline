/* attach.c: attach hci_uart (QCA proto) to the BT geni-serial tty via N_HCI line discipline,
 * then report whether an hci device appeared. Equivalent to `btattach -P qca /dev/ttyHS1`. */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <glob.h>

#ifndef N_HCI
#define N_HCI 15
#endif
#define HCIUARTSETPROTO _IOW('U', 200, int)
#define HCI_UART_QCA 8

int main(int argc, char **argv)
{
	const char *dev = (argc > 1) ? argv[1] : "/dev/ttyHS1";
	int fd, ld, proto, i;
	struct termios t;
	glob_t g;

	fd = open(dev, O_RDWR | O_NOCTTY);
	if (fd < 0) { printf("open %s: %s\n", dev, strerror(errno)); return 1; }
	if (tcgetattr(fd, &t) == 0) { cfmakeraw(&t); tcsetattr(fd, TCSANOW, &t); }

	ld = N_HCI;
	if (ioctl(fd, TIOCSETD, &ld) < 0) printf("TIOCSETD N_HCI failed: %s\n", strerror(errno));
	else printf("N_HCI ldisc set on %s\n", dev);

	proto = HCI_UART_QCA;
	if (ioctl(fd, HCIUARTSETPROTO, &proto) < 0) printf("HCIUARTSETPROTO(QCA) failed: %s\n", strerror(errno));
	else printf("QCA proto set\n");

	for (i = 0; i < 6; i++) {
		usleep(500000);
		if (glob("/sys/class/bluetooth/hci*", 0, 0, &g) == 0) {
			printf("BT devices:");
			for (size_t j = 0; j < g.gl_pathc; j++) printf(" %s", g.gl_pathv[j]);
			printf("\n");
			globfree(&g);
		}
	}
	printf("ATTACH_DONE\n");
	return 0;
}
