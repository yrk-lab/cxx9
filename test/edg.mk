# cxx=edg: the test's C compiled by Plan 9's own compiler against EDG's
# headers, as the C cpfe makes is, and linked with the sources in
# files.mk.  stub.c stands for EDG's runtime, which edg9 builds.
CFLAGS=-FVw
GLUE=${CXXRT:%=rt.%.$O} rt.tm$SYS.$O edg.cas$SYS.$O edg.libthread.$O edg.state.$O
TESTS=$TESTS atomic
PROGS=${TESTS:%=$O.%} ${TESTS:%=lt.$O.%}

rt.%.$O: ../rt/%.c
	$CC $CFLAGS -o $target $prereq

edg.%.$O: ../edg/%.c
	$CC $CFLAGS -I../rt -o $target $prereq

edg.atomic.$O: ../edg/atomic.c
	$CC $CFLAGS -p -o $target $prereq

libcxx9.a$O: $GLUE edg.atomic.$O
	ar vu $target $prereq

%.$O: %.c
	$CC $CFLAGS -p '-Dmain=__cxxmain' -I../edg/include -I../include $stem.c

$O.%: edg.main.$O %.$O stub.$O libcxx9.a$O
	$LD $LDFLAGS -o $target $prereq

# the same program as one of libthread's
lt.$O.%: edg.threadmain.$O %.$O stub.$O libcxx9.a$O
	$LD $LDFLAGS -o $target $prereq
