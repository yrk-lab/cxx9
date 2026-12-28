# llvm-cbe

C++ for Plan 9 by way of C: clang makes LLVM IR of it, for the target
x86_64-unknown-plan9-kencc and so with Plan 9's sizes, and llvm-cbe
makes C of that, which Plan 9's compilers compile.  The first two run
elsewhere.

It needs

- clang and libc++ of the llvm-project fork, branch plan9, whose
  plan9/build-kencc-cxx.sh installs the headers;
- opt, of LLVM 23 with the WebAssembly target (LLVM's own release will
  do), and llvm-cbe built for that LLVM, from the llvm-cbe fork;
- 6c, 6l and ar with #pragma dupok: rc cbe/dupok/build.rc dir makes
  them from the system's source, on 9front and 9legacy.

A file:

    clang++ --target=x86_64-unknown-plan9-kencc --sysroot=$root \
        -std=c++20 -O1 -g0 -U__SIZEOF_INT128__ \
        -D_LIBCPP_DISABLE_EXTERN_TEMPLATE -S -emit-llvm hello.cpp
    llvm=$llvmbin cbe/ll2c hello.ll out

and then on Plan 9, with out here:

    6c -I$cxx9/cbe/include out/hello.c
    6c -I$cxx9/cbe/include out/hello.i.c
    CXXLIB=$lib $cxx9/cbe/c++l -o 6.hello hello.6 hello.i.6

6c has no __int128, which is why libc++ is told that clang has none.

$lib/libc++.a has libc++'s and libc++abi's sources translated the same
way, but for libc++abi's cxa_guard, cxa_thread_atexit,
cxa_exception_storage, cxa_personality and cxa_noexception, with

- compiler-rt's emutls.c, translated too, for thread_local;
- cbe/catch.cpp, translated with libc++abi's src and include to search;
- cbe/eh.c, and rt/ as for any front end;
- edg/atomic.c, with edg/cas9front.c or edg/cas9legacy.c, and
  clang/atexit.c.

clang/callmain.c is $lib/callmain.6, and on 9legacy
clang/main9legacy.s $lib/main9legacy.6: _main there calls main itself.

9legacy's 6c leaves out the odd bytes when it copies a structure whose
size is no multiple of a word's, and the C has such structures:
cbe/dupok's diff for 9legacy corrects that too.

## Not there

- alloca and arrays of variable size.
- Programs of libthread's.
- 386 and ARM.  With flags in place of a target of their own, libc++
  and tests translate and 8c and 5c compile them, but for std::barrier
  and 5c, which crashes on it; nothing has been run.
