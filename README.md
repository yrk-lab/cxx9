# cxx9

The C library under C++ on Plan 9: what ISO C, POSIX threads and the
rest of POSIX that C++ programs and libc++ call have and Plan 9's libc
has not, over that libc, not APE.  Programs in C can use it too (In C,
below).  Three ways to compile C++ for Plan 9 use one copy of it:

- EDG's front end, which translates C++ to C (edg9);
- clang, whose objects link with 6c's (the llvm-project fork, branch
  plan9, plan9/interop.md);
- clang and llvm-cbe, by way of C (cbe/README.md), as OpenTTD is
  built (ottd-p9).

libc++ itself is not here.  It is in two branches of the llvm-project
fork: plan9 has version 23, for clang and llvm-cbe, and
plan9-libcxx17 version 17, for EDG.  This library knows of neither.

## Layout

    include/      the C headers, for every front end
    rt/           the library, in Plan 9 C; rt/cxx.h is what it and
                  a front end's part know of each other
    edg/          EDG's part: headers (edg/include), entry points,
                  atomics and compiler builtins, a thread's
                  exception state
    clang/        clang's part: headers (clang/include), the entry
                  point, throwing, atexit, and the scripts c++l and
                  clang++
    cbe/          llvm-cbe's part: headers (cbe/include), throwing,
                  and the scripts ll2c and c++l
    c/            what a program in C needs beside EDG's part:
                  headers (c/include) and the library's mkfile
    files.mk      the lists of sources, for the mkfiles of who
                  builds them
    test/         tests of what C++'s own tests don't reach

A front end's include directory is searched before include, and both
before the system's.  They hold the headers the two compilers need
different: 6c takes no asm names, so EDG's map a name that libc has
with other behaviour by a macro, and clang's by an asm name.

## Building

Each user builds the library itself, from files.mk's lists: edg9's
plan9/mkfile, and plan9/cxx/mkfile (on Plan 9) or
plan9/build-kencc-cxx.sh (elsewhere) in the llvm-project fork.  Each
names the revision of this repository it was tested with, edg9 in
conf/cxx9rev and the fork in plan9/cxx/cxx9rev.  A change here that
breaks one of them changes both.

rt/*.c and edg/*.c compile with 5c, 6c, 7c and 8c, on 9front and on
the 4th edition (9legacy): SYS picks rt/tm9front.c or rt/tm9legacy.c, and
edg/cas9front.c or edg/cas9legacy.c.
7c's has been compiled, not run; clang's for arm64 has.
edg/atomic.c needs cc's -p.

## In C

A program in ISO C and POSIX, compiled with 5c, 6c, 7c or 8c, takes
the library that mk makes in c/, with EDG's headers and entry points,
as EDG's C++ is C by the time the compiler sees it:

    CFLAGS=$CFLAGS -p '-Dmain=__cxxmain' -I$CXX9/c/include\
    	-I$CXX9/edg/include -I$CXX9/include
    ... $CXX9/c/main.$O $CXX9/c/libcxx9.a$O

or threadmain.$O for main.$O if it is a program of libthread's, as one
that uses sdl9's SDL is.  Warzone 2100 (warzone9) is built this way.

c/include has stdbool.h, which C++ has no use for, a stddef.h, and
__cxx_cc.h, which gives what the C++ compilers define by themselves
and the C compilers do not.  Two things stay as those compilers have
them: bool is an enum, so a value other than 0 or 1 stays what it is,
and sizeof has 32 bits where size_t has 64, so printf's %zu needs
(size_t)sizeof x.

A file that includes u.h and libc.h should do so in place of these
headers, not beside them: their macros rename what libc.h declares.

## A system library, later

It is to be installed with the system one day, headers and libraries,
so that a C++ program needs only a mkfile.  Until then a change here
keeps that possible:

- One build serves every program: no #ifdef and no build option for
  one of them.  What a program chooses, it sets when it runs, in a
  variable (__cxx_netbatch) or by a call.
- Nothing here knows where the tree is.  A program's mkfile names it
  once, in a variable, and takes include and a front end's include
  below it.
- No name outside the standards' without __cxx_.

What it waits for: 6c, 6l and ar that know #pragma dupok in the
system itself (cbe/dupok has the changes), and types in the headers
that stay as they are, as programs will no longer be built with the
library.

## Names

What the library defines beside the standard's names begins with
__cxx_.  EDG's generated C uses three of them, __cxx_tls, __cxx_inf
and __cxx_nan, so a cpfe goes with a revision of this: one built
before cxx9 puts out __edg9_tls and does not link with it.

## Threads

A thread is a process that shares memory (rfork).  Its stack comes
from malloc, 4 MB unless pthread_attr_setstacksize says otherwise, as
a process's own is private to it and C++ hands objects on its stack to
other threads; main runs on one of 16 MB for the same reason.  The
memory of a stack is used only as it is touched.  There is no guard
below it.

pthread_getattr_np gives a thread's stack and size, and
pthread_gettid_np its process, which /proc/n/ctl can stop.
Semaphores (semaphore.h) are the kernel's.

A program of libthread's works too: its entry is threadmain, and
std::thread's processes come from proccreate.  _cxxlt (rt/cxx.h) is
what then differs.

## Sockets

rt/net.c has BSD sockets over /net: TCP, connect with or without
waiting, UDP, select, poll, and names through /net/cs.  A process for
each connection and each UDP socket reads into a buffer, and select and
poll sleep until one of them has something.  Sockets are asked for as
AF_INET; a listening one takes IPv6 calls too.  bind's address and port are the ones that
listen announces and connect calls from.  A send on a socket that must
not block takes what the kernel's queue has room for, which it learns
from the conversation's status file, and select tells when there is
some; a wait for that alone looks every 5 ms.  What is sent between two
waits goes in one write if the program sets __cxx_netbatch.

select and poll take other fds too: a pipe, standard input, a terminal.
Plan 9 can't tell whether a read would wait, so the first wait for such
an fd starts a process that reads it, one read ahead, and read (rt/rdwr.c,
in place of libc's) takes what that has; O_NONBLOCK works the same way.
What was read ahead is lost to a program started afterwards, and to
pread.  A file with a length is always ready, and so is every write.  A
program with its own way to read standard input sets __cxx_stdinready
(rt/net.c), which is asked every 5 ms.  read and write on a socket are
recv and send.

An fd that was waited for is closed with closesocket, or its reader
keeps the pipe open.  close is that in C++ with clang and, in C, after
sys/socket.h, sys/select.h or poll.h; EDG's C++ has to call it by name.

In C, bind, listen, accept, send, recv and close are macros
(sys/socket.h says why).  C++ has overloads of the first five, and
unistd.h's close is closesocket.

socketpair(AF_UNIX) makes a pipe, whose writes keep their bounds, into
two sockets: each sendmsg is one message, at most 32 KB with its fds.
The fds a message passes (SCM_RIGHTS) are posted in /srv by the sender
and removed by the receiver; shared memory's go as their block.

Shared memory (shm_open, then ftruncate and mmap) is one global
segment (#g) that a program makes on its first shm_open and the
programs it starts attach at the same address, by the name in
$cxx9shm (rt/shm.c).  Its blocks are counted by the fds, mappings and
messages that hold them, and the last one frees a block.  A name is
never shared: each shm_open makes a new block.

A C program with another C library can use the sockets without the
rest: it compiles rt/net.c, rt/rdwr.c and rt/shm.c, puts include after its own
headers, and defines __errno and __cxx_netproc, which rt/netproc.c
does here.

## Tests

On Plan 9:

    cd test
    mk test                 # with 6c, as EDG's C is compiled
    mk 'SYS=9legacy' test   # on the 4th edition
    mk 'cxx=clang' test     # with clang and its installed runtime

test/cxx has C++ tests for llvm-cbe's way: test/cxx.sh, on Linux,
translates them and writes what each must print, and test/cxx.mk builds
and compares them on Plan 9.  The other front ends have their own:
edg9's test and libcxx/test, and plan9/test/kencc/cxx.rc in the
llvm-project fork.

## Not there

- Readers in a forked child: until it starts another program, it can't
  receive from what its parent waited for.
- Locales other than "C".
- Process-wide getrusage: a thread is a process, and it gives the
  calling one's.
- On the 4th edition's amd64, usize is 32 bits, so size_t is, and
  edg9's w1_wide test stops with a fault there.
