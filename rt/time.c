/*
 * ISO C time.h over the native libc.  time_t is 64 bits and
 * struct tm is ISO's.  libc already has time, gmtime, localtime,
 * asctime and ctime with Plan 9's types (long, Tm*), so the ISO
 * ones are here as __cxx_time etc., for include/time.h to name;
 * clock, difftime, mktime, strftime and timespec_get are ISO's.
 * Tm in UTC or the local zone comes from rt/tm$SYS.c.
 */
#include <u.h>
#include <libc.h>

typedef struct Timespec Timespec;

/* include/time.h */
struct tm
{
	int	tm_sec;
	int	tm_min;
	int	tm_hour;
	int	tm_mday;
	int	tm_mon;
	int	tm_year;
	int	tm_wday;
	int	tm_yday;
	int	tm_isdst;
	long	tm_gmtoff;
	char	*tm_zone;
};

struct Timespec
{
	vlong	tv_sec;
	long	tv_nsec;
};

enum
{
	TIMEUTC	= 1,		/* TIME_UTC */
	Clockhz	= 1000,		/* CLOCKS_PER_SEC */
};

static char *wday[] = {
	"Sunday", "Monday", "Tuesday", "Wednesday",
	"Thursday", "Friday", "Saturday",
};

static char *month[] = {
	"January", "February", "March", "April", "May", "June", "July",
	"August", "September", "October", "November", "December",
};

extern Tm *__cxx_tm(Tm*, vlong, int);	/* rt/tm$SYS.c */

/* the zones' names, which a struct tm points to */
static char*
zonename(char *z)
{
	static char names[8][16];
	static Lock lk;
	int i;

	lock(&lk);
	for(i = 0; i < nelem(names) && names[i][0] != 0; i++)
		if(strcmp(names[i], z) == 0)
			break;
	if(i == nelem(names))
		i = 0;
	if(names[i][0] == 0)
		strecpy(names[i], names[i]+sizeof names[i], z);
	unlock(&lk);
	return names[i];
}

static void
fromtm(struct tm *t, Tm *p)
{
	t->tm_sec = p->sec;
	t->tm_min = p->min;
	t->tm_hour = p->hour;
	t->tm_mday = p->mday;
	t->tm_mon = p->mon;
	t->tm_year = p->year;	/* since 1900 in Tm too */
	t->tm_wday = p->wday;
	t->tm_yday = p->yday;
	t->tm_isdst = 0;
	t->tm_gmtoff = p->tzoff;
	t->tm_zone = zonename(p->zone);
}

/* days from 1970-01-01 to y-m-d, m in 1..12 (proleptic Gregorian) */
static vlong
days(vlong y, int m, int d)
{
	vlong era, yoe, doy, doe;

	if(m <= 2)
		y--;
	era = (y >= 0 ? y : y-399) / 400;
	yoe = y - era*400;
	doy = (153*(m > 2 ? m-3 : m+9) + 2)/5 + d-1;
	doe = yoe*365 + yoe/4 - yoe/100 + doy;
	return era*146097 + doe - 719468;
}

long
clock(void)
{
	return cputime() * Clockhz;
}

double
difftime(vlong a, vlong b)
{
	return a - b;
}

vlong
mktime(struct tm *t)
{
	vlong y, s, u;
	int mon;
	Tm p;

	mon = t->tm_mon;
	y = (vlong)t->tm_year + 1900 + mon/12;
	mon %= 12;
	if(mon < 0){
		mon += 12;
		y--;
	}
	s = days(y, mon+1, 1) + t->tm_mday - 1;
	s = s*86400 + (vlong)t->tm_hour*3600 + (vlong)t->tm_min*60 + t->tm_sec;
	/* s is local; the zone's offset depends on the time */
	__cxx_tm(&p, s, 1);
	u = s - p.tzoff;
	__cxx_tm(&p, u, 1);
	if(s - p.tzoff != u){
		u = s - p.tzoff;
		__cxx_tm(&p, u, 1);
	}
	fromtm(t, &p);
	return u;
}

int
timespec_get(Timespec *ts, int base)
{
	vlong ns;

	if(base != TIMEUTC)
		return 0;
	ns = nsec();
	ts->tv_sec = ns / 1000000000;
	ts->tv_nsec = ns % 1000000000;
	return base;
}

vlong
__cxx_time(vlong *tp)
{
	vlong t;

	t = nsec() / 1000000000;
	if(tp != nil)
		*tp = t;
	return t;
}

struct tm*
__cxx_gmtime(vlong *tp)
{
	static struct tm t;
	Tm p;

	__cxx_tm(&p, *tp, 0);
	fromtm(&t, &p);
	return &t;
}

/* POSIX */
struct tm*
gmtime_r(vlong *tp, struct tm *t)
{
	Tm p;

	__cxx_tm(&p, *tp, 0);
	fromtm(t, &p);
	return t;
}

struct tm*
localtime_r(vlong *tp, struct tm *t)
{
	Tm p;

	__cxx_tm(&p, *tp, 1);
	fromtm(t, &p);
	return t;
}

/* BSD: mktime in UTC */
vlong
timegm(struct tm *t)
{
	vlong y;
	int m;

	y = t->tm_year + 1900LL + t->tm_mon/12;
	m = t->tm_mon % 12;
	if(m < 0){
		m += 12;
		y--;
	}
	return days(y, m+1, 1) * 86400 + (t->tm_mday-1) * 86400LL
		+ t->tm_hour * 3600LL + t->tm_min * 60LL + t->tm_sec;
}

struct tm*
__cxx_localtime(vlong *tp)
{
	static struct tm t;
	Tm p;

	__cxx_tm(&p, *tp, 1);
	fromtm(&t, &p);
	return &t;
}

char*
__cxx_asctime(struct tm *t)
{
	static char buf[64];

	snprint(buf, sizeof buf, "%.3s %.3s%3d %02d:%02d:%02d %d\n",
		wday[(uint)t->tm_wday % 7], month[(uint)t->tm_mon % 12],
		t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, t->tm_year+1900);
	return buf;
}

char*
__cxx_ctime(vlong *tp)
{
	return __cxx_asctime(__cxx_localtime(tp));
}

/*
 * strftime for the "C" locale: a b c d e g j m p y z A B C D F G H I M
 * R S T U V W u w x X Y Z n t %; E and O ignored.
 */
/* ISO 8601's weeks in year y: 53 if it starts or ends on a Thursday */
static int
weeks(vlong y)
{
	return 52 + (days(y, 1, 1)%7 == 0 || days(y, 12, 31)%7 == 0);
}

/* ISO 8601's week, 1-53, and the year it belongs to */
static int
isoweek(struct tm *t, vlong *y)
{
	int w;

	*y = t->tm_year + 1900LL;
	w = (t->tm_yday - (t->tm_wday+6)%7 + 10) / 7;
	if(w < 1)
		w = weeks(--*y);
	else if(w > weeks(*y)){
		++*y;
		w = 1;
	}
	return w;
}

static int
ftime(char *s, char *e, char *fmt, struct tm *t)
{
	char *p, buf[64];
	int c, h, n;
	vlong y;

	p = s;
	for(; *fmt != 0; fmt++){
		if(*fmt != '%'){
			if(p >= e)
				return -1;
			*p++ = *fmt;
			continue;
		}
		c = *++fmt;
		if(c == 'E' || c == 'O')
			c = *++fmt;
		buf[0] = 0;
		switch(c){
		case 0:
			fmt--;
			break;
		case 'a':
			snprint(buf, sizeof buf, "%.3s", wday[(uint)t->tm_wday % 7]);
			break;
		case 'A':
			snprint(buf, sizeof buf, "%s", wday[(uint)t->tm_wday % 7]);
			break;
		case 'b':
		case 'h':
			snprint(buf, sizeof buf, "%.3s", month[(uint)t->tm_mon % 12]);
			break;
		case 'B':
			snprint(buf, sizeof buf, "%s", month[(uint)t->tm_mon % 12]);
			break;
		case 'c':
			n = ftime(buf, buf+sizeof buf - 1, "%a %b %e %H:%M:%S %Y", t);
			buf[n < 0 ? 0 : n] = 0;
			break;
		case 'C':
			snprint(buf, sizeof buf, "%02d", (t->tm_year+1900)/100);
			break;
		case 'd':
			snprint(buf, sizeof buf, "%02d", t->tm_mday);
			break;
		case 'D':
		case 'x':
			snprint(buf, sizeof buf, "%02d/%02d/%02d", t->tm_mon+1, t->tm_mday, (t->tm_year+1900)%100);
			break;
		case 'e':
			snprint(buf, sizeof buf, "%2d", t->tm_mday);
			break;
		case 'F':
			snprint(buf, sizeof buf, "%d-%02d-%02d", t->tm_year+1900, t->tm_mon+1, t->tm_mday);
			break;
		case 'g':
			isoweek(t, &y);
			snprint(buf, sizeof buf, "%02lld", (y%100 + 100) % 100);
			break;
		case 'G':
			isoweek(t, &y);
			snprint(buf, sizeof buf, "%lld", y);
			break;
		case 'V':
			snprint(buf, sizeof buf, "%02d", isoweek(t, &y));
			break;
		case 'H':
			snprint(buf, sizeof buf, "%02d", t->tm_hour);
			break;
		case 'I':
			h = t->tm_hour % 12;
			snprint(buf, sizeof buf, "%02d", h == 0 ? 12 : h);
			break;
		case 'j':
			snprint(buf, sizeof buf, "%03d", t->tm_yday+1);
			break;
		case 'm':
			snprint(buf, sizeof buf, "%02d", t->tm_mon+1);
			break;
		case 'M':
			snprint(buf, sizeof buf, "%02d", t->tm_min);
			break;
		case 'n':
			strcpy(buf, "\n");
			break;
		case 'p':
			strcpy(buf, t->tm_hour < 12 ? "AM" : "PM");
			break;
		case 'R':
			snprint(buf, sizeof buf, "%02d:%02d", t->tm_hour, t->tm_min);
			break;
		case 'S':
			snprint(buf, sizeof buf, "%02d", t->tm_sec);
			break;
		case 't':
			strcpy(buf, "\t");
			break;
		case 'T':
		case 'X':
			snprint(buf, sizeof buf, "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec);
			break;
		case 'u':
			snprint(buf, sizeof buf, "%d", t->tm_wday == 0 ? 7 : t->tm_wday);
			break;
		case 'U':
			snprint(buf, sizeof buf, "%02d", (t->tm_yday + 7 - t->tm_wday) / 7);
			break;
		case 'W':
			snprint(buf, sizeof buf, "%02d", (t->tm_yday + 7 - (t->tm_wday+6)%7) / 7);
			break;
		case 'w':
			snprint(buf, sizeof buf, "%d", t->tm_wday);
			break;
		case 'y':
			snprint(buf, sizeof buf, "%02d", (t->tm_year+1900)%100);
			break;
		case 'Y':
			snprint(buf, sizeof buf, "%d", t->tm_year+1900);
			break;
		case 'z':
			n = t->tm_gmtoff / 60;
			snprint(buf, sizeof buf, "%c%02d%02d", n < 0 ? '-' : '+',
				abs(n)/60, abs(n)%60);
			break;
		case 'Z':
			snprint(buf, sizeof buf, "%s", t->tm_zone != nil ? t->tm_zone : "");
			break;
		case '%':
			strcpy(buf, "%");
			break;
		default:
			snprint(buf, sizeof buf, "%%%c", c);
			break;
		}
		n = strlen(buf);
		if(p+n > e)
			return -1;
		memmove(p, buf, n);
		p += n;
	}
	return p - s;
}

usize
strftime(char *s, usize max, char *fmt, struct tm *t)
{
	int n;

	if(max == 0)
		return 0;
	n = ftime(s, s+max-1, fmt, t);
	if(n < 0)
		return 0;
	s[n] = 0;
	return n;
}

/*
 * include/time.h's POSIX clocks: realtime and monotonic are both
 * nsec; a thread is a proc, so both CPU clocks are its /dev/cputime
 */
int
clock_gettime(int id, Timespec *ts)
{
	vlong ns;
	long t[4];

	if(id == 2 || id == 3){
		times(t);
		ns = (t[0] + t[1]) * 1000000LL;
	}else
		ns = nsec();
	ts->tv_sec = ns / 1000000000;
	ts->tv_nsec = ns % 1000000000;
	return 0;
}

/* the CPU clocks count milliseconds */
int
clock_getres(int id, Timespec *ts)
{
	if(ts != nil){
		ts->tv_sec = 0;
		ts->tv_nsec = id == 2 || id == 3 ? 1000000 : 1;
	}
	return 0;
}

void	(*__cxx_presleep)(void);	/* cxx.h */

int
nanosleep(Timespec *ts, Timespec *rem)
{
	vlong ms;

	if(__cxx_presleep != nil)
		__cxx_presleep();
	ms = ts->tv_sec*1000 + (ts->tv_nsec + 999999) / 1000000;
	if(ms > 0)
		sleep(ms);
	if(rem != nil){
		rem->tv_sec = 0;
		rem->tv_nsec = 0;
	}
	return 0;
}
