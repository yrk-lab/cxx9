/*
 * What a Unix program asks of its process: environ, setenv and
 * unsetenv, fork with execv and execve, waitpid's statuses, times,
 * rewinddir, setlocale and pthread_exit.  Prints a line for each and
 * FAIL for what is wrong.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <locale.h>
#include <pthread.h>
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
	check("setenv", setenv("cxx9test", "one", 1) == 0 && (s = getenv("cxx9test")) != NULL
		&& strcmp(s, "one") == 0);
	check("setenv keeps", setenv("cxx9test", "two", 0) == 0 && strcmp(getenv("cxx9test"), "one") == 0);
	check("unsetenv", unsetenv("cxx9test") == 0 && getenv("cxx9test") == NULL);
	check("setenv's bad name", setenv("a=b", "c", 1) == -1);
}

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

static void*
early(void *arg)
{
	pthread_exit(arg);
	return NULL;
}

static void
threads(void)
{
	pthread_t t;
	void *r;

	check("pthread_exit", pthread_create(&t, NULL, early, (void*)42) == 0
		&& pthread_join(t, &r) == 0 && r == (void*)42);
}

int
main(void)
{
	environment();
	processes();
	counts();
	threads();
	printf("proc: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
