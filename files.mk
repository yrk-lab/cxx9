# The sources, for the mkfiles of who builds them (they run in rc).
# The C library, all of it plain Plan 9 C:
CXXRT=abort ctype exit langinfo locale math memalign misc net netproc\
	posix proc resource sem stdio stdlib string strto thread time wchar
# and tm9front or tm9legacy, by the system.
# A front end's part.  main and threadmain (EDG's) and callmain (clang's)
# are linked as objects, not from the library.
CXXEDG=atomic builtin libthread state
CXXCLANG=atexit libthread noinit unwind
# llvm-cbe's; it also takes edg/atomic, clang/atexit and clang/callmain,
# and catch.cpp, which is translated with libc++abi.
CXXCBE=eh
