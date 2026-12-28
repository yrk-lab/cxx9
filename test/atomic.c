/*
 * The __atomic functions (edg/atomic.c): threads that add to, and set
 * bits of, words and bytes side by side lose nothing.
 */
#include <u.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

enum
{
	Nthread	= 4,
	Nadd	= 50000,
};

extern unsigned char	__atomic_fetch_add_1(void*, unsigned char, int);
extern unsigned short	__atomic_add_fetch_2(void*, unsigned short, int);
extern unsigned int	__atomic_fetch_add_4(void*, unsigned int, int);
extern unsigned long long	__atomic_fetch_sub_8(void*, unsigned long long, int);
extern unsigned char	__atomic_fetch_or_1(void*, unsigned char, int);
extern unsigned short	__atomic_exchange_2(void*, unsigned short, int);
extern int	__atomic_compare_exchange_1(void*, void*, unsigned char, int, int);
extern int	__atomic_compare_exchange_8(void*, void*, unsigned long long, int, int);
extern unsigned long long	__atomic_load_8(void*, int);

static unsigned char	b[8];
static unsigned short	h[4];
static unsigned int	w;
static unsigned long long	v, x;

static void*
run(void *a)
{
	unsigned long long o;
	int i, me;

	me = (int)(uintptr)a;
	for(i = 0; i < Nadd; i++){
		__atomic_fetch_add_1(&b[me], 1, 5);
		__atomic_add_fetch_2(&h[me&1], 1, 5);
		__atomic_fetch_add_4(&w, 1, 5);
		__atomic_fetch_sub_8(&v, 1, 5);
		o = __atomic_load_8(&x, 5);
		while(!__atomic_compare_exchange_8(&x, &o, o + 0x100000001ULL, 5, 5))
			;
	}
	__atomic_fetch_or_1(&b[7], 1<<me, 5);
	return 0;
}

int
main(void)
{
	pthread_t t[Nthread];
	unsigned char e;
	int i, ok;

	for(i = 0; i < Nthread; i++)
		pthread_create(&t[i], 0, run, (void*)(uintptr)i);
	for(i = 0; i < Nthread; i++)
		pthread_join(t[i], 0);
	ok = b[7] == (1<<Nthread)-1 && b[4] == 0;
	for(i = 0; i < Nthread; i++)
		ok &= b[i] == (Nadd & 0xFF);
	ok &= h[0] == (2*Nadd & 0xFFFF) && h[1] == h[0] && h[2] == 0;
	ok &= w == Nthread*Nadd && v == 0 - (unsigned long long)Nthread*Nadd;
	ok &= x == Nthread*Nadd*0x100000001ULL;
	e = 1;
	ok &= !__atomic_compare_exchange_1(&b[7], &e, 9, 5, 5) && e == (1<<Nthread)-1;
	ok &= __atomic_compare_exchange_1(&b[7], &e, 9, 5, 5) && b[7] == 9;
	ok &= __atomic_exchange_2(&h[2], 5, 5) == 0 && h[2] == 5 && h[3] == 0;
	printf("atomic: %s\n", ok ? "PASS" : "FAIL");
	exit(!ok);
	return 0;
}
