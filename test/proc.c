/*
 * What a Unix program asks of its process: environ, setenv and
 * unsetenv, fork with execv and execve, waitpid's statuses,
 * close-on-exec, times, the time zone, rewinddir, setlocale, EPIPE,
 * pthread_exit and its cleanup handlers.  Prints a line for each and
 * FAIL for what is wrong.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <sys/times.h>
#include <sys/wait.h>

int	failed;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

static char*
env(char *name)
{
	char **e;
	size_t n;

	n = strlen(name);
	for(e = environ; *e != NULL; e++)
		if(strncmp(*e, name, n) == 0 && (*e)[n] == '=')
			return *e + n + 1;
	return NULL;
}

static void
environment(void)
{
	char *s;

	s = env("path");
	check("environ has path", s != NULL && strchr(s, 1) != NULL);
	s = env("PATH");
	check("environ has PATH", s != NULL && strstr(s, "/bin") != NULL && strchr(s, 1) == NULL);
	check("setenv", setenv("cxx9test", "one", 1) == 0 && (s = getenv("cxx9test")) != NULL
		&& strcmp(s, "one") == 0);
	check("setenv keeps", setenv("cxx9test", "two", 0) == 0 && strcmp(getenv("cxx9test"), "one") == 0);
	check("unsetenv", unsetenv("cxx9test") == 0 && getenv("cxx9test") == NULL);
	check("setenv's bad name", setenv("a=b", "c", 1) == -1);
}

static void	closeonexec(void);

static int
run(char *cmd, char **envp)
{
	char *argv[] = {"rc", "-c", cmd, NULL};
	int pid, st;

	pid = fork();
	if(pid == 0){
		if(envp != NULL)
			execve("/bin/rc", argv, envp);
		else
			execv("/bin/rc", argv);
		_exit(127);
	}
	if(waitpid(pid, &st, 0) != pid)
		return -1;
	return st;
}

static void
processes(void)
{
	char *envp[] = {"cxx9a=x", "cxx9b=y\1z", NULL};
	int st, pid;

	st = run("exit ''", NULL);
	check("exit status 0", WIFEXITED(st) && WEXITSTATUS(st) == 0);
	st = run("exit 3", NULL);
	check("exit status 3", WIFEXITED(st) && WEXITSTATUS(st) == 3);
	st = run("exit oops", NULL);
	check("exit status of a string", WIFEXITED(st) && WEXITSTATUS(st) == 1);
	st = run("~ $cxx9a x && ~ $#cxx9b 2 && ~ $cxx9b(2) z", envp);
	check("execve's environment", WIFEXITED(st) && WEXITSTATUS(st) == 0);
	pid = fork();
	if(pid == 0){
		sleep(1);
		_exit(0);
	}
	check("waitpid WNOHANG", waitpid(pid, &st, WNOHANG) == 0);
	check("waitpid after", waitpid(pid, &st, 0) == pid && st == 0);
	check("waitpid with none", waitpid(-1, &st, 0) == -1);
	closeonexec();
}

/* a child's exec closes a pipe set close-on-exec, so its reader sees the end */
static void
closeonexec(void)
{
	int p[2], pid, st;
	char c;

	check("pipe", pipe(p) == 0);
	check("F_SETFD", fcntl(p[1], F_SETFD, FD_CLOEXEC) == 0 && fcntl(p[1], F_GETFD) == FD_CLOEXEC
		&& fcntl(p[0], F_GETFD) == 0);
	pid = fork();
	if(pid == 0){
		char *argv[] = {"rc", "-c", "sleep 2", NULL};
		close(p[0]);
		execv("/bin/rc", argv);
		_exit(127);
	}
	close(p[1]);
	check("close-on-exec", read(p[0], &c, 1) == 0 && waitpid(pid, &st, 0) == pid);
	close(p[0]);
	check("a closed fd forgets it", pipe(p) == 0 && fcntl(p[1], F_GETFD) == 0);
	close(p[0]);
	close(p[1]);
}

static void
counts(void)
{
	struct tms t;
	DIR *d;
	int n, m;

	check("times", times(&t) > 0 && sysconf(_SC_CLK_TCK) == 1000);
	d = opendir("/");
	n = 0;
	while(readdir(d) != NULL)
		n++;
	rewinddir(d);
	m = 0;
	while(readdir(d) != NULL)
		m++;
	closedir(d);
	check("rewinddir", n > 0 && n == m);
	check("setlocale", setlocale(LC_MESSAGES, NULL) != NULL && setlocale(LC_ALL, "C.UTF-8") != NULL);
}

/* a write to a pipe nobody reads, with SIGPIPE ignored, before and after net.c */
static void
epipe(void)
{
	struct pollfd f;
	int p[2];

	signal(SIGPIPE, SIG_IGN);
	pipe(p);
	close(p[0]);
	errno = 0;
	check("EPIPE", write(p[1], "x", 1) == -1 && errno == EPIPE);
	f.fd = p[1];
	f.events = POLLOUT;
	poll(&f, 1, 0);
	errno = 0;
	check("EPIPE after poll", write(p[1], "x", 1) == -1 && errno == EPIPE);
	close(p[1]);
}

/* struct tm's zone, and strftime's %z and %Z */
static void
zone(void)
{
	time_t t;
	struct tm tm;
	char b[64];

	t = 0;
	gmtime_r(&t, &tm);
	check("gmtime's zone", tm.tm_gmtoff == 0 && tm.tm_zone != NULL);
	t = time(NULL);
	localtime_r(&t, &tm);
	strftime(b, sizeof b, "%z %Z", &tm);
	check("strftime's zone", strlen(b) >= 6 && (b[0] == '+' || b[0] == '-')
		&& strcmp(b+6, tm.tm_zone) == 0);
}

static int cleaned;

static void
cleanup(void *arg)
{
	cleaned = cleaned*10 + (int)(long)arg;
}

/* pthread_exit runs the handlers pushed, last first */
static void*
early(void *arg)
{
	pthread_cleanup_push(cleanup, (void*)1);
	pthread_cleanup_push(cleanup, (void*)2);
	pthread_cleanup_pop(0);
	pthread_cleanup_push(cleanup, (void*)3);
	pthread_exit(arg);
	pthread_cleanup_pop(0);
	pthread_cleanup_pop(0);
	return NULL;
}

static void
threads(void)
{
	pthread_t t;
	void *r;

	check("pthread_exit", pthread_create(&t, NULL, early, (void*)42) == 0
		&& pthread_join(t, &r) == 0 && r == (void*)42);
	check("pthread_cleanup_push", cleaned == 31);
}

int
main(void)
{
	environment();
	processes();
	counts();
	epipe();
	zone();
	threads();
	printf("proc: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
