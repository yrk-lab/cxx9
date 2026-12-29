/*
 * POSIX sys/mman.h (rt/mman.c): mappings are copies in the heap.
 * Anonymous memory is zeroed, a file is read in; a shared writable
 * mapping of a file fails.  Protections and advice are ignored, and
 * munmap frees only a whole mapping.  Shared memory (shm_open) is
 * shared with the programs started from this one (rt/shm.c).
 */
#ifndef __CXX_SYS_MMAN_H
#define __CXX_SYS_MMAN_H
#include <sys/types.h>

#define PROT_NONE	0
#define PROT_READ	1
#define PROT_WRITE	2
#define PROT_EXEC	4
#define MAP_FILE	0
#define MAP_SHARED	0x01
#define MAP_PRIVATE	0x02
#define MAP_FIXED	0x10
#define MAP_ANONYMOUS	0x20
#define MAP_ANON	MAP_ANONYMOUS
#define MAP_NORESERVE	0x4000
#define MAP_FAILED	((void*)-1)
#define MADV_NORMAL	0
#define MADV_RANDOM	1
#define MADV_SEQUENTIAL	2
#define MADV_WILLNEED	3
#define MADV_DONTNEED	4
#define MADV_FREE	8
#define MS_ASYNC	1
#define MS_INVALIDATE	2
#define MS_SYNC	4

#ifdef __cplusplus
extern "C" {
#endif
void*	mmap(void*, size_t, int, int, int, off_t);
int	munmap(void*, size_t);
int	mprotect(void*, size_t, int);
int	madvise(void*, size_t, int);
int	msync(void*, size_t, int);
int	mlock(const void*, size_t);
int	munlock(const void*, size_t);
/* a new block of shared memory whatever the name (rt/shm.c) */
int	shm_open(const char*, int, mode_t);
int	shm_unlink(const char*);
#ifdef __cplusplus
}
#endif

#endif
