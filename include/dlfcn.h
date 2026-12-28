/* POSIX dlfcn.h: no shared libraries, dlopen fails (rt/unix.c) */
#ifndef __CXX_DLFCN_H
#define __CXX_DLFCN_H

#define RTLD_LOCAL	0
#define RTLD_LAZY	1
#define RTLD_NOW	2
#define RTLD_GLOBAL	0x100

#ifdef __cplusplus
extern "C" {
#endif
void	*dlopen(const char*, int);
void	*dlsym(void*, const char*);
int	dlclose(void*);
char	*dlerror(void);
#ifdef __cplusplus
}
#endif

#endif
