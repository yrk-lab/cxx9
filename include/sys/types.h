/*
 * POSIX sys/types.h, for the POSIX headers here (rt/posix.c).
 * long is 32 bits on every Plan 9 target: sizes, offsets, inode
 * numbers and times are 64, ssize_t is as wide as a pointer.
 */
#ifndef __CXX_SYS_TYPES_H
#define __CXX_SYS_TYPES_H
#include <stddef.h>

typedef ptrdiff_t	ssize_t;
typedef long long	off_t;
typedef long long	time_t;
typedef long	suseconds_t;
typedef unsigned int	mode_t;
typedef unsigned int	uid_t;
typedef unsigned int	gid_t;
typedef unsigned int	nlink_t;
typedef unsigned long long	ino_t;
typedef unsigned long long	dev_t;
typedef long	blksize_t;
typedef long long	blkcnt_t;
typedef unsigned long long	fsblkcnt_t;
typedef unsigned long long	fsfilcnt_t;
typedef int	pid_t;
typedef unsigned int	uint;	/* as BSD has it, and u.h */

#endif
