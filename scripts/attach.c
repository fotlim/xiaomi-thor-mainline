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

	{
		int protos[2] = {0 /*H4*/, 8 /*QCA*/};
		const char *pn[2] = {"H4", "QCA"};
		for (int k = 0; k < 2; k++) {
			proto = protos[k];
			if (ioctl(fd, HCIUARTSETPROTO, &proto) < 0)
				printf("HCIUARTSETPROTO(%s=%d) failed: %s\n", pn[k], protos[k], strerror(errno));
			else { printf("proto set: %s=%d\n", pn[k], protos[k]); break; }
		}
	}

	for (i = 0; i < 8; i++) {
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
