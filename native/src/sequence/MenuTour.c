/* MenuTour.c: the courses of a custom tour, and the message ids of the tours' names. */
#include <stdlib.h>

#include "MenuInt.h"
#include "sequence/MenuMain.h"

enum { COURSES = 24, ROWS = 3800 };
enum { NEAR_LIMIT = 60000, PER_COURSE = 20000 };        /* milliseconds */

/* @from 0x06e86c */
int TourSecondLineTextId(int tour) { return (tour >= 40 ? tour + 2 : tour) + 15001000; }
/* @from 0x06e888 */
int TourFirstLineTextId(int tour) { return (tour >= 40 ? tour + 1 : tour) + 15002000; }
/* @from 0x06e8a8 */
int TourScrollingLineTextId(int tour) { return (tour >= 40 ? tour + 1 : tour) + 115003000; }

typedef struct TourSearch {
    const int32_t *time;                /* of each course for the cars' level */
    uint32_t limit;
    int32_t pick[COURSES];              /* the courses taken so far */
    uint8_t (*row)[COURSES];            /* what was found, 255 after the last course */
    uint32_t rows;
    int32_t best[COURSES];              /* the longest set under the limit, -1 after the last course */
    uint32_t bestTotal;
} TourSearch;

/* @from 0x0722bc
   Goes through the sets of courses in rising order. total: the time of the n taken so far. A set that comes
   within a minute of the limit is a row. 1 once there are as many rows as fit. */
static int SearchCustomTourCourses(TourSearch *s, uint32_t total, uint32_t course, uint32_t n)
{
    if (n >= COURSES)
        return 0;
    for (; course < COURSES; course++) {
        if (s->rows >= ROWS)
            return 1;
        uint32_t with = total + (uint32_t)s->time[course] + PER_COURSE;
        if (s->limit < with)
            continue;
        /* The set is kept before its last course is in it: that place still has what stood there. */
        if (with < s->limit && s->bestTotal < with) {
            s->bestTotal = with;
            for (uint32_t i = 0; i < COURSES; i++)
                s->best[i] = i <= n ? s->pick[i] : -1;
        }
        s->pick[n] = (int32_t)course;
        if (s->limit - NEAR_LIMIT < with) {
            for (uint32_t i = 0; i < COURSES; i++)
                s->row[s->rows][i] = i <= n ? (uint8_t)s->pick[i] : 0xff;
            s->rows++;
        } else if (SearchCustomTourCourses(s, with, course + 1, n + 1))
            return 1;
    }
    return 0;
}

/* @from 0x072080
   One of the sets found, or the best one when none came near the limit, in a random order. */
int PickCustomTourCourses(CMainMenu *self, uint32_t limit, int level, int32_t *out)
{
    int32_t left[COURSES];
    TourSearch s = { .time = self->record.courseClassTime[level], .limit = limit };
    s.row = calloc(ROWS, sizeof *s.row);
    if (!s.row)
        return 0;
    for (int i = 0; i < COURSES; i++)
        s.best[i] = -1;
    SearchCustomTourCourses(&s, 0, 0, 0);
    if (s.rows == 0) {
        for (int i = 0; i < COURSES; i++)
            s.row[0][i] = (uint8_t)s.best[i];
        s.rows = 1;
    }
    const uint8_t *row = s.row[MenuRandom() % s.rows];
    uint32_t n = 0;
    while (n < COURSES && row[n] != 0xff) {
        left[n] = row[n] + 1;
        n++;
    }
    for (uint32_t i = 0; i < n; i++) {
        uint32_t r = MenuRandom() % (n - i);
        out[i] = left[r];
        left[r] = left[n - 1 - i];
    }
    free(s.row);
    return (int)n;
}
