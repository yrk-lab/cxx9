# The sources, for the mkfiles of who builds them (they run in rc).
# The C library, all of it plain Plan 9 C:
CXXRT=abort acos acosh asin asinh atan atan2 atanh cbrt ceil\
	cos cosh ctype env exit exp expm1 fabs flock floor fmod hypot\
	kcos krempio2 ksin ktan langinfo locale log log10 log1p math\
	memalign misc mman net netproc posix pow proc rdwr rempio2\
	resource scalbn sem shm signal sin sinh stdio stdlib string\
	strto tan tanh thread time unix wait wchar
# and tm9front or tm9legacy, by the system.
# A front end's part.  main and threadmain (EDG's) and callmain (clang's)
# are linked as objects, not from the library.
# EDG takes edg/cas9front or edg/cas9legacy too, by the system.
CXXEDG=atomic builtin libthread state
CXXCLANG=atexit libthread noinit unwind
# and on arm64
CXXCLANGarm64=notearm64
# llvm-cbe's; it also takes edg/atomic, edg/cas9front or cas9legacy,
# clang/atexit and clang/callmain, on 9legacy clang/main9legacy.s,
# and catch.cpp, which is translated with libc++abi.
CXXCBE=eh
