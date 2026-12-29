#include "fdlibm.h"

/* libc's leaves the sign of -0 */
double
fabs(double x)
{
	uint high;

	GET_HIGH_WORD(high, x);
	SET_HIGH_WORD(x, high&0x7fffffff);
	return x;
}
