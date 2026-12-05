/* newlib libc/time/tzset_r.c (1.12): _tzset_r, with the empty tz lock functions of tzlock.c. */
#include <reent.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#define SECSPERMIN 60
#define SECSPERHOUR 3600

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
extern char *_tzname[2];
extern int _daylight;
extern long _timezone;
extern int __tzyear;

extern void __tzcalc_limits(int);
extern void *_malloc_r(struct _reent *, size_t);
extern void free(void *);

static char *prev_tzenv;
static char __tzname_std[11];
static char __tzname_dst[11];

/* @implements 0x16bfc8 us __tzlock
   WHAT IT DOES: Takes the time zone lock; nothing to do in this build.
   HOW: empty.
   WAITS: no
   entry: none; exit: none */
void __tzlock(void)
{
}

/* @implements 0x16bfd0 us __tzunlock
   WHAT IT DOES: Drops the time zone lock; nothing to do in this build.
   HOW: empty.
   WAITS: no
   entry: none; exit: none */
void __tzunlock(void)
{
}

/* @draft 0x16bfd8 us _tzset_r
   NOTE: 8 of 326 words differ, two scheduler ties: after the std offset is stored retail loads n (lw v1,12(sp)) before the lui for __tzname_dst, and at the end it loads rule[0].offset before rule[1].offset; cause not found. The comma before the first rule is skipped once, before the loop (the second rule then takes the default US dates), as retail's loop shows.
   WHAT IT DOES: Reads the TZ environment variable (std offset [dst [offset] [,start[/time],end[/time]]]) into the zone names, rules and offsets; no TZ means GMT.
   HOW: remembers the last TZ string and does nothing when it is unchanged; parses the std name and offset, the dst name and offset (default one hour less), then two rules, each Mm.w.d, Jn or n, defaulting to the US dates; ends by asking __tzcalc_limits for the year and setting _timezone and _daylight.
   WAITS: no
   entry: reent_ptr; exit: none */
void _tzset_r(struct _reent *reent_ptr)
{
    char *tzenv;
    int sign, n;
    int i, ch;
    unsigned short hh, mm, ss, m, w, d;

    if ((tzenv = _getenv_r(reent_ptr, "TZ")) == NULL) {
        __tzlock();
        _timezone = 0;
        _daylight = 0;
        _tzname[0] = "GMT";
        _tzname[1] = "GMT";
        __tzunlock();
        return;
    }

    __tzlock();

    if (prev_tzenv != NULL && strcmp(tzenv, prev_tzenv) == 0) {
        __tzunlock();
        return;
    }

    free(prev_tzenv);
    prev_tzenv = _malloc_r(reent_ptr, strlen(tzenv) + 1);
    if (prev_tzenv != NULL)
        strcpy(prev_tzenv, tzenv);

    if (*tzenv == ':')
        ++tzenv;

    if (sscanf(tzenv, "%10[^0-9,+-]%n", __tzname_std, &n) <= 0) {
        __tzunlock();
        return;
    }

    tzenv += n;

    sign = 1;
    if (*tzenv == '-') {
        sign = -1;
        ++tzenv;
    } else if (*tzenv == '+')
        ++tzenv;

    mm = 0;
    ss = 0;
    if (sscanf(tzenv, "%hu%n:%hu%n:%hu%n", &hh, &n, &mm, &n, &ss, &n) < 1) {
        __tzunlock();
        return;
    }

    __tzrule[0].offset = sign * (ss + SECSPERMIN * mm + SECSPERHOUR * hh);
    _tzname[0] = __tzname_std;
    tzenv += n;

    if (sscanf(tzenv, "%10[^0-9,+-]%n", __tzname_dst, &n) <= 0) {
        _tzname[1] = _tzname[0];
        __tzunlock();
        return;
    } else
        _tzname[1] = __tzname_dst;

    tzenv += n;

    sign = 1;
    if (*tzenv == '-') {
        sign = -1;
        ++tzenv;
    } else if (*tzenv == '+')
        ++tzenv;

    hh = 0;
    mm = 0;
    ss = 0;
    if (sscanf(tzenv, "%hu%n:%hu%n:%hu%n", &hh, &n, &mm, &n, &ss, &n) <= 0)
        __tzrule[1].offset = __tzrule[0].offset - 3600;
    else
        __tzrule[1].offset = sign * (ss + SECSPERMIN * mm + SECSPERHOUR * hh);

    tzenv += n;

    if (*tzenv == ',')
        ++tzenv;

    for (i = 0; i < 2; ++i) {
        if (*tzenv == 'M') {
            if (sscanf(tzenv, "M%hu%n.%hu%n.%hu%n", &m, &n, &w, &n, &d, &n) != 3 || m < 1 || m > 12 ||
                w < 1 || w > 5 || d > 6) {
                __tzunlock();
                return;
            }

            __tzrule[i].ch = 'M';
            __tzrule[i].m = m;
            __tzrule[i].n = w;
            __tzrule[i].d = d;

            tzenv += n;
        } else {
            char *end;
            if (*tzenv == 'J') {
                ch = 'J';
                ++tzenv;
            } else
                ch = 'D';
            d = strtoul(tzenv, &end, 10);

            if (end == tzenv) {
                if (i == 0) {
                    __tzrule[0].ch = 'M';
                    __tzrule[0].m = 4;
                    __tzrule[0].n = 1;
                    __tzrule[0].d = 0;
                } else {
                    __tzrule[1].ch = 'M';
                    __tzrule[1].m = 10;
                    __tzrule[1].n = 5;
                    __tzrule[1].d = 0;
                }
            } else {
                __tzrule[i].ch = ch;
                __tzrule[i].d = d;
            }

            tzenv = end;
        }

        /* default time is 02:00:00 am */
        hh = 2;
        mm = 0;
        ss = 0;

        if (*tzenv == '/')
            sscanf(tzenv, "%hu%n:%hu%n:%hu%n", &hh, &n, &mm, &n, &ss, &n);

        __tzrule[i].s = ss + SECSPERMIN * mm + SECSPERHOUR * hh;
    }

    __tzcalc_limits(__tzyear);
    _daylight = __tzrule[0].offset != __tzrule[1].offset;
    _timezone = __tzrule[0].offset;

    __tzunlock();
}
