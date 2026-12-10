#define _GNU_SOURCE
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdlib.h>

static pid_t child = -1;

static void fwd(int s) { if (child > 0) kill(child, s); }

static void spawn_shell(void)
{
	pid_t p = fork();
	if (p == 0) {
		char *av[] = { "/bin/bash", "-i", 0 };
		char *ep[] = {
			"TERM=dumb", "HOME=/root", "SHELL=/bin/bash",
			"PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", 0
		};
		execve("/bin/bash", av, ep);
		_exit(127);
	}
	child = p;
}

int main(void)
{
	signal(SIGTERM, fwd);
	signal(SIGINT, fwd);
	signal(SIGHUP, fwd);
	signal(SIGCHLD, SIG_DFL);

	spawn_shell();
	for (;;) {
		int st;
		pid_t p = waitpid(-1, &st, 0);
		if (p < 0) {          /* no children left */
			sleep(1);
			spawn_shell();
			continue;
		}
		if (p == child) {     /* interactive shell exited -> respawn */
			child = -1;
			spawn_shell();
		}
		/* otherwise: reaped an orphan/zombie child */
	}
}
