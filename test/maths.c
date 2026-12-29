/* Sun's functions at 0, infinity, NaN and the ends of their range */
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

/* the same number, 0 and -0 not being so */
static int
same(double x, double y)
{
	return x == y && signbit(x) == signbit(y);
}

int
main(void)
{
	double zero, mzero, inf, nan, pi;

	zero = 0;
	mzero = copysign(zero, -1);
	inf = 1/zero;
	nan = inf-inf;
	pi = 3.14159265358979323846;
	check("fabs", same(fabs(mzero), zero));
	check("floor", same(floor(mzero), mzero) && floor(-.5) == -1 && floor(2.5) == 2
		&& floor(-1e300) == -1e300 && isnan(floor(nan)));
	check("ceil", same(ceil(mzero), mzero) && same(ceil(-.5), mzero) && ceil(2.5) == 3
		&& ceil(-inf) == -inf);
	check("round", same(round(-.4), mzero) && round(-2.5) == -3 && round(2.5) == 3);
	check("fmod", isnan(fmod(5, zero)) && isnan(fmod(inf, 2)) && isnan(fmod(nan, 1))
		&& fmod(5, inf) == 5 && same(fmod(-4, 2), mzero));
	check("hypot", hypot(3, 4) == 5 && isnan(hypot(1, nan)) && hypot(nan, -inf) == inf
		&& hypot(3e300, 4e300) == 5e300);
	check("cos", cos(zero) == 1 && isnan(cos(inf)));
	check("sin", same(sin(mzero), mzero) && sin(1e22) == -0.8522008497671888
		&& isnan(sin(inf)));
	check("tan", same(tan(mzero), mzero) && isnan(tan(-inf)));
	check("acos", acos(1) == 0 && acos(-1) == pi && isnan(acos(2)));
	check("asin", asin(1) == pi/2 && isnan(asin(2)));
	check("atan", atan(inf) == pi/2 && same(atan(mzero), mzero));
	check("atan2", same(atan2(zero, zero), zero) && atan2(zero, mzero) == pi
		&& same(atan2(-1, inf), mzero) && atan2(mzero, -1) == -pi);
	check("exp", exp(zero) == 1 && exp(710) == inf && exp(-inf) == 0);
	check("cosh", cosh(710) < inf && cosh(711) == inf);
	check("sinh", same(sinh(mzero), mzero) && sinh(-711) == -inf);
	check("tanh", same(tanh(mzero), mzero) && tanh(-inf) == -1);
	check("cbrt", cbrt(-27) == -3 && same(cbrt(mzero), mzero));
	check("pow", pow(nan, 0) == 1 && pow(zero, -5.5) == inf && isnan(pow(-1, .5))
		&& same(pow(mzero, 3), mzero) && same(pow(mzero, .5), zero)
		&& pow(10, 22) == 1e22);
	printf("maths: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
