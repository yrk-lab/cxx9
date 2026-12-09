#ifndef __EDG9_SETJMP_H
#define __EDG9_SETJMP_H
#include <u.h>	/* jmp_buf: two words, sp and pc */

extern "C" {
int	setjmp(jmp_buf);
void	longjmp(jmp_buf, int);
}

#endif
