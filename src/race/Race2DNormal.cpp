/* The normal race overlay object file (retail 0x0897ec to 0x08a144). Fj::CRace2DNormal is the
   race 2D overlay of an ordinary race: it loads the race panel's parts (the "soukou" panel
   package and its pieces, per panel type), creates the movie and subtitle players it shares
   with the movie overlay, steps and draws them with the fade mask, and frees it all. */

#include <string.h>

struct CSequence;
void * FindNamedData(CSequence *, const char *);

class CPackage;
class CSequence {
public:
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
};

class CPackage {
public:
    void *FindFile(const char *name);
};

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
};
}

extern "C" int sprintf(char *buf, const char *fmt, ...);
const char *f_093680(void);
int f_0937f0(void);
void *f_022d00(void *file, int id);
void *f_022de4(int area, void *file, int id);
extern char g_sequence[];
extern char D_240768[];

void f_0451b4(int size);
void f_0f52a4(void *sub, int kind, void *owner);
void f_04b914(void *movie);
void f_04b994(void *movie);
void f_04b9c4(void *movie, void *swg, int *a, int b, int *c);
void f_04bef8(void *movie);
void f_0231c8(void *tex);
int f_0f5a34(void *sub);
void f_0f5ac8(void *sub);
void f_0f5b70(void *sub);
void f_04b724(void *movie);
void f_04b978(void *movie);
void f_04d350(void *movie);
void f_04d3b4(void *movie);
void f_04d548(void *movie);
void f_04d648(void *movie);

namespace Fj {

/* The movie (its own object file). */
struct CMovie {
    CMovie() { f_04b914(this); }
    ~CMovie() { f_04b978(this); }
    char m0[56];
};

/* The subtitle player (its own object file). */
struct CSubtitle {
    CSubtitle()
    {
        m128 = 0;
        m132 = 0;
    }
    char m0[128];
    int m128;
    int m132;
    char m136[20];
};

class CFadeMask {
public:
    virtual ~CFadeMask() {}
    int f_089548();
    void f_0895cc();
};

class CRace2DBase {
public:
    virtual ~CRace2DBase() {}
    virtual int f_089464(int a, int b);
    virtual int v3() = 0;
    virtual int v4() = 0;
    virtual void v5() = 0;

    int mode;
    int m8;
    int m12;
    int m16;
    int m20;
    int m24;
    int type;
    int m32;
    int m36;
    int m40;
    void *m44[128];
    int m556[128];
    int m1068[128];
    void *m1580;
    CMovie *movie;
    CFadeMask *fade;
    CSubtitle *sub;
};

class CRace2DNormal : public CRace2DBase {
public:
    virtual ~CRace2DNormal() {}
    virtual int f_089464(int a, int b);
    virtual int v3();
    virtual int v4();
    virtual void v5();
    int f_089cd4(int arg);
    int f_08a060(const char *course);
};

}

using namespace Fj;

/* A race panel part: its kind (-1 ends a table), its id and its name in the panel package. */
struct PanelPart {
    int kind;
    int id;
    char name[16];
};
extern PanelPart D_1d3d44[36];
extern PanelPart D_1d40a4[36];
extern PanelPart D_1d43ec[36];

/* The game database's tables (their own object file). */
struct CTable;
extern CTable g_carDataBase;
extern CTable g_raceDataBase;
extern unsigned char g_cellValue[];
extern const int D_1a2120;

/* The race being set up (its own object file). */
struct RaceInfo {
    char *m0;
    int m4;
    char *course;
    int m12;
    int kind;
    char m20[48];
    int m68;
    char m72[24];
    char *car;
};
extern RaceInfo *g_raceInfo;

/* @draft 0x0897ec us CRace2DNormal8f_089464
   WHAT IT DOES: Starts the overlay: clears the tables, reads the race's kind, panel type,
   course and (for the tour kinds 4 and 5) the tour numbers from the databases, loads the
   panel parts, creates and starts the movie (-1 when that fails) with the panel package when
   there is one, and the subtitle player (by race kind). Returns 1 (0 when the parts fail).
   Remaining difference: the database copy size, the copy buffer's address and its high half
   take saved registers s5, s1, s4 here against s1, s4, s5 in retail; the string pool also
   needs the panel loader's strings (f_089cd4) ahead of the course names. After the first
   lookup retail loads the size (lui v1; lw s1) before `move a1,v0`, so the size pseudo is
   allocated first by global-alloc (s1, then the address s4, then its high half s5); here
   `move a1,v0` goes first and the order is address, high half, size. Also `lbu v0` vs v1
   for TourExtra. */
int CRace2DNormal::f_089464(int a, int b)
{
    CRace2DBase::f_089464(a, b);
    f_0451b4(0x200000);
    for (int i = 0; i < 128; i++) {
        m44[i] = 0;
        m556[i] = 0;
        m1068[i] = 0;
    }
    m12 = 4;
    m8 = 1;
    m36 = a;
    type = 0;
    m32 = 0;
    m16 = 0;
    m20 = 0;
    if (g_raceInfo) {
        m8 = g_raceInfo->kind;
        char *f = ((DB::CDataBase *)&g_carDataBase)->Get("PanelType", g_raceInfo->car, 0, 0);
        memcpy(g_cellValue, f, D_1a2120);
        type = g_cellValue[0];
        char *c = g_raceInfo->course;
        if (c)
            m32 = f_08a060(c);
        if (m8 == 4 || m8 == 5) {
            f = ((DB::CDataBase *)&g_raceDataBase)->Get("TourNum", g_raceInfo->m0, 0, 0);
            memcpy(g_cellValue, f, D_1a2120);
            int n = g_cellValue[0];
            m16 = n;
            f = ((DB::CDataBase *)&g_raceDataBase)->Get("TourExtra", g_raceInfo->m0, 0, 0);
            memcpy(g_cellValue, f, D_1a2120);
            n = g_cellValue[0];
            if (n < 2) {
                f = ((DB::CDataBase *)&g_raceDataBase)->Get("TourSubNum", g_raceInfo->m0, 0, 0);
                memcpy(g_cellValue, f, D_1a2120);
                n = g_cellValue[0];
            } else
                n = 0;
            m20 = n;
            m12 = g_raceInfo->m68;
        }
    }
    if (f_089cd4(b))
        return 0;
    movie = new CMovie;
    if (!movie)
        return -1;
    f_04b994(movie);
    if (m1580) {
        f_04b9c4(movie, m1580, m1068, 0, m556);
        f_04bef8(movie);
    }
    sub = new CSubtitle;
    if (sub) {
        if (m8 == 1)
            f_0f52a4(sub, 0, this);
        else if (m8 == 2)
            f_0f52a4(sub, 1, this);
        else if (m8 == 3)
            f_0f52a4(sub, 2, this);
        else
            f_0f52a4(sub, 3, this);
    }
    return 1;
}

/* @implements 0x089ad0 us CRace2DNormal2v3
   WHAT IT DOES: Ends the overlay: frees the subtitle player, stops the movie, frees the panel
   parts the overlay loaded (kind 0 in the panel type's table), then frees the movie.
   Returns 1. */
int CRace2DNormal::v3()
{
    if (sub) {
        f_0f5a34(sub);
        if (sub)
            delete sub;
        sub = 0;
    }
    if (movie) {
        f_04b724(movie);
        f_04d648(movie);
    }
    for (int i = 0; i < 36; i++) {
        int kind;
        if (type == 20)
            kind = D_1d40a4[i].kind;
        else if (type == 21)
            kind = D_1d43ec[i].kind;
        else
            kind = D_1d3d44[i].kind;
        if (m44[i]) {
            if (!kind)
                f_0231c8(m44[i]);
            m44[i] = 0;
        }
    }
    if (movie) {
        delete movie;
        movie = 0;
    }
    m1580 = 0;
    return 1;
}

/* @implements 0x089c30 us CRace2DNormal2v4
   WHAT IT DOES: Steps the subtitles and the fade. Returns 0. */
int CRace2DNormal::v4()
{
    if (sub)
        f_0f5ac8(sub);
    fade->f_089548();
    return 0;
}

/* @implements 0x089c78 us CRace2DNormal2v5
   WHAT IT DOES: Draws the movie, the subtitles, the movie's overlay and the fade mask. */
void CRace2DNormal::v5()
{
    f_04d350(movie);
    if (sub)
        f_0f5b70(sub);
    f_04d3b4(movie);
    f_04d548(movie);
    fade->f_0895cc();
}

/* @draft 0x089cd4 us f_089cd4
   WHAT IT DOES: Loads the race panel's parts. Takes the panel package for the panel type
   (soukou_pm_swg for type 20, soukou_rx_swg for 21, soukou_nm_swg otherwise) from the
   language's package, then walks the type's part table up to its -1 end: part 27 comes from
   the sequence loader, parts below 28 from the language's package, and the rest from the
   player car's own package ("<car name>_M"), using the "_MPH" variant of the speedometer
   parts for American English. Each part is registered as a texture (kind 0) or in area 1
   by its id, and its object and id are kept in the overlay's tables. Returns 0.
   Remaining difference: global-alloc gives s8 to the hoisted constant 21 here, where retail
   gives it to the D_240768 buffer address (21 rematerialised as li a1,21); the rest follows
   from that, plus the loop's closing store order (retail 556, 44, 1068). The type tests are
   right-nested so fold does not turn them into and-ed set-on-compare values; the 256-byte
   work array only reproduces retail's frame (the name buffer at sp+256). The lreg/greg dumps
   show buf (5 refs, 290 insns) and the hoisted 21 (4 refs, 282 insns) competing for the last
   saved register; 3.3's priority weights refs by block frequency, so the 21's uses sit in
   hotter blocks here than in retail's source (counts and structure otherwise agree). */
int CRace2DNormal::f_089cd4(int arg)
{
    char work[256];
    char mph[32];
    char *buf;
    int i;

    if (type == 20)
        m1580 = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(f_093680()))->FindFile("soukou_pm_swg");
    else if (type == 21)
        m1580 = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(f_093680()))->FindFile("soukou_rx_swg");
    else
        m1580 = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(f_093680()))->FindFile("soukou_nm_swg");
    buf = D_240768;
    for (i = 0; i < 36; i++) {
        int kind;
        int id;
        char *name;
        void *obj;

        if (type == 20) {
            kind = D_1d40a4[i].kind;
            id = D_1d40a4[i].id;
            name = D_1d40a4[i].name;
        } else if (type == 21) {
            kind = D_1d43ec[i].kind;
            id = D_1d43ec[i].id;
            name = D_1d43ec[i].name;
        } else {
            kind = D_1d3d44[i].kind;
            id = D_1d3d44[i].id;
            name = D_1d3d44[i].name;
        }
        if (kind == -1)
            return 0;
        if (i == 27)
            obj = FindNamedData((CSequence *)g_sequence, name);
        else if (i < 28)
            obj = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(f_093680()))->FindFile(name);
        else if ((type == 20 && (id == 0x400001f && f_0937f0()))
                 || (type == 21 && (id == 0x400001e && f_0937f0()))
                 || (type != 21 && (type != 20 && ((id == 0x4000022 || id == 0x4000023)
                                                    && f_0937f0())))) {
            sprintf(mph, "%s%s", name, "_MPH");
            sprintf(buf, "%s_M", ((DB::CDataBase *)&g_carDataBase)->Get("CarName", g_raceInfo->car, 0, 0));
            obj = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(buf))->FindFile(mph);
        } else {
            sprintf(buf, "%s_M", ((DB::CDataBase *)&g_carDataBase)->Get("CarName", g_raceInfo->car, 0, 0));
            obj = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(buf))->FindFile(name);
        }
        if (kind == 0)
            f_022d00(obj, id);
        else
            f_022de4(1, obj, id);
        m44[i] = obj;
        m556[i] = id;
        m1068[i] = id;
    }
    return 0;
}

/* @implements 0x08a060 us f_08a060
   WHAT IT DOES: Returns the index of a course name (0 to 24) in the course list, or 0 when it
   is not there. */
int CRace2DNormal::f_08a060(const char *course)
{
    const char *names[25] = {
        "Mountain_N", "Mountain_R", "Advanced_N", "Advanced_R", "OverPassCity_N",
        "OverPassCity_R", "HeavenAndHell_N", "HeavenAndHell_R", "Short_N", "Short_R",
        "City_N", "City_R", "Plateau_N", "Plateau_R", "Novice_N", "Novice_R",
        "LakeSideGate_N", "LakeSideGate_R", "WonderHill_N", "WonderHill_R", "Long_N",
        "Long_R", "Town_N", "Town_R", "Test_Course",
    };
    for (int i = 0; i < 25; i++) {
        if (strcmp(course, names[i]) == 0)
            return i;
    }
    return 0;
}

/* @implements 0x08a10c us _ZN2Fj13CRace2DNormalD1Ev
   WHAT IT DOES: The overlay destructor (resets the vtable to the base one). */

/* @implements 0x08a11c us _ZN2Fj13CRace2DNormalD0Ev
   WHAT IT DOES: The overlay deleting destructor. */
