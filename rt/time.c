/*
 * ISO C time.h over the native libc.  time_t is 64 bits and
 * struct tm is ISO's.  libc already has time, gmtime, localtime,
 * asctime and ctime with Plan 9's types (long, Tm*), so the ISO
 * ones are here as __cxx_time etc., for include/time.h to name;
 * clock, difftime, mktime, strftime and timespec_get are ISO's.
 * Tm in UTC or the local zone comes from rt/tm$SYS.c.
 *
 * A TZ in POSIX's form, std offset [dst [offset] [,start,end]], sets
 * the local zone; tzset reads it again.  Without one, or with a TZ
 * that isn't in that form, the system's zone stands.
 */
#include <u.h>
#include <libc.h>

typedef struct Timespec Timespec;

void	tzset(void);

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

/* the zones' names, which a struct tm points to: kept for good */
static char*
zonename(char *z)
{
	static char **names;
	static int nname;
	static Lock lk;
	char **a, *n;
	int i;

	lock(&lk);
	for(i = 0; i < nname; i++)
		if(strcmp(names[i], z) == 0){
			unlock(&lk);
			return names[i];
		}
	n = strdup(z);
	a = realloc(names, (nname+1) * sizeof *names);
	if(n == nil || a == nil){
		free(n);
		unlock(&lk);
		return "";
	}
	names = a;
	names[nname++] = n;
	unlock(&lk);
	return n;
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

/* t seconds since 1970 to a struct tm in UTC, for any year */
static void
civil(struct tm *tm, vlong t)
{
	vlong z, era, doe, yoe, y, doy, mp, secs;
	int m, d;

	z = t / 86400;
	secs = t % 86400;
	if(secs < 0){
		secs += 86400;
		z--;
	}
	tm->tm_wday = (z%7 + 11) % 7;	/* 1970-01-01 was a Thursday */
	z += 719468;
	era = (z >= 0 ? z : z-146096) / 146097;
	doe = z - era*146097;
	yoe = (doe - doe/1460 + doe/36524 - doe/146096) / 365;
	y = yoe + era*400;
	doy = doe - (365*yoe + yoe/4 - yoe/100);
	mp = (5*doy + 2) / 153;
	d = doy - (153*mp + 2)/5 + 1;
	m = mp < 10 ? mp+3 : mp-9;
	if(m <= 2)
		y++;
	tm->tm_year = y - 1900;
	tm->tm_mon = m - 1;
	tm->tm_mday = d;
	tm->tm_yday = days(y, m, d) - days(y, 1, 1);
	tm->tm_hour = secs / 3600;
	tm->tm_min = secs / 60 % 60;
	tm->tm_sec = secs % 60;
	tm->tm_isdst = 0;
	tm->tm_gmtoff = 0;
	tm->tm_zone = zonename("GMT");
}

/* TZ's zone, in POSIX's form */
typedef struct Rule Rule;
typedef struct Zone Zone;

struct Rule
{
	int	kind;		/* 'J' day 1-365 without Feb 29, 'n' 0-365, 'M' */
	int	m, w, d;	/* Mm.w.d; n and J keep their day in d */
	long	time;		/* seconds after local midnight */
};

struct Zone
{
	char	std[16];
	char	dst[16];
	long	stdoff;		/* seconds east of UTC */
	long	dstoff;
	int	hasdst;
	Rule	start;
	Rule	end;
};

static Zone	zone;
static int	haszone;	/* TZ set the zone */
static int	tzread;

static char*
tzname1(char *s, char *buf, int n)
{
	char *e;

	e = buf + n - 1;
	if(*s == '<'){
		for(s++; *s != 0 && *s != '>'; s++)
			if(buf < e)
				*buf++ = *s;
		if(*s++ != '>')
			return nil;
	}else
		for(; *s >= 'A' && *s <= 'Z' || *s >= 'a' && *s <= 'z'; s++)
			if(buf < e)
				*buf++ = *s;
	*buf = 0;
	return s;
}

/* [+-]h[h][:mm[:ss]], in seconds */
static char*
tzhms(char *s, long *v)
{
	long sign, h, m, x;

	sign = 1;
	if(*s == '+' || *s == '-')
		if(*s++ == '-')
			sign = -1;
	if(*s < '0' || *s > '9')
		return nil;
	h = strtol(s, &s, 10);
	m = x = 0;
	if(*s == ':'){
		m = strtol(s+1, &s, 10);
		if(*s == ':')
			x = strtol(s+1, &s, 10);
	}
	*v = sign * (h*3600 + m*60 + x);
	return s;
}

static char*
tzrule(char *s, Rule *r)
{
	r->time = 2*3600;
	if(*s == 'M'){
		r->kind = 'M';
		r->m = strtol(s+1, &s, 10);
		if(*s++ != '.')
			return nil;
		r->w = strtol(s, &s, 10);
		if(*s++ != '.')
			return nil;
		r->d = strtol(s, &s, 10);
		if(r->m < 1 || r->m > 12 || r->w < 1 || r->w > 5 || r->d < 0 || r->d > 6)
			return nil;
	}else{
		r->kind = 'n';
		if(*s == 'J'){
			r->kind = 'J';
			s++;
		}
		if(*s < '0' || *s > '9')
			return nil;
		r->d = strtol(s, &s, 10);
	}
	if(*s == '/')
		s = tzhms(s+1, &r->time);
	return s;
}

static int
tzparse(char *s, Zone *z)
{
	long off;

	memset(z, 0, sizeof *z);
	if(*s == ':')
		return 0;
	s = tzname1(s, z->std, sizeof z->std);
	if(s == nil || strlen(z->std) < 3)
		return 0;
	if(*s == 0 && (strcmp(z->std, "UTC") == 0 || strcmp(z->std, "GMT") == 0))
		return 1;
	if((s = tzhms(s, &off)) == nil)
		return 0;
	z->stdoff = -off;
	if(*s == 0)
		return 1;
	s = tzname1(s, z->dst, sizeof z->dst);
	if(s == nil || strlen(z->dst) < 3)
		return 0;
	z->hasdst = 1;
	z->dstoff = z->stdoff + 3600;
	if(*s != 0 && *s != ','){
		if((s = tzhms(s, &off)) == nil)
			return 0;
		z->dstoff = -off;
	}
	if(*s == 0){
		/* as the US has it since 2007 */
		tzrule("M3.2.0", &z->start);
		tzrule("M11.1.0", &z->end);
		return 1;
	}
	if(*s++ != ',' || (s = tzrule(s, &z->start)) == nil || *s++ != ',')
		return 0;
	s = tzrule(s, &z->end);
	return s != nil && *s == 0;
}

static int
leap(vlong y)
{
	return y%4 == 0 && (y%100 != 0 || y%400 == 0);
}

/* the rule's moment in year y, in seconds of local time since 1970 */
static vlong
tzwhen(Rule *r, vlong y)
{
	static int mdays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	vlong d;
	int n, wd;

	switch(r->kind){
	case 'J':
		d = days(y, 1, 1) + r->d - 1 + (leap(y) && r->d > 59);
		break;
	case 'n':
		d = days(y, 1, 1) + r->d;
		break;
	default:
		d = days(y, r->m, 1);
		wd = (d%7 + 11) % 7;	/* 1970-01-01 was a Thursday */
		d += (r->d - wd + 7) % 7 + 7*(r->w - 1);
		n = mdays[r->m-1] + (r->m == 2 && leap(y));
		while(d >= days(y, r->m, 1) + n)
			d -= 7;
	}
	return d*86400 + r->time;
}

static int
tzisdst(vlong t)
{
	vlong y, start, end;
	struct tm tm;

	if(!zone.hasdst)
		return 0;
	civil(&tm, t + zone.stdoff);
	y = tm.tm_year + 1900LL;
	start = tzwhen(&zone.start, y) - zone.stdoff;
	end = tzwhen(&zone.end, y) - zone.dstoff;
	if(start < end)
		return t >= start && t < end;
	return t < end || t >= start;
}

/* t in the local zone */
static void
tolocal(struct tm *tm, vlong t)
{
	Tm p;
	int dst;
	long off;

	if(!tzread)
		tzset();
	if(!haszone){
		/* the system's offset, with the date worked out here */
		__cxx_tm(&p, t, 1);
		civil(tm, t + p.tzoff);
		tm->tm_gmtoff = p.tzoff;
		tm->tm_zone = zonename(p.zone);
		return;
	}
	dst = tzisdst(t);
	off = dst ? zone.dstoff : zone.stdoff;
	civil(tm, t + off);
	tm->tm_isdst = dst;
	tm->tm_gmtoff = off;
	tm->tm_zone = zonename(dst ? zone.dst : zone.std);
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
	if(!tzread)
		tzset();
	if(haszone){
		/* tm_isdst < 0: standard time if s can be that, else summer */
		u = s - zone.stdoff;
		if(t->tm_isdst > 0 && zone.hasdst
		|| t->tm_isdst < 0 && tzisdst(u))
			u = s - zone.dstoff;
		tolocal(t, u);
		return u;
	}
	__cxx_tm(&p, s, 1);
	u = s - p.tzoff;
	__cxx_tm(&p, u, 1);
	if(s - p.tzoff != u)
		u = s - p.tzoff;
	tolocal(t, u);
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

	civil(&t, *tp);
	return &t;
}

/* POSIX */
struct tm*
gmtime_r(vlong *tp, struct tm *t)
{
	civil(t, *tp);
	return t;
}

struct tm*
localtime_r(vlong *tp, struct tm *t)
{
	tolocal(t, *tp);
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

	tolocal(&t, *tp);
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
 * strftime for the "C" locale: a b c d e g j m p y A B C D F G H I M
 * R S T U V W u w x X Y z Z n t %; E and O ignored.
 */
/* ISO 8601's week of the year, 1-53, and the year it belongs to */
static int
isoweek(struct tm *t, int *year)
{
	int y, w, n;

	y = t->tm_year + 1900;
	w = (t->tm_yday - (t->tm_wday+6)%7 + 10) / 7;
	if(w < 1){
		y--;
		w = 52 + ((days(y, 1, 1)%7 + 11)%7 == 4 || leap(y) && (days(y, 1, 1)%7 + 11)%7 == 3);
	}else{
		n = 52 + ((days(y, 1, 1)%7 + 11)%7 == 4 || leap(y) && (days(y, 1, 1)%7 + 11)%7 == 3);
		if(w > n){
			y++;
			w = 1;
		}
	}
	*year = y;
	return w;
}

static int
ftime(char *s, char *e, char *fmt, struct tm *t)
{
	char *p, buf[64];
	int c, h, n, y;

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
			snprint(buf, sizeof buf, "%02d", (y%100 + 100) % 100);
			break;
		case 'G':
			isoweek(t, &y);
			snprint(buf, sizeof buf, "%d", y);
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

void
tzset(void)
{
	char *s;

	s = getenv("TZ");
	haszone = s != nil && tzparse(s, &zone);
	free(s);
	tzread = 1;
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
