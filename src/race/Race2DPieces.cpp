/* The race 2D overlay pieces object file (retail 0x101f7c to 0x107edc): the pieces the race
   overlay is built from, each a Fj::C2DDecorationBase with its own sprite set. The course
   map (normal and wireless battle forms) with the cars' markers, the time limit, the lap
   time, the nitro gauge, the total and record times, the position (and its time attack tour
   form), the lap counter, the flag, the race info comment, the start and finish banners, the
   info window and the all-time records table. Every piece names its sprite set, keeps its
   sprite handles in an array after the base and fades its sprites in with the start
   animation. */

#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

/* The VFPU's sine and cosine (of a quarter turn per unit). */
static inline float VSin(float a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvsin.s S401, S400\n\tsv.s S401, %0" VFPU_END
                     : "=m"(r) : "m"(a) : "memory");
    return r;
}

static inline float VCos(float a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvcos.s S401, S400\n\tsv.s S401, %0" VFPU_END
                     : "=m"(r) : "m"(a) : "memory");
    return r;
}

extern "C" {
int strcmp(const char *a, const char *b);
int iprintf(const char *fmt, ...);
int rand(void);
}

/* The race in progress (null outside a race). */
struct RaceInfo {
    char m0[8];
    char *course;
    char m12[20];
    int timeLeft;
    int laps;
    char m40[8];
    int clock;
    char m52[4];
    int mode;
    int cars;
    int timeTrial;
    char m68[16];
    int m84;
    char m88[20];
    int lap;
    int position;
    int m116;
    int m120;
    int m124;
    char m128[4];
    int m132;
    char m136[44];
    float nitro[3];
    int m192;
    struct InfoSub *sub;
    struct Records *rec;
    struct CarObj **list;
    char m208[8];
    int nlist;
    struct CarObj *car;
};
extern RaceInfo *g_raceInfo;

/* The race's other record tables: the sub table the info window checks, and the table of
   records (three columns per row) that the info window lists. */
/* A car's record (its map position and the like). */
struct CarObj {
    char m0[76];
    int m76;
    int m80;
    char m84[16];
    int m100;
    char m104[40];
    float x;
    char m148[4];
    float z;
};
struct InfoSub {
    /* The kind is 1 or 2 (each tested on its own, not as one range). */
    bool Boosting()
    {
        if (m2108 == 1)
            return true;
        if (m2108 == 2)
            return true;
        return false;
    }

    char m0[144];
    float x;
    char m148[4];
    float z;
    char m156[1952];
    int m2108;
    char m2112[100];
    int m2212;
    char m2216[7836];
    int m10052;
};
struct Records {
    int a[297];
    int b[297];
    int m2376, m2380, m2384, m2388;
    char m2392[12];
    int m2404;
    char m2408[15600];
    int c[297];
};

/* The race object (only its clock is read here). */
struct RaceClock {
    int t;
    int m4;
    char m8[4];
    float lo, hi;
};
struct Race {
    char m0[136];
    RaceClock clk;
};
/* The race's overlay list (src/race/Race2DParts.cpp), which is the same object. */
namespace Fj {
class C2DList {
public:
    int IsCourseMirrored();
    int GetQualifyPosition();
    int GetRaceKind();
    void SetRecordsShown(int v);
};
}
#define OVERLAY(race) ((Fj::C2DList *)(race))
extern "C" void SetDiscScale(float s);

/* The sprite group the pieces draw with. */
struct Group;

/* A sprite colour. */
struct Rgba {
    int r, g, b, a;
};

/* A sprite corner: its position and texture coordinates. */
namespace Fj {
struct Corner {
    float x, y, u, v;
};
}
using Fj::Corner;

extern "C" void SpriteGroupSetCorners(Group *g, int sprite, Corner *c);
extern "C" void SpriteGroupSetRect(Group *g, int sprite, Rgba c);
extern "C" void SpriteGroupShow(Group *g, int sprite, unsigned char on);
extern "C" void SpriteGroupSetWindow(Group *g, int sprite, int x0, int y0, int x1, int y1);
extern "C" void SpriteGroupMove(Group *g, int sprite, float x, float y);
extern "C" void SpriteGroupMoveTo(Group *g, int sprite, float x, float y);
extern "C" void SpriteGroupSetColor(Group *g, int sprite, float r, float gr, float b, float a);
extern "C" void SpriteGroupSetMode1(Group *g, int sprite);
extern "C" void SpriteGroupSetMode2(Group *g, int sprite);

/* The digit sprites' texture rectangles (the ten digits, then the plus and minus signs), and
   the two digit colours (white, red). */
extern const Rgba g_infoDigitRects[];
extern const Rgba g_bigDigitRects[];
extern const Rgba g_bigDigitRectsAlt[];
extern const Rgba g_smallDigitRects[];
extern const float g_digitTints[][4];
extern const float g_commentRects[][4];   /* the race info comments' texture rectangles */

/* The info window's panel textures: for each of four panel kinds the rectangle (u, v, width,
   height) on the texture. */
extern float g_nameTagRects[][4];

/* The sprite set names. */
extern const char *g_spriteSetCourse;
extern const char *g_spriteSetTimeLimit;
extern const char *g_spriteSetLapTime;
extern const char *g_spriteSetNitro;
extern const char *g_spriteSetTotalTime;
extern const char *g_spriteSetRecordTime;
extern const char *g_spriteSetPosition;
extern const char *g_spriteSetFlag;
extern const char *g_spriteSetRaceInfo;
extern const char *g_spriteSetRaceStart;
extern const char *g_spriteSetRaceFinish;
extern const char *g_spriteSetInfoWindow;
extern const char *g_spriteSetAllTime;

namespace Fj {

class C2DDecorationBase {
public:
    virtual ~C2DDecorationBase() {}
    virtual int PieceKind() { return 0; }
    virtual int SpriteCount() { return 0; }
    virtual int SpriteHandle(int i) { return 0; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw() = 0;
    virtual int StepPiece();
    virtual void DrawOverlay() {}
    virtual int *SpriteSlot(int i) { return 0; }
    virtual const char *SpriteSetName() { return 0; }
    virtual void SlideIn(float t) {}
    void ShowAllSprites(unsigned char on);
    void SplitTime(int t, int *min, int *sec, int *ms);
    void MakeCorners(Corner *c, const Corner *r);
    int AllocSprites();

    /* Shows or hides one sprite. */
    void Show(int i, unsigned char on)
    {
        Group *g = group;

        SpriteGroupShow(g, SpriteHandle(i), on);
    }
    /* Sets one sprite's alpha, at full brightness. */
    void Fade(int i, float t)
    {
        Group *g = group;

        SpriteGroupSetColor(g, SpriteHandle(i), 1.0f, 1.0f, 1.0f, t);
    }
    /* Sets one sprite's grey level and alpha. */
    void Tint(int i, float grey, float a)
    {
        Group *g = group;

        SpriteGroupSetColor(g, SpriteHandle(i), grey, grey, grey, a);
    }
    /* Moves one sprite. */
    void Move(int i, float x, float y)
    {
        Group *g = group;

        SpriteGroupMove(g, SpriteHandle(i), x, y);
    }
    /* The start animation has not finished. */
    bool Starting() { return state < 3; }

    Race *race;
    Group *group;
    unsigned char on;
    int state;
    int start;
};

/* A course's map: its rotation in degrees, the world units per map pixel, the world centre,
   and the map's centre on the sprite. */
struct MapInfo {
    float rot;
    float scale;
    float cx, cy;
    float mx, my;
};

/* The parts every piece adds: its type number, how many sprites it shows, where it keeps
   their handles and the name of its sprite set. */
#define PIECE(TYPE, COUNT, NAME)                                      \
    virtual int PieceKind() { return TYPE; }                           \
    virtual int SpriteCount() { return COUNT; }                          \
    virtual int SpriteHandle(int i) { return *SpriteSlot(i); }              \
    virtual int *SpriteSlot(int i) { return &sprite[i]; }               \
    virtual const char *SpriteSetName() { return NAME; }

class C2DCourseMap : public C2DDecorationBase {
public:
    virtual int PieceKind() = 0;
    virtual int SpriteCount() { return 10; }
    virtual int SpriteHandle(int i) { return *SpriteSlot(i); }
    virtual int BindPiece(Group *group, Race *race) = 0;
    virtual int Draw() = 0;
    virtual int StepPiece() = 0;
    virtual int *SpriteSlot(int i) { return &sprite[i]; }
    virtual const char *SpriteSetName() { return g_spriteSetCourse; }
    virtual void SlideIn(float t);
    void WorldToMap(float x, float z, float *outX, float *outY);
    void PlaceMapSprite();
    void PlaceMarker(int s, int rect, unsigned char on, float x, float y);
    int FindCourse();

    int flip;
    int course;
    int sprite[10];
};

class C2DCourseMapNormal : public C2DCourseMap {
public:
    virtual int PieceKind() { return 1; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();

    unsigned char blink;
};

class C2DCourseMapWbattle : public C2DCourseMap {
public:
    virtual int PieceKind() { return 2; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
};

class C2DTimeLimit : public C2DDecorationBase {
public:
    PIECE(3, 1, g_spriteSetTimeLimit)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();

    int sprite[1];
    unsigned char shown;
};

class C2DLapTime : public C2DDecorationBase {
public:
    PIECE(4, 1, g_spriteSetLapTime)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void SlideIn(float t);

    int sprite[1];
};

class C2DNitro : public C2DDecorationBase {
public:
    PIECE(5, 9, g_spriteSetNitro)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void SlideIn(float t);
    void ShowStock(int i, float x, float y, float z);

    int sprite[9];
    int m60[3];
};

class C2DTotalTime : public C2DDecorationBase {
public:
    PIECE(6, 1, g_spriteSetTotalTime)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void SlideIn(float t);

    int sprite[1];
};

class C2DRecordTime : public C2DDecorationBase {
public:
    PIECE(7, 1, g_spriteSetRecordTime)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void SlideIn(float t);

    int sprite[1];
};

class C2DPosition : public C2DDecorationBase {
public:
    PIECE(8, 6, g_spriteSetPosition)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void SlideIn(float t);
    void ShowPosition(int n, int of, int m);

    int sprite[6];
};

class C2DPositionTour : public C2DPosition {
public:
    virtual int PieceKind() { return 9; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
};

class C2DLap : public C2DPosition {
public:
    virtual int PieceKind() { return 10; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    void ShowLapCount(int n, int of, float x);
};

class C2DFlag : public C2DDecorationBase {
public:
    PIECE(11, 1, g_spriteSetFlag)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();

    int sprite[1];
    int m28;
};

class C2DRaceInfo : public C2DDecorationBase {
public:
    PIECE(12, 1, g_spriteSetRaceInfo)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    void ShowComment(int kind);

    int sprite[1];
    unsigned char shown;
};

class C2DRaceInfoStart : public C2DDecorationBase {
public:
    PIECE(13, 4, g_spriteSetRaceStart)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();

    int sprite[4];
};

class C2DRaceInfoFinish : public C2DDecorationBase {
public:
    PIECE(14, 1, g_spriteSetRaceFinish)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();

    int sprite[1];
};

class C2DInfoWin : public C2DDecorationBase {
public:
    PIECE(15, 30, g_spriteSetInfoWindow)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();

    void ScrollStrip(float x, float y);
    void PlacePanel(float x, float y, int sprite, int n);
    void ShowNameTag(float x, float y, int a, int b);
    void ShowTime(int slot, int value, float *p, int flag);

    int sprite[30];
    int scroll;
    int step;
    int lastTick;
    int elapsed;
    int lap;
    int split;
    int time;
    int rivalTime;
    int changed;
    int layout;
    bool placeShown;
    int lastTime;
    int bestSplit[3];
    int firstChanged;
    float panel0X, panel0Y, panel1X, panel1Y;
};

class C2DAllTime : public C2DDecorationBase {
public:
    PIECE(23, 54, g_spriteSetAllTime)
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void SlideIn(float t);
    void ShowRow(int row, int mn, int sc, int ms, int color, unsigned char show);

    int sprite[54];
    int m240;
    int m244;
    unsigned char m248;
    int m252;
    int m256;
    int m260[3];
};

}

using namespace Fj;

/* Fades and moves a sprite by an expression (evaluated after the sprite is looked up). */
#define FADE(i, a)                                           \
    {                                                        \
        Group *g_ = group;                                   \
        SpriteGroupSetColor(g_, SpriteHandle(i), 1.0f, 1.0f, 1.0f, a);      \
    }
#define MOVE(i, x, y)                                        \
    {                                                        \
        Group *g_ = group;                                   \
        SpriteGroupMove(g_, SpriteHandle(i), x, y);                     \
    }

/* Colours a sprite of a time row by the row of the colour table. */
#define TCOLOR(i, c)                                                       \
    {                                                                      \
        Group *g_ = group;                                                 \
        SpriteGroupSetColor(g_, SpriteHandle(i), g_digitTints[c][0], g_digitTints[c][1],          \
                 g_digitTints[c][2], g_digitTints[c][3]);                          \
    }

/* Sets the texture rectangle of a sprite. */
#define RECT(i, r)                                           \
    {                                                        \
        Group *g_ = group;                                   \
        SpriteGroupSetRect(g_, SpriteHandle(i), r);                        \
    }

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* The course maps, by course. */
extern const MapInfo g_courseMaps[];

/* @draft 0x101f7c us C2DCourseMap10WorldToMap
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Turns a world position into a position on the course map: scales it to map
   pixels around the course's centre, turns it by the course's map rotation (mirrored when the
   course runs reversed) and offsets it to the map's centre on the sprite.
   Remaining difference: the order of the scale and rotation arithmetic and its registers
   (8 bytes longer here); the sine and cosine and the stores agree.
   2026-11-16 cycle: retail computes mx + 375, my + 2 and loads 8.0 in the block before the
   flip test (only the two adds, two subs and stores are in the join block), and evaluates
   cx - mx before the scale muls. Tried `float ox = m->mx + 375.0f, oy = m->my + 2.0f;` before
   the if: 65 words (mx/my reloaded, 268 bytes); restored. Next lead: the whole expression
   before the test, e.g. the flip as a conditional inside one expression. */
void C2DCourseMap::WorldToMap(float x, float z, float *outX, float *outY)
{
    const MapInfo *m = &g_courseMaps[course];
    float ox = 375.0f, oy = 2.0f;
    float k = 1.0f / m->scale;
    float a = m->rot * 0.017453292f * 0.63661975f;
    float cx = m->cx, mx = m->mx;
    float cy = m->cy, my = m->my;
    float s, c, u, v, px, py, half;

    x = x * k + (cx - mx);
    z = z * k + (cy - my);
    s = VSin(a);
    c = VCos(a);
    u = x * c - z * s;
    v = x * s + z * c;
    px = mx + ox;
    py = my + oy;
    half = 8.0f;
    if (flip)
        u = -u;
    *outX = px + u - half;
    *outY = py + v - half;
}

/* @draft 0x10207c us _ZN2Fj12C2DCourseMap14PlaceMapSpriteEv
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Places the map sprite: 104 pixels square at the course's map centre, its
   texture mirrored when the course runs reversed.
   Remaining difference: the corner stores' order and registers.
   2026-11-16 (30 -> 28 words): mx read before my in source gives retail's my-then-mx loads
   around the IsCourseMirrored call (the second load fills the delay slot). Still differing: retail
   keeps my live in f20 and computes -my into f1 (ours negates f20 in place), adds mx+375 and
   my+2 first, and stores 44 56 24 60 (104.0) / 0 4 16 36 / 32 20 48 52 / zeros 40 8 28 12. */
void C2DCourseMap::PlaceMapSprite()
{
    const MapInfo *m = &g_courseMaps[course];
    float mx = m->mx;
    float my = m->my;
    Corner c[4];
    float px, py, x0, x1, y0, y1;

    flip = OVERLAY(race)->IsCourseMirrored();
    px = mx + 375.0f;
    py = my + 2.0f;
    x1 = 104.0f - mx;
    x0 = -mx;
    y1 = 104.0f - my;
    y0 = -my;
    if (flip) {
        x1 = -x1;
        x0 = mx;
    }
    x1 = px + x1;
    y1 = py + y1;
    x0 = px + x0;
    y0 = py + y0;
    c[0].x = c[2].x = x0;
    c[0].y = c[1].y = y0;
    c[1].x = c[3].x = x1;
    c[2].y = c[3].y = y1;
    c[1].u = c[3].u = 104.0f;
    c[2].v = c[3].v = 104.0f;
    c[0].u = c[2].u = 0.0f;
    c[0].v = c[1].v = 0.0f;
    {
        Group *g = group;

        SpriteGroupSetCorners(g, SpriteHandle(0), c);
    }
}

/* The map markers' texture rectangles. */
extern Corner g_markerRects[];

/* @draft 0x102190 us C2DCourseMap11PlaceMarker
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Places a car marker sprite at a map position with one of the marker texture
   rectangles, and shows or hides it.
   2026-11-16 (27 -> 4 words): the corners written as 0x104620's chained pairs, in its statement
   order (x, y, x+u, y+v, u0, v0, u1, v1), give retail's loads and store order exactly: sched1
   issues the stores whose value dies first, then the rest by luid. Remaining difference (4
   words): retail keeps this in s2 and the sprite s in s1 (ours swapped).
   2026-11-16 second cycle, diagnosed (no change made): global-alloc priority. lreg: this
   (pseudo 181) 3 refs over 25 insns, s (182) 2 refs over 18 insns, so this is allocated first
   and gets s1. s has only 2 refs because the first SpriteGroupSetCorners call reads the incoming a1
   directly. Retail needs s ahead of this: a 3rd ref of s or a shorter/longer life; no source
   shape for that found yet. */
void C2DCourseMap::PlaceMarker(int s, int rect, unsigned char show, float x, float y)
{
    const Corner *r = &g_markerRects[rect];
    Corner c[4];

    c[0].x = c[2].x = x;
    c[0].y = c[1].y = y;
    c[1].x = c[3].x = x + r->u;
    c[2].y = c[3].y = y + r->v;
    c[0].u = c[2].u = r->x;
    c[0].v = c[1].v = r->y;
    c[1].u = c[3].u = r->x + r->u;
    c[2].v = c[3].v = r->y + r->v;
    SpriteGroupSetCorners(group, s, c);
    SpriteGroupShow(group, s, show);
}

/* @implements 0x102254 us C2DCourseMap10FindCourse
   WHAT IT DOES: Finds the race's course among the 25 course names and keeps its number for
   the map; returns 1 when found, 0 (printing a debug message) when not or outside a race. */
int C2DCourseMap::FindCourse()
{
    const char *names[25] = {
        "Mountain_N",    "Mountain_R",    "Advanced_N",     "Advanced_R",     "OverPassCity_N",
        "OverPassCity_R", "HeavenAndHell_N", "HeavenAndHell_R", "Short_N",       "Short_R",
        "City_N",        "City_R",        "Plateau_N",      "Plateau_R",      "Novice_N",
        "Novice_R",      "LakeSideGate_N", "LakeSideGate_R", "WonderHill_N",   "WonderHill_R",
        "Long_N",        "Long_R",        "Town_N",         "Town_R",         "Test_Course",
    };
    const char *name;
    int i;

    course = 0;
    if (!g_raceInfo)
        return 0;
    name = g_raceInfo->course;
    for (i = 0; i < 25; i++) {
        if (!strcmp(name, names[i])) {
            course = i;
            return 1;
        }
    }
    iprintf("### E:Race2d:: No Course Name ...%s \n", name);
    return 0;
}

/* @implements 0x102334 us C2DCourseMap7SlideIn
   WHAT IT DOES: Fades all ten map sprites by the start animation. */
void C2DCourseMap::SlideIn(float t)
{
    Fade(0, t);
    Fade(1, t);
    Fade(2, t);
    Fade(3, t);
    Fade(4, t);
    Fade(5, t);
    Fade(6, t);
    Fade(7, t);
    Fade(8, t);
    Fade(9, t);
}

/* @implements 0x10257c us C2DCourseMapNormal9BindPiece
   WHAT IT DOES: Sets the normal course map up: hides the nine car markers, finds the course
   and places the map. */
int C2DCourseMapNormal::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    Show(1, 0);
    Show(2, 0);
    Show(3, 0);
    Show(4, 0);
    Show(5, 0);
    Show(6, 0);
    Show(7, 0);
    Show(8, 0);
    Show(9, 0);
    FindCourse();
    PlaceMapSprite();
    blink = 0;
    return 1;
}

/* @implements 0x102728 us C2DCourseMapNormal4Draw
   WHAT IT DOES: Nothing to draw here (the sprites draw themselves); returns 1. */
int C2DCourseMapNormal::Draw()
{
    return 1;
}

/* @draft 0x102730 us C2DCourseMapNormal9StepPiece
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Updates the normal course map: places the first car's marker (sprite 1, texture
   rectangle 0) at the car's map position; once the race has started (blink) and with two
   or more cars, places the second car's marker (sprite 8): in kind 2 races it is rectangle 1
   and hidden unless that car is set and the race flags it, then blinking with the race
   clock, in other races rectangle 2, shown. Returns 0.
   Remaining difference: not compared in detail; the transcription is complete.
   2026-11-16 diagnosis (no edit): the code and the block layout agree; the 109 words are a
   register shift: retail keeps %hi(g_raceInfo) in s2 for the whole function (saving s0, s1, s2;
   ra at 28) and s in s1, so the kind-2 branch reads lw 32044(s2). Ours holds the %hi in s1
   only up to the second WorldToMap and re-forms it with lui in the kind-2 branch, saving one
   register fewer. Which pass ends the %hi pseudo's life early (CSE path following past the
   GetRaceKind test vs gcse) is not yet determined.
   Determined (w82, -da 09.cse/11.gcse): cse1's path stops at the `blink` join (label with two
   uses), so the `cars < 2` block forms its own %hi (reg 216), which cse then carries into the
   kind-2 block. GCSE's PRE finds that %hi redundant (reaching reg 261, set from the entry
   %hi), but CPROP pass 2 turns the copy `216 = 261` back into `216 = %hi` (261 is a known
   constant), so the kind-2 block keeps a %hi of its own and reload re-forms it. Retail's
   kind-2 block uses the entry %hi, so no %hi was formed after the join there; retail's code
   has the same join, and the source behind the difference is not found. */
int C2DCourseMapNormal::StepPiece()
{
    float mx, my;
    int s;

    if (!C2DDecorationBase::StepPiece())
        return 0;
    WorldToMap(g_raceInfo->sub->x, g_raceInfo->sub->z, &mx, &my);
    PlaceMarker(SpriteHandle(1), 0, 1, mx, my);
    if (!blink && g_raceInfo->sub->m2212 >= 0)
        blink = 1;
    if (!blink)
        return 0;
    if (g_raceInfo->cars < 2)
        return 0;
    WorldToMap(g_raceInfo->car->x, g_raceInfo->car->z, &mx, &my);
    s = SpriteHandle(8);
    if (OVERLAY(race)->GetRaceKind() != 2)
        PlaceMarker(s, 2, 1, mx, my);
    else if (g_raceInfo->car->m76 == 0 || g_raceInfo->m84 == 0)
        PlaceMarker(s, 1, 0, mx, my);
    else
        PlaceMarker(s, 1, ((unsigned)(race->clk.t / 50) >> 3 ^ 1) & 1, mx, my);
    return 0;
}

/* @implements 0x1028f0 us C2DCourseMapWbattle9BindPiece
   WHAT IT DOES: Sets the wireless battle course map up: hides the nine car markers, finds the
   course and places the map. */
int C2DCourseMapWbattle::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    Show(1, 0);
    Show(2, 0);
    Show(3, 0);
    Show(4, 0);
    Show(5, 0);
    Show(6, 0);
    Show(7, 0);
    Show(8, 0);
    Show(9, 0);
    FindCourse();
    PlaceMapSprite();
    return 1;
}

/* @implements 0x102a98 us C2DCourseMapWbattle4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DCourseMapWbattle::Draw()
{
    return 1;
}

/* @draft 0x102aa0 us C2DCourseMapWbattle9StepPiece
   WHAT IT DOES: The wireless battle map's step: hides the nine car markers, then places a
   marker for every car of the race's list: the player's (flag bit 0) with marker 9, the other
   cars that are running with markers 8 downwards, each in its colour rectangle (its index plus 3
   or plus 11). Returns 0.
   Remaining difference (24 words): register choice in the first loop (retail: this s2, group
   s1, counter s0) and the order of the marker call's argument loads. Separate loop variables
   for the two loops took it from 44 to 24. Diagnosed 2026-11-16 (lreg/greg dumps, no source
   change made): the inlined Show's `g` (pseudo 193) lives only in the loop body's block, so
   local-alloc gives it s0 before global-alloc sees the counter i (183), which then takes s1;
   retail has the counter in s0 and g in s1, so in retail g is not block-local (or the counter
   is allocated first). In the marker calls the g_raceInfo pseudo gets a0 here, v0 in retail,
   and the m100 load goes straight to a2 (retail loads it to v1/v0, then addiu a2). */
int C2DCourseMapWbattle::StepPiece()
{
    float m[2];
    int i, j, k, n;

    if (!C2DDecorationBase::StepPiece())
        return 0;
    k = 0;
    for (i = 0; i < 9; i++)
        Show(i + 1, 0);
    n = g_raceInfo->nlist;
    for (j = 0; j < n; j++) {
        CarObj *c = g_raceInfo->list[j];

        if (!c)
            continue;
        if (c->m80 & 1) {
            WorldToMap(c->x, c->z, &m[0], &m[1]);
            PlaceMarker(SpriteHandle(9), g_raceInfo->list[j]->m100 + 3, 1, m[0], m[1]);
        } else if (c->m76) {
            WorldToMap(c->x, c->z, &m[0], &m[1]);
            PlaceMarker(SpriteHandle(8 - k++), g_raceInfo->list[j]->m100 + 11, 1, m[0], m[1]);
        }
    }
    return 0;
}

/* @implements 0x102c5c us C2DTimeLimit9BindPiece
   WHAT IT DOES: Sets the time limit label up: hidden, at (0, 16). */
int C2DTimeLimit::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    Show(0, 0);
    {
        Group *gr = group;

        SpriteGroupMove(gr, SpriteHandle(0), 0.0f, 16.0f);
    }
    shown = 0;
    return 1;
}

/* @implements 0x102ce8 us C2DTimeLimit4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DTimeLimit::Draw()
{
    return 1;
}

/* @implements 0x102cf0 us C2DTimeLimit9StepPiece
   WHAT IT DOES: Runs the start animation, then shows the time limit label once the race's
   time left is under six minutes. Returns 0. */
int C2DTimeLimit::StepPiece()
{
    int min, sec, ms;

    if (!C2DDecorationBase::StepPiece())
        return 0;
    SplitTime(g_raceInfo->timeLeft, &min, &sec, &ms);
    if (min < 6 && !shown) {
        Show(0, 1);
        shown = 1;
    }
    return 0;
}

/* @implements 0x102d90 us C2DLapTime9BindPiece
   WHAT IT DOES: Sets the lap time label up. */
int C2DLapTime::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    return 1;
}

/* @implements 0x102db0 us C2DLapTime4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DLapTime::Draw()
{
    return 1;
}

/* @implements 0x102db8 us C2DLapTime9StepPiece
   WHAT IT DOES: Runs the start animation. Returns 0. */
int C2DLapTime::StepPiece()
{
    C2DDecorationBase::StepPiece();
    return 0;
}

/* @implements 0x102dd8 us C2DLapTime7SlideIn
   WHAT IT DOES: Fades the label in with the start animation. */
void C2DLapTime::SlideIn(float t)
{
    Fade(0, t);
}

/* @draft 0x102e34 us C2DNitro9BindPiece
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Sets the nitro gauge up: its three bars empty, nothing counted.
   Remaining difference (4 words): for the first bar retail sets the three float arguments
   before this; here this comes first.
   2026-11-16 cycle (no source change): the order is fixed at expand, not by a scheduler tie:
   sched1 gives each f12/f13/f14 move an output dependence on the a0 move (insns 24 -> 26..28),
   so the arg moves keep emission order (this, a1, floats). Retail emitted the floats before
   this for the first call only; the 2nd/3rd calls match, so the first call's source form
   differs (not found; z declared before the base call as here). */
int C2DNitro::BindPiece(Group *g, Race *r)
{
    float z = 0;

    C2DDecorationBase::BindPiece(g, r);
    ShowStock(0, z, z, z);
    ShowStock(1, z, z, z);
    ShowStock(2, z, z, z);
    m60[2] = 0;
    m60[1] = 0;
    m60[0] = 0;
    return 1;
}

/* @implements 0x102ebc us C2DNitro4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DNitro::Draw()
{
    return 1;
}

/* @draft 0x102ec4 us C2DNitro9StepPiece
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Steps the nitro gauge. During the start animation it places the three bars
   (ShowStock) from the race's nitro levels (scaled by one hundredth) and clears the race's
   word at +140. After it, each bar starts a refill state (m60[i] = 1) when its level reaches
   100; when the race flags a boost on bar i (kind 1 or 2 and i the selected bar) the bar is
   set to state 2 with a random shake offset (0 to 5, minus 2), and a state 2 bar otherwise
   returns to 0; then the bars are placed with their shake offsets and an alpha taken from
   the race (the second value when a boost began, else the first). Returns 0.
   Remaining difference: about 40 percent of the words; the test of the boost kind (1 or 2) is
   merged into one range test here, retail compares the two kinds one after the other.
   2026-11-16 diagnosis (no edit): retail is lw 2108; beql ==1 (s6) ; beql ==2 (s3), both to
   the m10052 test, with m10052 loaded in both delay slots. fold_range_test turns any
   `k == 1 || k == 2` into (k-1) < 2u, and a switch with case 1: case 2: is merged into the
   same range by the case-node merge, so the source must test the kinds in separate
   conditions (not one || expression; handbook: 0x008244); the exact shape is not derived yet. The s4/s5/s6/s7
   renumbering follows from the extra constant 2 register (s3) retail keeps. */
int C2DNitro::StepPiece()
{
    int i;

    if (!C2DDecorationBase::StepPiece())
        return 0;
    if (Starting()) {
        for (i = 0; i < 3; i++)
            ShowStock(i, g_raceInfo->nitro[i] * 0.01f, 0.0f, 0.0f);
        race->clk.m4 = 0;
        return 0;
    }
    float a[3] = { 0.0f, 0.0f, 0.0f };
    float b[3] = { 0.0f, 0.0f, 0.0f };
    int boost = 0;
    RaceClock *clk = &race->clk;
    float lo = clk->lo;
    float hi = clk->hi;

    for (i = 0; i < 3; i++) {
        if (m60[i] == 0) {
            if (g_raceInfo->nitro[i] >= 100.0f)
                m60[i] = 1;
        } else if (g_raceInfo->sub->Boosting() && i == g_raceInfo->sub->m10052) {
            m60[i] = 2;
            boost = 1;
            a[i] = rand() % 6 + -2.0f;
        } else if (m60[i] == 2) {
            m60[i] = 0;
        }
    }
    for (i = 0; i < 3; i++) {
        if (m60[i])
            b[i] = boost ? hi : lo;
        ShowStock(i, g_raceInfo->nitro[i] * 0.01f, b[i], a[i]);
    }
    return 0;
}

/* @draft 0x103138 us C2DNitro9ShowStock
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Places the three sprites of one nitro gauge bar (bar i, three bars across 35
   pixels apart from x 6, y at 139 plus an offset): the first sprite is drawn scaled by the
   bar's fill (70 percent size, the width scaled by it too), the other two at 70 percent
   size and fixed width, each from the bar's texture and placement table; then the last
   sprite is given the bar's alpha.
   Remaining difference: the order of the corner stores of each quad (the values and the loop agree).
   2026-11-16 (60 -> 55 words): the first quad now writes x1/y1 inline after the u/v pairs, with
   `c[1].u = c[3].u`, `c[1].x = c[3].x`, `c[2].y = c[3].y`: sched1 issues the stores whose value
   dies first (retail 120 112 132, now matched), then the rest by ready time and luid. Next step
   (derived, not tried): retail's remaining order is zeros (124 104 136 108), 152, 156 140, then
   the x0 pair 128 96 and y0 pair 116 100, so the x0/y0 pair statements come after the u/v ones
   in the first quad; the zero order 124 104 136 108 is not yet explained. The loop quads
   (k = 1, 2) differ the same way and were not touched. */
void C2DNitro::ShowStock(int i, float scale, float alpha, float dy)
{
    int idx[9] = { 3, 4, 5, 7, 8, 6, 0, 1, 2 };
    float tbl[3][4] = {
        { 0.0f, 0.0f, 48.0f, 23.0f },
        { -3.0f, 0.0f, 54.0f, 23.0f },
        { -20.0f, -15.0f, 88.0f, 54.0f },
    };
    Corner c[3][4];
    float left = 6.0f, top = 139.0f, size = 0.7f;
    float x = i * 35.0f + left;
    float y = dy + top;
    float x0, y0, x1, y1;
    int k;

    x0 = x + tbl[0][0] * size;
    y0 = y + tbl[0][1] * size;
    x1 = x0 + tbl[0][2] * size * scale;
    y1 = y0 + tbl[0][3] * size;
    c[0][0].u = c[0][1].v = 0.0f;
    c[0][0].v = c[0][2].u = 0.0f;
    c[0][1].u = c[0][3].u = tbl[0][2] * scale;
    c[0][2].v = c[0][3].v = tbl[0][3];
    c[0][0].x = c[0][2].x = x0;
    c[0][0].y = c[0][1].y = y0;
    c[0][1].x = c[0][3].x = x1;
    c[0][2].y = c[0][3].y = y1;
    {
        Group *g = group;

        SpriteGroupSetCorners(g, SpriteHandle(idx[i]), c[0]);
    }
    for (k = 1; k < 3; k++) {
        y0 = y + tbl[k][1] * size;
        x0 = x + tbl[k][0] * size;
        c[k][0].u = c[k][1].v = 0.0f;
        c[k][0].v = c[k][2].u = 0.0f;
        c[k][3].u = c[k][1].u = tbl[k][2];
        c[k][3].v = c[k][2].v = tbl[k][3];
        c[k][0].y = c[k][1].y = y0;
        c[k][0].x = c[k][2].x = x0;
        c[k][1].x = c[k][3].x = x0 + tbl[k][2] * size;
        c[k][3].y = c[k][2].y = y0 + tbl[k][3] * size;
        {
            Group *g = group;

            SpriteGroupSetCorners(g, SpriteHandle(idx[i + 3 * k]), c[k]);
        }
    }
    {
        Group *g = group;

        SpriteGroupSetColor(g, SpriteHandle(idx[i + 6]), 1.0f, 1.0f, 1.0f, alpha);
    }
}

/* @implements 0x103438 us C2DNitro7SlideIn
   WHAT IT DOES: Fades the nitro gauge's frame and bar sprites (3 to 8) to alpha t. */
void C2DNitro::SlideIn(float t)
{
    Fade(3, t);
    Fade(4, t);
    Fade(5, t);
    Fade(7, t);
    Fade(8, t);
    Fade(6, t);
}

/* @implements 0x1035b0 us C2DTotalTime9BindPiece
   WHAT IT DOES: Sets the total time label up. */
int C2DTotalTime::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    return 1;
}

/* @implements 0x1035d0 us C2DTotalTime4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DTotalTime::Draw()
{
    return 1;
}

/* @implements 0x1035d8 us C2DTotalTime9StepPiece
   WHAT IT DOES: Runs the start animation. Returns 0. */
int C2DTotalTime::StepPiece()
{
    C2DDecorationBase::StepPiece();
    return 0;
}

/* @implements 0x1035f8 us C2DTotalTime7SlideIn
   WHAT IT DOES: Fades the label in with the start animation. */
void C2DTotalTime::SlideIn(float t)
{
    Fade(0, t);
}

/* @implements 0x103654 us C2DRecordTime9BindPiece
   WHAT IT DOES: Sets the lap record label up. */
int C2DRecordTime::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    return 1;
}

/* @implements 0x103674 us C2DRecordTime4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DRecordTime::Draw()
{
    return 1;
}

/* @implements 0x10367c us C2DRecordTime9StepPiece
   WHAT IT DOES: Runs the start animation. Returns 0. */
int C2DRecordTime::StepPiece()
{
    C2DDecorationBase::StepPiece();
    return 0;
}

/* @implements 0x10369c us C2DRecordTime7SlideIn
   WHAT IT DOES: Fades the label in with the start animation. */
void C2DRecordTime::SlideIn(float t)
{
    Fade(0, t);
}


/* @implements 0x1037b0 us C2DPosition4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DPosition::Draw()
{
    return 1;
}

/* @implements 0x1037b8 us C2DPosition9StepPiece
   WHAT IT DOES: Runs the start animation, and once it is done shows the player's position
   out of the number of cars. Returns 0. */
int C2DPosition::StepPiece()
{
    if (C2DDecorationBase::StepPiece() && !Starting())
        ShowPosition(g_raceInfo->position + 1, g_raceInfo->cars, 0);
    return 0;
}

/* @implements 0x103820 us C2DPosition12ShowPosition
   WHAT IT DOES: Shows the position as sprites: the player's place n (two digits, the tens sprite
   hidden when zero, the units one pulled left by 10) and the number of cars of (two digits,
   the tens sprite hidden when zero, the units one pulled left by 6), each digit with its
   texture rectangle (the place from a second table when m is set). */
void C2DPosition::ShowPosition(int n, int of, int m)
{
    int tens;
    int units;

    n %= 100;
    of %= 100;
    tens = n / 10;
    units = n % 10;
    if (tens == 0) {
        Show(4, 0);
        MOVE(5, -10.0f, 0.0f);
    } else {
        Show(4, 1);
        MOVE(5, 0.0f, 0.0f);
    }
    if (m == 0) {
        RECT(4, g_bigDigitRects[tens]);
        RECT(5, g_bigDigitRects[units]);
    } else {
        RECT(4, g_bigDigitRectsAlt[units]);
        RECT(5, g_bigDigitRectsAlt[units]);
    }
    tens = of / 10;
    units = of % 10;
    if (tens == 0) {
        Show(2, 0);
        MOVE(3, -6.0f, 0.0f);
    } else {
        Show(2, 1);
        MOVE(3, 0.0f, 0.0f);
    }
    RECT(2, g_smallDigitRects[tens]);
    RECT(3, g_smallDigitRects[units]);
}

/* @implements 0x103e9c us C2DPositionTour4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DPositionTour::Draw()
{
    return 1;
}

/* @draft 0x103ea4 us C2DPositionTour9StepPiece
   WHAT IT DOES: Once the start animation is over, shows the tour position: while the player
   is behind the lap count of the leader (0x0f6420) the two ring sprites pulse with the clock's
   low phase and the position blinks; otherwise they are plain white. Returns 0.
   Remaining difference: retail keeps 0.5 in two saved FPRs (f20 and a copy in f22, used for
   the add) and 1.0 in f21 in the pulse arm (frame +4 bytes, one more saved FPR); here the
   copy is folded away (416 bytes against 436).
   2026-11-16 cycle: retail's mul writes b's own register (mul.s f20,f0,f20) and the add reads the
   copy in f22, so b is overwritten before the 0.5 is re-read: the copy is live because b dies at
   the mul. Tried `float half = b;` hoisted before the if: identical output (CSE still folds the
   copy into b). Untried: writing the update as two statements (b *= clk.lo; b += half;). */
int C2DPositionTour::StepPiece()
{
    if (!C2DDecorationBase::StepPiece())
        return 0;
    if (Starting())
        return 0;
    int blink = 0;
    float b = 0.5f;

    if (g_raceInfo->position < OVERLAY(race)->GetQualifyPosition()) {
        float half = b;

        b = race->clk.lo * b;
        b += half;
        blink = 1;
        Tint(4, b, 1.0f);
        Tint(5, b, 1.0f);
    } else {
        Tint(4, 1.0f, 1.0f);
        Tint(5, 1.0f, 1.0f);
    }
    ShowPosition(g_raceInfo->position + 1, g_raceInfo->cars, blink);
    return 0;
}

/* @implements 0x104114 us C2DLap4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DLap::Draw()
{
    return 1;
}

/* @implements 0x10411c us C2DLap9StepPiece
   WHAT IT DOES: Runs the start animation, and once it is done shows the lap (at most the
   last) out of the race's laps. Returns 0. */
int C2DLap::StepPiece()
{
    if (C2DDecorationBase::StepPiece() && !Starting()) {
        int lap = g_raceInfo->lap + 1;

        if (lap > g_raceInfo->laps)
            lap = g_raceInfo->laps;
        ShowLapCount(lap, g_raceInfo->laps, -20.0f);
    }
    return 0;
}

/* @draft 0x104184 us _ZN2Fj6C2DLap12ShowLapCountEiif
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Shows the lap counter as sprites at a horizontal position: the label sprites
   (0 and 1) placed at the position (the first one 40 pixels right of it), the tens sprite (4)
   hidden, the lap digit (sprite 5, 10 pixels left) with its texture rectangle and the number
   of laps digit (sprite 3, 6 further left) with its rectangle, the second tens sprite (2)
   hidden.
   2026-11-16 cycle: retail calls SpriteHandle(5) and SpriteHandle(3) once each (v0 kept in s1 for both
   the rectangle and the move, group re-read after the call): written so, 704 -> 656 bytes
   (retail 668), 171 -> 161 words.
   Remaining difference: retail computes x + 40 before the first SpriteHandle(0) call and holds it
   in a third saved FPR (f20; x in f21, y in f22, frame saves f20-f22); here x + 40 is formed
   after the call, so only two FPRs are saved (12 bytes short). Untried: a local
   `float x40 = x + 40.0f;` ahead of the first MOVE. */
void C2DLap::ShowLapCount(int n, int of, float x)
{
    float y = 0.0f;
    int digit;
    int s;

    n %= 10;
    of %= 10;
    Move(0, x + 40.0f, y);
    Move(1, x, y);
    Show(4, 0);
    digit = n % 10;
    s = SpriteHandle(5);
    SpriteGroupSetRect(group, s, g_bigDigitRects[digit]);
    SpriteGroupMove(group, s, x + -10.0f, y);
    Show(2, 0);
    digit = of % 10;
    s = SpriteHandle(3);
    SpriteGroupSetRect(group, s, g_smallDigitRects[digit]);
    x += -6.0f;
    SpriteGroupMove(group, s, x, y);
}

/* @implements 0x104420 us C2DFlag9BindPiece
   WHAT IT DOES: Sets the flag up hidden. */
int C2DFlag::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    Show(0, 0);
    m28 = 0;
    return 1;
}

/* @implements 0x10447c us C2DFlag4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DFlag::Draw()
{
    return 1;
}

/* @implements 0x104484 us C2DFlag9StepPiece
   WHAT IT DOES: Nothing (the flag has no start animation); returns 0. */
int C2DFlag::StepPiece()
{
    return 0;
}

/* @implements 0x10448c us C2DRaceInfo9BindPiece
   WHAT IT DOES: Sets the race info comment up hidden, on the first comment. */
int C2DRaceInfo::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    ShowComment(1);
    Show(0, 0);
    shown = 0;
    return 1;
}

/* @implements 0x1044f4 us C2DRaceInfo4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DRaceInfo::Draw()
{
    return 1;
}

/* @implements 0x1044fc us C2DRaceInfo9StepPiece
   WHAT IT DOES: The race info comment's step: picks the comment for the race state (the goal
   comments by result in mode 2, the mode 4 comment, or comment 1 while the +192 flag is set,
   blinking every 8 fiftieths of the clock) and shows or hides its sprite. Returns 0. */
int C2DRaceInfo::StepPiece()
{
    if (!C2DDecorationBase::StepPiece())
        return 0;
    RaceInfo *ri = g_raceInfo;
    if (ri->mode == 2) {
        if (ri->timeTrial == 0) {
            ShowComment(0);
        } else if (ri->timeTrial == 1) {
            if (ri->position == 0)
                ShowComment(3);
            else
                ShowComment(4);
        }
        shown = 1;
    } else if (ri->mode == 4) {
        ShowComment(2);
        shown = 1;
    } else if (ri->m192 != 0) {
        ShowComment(1);
        shown = (((unsigned)(race->clk.t / 50) >> 3) ^ 1) & 1;
    } else {
        shown = 0;
    }
    {
        Group *g = group;

        SpriteGroupShow(g, SpriteHandle(0), shown);
    }
    return 0;
}

/* @draft 0x104620 us _ZN2Fj11C2DRaceInfo11ShowCommentEi
   WHAT IT DOES: Places comment kind's sprite centred on the screen (240, 136): its size from
   the table row, its texture rectangle the strip row kind (28 pixels a row, 200 wide).
   Remaining difference (8 words, the head only): retail loads the 0.5 constant (its HI in
   v1) ahead of the two table reads, so the table row goes to a2; ours reads the table first
   with the row in v1. Store order solved 2026-11-16 (24 -> 8 words): sched1 ranks a store
   whose value dies first (INSN_REG_WEIGHT), the rest by luid, and `a = b = v` stores b first;
   retail's order gives the statements x, y, x+w, y+h, u 0, v0, u 200, v1 with x and y written
   c[0].x = c[2].x and c[0].y = c[1].y.
   2026-11-16 second cycle (8 -> 6 words): the head registers came from lreg after sched1 put
   the 0.5 constant's lui after the table-row sll/addu (its luid was later), so the row took v1.
   `float half = 0.5f;` declared before the table reads expands the constant load first: the row
   is now a2 and the HI v1, as in retail. Remaining (6 words): sched2 still issues the two table
   loads before the 0.5 load (retail: 0.5, +12, +8) and the 240/136 HI lui ahead of the sll. */
void C2DRaceInfo::ShowComment(int kind)
{
    Corner c[4];
    float half = 0.5f;
    float h = g_commentRects[kind][3];
    float w = g_commentRects[kind][2];
    float halfH = h * half;
    float halfW = w * half;
    float x = 240.0f - halfW;
    float y = 136.0f - halfH;
    float v0 = kind * 28;
    float v1 = kind * 28 + 28;

    c[0].x = c[2].x = x;
    c[0].y = c[1].y = y;
    c[1].x = c[3].x = x + w;
    c[2].y = c[3].y = y + h;
    c[0].u = c[2].u = 0.0f;
    c[0].v = c[1].v = v0;
    c[1].u = c[3].u = 200.0f;
    c[2].v = c[3].v = v1;
    {
        Group *g = group;

        SpriteGroupSetCorners(g, SpriteHandle(0), c);
    }
}

/* @implements 0x104714 us C2DRaceInfoStart9BindPiece
   WHAT IT DOES: Sets the start banner up with its four sprites hidden. */
int C2DRaceInfoStart::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    Show(0, 0);
    Show(1, 0);
    Show(2, 0);
    Show(3, 0);
    return 1;
}

/* @implements 0x1047e4 us C2DRaceInfoStart4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DRaceInfoStart::Draw()
{
    return 1;
}

/* @implements 0x1047ec us C2DRaceInfoStart9StepPiece
   WHAT IT DOES: Runs the start banner from the race clock (the milliseconds since the start,
   negative before it): in each 3000 millisecond step one sprite fades in while the one
   before it fades out and slides, so the count down numbers (sprites 3, 2, 1) follow each
   other from -10500 and the start sign (sprite 0) fades in from the start, then out and away
   by 4500, when it is hidden. Returns 0. */
int C2DRaceInfoStart::StepPiece()
{

    if (!C2DDecorationBase::StepPiece())
        return 0;
    if (g_raceInfo->clock > 0) {
        if ((float)g_raceInfo->clock < 3000.0f) {
            Show(1, 0);
            float f = (float)(g_raceInfo->clock - g_raceInfo->clock / 3000 * 3000);
            f /= 1500.0f;
            if (f >= 1.0f)
                f = 1.0f;
            Show(0, 1);
            FADE(0, f);
        } else if ((float)g_raceInfo->clock < 4500.0f) {
            float f = (float)(g_raceInfo->clock - g_raceInfo->clock / 3000 * 3000);
            f /= 1500.0f;
            if (f >= 1.0f)
                f = 1.0f;
            FADE(0, 1.0f - f);
            MOVE(0, 0.0f, -(f * 16.0f));
        } else if ((float)g_raceInfo->clock >= 4500.0f) {
            Show(0, 0);
        }
    } else if ((float)g_raceInfo->clock > -1500.0f) {
        float f = (float)(g_raceInfo->clock / 3000 * 3000 - g_raceInfo->clock);
            f /= 1500.0f;
        FADE(1, f);
        MOVE(1, 0.0f, -(1.0f - f) * 16.0f);
    } else if (g_raceInfo->clock >= -2999) {
        Show(2, 0);
    } else if ((float)g_raceInfo->clock > -4500.0f) {
        Show(1, 1);
        float f = (float)(g_raceInfo->clock / 3000 * 3000 - g_raceInfo->clock);
            f /= 1500.0f;
        FADE(1, 1.0f - f);
        MOVE(1, 0.0f, f * 16.0f);
        FADE(2, f);
        MOVE(2, 0.0f, -(1.0f - f) * 16.0f);
    } else if (g_raceInfo->clock >= -5999) {
        Show(3, 0);
    } else if ((float)g_raceInfo->clock > -7500.0f) {
        Show(2, 1);
        float f = (float)(g_raceInfo->clock / 3000 * 3000 - g_raceInfo->clock);
            f /= 1500.0f;
        FADE(2, 1.0f - f);
        MOVE(2, 0.0f, f * 16.0f);
        FADE(3, f);
        MOVE(3, 0.0f, -(1.0f - f) * 16.0f);
    } else if (g_raceInfo->clock >= -8999) {
    } else if ((float)g_raceInfo->clock > -10500.0f) {
        Show(3, 1);
        float f = (float)(g_raceInfo->clock / 3000 * 3000 - g_raceInfo->clock);
            f /= 1500.0f;
        FADE(3, 1.0f - f);
        MOVE(3, 0.0f, f * 16.0f);
    }
    return 0;
}

/* @implements 0x104f3c us C2DRaceInfoFinish9BindPiece
   WHAT IT DOES: Sets the finish banner up hidden. */
int C2DRaceInfoFinish::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    Show(0, 0);
    return 1;
}

/* @implements 0x104f94 us C2DRaceInfoFinish4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DRaceInfoFinish::Draw()
{
    return 1;
}

/* @implements 0x104f9c us C2DRaceInfoFinish9StepPiece
   WHAT IT DOES: Nothing (the banner has no start animation); returns 0. */
int C2DRaceInfoFinish::StepPiece()
{
    return 0;
}

/* @implements 0x104fa4 us C2DInfoWin9BindPiece
   WHAT IT DOES: Sets the info window up: every sprite hidden (the frame, the title, the
   twenty line sprites and the rest), its state cleared, and two of its sprites given their
   special drawing. */
int C2DInfoWin::BindPiece(Group *g, Race *r)
{
    int i;

    C2DDecorationBase::BindPiece(g, r);
    Show(0, 0);
    Show(2, 0);
    Show(29, 0);
    Show(1, 0);
    Show(3, 0);
    Show(4, 0);
    Show(5, 0);
    Show(6, 0);
    Show(7, 0);
    Show(8, 0);
    for (i = 0; i < 20; i++)
        Show(9 + i, 0);
    changed = 0;
    split = 0;
    lap = 0;
    rivalTime = 0;
    time = 0;
    firstChanged = 0;
    layout = 0;
    placeShown = 0;
    scroll = 0;
    lastTime = 0;
    bestSplit[2] = 0;
    bestSplit[1] = 0;
    bestSplit[0] = 0;
    {
        Group *gr = group;

        SpriteGroupSetMode1(gr, SpriteHandle(0));
    }
    {
        Group *gr = group;

        SpriteGroupSetMode2(gr, SpriteHandle(8));
    }
    step = 0;
    return 1;
}

/* @implements 0x105224 us C2DInfoWin4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DInfoWin::Draw()
{
    return 1;
}

/* @draft 0x10522c us C2DInfoWin9StepPiece
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Steps the info window (the lap record list, two panels that slide in over the
   race) after the start animation. It flags the record selection that changed in changed (bit 0
   for the best, bit 1 for the second table) and remembers which in firstChanged; then, by state
   step: 0 waits for a flagged change (or the start of a race of kind 4 or 5), picks the next
   record row and its two panels' places (49,287 and 120,272, or the reverse for the second
   table) and sets them; 1 shows the panels, sets the disc scale to 0 and grows the frame
   with the time that passed (state 2); 2 does the same until the frame is 60 wide (state 3);
   3 slides the panels up the screen until one is above 188 (state 4); 4 waits 180 time
   units, hides the line sprites (state 5) or, while waiting, draws the lines of the
   records; 5 slides the panels back until one is above 128 (state 6); 6 shrinks the frame
   away and returns to state 0. Every call ends by scrolling the background strip
   (ScrollStrip). Returns 0.
   Remaining difference: 30 of 863 words, same size. (1) At the five sprite lookups that feed
   PlacePanel sched1 puts li a1,N before move a0,this; retail has the reverse. Both moves have
   equal priority, and the tie goes to the one with more dependants (a1, which the outer
   call's a1 copy output-depends on), so it is an RTL difference not yet found. (2) Small
   register choices (the copy of h in state 6 is t0 here, v0 in retail; the second record
   line's y in f1/f0). (3) The jump table must be followed in .rodata by the piece names
   ("course", "label_timelimit", ...), which this file does not define yet. */
int C2DInfoWin::StepPiece()
{
    float p[2];
    int w;
    int h;

    if (!C2DDecorationBase::StepPiece())
        return 0;
    if (lap != g_raceInfo->rec->m2384 || split != g_raceInfo->rec->m2376) {
        changed |= 1;
        if (!firstChanged)
            firstChanged = 1;
    }
    if (lap != g_raceInfo->rec->m2388 || split != g_raceInfo->rec->m2380) {
        changed |= 2;
        if (!firstChanged)
            firstChanged = 2;
    }
    switch (step) {
    case 0:
        if (OVERLAY(race)->GetRaceKind() == 2 && (changed & 1) && g_raceInfo->mode != 2) {
            if (lap == 0 && split == 0)
                bestSplit[0] = g_raceInfo->rec->c[0];
            time = g_raceInfo->rec->a[lap * 3 + split];
            panel0X = 49.0f;
            panel0Y = 287.0f;
            panel1X = 120.0f;
            panel1Y = 272.0f;
            PlacePanel(panel0X, panel0Y, SpriteHandle(2), 5);
            PlacePanel(panel1X, panel1Y, SpriteHandle(3), 4);
            split = g_raceInfo->rec->m2376;
            layout = 1;
            if (split == 0)
                lap++;
            bestSplit[split] = g_raceInfo->rec->c[lap * 3 + split];
            step = 1;
            changed = 0;
            break;
        }
        if ((changed & 3) == 3 && g_raceInfo->mode != 2 &&
            (OVERLAY(race)->GetRaceKind() == 1 || OVERLAY(race)->GetRaceKind() == 3 || OVERLAY(race)->GetRaceKind() == 4 ||
             OVERLAY(race)->GetRaceKind() == 5)) {
            if (firstChanged != 1) {
                time = g_raceInfo->rec->a[lap * 3 + split];
                rivalTime = g_raceInfo->rec->b[lap * 3 + split];
                panel0X = 40.0f;
                panel0Y = 302.0f;
                panel1X = 58.0f;
                panel1Y = 272.0f;
                PlacePanel(panel0X, panel0Y, SpriteHandle(2), 5);
                PlacePanel(panel1X, panel1Y, SpriteHandle(3), 4);
                split = g_raceInfo->rec->m2376;
                layout = 1;
            } else {
                time = g_raceInfo->rec->a[lap * 3 + split];
                rivalTime = g_raceInfo->rec->b[lap * 3 + split];
                panel0X = 58.0f;
                panel0Y = 272.0f;
                panel1X = 40.0f;
                panel1Y = 302.0f;
                PlacePanel(panel0X, panel0Y, SpriteHandle(2), 5);
                PlacePanel(panel1X, panel1Y, SpriteHandle(3), 4);
                split = g_raceInfo->rec->m2380;
                layout = 0;
            }
            if (split == 0)
                lap++;
            step = 1;
            changed = 0;
            firstChanged = 0;
            break;
        }
        if (!placeShown && (OVERLAY(race)->GetRaceKind() == 4 || OVERLAY(race)->GetRaceKind() == 5) &&
            !g_raceInfo->sub->m2212) {
            layout = 2;
            panel0X = 49.0f;
            panel0Y = 287.0f;
            panel1X = 120.0f;
            panel1Y = 272.0f;
            PlacePanel(panel0X, panel0Y, SpriteHandle(2), 5);
            PlacePanel(panel1X, panel1Y, SpriteHandle(3), 4);
            placeShown = 1;
            step = 1;
        }
        break;
    case 1:
        lastTick = g_raceInfo->clock / 50;
        Show(2, 1);
        Show(3, 1);
        elapsed = 0;
        {
            Group *gr = group;

            SpriteGroupSetWindow(gr, SpriteHandle(2), 10, 162, 110, 262);
        }
        {
            Group *gr = group;

            SpriteGroupSetWindow(gr, SpriteHandle(3), 10, 162, 110, 262);
        }
        Fade(0, 0.5f);
        SetDiscScale(0.0f);
        OVERLAY(race)->SetRecordsShown(1);
        step = 2;
        /* fall through */
    case 2: {
        int t;

        {
            int now = g_raceInfo->clock / 50;

            elapsed += now - lastTick;
            lastTick = now;
        }
        t = elapsed * 2;
        w = t;
        if (t > 60)
            w = 60;
        h = t;
        if (t > 60)
            h = 60;
        if (elapsed >= 31) {
            step = 3;
            w = 60;
            h = 60;
        }
        {
            Group *gr = group;

            SpriteGroupSetWindow(gr, SpriteHandle(0), 60 - w, 212 - w, h + 60, h + 212);
        }
        Show(0, 1);
        SetDiscScale((float)h / 60.0f);
        break;
    }
    case 3:
        {
            int now = g_raceInfo->clock / 50;
            float d = (float)(now - lastTick) * 2;

            lastTick = now;
            panel0Y -= d;
            panel1Y -= d;
        }
        {
            float v = panel0Y;

            if (layout)
                v = panel1Y;
            if (v < 188.0f) {
                step = 4;
                elapsed = 0;
                break;
            }
        }
        PlacePanel(panel0X, panel0Y, SpriteHandle(2), 5);
        PlacePanel(panel1X, panel1Y, SpriteHandle(3), 4);
        break;
    case 4:
        {
            int now = g_raceInfo->clock / 50;

            elapsed += now - lastTick;
            lastTick = now;
        }
        if (elapsed > 180) {
            if (layout == 2) {
                Show(29, 0);
                Show(11, 0);
            } else if (layout == 3) {
                Show(29, 0);
            } else {
                int i;

                if (OVERLAY(race)->GetRaceKind() == 2)
                    lastTime = time;
                for (i = 0; i < 20; i++)
                    Show(9 + i, 0);
            }
            step = 5;
        } else {
            if (layout == 2) {
                p[0] = panel0X + 20.0f;
                p[1] = panel0Y;
                ShowNameTag(p[0], p[1], 1, OVERLAY(race)->GetQualifyPosition());
            } else if (layout == 3) {
                p[0] = panel1X + 25.0f;
                p[1] = panel1Y;
                ShowNameTag(p[0], p[1], 0, 0);
            } else if (OVERLAY(race)->GetRaceKind() == 2) {
                int n = g_raceInfo->rec->m2404;
                int d;

                p[0] = panel0X + 20.0f;
                p[1] = panel0Y - 8.0f;
                d = time - bestSplit[(split + n - 1) % n];
                if (d < 0)
                    ShowTime(0, d, p, 1);
                else
                    ShowTime(0, d, p, 0);
                p[1] = panel0Y + 16.0f;
                ShowTime(1, time, p, 0);
            } else {
                p[0] = panel0X + 20.0f;
                p[1] = panel0Y;
                ShowTime(0, time - rivalTime, p, 0);
            }
        }
        break;
    case 5:
        {
            int now = g_raceInfo->clock / 50;
            float d = (float)(now - lastTick) * 2;

            lastTick = now;
            panel0Y -= d;
            panel1Y -= d;
        }
        {
            float v = panel1Y;

            if (layout)
                v = panel0Y;
            if (v < 128.0f) {
                step = 6;
                elapsed = 0;
                Show(2, 0);
                Show(3, 0);
                break;
            }
        }
        PlacePanel(panel0X, panel0Y, SpriteHandle(2), 5);
        PlacePanel(panel1X, panel1Y, SpriteHandle(3), 4);
        break;
    case 6: {
        int t;

        {
            int now = g_raceInfo->clock / 50;

            elapsed += now - lastTick;
            lastTick = now;
        }
        t = elapsed * 2;
        w = t;
        if (t > 60)
            w = 60;
        h = t;
        if (t > 60)
            h = 60;
        if (elapsed >= 31) {
            step = 0;
            Show(0, 0);
            h = 60;
            w = 60;
        }
        SetDiscScale((float)(60 - h) / 60.0f);
        {
            Group *gr = group;

            SpriteGroupSetWindow(gr, SpriteHandle(0), w, w + 152, 120 - h, 272 - h);
        }
        break;
    }
    }
    ScrollStrip(10.0f, 162.0f);
    return 0;
}

/* The sprite set names. They are defined here because the object's read only data keeps their
   strings right after the jump table of the step above. */
const char *g_spriteSetCourse = "course";
const char *g_spriteSetTimeLimit = "label_timelimit";
const char *g_spriteSetLapTime = "label_laptime";
const char *g_spriteSetNitro = "nitro";
const char *g_spriteSetTotalTime = "label_totaltime";
const char *g_spriteSetRecordTime = "label_laprecord";
const char *g_spriteSetPosition = "position";
const char *g_spriteSetFlag = "flag";
const char *g_spriteSetRaceInfo = "receinfo_coment";
const char *g_spriteSetRaceStart = "raceinfo_start";
const char *g_spriteSetRaceFinish = "raceinfo_finish_ranking";
const char *g_spriteSetInfoWindow = "infowindow";
const char *g_spriteSetAllTime = "time";

/* @draft 0x105fa8 us C2DInfoWin11ScrollStrip
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Scrolls the info window's background strip: advances the scroll position by 2
   (wrapping at 120) and places the 100 pixel square sprite 0 at the position, its texture
   rectangle starting at 120 minus the scroll.
   Remaining difference (23 words, 2026-11-16 diagnosis, no edit): (1) the % 120 keeps scroll + 2
   in a2 in retail (ours a1, result moved to a2); (2) retail stores scroll in the middle of the
   corner stores (after 16 36 8 44), ours first; store order retail 32 0 16 36 8 44 scroll 20 4 48
   52 40 28 12 56 24 60, the x/y pairs going 32-before-0 and 20-before-4 as in 0x106090, where
   flipping those pairs alone made it worse (17 -> 19). Same sched1 store-rank problem as
   0x106090/0x106120. */
void C2DInfoWin::ScrollStrip(float x, float y)
{
    Corner c[4];
    float s = 100.0f;
    float v;

    scroll = (scroll + 2) % 120;
    v = 120.0f - scroll;
    c[0].x = c[2].x = x;
    c[0].y = c[1].y = y;
    c[1].x = c[3].x = x + s;
    c[2].y = c[3].y = y + s;
    c[0].u = c[2].u = 0.0f;
    c[0].v = c[1].v = v;
    c[1].u = c[3].u = s;
    c[2].v = c[3].v = v + s;
    {
        Group *g = group;

        SpriteGroupSetCorners(g, SpriteHandle(0), c);
    }
}

/* @draft 0x106090 us C2DInfoWin10PlacePanel
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Places a 24 pixel square sprite at a position with the texture row n of a strip
   of 24 pixel rows (the texture rectangle from row n to row n + 1).
   Remaining difference (17 words): retail computes v1 = (n+1)*s and both adds before v0 = n*s
   (mul.s f2; add.s; add.s; mul.s f1), and its store order is 8 16 36 12 44 32 0 20 4 48 52 40
   28 56 24 60 (offsets in c). 2026-11-16 cycle: writing x and y as `c[0].x = c[2].x` (retail
   stores 32 before 0, 20 before 4) fixes those two pairs but moves the whole store sequence
   (19 words); flipping all eight pairs gave 20. Restored. The deciding input is the mul order
   (v1 before v0) in sched1, not the pair direction. */
void C2DInfoWin::PlacePanel(float x, float y, int sprite, int n)
{
    Corner c[4];
    float s = 24.0f;

    c[0].x = c[2].x = x;
    c[0].y = c[1].y = y;
    c[1].x = c[3].x = x + s;
    c[2].y = c[3].y = y + s;
    c[0].u = c[2].u = 0.0f;
    c[0].v = c[1].v = n * s;
    c[1].u = c[3].u = s;
    c[2].v = c[3].v = (n + 1) * s;
    SpriteGroupSetCorners(group, sprite, c);
}

/* @draft 0x106120 us C2DInfoWin11ShowNameTag
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Draws a panel's name tag at a position (offset 52 left and 25 up): the tag sprite
   (29) gets its corners and texture rectangle from the table row of the panel kind b (b - 1
   clamped to 0 to 3). For kind a = 1 it also shows the number sprite (11) with the texture
   rectangle of the digit b, 2 right and 16 below the tag, in red.
   2026-11-16 cycle (16 -> 12 words): the digit move is SpriteGroupMoveTo (retail's call), not MOVE's
   SpriteGroupMove; the corners are written as chained pairs (`c[0].x = c[2].x = x0`, as 0x104620),
   which gives retail's x0/y0 store pairs (32,0 and 20,4). Remaining difference: the order of
   the twelve corner stores after the add.s block (sched1 rank). Retail: 44 24 16 36 48 52 40 8
   28 12 56 60 (offsets in c); ours: 8 48 52 12 56 60 16 36 40 28 24 44. Statement order or the
   pair order inside x1/y1/u1/v1 not yet derived from the sched1 ranking. Lead (from 0x102190,
   solved the same day): sched1 issues the stores whose value dies (the `a` of `a = b = v`, when
   v is not used again) first, then the rest by luid; derive the statement order from that. */
void C2DInfoWin::ShowNameTag(float x, float y, int a, int b)
{
    int k = b - 1;
    float x0, y0;
    const float *r;
    Corner c[4];

    if (k < 0)
        k = 0;
    if (k > 3)
        k = 3;
    x0 = x - 52.0f;
    y0 = y - 25.0f;
    Show(29, 1);
    r = g_nameTagRects[k];
    c[1].x = c[3].x = x0 + r[2];
    c[2].y = c[3].y = y0 + r[3];
    c[0].u = c[2].u = r[0];
    c[0].v = c[1].v = r[1];
    c[1].u = c[3].u = r[0] + r[2];
    c[2].v = c[3].v = r[1] + r[3];
    c[0].x = c[2].x = x0;
    c[0].y = c[1].y = y0;
    {
        Group *g = group;

        SpriteGroupSetCorners(g, SpriteHandle(29), c);
    }
    if (a == 1) {
        Show(11, 1);
        RECT(11, g_infoDigitRects[b]);
        {
            Group *g = group;

            SpriteGroupMoveTo(g, SpriteHandle(11), x0 + 2.0f, y0 + 16.0f);
        }
        {
            Group *g = group;

            SpriteGroupSetColor(g, SpriteHandle(11), 1.0f, 0.1f, 0.1f, 1.0f);
        }
    }
}

/* @draft 0x10636c us C2DInfoWin8ShowTime
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Shows a time as sprites for one of the info window's lines (slot 0 to 3, ten
   sprites each from slot * 10): a sign for the first line (plus or minus, the value turned
   positive), then the minutes in two digits (the tens hidden when zero), a colon, the seconds in
   two digits, a point and the milliseconds in three digits, each placed one digit width right
   of the last from the given position and coloured white or red (flag).
   Remaining difference: about a third of the words; the register assignment (retail keeps the sprite set high part in a saved register) and the order of the arguments set for the texture and colour calls.
   2026-11-16 cycle (no source change): retail's s3 is the high part of the 11.0 literal
   (lui s3 at +0x70, lwc1 3936(s3) at +0x78 and again at +0x2ac for the colon's x += 11).
   Here CSE shares that high too (combine dump: pseudo 589, insns 171 and 449), but global
   alloc gives it no hard register, so reload re-forms the lui at the second use, and s3
   goes to the g_digitTints row copy instead (retail moves s0 -> s3 at +0x2f0, here +0x2a8).
   So the first divergence is the allocator's priority for 589 against that copy. */
void C2DInfoWin::ShowTime(int slot, int value, float *p, int flag)
{
    float x = 0.0f;
    int d[3];
    int mn, sc, ms;
    int s, i;
    int base = slot * 10;
    const float *row;

    if (slot == 0) {
        s = SpriteHandle(base + 11);
        if (value < 0) {
            SpriteGroupSetRect(group, s, g_infoDigitRects[11]);
            value = -value;
        } else {
            SpriteGroupSetRect(group, s, g_infoDigitRects[10]);
        }
        SpriteGroupShow(group, s, 1);
        SpriteGroupMoveTo(group, s, p[0] + x, p[1]);
        SpriteGroupSetColor(group, s, g_digitTints[flag][0], g_digitTints[flag][1], g_digitTints[flag][2],
                 g_digitTints[flag][3]);
        s++;
    }
    x = 11.0f;
    SplitTime(value, &mn, &sc, &ms);
    mn %= 100;
    sc %= 100;
    ms %= 1000;
    d[0] = mn / 10;
    d[1] = mn % 10;
    s = SpriteHandle(base + 12);
    if (d[0]) {
        SpriteGroupShow(group, s, 1);
        SpriteGroupSetRect(group, s, g_infoDigitRects[d[0]]);
        SpriteGroupMoveTo(group, s, p[0] + x, p[1]);
        x += 11.0f;
        SpriteGroupSetColor(group, s, g_digitTints[flag][0], g_digitTints[flag][1], g_digitTints[flag][2],
                 g_digitTints[flag][3]);
        s++;
    } else {
        SpriteGroupShow(group, s, 0);
    }
    s = SpriteHandle(base + 13);
    SpriteGroupShow(group, s, 1);
    SpriteGroupSetRect(group, s, g_infoDigitRects[d[1]]);
    SpriteGroupMoveTo(group, s, p[0] + x, p[1]);
    SpriteGroupSetColor(group, s, g_digitTints[flag][0], g_digitTints[flag][1], g_digitTints[flag][2],
                 g_digitTints[flag][3]);
    x += 11.0f;
    row = g_digitTints[flag];
    s = SpriteHandle(base + 9);
    SpriteGroupShow(group, s, 1);
    SpriteGroupMoveTo(group, s, p[0] + x, p[1]);
    SpriteGroupSetColor(group, s, row[0], row[1], row[2], row[3]);
    d[0] = sc / 10;
    d[1] = sc % 10;
    x += 7.0f;
    s = SpriteHandle(base + 14);
    for (i = 0; i < 2; i++) {
        SpriteGroupShow(group, s, 1);
        SpriteGroupSetRect(group, s, g_infoDigitRects[d[i]]);
        SpriteGroupMoveTo(group, s, p[0] + x, p[1]);
        x += 11.0f;
        SpriteGroupSetColor(group, s, row[0], row[1], row[2], row[3]);
        s++;
    }
    s = SpriteHandle(base + 10);
    SpriteGroupShow(group, s, 1);
    SpriteGroupMoveTo(group, s, p[0] + x, p[1]);
    SpriteGroupSetColor(group, s, row[0], row[1], row[2], row[3]);
    d[0] = ms / 100;
    d[1] = ms % 100 / 10;
    d[2] = ms % 10;
    x += 7.0f;
    s = SpriteHandle(base + 16);
    for (i = 0; i < 3; i++) {
        SpriteGroupShow(group, s, 1);
        SpriteGroupSetRect(group, s, g_infoDigitRects[d[i]]);
        SpriteGroupMoveTo(group, s, p[0] + x, p[1]);
        x += 11.0f;
        SpriteGroupSetColor(group, s, g_digitTints[flag][0], g_digitTints[flag][1], g_digitTints[flag][2],
                 g_digitTints[flag][3]);
        s++;
    }
}

/* @draft 0x106a5c us C2DAllTime9BindPiece
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Sets the all-time records table up: its six rows cleared (all but the third
   shown), its nine number sprites placed, and its state reset.
   Remaining difference (7 words, scheduling): retail stores 248, 240, 260, 244, 252, 256,
   268, 264; here the second -1 store (256) is pulled up after the byte store.
   Diagnosed 2026-11-16 (sched1 dump, no source change made): sched1's rank_for_schedule
   prefers the stores at which a register dies (INSN_REG_WEIGHT -1): insn 170 (m256, last use
   of the -1 pseudo) and insn 178 (m260[1], last use of `this`) go first, the rest follow in
   source order; sched2 keeps it. Retail is plain source order, so in retail neither store
   ends a register's life ahead of the others (source shape not yet identified). */
int C2DAllTime::BindPiece(Group *g, Race *r)
{
    int base;
    int i;

    C2DDecorationBase::BindPiece(g, r);
    ShowRow(0, 0, 0, 0, 0, 1);
    ShowRow(1, 0, 0, 0, 0, 1);
    ShowRow(3, 0, 0, 0, 0, 1);
    ShowRow(4, 0, 0, 0, 0, 1);
    ShowRow(5, 0, 0, 0, 0, 1);
    ShowRow(2, 0, 0, 0, 0, 0);
    base = SpriteHandle(18);
    for (i = 0; i < 9; i++)
        SpriteGroupMove(group, base + i, -5.0f, 16.0f);
    m248 = 1;
    m244 = 0;
    m252 = 0;
    m240 = m256 = -1;
    m260[0] = m260[1] = m260[2] = 0;
    return 1;
}

/* @implements 0x106bd4 us C2DAllTime4Draw
   WHAT IT DOES: Nothing to draw here; returns 1. */
int C2DAllTime::Draw()
{
    return 1;
}

/* The pieces' inline methods, emitted with their vtables. */

/* @draft 0x106bdc us C2DAllTime9StepPiece
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Updates the all-time records table once the start animation is over: shows the
   record time of the race clock in row 1; tracks when the lap count changes (blinking row 0,
   the lap time, for 120 time units after a lap, from the lap's start clock); shows the lap
   time in row 0 and the time left in row 2 (zero when out of time, hidden past six
   minutes); notes the best lap times by lap and which is the current best; and shows the
   three best times in rows 3 to 5, the best one in the highlight colour. Returns 0.
   2026-11-16 cycle: retail loads g_raceInfo (a1) and race (a0) once ahead of the m252 test and
   reuses both through the blink test (no reload after the m248/m240 stores): held in locals
   ri and r, 138 -> 4 words.
   Remaining difference (4 words): (1) the first ShowRow call sets a1 before a0 (this); the
   later calls set this first, as here (same open question as C2DNitro 0x102e34). (2) reorg:
   retail's `beqz m252` to the shared `sw m124,252(s0)` keeps a nop slot; here it becomes beqzl
   with that store stolen from the target (branch-likely choice, cause not found).
   2026-11-16 second cycle, diagnosed (no change made): (2) is reorg's fill_eager_delay_slots.
   The `if (m252)` jump (insn 113) has REG_BR_PROB 5000 (no heuristic applies to a compare
   with 0), so mostly_true_jump returns 1 and the target thread is filled with annulling.
   Retail must have had that jump at < 50% (or no note); no source shape giving that found.
   (1): sched2 ties a0<-s0 and a1<-1 (same priority, no deps) and takes a0 by luid. */
int C2DAllTime::StepPiece()
{
    int min, sec, ms;
    int i;

    if (!C2DDecorationBase::StepPiece())
        return 0;
    if (Starting())
        return 0;
    SplitTime(g_raceInfo->m132, &min, &sec, &ms);
    ShowRow(1, min, sec, ms, 0, 1);
    {
        RaceInfo *ri = g_raceInfo;
        Race *r = race;

        if (m252 != ri->m124) {
            if (m252) {
                m248 = 1;
                m240 = r->clk.t;
            }
            m252 = ri->m124;
        }
        if ((m240 > 0) & ((r->clk.t - m240) / 50 < 120))
            m248 = ((unsigned)(r->clk.t / 50) >> 3 ^ 1) & 1;
        else
            m248 = 1;
    }
    SplitTime(m252, &min, &sec, &ms);
    ShowRow(0, min, sec, ms, 0, m248);
    SplitTime(g_raceInfo->timeLeft, &min, &sec, &ms);
    if (min < 6) {
        if (g_raceInfo->timeLeft < 0)
            min = sec = ms = 0;
        ShowRow(2, min, sec, ms, 0, 1);
    } else {
        ShowRow(2, min, sec, ms, 0, 0);
    }
    if (m244 != g_raceInfo->lap) {
        m260[m244] = g_raceInfo->m120;
        if (g_raceInfo->m124 == g_raceInfo->m120)
            m256 = m244;
        m244 = g_raceInfo->lap;
    }
    m260[g_raceInfo->lap] = g_raceInfo->m116;
    for (i = 0; i < 3; i++) {
        SplitTime(m260[i], &min, &sec, &ms);
        if (m256 == i)
            ShowRow(i + 3, min, sec, ms, 1, 1);
        else
            ShowRow(i + 3, min, sec, ms, 0, 1);
    }
    return 0;
}

/* @draft 0x106e8c us C2DAllTime7ShowRow
   DRAFT: complete transcription, not byte-exact (see the remaining difference).
   WHAT IT DOES: Shows one row of the all-time records table (row 0 to 5, nine sprites each from
   row * 9): its two background sprites, then a time as sprites: the minutes in two digits
   (the tens hidden when zero), the seconds in two digits and the milliseconds in three, each
   with its texture rectangle and the colour of the given row of the colour table. Rows other
   than the third show blank glyphs (11) in place of the digits of a time that is all zero.
   Remaining difference: most words; the register assignment and the order of the scheduling around the sprite lookups differ.
   2026-11-16 cycle: retail has 17 SpriteHandle calls to our 16: the tens-of-minutes Show is two
   calls (the zero arm inline with a2 = 0, the shown arm out of line at +0x6b4 jumping back to
   the shared SpriteGroupShow call), so the source is an if/else of two Shows, not a ternary argument:
   written so, 1692 -> 1720 bytes (retail 1752), 409 -> 413 words (shifted, not worse in
   kind). Remaining: register assignment from the prologue on (retail forms row * 9 as
   (row << 3) + row in v0 at +0x64 and holds different values in s4/s6/s7). */
void C2DAllTime::ShowRow(int row, int mn, int sc, int ms, int color, unsigned char show)
{
    int d[3];
    int base = row * 9;
    int s;
    int i;

    mn %= 100;
    sc %= 100;
    ms %= 1000;
    s = base;
    Show(s, show);
    TCOLOR(s, color);
    s++;
    Show(s, show);
    TCOLOR(s, color);
    s = base + 2;
    d[0] = mn / 10;
    d[1] = mn % 10;
    if (row != 2 && mn == 0) {
        if ((sc | ms) == 0)
            d[1] = 11;
    }
    RECT(s, g_infoDigitRects[d[0]]);
    if (d[0] == 0)
        Show(s, 0);
    else
        Show(s, show);
    TCOLOR(s, color);
    RECT(s + 1, g_infoDigitRects[d[1]]);
    Show(s + 1, show);
    TCOLOR(s + 1, color);
    s = base + 4;
    d[0] = sc / 10;
    d[1] = sc % 10;
    if (row != 2 && mn == 0) {
        if ((sc | ms) == 0)
            d[0] = d[1] = 11;
    }
    for (i = 0; i < 2; i++) {
        RECT(s + i, g_infoDigitRects[d[i]]);
        Show(s + i, show);
        TCOLOR(s + i, color);
    }
    s = base + 6;
    d[0] = ms / 100;
    d[1] = ms % 100 / 10;
    d[2] = ms % 10;
    if (row != 2 && mn == 0) {
        if ((sc | ms) == 0)
            d[0] = d[1] = d[2] = 11;
    }
    for (i = 0; i < 3; i++) {
        RECT(s + i, g_infoDigitRects[d[i]]);
        Show(s + i, show);
        TCOLOR(s + i, color);
    }
}

/* @implements 0x107564 us C2DAllTime7SlideIn
   WHAT IT DOES: Fades the time table's digit sprites to alpha t: for each of the nine
   columns, the rows at 0, 9, 27, 36 and 45 (row 18 is left alone). */
void C2DAllTime::SlideIn(float t)
{
    for (int i = 0; i < 9; i++) {
        Fade(i, t);
        Fade(i + 9, t);
        Fade(i + 27, t);
        Fade(i + 36, t);
        Fade(i + 45, t);
    }
}

/* @implements 0x1076c8 us _ZN2Fj12C2DCourseMapD1Ev
   WHAT IT DOES: The course map destructor (only the base vtable store is left). */

/* @implements 0x1076d8 us _ZN2Fj12C2DCourseMapD0Ev
   WHAT IT DOES: The course map deleting destructor. */

/* @implements 0x107700 us C2DCourseMap11SpriteCount
   WHAT IT DOES: How many sprites the course map shows. */

/* @implements 0x107708 us C2DCourseMap10SpriteSlot
   WHAT IT DOES: Where the course map keeps a sprite's handle. */

/* @implements 0x107718 us C2DCourseMap13SpriteSetName
   WHAT IT DOES: The name of the course map's sprite set. */

/* @implements 0x107724 us C2DCourseMap12SpriteHandle
   WHAT IT DOES: The handle of one of the course map's sprites. */

/* @implements 0x10774c us _ZN2Fj18C2DCourseMapNormalD1Ev
   WHAT IT DOES: The normal course map destructor (only the base vtable store is left). */

/* @implements 0x10775c us _ZN2Fj18C2DCourseMapNormalD0Ev
   WHAT IT DOES: The normal course map deleting destructor. */

/* @implements 0x107784 us C2DCourseMapNormal9PieceKind
   WHAT IT DOES: The normal course map's piece type number. */

/* @implements 0x10778c us _ZN2Fj19C2DCourseMapWbattleD1Ev
   WHAT IT DOES: The wireless battle course map destructor (only the base vtable store is left). */

/* @implements 0x10779c us _ZN2Fj19C2DCourseMapWbattleD0Ev
   WHAT IT DOES: The wireless battle course map deleting destructor. */

/* @implements 0x1077c4 us C2DCourseMapWbattle9PieceKind
   WHAT IT DOES: The wireless battle course map's piece type number. */

/* @implements 0x1077cc us _ZN2Fj12C2DTimeLimitD1Ev
   WHAT IT DOES: The time limit label destructor (only the base vtable store is left). */

/* @implements 0x1077dc us _ZN2Fj12C2DTimeLimitD0Ev
   WHAT IT DOES: The time limit label deleting destructor. */

/* @implements 0x107804 us C2DTimeLimit9PieceKind
   WHAT IT DOES: The time limit label's piece type number. */

/* @implements 0x10780c us C2DTimeLimit11SpriteCount
   WHAT IT DOES: How many sprites the time limit label shows. */

/* @implements 0x107814 us C2DTimeLimit10SpriteSlot
   WHAT IT DOES: Where the time limit label keeps a sprite's handle. */

/* @implements 0x107824 us C2DTimeLimit13SpriteSetName
   WHAT IT DOES: The name of the time limit label's sprite set. */

/* @implements 0x107830 us C2DTimeLimit12SpriteHandle
   WHAT IT DOES: The handle of one of the time limit label's sprites. */

/* @implements 0x107858 us _ZN2Fj10C2DLapTimeD1Ev
   WHAT IT DOES: The lap time label destructor (only the base vtable store is left). */

/* @implements 0x107868 us _ZN2Fj10C2DLapTimeD0Ev
   WHAT IT DOES: The lap time label deleting destructor. */

/* @implements 0x107890 us C2DLapTime9PieceKind
   WHAT IT DOES: The lap time label's piece type number. */

/* @implements 0x107898 us C2DLapTime11SpriteCount
   WHAT IT DOES: How many sprites the lap time label shows. */

/* @implements 0x1078a0 us C2DLapTime10SpriteSlot
   WHAT IT DOES: Where the lap time label keeps a sprite's handle. */

/* @implements 0x1078b0 us C2DLapTime13SpriteSetName
   WHAT IT DOES: The name of the lap time label's sprite set. */

/* @implements 0x1078bc us C2DLapTime12SpriteHandle
   WHAT IT DOES: The handle of one of the lap time label's sprites. */

/* @implements 0x1078e4 us _ZN2Fj8C2DNitroD1Ev
   WHAT IT DOES: The nitro gauge destructor (only the base vtable store is left). */

/* @implements 0x1078f4 us _ZN2Fj8C2DNitroD0Ev
   WHAT IT DOES: The nitro gauge deleting destructor. */

/* @implements 0x10791c us C2DNitro9PieceKind
   WHAT IT DOES: The nitro gauge's piece type number. */

/* @implements 0x107924 us C2DNitro11SpriteCount
   WHAT IT DOES: How many sprites the nitro gauge shows. */

/* @implements 0x10792c us C2DNitro10SpriteSlot
   WHAT IT DOES: Where the nitro gauge keeps a sprite's handle. */

/* @implements 0x10793c us C2DNitro13SpriteSetName
   WHAT IT DOES: The name of the nitro gauge's sprite set. */

/* @implements 0x107948 us C2DNitro12SpriteHandle
   WHAT IT DOES: The handle of one of the nitro gauge's sprites. */

/* @implements 0x107970 us _ZN2Fj12C2DTotalTimeD1Ev
   WHAT IT DOES: The total time label destructor (only the base vtable store is left). */

/* @implements 0x107980 us _ZN2Fj12C2DTotalTimeD0Ev
   WHAT IT DOES: The total time label deleting destructor. */

/* @implements 0x1079a8 us C2DTotalTime9PieceKind
   WHAT IT DOES: The total time label's piece type number. */

/* @implements 0x1079b0 us C2DTotalTime11SpriteCount
   WHAT IT DOES: How many sprites the total time label shows. */

/* @implements 0x1079b8 us C2DTotalTime10SpriteSlot
   WHAT IT DOES: Where the total time label keeps a sprite's handle. */

/* @implements 0x1079c8 us C2DTotalTime13SpriteSetName
   WHAT IT DOES: The name of the total time label's sprite set. */

/* @implements 0x1079d4 us C2DTotalTime12SpriteHandle
   WHAT IT DOES: The handle of one of the total time label's sprites. */

/* @implements 0x1079fc us _ZN2Fj13C2DRecordTimeD1Ev
   WHAT IT DOES: The lap record label destructor (only the base vtable store is left). */

/* @implements 0x107a0c us _ZN2Fj13C2DRecordTimeD0Ev
   WHAT IT DOES: The lap record label deleting destructor. */

/* @implements 0x107a34 us C2DRecordTime9PieceKind
   WHAT IT DOES: The lap record label's piece type number. */

/* @implements 0x107a3c us C2DRecordTime11SpriteCount
   WHAT IT DOES: How many sprites the lap record label shows. */

/* @implements 0x107a44 us C2DRecordTime10SpriteSlot
   WHAT IT DOES: Where the lap record label keeps a sprite's handle. */

/* @implements 0x107a54 us C2DRecordTime13SpriteSetName
   WHAT IT DOES: The name of the lap record label's sprite set. */

/* @implements 0x107a60 us C2DRecordTime12SpriteHandle
   WHAT IT DOES: The handle of one of the lap record label's sprites. */

/* @implements 0x107a88 us _ZN2Fj11C2DPositionD1Ev
   WHAT IT DOES: The position display destructor (only the base vtable store is left). */

/* @implements 0x107a98 us _ZN2Fj11C2DPositionD0Ev
   WHAT IT DOES: The position display deleting destructor. */

/* @implements 0x107ac0 us C2DPosition9PieceKind
   WHAT IT DOES: The position display's piece type number. */

/* @implements 0x107ac8 us C2DPosition11SpriteCount
   WHAT IT DOES: How many sprites the position display shows. */

/* @implements 0x107ad0 us C2DPosition10SpriteSlot
   WHAT IT DOES: Where the position display keeps a sprite's handle. */

/* @implements 0x107ae0 us C2DPosition13SpriteSetName
   WHAT IT DOES: The name of the position display's sprite set. */

/* @implements 0x107aec us C2DPosition12SpriteHandle
   WHAT IT DOES: The handle of one of the position display's sprites. */

/* @implements 0x107b14 us _ZN2Fj15C2DPositionTourD1Ev
   WHAT IT DOES: The tour position display destructor (only the base vtable store is left). */

/* @implements 0x107b24 us _ZN2Fj15C2DPositionTourD0Ev
   WHAT IT DOES: The tour position display deleting destructor. */

/* @implements 0x107b4c us C2DPositionTour9PieceKind
   WHAT IT DOES: The tour position display's piece type number. */

/* @implements 0x107b54 us _ZN2Fj6C2DLapD1Ev
   WHAT IT DOES: The lap counter destructor (only the base vtable store is left). */

/* @implements 0x107b64 us _ZN2Fj6C2DLapD0Ev
   WHAT IT DOES: The lap counter deleting destructor. */

/* @implements 0x107b8c us C2DLap9PieceKind
   WHAT IT DOES: The lap counter's piece type number. */

/* @implements 0x107b94 us _ZN2Fj7C2DFlagD1Ev
   WHAT IT DOES: The flag destructor (only the base vtable store is left). */

/* @implements 0x107ba4 us _ZN2Fj7C2DFlagD0Ev
   WHAT IT DOES: The flag deleting destructor. */

/* @implements 0x107bcc us C2DFlag9PieceKind
   WHAT IT DOES: The flag's piece type number. */

/* @implements 0x107bd4 us C2DFlag11SpriteCount
   WHAT IT DOES: How many sprites the flag shows. */

/* @implements 0x107bdc us C2DFlag10SpriteSlot
   WHAT IT DOES: Where the flag keeps a sprite's handle. */

/* @implements 0x107bec us C2DFlag13SpriteSetName
   WHAT IT DOES: The name of the flag's sprite set. */

/* @implements 0x107bf8 us C2DFlag12SpriteHandle
   WHAT IT DOES: The handle of one of the flag's sprites. */

/* @implements 0x107c20 us _ZN2Fj11C2DRaceInfoD1Ev
   WHAT IT DOES: The race info comment destructor (only the base vtable store is left). */

/* @implements 0x107c30 us _ZN2Fj11C2DRaceInfoD0Ev
   WHAT IT DOES: The race info comment deleting destructor. */

/* @implements 0x107c58 us C2DRaceInfo9PieceKind
   WHAT IT DOES: The race info comment's piece type number. */

/* @implements 0x107c60 us C2DRaceInfo11SpriteCount
   WHAT IT DOES: How many sprites the race info comment shows. */

/* @implements 0x107c68 us C2DRaceInfo10SpriteSlot
   WHAT IT DOES: Where the race info comment keeps a sprite's handle. */

/* @implements 0x107c78 us C2DRaceInfo13SpriteSetName
   WHAT IT DOES: The name of the race info comment's sprite set. */

/* @implements 0x107c84 us C2DRaceInfo12SpriteHandle
   WHAT IT DOES: The handle of one of the race info comment's sprites. */

/* @implements 0x107cac us _ZN2Fj16C2DRaceInfoStartD1Ev
   WHAT IT DOES: The start banner destructor (only the base vtable store is left). */

/* @implements 0x107cbc us _ZN2Fj16C2DRaceInfoStartD0Ev
   WHAT IT DOES: The start banner deleting destructor. */

/* @implements 0x107ce4 us C2DRaceInfoStart9PieceKind
   WHAT IT DOES: The start banner's piece type number. */

/* @implements 0x107cec us C2DRaceInfoStart11SpriteCount
   WHAT IT DOES: How many sprites the start banner shows. */

/* @implements 0x107cf4 us C2DRaceInfoStart10SpriteSlot
   WHAT IT DOES: Where the start banner keeps a sprite's handle. */

/* @implements 0x107d04 us C2DRaceInfoStart13SpriteSetName
   WHAT IT DOES: The name of the start banner's sprite set. */

/* @implements 0x107d10 us C2DRaceInfoStart12SpriteHandle
   WHAT IT DOES: The handle of one of the start banner's sprites. */

/* @implements 0x107d38 us _ZN2Fj17C2DRaceInfoFinishD1Ev
   WHAT IT DOES: The finish banner destructor (only the base vtable store is left). */

/* @implements 0x107d48 us _ZN2Fj17C2DRaceInfoFinishD0Ev
   WHAT IT DOES: The finish banner deleting destructor. */

/* @implements 0x107d70 us C2DRaceInfoFinish9PieceKind
   WHAT IT DOES: The finish banner's piece type number. */

/* @implements 0x107d78 us C2DRaceInfoFinish11SpriteCount
   WHAT IT DOES: How many sprites the finish banner shows. */

/* @implements 0x107d80 us C2DRaceInfoFinish10SpriteSlot
   WHAT IT DOES: Where the finish banner keeps a sprite's handle. */

/* @implements 0x107d90 us C2DRaceInfoFinish13SpriteSetName
   WHAT IT DOES: The name of the finish banner's sprite set. */

/* @implements 0x107d9c us C2DRaceInfoFinish12SpriteHandle
   WHAT IT DOES: The handle of one of the finish banner's sprites. */

/* @implements 0x107dc4 us _ZN2Fj10C2DInfoWinD1Ev
   WHAT IT DOES: The info window destructor (only the base vtable store is left). */

/* @implements 0x107dd4 us _ZN2Fj10C2DInfoWinD0Ev
   WHAT IT DOES: The info window deleting destructor. */

/* @implements 0x107dfc us C2DInfoWin9PieceKind
   WHAT IT DOES: The info window's piece type number. */

/* @implements 0x107e04 us C2DInfoWin11SpriteCount
   WHAT IT DOES: How many sprites the info window shows. */

/* @implements 0x107e0c us C2DInfoWin10SpriteSlot
   WHAT IT DOES: Where the info window keeps a sprite's handle. */

/* @implements 0x107e1c us C2DInfoWin13SpriteSetName
   WHAT IT DOES: The name of the info window's sprite set. */

/* @implements 0x107e28 us C2DInfoWin12SpriteHandle
   WHAT IT DOES: The handle of one of the info window's sprites. */

/* @implements 0x107e50 us _ZN2Fj10C2DAllTimeD1Ev
   WHAT IT DOES: The all-time records table destructor (only the base vtable store is left). */

/* @implements 0x107e60 us _ZN2Fj10C2DAllTimeD0Ev
   WHAT IT DOES: The all-time records table deleting destructor. */

/* @implements 0x107e88 us C2DAllTime9PieceKind
   WHAT IT DOES: The all-time records table's piece type number. */

/* @implements 0x107e90 us C2DAllTime11SpriteCount
   WHAT IT DOES: How many sprites the all-time records table shows. */

/* @implements 0x107e98 us C2DAllTime10SpriteSlot
   WHAT IT DOES: Where the all-time records table keeps a sprite's handle. */

/* @implements 0x107ea8 us C2DAllTime13SpriteSetName
   WHAT IT DOES: The name of the all-time records table's sprite set. */

/* @implements 0x107eb4 us C2DAllTime12SpriteHandle
   WHAT IT DOES: The handle of one of the all-time records table's sprites. */

/* The three labels below keep a rectangle literal each; the object file ends its read only
   data with those literals, after the jump table, so they are placed last here. */

/* @implements 0x1036f8 us C2DPosition9BindPiece
   WHAT IT DOES: Sets the position display up in a race: the label's colour, then the
   player's position out of the number of cars. */
int C2DPosition::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    if (g_raceInfo) {
        {
            Group *gr = group;

            SpriteGroupSetRect(gr, SpriteHandle(0), (Rgba){ 0, 0, 128, 20 });
        }
        ShowPosition(g_raceInfo->position + 1, g_raceInfo->cars, 0);
    }
    return 1;
}

/* @implements 0x103c6c us C2DPosition7SlideIn
   WHAT IT DOES: Fades the position display's six sprites to alpha t. */
void C2DPosition::SlideIn(float t)
{
    Fade(0, t);
    Fade(1, t);
    Fade(2, t);
    Fade(3, t);
    Fade(4, t);
    Fade(5, t);
}

/* @implements 0x103de4 us C2DPositionTour9BindPiece
   WHAT IT DOES: Sets the tour position display up in a race: the label's colour, then the
   player's position out of the number of cars. */
int C2DPositionTour::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    if (g_raceInfo) {
        {
            Group *gr = group;

            SpriteGroupSetRect(gr, SpriteHandle(0), (Rgba){ 0, 0, 128, 20 });
        }
        ShowPosition(g_raceInfo->position + 1, g_raceInfo->cars, 0);
    }
    return 1;
}

/* @implements 0x104058 us C2DLap9BindPiece
   WHAT IT DOES: Sets the lap counter up in a race: the label's colour, then the lap out of
   the race's laps. */
int C2DLap::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    if (g_raceInfo) {
        {
            Group *gr = group;

            SpriteGroupSetRect(gr, SpriteHandle(0), (Rgba){ 130, 0, 240, 20 });
        }
        ShowLapCount(g_raceInfo->lap + 1, g_raceInfo->laps, -20.0f);
    }
    return 1;
}
