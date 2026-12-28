/*
 * Shared memory and threads: a thread that started before the memory
 * was made reads and writes it.  Prints a line for each and FAIL for
 * what is wrong.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <pthread.h>
#include <unistd.h>

enum
{
	Size	= 4096,
};

int	failed;
char	*volatile mem;
int	done;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

static void*
early(void *arg)
{
	(void)arg;
	while(mem == NULL)
		usleep(1000);
	done = strcmp(mem, "main") == 0;
	strcpy(mem, "thread");
	return NULL;
}

int
main(void)
{
	pthread_t t;
	char *p;
	int fd;

	check("thread", pthread_create(&t, NULL, early, NULL) == 0);
	usleep(10000);
	fd = shm_open("/shmthread", O_RDWR|O_CREAT, 0600);
	check("shm_open", fd >= 0);
	check("ftruncate", ftruncate(fd, Size) == 0);
	p = mmap(0, Size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
	check("mmap", p != MAP_FAILED);
	strcpy(p, "main");
	mem = p;
	pthread_join(t, NULL);
	check("thread read it", done);
	check("thread wrote it", strcmp(p, "thread") == 0);
	return failed;
}
