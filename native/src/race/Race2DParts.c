/* The pieces of an overlay: which ones each kind of race has, and what they ask of the overlay. */
#include "race/Race2DParts.h"

#include <stdlib.h>

#include "race/Race2DBase.h"
#include "race/Race2DBeforeRace.h"
#include "race/Race2DMeters.h"
#include "race/Race2DPieces.h"
#include "sequence/InfoBase.h"
#include "sequence/RaceSetup.h"
#include "system/MainLoopJob.h"

void C2DList_Init(C2DList *self)
{
    self->count = 0;
    self->owner = NULL;
}

/* @from 0x0f52a4 */
int32_t C2DList_Build(C2DList *self, int32_t kind, CRace2DBase *o)
{
    self->owner = o;
    C2DList_Clear(self);
    switch (kind) {
    case 4:
        C2DList_CreateAvPlayerPieces(self, self->owner);
        break;
    case 0:
        C2DList_CreateNormalPieces(self, self->owner);
        break;
    case 1:
        C2DList_CreateLapPieces(self, self->owner);
        break;
    case 2:
        C2DList_CreateWirelessBattlePieces(self, self->owner);
        break;
    case 3:
        C2DList_CreateTourPieces(self, self->owner);
        break;
    case 5:
        C2DList_CreateReplayPieces(self, self->owner);
        break;
    }
    C2DList_BindPieces(self);
    ResetBlink(&self->blink);
    return 1;
}

/* What every race shows. */
static void CreateCommonPieces(C2DList *self)
{
    C2DList_CreatePiece(self, PIECE_TIME_LIMIT);
    C2DList_CreatePiece(self, PIECE_LAP_TIME);
    C2DList_CreatePiece(self, PIECE_NITRO);
    C2DList_CreatePiece(self, PIECE_TOTAL_TIME);
    C2DList_CreatePiece(self, PIECE_RECORD_TIME);
    C2DList_CreatePiece(self, PIECE_FLAG);
    C2DList_CreatePiece(self, PIECE_RACE_INFO);
    C2DList_CreatePiece(self, PIECE_RACE_INFO_START);
    C2DList_CreatePiece(self, PIECE_INFO_WINDOW);
    C2DList_CreatePiece(self, PIECE_ALL_TIME);
}

/* The meter of the car. */
static void CreateMeter(C2DList *self)
{
    switch (C2DList_GetPanelType(self)) {
    case 20:
        C2DList_CreatePiece(self, PIECE_PACMAN_METER);
        break;
    case 21:
        C2DList_CreatePiece(self, PIECE_RALLYX_METER);
        break;
    case 2: case 4: case 6: case 11: case 13: case 15: case 18: case 19:
        C2DList_CreatePiece(self, PIECE_DIGITAL_METER);
        break;
    default:
        C2DList_CreatePiece(self, PIECE_ANALOG_METER);
        break;
    }
}

/* @from 0x0f5380 */
int32_t C2DList_CreateNormalPieces(C2DList *self, CRace2DBase *o)
{
    (void)o;
    CreateCommonPieces(self);
    C2DList_CreatePiece(self, PIECE_COURSE_MAP);
    C2DList_CreatePiece(self, PIECE_POSITION);
    C2DList_CreatePiece(self, PIECE_BEFORE_RACE);
    CreateMeter(self);
    return 1;
}

/* @from 0x0f5520 */
int32_t C2DList_CreateLapPieces(C2DList *self, CRace2DBase *o)
{
    (void)o;
    CreateCommonPieces(self);
    C2DList_CreatePiece(self, PIECE_COURSE_MAP);
    C2DList_CreatePiece(self, PIECE_LAP);
    C2DList_CreatePiece(self, PIECE_BEFORE_RACE);
    CreateMeter(self);
    return 1;
}

/* @from 0x0f56c0 */
int32_t C2DList_CreateWirelessBattlePieces(C2DList *self, CRace2DBase *o)
{
    (void)o;
    CreateCommonPieces(self);
    C2DList_CreatePiece(self, PIECE_COURSE_MAP_WBATTLE);
    C2DList_CreatePiece(self, PIECE_POSITION);
    CreateMeter(self);
    return 1;
}

/* @from 0x0f5854 */
int32_t C2DList_CreateTourPieces(C2DList *self, CRace2DBase *o)
{
    (void)o;
    CreateCommonPieces(self);
    C2DList_CreatePiece(self, PIECE_COURSE_MAP);
    C2DList_CreatePiece(self, PIECE_POSITION_TOUR);
    C2DList_CreatePiece(self, PIECE_BEFORE_RACE);
    CreateMeter(self);
    return 1;
}

/* @from 0x0f59f4 */
int32_t C2DList_CreateReplayPieces(C2DList *self, CRace2DBase *o)
{
    (void)o;
    C2DList_CreatePiece(self, PIECE_REPLAY);
    return 1;
}

/* @from 0x0f5a14 */
int32_t C2DList_CreateAvPlayerPieces(C2DList *self, CRace2DBase *o)
{
    (void)o;
    C2DList_CreatePiece(self, PIECE_AV_PLAYER);
    return 1;
}

/* @from 0x0f5a34 */
int32_t C2DList_FreePieces(C2DList *self)
{
    for (int32_t i = 0; i < C2D_LIST_PIECES; i++) {
        C2DDecorationBase *p = self->piece[i];

        if (p) {
            p->vt->Draw(p);
            p->vt->Delete(p);
            self->piece[i] = NULL;
        }
    }
    self->count = 0;
    return 1;
}

/* @from 0x0f5ac8
   Nothing moves while the game is paused. */
int32_t C2DList_StepPieces(C2DList *self)
{
    CMainLoopJob *g = g_mainLoopJob;

    if (g->pauseMenuOpen || g->paused)
        return 0;
    StepBlink(&self->blink);
    for (int32_t i = 0; i < self->count; i++)
        if (self->piece[i])
            self->piece[i]->vt->StepPiece(self->piece[i]);
    return 0;
}

/* @from 0x0f5b70
   Each piece draws by the edge of the window it sits at. */
void C2DList_DrawPieces(C2DList *self)
{
    GfxList *l = gfx_frame();

    for (int32_t i = 0; i < self->count; i++) {
        C2DDecorationBase *p = self->piece[i];

        if (p) {
            gfx_anchor(l, p->vt->anchor);
            gfx_object(l, NULL, 0);
            p->vt->DrawOverlay(p);
        }
    }
    gfx_object(l, NULL, 0);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
}

/* @from 0x0f5be8 */
void C2DList_Clear(C2DList *self)
{
    for (int32_t i = 0; i < C2D_LIST_PIECES; i++)
        self->piece[i] = NULL;
    self->count = 0;
}

/* @from 0x0f5c08
   Gives the pieces their sprites. In a race they begin slid out. */
void C2DList_BindPieces(C2DList *self)
{
    for (int32_t i = 0; i < self->count; i++)
        if (self->piece[i])
            self->piece[i]->vt->BindPiece(self->piece[i], self->owner->movie, self);
    if (g_raceInfo) {
        for (int32_t i = 0; i < self->count; i++)
            if (self->piece[i])
                self->piece[i]->vt->SlideIn(self->piece[i], 0);
    }
}

/* @from 0x0f5ce4
   A new piece in the list: its place, or -1. */
int32_t C2DList_CreatePiece(C2DList *self, int32_t id)
{
    C2DDecorationBase *p = NULL;
    int32_t r;

    switch (id) {
#define PIECE(KIND, T) \
    case KIND: { \
        T *t = calloc(1, sizeof *t); \
        if (!t) \
            return -1; \
        T##_Init(t); \
        p = (C2DDecorationBase *)t; \
        break; \
    }
    PIECE(PIECE_COURSE_MAP, C2DCourseMapNormal)
    PIECE(PIECE_COURSE_MAP_WBATTLE, C2DCourseMapWbattle)
    PIECE(PIECE_TIME_LIMIT, C2DTimeLimit)
    PIECE(PIECE_LAP_TIME, C2DLapTime)
    PIECE(PIECE_NITRO, C2DNitro)
    PIECE(PIECE_TOTAL_TIME, C2DTotalTime)
    PIECE(PIECE_RECORD_TIME, C2DRecordTime)
    PIECE(PIECE_POSITION, C2DPosition)
    PIECE(PIECE_POSITION_TOUR, C2DPositionTour)
    PIECE(PIECE_LAP, C2DLap)
    PIECE(PIECE_FLAG, C2DFlag)
    PIECE(PIECE_RACE_INFO, C2DRaceInfo)
    PIECE(PIECE_RACE_INFO_START, C2DRaceInfoStart)
    PIECE(PIECE_RACE_INFO_FINISH, C2DRaceInfoFinish)
    PIECE(PIECE_INFO_WINDOW, C2DInfoWin)
    PIECE(PIECE_ANALOG_METER, C2DAnalogMeter)
    PIECE(PIECE_DIGITAL_METER, C2DDigitalMeter)
    PIECE(PIECE_PACMAN_METER, C2DPacmanMeter)
    PIECE(PIECE_RALLYX_METER, C2DRallyXMeter)
    PIECE(PIECE_BEFORE_RACE, C2DBeforeRace)
    PIECE(PIECE_REPLAY, C2DReplay)
    PIECE(PIECE_AV_PLAYER, C2DAvPlayer)
    PIECE(PIECE_ALL_TIME, C2DAllTime)
#undef PIECE
    default:
        return -1;
    }
    r = C2DList_AddPiece(self, p);
    if (r < 0)
        p->vt->Delete(p);
    return r;
}

/* @from 0x0f62e4
   The last of the 32 places stays empty. */
int32_t C2DList_AddPiece(C2DList *self, C2DDecorationBase *p)
{
    int32_t n = self->count;

    if (n != C2D_LIST_PIECES - 1) {
        self->piece[n] = p;
        self->count = n + 1;
        return n;
    }
    return -1;
}

/* @from 0x0f6314 */
void C2DList_ShowPieceKind(C2DList *self, int32_t id, uint8_t on)
{
    for (int32_t i = 0; i < self->count; i++)
        if (self->piece[i]->vt->PieceKind(self->piece[i]) == id)
            C2DDecorationBase_ShowAllSprites(self->piece[i], on);
}

/* @from 0x0f63a8 */
int32_t C2DList_GetStartLevel(C2DList *self)
{
    return self->owner ? self->owner->startLevel : 0;
}

/* @from 0x0f63c0 */
int32_t C2DList_GetPanelType(C2DList *self)
{
    return self->owner ? self->owner->panelType : 0;
}

/* @from 0x0f63d8 */
int32_t C2DList_GetCourseIndex(C2DList *self)
{
    return self->owner ? self->owner->courseIndex : 0;
}

/* @from 0x0f63f0 */
int32_t C2DList_GetTourNum(C2DList *self)
{
    return self->owner ? self->owner->tourNum : 0;
}

/* @from 0x0f6408 */
int32_t C2DList_GetTourSubNum(C2DList *self)
{
    return self->owner ? self->owner->tourSubNum : 0;
}

/* @from 0x0f6420 */
int32_t C2DList_GetQualifyPosition(C2DList *self)
{
    return self->owner ? self->owner->qualifyPosition : 0;
}

/* @from 0x0f6438 */
int32_t C2DList_GetRaceKind(C2DList *self)
{
    return self->owner ? self->owner->raceKind : 0;
}

/* @from 0x0f6450 */
int32_t C2DList_IsCourseMirrored(C2DList *self)
{
    return self->owner ? self->owner->courseMirrored : 0;
}

/* @from 0x0f6468 */
int32_t C2DList_IsReplay(C2DList *self)
{
    (void)self;
    return g_raceInfo && g_raceInfo->replay == 1;
}

/* @from 0x0f6494 */
int32_t C2DList_IsMovieReplay(C2DList *self)
{
    (void)self;
    return g_raceInfo && g_raceInfo->replay == 2;
}

/* @from 0x0f64c0 */
void C2DList_SetRaceMusicMenu(C2DList *self, int32_t v)
{
    if (self->owner)
        g_bgmMenuNo = v;
}

/* @from 0x0f64d8 */
int32_t C2DList_GetRaceMusicMenu(C2DList *self)
{
    return self->owner ? g_bgmMenuNo : 1;
}

/* @from 0x0f64f4 */
void C2DList_SetRecordsShown(C2DList *self, int32_t v)
{
    if (self->owner)
        self->owner->recordsShown = v;
}

/* @from 0x0f6508 */
int32_t C2DList_GetRecordsShown(C2DList *self)
{
    return self->owner ? self->owner->recordsShown : 0;
}

/* @from 0x0f6520 */
void C2DList_ClearRecordsShown(C2DList *self)
{
    if (self->owner)
        self->owner->recordsShown = 0;
}
