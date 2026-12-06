/* SPDX-License-Identifier: GPL-2.0-only */
/* Load only the modules enumerated at build time, on explicit console request. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>
int main(int argc, char **argv)
{
	char name[96];
	const char *dir = argc > 1 ? argv[1] : "/lib/thor-bt";

	if (chdir(dir) < 0) { perror(dir); return 1; }
	FILE *list = fopen("order", "r");
	if (!list) { perror("order"); return 1; }
	while (fgets(name, sizeof(name), list)) {
		name[strcspn(name, "\n")] = 0;
		if (!*name || strchr(name, '/')) return 1;
		int fd = open(name, O_RDONLY | O_CLOEXEC);
		if (fd < 0 || (syscall(SYS_finit_module, fd, "", 0) < 0 && errno != EEXIST)) {
			perror(name); return 1;
		}
		close(fd);
		printf("loaded %s\n", name);
	}
	return ferror(list) ? 1 : 0;
}
