/*
 * What the C layer (rt/) and a front end's part (clang/, edg/) know of
 * each other.
 *
 * Each thread has a state: __cxx_statesize bytes for the front end, whose
 * exceptions need something of each thread's, and after them a pointer to
 * the rest, which is thread.c's Thread.  *__cxx_tls is the running
 * thread's.  The front end has the main thread's, all zero, and the size,
 * a multiple of 8.
 */
extern uvlong	__cxx_mainstate[];	/* __cxx_statesize/8 + 1 */
extern ulong	__cxx_statesize;

extern void	**__cxx_tls;		/* proc.c: a slot private to each process */
extern void*	__cxx_state(void);	/* thread.c: this thread's state */
extern void	__cxx_runmain(void (*)(void*), void*);
extern int	__cxx_semdown(long*, vlong);
extern void	__cxx_noteinit(void);	/* signal.c: from __cxx_procmain */
extern int	(*__cxx_faulted)(char*);	/* signal.c: 1 if a fault's note is mended */

/*
 * What a program can do its own way; nil if it doesn't.  They have no
 * value in the library, so a program can define them with one.  net.c
 * has two more, __cxx_netbatch and __cxx_stdinready.
 */
extern long	(*__cxx_stdinread)(void*, long);	/* stdio.c: instead of a read of fd 0 */
extern void	(*__cxx_stdoutcopy)(char*, long);	/* stdio.c: sees what fd 1 is written */
extern void	(*__cxx_presleep)(void);		/* time.c: before nanosleep sleeps */

/*
 * What a program of libthread's does its own way.  In such a program
 * _cxxlt is the front end's table; in others it is nil.
 *
 * start and proc.c's __cxx_procstart run fn(arg) as a new process, with
 * state as its thread's and a stack of the given size, which they note at
 * stk; they return less than 0 if they can't.
 */
typedef struct Libthread Libthread;
struct Libthread
{
	void	(*runmain)(void*, void (*)(void*), void*);
	void	*(*state)(void);	/* this thread's, nil if it isn't thread.c's */
	int	(*start)(void*, void (*)(void*), void*, ulong, void**);
	void	*(*stack)(ulong*);	/* the running thread's, and its size */
	void	(*killkin)(void);	/* the other processes */
	void	(*exitall)(char*);
};

extern Libthread	*_cxxlt;

extern int	__cxx_procstart(void*, void (*)(void*), void*, ulong, void**);
extern void	__cxx_procmain(void*, void (*)(void*), void*, ulong, void**);
extern void	__cxx_killkin(void);
extern void	__cxx_awaitgone(int);
extern void	__cxx_threaddtors(void);
