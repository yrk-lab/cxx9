# cxx=clang: clang and its installed runtime, which is built from here
# (llvm-project's plan9/build-kencc-cxx.sh)
CLIB=-isystem /sys/include/clang/kencc-c++/c
PROGS=${TESTS:%=$O.%}

%.$O: %.c
	clang '--target=x86_64-unknown-plan9-kencc' -O2 $CLIB -c -o $target $stem.c

$O.%: %.$O
	c++l -o $target $prereq
