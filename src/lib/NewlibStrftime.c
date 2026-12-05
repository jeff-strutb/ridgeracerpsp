/* newlib strftime, the small release that came with the PSP C library (retail 0x16af1c): copies
   the format to the output, expanding the conversions %a %A %b %B %c %d %e %h %H %I %j %k %l %m
   %M %p %S %U %w %W %x %X %y %Y %Z and %%. Every output is bounded by maxsize; one that does
   not fit ends the whole call with 0. Day and month names and their lengths are the tables
   below. */

typedef unsigned int size_t;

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

extern int sprintf(char *, const char *, ...);
extern size_t strlen(const char *);
extern void __tz_lock(void);
extern void __tz_unlock(void);
extern char *_tzname[2];

static const int _DAYS_LEN[7] = {6, 6, 7, 9, 8, 6, 8};
static const char *const _DAYS[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const int _MONTHS_LEN[12] = {7, 8, 5, 5, 3, 4, 4, 6, 9, 7, 8, 8};
static const char *const _MONTHS[12] = {"January", "February", "March", "April", "May", "June", "July",
                                        "August", "September", "October", "November", "December"};

/* @implements 0x16af1c us strftime
   WHAT IT DOES: strftime(s, maxsize, format, tim_p): formats a broken down time into s
   HOW: copies ordinary characters and expands each % conversion by copying names or with sprintf; the number of characters is checked against maxsize before each piece
   WAITS: no
   entry: a0 = output, a1 = maxsize, a2 = format, a3 = the time; exit: the length, or 0 when it did not fit */
size_t strftime(char *s, size_t maxsize, const char *format, const struct tm *tim_p)
{
    size_t count = 0;
    int i;

    for (;;) {
        while (*format && *format != '%') {
            if (count < maxsize - 1)
                s[count++] = *format++;
            else
                return 0;
        }

        if (*format == '\0')
            break;

        format++;
        switch (*format) {
        case 'a':
            for (i = 0; i < 3; i++) {
                if (count < maxsize - 1)
                    s[count++] = _DAYS[tim_p->tm_wday][i];
                else
                    return 0;
            }
            break;
        case 'A':
            for (i = 0; i < _DAYS_LEN[tim_p->tm_wday]; i++) {
                if (count < maxsize - 1)
                    s[count++] = _DAYS[tim_p->tm_wday][i];
                else
                    return 0;
            }
            break;
        case 'b':
        case 'h':
            for (i = 0; i < 3; i++) {
                if (count < maxsize - 1)
                    s[count++] = _MONTHS[tim_p->tm_mon][i];
                else
                    return 0;
            }
            break;
        case 'B':
            for (i = 0; i < _MONTHS_LEN[tim_p->tm_mon]; i++) {
                if (count < maxsize - 1)
                    s[count++] = _MONTHS[tim_p->tm_mon][i];
                else
                    return 0;
            }
            break;
        case 'c':
            if (count < maxsize - 24) {
                for (i = 0; i < 3; i++)
                    s[count++] = _DAYS[tim_p->tm_wday][i];
                s[count++] = ' ';
                for (i = 0; i < 3; i++)
                    s[count++] = _MONTHS[tim_p->tm_mon][i];
                sprintf(&s[count], " %.2d %2.2d:%2.2d:%2.2d %.4d", tim_p->tm_mday, tim_p->tm_hour, tim_p->tm_min,
                        tim_p->tm_sec, tim_p->tm_year + 1900);
                count += 17;
            } else
                return 0;
            break;
        case 'd':
            if (count < maxsize - 2) {
                sprintf(&s[count], "%.2d", tim_p->tm_mday);
                count += 2;
            } else
                return 0;
            break;
        case 'e':
            if (count < maxsize - 2) {
                sprintf(&s[count], "%2d", tim_p->tm_mday);
                count += 2;
            } else
                return 0;
            break;
        case 'H':
        case 'k':
            if (count < maxsize - 2) {
                sprintf(&s[count], *format == 'k' ? "%2d" : "%2.2d", tim_p->tm_hour);
                count += 2;
            } else
                return 0;
            break;
        case 'I':
        case 'l':
            if (count < maxsize - 2) {
                if (tim_p->tm_hour == 0 || tim_p->tm_hour == 12) {
                    s[count++] = '1';
                    s[count++] = '2';
                } else {
                    sprintf(&s[count], *format == 'I' ? "%.2d" : "%2d", tim_p->tm_hour % 12);
                    count += 2;
                }
            } else
                return 0;
            break;
        case 'j':
            if (count < maxsize - 3) {
                sprintf(&s[count], "%.3d", tim_p->tm_yday + 1);
                count += 3;
            } else
                return 0;
            break;
        case 'm':
            if (count < maxsize - 2) {
                sprintf(&s[count], "%.2d", tim_p->tm_mon + 1);
                count += 2;
            } else
                return 0;
            break;
        case 'M':
            if (count < maxsize - 2) {
                sprintf(&s[count], "%2.2d", tim_p->tm_min);
                count += 2;
            } else
                return 0;
            break;
        case 'p':
            if (count < maxsize - 2) {
                if (tim_p->tm_hour < 12)
                    s[count++] = 'A';
                else
                    s[count++] = 'P';
                s[count++] = 'M';
            } else
                return 0;
            break;
        case 'S':
            if (count < maxsize - 2) {
                sprintf(&s[count], "%2.2d", tim_p->tm_sec);
                count += 2;
            } else
                return 0;
            break;
        case 'U':
            if (count < maxsize - 2) {
                sprintf(&s[count], "%2.2d", (tim_p->tm_yday - tim_p->tm_wday + 7) / 7);
                count += 2;
            } else
                return 0;
            break;
        case 'w':
            if (count < maxsize - 1) {
                sprintf(&s[count], "%1.1d", tim_p->tm_wday);
                count += 1;
            } else
                return 0;
            break;
        case 'W':
            if (count < maxsize - 2) {
                int wday = tim_p->tm_wday ? tim_p->tm_wday - 1 : 6;
                sprintf(&s[count], "%2.2d", (tim_p->tm_yday - wday + 7) / 7);
                count += 2;
            } else
                return 0;
            break;
        case 'x':
            if (count < maxsize - 15) {
                for (i = 0; i < 3; i++)
                    s[count++] = _DAYS[tim_p->tm_wday][i];
                s[count++] = ' ';
                for (i = 0; i < 3; i++)
                    s[count++] = _MONTHS[tim_p->tm_mon][i];
                sprintf(&s[count], " %.2d %.4d", tim_p->tm_mday, tim_p->tm_year + 1900);
                count += 8;
            } else
                return 0;
            break;
        case 'X':
            if (count < maxsize - 8) {
                sprintf(&s[count], "%2.2d:%2.2d:%2.2d", tim_p->tm_hour, tim_p->tm_min, tim_p->tm_sec);
                count += 8;
            } else
                return 0;
            break;
        case 'y':
            if (count < maxsize - 2) {
                sprintf(&s[count], "%2.2d", (tim_p->tm_year % 100 + 100) % 100);
                count += 2;
            } else
                return 0;
            break;
        case 'Y':
            if (count < maxsize - 4) {
                sprintf(&s[count], "%.4d", tim_p->tm_year + 1900);
                count += 4;
            } else
                return 0;
            break;
        case 'Z':
            if (tim_p->tm_isdst >= 0) {
                int size;
                __tz_lock();
                size = strlen(_tzname[tim_p->tm_isdst]);
                for (i = 0; i < size; i++) {
                    if (count < maxsize - 1)
                        s[count++] = _tzname[tim_p->tm_isdst][i];
                    else {
                        __tz_unlock();
                        return 0;
                    }
                }
                __tz_unlock();
            }
            break;
        case '%':
            if (count < maxsize - 1)
                s[count++] = '%';
            else
                return 0;
            break;
        }
        if (*format == '\0')
            break;
        format++;
    }
    s[count] = '\0';

    return count;
}
