/*
 * ISO C stdio.h over the native libc.  A FILE is a file descriptor
 * with a buffer (rt/stdio.c); the formats are ISO C's, not print(2)'s.
 * remove and rename are rt/posix.c's, which set errno.
 */
#ifndef __CXX_STDIO_H
#define __CXX_STDIO_H
#include <stddef.h>

#define EOF	(-1)
#define BUFSIZ	8192
#define FILENAME_MAX	1024
#define FOPEN_MAX	90
#define L_tmpnam	64
#define TMP_MAX	238328
#define SEEK_SET	0
#define SEEK_CUR	1
#define SEEK_END	2
#define _IOFBF	0
#define _IOLBF	1
#define _IONBF	2

#ifdef __cplusplus
extern "C" {
#endif
typedef struct FILE FILE;
typedef vlong fpos_t;
extern FILE	*stdin;
extern FILE	*stdout;
extern FILE	*stderr;

int	__cxx_remove(const char*);	/* rt/posix.c */
int	__cxx_rename(const char*, const char*);
FILE*	tmpfile(void);
char*	tmpnam(char*);
int	fclose(FILE*);
int	fflush(FILE*);
FILE*	fopen(const char*, const char*);
FILE*	freopen(const char*, const char*, FILE*);
FILE*	fdopen(int, const char*);	/* POSIX */
int	fileno(FILE*);
void	setbuf(FILE*, char*);
int	setvbuf(FILE*, char*, int, size_t);
int	fprintf(FILE*, const char*, ...);
int	fscanf(FILE*, const char*, ...);
int	printf(const char*, ...);
int	scanf(const char*, ...);
int	snprintf(char*, size_t, const char*, ...);
int	sprintf(char*, const char*, ...);
int	sscanf(const char*, const char*, ...);
int	vfprintf(FILE*, const char*, va_list);
int	vfscanf(FILE*, const char*, va_list);
int	vprintf(const char*, va_list);
int	vscanf(const char*, va_list);
int	vsnprintf(char*, size_t, const char*, va_list);
int	asprintf(char**, const char*, ...);	/* GNU, BSD */
int	vasprintf(char**, const char*, va_list);
int	vsprintf(char*, const char*, va_list);
int	vsscanf(const char*, const char*, va_list);
int	fgetc(FILE*);
char*	fgets(char*, int, FILE*);
int	fputc(int, FILE*);
int	fputs(const char*, FILE*);
int	getc(FILE*);
int	getchar(void);
int	putc(int, FILE*);
int	putchar(int);
int	puts(const char*);
int	ungetc(int, FILE*);
size_t	fread(void*, size_t, size_t, FILE*);
size_t	fwrite(const void*, size_t, size_t, FILE*);
int	fgetpos(FILE*, fpos_t*);
int	fseek(FILE*, long, int);
int	fsetpos(FILE*, const fpos_t*);
long	ftell(FILE*);
int	fseeko(FILE*, long long, int);
long long	ftello(FILE*);
void	rewind(FILE*);
void	clearerr(FILE*);
int	feof(FILE*);
int	ferror(FILE*);
void	perror(const char*);
#ifdef __cplusplus
}
#endif

/*
 * remove and rename set errno, which <filesystem> reads.  Functions,
 * not macros: a macro would rename list's remove member as well.
 */
#ifdef __cplusplus
inline int
remove(const char *name)
{
	return __cxx_remove(name);
}

inline int
rename(const char *old, const char *name)
{
	return __cxx_rename(old, name);
}
#else
#define remove	__cxx_remove
#define rename	__cxx_rename
#endif

#endif
