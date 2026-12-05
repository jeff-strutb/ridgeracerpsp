/* newlib time zone support (retail 0x16e0b8): the change-over times of a year's daylight saving
   rules, as __tzcalc_limits computes them from the two rules __tzset_r parsed. */

typedef struct __tzrule_struct {
    char ch;
    int m;
    int n;
    int d;
    int s;
    long change;
    long offset;
} __tzrule_type;

extern __tzrule_type __tzrule[2];
extern int __tzyear;
extern int __tznorth;
extern int _daylight;
extern void __tz_lock(void);
extern void __tz_unlock(void);
extern int __tzcalc_limits(int);

static const int mon_lengths[2][12] = {
    {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
    {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}
};

#define isleap(y) ((((y) % 4) == 0 && ((y) % 100) != 0) || ((y) % 400) == 0)
#define EPOCH_YEAR 1970
#define EPOCH_WDAY 4
#define DAYSPERWEEK 7
#define SECSPERDAY 86400L
#define SECSPERHOUR 3600
#define SECSPERMIN 60
#define MINSPERHOUR 60
#define HOURSPERDAY 24
#define YEAR_BASE 1900

static const int year_lengths[2] = {365, 366};

struct tm {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
};

/* @implements 0x16e0b8 us __tzcalc_limits
   WHAT IT DOES: works out, for one year, the seconds since the epoch at which each of the two time zone rules (daylight saving start and end) takes effect
   HOW: the days before the year, then per rule a Julian day (J, counting February 29th only in leap years from March), a plain day (D) or "the n-th weekday of month m" (M); the result goes into the rule's change field and __tznorth says whether the first change comes before the second
   WAITS: no
   entry: a0 = the year (before 1970 gives 0); exit: 1
   (the month length test after the M rule loop reads ip[j], as retail does) */
int __tzcalc_limits(int year)
{
    int days, year_days, years;
    int i, j;

    if (year < EPOCH_YEAR)
        return 0;

    __tzyear = year;

    years = (year - EPOCH_YEAR);
    year_days = years * 365 + (years + 1) / 4 - (years + 69) / 100 + (years + 369) / 400;

    for (i = 0; i < 2; ++i) {
        if (__tzrule[i].ch == 'J')
            days = year_days + __tzrule[i].d + (isleap(year) && __tzrule[i].d >= 60);
        else if (__tzrule[i].ch == 'D')
            days = year_days + __tzrule[i].d;
        else {
            int yleap = isleap(year);
            int m_day, m_wday, wday_diff;
            const int *ip = mon_lengths[yleap];

            days = year_days;

            for (j = 1; j < __tzrule[i].m; ++j)
                days += ip[j - 1];

            m_wday = (EPOCH_WDAY + days) % DAYSPERWEEK;

            wday_diff = __tzrule[i].d - m_wday;
            if (wday_diff < 0)
                wday_diff += DAYSPERWEEK;
            m_day = (__tzrule[i].n - 1) * DAYSPERWEEK + wday_diff;

            while (m_day >= ip[j])
                m_day -= DAYSPERWEEK;

            days += m_day;
        }

        __tzrule[i].change = days * SECSPERDAY + __tzrule[i].s + __tzrule[i].offset;
    }

    __tznorth = (__tzrule[0].change < __tzrule[1].change);

    return 1;
}

/* @implements 0x16da44 us _mktm_r
   WHAT IT DOES: breaks a calendar time down into a struct tm, in UTC or in the local time zone
   HOW: days and seconds since the epoch, then hour, minute, second, weekday, year (walking year lengths), month and day; for local time it picks standard or daylight time from the year's two rule change-over times (building them with __tzcalc_limits when the year differs from the last one) and moves the fields by the zone offset, carrying into the day, month and year
   WAITS: no
   entry: a0 = the time, a1 = the result, a2 = non-zero for UTC; exit: the result */
struct tm *_mktm_r(const long *tim_p, struct tm *res, int is_gmtime)
{
    long days, rem;
    long lcltime;
    int y;
    int yleap;
    const int *ip;

    lcltime = *tim_p;

    days = ((long)lcltime) / SECSPERDAY;
    rem = ((long)lcltime) % SECSPERDAY;
    while (rem < 0) {
        rem += SECSPERDAY;
        --days;
    }
    while (rem >= SECSPERDAY) {
        rem -= SECSPERDAY;
        ++days;
    }

    res->tm_hour = (int)(rem / SECSPERHOUR);
    rem %= SECSPERHOUR;
    res->tm_min = (int)(rem / SECSPERMIN);
    res->tm_sec = (int)(rem % SECSPERMIN);

    if ((res->tm_wday = ((EPOCH_WDAY + days) % DAYSPERWEEK)) < 0)
        res->tm_wday += DAYSPERWEEK;

    y = EPOCH_YEAR;
    if (days >= 0) {
        for (;;) {
            yleap = isleap(y);
            if (days < year_lengths[yleap])
                break;
            y++;
            days -= year_lengths[yleap];
        }
    } else {
        do {
            --y;
            yleap = isleap(y);
            days += year_lengths[yleap];
        } while (days < 0);
    }

    res->tm_year = y - YEAR_BASE;
    res->tm_yday = days;
    ip = mon_lengths[yleap];
    for (res->tm_mon = 0; days >= ip[res->tm_mon]; ++res->tm_mon)
        days -= ip[res->tm_mon];
    res->tm_mday = days + 1;

    if (!is_gmtime) {
        int offset;
        int hours, mins, secs;

        __tz_lock();
        if (_daylight) {
            if (y == __tzyear || __tzcalc_limits(y))
                res->tm_isdst = (__tznorth ? (*tim_p >= __tzrule[0].change && *tim_p < __tzrule[1].change)
                                           : (*tim_p >= __tzrule[0].change || *tim_p < __tzrule[1].change));
            else
                res->tm_isdst = -1;
        } else
            res->tm_isdst = 0;

        offset = res->tm_isdst == 1 ? __tzrule[1].offset : __tzrule[0].offset;
        hours = offset / SECSPERHOUR;
        offset = offset % SECSPERHOUR;

        mins = offset / SECSPERMIN;
        secs = offset % SECSPERMIN;

        res->tm_sec -= secs;
        res->tm_min -= mins;
        res->tm_hour -= hours;

        if (res->tm_sec >= SECSPERMIN) {
            res->tm_min += 1;
            res->tm_sec -= SECSPERMIN;
        } else if (res->tm_sec < 0) {
            res->tm_min -= 1;
            res->tm_sec += SECSPERMIN;
        }
        if (res->tm_min >= MINSPERHOUR) {
            res->tm_hour += 1;
            res->tm_min -= MINSPERHOUR;
        } else if (res->tm_min < 0) {
            res->tm_hour -= 1;
            res->tm_min += MINSPERHOUR;
        }
        if (res->tm_hour >= HOURSPERDAY) {
            ++res->tm_yday;
            ++res->tm_wday;
            if (res->tm_wday > 6)
                res->tm_wday = 0;
            ++res->tm_mday;
            res->tm_hour -= HOURSPERDAY;
            if (res->tm_mday >= ip[res->tm_mon]) {
                res->tm_mday -= ip[res->tm_mon] - 1;
                res->tm_mon += 1;
                if (res->tm_mon == 12) {
                    res->tm_mon = 0;
                    res->tm_year += 1;
                    res->tm_yday = 0;
                }
            }
        } else if (res->tm_hour < 0) {
            --res->tm_yday;
            --res->tm_wday;
            if (res->tm_wday < 0)
                res->tm_wday = 6;
            --res->tm_mday;
            res->tm_hour += HOURSPERDAY;
            if (res->tm_mday == 0) {
                res->tm_mon -= 1;
                if (res->tm_mon < 0) {
                    res->tm_mon = 11;
                    res->tm_year -= 1;
                    res->tm_yday = 365 + isleap(res->tm_year);
                }
                res->tm_mday = ip[res->tm_mon];
            }
        }
        __tz_unlock();
    } else
        res->tm_isdst = 0;

    return res;
}
