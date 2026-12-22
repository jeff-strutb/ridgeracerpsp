/* The race 2D before-race, replay and movie pieces object file (retail 0x10996c to 0x10aabc,
   with the pieces' destructors and type numbers in the gap row after it). Fj::C2DBeforeRace
   (type 20) is the overlay shown before the start: three labels slide in one after another
   while the race counts down, and the player picks a music track (left and right) and a
   setting (up and down) from the pad. Fj::C2DReplay (21) and Fj::C2DAvPlayer (22) are the
   overlays of the replay and of a movie. None of them keeps sprite handles of its own. */

/* The race's overlay list the piece belongs to (src/race/Race2DParts.cpp): its clock in
   frames at +136. */
namespace Fj {
class C2DList {
public:
    int GetStartLevel();
    int GetCourseIndex();
    int GetTourNum();
    int GetTourSubNum();
    int GetQualifyPosition();
    int GetRaceKind();
    void SetRaceMusicMenu(int v);
    int GetRaceMusicMenu();
};
}

/* The race the piece belongs to, which is the same object: its clock in frames at +136. */
struct Race {
    char p0[136];
    int clock;
};

/* The race in progress (null outside a race). */
struct RaceInfo {
    char p0[24];
    int recordTime;         /* the two times the overlay shows (thirds of a millisecond) */
    int recordLapTime;
    char p32[56];
    int titleNumber;        /* a title race: its text number and the race's number in it (-1 in
                               other races) */
    int titleRaceNumber;
};
extern RaceInfo *g_raceInfo;

/* The race music player (g_bgm). */
namespace Stream {
class CBgm {
public:
    int MenuNumberToGroup(int n);
    int MenuNumberToPlaceInGroup(int n);
};
}
using Stream::CBgm;
extern "C" CBgm g_bgm;

/* The pad: its held buttons (g_padRepeat) and the controller's repeating directions. */
namespace Controller {
class CCustomController {
public:
    int RepeatHorizontal();
    int RepeatVertical();
};
}
extern "C" unsigned int g_padRepeat;
extern Controller::CCustomController g_pad[1];

struct Group;

extern "C" int sprintf(char *buf, const char *fmt, ...);

/* The race screen (reached through GetSwgOverlay) and its music text lists (slot 80). */
struct MusicText;
class CScreen {
public:
    virtual void v0();
    virtual void v4();
    virtual void v8();
    virtual void v12();
    virtual void v16();
    virtual void v20();
    virtual void v24();
    virtual void v28();
    virtual void v32();
    virtual void v36();
    virtual void v40();
    virtual void v44();
    virtual void v48();
    virtual void v52();
    virtual void v56();
    virtual void v60();
    virtual void v64();
    virtual void v68();
    virtual void v72();
    virtual void v76();
    virtual MusicText *v80();
};
CScreen *GetSwgOverlay();
extern "C" void _ZN10CMenuLayer10SetTextRefEii(void *self, int slot, int text);
extern "C" void _ZN10CMenuLayer7SetTextEiii(void *self, int slot, const char *s, int a3);
extern "C" void *_ZN10CMenuLayer14DrawTextFadingEiiiiffffff(void *self, int x, int y, float r, float g, float b, float a, int text, int pri,
               float px, float py);
extern "C" void SpriteGroupDrawBar(Group *g, float x0, float y0, float r0, float g0, float b0, float a0,
                           float x1, float y1, float r1, float g1, float b1, float a1,
                           float x2, float y2, float r2, float g2, float b2, float a2,
                           float x3, float y3, float r3, float g3, float b3, float a3);
extern "C" int MusicTrackNumber(MusicText *t, int disc, int track);
extern "C" int MusicDiscNameTextId(MusicText *t, int n);
extern "C" int MusicTextEntry(MusicText *t, int n, int which);

#define SetTextRef _ZN10CMenuLayer10SetTextRefEii
#define SetText _ZN10CMenuLayer7SetTextEiii
#define DrawText _ZN10CMenuLayer8DrawTextEiiiiffff
#define DrawTextFading _ZN10CMenuLayer14DrawTextFadingEiiiiffffff

/* The overlay's bars (x, y, width, height) and their corner colours. */
struct Bar {
    float x, y, w, h;
};

/* The bars of the overlay before a race and their corner colours (constants to retail too: their
   loads wait for no store). */
extern const Bar g_beforeRaceBars[4] = {
    { 4, 186, 444, 80 }, { 10, 227, 255, 2 }, { 4, 4, 444, 28 }, { 4, 240, 444, 28 },
};
extern const float g_beforeRaceBarColours[4][4][4] = {
    { { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 } },
    { { 1, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0.1f, 0.1f, 0.1f, 1 }, { 0.1f, 0.1f, 0.1f, 1 } },
    { { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 } },
    { { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 } },
};

/* The overlay's 13 texts: position, text id and a base for the computed ids. */
struct Item {
    int x, y, text, base, unread16;
};
extern const Item g_beforeRaceTexts[];
extern const int g_raceNumberTexts[];        /* text ids by number */

int GetLanguage();                     /* the system language */
extern "C" int _ZN10CMenuLayer8DrawTextEiiiiffff(void *self, int x, int y, int text, float r, float g, float b, float a, int pri);

/* The replay overlay's four texts and their positions (the last three move with the
   language). */
extern const int g_replayTextIds[];
struct Pos {
    int x, y;
};
Pos g_replayTextPlaces[4] = { { 12, 254 }, { 415, 254 }, { 425, 254 }, { 439, 254 } };

/* The movie overlay: its 16 texts in five languages (English, then languages
   2 to 5) and the movie player's state (two flags, the disc, track and title). */
extern "C" CScreen *GetMainMenu();
extern const Item g_avPlayerTextsEnglish[];
extern const Item g_avPlayerTextsLanguage2[];
extern const Item g_avPlayerTextsLanguage3[];
extern const Item g_avPlayerTextsLanguage4[];
extern const Item g_avPlayerTextsLanguage5[];
struct AvState {
    unsigned char on0;
    unsigned char on1;
    int disc;
    int track;
    int title;
};
extern AvState g_avPlayer;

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
    void SplitTime(int t, int *min, int *sec, int *ms);
    C2DList *List() { return (C2DList *)race; }
    virtual int *SpriteSlot(int i) { return 0; }
    virtual const char *SpriteSetName() { return 0; }
    virtual void SlideIn(float t) {}

    Race *race;
    Group *group;
    unsigned char on;
    int state;
    int start;
};

class C2DBeforeRace : public C2DDecorationBase {
public:
    virtual int PieceKind() { return 20; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void DrawOverlay();

    int step;               /* 0 waiting, 1 to 5 the labels sliding in, 6 and 7 done */
    int time;               /* the race clock when the current step began */
    int course;             /* the music text's track number (set while drawing) */
    int setting;
    int track;
    int mode;               /* 2 in a wireless battle, 1 in a time attack */
    float pos[13];          /* the 13 texts' positions (negative: hidden); 6 to 8 the
                               three labels sliding in */
    float rate[13];         /* the fading draw's second number; 6 to 8 the labels' slide speeds */
    float fade[4];          /* the bars' widths, the first two fading in */
};

class C2DReplay : public C2DDecorationBase {
public:
    virtual int PieceKind() { return 21; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void DrawOverlay();
};

class C2DAvPlayer : public C2DDecorationBase {
public:
    virtual int PieceKind() { return 22; }
    virtual int BindPiece(Group *group, Race *race);
    virtual int Draw();
    virtual int StepPiece();
    virtual void DrawOverlay();
};

/* @implements 0x10996c us _ZN2Fj13C2DBeforeRace9BindPieceEP5GroupP4Race
   WHAT IT DOES: Sets the piece up: the label layout, the course's music track and setting,
   and which race kind it shows. Returns 1. */
int C2DBeforeRace::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    pos[0] = pos[1] = pos[2] = pos[3] = 30.0f;
    pos[5] = 60.0f;
    pos[10] = pos[11] = pos[12] = 30.0f;
    pos[4] = 60.0f;
    pos[9] = 30.0f;
    pos[6] = pos[7] = pos[8] = -1.0f;
    rate[9] = rate[10] = rate[11] = rate[12] = rate[0] = rate[1] = rate[2] = rate[3] = rate[4] = rate[5] = 1.0f;
    rate[7] = rate[6] = 0.2f;
    rate[8] = 0.15f;
    fade[0] = fade[1] = 0;
    fade[3] = fade[2] = 1.0f;
    course = List()->GetRaceMusicMenu();
    track = g_bgm.MenuNumberToGroup(course);
    setting = g_bgm.MenuNumberToPlaceInGroup(course);
    if (setting < 0)
        setting = 0;
    mode = 0;
    if (List()->GetRaceKind() == 1) {
        if (g_raceInfo && g_raceInfo->titleRaceNumber >= 0)
            mode = 2;
    } else if (List()->GetRaceKind() == 4 || List()->GetRaceKind() == 5)
        mode = 1;
    step = 0;
    return 1;
}

/* @implements 0x109af0 us _ZN2Fj13C2DBeforeRace4DrawEv
   WHAT IT DOES: Nothing; returns 1. */
int C2DBeforeRace::Draw()
{
    return 1;
}

/* The right-press test: the button bit is computed first and the stick test second, but the
   stick test is the or's first operand. Written inline either order gives retail's registers
   only by chance: `bit | (lr > 0)` ties the or's result to the bit, `(lr > 0) | bit` makes
   sched1 issue the slt before the andi (lr dies at the slt, so its weight drops). Passing the
   two as arguments evaluates the bit first and returns the stick test as the first operand. */
static inline int Pressed(int bit, int stick)
{
    return stick | bit;
}

/* @implements 0x109af8 us _ZN2Fj13C2DBeforeRace9StepPieceEv
   WHAT IT DOES: Steps the overlay: once the countdown starts (in a wireless battle or a time
   attack) the two fades run over 30 steps of 50 clock units each, then the three labels
   slide in at their speeds as the countdown reaches 2, 3 and 16; at 16 the overlay is done.
   Until then left and right pick the music track (1 to 7, wrapping) and up and down the
   setting (0 to 6, wrapping). Returns 0.
   HOW: a switch on the step (jump table of eight, kept with its neighbouring text-id table
   defined below, so the table's neighbours match retail's data); the pad tests or a button
   bit with a stick comparison.
   WAITS: no
   entry: a0 this; exit: v0 = 0 */
int C2DBeforeRace::StepPiece()
{
    switch (step) {
    case 0:
        if (List()->GetStartLevel() == 1 && (mode == 1 || mode == 2)) {
            time = race->clock;
            step = 1;
        }
        break;
    case 1: {
        int c = race->clock;

        fade[0] = (float)((c - time) / 50) * (1.0f / 30);
        if (fade[0] > 1.0f) {
            fade[0] = 1.0f;
            time = c;
            step = 2;
        }
        break;
    }
    case 2: {
        int c = race->clock;

        fade[1] = (float)((c - time) / 50) * (1.0f / 30);
        if (fade[1] > 1.0f) {
            fade[1] = 1.0f;
            time = c;
            step = 3;
        }
        break;
    }
    case 3:
        pos[6] = (float)((race->clock - time) / 50) * rate[6];
        if (pos[6] > 60.0f)
            pos[6] = rate[6] + 60.0f;
        if (List()->GetStartLevel() == 2) {
            time = race->clock;
            step = 4;
        }
        break;
    case 4:
        pos[7] = (float)((race->clock - time) / 50) * rate[7];
        if (pos[7] > 60.0f)
            pos[7] = rate[7] + 60.0f;
        if (List()->GetStartLevel() == 3) {
            time = race->clock;
            step = 5;
        }
        break;
    case 5:
        pos[8] = (float)((race->clock - time) / 50) * rate[8];
        if (pos[8] > 60.0f)
            pos[8] = rate[8] + 60.0f;
        if (List()->GetStartLevel() == 16) {
            time = race->clock;
            step = 7;
        }
        break;
    case 6:
        step = 7;
        break;
    case 7:
        break;
    }
    if (List()->GetStartLevel() == 16)
        step = 6;
    if (step < 6) {
        unsigned int b = g_padRepeat;
        int ud = g_pad[0].RepeatVertical();
        int lr = g_pad[0].RepeatHorizontal();

        if (((b >> 7) & 1) | (lr < 0)) {
            if (--track <= 0)
                track = 7;
            setting = 0;
        } else if (Pressed((b >> 5) & 1, lr > 0)) {
            if (++track >= 8)
                track = 1;
            setting = 0;
        }
        if (setting >= 0) {
            if ((ud > 0) | ((b >> 4) & 1)) {
                if (--setting < 0)
                    setting = 6;
            } else if (((b >> 6) & 1) | (ud < 0)) {
                if (++setting >= 7)
                    setting = 0;
            }
        }
    }
    return 0;
}

/* Text ids by course (25 of them). Defined here because retail's read-only data of this object
   keeps it between the step function's jump table and the draw function's strings. */
extern const int g_courseNameTexts[25] = {
    0xc6651b, 0xc66527, 0xc66514, 0xc66520, 0xc66515, 0xc66521, 0xc66517, 0xc66523, 0xc66511,
    0xc6651d, 0xc66519, 0xc66525, 0xc6651c, 0xc66528, 0xc66513, 0xc6651f, 0xc66516, 0xc66522,
    0xc66518, 0xc66524, 0xc66512, 0xc6651e, 0xc6651a, 0xc66526, 0xc66529};

/* @implements 0x109f04 us _ZN2Fj13C2DBeforeRace11DrawOverlayEv
   WHAT IT DOES: Draws the overlay while it runs (in a race, before step 6): the three bars
   (four in a wireless battle) at their fade widths, then each visible text of the nine (13 in
   a wireless battle) at its position, filling in the computed ones first: the music track's
   name, its title and artist, the course and rank, the setting and the two times.
   HOW: the bars and their colours are defined in this file and read by name (their loads wait for
   no store), with the group in a local. Case 4 comes first in the switch (retail lays it out
   right after the dispatch) and the two time cases are not the last ones: each ends in a jump, so
   both are ordered alike and share their tail from the third sprintf on. */
void C2DBeforeRace::DrawOverlay()
{
    char buf[4][8];

    if (!g_raceInfo)
        return;
    CScreen *s = GetSwgOverlay();
    if (step >= 6)
        return;
    int n = 9;
    int bars = 3;
    if (List()->GetRaceKind() == 2) {
        n = 13;
        bars = 4;
    }
    for (int i = 0; i < bars; i++) {
        Group *g = group;
        const float *w = fade;
        const Bar *r = &g_beforeRaceBars[i];
        SpriteGroupDrawBar(g,
                           r->x, r->y,
                           g_beforeRaceBarColours[i][0][0], g_beforeRaceBarColours[i][0][1],
                           g_beforeRaceBarColours[i][0][2], g_beforeRaceBarColours[i][0][3],
                           r->x + r->w * w[i], r->y,
                           g_beforeRaceBarColours[i][1][0], g_beforeRaceBarColours[i][1][1],
                           g_beforeRaceBarColours[i][1][2], g_beforeRaceBarColours[i][1][3],
                           r->x, r->y + r->h,
                           g_beforeRaceBarColours[i][2][0], g_beforeRaceBarColours[i][2][1],
                           g_beforeRaceBarColours[i][2][2], g_beforeRaceBarColours[i][2][3],
                           r->x + r->w * w[i], r->y + r->h,
                           g_beforeRaceBarColours[i][3][0], g_beforeRaceBarColours[i][3][1],
                           g_beforeRaceBarColours[i][3][2], g_beforeRaceBarColours[i][3][3]);
    }
    const Item *it = g_beforeRaceTexts;
    for (int i = 0; i < n; i++, it++) {
        if (pos[i] < 0)
            continue;
        int x = it->x;
        int y = it->y;
        int text = it->text;
        int id;
        switch (i) {
        case 4:
            SetTextRef(s, 0, MusicDiscNameTextId(s->v80(), track));
            break;
        case 5:
            course = MusicTrackNumber(s->v80(), track, setting + 1);
            if (track >= 6) {
                SetText(s, 0, " ", 0);
                SetText(s, 1, " ", 0);
            } else {
                SetText(s, 0, " ", 0);
                SetText(s, 1, " ", 0);
                id = it->base + setting;
                SetTextRef(s, 0, id);
                SetTextRef(s, 1, MusicTextEntry(s->v80(), course, 0));
            }
            List()->SetRaceMusicMenu(course);
            break;
        case 10: {
            int mn, sc, ms;
            SplitTime(g_raceInfo->recordTime, &mn, &sc, &ms);
            sprintf(buf[0], "%d", mn);
            sprintf(buf[1], "%02d", sc);
            sprintf(buf[2], "%03d", ms);
            SetText(s, 0, buf[0], 0);
            SetText(s, 1, buf[1], 0);
            SetText(s, 2, buf[2], 0);
            break;
        }
        case 12: {
            int mn, sc, ms;
            SplitTime(g_raceInfo->recordLapTime, &mn, &sc, &ms);
            sprintf(buf[0], "%d", mn);
            sprintf(buf[1], "%02d", sc);
            sprintf(buf[2], "%03d", ms);
            SetText(s, 0, buf[0], 0);
            SetText(s, 1, buf[1], 0);
            SetText(s, 2, buf[2], 0);
            break;
        }
        case 6:
            if (mode == 2) {
                text = g_raceInfo->titleNumber + 0xb722ec;
                id = g_raceNumberTexts[g_raceInfo->titleRaceNumber];
                SetTextRef(s, 0, id);
            } else {
                id = it->base + List()->GetTourNum() - 1;
                if (List()->GetTourNum() >= 40)
                    id = List()->GetTourNum() + 0xe4f162;
                SetTextRef(s, 0, id);
                id = g_raceNumberTexts[List()->GetTourSubNum()];
                SetTextRef(s, 1, id);
            }
            break;
        case 7:
            SetTextRef(s, 0, g_courseNameTexts[List()->GetCourseIndex()]);
            break;
        case 8:
            id = it->base - List()->GetQualifyPosition() + 1;
            if (mode == 2)
                id = 0xb722de;
            SetTextRef(s, 0, id);
            break;
        }

        int frame = race->clock % 10;

        DrawTextFading(s, x, y, 1.0f, 1.0f, 1.0f, 1.0f, text, frame + 480, pos[i], rate[i]);
    }
}

/* @implements 0x10a4d4 us _ZN2Fj9C2DReplay9BindPieceEP5GroupP4Race
   WHAT IT DOES: Binds the piece to its group and race; returns 1. */
int C2DReplay::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    return 1;
}

/* @implements 0x10a4f4 us _ZN2Fj9C2DReplay4DrawEv
   WHAT IT DOES: Nothing; returns 1. */
int C2DReplay::Draw()
{
    return 1;
}

/* @implements 0x10a4fc us _ZN2Fj9C2DReplay9StepPieceEv
   WHAT IT DOES: Nothing; returns 0. */
int C2DReplay::StepPiece()
{
    return 0;
}

/* The replay overlay's bars and their corner colours. Defined here, and read by name in the
   loop, because retail knows them as constants: their loads wait for no store. */
extern const Bar g_replayBars[3] = { { 0, 226, 480, 22 }, { 0, 248, 480, 24 }, { 10, 250, 460, 2 } };
extern const float g_replayBarColours[3][4][4] = {
    { { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 1, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0.1f, 0.1f, 0.1f, 1 }, { 0.1f, 0.1f, 0.1f, 1 } },
};

/* @implements 0x10a504 us _ZN2Fj9C2DReplay11DrawOverlayEv
   WHAT IT DOES: Draws the replay overlay: moves its last three texts for the language, then
   draws its three bars and its four texts.
   HOW: the bars and their colours are defined in this file and read by name: their loads are
   constant ones, which wait for no store and leave the group load its place in the bar loop. */
void C2DReplay::DrawOverlay()
{
    if (GetLanguage() == 2) {
        g_replayTextPlaces[1].x = 393;
        g_replayTextPlaces[2].x = 403;
        g_replayTextPlaces[3].x = 417;
    }
    if (GetLanguage() == 3) {
        g_replayTextPlaces[1].x = 410;
        g_replayTextPlaces[2].x = 420;
        g_replayTextPlaces[3].x = 434;
    }
    if (GetLanguage() == 4) {
        g_replayTextPlaces[1].x = 391;
        g_replayTextPlaces[2].x = 401;
        g_replayTextPlaces[3].x = 415;
    }
    if (GetLanguage() == 5) {
        g_replayTextPlaces[1].x = 415;
        g_replayTextPlaces[2].x = 425;
        g_replayTextPlaces[3].x = 439;
    }
    CScreen *s = GetSwgOverlay();
    for (int i = 0; i < 3; i++) {
        const Bar *r = &g_replayBars[i];
        Group *g = group;
        SpriteGroupDrawBar(g,
                           r->x, r->y,
                           g_replayBarColours[i][0][0], g_replayBarColours[i][0][1],
                           g_replayBarColours[i][0][2], g_replayBarColours[i][0][3],
                           r->x + r->w, r->y,
                           g_replayBarColours[i][1][0], g_replayBarColours[i][1][1],
                           g_replayBarColours[i][1][2], g_replayBarColours[i][1][3],
                           r->x, r->y + r->h,
                           g_replayBarColours[i][2][0], g_replayBarColours[i][2][1],
                           g_replayBarColours[i][2][2], g_replayBarColours[i][2][3],
                           r->x + r->w, r->y + r->h,
                           g_replayBarColours[i][3][0], g_replayBarColours[i][3][1],
                           g_replayBarColours[i][3][2], g_replayBarColours[i][3][3]);
    }
    for (int i = 0; i < 4; i++)
        DrawText(s, g_replayTextPlaces[i].x, g_replayTextPlaces[i].y, g_replayTextIds[i], 1.0f, 1.0f, 1.0f, 1.0f, 480);
}

/* @implements 0x10a74c us _ZN2Fj11C2DAvPlayer9BindPieceEP5GroupP4Race
   WHAT IT DOES: Binds the piece to its group and race; returns 1. */
int C2DAvPlayer::BindPiece(Group *g, Race *r)
{
    C2DDecorationBase::BindPiece(g, r);
    return 1;
}

/* @implements 0x10a76c us _ZN2Fj11C2DAvPlayer4DrawEv
   WHAT IT DOES: Nothing; returns 1. */
int C2DAvPlayer::Draw()
{
    return 1;
}

/* @implements 0x10a774 us _ZN2Fj11C2DAvPlayer9StepPieceEv
   WHAT IT DOES: Nothing; returns 0. */
int C2DAvPlayer::StepPiece()
{
    return 0;
}
}

/* The movie overlay's bars and their corner colours (defined here as the replay's are). */
extern const float g_avPlayerBarColours[5][4][4] = {
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.01f } },
    { { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 1, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0.1f, 0.1f, 0.1f, 1 }, { 0.1f, 0.1f, 0.1f, 1 } },
};
extern const Bar g_avPlayerBars[5] = {
    { 0, 0, 480, 16 }, { 0, 16, 480, 22 }, { 0, 226, 480, 22 }, { 0, 248, 480, 24 }, { 10, 250, 460, 2 },
};

/* @implements 0x10a77c us _ZN2Fj11C2DAvPlayer11DrawOverlayEv
   WHAT IT DOES: Draws the movie overlay: its five bars, then its 16 texts in the system
   language, filling in the movie's title, disc and track first and stepping the two flag
   texts back when their flags are set.
   HOW: the bars as in 0x10a504. */
void Fj::C2DAvPlayer::DrawOverlay()
{
    const Item *it = g_avPlayerTextsEnglish;
    if (GetLanguage() == 2)
        it = g_avPlayerTextsLanguage2;
    if (GetLanguage() == 3)
        it = g_avPlayerTextsLanguage3;
    if (GetLanguage() == 4)
        it = g_avPlayerTextsLanguage4;
    if (GetLanguage() == 5)
        it = g_avPlayerTextsLanguage5;
    CScreen *s = GetMainMenu();
    for (int i = 0; i < 5; i++) {
        const Bar *r = &g_avPlayerBars[i];
        Group *g = group;
        SpriteGroupDrawBar(g,
                           r->x, r->y,
                           g_avPlayerBarColours[i][0][0], g_avPlayerBarColours[i][0][1],
                           g_avPlayerBarColours[i][0][2], g_avPlayerBarColours[i][0][3],
                           r->x + r->w, r->y,
                           g_avPlayerBarColours[i][1][0], g_avPlayerBarColours[i][1][1],
                           g_avPlayerBarColours[i][1][2], g_avPlayerBarColours[i][1][3],
                           r->x, r->y + r->h,
                           g_avPlayerBarColours[i][2][0], g_avPlayerBarColours[i][2][1],
                           g_avPlayerBarColours[i][2][2], g_avPlayerBarColours[i][2][3],
                           r->x + r->w, r->y + r->h,
                           g_avPlayerBarColours[i][3][0], g_avPlayerBarColours[i][3][1],
                           g_avPlayerBarColours[i][3][2], g_avPlayerBarColours[i][3][3]);
    }
    int disc = g_avPlayer.disc;
    int track = g_avPlayer.track;
    int title = g_avPlayer.title;
    for (int i = 0; i < 16; i++, it++) {
        int x = it->x;
        int y = it->y;
        int text = it->text;
        int id;
        switch (i) {
        case 9:
            id = MusicTextEntry(s->v80(), title, 1);
            SetTextRef(s, 0, id);
            break;
        case 10:
            id = MusicDiscNameTextId(s->v80(), disc);
            SetTextRef(s, 0, id);
            break;
        case 11:
            if (track >= 0) {
                id = it->base + track;
                SetTextRef(s, 0, id);
            } else
                SetText(s, 0, "", 0);
            id = MusicTextEntry(s->v80(), title, 0);
            SetTextRef(s, 1, id);
            break;
        case 14:
            text -= g_avPlayer.on0 != 0;
            break;
        case 15:
            text -= g_avPlayer.on1 != 0;
            break;
        }
        DrawText(s, x, y, text, 1.0f, 1.0f, 1.0f, 1.0f, 480);
    }
}

/* @implements 0x10aabc us _ZN2Fj13C2DBeforeRaceD1Ev
   WHAT IT DOES: The destructor. */
/* @implements 0x10aacc us _ZN2Fj13C2DBeforeRaceD0Ev
   WHAT IT DOES: The deleting destructor. */
/* @implements 0x10aaf4 us _ZN2Fj13C2DBeforeRace9PieceKindEv
   WHAT IT DOES: The piece type, 20. */
/* @implements 0x10aafc us _ZN2Fj9C2DReplayD1Ev
   WHAT IT DOES: The destructor. */
/* @implements 0x10ab0c us _ZN2Fj9C2DReplayD0Ev
   WHAT IT DOES: The deleting destructor. */
/* @implements 0x10ab34 us _ZN2Fj9C2DReplay9PieceKindEv
   WHAT IT DOES: The piece type, 21. */
/* @implements 0x10ab3c us _ZN2Fj11C2DAvPlayerD1Ev
   WHAT IT DOES: The destructor. */
/* @implements 0x10ab4c us _ZN2Fj11C2DAvPlayerD0Ev
   WHAT IT DOES: The deleting destructor. */
/* @implements 0x10ab74 us _ZN2Fj11C2DAvPlayer9PieceKindEv
   WHAT IT DOES: The piece type, 22. */
