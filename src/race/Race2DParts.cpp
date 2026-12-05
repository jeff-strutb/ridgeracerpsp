/* The race overlay's piece list (retail 0x0f52a4 to 0x0f6534). It holds up to 32 of the
   overlay's pieces (Fj::C2DDecorationBase objects: lap counter, position, timers, the course
   map, the meters...), creates the set of pieces each kind of overlay shows, binds, steps,
   draws and frees them, and passes the overlay's messages on to them. The list belongs to an
   overlay (Fj::CRace2DBase), whose race kind, settings and timers it reads through small
   accessors. */

extern "C" {
void ResetBlink(void *b);
void StepBlink(void *b);
}

/* The game's settings that pause the race. */
struct GameFlags {
    char pad0[11];
    unsigned char pauseMenuOpen;   /* set while the race's pause menu is open */
    unsigned char paused;
};
extern GameFlags *g_mainLoopJob;

/* The race in progress (null outside a race). */
struct RaceInfo {
    char m0[20];
    int m20;   /* the race's kind */
};
extern RaceInfo *g_raceInfo;
extern int g_raceMusicMenu;

namespace Fj {

class C2DList;

/* A piece of the overlay (src/race/Decoration2D.cpp). */
class C2DDecorationBase {
public:
    C2DDecorationBase()
    {
        race = 0;
        group = 0;
        on = 1;
    }
    virtual ~C2DDecorationBase();
    virtual int C2DDecorationBase9PieceKind();
    virtual void C2DDecorationBase11SpriteCount();
    virtual void C2DDecorationBase12SpriteHandle();
    virtual int C2DDecorationBase9BindPiece(void *group, C2DList *list);
    virtual int Free() = 0;
    virtual int C2DDecorationBase9StepPiece();
    virtual void C2DDecorationBase11DrawOverlay();
    virtual void v9();
    virtual void v10();
    virtual void v11(float t);
    void ShowAllSprites(unsigned char on);

    C2DList *race;
    void *group;
    unsigned char on;
    int state;
    int start;
};

/* The overlay's pieces (each its own object file); only their sizes and vtables matter
   here. */
class C2DCourseMapNormal : public C2DDecorationBase {
public:
    virtual ~C2DCourseMapNormal();
    virtual int Free();
    char own[52];
};
class C2DCourseMapWbattle : public C2DDecorationBase {
public:
    virtual ~C2DCourseMapWbattle();
    virtual int Free();
    char own[48];
};
class C2DTimeLimit : public C2DDecorationBase {
public:
    virtual ~C2DTimeLimit();
    virtual int Free();
    char own[8];
};
class C2DLapTime : public C2DDecorationBase {
public:
    virtual ~C2DLapTime();
    virtual int Free();
    char own[4];
};
class C2DNitro : public C2DDecorationBase {
public:
    virtual ~C2DNitro();
    virtual int Free();
    char own[48];
};
class C2DTotalTime : public C2DDecorationBase {
public:
    virtual ~C2DTotalTime();
    virtual int Free();
    char own[4];
};
class C2DRecordTime : public C2DDecorationBase {
public:
    virtual ~C2DRecordTime();
    virtual int Free();
    char own[4];
};
class C2DPosition : public C2DDecorationBase {
public:
    virtual ~C2DPosition();
    virtual int Free();
    char own[24];
};
class C2DPositionTour : public C2DDecorationBase {
public:
    virtual ~C2DPositionTour();
    virtual int Free();
    char own[24];
};
class C2DLap : public C2DDecorationBase {
public:
    virtual ~C2DLap();
    virtual int Free();
    char own[24];
};
class C2DFlag : public C2DDecorationBase {
public:
    virtual ~C2DFlag();
    virtual int Free();
    char own[8];
};
class C2DRaceInfo : public C2DDecorationBase {
public:
    virtual ~C2DRaceInfo();
    virtual int Free();
    char own[8];
};
class C2DRaceInfoStart : public C2DDecorationBase {
public:
    virtual ~C2DRaceInfoStart();
    virtual int Free();
    char own[16];
};
class C2DRaceInfoFinish : public C2DDecorationBase {
public:
    virtual ~C2DRaceInfoFinish();
    virtual int Free();
    char own[4];
};
class C2DInfoWin : public C2DDecorationBase {
public:
    virtual ~C2DInfoWin();
    virtual int Free();
    char own[200];
};
class C2DAnalogMeter : public C2DDecorationBase {
public:
    virtual ~C2DAnalogMeter();
    virtual int Free();
    char own[48];
};
class C2DDigitalMeter : public C2DDecorationBase {
public:
    virtual ~C2DDigitalMeter();
    virtual int Free();
    char own[48];
};
class C2DPacmanMeter : public C2DDecorationBase {
public:
    virtual ~C2DPacmanMeter();
    virtual int Free();
    char own[48];
};
class C2DRallyXMeter : public C2DDecorationBase {
public:
    virtual ~C2DRallyXMeter();
    virtual int Free();
    char own[28];
};
class C2DBeforeRace : public C2DDecorationBase {
public:
    virtual ~C2DBeforeRace();
    virtual int Free();
    char own[144];
};
class C2DReplay : public C2DDecorationBase {
public:
    virtual ~C2DReplay();
    virtual int Free();
};
class C2DAvPlayer : public C2DDecorationBase {
public:
    virtual ~C2DAvPlayer();
    virtual int Free();
};
class C2DAllTime : public C2DDecorationBase {
public:
    virtual ~C2DAllTime();
    virtual int Free();
    char own[248];
};

/* The overlay the list belongs to. */
struct COwner {
    char pad0[8];
    int raceKind;
    int qualifyPosition;
    int tourNum;
    int tourSubNum;
    int startLevel;
    int panelType;   /* the car's panel type: 20 and 21 are the Pac-Man and Rally-X meters */
    int courseIndex;
    int courseMirrored;
    int recordsShown;
    char pad44[1540];
    void *spriteGroup;
};

class C2DList {
public:
    int Build(int kind, COwner *owner);
    int CreateNormalPieces(COwner *owner);
    int CreateLapPieces(COwner *owner);
    int CreateWirelessBattlePieces(COwner *owner);
    int CreateTourPieces(COwner *owner);
    int CreateReplayPieces(COwner *owner);
    int CreateAvPlayerPieces(COwner *owner);
    int FreePieces();
    int StepPieces();
    void DrawPieces();
    void Clear();
    void BindPieces();
    int CreatePiece(int id);
    int AddPiece(C2DDecorationBase *p);
    void ShowPieceKind(int id, unsigned char on);
    int GetStartLevel();
    int GetPanelType();
    int GetCourseIndex();
    int GetTourNum();
    int GetTourSubNum();
    int GetQualifyPosition();
    int GetRaceKind();
    int IsCourseMirrored();
    int f_0f6468();
    int f_0f6494();
    void SetRaceMusicMenu(int v);
    int GetRaceMusicMenu();
    void SetRecordsShown(int v);
    int GetRecordsShown();
    void ClearRecordsShown();

    C2DDecorationBase *piece[32];
    int count;
    COwner *owner;
    char blink[20];
};

/* @implements 0x0f52a4 us _ZN2Fj7C2DList5BuildEiPNS_6COwnerE
   WHAT IT DOES: Sets the list up for an overlay: clears it, creates the pieces of the given
   kind of overlay (0 to 3 the race overlays, 4 and 5 the movie overlays), binds them to the
   overlay and resets the list's blink. Returns 1. */
int C2DList::Build(int kind, COwner *o)
{
    owner = o;
    Clear();
    switch (kind) {
    case 4:
        CreateAvPlayerPieces(owner);
        break;
    case 0:
        CreateNormalPieces(owner);
        break;
    case 1:
        CreateLapPieces(owner);
        break;
    case 2:
        CreateWirelessBattlePieces(owner);
        break;
    case 3:
        CreateTourPieces(owner);
        break;
    case 5:
        CreateReplayPieces(owner);
        break;
    }
    BindPieces();
    ResetBlink(blink);
    return 1;
}

/* @implements 0x0f5380 us _ZN2Fj7C2DList18CreateNormalPiecesEPNS_6COwnerE
   WHAT IT DOES: Creates the pieces of the first race overlay: the common pieces, piece 8 and
   piece 20, then the course map for the panel type (18 for type 20, 19 for type 21, 17 for
   types 2, 4, 6, 11, 13, 15, 18 and 19, otherwise 16). Returns 1. */
int C2DList::CreateNormalPieces(COwner *o)
{
    CreatePiece(3);
    CreatePiece(4);
    CreatePiece(5);
    CreatePiece(6);
    CreatePiece(7);
    CreatePiece(11);
    CreatePiece(12);
    CreatePiece(13);
    CreatePiece(15);
    CreatePiece(23);
    CreatePiece(1);
    CreatePiece(8);
    CreatePiece(20);
    if (GetPanelType() == 20)
        CreatePiece(18);
    else if (GetPanelType() == 21)
        CreatePiece(19);
    else if (GetPanelType() == 2 || GetPanelType() == 4 || GetPanelType() == 6 || GetPanelType() == 11 ||
             GetPanelType() == 13 || GetPanelType() == 15 || GetPanelType() == 18 || GetPanelType() == 19)
        CreatePiece(17);
    else
        CreatePiece(16);
    return 1;
}

/* @implements 0x0f5520 us _ZN2Fj7C2DList15CreateLapPiecesEPNS_6COwnerE
   WHAT IT DOES: Creates the pieces of the second race overlay: as the first, with piece 10 in
   place of piece 8. Returns 1. */
int C2DList::CreateLapPieces(COwner *o)
{
    CreatePiece(3);
    CreatePiece(4);
    CreatePiece(5);
    CreatePiece(6);
    CreatePiece(7);
    CreatePiece(11);
    CreatePiece(12);
    CreatePiece(13);
    CreatePiece(15);
    CreatePiece(23);
    CreatePiece(1);
    CreatePiece(10);
    CreatePiece(20);
    if (GetPanelType() == 20)
        CreatePiece(18);
    else if (GetPanelType() == 21)
        CreatePiece(19);
    else if (GetPanelType() == 2 || GetPanelType() == 4 || GetPanelType() == 6 || GetPanelType() == 11 ||
             GetPanelType() == 13 || GetPanelType() == 15 || GetPanelType() == 18 || GetPanelType() == 19)
        CreatePiece(17);
    else
        CreatePiece(16);
    return 1;
}

/* @implements 0x0f56c0 us _ZN2Fj7C2DList26CreateWirelessBattlePiecesEPNS_6COwnerE
   WHAT IT DOES: Creates the pieces of the third race overlay: the common pieces, pieces 2 and 8
   (no piece 1 or 20), then the course map for the panel type. Returns 1. */
int C2DList::CreateWirelessBattlePieces(COwner *o)
{
    CreatePiece(3);
    CreatePiece(4);
    CreatePiece(5);
    CreatePiece(6);
    CreatePiece(7);
    CreatePiece(11);
    CreatePiece(12);
    CreatePiece(13);
    CreatePiece(15);
    CreatePiece(23);
    CreatePiece(2);
    CreatePiece(8);
    if (GetPanelType() == 20)
        CreatePiece(18);
    else if (GetPanelType() == 21)
        CreatePiece(19);
    else if (GetPanelType() == 2 || GetPanelType() == 4 || GetPanelType() == 6 || GetPanelType() == 11 ||
             GetPanelType() == 13 || GetPanelType() == 15 || GetPanelType() == 18 || GetPanelType() == 19)
        CreatePiece(17);
    else
        CreatePiece(16);
    return 1;
}

/* @implements 0x0f5854 us _ZN2Fj7C2DList16CreateTourPiecesEPNS_6COwnerE
   WHAT IT DOES: Creates the pieces of the fourth race overlay: as the first, with piece 9 in
   place of piece 8. Returns 1. */
int C2DList::CreateTourPieces(COwner *o)
{
    CreatePiece(3);
    CreatePiece(4);
    CreatePiece(5);
    CreatePiece(6);
    CreatePiece(7);
    CreatePiece(11);
    CreatePiece(12);
    CreatePiece(13);
    CreatePiece(15);
    CreatePiece(23);
    CreatePiece(1);
    CreatePiece(9);
    CreatePiece(20);
    if (GetPanelType() == 20)
        CreatePiece(18);
    else if (GetPanelType() == 21)
        CreatePiece(19);
    else if (GetPanelType() == 2 || GetPanelType() == 4 || GetPanelType() == 6 || GetPanelType() == 11 ||
             GetPanelType() == 13 || GetPanelType() == 15 || GetPanelType() == 18 || GetPanelType() == 19)
        CreatePiece(17);
    else
        CreatePiece(16);
    return 1;
}

/* @implements 0x0f59f4 us _ZN2Fj7C2DList18CreateReplayPiecesEPNS_6COwnerE
   WHAT IT DOES: Creates the piece of the second movie overlay (piece 21). Returns 1. */
int C2DList::CreateReplayPieces(COwner *o)
{
    CreatePiece(21);
    return 1;
}

/* @implements 0x0f5a14 us _ZN2Fj7C2DList20CreateAvPlayerPiecesEPNS_6COwnerE
   WHAT IT DOES: Creates the piece of the first movie overlay (piece 22). Returns 1. */
int C2DList::CreateAvPlayerPieces(COwner *o)
{
    CreatePiece(22);
    return 1;
}

/* @implements 0x0f5a34 us _ZN2Fj7C2DList10FreePiecesEv
   WHAT IT DOES: Frees every piece (its own release, then deletes it) and empties the list.
   Returns 1.
   Matched by the slot-24 method returning int (Race2DPieces.cpp's Draw returns int): the
   call then sets v0, so the piece and its vtable go to v1 and the call address to v0. */
int C2DList::FreePieces()
{
    for (int i = 0; i < 32; i++) {
        if (piece[i]) {
            piece[i]->Free();
            delete piece[i];
            piece[i] = 0;
        }
    }
    count = 0;
    return 1;
}

/* @implements 0x0f5ac8 us _ZN2Fj7C2DList10StepPiecesEv
   WHAT IT DOES: Steps the list once a frame unless the game is paused: advances the blink
   and steps every piece. Returns 0.
   Matched by C2DDecorationBase9StepPiece returning int (as in Race2DPieces.cpp): the call's v0 result moves
   the count to a1 and each piece to v1. */
int C2DList::StepPieces()
{
    GameFlags *g = g_mainLoopJob;
    if (g->pauseMenuOpen || g->paused)
        return 0;
    StepBlink(blink);
    for (int i = 0; i < count; i++)
        if (piece[i])
            piece[i]->C2DDecorationBase9StepPiece();
    return 0;
}

/* @implements 0x0f5b70 us _ZN2Fj7C2DList10DrawPiecesEv
   WHAT IT DOES: Draws every piece. */
void C2DList::DrawPieces()
{
    for (int i = 0; i < count; i++)
        if (piece[i])
            piece[i]->C2DDecorationBase11DrawOverlay();
}

/* @implements 0x0f5be8 us _ZN2Fj7C2DList5ClearEv
   WHAT IT DOES: Empties the list. */
void C2DList::Clear()
{
    for (int i = 0; i < 32; i++)
        piece[i] = 0;
    count = 0;
}

/* @implements 0x0f5c08 us _ZN2Fj7C2DList10BindPiecesEv
   WHAT IT DOES: Binds every piece to the overlay's sprite group and the list and, during a
   race, starts every piece's animation at time zero.
   C2DDecorationBase9BindPiece returning int (as in Race2DPieces.cpp) put the piece in v1: 12 -> 8 words.
   Remaining difference: the first loop's call block. Retail loads owner, the vtable, then
   owner->spriteGroup into a1 and the method into v0 (jalr v0, nop slot); here the vtable first,
   the method into a3 and spriteGroup in the jalr slot, one word longer. Fixed 2026-11-16: spriteGroup
   read into a local before the call, so it is loaded before the method and owner and method
   share v0 (the reuse is what keeps retail's jalr slot a nop): byte-exact. */
void C2DList::BindPieces()
{
    for (int i = 0; i < count; i++)
        if (piece[i]) {
            void *g = owner->spriteGroup;

            piece[i]->C2DDecorationBase9BindPiece(g, this);
        }
    if (g_raceInfo) {
        for (int i = 0; i < count; i++)
            if (piece[i])
                piece[i]->v11(0);
    }
}

/* @implements 0x0f5ce4 us _ZN2Fj7C2DList11CreatePieceEi
   WHAT IT DOES: Creates piece id (1 to 23: the course maps, the timers, the nitro gauge, the
   position and lap counters, the flag, the race information panels, the meters, the before
   race panel, the replay and movie marks and the all time panel) and adds it to the list.
   Returns its place, or -1 for an unknown id or a full list. */
int C2DList::CreatePiece(int id)
{
    int r = -1;
    switch (id) {
    case 1:
        r = AddPiece(new C2DCourseMapNormal);
        break;
    case 2:
        r = AddPiece(new C2DCourseMapWbattle);
        break;
    case 3:
        r = AddPiece(new C2DTimeLimit);
        break;
    case 4:
        r = AddPiece(new C2DLapTime);
        break;
    case 5:
        r = AddPiece(new C2DNitro);
        break;
    case 6:
        r = AddPiece(new C2DTotalTime);
        break;
    case 7:
        r = AddPiece(new C2DRecordTime);
        break;
    case 8:
        r = AddPiece(new C2DPosition);
        break;
    case 9:
        r = AddPiece(new C2DPositionTour);
        break;
    case 10:
        r = AddPiece(new C2DLap);
        break;
    case 11:
        r = AddPiece(new C2DFlag);
        break;
    case 12:
        r = AddPiece(new C2DRaceInfo);
        break;
    case 13:
        r = AddPiece(new C2DRaceInfoStart);
        break;
    case 14:
        r = AddPiece(new C2DRaceInfoFinish);
        break;
    case 15:
        r = AddPiece(new C2DInfoWin);
        break;
    case 16:
        r = AddPiece(new C2DAnalogMeter);
        break;
    case 17:
        r = AddPiece(new C2DDigitalMeter);
        break;
    case 18:
        r = AddPiece(new C2DPacmanMeter);
        break;
    case 19:
        r = AddPiece(new C2DRallyXMeter);
        break;
    case 20:
        r = AddPiece(new C2DBeforeRace);
        break;
    case 21:
        r = AddPiece(new C2DReplay);
        break;
    case 22:
        r = AddPiece(new C2DAvPlayer);
        break;
    case 23:
        r = AddPiece(new C2DAllTime);
        break;
    }
    return r;
}

/* @draft 0x0f62e4 us _ZN2Fj7C2DList8AddPieceEPNS_17C2DDecorationBaseE
   WHAT IT DOES: Adds a piece to the list (up to 31). Returns its place, or -1 when the list
   is full.
   Remaining difference: allocation; retail sets the -1 result first into t0 and builds the
   slot address in a2 and the new count in a3 (here a3, a2 and v0, the -1 in the branch
   slot).
   Diagnosis (2026-11-16, greg): here the new count (reg 190) is local to its block and takes
   v0, global order is 185 182 184 189 183 so r (184) gets a2 and the slot (189) a3. Retail's
   a2 slot / a3 count / t0 r means its count+1 was a global pseudo ranked above r, and r
   came last; the source shape that makes count+1 cross a block (or r rank lowest) is not
   yet found. No change made. */
int C2DList::AddPiece(C2DDecorationBase *p)
{
    int r = -1;
    int n = count;
    if (n != 31) {
        piece[n] = p;
        r = n;
        count = n + 1;
    }
    return r;
}

/* @implements 0x0f6314 us _ZN2Fj7C2DList13ShowPieceKindEih
   WHAT IT DOES: Passes an on/off message to every piece whose id is id. */
void C2DList::ShowPieceKind(int id, unsigned char on)
{
    for (int i = 0; i < count; i++)
        if (piece[i]->C2DDecorationBase9PieceKind() == id)
            piece[i]->ShowAllSprites(on);
}

/* @implements 0x0f63a8 us _ZN2Fj7C2DList13GetStartLevelEv
   WHAT IT DOES: The overlay's start level, which the pieces wait to reach 16 before their slide-in (0 without an overlay). */
int C2DList::GetStartLevel()
{
    if (owner)
        return owner->startLevel;
    return 0;
}

/* @implements 0x0f63c0 us _ZN2Fj7C2DList12GetPanelTypeEv
   WHAT IT DOES: The overlay's panel type (the car's meter style; 0 without an overlay). */
int C2DList::GetPanelType()
{
    if (owner)
        return owner->panelType;
    return 0;
}

/* @implements 0x0f63d8 us _ZN2Fj7C2DList14GetCourseIndexEv
   WHAT IT DOES: The overlay's course index in the course list (0 without an overlay). */
int C2DList::GetCourseIndex()
{
    if (owner)
        return owner->courseIndex;
    return 0;
}

/* @implements 0x0f63f0 us _ZN2Fj7C2DList10GetTourNumEv
   WHAT IT DOES: The overlay's tour number (0 without an overlay). */
int C2DList::GetTourNum()
{
    if (owner)
        return owner->tourNum;
    return 0;
}

/* @implements 0x0f6408 us _ZN2Fj7C2DList13GetTourSubNumEv
   WHAT IT DOES: The overlay's tour sub number (0 without an overlay). */
int C2DList::GetTourSubNum()
{
    if (owner)
        return owner->tourSubNum;
    return 0;
}

/* @implements 0x0f6420 us _ZN2Fj7C2DList18GetQualifyPositionEv
   WHAT IT DOES: The position the player must beat in a tour race (0 without an overlay). */
int C2DList::GetQualifyPosition()
{
    if (owner)
        return owner->qualifyPosition;
    return 0;
}

/* @implements 0x0f6438 us _ZN2Fj7C2DList11GetRaceKindEv
   WHAT IT DOES: The overlay's race kind, 1 to 5 (0 without an overlay). */
int C2DList::GetRaceKind()
{
    if (owner)
        return owner->raceKind;
    return 0;
}

/* @implements 0x0f6450 us _ZN2Fj7C2DList16IsCourseMirroredEv
   WHAT IT DOES: Whether the course runs mirrored (0 without an overlay). */
int C2DList::IsCourseMirrored()
{
    if (owner)
        return owner->courseMirrored;
    return 0;
}

/* @draft 0x0f6468 us _ZN2Fj7C2DList8f_0f6468Ev
   WHAT IT DOES: Returns 1 when a race is running and it is of kind 1.
   Remaining difference: retail loads the compared kind 1 separately from the result's 1
   (li a0,1 and li v0,1); here one register holds both. The same spelling for kind 2
   (0x0f6494) is byte-exact.
   Diagnosis (2026-11-16): cse1 (.09.cse) replaces the compare's constant pseudo with r (reg
   183, set to 1 in the same extended block), so one register holds both. Retail's li v0,1
   sits after the lw, as if the 1 were still a separate value at reload. No source lever
   found that keeps r out of cse's const_int 1 class; untried: r of another type/mode. */
int C2DList::f_0f6468()
{
    int r = 1;
    if (!g_raceInfo || g_raceInfo->m20 != 1)
        r = 0;
    return r;
}

/* @implements 0x0f6494 us _ZN2Fj7C2DList8f_0f6494Ev
   WHAT IT DOES: Returns 1 when a race is running and it is of kind 2. */
int C2DList::f_0f6494()
{
    int r = 1;
    if (!g_raceInfo || g_raceInfo->m20 != 2)
        r = 0;
    return r;
}

/* @implements 0x0f64c0 us _ZN2Fj7C2DList16SetRaceMusicMenuEi
   WHAT IT DOES: With an overlay, sets the race music menu number g_raceMusicMenu. */
void C2DList::SetRaceMusicMenu(int v)
{
    if (owner)
        g_raceMusicMenu = v;
}

/* @implements 0x0f64d8 us _ZN2Fj7C2DList16GetRaceMusicMenuEv
   WHAT IT DOES: The shared overlay setting g_raceMusicMenu (1 without an overlay). */
int C2DList::GetRaceMusicMenu()
{
    if (owner)
        return g_raceMusicMenu;
    return 1;
}

/* @implements 0x0f64f4 us _ZN2Fj7C2DList15SetRecordsShownEi
   WHAT IT DOES: With an overlay, sets its records-shown flag. */
void C2DList::SetRecordsShown(int v)
{
    if (owner)
        owner->recordsShown = v;
}

/* @implements 0x0f6508 us _ZN2Fj7C2DList15GetRecordsShownEv
   WHAT IT DOES: The overlay's records-shown flag (0 without an overlay). */
int C2DList::GetRecordsShown()
{
    if (owner)
        return owner->recordsShown;
    return 0;
}

/* @implements 0x0f6520 us _ZN2Fj7C2DList17ClearRecordsShownEv
   WHAT IT DOES: With an overlay, clears its records-shown flag. */
void C2DList::ClearRecordsShown()
{
    if (owner)
        owner->recordsShown = 0;
}

}
