#ifndef __CXX_SETJMP_H
#define __CXX_SETJMP_H

#ifndef __cplusplus
#include <stddef.h>	/* C has what C++ compilers predefine there */
#endif
/* jmp_buf (two words, sp and pc) comes from u.h, included first */

#ifdef __cplusplus
extern "C" {
#endif
int	setjmp(jmp_buf);
void	longjmp(jmp_buf, int);
#ifdef __cplusplus
}
#endif

#endif
