#ifndef __EDG9_SETJMP_H
#define __EDG9_SETJMP_H
/* jmp_buf (two words, sp and pc) comes from u.h, included first */

extern "C" {
int	setjmp(jmp_buf);
void	longjmp(jmp_buf, int);
}

#endif
