/*
 * POSIX sys/statvfs.h.  Plan 9 has no general way to ask a file
 * server its size: statvfs fails with ENOSYS (rt/posix.c).
 */
#ifndef __EDG9_SYS_STATVFS_H
#define __EDG9_SYS_STATVFS_H
#include <sys/types.h>

#define ST_RDONLY	1
#define ST_NOSUID	2

extern "C" {
struct statvfs {
	unsigned long	f_bsize;
	unsigned long	f_frsize;
	fsblkcnt_t	f_blocks;
	fsblkcnt_t	f_bfree;
	fsblkcnt_t	f_bavail;
	fsfilcnt_t	f_files;
	fsfilcnt_t	f_ffree;
	fsfilcnt_t	f_favail;
	unsigned long	f_fsid;
	unsigned long	f_flag;
	unsigned long	f_namemax;
};
int	statvfs(const char*, struct statvfs*);
}

#endif
