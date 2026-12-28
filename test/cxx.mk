# The C++ tests that cxx.sh translated, in this directory:
#	mk -f $cxx9/test/cxx.mk 'X='$cxx9 'CXXLIB='$lib
# with callmain.$O and libc++.a in $CXXLIB (../cbe/README.md), and 6c, 6l
# and ar that know #pragma dupok.

</$objtype/mkfile

TESTS=bitmap64 bits charconv classes clike double ehbasic ehclasses\
	ehpatterns ehstd ehunwind filesystem fptoi hash pmf smallstruct stl tostring\
	vecint vecstruct vectrace

test:V: ${TESTS:%=%.test}

%.$O: %.c
	$CC -I$X/cbe/include -o $target $prereq

$O.%: %.$O %.i.$O
	rc $X/cbe/c++l -o $target $prereq

%.test:VQ: $O.%
	if(./$O.$stem >$stem.out && cmp $stem.out $stem.want) echo $stem: ok
	if not echo $stem: FAIL
