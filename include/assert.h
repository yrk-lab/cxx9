/* ISO C assert.h: may be included more than once (NDEBUG) */
#undef assert
#ifdef NDEBUG
#define assert(e)	((void)0)
#else
extern "C" void	__assert_fail(const char*, const char*, int);
#define assert(e)	((e) ? (void)0 : __assert_fail(#e, __FILE__, __LINE__))
#endif
