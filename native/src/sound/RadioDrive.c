/* What the DJ knows of the courses: the file DjDrive with every corner's place and the time to beat, for
   each class of cars, and the course table's columns that tell which jumps, corners and drifts he
   talks about. */
#include <string.h>

#include "sound/RadioDrive.h"
#include "system/DataBase.h"

/* @from 0x093814 0x093828
   Makes a reader with no data and no course. */
void RadioDrive_Init(RadioDrive *self)
{
    self->courseRow = NULL;
    self->bin = NULL;
    self->courseIndex = -1;
}

/* @from 0x09383c 0x093844
   Nothing to release. */
void RadioDrive_Fini(RadioDrive *self)
{
}

/* @from 0x09384c
   Attaches the binary block, clears the course and the course values. Returns
   0, or -1 when no block was given. */
int RadioDrive_Attach(RadioDrive *self, const void *data)
{
    int r = -1;
    if (data) {
        self->bin = data;
        r = 0;
    }
    self->courseIndex = -1;
    RadioDrive_ClearCourseValues(self);
    return r;
}

/* @from 0x0938a4
   Nothing. */
void RadioDrive_Update(RadioDrive *self)
{
}

/* A cell of one byte of the course table. */
static int Flag(const char *column, const char *row, int add)
{
    return *(uint8_t *)CDataBase_Get(&g_courseDataBase, column, row, add, 0);
}

/* @from 0x0938ac
   Selects the course of the given name: finds its sub-header, finds its row of
   the course table and reads the last corner and straight positions and the DJ's jump,
   corner and drift flags. Returns 0, or -1 when there is no such course. */
int RadioDrive_SelectCourse(RadioDrive *self, const char *course)
{
    int i, j;
    if (!course || !self->bin) {
        self->courseIndex = -1;
        return -1;
    }
    for (i = 0; i < 24; i++) {
        if (strcmp(RadioDrive_GetCourseName(self, i), course) == 0) {
            self->courseIndex = i;
            const char *row = DbFindRow(&g_courseDataBase, course, 0).name;

            self->courseRow = row;
            self->lastCornerPos = DbFloat(CDataBase_Get(&g_courseDataBase, "LastCornerRzp", row, 0, 0));
            self->lastStraightPos = DbFloat(CDataBase_Get(&g_courseDataBase, "LastStraightRzp", row, 0, 0));
            for (j = 0; j < 4; j++) {
                self->talkJump[j] = Flag("DjJump_0", row, j);
                self->jumpLarge[j] = Flag("JumpLarge_0", row, j);
            }
            for (j = 0; j < 3; j++) {
                self->talkCorner[j] = Flag("DJCorner_0", row, j);
                self->talkDrift[j] = Flag("DJDrift_0", row, j);
            }
            return 0;
        }
    }
    return -1;
}

/* @from 0x093b74
   Clears the course selection. */
void RadioDrive_ClearSelection(RadioDrive *self)
{
    self->courseIndex = -1;
    self->courseRow = 0;
}

/* @from 0x093bac
   Returns the current course's number of points. */
int RadioDrive_GetPointCount(RadioDrive *self)
{
    return RadioDrive_GetCoursePointCount(self, self->courseIndex);
}

/* @from 0x093bc8
   Returns where the corner section of a point starts for a car class (the current
   course's corner entry). */
int RadioDrive_GetCornerStart(RadioDrive *self, int point, int cls)
{
    return RadioDrive_GetCourseCornerStart(self, self->courseIndex, point, cls);
}

/* @from 0x093bf0
   Returns where the corner section of a point ends. */
int RadioDrive_GetCornerEnd(RadioDrive *self, int point, int cls)
{
    return RadioDrive_GetCourseCornerEnd(self, self->courseIndex, point, cls);
}

/* @from 0x093c18
   Returns the time limit of the corner section of a point. */
int RadioDrive_GetCornerLimitTime(RadioDrive *self, int point, int cls)
{
    return RadioDrive_GetCourseCornerLimitTime(self, self->courseIndex, point, cls);
}

/* @from 0x093c40
   Returns the fourth value of the current course's corner entry. */
int RadioDrive_GetCornerValue4(RadioDrive *self, int point, int cls)
{
    return RadioDrive_GetCourseCornerValue4(self, self->courseIndex, point, cls);
}

/* @from 0x093c68
   Returns the course's last corner position. */
float RadioDrive_GetLastCornerPos(RadioDrive *self)
{
    return self->lastCornerPos;
}

/* @from 0x093c70
   Returns the course's last straight position. */
float RadioDrive_GetLastStraightPos(RadioDrive *self)
{
    return self->lastStraightPos;
}

/* @from 0x093c78
   Whether the DJ talks about jump i (of four; past them the next list is read). */
int RadioDrive_TalksAboutJump(RadioDrive *self, int i)
{
    return i < 4 ? self->talkJump[i] != 0 : self->jumpLarge[i - 4] != 0;
}

/* @from 0x093c8c
   Whether jump i is a large one. */
int RadioDrive_IsLargeJump(RadioDrive *self, int i)
{
    return i < 4 ? self->jumpLarge[i] != 0 : self->talkCorner[i - 4] != 0;
}

/* @from 0x093ca0
   Whether the DJ talks about corner i (a course has three; past them follow the drifts). */
int RadioDrive_TalksAboutCorner(RadioDrive *self, int i)
{
    return i < 3 ? self->talkCorner[i] != 0 : i < 6 ? self->talkDrift[i - 3] != 0 : 0;
}

/* @from 0x093cb4
   Whether the DJ talks about drift i. */
int RadioDrive_TalksAboutDrift(RadioDrive *self, int i)
{
    return i < 3 && self->talkDrift[i] != 0;
}

/* @from 0x093cc8
   Returns a course's sub-header, or 0 for a bad index or no data. */
const DiscDriveCourse *RadioDrive_GetCourseSub(RadioDrive *self, int course)
{
    if ((uint32_t)course < 24 && self->bin)
        return &self->bin->sub[course];
    return NULL;
}

/* @from 0x093d30
   Returns a course's corner table offset, or 0. */
int RadioDrive_GetCornerTableOffset(RadioDrive *self, int course)
{
    const DiscDriveCourse *s = RadioDrive_GetCourseSub(self, course);
    if (s)
        return s->corners;
    return 0;
}

/* @from 0x093d5c
   Returns a course's name, or 0. */
const char *RadioDrive_GetCourseName(RadioDrive *self, int course)
{
    const DiscDriveCourse *s = RadioDrive_GetCourseSub(self, course);
    const char *n = 0;
    if (s)
        n = s->name;
    return n;
}

/* @from 0x093d88
   Returns a course's corner entry for a point and car class, or 0 for a bad
   point or class. */
const DiscDriveCorner *RadioDrive_GetCornerEntry(RadioDrive *self, int course, int point, int cls)
{
    const DiscDriveCourse *s = RadioDrive_GetCourseSub(self, course);
    if (!s)
        return 0;
    if (point < 0 || point >= s->points)
        return 0;
    int c = RadioDrive_ClassToColumn(self, cls);
    if (c < 0)
        return 0;
    return (const DiscDriveCorner *)(const void *)((const uint8_t *)self->bin + s->corners) + (point * 7 + c);
}

/* @from 0x093e38
   Returns a course's number of points, or 0. */
int RadioDrive_GetCoursePointCount(RadioDrive *self, int course)
{
    const DiscDriveCourse *s = RadioDrive_GetCourseSub(self, course);
    if (s)
        return s->points;
    return 0;
}

/* @from 0x093e64
   Returns where a corner section starts, or -1. */
int RadioDrive_GetCourseCornerStart(RadioDrive *self, int course, int point, int cls)
{
    const DiscDriveCorner *c = RadioDrive_GetCornerEntry(self, course, point, cls);
    if (c)
        return c->startPos;
    return -1;
}

/* @from 0x093e90
   Returns where a corner section ends, or -1. */
int RadioDrive_GetCourseCornerEnd(RadioDrive *self, int course, int point, int cls)
{
    const DiscDriveCorner *c = RadioDrive_GetCornerEntry(self, course, point, cls);
    if (c)
        return c->endPos;
    return -1;
}

/* @from 0x093ebc
   Returns the time limit of a corner section, or -1. */
int RadioDrive_GetCourseCornerLimitTime(RadioDrive *self, int course, int point, int cls)
{
    const DiscDriveCorner *c = RadioDrive_GetCornerEntry(self, course, point, cls);
    if (c)
        return c->limitTime;
    return -1;
}

/* @from 0x093ee8
   Returns the fourth value of a corner entry, or -1. */
int RadioDrive_GetCourseCornerValue4(RadioDrive *self, int course, int point, int cls)
{
    const DiscDriveCorner *c = RadioDrive_GetCornerEntry(self, course, point, cls);
    if (c)
        return c->value4;
    return -1;
}

/* @from 0x093f14
   Turns a car class (1 to 7) into a table column (0 to 6), or -1. */
int RadioDrive_ClassToColumn(RadioDrive *self, int cls)
{
    if (cls >= 1 && cls <= 7)
        return cls - 1;
    return -1;
}

/* @from 0x093f4c
   Clears the course values. */
void RadioDrive_ClearCourseValues(RadioDrive *self)
{
    int i;
    self->lastCornerPos = 0;
    self->lastStraightPos = 0;
    for (i = 0; i < 4; i++) {
        self->talkJump[i] = 0;
        self->jumpLarge[i] = 0;
    }
    for (i = 0; i < 3; i++) {
        self->talkCorner[i] = 0;
        self->talkDrift[i] = 0;
    }
}

