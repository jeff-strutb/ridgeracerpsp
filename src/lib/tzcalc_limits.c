/* newlib libc/time/tzcalc_limits.c: __tzcalc_limits. */
#include <time.h>

#define EPOCH_YEAR 1970
#define EPOCH_WDAY 4
#define DAYS_PER_WEEK 7
#define SECSPERDAY 86400
#define isleap(y) ((((y) % 4) == 0 && ((y) % 100) != 0) || ((y) % 400) == 0)

typedef struct __tzrule_struct {
    char ch;
    int m;
    int n;
    int d;
    int s;
    time_t change;
    long offset;
} __tzrule_type;

extern __tzrule_type __tzrule[2];
extern int __tzyear;
extern int __tznorth;

static const int mon_lengths[2][12] = {
    {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
    {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}
};

/* @implements 0x16e0b8 us __tzcalc_limits
   NOTE: the month length test after the day loop reads ip[j] (the next month's length), as retail does, where later newlib reads ip[j - 1].
   WHAT IT DOES: Works out, for a year, the second at which each of the two time zone rules changes over, and which rule comes first.
   HOW: days from 1970 to the start of the year, then per rule: Julian day (leap day counted from day 60), plain day, or the nth weekday of a month; times 86400 plus the rule's time and offset; sets __tznorth when rule 0 is first.
   WAITS: no
   entry: year (full year, 1970 or later); exit: 1 when the limits were computed, 0 before 1970 */
int __tzcalc_limits(int year)
{
    int days, year_days, years;
    int i, j;

    if (year < EPOCH_YEAR)
        return 0;

    __tzyear = year;

    years = year - EPOCH_YEAR;

    year_days = years * 365 + (years - 1 + EPOCH_YEAR % 4) / 4 - (years - 1 + EPOCH_YEAR % 100) / 100 +
                (years - 1 + EPOCH_YEAR % 400) / 400;

    for (i = 0; i < 2; ++i) {
        if (__tzrule[i].ch == 'J') {
            days = year_days + __tzrule[i].d + (isleap(year) && __tzrule[i].d >= 60);
        } else if (__tzrule[i].ch == 'D') {
            days = year_days + __tzrule[i].d;
        } else {
            int yleap = isleap(year);
            int m_day, m_wday, wday_diff;
            const int *ip = mon_lengths[yleap];

            days = year_days;

            for (j = 1; j < __tzrule[i].m; ++j)
                days += ip[j - 1];

            m_wday = (EPOCH_WDAY + days) % DAYS_PER_WEEK;

            wday_diff = __tzrule[i].d - m_wday;
            if (wday_diff < 0)
                wday_diff += DAYS_PER_WEEK;
            m_day = (__tzrule[i].n - 1) * DAYS_PER_WEEK + wday_diff;

            while (m_day >= ip[j])
                m_day -= DAYS_PER_WEEK;

            days += m_day;
        }

        __tzrule[i].change = days * SECSPERDAY + __tzrule[i].s + __tzrule[i].offset;
    }

    __tznorth = (__tzrule[0].change < __tzrule[1].change);

    return 1;
}
