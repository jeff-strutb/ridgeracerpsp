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
const char *GetPauseMenuName(void);
int IsAmericanEnglish(void);
extern "C" void *EnterTextureFile(void *file, int id);
extern "C" void *LoadTexturesIntoArea(int area, void *file, int id);
extern char g_sequence[];
extern char g_sceneName[];

extern "C" void SwgHeapInit(int size);
extern "C" void _ZN2Fj7C2DList5BuildEiPNS_6COwnerE(void *list, int kind, void *owner);
extern "C" void MovieConstruct(void *movie);
extern "C" void MovieInit(void *movie);
extern "C" void MovieLoad(void *movie, void *swg, int *a, int b, int *c);
extern "C" void MovieMakeEntries(void *movie);
extern "C" int DropTextureFile(void *file);
extern "C" int _ZN2Fj7C2DList10FreePiecesEv(void *list);
extern "C" void _ZN2Fj7C2DList10StepPiecesEv(void *list);
extern "C" void _ZN2Fj7C2DList10DrawPiecesEv(void *list);
extern "C" void MovieTeardown(void *movie);
extern "C" void MovieDestruct(void *movie);
extern "C" void MovieDrawBegin(void *movie);
extern "C" void MovieDrawState(void *movie);
extern "C" void MovieDrawEntries(void *movie);
extern "C" void MovieFreeBlock(void *movie);

namespace Fj {

/* The movie (its own object file). */
struct CMovie {
    CMovie() { MovieConstruct(this); }
    ~CMovie() { MovieDestruct(this); }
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
    int Step();
    void Draw();
};

class CRace2DBase {
public:
    virtual ~CRace2DBase() {}
    virtual int Begin(int a, int b);
    virtual int End() = 0;
    virtual int Step() = 0;
    virtual void Draw() = 0;

    int mode;
    int raceKind;
    int qualifyPosition;
    int tourNum;
    int tourSubNum;
    int m24;
    int type;
    int courseIndex;
    int courseMirrored;
    int m40;
    void *panelPart[128];
    int m556[128];
    int m1068[128];
    void *panelFile;
    CMovie *movie;
    CFadeMask *fade;
    CSubtitle *sub;
};

class CRace2DNormal : public CRace2DBase {
public:
    virtual ~CRace2DNormal() {}
    virtual int Begin(int a, int b);
    virtual int End();
    virtual int Step();
    virtual void Draw();
    int LoadPanelParts(int arg);
    int FindCourseIndex(const char *course);
};

}

using namespace Fj;

/* A race panel part: its kind (-1 ends a table), its id and its name in the panel package. */
struct PanelPart {
    int kind;
    int id;
    char name[16];
};
extern PanelPart g_panelPartsNm[36];
extern PanelPart g_panelPartsPm[36];
extern PanelPart g_panelPartsRx[36];

/* The game database's tables (their own object file). */
struct CTable;
extern CTable g_carDataBase;
extern CTable g_raceDataBase;
extern unsigned char g_cellValue[];
extern const int s_cellSizeByte;

/* The race being set up (its own object file). */
struct RaceInfo {
    char *raceKey;
    int m4;
    char *course;
    int m12;
    int kind;
    char m20[48];
    int qualifyPlace;
    char m72[24];
    char *car;
};
extern RaceInfo *g_raceInfo;

/* @draft 0x0897ec us _ZN2Fj13CRace2DNormal5BeginEii
   WHAT IT DOES: Starts the overlay: clears the tables, reads the race's kind, panel type,
   course and (for the tour kinds 4 and 5) the tour numbers from the databases, loads the
   panel parts, creates and starts the movie (-1 when that fails) with the panel package when
   there is one, and the subtitle player (by race kind). Returns 1 (0 when the parts fail).
   Remaining difference: the database copy size, the copy buffer's address and its high half
   take saved registers s5, s1, s4 here against s1, s4, s5 in retail; the string pool also
   needs the panel loader's strings (LoadPanelParts) ahead of the course names. After the first
   lookup retail loads the size (lui v1; lw s1) before `move a1,v0`, so the size pseudo is
   allocated first by global-alloc (s1, then the address s4, then its high half s5); here
   `move a1,v0` goes first and the order is address, high half, size. Also `lbu v0` vs v1
   for TourExtra.
   Reading the cells through one inline helper is worse by one word (19). */
int CRace2DNormal::Begin(int a, int b)
{
    CRace2DBase::Begin(a, b);
    SwgHeapInit(0x200000);
    for (int i = 0; i < 128; i++) {
        panelPart[i] = 0;
        m556[i] = 0;
        m1068[i] = 0;
    }
    qualifyPosition = 4;
    raceKind = 1;
    courseMirrored = a;
    type = 0;
    courseIndex = 0;
    tourNum = 0;
    tourSubNum = 0;
    if (g_raceInfo) {
        raceKind = g_raceInfo->kind;
        char *f = ((DB::CDataBase *)&g_carDataBase)->Get("PanelType", g_raceInfo->car, 0, 0);
        memcpy(g_cellValue, f, s_cellSizeByte);
        type = g_cellValue[0];
        char *c = g_raceInfo->course;
        if (c)
            courseIndex = FindCourseIndex(c);
        if (raceKind == 4 || raceKind == 5) {
            f = ((DB::CDataBase *)&g_raceDataBase)->Get("TourNum", g_raceInfo->raceKey, 0, 0);
            memcpy(g_cellValue, f, s_cellSizeByte);
            int n = g_cellValue[0];
            tourNum = n;
            f = ((DB::CDataBase *)&g_raceDataBase)->Get("TourExtra", g_raceInfo->raceKey, 0, 0);
            memcpy(g_cellValue, f, s_cellSizeByte);
            n = g_cellValue[0];
            if (n < 2) {
                f = ((DB::CDataBase *)&g_raceDataBase)->Get("TourSubNum", g_raceInfo->raceKey, 0, 0);
                memcpy(g_cellValue, f, s_cellSizeByte);
                n = g_cellValue[0];
            } else
                n = 0;
            tourSubNum = n;
            qualifyPosition = g_raceInfo->qualifyPlace;
        }
    }
    if (LoadPanelParts(b))
        return 0;
    movie = new CMovie;
    if (!movie)
        return -1;
    MovieInit(movie);
    if (panelFile) {
        MovieLoad(movie, panelFile, m1068, 0, m556);
        MovieMakeEntries(movie);
    }
    sub = new CSubtitle;
    if (sub) {
        if (raceKind == 1)
            _ZN2Fj7C2DList5BuildEiPNS_6COwnerE(sub, 0, this);
        else if (raceKind == 2)
            _ZN2Fj7C2DList5BuildEiPNS_6COwnerE(sub, 1, this);
        else if (raceKind == 3)
            _ZN2Fj7C2DList5BuildEiPNS_6COwnerE(sub, 2, this);
        else
            _ZN2Fj7C2DList5BuildEiPNS_6COwnerE(sub, 3, this);
    }
    return 1;
}

/* @implements 0x089ad0 us _ZN2Fj13CRace2DNormal3EndEv
   WHAT IT DOES: Ends the overlay: frees the subtitle player, stops the movie, frees the panel
   parts the overlay loaded (kind 0 in the panel type's table), then frees the movie.
   Returns 1. */
int CRace2DNormal::End()
{
    if (sub) {
        _ZN2Fj7C2DList10FreePiecesEv(sub);
        if (sub)
            delete sub;
        sub = 0;
    }
    if (movie) {
        MovieTeardown(movie);
        MovieFreeBlock(movie);
    }
    for (int i = 0; i < 36; i++) {
        int kind;
        if (type == 20)
            kind = g_panelPartsPm[i].kind;
        else if (type == 21)
            kind = g_panelPartsRx[i].kind;
        else
            kind = g_panelPartsNm[i].kind;
        if (panelPart[i]) {
            if (!kind)
                DropTextureFile(panelPart[i]);
            panelPart[i] = 0;
        }
    }
    if (movie) {
        delete movie;
        movie = 0;
    }
    panelFile = 0;
    return 1;
}

/* @implements 0x089c30 us _ZN2Fj13CRace2DNormal4StepEv
   WHAT IT DOES: Steps the subtitles and the fade. Returns 0. */
int CRace2DNormal::Step()
{
    if (sub)
        _ZN2Fj7C2DList10StepPiecesEv(sub);
    fade->Step();
    return 0;
}

/* @implements 0x089c78 us _ZN2Fj13CRace2DNormal4DrawEv
   WHAT IT DOES: Draws the movie, the subtitles, the movie's overlay and the fade mask. */
void CRace2DNormal::Draw()
{
    MovieDrawBegin(movie);
    if (sub)
        _ZN2Fj7C2DList10DrawPiecesEv(sub);
    MovieDrawState(movie);
    MovieDrawEntries(movie);
    fade->Draw();
}

/* @draft 0x089cd4 us LoadPanelParts
   WHAT IT DOES: Loads the race panel's parts. Takes the panel package for the panel type
   (soukou_pm_swg for type 20, soukou_rx_swg for 21, soukou_nm_swg otherwise) from the
   language's package, then walks the type's part table up to its -1 end: part 27 comes from
   the sequence loader, parts below 28 from the language's package, and the rest from the
   player car's own package ("<car name>_M"), using the "_MPH" variant of the speedometer
   parts for American English. Each part is registered as a texture (kind 0) or in area 1
   by its id, and its object and id are kept in the overlay's tables. Returns 0.
   Remaining difference: global-alloc gives s8 to the hoisted constant 21 here, where retail
   gives it to the g_sceneName buffer address (21 rematerialised as li a1,21); the rest follows
   from that, plus the loop's closing store order (retail 556, 44, 1068). The type tests are
   right-nested so fold does not turn them into and-ed set-on-compare values; the 256-byte
   work array only reproduces retail's frame (the name buffer at sp+256). The lreg/greg dumps
   show buf (5 refs, 290 insns) and the hoisted 21 (4 refs, 282 insns) competing for the last
   saved register; 3.3's priority weights refs by block frequency, so the 21's uses sit in
   hotter blocks here than in retail's source (counts and structure otherwise agree).
   Filling both id tables by one chained store grades the same. */
int CRace2DNormal::LoadPanelParts(int arg)
{
    char work[256];
    char mph[32];
    char *buf;
    int i;

    if (type == 20)
        panelFile = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(GetPauseMenuName()))->FindFile("soukou_pm_swg");
    else if (type == 21)
        panelFile = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(GetPauseMenuName()))->FindFile("soukou_rx_swg");
    else
        panelFile = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(GetPauseMenuName()))->FindFile("soukou_nm_swg");
    buf = g_sceneName;
    for (i = 0; i < 36; i++) {
        int kind;
        int id;
        char *name;
        void *obj;

        if (type == 20) {
            kind = g_panelPartsPm[i].kind;
            id = g_panelPartsPm[i].id;
            name = g_panelPartsPm[i].name;
        } else if (type == 21) {
            kind = g_panelPartsRx[i].kind;
            id = g_panelPartsRx[i].id;
            name = g_panelPartsRx[i].name;
        } else {
            kind = g_panelPartsNm[i].kind;
            id = g_panelPartsNm[i].id;
            name = g_panelPartsNm[i].name;
        }
        if (kind == -1)
            return 0;
        if (i == 27)
            obj = FindNamedData((CSequence *)g_sequence, name);
        else if (i < 28)
            obj = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(GetPauseMenuName()))->FindFile(name);
        else if ((type == 20 && (id == 0x400001f && IsAmericanEnglish()))
                 || (type == 21 && (id == 0x400001e && IsAmericanEnglish()))
                 || (type != 21 && (type != 20 && ((id == 0x4000022 || id == 0x4000023)
                                                    && IsAmericanEnglish())))) {
            sprintf(mph, "%s%s", name, "_MPH");
            sprintf(buf, "%s_M", ((DB::CDataBase *)&g_carDataBase)->Get("CarName", g_raceInfo->car, 0, 0));
            obj = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(buf))->FindFile(mph);
        } else {
            sprintf(buf, "%s_M", ((DB::CDataBase *)&g_carDataBase)->Get("CarName", g_raceInfo->car, 0, 0));
            obj = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(buf))->FindFile(name);
        }
        if (kind == 0)
            EnterTextureFile(obj, id);
        else
            LoadTexturesIntoArea(1, obj, id);
        m556[i] = m1068[i] = id;
        panelPart[i] = obj;
    }
    return 0;
}

/* @implements 0x08a060 us FindCourseIndex
   WHAT IT DOES: Returns the index of a course name (0 to 24) in the course list, or 0 when it
   is not there. */
int CRace2DNormal::FindCourseIndex(const char *course)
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
