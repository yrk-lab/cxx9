/*
 * Throwing and catching (eh.h).  The exceptions themselves are
 * libc++abi's: this is what it calls to unwind the stack, and what a
 * function calls that an exception has come back to.
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"
#include "eh.h"

enum
{
	/* libunwind's unwind.h */
	Foreigncaught	= 1,
	Endofstack	= 5,
};

typedef struct Exception Exception;
struct Exception
{
	uvlong	class;
	void	(*cleanup)(int, Exception*);
};

extern int	__cxx_catches(void*, Exception*);	/* catch.cpp */
extern void	__cxx_uncaught(Exception*);

/* each thread's state (cxx.h) */
ulong	__cxx_statesize = (sizeof(Eh) + 7) & ~7;
uvlong	__cxx_mainstate[(sizeof(Eh) + 7)/8 + 1];

Eh*
__cxx_eh(void)
{
	return __cxx_state();
}

uvlong*
__cxx_threw(void)
{
	return &__cxx_eh()->threw;
}

void*
__cxa_get_globals(void)
{
	return &__cxx_eh()->caught;
}

void*
__cxa_get_globals_fast(void)
{
	return &__cxx_eh()->caught;
}

/* returns only if nothing is left to go back to */
int
_Unwind_SjLj_RaiseException(Exception *x)
{
	Eh *e;

	e = __cxx_eh();
	if(e->top == nil)
		return Endofstack;
	e->thrown = x;
	longjmp(e->top->jb, 1);
	return Endofstack;	/* for 9legacy's 6c */
}

int
_Unwind_SjLj_Resume_or_Rethrow(Exception *x)
{
	return _Unwind_SjLj_RaiseException(x);
}

void
_Unwind_DeleteException(Exception *x)
{
	if(x->cleanup != nil)
		x->cleanup(Foreigncaught, x);
}

/* go on after a function has destroyed its objects */
void
__resumeException(Exception *x)
{
	_Unwind_SjLj_RaiseException(x);
	__cxx_uncaught(x);
}

/* what tells a type from the others in a program, whose data is below 4 GB */
int
llvm_eh_typeid_for(void *type)
{
	return (int)(uintptr)type;
}

int
getTempRet0(void)
{
	return __cxx_eh()->selector;
}

void
setTempRet0(int v)
{
	__cxx_eh()->selector = v;
}

/*
 * An exception has come back to a function that catches n types (nil:
 * any): the selector is the first that fits, 0 if none does and the
 * function has only objects to destroy.
 */
void*
__cxx_match(void **types, int n)
{
	Eh *e;
	int i;

	e = __cxx_eh();
	e->selector = 0;
	for(i = 0; i < n; i++)
		if(__cxx_catches(types[i], e->thrown)){
			e->selector = llvm_eh_typeid_for(types[i]);
			break;
		}
	return e->thrown;
}

/* named by the C, never called */
int
__gxx_personality_sj0(void)
{
	abort();
	return 0;
}
