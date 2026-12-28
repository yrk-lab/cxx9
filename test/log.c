/* log and its like at the ends of their range, and libc's elsewhere */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int	failed;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

/* -inf for zero and 0 for one, inf for infinity, NaN for less than zero */
static void
ends(char *what, double (*f)(double))
{
	double zero, inf;

	zero = 0;
	inf = 1/zero;
	check(what, f(zero) == -inf && f(-zero) == -inf && f(1) == 0 && f(inf) == inf
		&& isnan(f(-1)) && isnan(f(-inf)) && isnan(f(inf-inf)));
}

static double logf1(double x) { return logf(x); }
static double log10f1(double x) { return log10f(x); }
static double log2f1(double x) { return log2f(x); }

static int
near(double x, double y)
{
	return fabs(x-y) <= 4e-16*fabs(y);
}

int
main(void)
{
	double zero, small;

	zero = 0;
	small = 1e-300;
	small *= 1e-10;	/* subnormal; 6c gets a constant wrong */
	ends("log", log);
	ends("log10", log10);
	ends("log2", log2);
	ends("logf", logf1);
	ends("log10f", log10f1);
	ends("log2f", log2f1);
	check("log1p", log1p(-1) == -1/zero && isnan(log1p(-2)) && log1p(1/zero) == 1/zero);
	check("atanh", atanh(1) == 1/zero && atanh(-1) == -1/zero);
	check("values", near(log(2), 0.69314718055994530942) && near(log(10), 2.30258509299404568402)
		&& near(log(1e300), 690.77552789821370521) && near(log(1e-300), -690.77552789821370521)
		&& near(log(small), -713.8013788281542)
		&& near(log10(1e10), 10) && log2(1024) == 10);
	printf("log: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
