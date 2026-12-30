/*
 * POSIX 2008 locale objects (include/locale.h, include/langinfo.h): one
 * locale, "C" (UTF-8 text, as everywhere on Plan 9), behind every
 * locale_t.
 */
#include <u.h>
#include <libc.h>

enum
{
	Enoent	= 2,		/* include/errno.h */

	/* include/langinfo.h */
	Codeset	= 0,
	Radixchar,
	Thousep,
	Dtfmt,
	Dfmt,
	Tfmt,
	Tfmtampm,
	Amstr,
	Pmstr,
	Yesexpr,
	Noexpr,		/* then DAY_1... ABMON_12, CRNCYSTR */
};

extern int*	__errno(void);

static int	clocale;

static char *info[] =
{
	[Codeset]	"UTF-8",
	[Radixchar]	".",
	[Thousep]	"",
	[Dtfmt]		"%a %b %e %H:%M:%S %Y",
	[Dfmt]		"%m/%d/%y",
	[Tfmt]		"%H:%M:%S",
	[Tfmtampm]	"%I:%M:%S %p",
	[Amstr]		"AM",
	[Pmstr]		"PM",
	[Yesexpr]	"^[yY]",
	[Noexpr]	"^[nN]",
	"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday",
	"Saturday",
	"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat",
	"January", "February", "March", "April", "May", "June", "July",
	"August", "September", "October", "November", "December",
	"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct",
	"Nov", "Dec",
	"-",		/* CRNCYSTR */
};

void*
newlocale(int, char *name, void*)
{
	if(name == nil || strcmp(name, "C") != 0 && strcmp(name, "POSIX") != 0
	&& strcmp(name, "") != 0 && strcmp(name, "C.UTF-8") != 0){
		*__errno() = Enoent;
		return nil;
	}
	return &clocale;
}

void*
duplocale(void*)
{
	return &clocale;
}

void
freelocale(void*)
{
}

void*
uselocale(void*)
{
	return (void*)~(uintptr)0;	/* LC_GLOBAL_LOCALE */
}

char*
nl_langinfo(int item)
{
	if(item < 0 || item >= nelem(info))
		return "";
	return info[item];
}

char*
nl_langinfo_l(int item, void*)
{
	return nl_langinfo(item);
}
