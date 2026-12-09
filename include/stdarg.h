/*
 * ISO C stdarg.h.  va_list and va_start, va_arg and va_end are u.h's,
 * included first; va_end uses libc.h's USED, and va_copy is new.
 */
#ifndef __EDG9_STDARG_H
#define __EDG9_STDARG_H

#ifndef USED
#define USED(x)	if(x){}else{}
#endif
#define va_copy(dst, src)	((dst) = (src))

#endif
