/*
 * A program in C (../c): the headers together, and what they give that
 * only a C++ compiler defines by itself.
 */
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#if INT_MAX != 2147483647 || LONG_MAX != 2147483647L || CHAR_BIT != 8
#error limits.h
#endif

struct S
{
	char	c;
	int	i;
};

static jmp_buf	jb;
static int	bad;

static void
check(bool ok, char *what)
{
	if(!ok){
		printf("c: %s\n", what);
		bad++;
	}
}

int
main(int argc, char **argv)
{
	double zero;
	uint64_t u;
	int64_t i;
	size_t z;
	char buf[64], *s;
	int fd;

	check(argc == 1 && argv[1] == NULL, "main's arguments");

	zero = argc - 1;
	check(isnan(zero/zero) && !isnan(1.0), "isnan");
	check(isinf(-1/zero) && HUGE_VAL == 1/zero && isnan(NAN), "isinf");
	check(isfinite(DBL_MAX) && DBL_MAX > 1e308 && FLT_EPSILON < 1e-6, "float.h");
	check(fabs(sin(M_PI)) < 1e-15, "M_PI");

	z = ~(size_t)0;
	check(z > 0 && z == SIZE_MAX && sizeof(z) == sizeof(usize), "size_t");
	check(PTRDIFF_MAX > 0 && offsetof(struct S, i) == 4, "stddef.h");
	u = UINT64_MAX;
	i = INT64_MIN;
	snprintf(buf, sizeof buf, "%llu %lld %zu %td", u, i, (size_t)64, (ptrdiff_t)-1);
	check(strcmp(buf, "18446744073709551615 -9223372036854775808 64 -1") == 0, buf);

	check(asprintf(&s, "%s%d", "x", 7) == 2 && strcmp(s, "x7") == 0, "asprintf");
	free(s);
	check(strcasecmp("ABc", "aBC") == 0 && strncasecmp("abX", "ABy", 2) == 0
		&& strcasecmp("a", "b") < 0, "strcasecmp");

	fd = open("/dev/null", O_RDWR);
	check(fd >= 0 && close(fd) == 0, "open without a mode");
	check(open("/no/such/file", O_RDONLY) < 0 && errno == ENOENT, "errno");

	if(setjmp(jb) == 0){
		longjmp(jb, 1);
		check(false, "longjmp");
	}
	assert(true);
	printf("c: %s\n", bad ? "FAIL" : "PASS");
	return bad != 0;
}
