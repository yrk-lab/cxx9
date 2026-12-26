/*
 * What llvm-cbe's C needs before anything else: __THREW__, which LLVM's
 * lowering of exceptions sets and tests, is each thread's own (eh.h).
 * Its declaration in the C, extern uint64_t __THREW__, then declares
 * __cxx_threw.
 */
#define	__THREW__	(*__cxx_threw())
extern unsigned long long	*__cxx_threw(void);
