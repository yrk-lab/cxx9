#ifndef __LANGINFO_H
#define __LANGINFO_H
/* POSIX langinfo.h (rt/langinfo.c): the "C" locale only */

#include <locale.h>

typedef int nl_item;

#define CODESET		0
#define RADIXCHAR	1
#define THOUSEP		2
#define D_T_FMT		3
#define D_FMT		4
#define T_FMT		5
#define T_FMT_AMPM	6
#define AM_STR		7
#define PM_STR		8
#define YESEXPR		9
#define NOEXPR		10
#define DAY_1		11	/* DAY_1-DAY_7: Sunday to Saturday */
#define DAY_2		12
#define DAY_3		13
#define DAY_4		14
#define DAY_5		15
#define DAY_6		16
#define DAY_7		17
#define ABDAY_1		18
#define ABDAY_2		19
#define ABDAY_3		20
#define ABDAY_4		21
#define ABDAY_5		22
#define ABDAY_6		23
#define ABDAY_7		24
#define MON_1		25
#define MON_2		26
#define MON_3		27
#define MON_4		28
#define MON_5		29
#define MON_6		30
#define MON_7		31
#define MON_8		32
#define MON_9		33
#define MON_10		34
#define MON_11		35
#define MON_12		36
#define ABMON_1		37
#define ABMON_2		38
#define ABMON_3		39
#define ABMON_4		40
#define ABMON_5		41
#define ABMON_6		42
#define ABMON_7		43
#define ABMON_8		44
#define ABMON_9		45
#define ABMON_10	46
#define ABMON_11	47
#define ABMON_12	48
#define CRNCYSTR	49

#ifdef __cplusplus
extern "C" {
#endif

extern char *nl_langinfo(nl_item);
extern char *nl_langinfo_l(nl_item, locale_t);

#ifdef __cplusplus
}
#endif

#endif /* __LANGINFO_H */
