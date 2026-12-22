/* The radio DJ drive data object file (retail 0x093814 to 0x093fe0, RadioDrive). It reads the
   radio's per course data: a binary block of 24 course sub-headers (name, offset of the
   corner table and number of points), each course's corner table holding one 16 byte entry
   per point and car class, and the course table row of the game database that gives the
   course's last corner and straight positions and which jumps, corners and drifts the DJ
   talks about. The debug print at the end is empty in the retail build. */

#include <string.h>

/* The game database's tables (their own object file). */
namespace DB {
struct CDataBase {
    int m0;
    int m4;
    int count;
    int m12[3];
    int *index;
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
};
}
typedef DB::CDataBase CTable;
extern CTable g_courseDataBase;
extern unsigned char g_cellValue[];
extern const int s_cellSize[];

/* A record found in a database table. */
struct Rec {
    char *rec;
    int m4;
};

/* One course's sub-header in the binary block. */
struct RadioSub {
    char name[16];
    int corners;            /* offset of the corner table from the block's start */
    unsigned short points;  /* number of points */
    unsigned short m22;
    int m24[2];
};

struct RadioBin {
    int m0[4];
    RadioSub sub[24];
};

/* One corner table entry (a point for one car class). */
struct RadioCorner {
    int startPos;   /* where the corner section starts (Rzp, position along the course) */
    int endPos;     /* where it ends */
    int limitTime;  /* its time limit (the cornering judge shows it as "Limit time") */
    int m12;
};

void SoundDebugPrint(const char *fmt, ...);

class RadioDrive {
public:
    RadioDrive();
    ~RadioDrive();
    int Attach(void *data);
    void Update();
    int SelectCourse(const char *course);
    void ClearSelection();
    int GetPointCount();
    int GetCornerStart(int point, int cls);
    int GetCornerEnd(int point, int cls);
    int GetCornerLimitTime(int point, int cls);
    int GetCornerValue4(int point, int cls);
    float GetLastCornerPos();
    float GetLastStraightPos();
    int TalksAboutJump(int i);
    int IsLargeJump(int i);
    int TalksAboutCorner(int i);
    int TalksAboutDrift(int i);
    RadioSub *GetCourseSub(int course);
    int GetCornerTableOffset(int course);
    char *GetCourseName(int course);
    RadioCorner *GetCornerEntry(int course, int point, int cls);
    int GetCoursePointCount(int course);
    int GetCourseCornerStart(int course, int point, int cls);
    int GetCourseCornerEnd(int course, int point, int cls);
    int GetCourseCornerLimitTime(int course, int point, int cls);
    int GetCourseCornerValue4(int course, int point, int cls);
    int ClassToColumn(int cls);
    void ClearCourseValues();

    RadioBin *bin;
    int courseIndex;     /* the current course's index, -1 for none */
    int courseRow;     /* the course's database row */
    float lastCornerPos;  /* LastCornerRzp */
    float lastStraightPos;  /* LastStraightRzp */
    int talkJump[4]; /* DjJump_0..3 */
    int jumpLarge[4]; /* JumpLarge_0..3 */
    int talkCorner[3]; /* DJCorner_0..2 */
    int talkDrift[3]; /* DJDrift_0..2 */
};

/* @implements 0x093814 us _ZN10RadioDriveC2Ev
   WHAT IT DOES: Makes a reader with no data and no course (base object constructor). */
/* @implements 0x093828 us _ZN10RadioDriveC1Ev
   WHAT IT DOES: Makes a reader with no data and no course (complete object constructor). */
RadioDrive::RadioDrive()
{
    courseRow = 0;
    bin = 0;
    courseIndex = -1;
}

/* @implements 0x09383c us _ZN10RadioDriveD2Ev
   WHAT IT DOES: Nothing to release (base object destructor). */
/* @implements 0x093844 us _ZN10RadioDriveD1Ev
   WHAT IT DOES: Nothing to release (complete object destructor). */
RadioDrive::~RadioDrive()
{
}

/* @implements 0x09384c us _ZN10RadioDrive6AttachEPv
   WHAT IT DOES: Attaches the binary block, clears the course and the course values. Returns
   0, or -1 when no block was given. */
int RadioDrive::Attach(void *data)
{
    int r = -1;
    if (data) {
        bin = (RadioBin *)data;
        SoundDebugPrint("RadioDrive: Init:0x%x \n", data);
        r = 0;
    }
    courseIndex = -1;
    ClearCourseValues();
    return r;
}

/* @implements 0x0938a4 us _ZN10RadioDrive6UpdateEv
   WHAT IT DOES: Nothing. */
void RadioDrive::Update()
{
}

/* @implements 0x0938ac us _ZN10RadioDrive12SelectCourseEPKc
   WHAT IT DOES: Selects the course of the given name: finds its sub-header, finds its row of
   the course table and reads the last corner and straight positions and the DJ's jump,
   corner and drift flags. Returns 0, or -1 when there is no such course. */
int RadioDrive::SelectCourse(const char *course)
{
    int i, j;
    if (!course) {
        courseIndex = -1;
        SoundDebugPrint("RadioDrive: Setup Failed! szCourse is NULL \n");
        return -1;
    }
    for (i = 0; i < 24; i++) {
        if (strcmp(GetCourseName(i), course) == 0) {
            courseIndex = i;
            Rec r;
            if (course)
                r.rec = g_courseDataBase.Lookup(course, 0, g_courseDataBase.index, g_courseDataBase.count);
            else
                r.rec = 0;
            courseRow = (int)r.rec;
            SoundDebugPrint("RadioDrive: Setup Course[%s] index[%i]\n", r.rec, courseIndex);
            char *f = g_courseDataBase.Get("LastCornerRzp", r.rec, 0, 0);
            int size = s_cellSize[4];
            memcpy(g_cellValue, f, size);
            lastCornerPos = *(float *)g_cellValue;
            memcpy(g_cellValue, g_courseDataBase.Get("LastStraightRzp", r.rec, 0, 0), size);
            lastStraightPos = *(float *)g_cellValue;
            for (j = 0; j < 4; j++) {
                char *g = g_courseDataBase.Get("DjJump_0", r.rec, j, 0);
                int n = s_cellSize[1];
                memcpy(g_cellValue, g, n);
                talkJump[j] = g_cellValue[0];
                memcpy(g_cellValue, g_courseDataBase.Get("JumpLarge_0", r.rec, j, 0), n);
                jumpLarge[j] = g_cellValue[0];
            }
            for (j = 0; j < 3; j++) {
                char *g = g_courseDataBase.Get("DJCorner_0", r.rec, j, 0);
                int n = s_cellSize[1];
                memcpy(g_cellValue, g, n);
                talkCorner[j] = g_cellValue[0];
                memcpy(g_cellValue, g_courseDataBase.Get("DJDrift_0", r.rec, j, 0), n);
                talkDrift[j] = g_cellValue[0];
            }
            return 0;
        }
    }
    SoundDebugPrint("RadioDrive: Setup Failed! szCourse[%s] is not Found \n", course);
    return -1;
}

/* @implements 0x093b74 us _ZN10RadioDrive14ClearSelectionEv
   WHAT IT DOES: Clears the course selection. */
void RadioDrive::ClearSelection()
{
    SoundDebugPrint("RadioDrive: Reset \n");
    courseIndex = -1;
    courseRow = 0;
}

/* @implements 0x093bac us _ZN10RadioDrive13GetPointCountEv
   WHAT IT DOES: Returns the current course's number of points. */
int RadioDrive::GetPointCount()
{
    return GetCoursePointCount(courseIndex);
}

/* @implements 0x093bc8 us _ZN10RadioDrive14GetCornerStartEii
   WHAT IT DOES: Returns where the corner section of a point starts for a car class (the current
   course's corner entry). */
int RadioDrive::GetCornerStart(int point, int cls)
{
    return GetCourseCornerStart(courseIndex, point, cls);
}

/* @implements 0x093bf0 us _ZN10RadioDrive12GetCornerEndEii
   WHAT IT DOES: Returns where the corner section of a point ends. */
int RadioDrive::GetCornerEnd(int point, int cls)
{
    return GetCourseCornerEnd(courseIndex, point, cls);
}

/* @implements 0x093c18 us _ZN10RadioDrive18GetCornerLimitTimeEii
   WHAT IT DOES: Returns the time limit of the corner section of a point. */
int RadioDrive::GetCornerLimitTime(int point, int cls)
{
    return GetCourseCornerLimitTime(courseIndex, point, cls);
}

/* @implements 0x093c40 us GetCornerValue4
   WHAT IT DOES: Returns the fourth value of the current course's corner entry. */
int RadioDrive::GetCornerValue4(int point, int cls)
{
    return GetCourseCornerValue4(courseIndex, point, cls);
}

/* @implements 0x093c68 us _ZN10RadioDrive16GetLastCornerPosEv
   WHAT IT DOES: Returns the course's last corner position. */
float RadioDrive::GetLastCornerPos()
{
    return lastCornerPos;
}

/* @implements 0x093c70 us _ZN10RadioDrive18GetLastStraightPosEv
   WHAT IT DOES: Returns the course's last straight position. */
float RadioDrive::GetLastStraightPos()
{
    return lastStraightPos;
}

/* @implements 0x093c78 us _ZN10RadioDrive14TalksAboutJumpEi
   WHAT IT DOES: Whether the DJ talks about jump i. */
int RadioDrive::TalksAboutJump(int i)
{
    return talkJump[i] != 0;
}

/* @implements 0x093c8c us _ZN10RadioDrive11IsLargeJumpEi
   WHAT IT DOES: Whether jump i is a large one. */
int RadioDrive::IsLargeJump(int i)
{
    return jumpLarge[i] != 0;
}

/* @implements 0x093ca0 us _ZN10RadioDrive16TalksAboutCornerEi
   WHAT IT DOES: Whether the DJ talks about corner i. */
int RadioDrive::TalksAboutCorner(int i)
{
    return talkCorner[i] != 0;
}

/* @implements 0x093cb4 us _ZN10RadioDrive15TalksAboutDriftEi
   WHAT IT DOES: Whether the DJ talks about drift i. */
int RadioDrive::TalksAboutDrift(int i)
{
    return talkDrift[i] != 0;
}

/* @implements 0x093cc8 us _ZN10RadioDrive12GetCourseSubEi
   WHAT IT DOES: Returns a course's sub-header, or 0 for a bad index or no data. */
RadioSub *RadioDrive::GetCourseSub(int course)
{
    RadioSub *s;
    if ((unsigned int)course < 24) {
        if (bin) {
            s = &bin->sub[course];
        } else {
            SoundDebugPrint("RadioDrive: GetSubHeader Failed! BinData is NULL \n");
            s = 0;
        }
    } else {
        SoundDebugPrint("RadioDrive: GetSubHeader Failed! Invalid CourseIndex:%d \n", course);
        s = 0;
    }
    return s;
}

/* @implements 0x093d30 us _ZN10RadioDrive20GetCornerTableOffsetEi
   WHAT IT DOES: Returns a course's corner table offset, or 0. */
int RadioDrive::GetCornerTableOffset(int course)
{
    RadioSub *s = GetCourseSub(course);
    if (s)
        return s->corners;
    return 0;
}

/* @implements 0x093d5c us _ZN10RadioDrive13GetCourseNameEi
   WHAT IT DOES: Returns a course's name, or 0. */
char *RadioDrive::GetCourseName(int course)
{
    RadioSub *s = GetCourseSub(course);
    char *n = 0;
    if (s)
        n = s->name;
    return n;
}

/* @implements 0x093d88 us _ZN10RadioDrive14GetCornerEntryEiii
   WHAT IT DOES: Returns a course's corner entry for a point and car class, or 0 for a bad
   point or class. */
RadioCorner *RadioDrive::GetCornerEntry(int course, int point, int cls)
{
    RadioSub *s = GetCourseSub(course);
    if (!s)
        return 0;
    if (point < 0 || point >= s->points) {
        SoundDebugPrint("RadioDrive: GetCornerAddr Failed! Invalid Point[%d]\n", point);
        return 0;
    }
    int c = ClassToColumn(cls);
    if (c < 0)
        return 0;
    int k = point * 7 + c;
    return (RadioCorner *)(k * 16 + ((int)bin + s->corners));
}

/* @implements 0x093e38 us _ZN10RadioDrive19GetCoursePointCountEi
   WHAT IT DOES: Returns a course's number of points, or 0. */
int RadioDrive::GetCoursePointCount(int course)
{
    RadioSub *s = GetCourseSub(course);
    if (s)
        return s->points;
    return 0;
}

/* @implements 0x093e64 us _ZN10RadioDrive20GetCourseCornerStartEiii
   WHAT IT DOES: Returns where a corner section starts, or -1. */
int RadioDrive::GetCourseCornerStart(int course, int point, int cls)
{
    RadioCorner *c = GetCornerEntry(course, point, cls);
    if (c)
        return c->startPos;
    return -1;
}

/* @implements 0x093e90 us _ZN10RadioDrive18GetCourseCornerEndEiii
   WHAT IT DOES: Returns where a corner section ends, or -1. */
int RadioDrive::GetCourseCornerEnd(int course, int point, int cls)
{
    RadioCorner *c = GetCornerEntry(course, point, cls);
    if (c)
        return c->endPos;
    return -1;
}

/* @implements 0x093ebc us _ZN10RadioDrive24GetCourseCornerLimitTimeEiii
   WHAT IT DOES: Returns the time limit of a corner section, or -1. */
int RadioDrive::GetCourseCornerLimitTime(int course, int point, int cls)
{
    RadioCorner *c = GetCornerEntry(course, point, cls);
    if (c)
        return c->limitTime;
    return -1;
}

/* @implements 0x093ee8 us GetCourseCornerValue4
   WHAT IT DOES: Returns the fourth value of a corner entry, or -1. */
int RadioDrive::GetCourseCornerValue4(int course, int point, int cls)
{
    RadioCorner *c = GetCornerEntry(course, point, cls);
    if (c)
        return c->m12;
    return -1;
}

/* @implements 0x093f14 us _ZN10RadioDrive13ClassToColumnEi
   WHAT IT DOES: Turns a car class (1 to 7) into a table column (0 to 6), or -1. */
int RadioDrive::ClassToColumn(int cls)
{
    if (cls >= 1 && cls <= 7)
        return cls - 1;
    SoundDebugPrint("RadioDrive: ConvertCarClass Failed! Invalid CarClass:%d \n", cls);
    return -1;
}

/* @implements 0x093f4c us _ZN10RadioDrive17ClearCourseValuesEv
   WHAT IT DOES: Clears the course values. */
void RadioDrive::ClearCourseValues()
{
    int i;
    lastCornerPos = 0;
    lastStraightPos = 0;
    for (i = 0; i < 4; i++) {
        talkJump[i] = 0;
        jumpLarge[i] = 0;
    }
    for (i = 0; i < 3; i++) {
        talkCorner[i] = 0;
        talkDrift[i] = 0;
    }
}

/* @implements 0x093f90 us _Z15SoundDebugPrintPKcz
   WHAT IT DOES: The debug print; empty in the retail build. */
void SoundDebugPrint(const char *fmt, ...)
{
}
