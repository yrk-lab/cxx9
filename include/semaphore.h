/* POSIX semaphore.h (rt/sem.c): unnamed semaphores, between threads */
#ifndef __CXX_SEMAPHORE_H
#define __CXX_SEMAPHORE_H
#include <time.h>

#define SEM_VALUE_MAX	0x7fffffff

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
	long	__n;
} sem_t;

int	sem_init(sem_t*, int, unsigned int);
int	sem_destroy(sem_t*);
int	sem_wait(sem_t*);
int	sem_trywait(sem_t*);
int	sem_timedwait(sem_t*, const struct timespec*);
int	sem_post(sem_t*);
int	sem_getvalue(sem_t*, int*);
#ifdef __cplusplus
}
#endif

#endif
