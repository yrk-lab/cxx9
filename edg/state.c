/*
 * EDG's part of a thread's state (rt/cxx.h): the exception handling
 * runtime's variables and the memory of the thread's first exception,
 * which the generated C reaches at *__cxx_tls (edg/patch:
 * kencc_thread_var).
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"

enum
{
	Size	= 8*64 + 8192,		/* edg/patch: kencc_thread_vars */
};

ulong	__cxx_statesize = Size;
uvlong	__cxx_mainstate[Size/8 + 1];

/*
 * Infinity and NaN for cpfe's generated code, which declares them double
 * (edg/patch/zz-ottd-inf.diff): Plan 9's compilers make neither as
 * constants (6c traps folding an overflow).  DUPOK: both this runtime and
 * a program's may define them.
 */
#pragma dupok __cxx_inf
#pragma dupok __cxx_nan
uvlong	__cxx_inf = 0x7ff0000000000000ULL;
uvlong	__cxx_nan = 0x7ff8000000000000ULL;

/*
 * libc++ 17's thread.cpp makes ready, as a thread exits, the futures
 * whose promise was set at that thread's exit (__assoc_sub_state::
 * __make_ready, in future.cpp).  <future> needs exception_ptr, which
 * EDG's runtime has not, so future.cpp is not built and no such
 * promise can exist: this is never called.
 */
void
_ZNSt3__117__assoc_sub_state12__make_readyEv(void*)
{
	abort();
}
