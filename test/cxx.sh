#!/bin/bash
# cxx.sh dir: the C++ tests of cxx/, translated by ../cbe to C in dir
#
# On Linux.  Each prints what it finds, which must be what the same
# program prints there: dir/name.want.  cxx.mk builds and compares them
# on Plan 9.  $clang is where the llvm-project fork's clang is, $root the
# target's headers, $llvm as for ../cbe/ll2c.  The programs for here are by the
# system's clang++ and libc++ (libc++-dev).
here=$(cd "$(dirname "$0")" && pwd)
dir=${1?}
fail=0
mkdir -p "$dir" || exit
for f in "$here"/cxx/*.cpp
do
	n=$(basename "$f" .cpp)
	{
		clang++ -stdlib=libc++ -std=c++20 -w -o "$dir/$n.host" "$f" &&
		(cd "$dir" && "./$n.host" >"$n.want") &&
		"$clang/clang++" --target=x86_64-unknown-plan9-kencc --sysroot="$root" \
			-std=c++20 -O1 -g0 -w -U__SIZEOF_INT128__ \
			-D_LIBCPP_DISABLE_EXTERN_TEMPLATE -S -emit-llvm -o "$dir/$n.ll" "$f" &&
		"$here/../cbe/ll2c" "$dir/$n.ll" "$dir"
	} || {
		echo "$n: not translated"
		fail=1
	}
	rm -f "$dir/$n.host" "$dir/$n.ll"
done
exit $fail
