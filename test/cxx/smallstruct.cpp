// Structures whose size is no multiple of a word's, by value and
// copied: 9legacy's 6c left out the odd bytes.
#include <cstdio>

template <int N> struct Bytes {
	unsigned char b[N];
};

template <int N> static const Bytes<N> constant = [] {
	Bytes<N> v{};
	for (int i = 0; i < N; i++) v.b[i] = i + N;
	return v;
}();

template <int N> __attribute__((noinline)) int sum(int first, Bytes<N> v, int last)
{
	int s = first * last;
	for (unsigned char c : v.b) s = s * 31 + c;
	return s & 0xffff;
}

template <int N> __attribute__((noinline)) void copy(Bytes<N> *to, const Bytes<N> *from)
{
	*to = *from;
}

template <int N> void test()
{
	Bytes<N> v[2] = {};
	copy(&v[0], &constant<N>);
	printf("%d: %d %d %d\n", N, sum(N, constant<N>, 3), sum(N, v[0], 5), sum(1, v[1], 1));
}

int main()
{
	test<1>(); test<2>(); test<3>(); test<5>(); test<7>(); test<9>();
	test<15>(); test<31>(); test<33>(); test<35>(); test<61>();
}
