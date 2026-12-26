/*
 * Exceptions in C that llvm-cbe wrote, as LLVM lowers them for
 * Emscripten (opt -wasm-lower-em-ehsjlj): a call that may throw goes
 * through __invoke_<types>, which calls the function under a setjmp,
 * and then tests __THREW__.  To throw is to longjmp to the innermost of
 * these.  What the function destroys or catches is ordinary code in it.
 *
 * tr/mkinvoke.py writes the __invoke_ functions, which include this.
 */
typedef struct Frame Frame;
typedef struct Eh Eh;

struct Frame
{
	jmp_buf	jb;
	Frame	*prev;
};

/* each thread's */
struct Eh
{
	uvlong	threw;		/* __THREW__ */
	Frame	*top;		/* the innermost __invoke_ */
	void	*thrown;	/* the _Unwind_Exception on its way */
	/* libc++abi's __cxa_eh_globals */
	void	*caught;
	uint	nuncaught;
	int	selector;	/* the type that match found */
};

extern Eh	*__cxx_eh(void);
extern void	*__cxx_match(void**, int);
