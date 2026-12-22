/* The pieces of the race's panel. Each has its sprites from a clip of the panel's movie and moves,
 * shows and colours them once a frame. */
#include "race/Race2DPieces.h"

#include <stdio.h>
#include <string.h>

#include "race/DiscDisplayList.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_math.h"
#include "sequence/InfoBase.h"

#define ANCHOR_LEFT_COLUMN  (GFX_ANCHOR_RACE | GFX_ANCHOR_TOP | GFX_ANCHOR_LEFT)
#define ANCHOR_RIGHT_COLUMN (GFX_ANCHOR_RACE | GFX_ANCHOR_TOP | GFX_ANCHOR_RIGHT)
#define ANCHOR_FOOT         (GFX_ANCHOR_RACE | GFX_ANCHOR_BOTTOM)

/* ---- values ---- */
/* The course maps, by course: turn, scale, the course's middle and the map's. */
const MapInfo g_courseMaps[25] = {
    { 9.5f, 11600, 87, 32, 50, 52 },
    { 9.5f, 11600, 87, 32, 50, 52 },
    { -90, 16100, 29, 63, 50, 61 },
    { -90, 16100, 29, 63, 50, 61 },
    { -90, 15800, 11.5f, 63.5f, 51, 49 },
    { -90, 15800, 11.5f, 63.5f, 51, 49 },
    { -90, 16800, 27, 62.5f, 51, 57 },
    { -90, 16800, 27, 62.5f, 51, 57 },
    { -90, 11700, 23, 56, 52, 65 },
    { -90, 11700, 23, 56, 52, 65 },
    { 17, 13800, 23, 49, 50, 50 },
    { 17, 13800, 23, 49, 50, 50 },
    { 8, 14400, 77, 21, 42, 51 },
    { 8, 14400, 77, 21, 42, 51 },
    { -90, 15200, 36, 59, 49, 57 },
    { -90, 15200, 36, 59, 49, 57 },
    { -90, 18000, 47, 88, 51, 69 },
    { -90, 18000, 47, 88, 51, 69 },
    { -90, 18300, 25, 63, 50, 62 },
    { -90, 18300, 25, 63, 50, 62 },
    { -90, 18500, 34, 37, 51, 59 },
    { -90, 18500, 34, 37, 51, 59 },
    { -70, 21000, 77, 31, 50, 46 },
    { -70, 21000, 77, 31, 50, 46 },
    { -70, 21000, 77, 31, 50, 46 },
};

/* White, and the red of what is behind or best. */
const float g_digitTints[2][4] = { { 1, 1, 1, 1 }, { 1, 0.1f, 0.1f, 1 } };

/* The digits; 10 is plus, 11 minus. */
const SwgRect g_infoDigitRects[12] = {
    { 0, 0, 16, 16 },    { 0, 16, 16, 32 },   { 0, 32, 16, 48 },   { 0, 48, 16, 64 },
    { 0, 64, 16, 80 },   { 0, 80, 16, 96 },   { 0, 96, 16, 112 },  { 0, 112, 16, 128 },
    { 0, 128, 16, 144 }, { 0, 144, 16, 160 }, { 0, 160, 16, 176 }, { 0, 176, 16, 192 },
};
const float g_commentRects[5][4] = {
    { 40, 109, 320, 44.8f }, { 110, 118, 240.000015f, 33.6f }, { 40, 109, 280, 39.2f },
    { 40, 109, 320, 44.8f }, { 40, 109, 280, 39.2f },
};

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

/* ---- what the pieces do with their sprites ---- */
static int32_t Handle(C2DDecorationBase *self, int32_t i)
{
    return self->vt->SpriteHandle(self, i);
}
static void Show(C2DDecorationBase *self, int32_t i, int32_t on)
{
    SpriteGroupShow(self->group, Handle(self, i), on);
}
static void Fade(C2DDecorationBase *self, int32_t i, float alpha)
{
    SpriteGroupSetColor(self->group, Handle(self, i), 1.0f, 1.0f, 1.0f, alpha);
}
static void Grey(C2DDecorationBase *self, int32_t i, float grey)
{
    SpriteGroupSetColor(self->group, Handle(self, i), grey, grey, grey, 1.0f);
}
static void Move(C2DDecorationBase *self, int32_t i, float x, float y)
{
    SpriteGroupMove(self->group, Handle(self, i), x, y);
}
static void Rect(C2DDecorationBase *self, int32_t i, SwgRect r)
{
    SpriteGroupSetRect(self->group, Handle(self, i), r);
}
static void TintHandle(C2DDecorationBase *self, int32_t handle, int32_t c)
{
    SpriteGroupSetColor(self->group, handle, g_digitTints[c][0], g_digitTints[c][1], g_digitTints[c][2],
                        g_digitTints[c][3]);
}
/* Puts a sprite between two corners with a part of its texture. */
static void Place(C2DDecorationBase *self, int32_t handle, float x0, float y0, float x1, float y1,
                  float u0, float v0, float u1, float v1)
{
    const SwgCorner c[4] = { { x0, y0, u0, v0 }, { x1, y0, u1, v0 }, { x0, y1, u0, v1 }, { x1, y1, u1, v1 } };

    SpriteGroupSetCorners(self->group, handle, c);
}

/* The slots that say what a piece is made of. */
#define PIECE_SPRITES(T, COUNT, NAME) \
    int32_t T##_SpriteCount(C2DDecorationBase *self) { (void)self; return COUNT; } \
    int32_t *T##_SpriteSlot(C2DDecorationBase *self, int32_t i) { return &((T *)self)->sprite[i]; } \
    const char *T##_SpriteSetName(C2DDecorationBase *self) { (void)self; return NAME; }
#define PIECE_CLASS(T, S, KIND, SLIDE, ANCHOR, SPRITE_ANCHOR, MOVING) \
    int32_t T##_PieceKind(C2DDecorationBase *self) { (void)self; return KIND; } \
    int32_t T##_Draw(C2DDecorationBase *self) { (void)self; return 1; } \
    const C2DDecorationBaseVtbl T##_vtbl = { \
        .Fini = C2DDecorationBase_Fini, .Delete = C2DDecorationBase_Delete, .PieceKind = T##_PieceKind, \
        .SpriteCount = S##_SpriteCount, .SpriteHandle = C2DPiece_SpriteHandle, .BindPiece = T##_BindPiece, \
        .Draw = T##_Draw, .StepPiece = T##_StepPiece, .DrawOverlay = C2DDecorationBase_DrawOverlay, \
        .SpriteSlot = S##_SpriteSlot, .SpriteSetName = S##_SpriteSetName, .SlideIn = SLIDE, \
        .anchor = ANCHOR, .SpriteAnchor = SPRITE_ANCHOR, .moving = MOVING, \
    }; \
    void T##_Init(T *self) \
    { \
        C2DDecorationBase_Init((C2DDecorationBase *)self); \
        ((C2DDecorationBase *)self)->vt = &T##_vtbl; \
    }

/* ---- the course map ---- */
/* The map's place on the screen. */
#define MAP_LEFT 375.0f
#define MAP_TOP 2.0f

static bool IsWireless(C2DList *race)
{
    return C2DList_GetRaceKind(race) == 2;
}

/* @from 0x101f7c
   The corner of a 16 pixel marker for a place on the course: brought to map pixels round the course's
   middle, turned, and mirrored when the course is. */
void C2DCourseMap_WorldToMap(C2DCourseMap *self, float x, float z, float *outX, float *outY)
{
    const MapInfo *m = &g_courseMaps[self->course];
    float k = 1.0f / m->scale;
    float a = m->rot * 0.017453292f * 0.63661975f;
    float sx = x * k + (m->cx - m->mx);
    float sy = z * k + (m->cy - m->my);
    float s = rr_vsin(a);
    float c = rr_vcos(a);
    float u = sx * c - sy * s;
    float v = sx * s + sy * c;

    if (self->flip)
        u = -u;
    *outX = m->mx + MAP_LEFT + u - 8.0f;
    *outY = m->my + MAP_TOP + v - 8.0f;
}

/* @from 0x10207c
   The map, 104 pixels square; one of a mirrored course has its left and right edges the other way round. */
void C2DCourseMap_PlaceMapSprite(C2DCourseMap *self)
{
    const MapInfo *m = &g_courseMaps[self->course];
    float mx = m->mx, my = m->my;
    float x0 = -mx, x1 = 104.0f - mx, y0 = -my, y1 = 104.0f - my;
    float px, py;

    self->flip = C2DList_IsCourseMirrored(self->base.race);
    if (self->flip) {
        x1 = -x1;
        x0 = mx;
    }
    px = mx + MAP_LEFT;
    py = my + MAP_TOP;
    Place(&self->base, Handle(&self->base, 0), px + x0, py + y0, px + x1, py + y1, 0.0f, 0.0f, 104.0f, 104.0f);
}

/* @from 0x102190 */
void C2DCourseMap_PlaceMarker(C2DCourseMap *self, int32_t s, int32_t rect, uint8_t show, float x, float y)
{
    const SwgCorner *r = &g_markerRects[rect];

    Place(&self->base, s, x, y, x + r->u, y + r->v, r->x, r->y, r->x + r->u, r->y + r->v);
    SpriteGroupShow(self->base.group, s, show);
}

/* @from 0x102254
   Notes the number of the race's course; 0 when it has no map. */
int32_t C2DCourseMap_FindCourse(C2DCourseMap *self)
{
    static const char *const names[25] = {
        "Mountain_N",    "Mountain_R",    "Advanced_N",     "Advanced_R",     "OverPassCity_N",
        "OverPassCity_R", "HeavenAndHell_N", "HeavenAndHell_R", "Short_N",       "Short_R",
        "City_N",        "City_R",        "Plateau_N",      "Plateau_R",      "Novice_N",
        "Novice_R",      "LakeSideGate_N", "LakeSideGate_R", "WonderHill_N",   "WonderHill_R",
        "Long_N",        "Long_R",        "Town_N",         "Town_R",         "Test_Course",
    };
    const char *name;

    self->course = 0;
    if (!g_raceInfo)
        return 0;
    name = g_raceInfo->course.name;
    for (int32_t i = 0; i < 25; i++) {
        if (!strcmp(name, names[i])) {
            self->course = i;
            return 1;
        }
    }
    fprintf(stderr, "### E:Race2d:: No Course Name ...%s \n", name);
    return 0;
}

/* @from 0x102334 */
void C2DCourseMap_SlideIn(C2DDecorationBase *self, float t)
{
    for (int32_t i = 0; i < 10; i++)
        Fade(self, i, t);
}

/* The map without cars. */
static void BindMap(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DCourseMap *map = (C2DCourseMap *)self;

    C2DDecorationBase_BindPiece(self, group, race);
    for (int32_t i = 1; i < 10; i++)
        Show(self, i, 0);
    C2DCourseMap_FindCourse(map);
    C2DCourseMap_PlaceMapSprite(map);
}

/* @from 0x10257c */
int32_t C2DCourseMapNormal_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    BindMap(self, group, race);
    ((C2DCourseMapNormal *)self)->blink = 0;
    return 1;
}

/* @from 0x102730
   The player's marker, and once the race runs the other car's: the one the replay camera shows, or in a time
   attack the ghost, which blinks. */
int32_t C2DCourseMapNormal_StepPiece(C2DDecorationBase *self)
{
    C2DCourseMapNormal *normal = (C2DCourseMapNormal *)self;
    C2DCourseMap *map = &normal->base;
    const CCarBufferPSP *car;
    float mx, my;
    int32_t s;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    car = &g_raceInfo->playerCar->base;
    C2DCourseMap_WorldToMap(map, car->pos.x, car->pos.z, &mx, &my);
    C2DCourseMap_PlaceMarker(map, Handle(self, 1), 0, 1, mx, my);
    if (!normal->blink && car->course.lap >= 0)
        normal->blink = 1;
    if (!normal->blink)
        return 0;
    if (g_raceInfo->cars < 2)
        return 0;
    car = &g_raceInfo->cameraShot->base;
    C2DCourseMap_WorldToMap(map, car->pos.x, car->pos.z, &mx, &my);
    s = Handle(self, 8);
    if (!IsWireless(self->race))
        C2DCourseMap_PlaceMarker(map, s, 2, 1, mx, my);
    else if (car->active == 0 || g_raceInfo->showGhost == 0)
        C2DCourseMap_PlaceMarker(map, s, 1, 0, mx, my);
    else
        C2DCourseMap_PlaceMarker(map, s, 1, ((uint32_t)(self->race->blink.time / 50) >> 3 ^ 1) & 1, mx, my);
    return 0;
}

/* @from 0x1028f0 */
int32_t C2DCourseMapWbattle_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    BindMap(self, group, race);
    return 1;
}

/* @from 0x102aa0
   A marker for every car that takes part, in its player's colour: the own car's is the last, on top; the
   others follow one another down from the eighth. */
int32_t C2DCourseMapWbattle_StepPiece(C2DDecorationBase *self)
{
    static const CRidgeCar *shown[10];      /* the car each marker stood for last */
    C2DCourseMap *map = (C2DCourseMap *)self;
    int32_t k = 0;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    for (int32_t i = 0; i < 9; i++)
        Show(self, i + 1, 0);
    for (int32_t j = 0; j < g_raceInfo->carCount; j++) {
        const CRidgeCar *c = g_raceInfo->sortedCars[j];
        float mx, my;
        int32_t i, rect;

        if (!c)
            continue;
        if (c->base.carType & 1) {
            i = 9;
            rect = c->base.linkId + 3;
        } else if (c->base.active) {
            i = 8 - k++;
            rect = c->base.linkId + 11;
        } else {
            continue;
        }
        C2DCourseMap_WorldToMap(map, c->base.pos.x, c->base.pos.z, &mx, &my);
        if (shown[i] != c) {
            /* The order of the race has changed: the marker does not slide from car to car. */
            shown[i] = c;
            gfx_object_cut(self->vt->SpriteSlot(self, i));
        }
        C2DCourseMap_PlaceMarker(map, Handle(self, i), rect, 1, mx, my);
    }
    return 0;
}

/* @from 0x107700 0x107708 0x107718 */
PIECE_SPRITES(C2DCourseMap, 10, g_spriteSetCourse)
/* @from 0x107784 0x102728 */
PIECE_CLASS(C2DCourseMapNormal, C2DCourseMap, PIECE_COURSE_MAP, C2DCourseMap_SlideIn, ANCHOR_RIGHT_COLUMN, NULL, 0x3fe)
/* @from 0x1077c4 0x102a98 */
PIECE_CLASS(C2DCourseMapWbattle, C2DCourseMap, PIECE_COURSE_MAP_WBATTLE, C2DCourseMap_SlideIn, ANCHOR_RIGHT_COLUMN,
            NULL, 0x3fe)

/* ---- the labels of the times ---- */
/* @from 0x102c5c */
int32_t C2DTimeLimit_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    Show(self, 0, 0);
    Move(self, 0, 0.0f, 16.0f);
    ((C2DTimeLimit *)self)->shown = 0;
    return 1;
}

/* @from 0x102cf0
   Comes up when less than six minutes are left, and stays. */
int32_t C2DTimeLimit_StepPiece(C2DDecorationBase *self)
{
    C2DTimeLimit *limit = (C2DTimeLimit *)self;
    int32_t min, sec, ms;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    C2DDecorationBase_SplitTime(self, g_raceInfo->timeLeft, &min, &sec, &ms);
    if (min < 6 && !limit->shown) {
        Show(self, 0, 1);
        limit->shown = 1;
    }
    return 0;
}

/* @from 0x10780c 0x107814 0x107824 */
PIECE_SPRITES(C2DTimeLimit, 1, g_spriteSetTimeLimit)
/* @from 0x107804 0x102ce8 */
PIECE_CLASS(C2DTimeLimit, C2DTimeLimit, PIECE_TIME_LIMIT, C2DDecorationBase_SlideIn, ANCHOR_FOOT, NULL, 0)

/* @from 0x102d90 */
int32_t C2DLapTime_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    return 1;
}

/* @from 0x102db8 */
int32_t C2DLapTime_StepPiece(C2DDecorationBase *self)
{
    C2DDecorationBase_StepPiece(self);
    return 0;
}

/* @from 0x102dd8 */
void C2DLapTime_SlideIn(C2DDecorationBase *self, float t)
{
    Fade(self, 0, t);
}

/* @from 0x107898 0x1078a0 0x1078b0 */
PIECE_SPRITES(C2DLapTime, 1, g_spriteSetLapTime)
/* @from 0x107890 0x102db0 */
PIECE_CLASS(C2DLapTime, C2DLapTime, PIECE_LAP_TIME, C2DLapTime_SlideIn, ANCHOR_RIGHT_COLUMN, NULL, 0)

/* @from 0x1035b0 */
int32_t C2DTotalTime_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    return 1;
}

/* @from 0x1035d8 */
int32_t C2DTotalTime_StepPiece(C2DDecorationBase *self)
{
    C2DDecorationBase_StepPiece(self);
    return 0;
}

/* @from 0x1035f8 */
void C2DTotalTime_SlideIn(C2DDecorationBase *self, float t)
{
    Fade(self, 0, t);
}

/* @from 0x1079b0 0x1079b8 0x1079c8 */
PIECE_SPRITES(C2DTotalTime, 1, g_spriteSetTotalTime)
/* @from 0x1079a8 0x1035d0 */
PIECE_CLASS(C2DTotalTime, C2DTotalTime, PIECE_TOTAL_TIME, C2DTotalTime_SlideIn, ANCHOR_LEFT_COLUMN, NULL, 0)

/* @from 0x103654 */
int32_t C2DRecordTime_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    return 1;
}

/* @from 0x10367c */
int32_t C2DRecordTime_StepPiece(C2DDecorationBase *self)
{
    C2DDecorationBase_StepPiece(self);
    return 0;
}

/* @from 0x10369c */
void C2DRecordTime_SlideIn(C2DDecorationBase *self, float t)
{
    Fade(self, 0, t);
}

/* @from 0x107a3c 0x107a44 0x107a54 */
PIECE_SPRITES(C2DRecordTime, 1, g_spriteSetRecordTime)
/* @from 0x107a34 0x103674 */
PIECE_CLASS(C2DRecordTime, C2DRecordTime, PIECE_RECORD_TIME, C2DRecordTime_SlideIn, ANCHOR_LEFT_COLUMN, NULL, 0)

/* ---- the nitro gauge ---- */
/* @from 0x102e34 */
int32_t C2DNitro_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DNitro *nitro = (C2DNitro *)self;

    C2DDecorationBase_BindPiece(self, group, race);
    for (int32_t i = 0; i < 3; i++)
        C2DNitro_ShowStock(nitro, i, 0.0f, 0.0f, 0.0f);
    for (int32_t i = 0; i < 3; i++)
        nitro->stockState[i] = 0;
    return 1;
}

/* @from 0x102ec4
   A tank that is full (1) glows with the slow pulse; the one that burns (2) shakes, and all glow with the
   fast one. */
int32_t C2DNitro_StepPiece(C2DDecorationBase *self)
{
    C2DNitro *nitro = (C2DNitro *)self;
    Blink *clock = &self->race->blink;
    float shake[3] = { 0.0f, 0.0f, 0.0f };
    float glow[3] = { 0.0f, 0.0f, 0.0f };
    float slow, fast;
    int32_t boost = 0;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    if (self->state < 3) {
        for (int32_t i = 0; i < 3; i++)
            C2DNitro_ShowStock(nitro, i, g_raceInfo->boostGauge[i] * 0.01f, 0.0f, 0.0f);
        clock->phase = 0;
        return 0;
    }
    fast = clock->fast;
    slow = clock->slow;
    for (int32_t i = 0; i < 3; i++) {
        if (nitro->stockState[i] == 0) {
            if (g_raceInfo->boostGauge[i] >= 100.0f)
                nitro->stockState[i] = 1;
        } else {
            const CRidgeCar *car = g_raceInfo->playerCar;

            if ((car->base.boostState == 1 || car->base.boostState == 2) && i == car->boostSlot) {
                nitro->stockState[i] = 2;
                boost = 1;
                shake[i] = (float)(rr_rand() % 6) + -2.0f;
            } else if (nitro->stockState[i] == 2) {
                nitro->stockState[i] = 0;
            }
        }
    }
    for (int32_t i = 0; i < 3; i++) {
        if (nitro->stockState[i])
            glow[i] = boost ? fast : slow;
        C2DNitro_ShowStock(nitro, i, g_raceInfo->boostGauge[i] * 0.01f, glow[i], shake[i]);
    }
    return 0;
}

/* @from 0x103138
   One tank, 35 pixels from the next, at 0.7 of the pictures' size: what is in it cut off at its level, its
   frame, and its glow. */
void C2DNitro_ShowStock(C2DNitro *self, int32_t i, float scale, float alpha, float dy)
{
    static const int32_t idx[9] = { 3, 4, 5, 7, 8, 6, 0, 1, 2 };
    static const float tbl[3][4] = {
        { 0.0f, 0.0f, 48.0f, 23.0f },
        { -3.0f, 0.0f, 54.0f, 23.0f },
        { -20.0f, -15.0f, 88.0f, 54.0f },
    };
    const float size = 0.7f;
    C2DDecorationBase *base = &self->base;
    float x = (float)i * 35.0f + 6.0f;
    float y = dy + 139.0f;
    float x0 = x + tbl[0][0] * size;
    float y0 = y + tbl[0][1] * size;

    Place(base, Handle(base, idx[i]), x0, y0, x0 + tbl[0][2] * size * scale, y0 + tbl[0][3] * size,
          0.0f, 0.0f, tbl[0][2] * scale, tbl[0][3]);
    for (int32_t k = 1; k < 3; k++) {
        x0 = x + tbl[k][0] * size;
        y0 = y + tbl[k][1] * size;
        Place(base, Handle(base, idx[i + 3 * k]), x0, y0, x0 + tbl[k][2] * size, y0 + tbl[k][3] * size,
              0.0f, 0.0f, tbl[k][2], tbl[k][3]);
    }
    Fade(base, idx[i + 6], alpha);
}

/* @from 0x103438
   All but the glows. */
void C2DNitro_SlideIn(C2DDecorationBase *self, float t)
{
    for (int32_t i = 3; i < 9; i++)
        Fade(self, i, t);
}

/* @from 0x107924 0x10792c 0x10793c */
PIECE_SPRITES(C2DNitro, 9, g_spriteSetNitro)
/* @from 0x10791c 0x102ebc */
PIECE_CLASS(C2DNitro, C2DNitro, PIECE_NITRO, C2DNitro_SlideIn, ANCHOR_LEFT_COLUMN, NULL, 0x1ff)

/* ---- the position and the laps ---- */
/* The label's picture holds POSITION and LAP side by side. */
static const SwgRect s_positionLabel = { 0, 0, 128, 20 };
static const SwgRect s_lapLabel = { 130, 0, 240, 20 };

/* @from 0x1036f8 */
int32_t C2DPosition_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    if (g_raceInfo) {
        Rect(self, 0, s_positionLabel);
        C2DPosition_ShowPosition((C2DPosition *)self, g_raceInfo->position + 1, g_raceInfo->cars, 0);
    }
    return 1;
}

/* @from 0x1037b8 */
int32_t C2DPosition_StepPiece(C2DDecorationBase *self)
{
    if (C2DDecorationBase_StepPiece(self) && self->state >= 3)
        C2DPosition_ShowPosition((C2DPosition *)self, g_raceInfo->position + 1, g_raceInfo->cars, 0);
    return 0;
}

/* @from 0x103820
   The place n in large digits and the number of cars in small ones, moved left when there are no tens. m:
   the place in the letters of a winner ("1st"). */
void C2DPosition_ShowPosition(C2DPosition *self, int32_t n, int32_t of, int32_t m)
{
    C2DDecorationBase *base = &self->base;
    int32_t tens, units;

    n %= 100;
    of %= 100;
    tens = n / 10;
    units = n % 10;
    Show(base, 4, tens != 0);
    Move(base, 5, tens ? 0.0f : -10.0f, 0.0f);
    if (m == 0) {
        Rect(base, 4, g_bigDigitRects[tens]);
        Rect(base, 5, g_bigDigitRects[units]);
    } else {
        Rect(base, 4, g_bigDigitRectsAlt[units]);
        Rect(base, 5, g_bigDigitRectsAlt[units]);
    }
    tens = of / 10;
    units = of % 10;
    Show(base, 2, tens != 0);
    Move(base, 3, tens ? 0.0f : -6.0f, 0.0f);
    Rect(base, 2, g_smallDigitRects[tens]);
    Rect(base, 3, g_smallDigitRects[units]);
}

/* @from 0x103c6c */
void C2DPosition_SlideIn(C2DDecorationBase *self, float t)
{
    for (int32_t i = 0; i < 6; i++)
        Fade(self, i, t);
}

/* @from 0x107ac8 0x107ad0 0x107ae0 */
PIECE_SPRITES(C2DPosition, 6, g_spriteSetPosition)
/* @from 0x107ac0 0x1037b0 */
PIECE_CLASS(C2DPosition, C2DPosition, PIECE_POSITION, C2DPosition_SlideIn, ANCHOR_LEFT_COLUMN, NULL, 0)

/* @from 0x103de4 */
int32_t C2DPositionTour_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    return C2DPosition_BindPiece(self, group, race);
}

/* @from 0x103ea4
   A place that is good enough to go on is written as a winner's and pulses. */
int32_t C2DPositionTour_StepPiece(C2DDecorationBase *self)
{
    int32_t good = 0;
    float grey = 1.0f;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    if (self->state < 3)
        return 0;
    if (g_raceInfo->position < C2DList_GetQualifyPosition(self->race)) {
        good = 1;
        grey = self->race->blink.slow * 0.5f + 0.5f;
    }
    Grey(self, 4, grey);
    Grey(self, 5, grey);
    C2DPosition_ShowPosition((C2DPosition *)self, g_raceInfo->position + 1, g_raceInfo->cars, good);
    return 0;
}

/* @from 0x107b4c 0x103e9c */
PIECE_CLASS(C2DPositionTour, C2DPosition, PIECE_POSITION_TOUR, C2DPosition_SlideIn, ANCHOR_LEFT_COLUMN, NULL, 0)

/* @from 0x104058 */
int32_t C2DLap_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    if (g_raceInfo) {
        Rect(self, 0, s_lapLabel);
        C2DLap_ShowLapCount((C2DLap *)self, g_raceInfo->lap + 1, g_raceInfo->laps, -20.0f);
    }
    return 1;
}

/* @from 0x10411c */
int32_t C2DLap_StepPiece(C2DDecorationBase *self)
{
    if (C2DDecorationBase_StepPiece(self) && self->state >= 3) {
        int32_t lap = g_raceInfo->lap + 1;

        if (lap > g_raceInfo->laps)
            lap = g_raceInfo->laps;
        C2DLap_ShowLapCount((C2DLap *)self, lap, g_raceInfo->laps, -20.0f);
    }
    return 0;
}

/* @from 0x104184
   The position's sprites, moved by x: the label, the stroke, and a digit for the lap and one for the laps. */
void C2DLap_ShowLapCount(C2DLap *self, int32_t n, int32_t of, float x)
{
    C2DDecorationBase *base = &self->base.base;

    n %= 10;
    of %= 10;
    Move(base, 0, x + 40.0f, 0.0f);
    Move(base, 1, x, 0.0f);
    Show(base, 4, 0);
    Rect(base, 5, g_bigDigitRects[n]);
    Move(base, 5, x + -10.0f, 0.0f);
    Show(base, 2, 0);
    Rect(base, 3, g_smallDigitRects[of]);
    Move(base, 3, x + -6.0f, 0.0f);
}

/* @from 0x107b8c 0x104114 */
PIECE_CLASS(C2DLap, C2DPosition, PIECE_LAP, C2DPosition_SlideIn, ANCHOR_LEFT_COLUMN, NULL, 0)

/* ---- messages ---- */
/* @from 0x104420
   The flag is never shown. */
int32_t C2DFlag_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    Show(self, 0, 0);
    ((C2DFlag *)self)->clearedAtBind = 0;
    return 1;
}

/* @from 0x104484 */
int32_t C2DFlag_StepPiece(C2DDecorationBase *self)
{
    (void)self;
    return 0;
}

/* @from 0x107bd4 0x107bdc 0x107bec */
PIECE_SPRITES(C2DFlag, 1, g_spriteSetFlag)
/* @from 0x107bcc 0x10447c */
PIECE_CLASS(C2DFlag, C2DFlag, PIECE_FLAG, C2DDecorationBase_SlideIn, ANCHOR_LEFT_COLUMN, NULL, 0)

/* @from 0x10448c */
int32_t C2DRaceInfo_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DRaceInfo *info = (C2DRaceInfo *)self;

    C2DDecorationBase_BindPiece(self, group, race);
    C2DRaceInfo_ShowComment(info, 1);
    Show(self, 0, 0);
    info->shown = 0;
    return 1;
}

/* @from 0x1044fc
   The final lap or, in a race against one car, whether it was won or lost; the finish; and the warning of a
   car that goes the wrong way, which blinks. */
int32_t C2DRaceInfo_StepPiece(C2DDecorationBase *self)
{
    C2DRaceInfo *info = (C2DRaceInfo *)self;
    const RaceInfo *ri;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    ri = g_raceInfo;
    if (ri->phase == 2) {
        if (ri->timeTrial == 0)
            C2DRaceInfo_ShowComment(info, 0);
        else if (ri->timeTrial == 1)
            C2DRaceInfo_ShowComment(info, ri->position == 0 ? 3 : 4);
        info->shown = 1;
    } else if (ri->phase == 4) {
        C2DRaceInfo_ShowComment(info, 2);
        info->shown = 1;
    } else if (ri->wrongWay != 0) {
        C2DRaceInfo_ShowComment(info, 1);
        info->shown = ((uint32_t)(self->race->blink.time / 50) >> 3 ^ 1) & 1;
    } else {
        info->shown = 0;
    }
    Show(self, 0, info->shown);
    return 0;
}

/* @from 0x104620
   Comment kind, from its row of the picture, in the middle of the screen. */
void C2DRaceInfo_ShowComment(C2DRaceInfo *self, int32_t kind)
{
    float w = g_commentRects[kind][2];
    float h = g_commentRects[kind][3];
    float x = 240.0f - w * 0.5f;
    float y = 136.0f - h * 0.5f;

    Place(&self->base, Handle(&self->base, 0), x, y, x + w, y + h, 0.0f, (float)(kind * 28), 200.0f,
          (float)(kind * 28 + 28));
}

/* @from 0x107c60 0x107c68 0x107c78 */
PIECE_SPRITES(C2DRaceInfo, 1, g_spriteSetRaceInfo)
/* @from 0x107c58 0x1044f4 */
PIECE_CLASS(C2DRaceInfo, C2DRaceInfo, PIECE_RACE_INFO, C2DDecorationBase_SlideIn, GFX_ANCHOR_RACE, NULL, 0)

/* @from 0x104714 */
int32_t C2DRaceInfoStart_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    for (int32_t i = 0; i < 4; i++)
        Show(self, i, 0);
    return 1;
}

/* How far a number of the countdown is through its change: 1 to 0 over half a number's time. */
static float CountPart(void)
{
    return (float)(g_raceInfo->clock / 3000 * 3000 - g_raceInfo->clock) / 1500.0f;
}
/* A number rises into its place as it appears, and on out of it as it goes. */
static void CountIn(C2DDecorationBase *self, int32_t i, float f)
{
    Fade(self, i, 1.0f - f);
    Move(self, i, 0.0f, f * 16.0f);
}
static void CountOut(C2DDecorationBase *self, int32_t i, float f)
{
    Fade(self, i, f);
    Move(self, i, 0.0f, -(1.0f - f) * 16.0f);
}

/* @from 0x1047ec
   The countdown by the race's clock, a number in 3000: 3, 2, 1 (sprites 3 to 1), then GO (0) for 4500. */
int32_t C2DRaceInfoStart_StepPiece(C2DDecorationBase *self)
{
    int32_t clock;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    clock = g_raceInfo->clock;
    if (clock > 0) {
        float f = (float)(clock - clock / 3000 * 3000) / 1500.0f;

        if (f >= 1.0f)
            f = 1.0f;
        if ((float)clock < 3000.0f) {
            Show(self, 1, 0);
            Show(self, 0, 1);
            Fade(self, 0, f);
        } else if ((float)clock < 4500.0f) {
            Fade(self, 0, 1.0f - f);
            Move(self, 0, 0.0f, -(f * 16.0f));
        } else {
            Show(self, 0, 0);
        }
    } else if ((float)clock > -1500.0f) {
        CountOut(self, 1, CountPart());
    } else if (clock >= -2999) {
        Show(self, 2, 0);
    } else if ((float)clock > -4500.0f) {
        Show(self, 1, 1);
        CountIn(self, 1, CountPart());
        CountOut(self, 2, CountPart());
    } else if (clock >= -5999) {
        Show(self, 3, 0);
    } else if ((float)clock > -7500.0f) {
        Show(self, 2, 1);
        CountIn(self, 2, CountPart());
        CountOut(self, 3, CountPart());
    } else if (clock >= -8999) {
        /* the 3 stands still */
    } else if ((float)clock > -10500.0f) {
        Show(self, 3, 1);
        CountIn(self, 3, CountPart());
    }
    return 0;
}

/* @from 0x107cec 0x107cf4 0x107d04 */
PIECE_SPRITES(C2DRaceInfoStart, 4, g_spriteSetRaceStart)
/* @from 0x107ce4 0x1047e4 */
PIECE_CLASS(C2DRaceInfoStart, C2DRaceInfoStart, PIECE_RACE_INFO_START, C2DDecorationBase_SlideIn, GFX_ANCHOR_RACE,
            NULL, 0xf)

/* @from 0x104f3c */
int32_t C2DRaceInfoFinish_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    Show(self, 0, 0);
    return 1;
}

/* @from 0x104f9c */
int32_t C2DRaceInfoFinish_StepPiece(C2DDecorationBase *self)
{
    (void)self;
    return 0;
}

/* @from 0x107d78 0x107d80 0x107d90 */
PIECE_SPRITES(C2DRaceInfoFinish, 1, g_spriteSetRaceFinish)
/* @from 0x107d70 0x104f94 */
PIECE_CLASS(C2DRaceInfoFinish, C2DRaceInfoFinish, PIECE_RACE_INFO_FINISH, C2DDecorationBase_SlideIn, GFX_ANCHOR_RACE,
            NULL, 0)

/* ---- the window of the sector times ---- */
/* C2DInfoWin.step */
enum { WIN_CLOSED, WIN_OPEN, WIN_GROW, WIN_SLIDE_IN, WIN_SHOW, WIN_SLIDE_OUT, WIN_SHRINK };

/* @from 0x104fa4
   Sprite 0 is the pattern, which begins the round mask, 8 the one that ends it. */
int32_t C2DInfoWin_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DInfoWin *win = (C2DInfoWin *)self;

    C2DDecorationBase_BindPiece(self, group, race);
    for (int32_t i = 0; i < 30; i++)
        Show(self, i, 0);
    win->changed = 0;
    win->split = 0;
    win->lap = 0;
    win->rivalTime = 0;
    win->time = 0;
    win->firstChanged = 0;
    win->layout = 0;
    win->placeShown = 0;
    win->scroll = 0;
    win->lastTime = 0;
    win->bestSplit[2] = 0;
    win->bestSplit[1] = 0;
    win->bestSplit[0] = 0;
    SpriteGroupSetMode1(self->group, Handle(self, 0));
    SpriteGroupSetMode2(self->group, Handle(self, 8));
    win->step = WIN_CLOSED;
    return 1;
}

static void PlacePanels(C2DInfoWin *win)
{
    C2DInfoWin_PlacePanel(win, Handle(&win->base, 2), 5, win->panel0.x, win->panel0.y);
    C2DInfoWin_PlacePanel(win, Handle(&win->base, 3), 4, win->panel1.x, win->panel1.y);
}

/* The time of a sector in one of the race's lists. After the last lap the original reads the word behind
   the record's list; nothing shows it. */
static int32_t SectorTime(const int32_t (*times)[LAP_SECTORS], int32_t laps, int32_t lap, int32_t split)
{
    int32_t i = lap * 3 + split;

    return i >= 0 && i < laps * LAP_SECTORS ? times[i / LAP_SECTORS][i % LAP_SECTORS] : 0;
}

static void OpenWindow(C2DInfoWin *win, int32_t layout, float x0, float y0, float x1, float y1)
{
    win->panel0 = (ScreenPlace){ x0, y0 };
    win->panel1 = (ScreenPlace){ x1, y1 };
    PlacePanels(win);
    win->layout = layout;
    win->step = WIN_OPEN;
}

/* Whether the window has something new to say; then it opens. */
static void StartWindow(C2DInfoWin *win)
{
    C2DDecorationBase *self = &win->base;
    const RaceLapTimes *rec = g_raceInfo->lapTimes;
    int32_t kind = C2DList_GetRaceKind(self->race);

    /* A time attack: the player's sector against the record's. */
    if (kind == 2 && (win->changed & 1) && g_raceInfo->phase != 2) {
        if (win->lap == 0 && win->split == 0)
            win->bestSplit[0] = rec->targetTimes[0][0];
        win->time = SectorTime(rec->sectorTimes, RACE_LAPS, win->lap, win->split);
        OpenWindow(win, 1, 49.0f, 287.0f, 120.0f, 272.0f);
        win->split = rec->sector;
        if (win->split == 0)
            win->lap++;
        win->bestSplit[win->split] = SectorTime(rec->targetTimes, 3, win->lap, win->split);
        win->changed = 0;
        return;
    }
    /* A race: both the player and the first car are past the sector's end. The one that was there first is on
       top. */
    if ((win->changed & 3) == 3 && g_raceInfo->phase != 2 && (kind == 1 || kind == 3 || kind == 4 || kind == 5)) {
        win->time = SectorTime(rec->sectorTimes, RACE_LAPS, win->lap, win->split);
        win->rivalTime = SectorTime(rec->bestTimes, RACE_LAPS, win->lap, win->split);
        if (win->firstChanged != 1) {
            OpenWindow(win, 1, 40.0f, 302.0f, 58.0f, 272.0f);
            win->split = rec->sector;
        } else {
            OpenWindow(win, 0, 58.0f, 272.0f, 40.0f, 302.0f);
            win->split = rec->leaderSector;
        }
        if (win->split == 0)
            win->lap++;
        win->changed = 0;
        win->firstChanged = 0;
        return;
    }
    /* A tour: the place that is needed, once, on the first lap. */
    if (!win->placeShown && (kind == 4 || kind == 5) && !g_raceInfo->playerCar->base.course.lap) {
        OpenWindow(win, 2, 49.0f, 287.0f, 120.0f, 272.0f);
        win->placeShown = 1;
    }
}

/* The steps of 50 since the last call. */
static int32_t TicksPassed(C2DInfoWin *win)
{
    int32_t now = g_raceInfo->clock / 50;
    int32_t d = now - win->lastTick;

    win->lastTick = now;
    return d;
}

static void SlidePanels(C2DInfoWin *win)
{
    float d = (float)TicksPassed(win) * 2;

    win->panel0.y -= d;
    win->panel1.y -= d;
}

/* The times, or the name tag, while the window stands open. */
static void ShowContents(C2DInfoWin *win)
{
    C2DDecorationBase *self = &win->base;
    float p[2];

    if (win->layout == 2) {
        C2DInfoWin_ShowNameTag(win, win->panel0.x + 20.0f, win->panel0.y, 1, C2DList_GetQualifyPosition(self->race));
    } else if (win->layout == 3) {
        C2DInfoWin_ShowNameTag(win, win->panel1.x + 25.0f, win->panel1.y, 0, 0);
    } else if (C2DList_GetRaceKind(self->race) == 2) {
        int32_t n = g_raceInfo->lapTimes->sectorCount;
        int32_t d = win->time - win->bestSplit[(win->split + n - 1) % n];

        p[0] = win->panel0.x + 20.0f;
        p[1] = win->panel0.y - 8.0f;
        C2DInfoWin_ShowTime(win, 0, d, p, d < 0);
        p[1] = win->panel0.y + 16.0f;
        C2DInfoWin_ShowTime(win, 1, win->time, p, 0);
    } else {
        p[0] = win->panel0.x + 20.0f;
        p[1] = win->panel0.y;
        C2DInfoWin_ShowTime(win, 0, win->time - win->rivalTime, p, 0);
    }
}

static void HideContents(C2DInfoWin *win)
{
    C2DDecorationBase *self = &win->base;

    if (win->layout == 2) {
        Show(self, 29, 0);
        Show(self, 11, 0);
    } else if (win->layout == 3) {
        Show(self, 29, 0);
    } else {
        if (C2DList_GetRaceKind(self->race) == 2)
            win->lastTime = win->time;
        for (int32_t i = 0; i < 20; i++)
            Show(self, 9 + i, 0);
    }
}

/* @from 0x10522c
   At the end of a sector the window opens as a growing disc, the two panels slide up into it, the times
   stand for 180 steps, and all goes the same way out. */
int32_t C2DInfoWin_StepPiece(C2DDecorationBase *self)
{
    C2DInfoWin *win = (C2DInfoWin *)self;
    const RaceLapTimes *rec;
    int32_t size;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    rec = g_raceInfo->lapTimes;
    if (win->lap != rec->lap || win->split != rec->sector) {
        win->changed |= 1;
        if (!win->firstChanged)
            win->firstChanged = 1;
    }
    if (win->lap != rec->leaderLap || win->split != rec->leaderSector) {
        win->changed |= 2;
        if (!win->firstChanged)
            win->firstChanged = 2;
    }
    switch (win->step) {
    case WIN_CLOSED:
        StartWindow(win);
        break;
    case WIN_OPEN:
        win->lastTick = g_raceInfo->clock / 50;
        Show(self, 2, 1);
        Show(self, 3, 1);
        win->elapsed = 0;
        SpriteGroupSetWindow(self->group, Handle(self, 2), 10, 162, 110, 262);
        SpriteGroupSetWindow(self->group, Handle(self, 3), 10, 162, 110, 262);
        Fade(self, 0, 0.5f);
        SetDiscScale(0.0f);
        C2DList_SetRecordsShown(self->race, 1);
        win->step = WIN_GROW;
        /* fall through */
    case WIN_GROW:
        win->elapsed += TicksPassed(win);
        size = win->elapsed * 2 > 60 ? 60 : win->elapsed * 2;
        if (win->elapsed >= 31)
            win->step = WIN_SLIDE_IN;
        SpriteGroupSetWindow(self->group, Handle(self, 0), 60 - size, 212 - size, size + 60, size + 212);
        Show(self, 0, 1);
        SetDiscScale((float)size / 60.0f);
        break;
    case WIN_SLIDE_IN:
        SlidePanels(win);
        if ((win->layout ? win->panel1.y : win->panel0.y) < 188.0f) {
            win->step = WIN_SHOW;
            win->elapsed = 0;
            break;
        }
        PlacePanels(win);
        break;
    case WIN_SHOW:
        win->elapsed += TicksPassed(win);
        if (win->elapsed > 180) {
            HideContents(win);
            win->step = WIN_SLIDE_OUT;
        } else {
            ShowContents(win);
        }
        break;
    case WIN_SLIDE_OUT:
        SlidePanels(win);
        if ((win->layout ? win->panel0.y : win->panel1.y) < 128.0f) {
            win->step = WIN_SHRINK;
            win->elapsed = 0;
            Show(self, 2, 0);
            Show(self, 3, 0);
            break;
        }
        PlacePanels(win);
        break;
    case WIN_SHRINK:
        win->elapsed += TicksPassed(win);
        size = win->elapsed * 2 > 60 ? 60 : win->elapsed * 2;
        if (win->elapsed >= 31) {
            win->step = WIN_CLOSED;
            Show(self, 0, 0);
        }
        SetDiscScale((float)(60 - size) / 60.0f);
        SpriteGroupSetWindow(self->group, Handle(self, 0), size, size + 152, 120 - size, 272 - size);
        break;
    }
    C2DInfoWin_ScrollStrip(win, 10.0f, 162.0f);
    return 0;
}

/* @from 0x105fa8
   The pattern runs down by two texels a frame; its picture repeats after 120. */
void C2DInfoWin_ScrollStrip(C2DInfoWin *self, float x, float y)
{
    float v;

    self->scroll = (self->scroll + 2) % 120;
    if (self->scroll < 2)
        gfx_object_cut(&self->sprite[0]);
    v = 120.0f - (float)self->scroll;
    Place(&self->base, Handle(&self->base, 0), x, y, x + 100.0f, y + 100.0f, 0.0f, v, 100.0f, v + 100.0f);
}

/* @from 0x106090
   A sprite of 24 pixels with picture n of a column. */
void C2DInfoWin_PlacePanel(C2DInfoWin *self, int32_t sprite, int32_t n, float x, float y)
{
    Place(&self->base, sprite, x, y, x + 24.0f, y + 24.0f, 0.0f, (float)n * 24.0f, 24.0f, (float)(n + 1) * 24.0f);
}

/* @from 0x106120
   The tag for place b ("or better"); a = 1 also writes the number, red. */
void C2DInfoWin_ShowNameTag(C2DInfoWin *self, float x, float y, int32_t a, int32_t b)
{
    C2DDecorationBase *base = &self->base;
    int32_t k = b - 1 < 0 ? 0 : b - 1 > 3 ? 3 : b - 1;
    const float *r = g_nameTagRects[k];
    float x0 = x - 52.0f;
    float y0 = y - 25.0f;

    Show(base, 29, 1);
    Place(base, Handle(base, 29), x0, y0, x0 + r[2], y0 + r[3], r[0], r[1], r[0] + r[2], r[1] + r[3]);
    if (a == 1) {
        Show(base, 11, 1);
        Rect(base, 11, g_infoDigitRects[b]);
        SpriteGroupMoveTo(base->group, Handle(base, 11), x0 + 2.0f, y0 + 16.0f);
        SpriteGroupSetColor(base->group, Handle(base, 11), 1.0f, 0.1f, 0.1f, 1.0f);
    }
}

/* A sprite of a time at *x, which moves on by its width. digit -1: the sprite keeps its picture. */
static void PutDigit(C2DInfoWin *self, int32_t s, int32_t digit, const float *p, float *x, float width, int32_t flag)
{
    SwgPlayer *group = self->base.group;

    SpriteGroupShow(group, s, 1);
    if (digit >= 0)
        SpriteGroupSetRect(group, s, g_infoDigitRects[digit]);
    SpriteGroupMoveTo(group, s, p[0] + *x, p[1]);
    TintHandle(&self->base, s, flag);
    *x += width;
}

/* @from 0x10636c
   A time on line slot, the first with its sign; minutes below ten have no leading zero and move the rest
   left. */
void C2DInfoWin_ShowTime(C2DInfoWin *self, int32_t slot, int32_t value, float *p, int32_t flag)
{
    C2DDecorationBase *base = &self->base;
    int32_t first = slot * 10;
    int32_t mn, sc, ms, s;
    float x = 0.0f;

    if (slot == 0) {
        PutDigit(self, Handle(base, first + 11), value >= 0 ? 10 : 11, p, &x, 0.0f, flag);
        if (value < 0)
            value = -value;
    }
    x = 11.0f;
    C2DDecorationBase_SplitTime(base, value, &mn, &sc, &ms);
    s = Handle(base, first + 12);
    if (mn / 10)
        PutDigit(self, s, mn / 10, p, &x, 11.0f, flag);
    else
        SpriteGroupShow(base->group, s, 0);
    PutDigit(self, Handle(base, first + 13), mn % 10, p, &x, 11.0f, flag);
    PutDigit(self, Handle(base, first + 9), -1, p, &x, 7.0f, flag);
    s = Handle(base, first + 14);
    PutDigit(self, s, sc / 10, p, &x, 11.0f, flag);
    PutDigit(self, s + 1, sc % 10, p, &x, 11.0f, flag);
    PutDigit(self, Handle(base, first + 10), -1, p, &x, 7.0f, flag);
    s = Handle(base, first + 16);
    PutDigit(self, s, ms / 100, p, &x, 11.0f, flag);
    PutDigit(self, s + 1, ms % 100 / 10, p, &x, 11.0f, flag);
    PutDigit(self, s + 2, ms % 10, p, &x, 11.0f, flag);
}

/* @from 0x107e04 0x107e0c 0x107e1c */
PIECE_SPRITES(C2DInfoWin, 30, g_spriteSetInfoWindow)
/* The pattern and the two panels move.
   @from 0x107dfc 0x105224 */
PIECE_CLASS(C2DInfoWin, C2DInfoWin, PIECE_INFO_WINDOW, C2DDecorationBase_SlideIn, ANCHOR_FOOT | GFX_ANCHOR_LEFT,
            NULL, 0xd)

/* ---- the digits of the times ---- */
/* The rows: the best lap and the total time at the left, the time left below, the three laps at the right. */
static int32_t TimeRowAnchor(C2DDecorationBase *self, int32_t i)
{
    int32_t row = i / 9;

    (void)self;
    return row < 2 ? ANCHOR_LEFT_COLUMN : row == 2 ? ANCHOR_FOOT : ANCHOR_RIGHT_COLUMN;
}

/* @from 0x106a5c */
int32_t C2DAllTime_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DAllTime *all = (C2DAllTime *)self;
    int32_t base;

    C2DDecorationBase_BindPiece(self, group, race);
    for (int32_t row = 0; row < 6; row++)
        C2DAllTime_ShowRow(all, row, 0, 0, 0, 0, row != 2);
    base = Handle(self, 18);
    for (int32_t i = 0; i < 9; i++)
        SpriteGroupMove(self->group, base + i, -5.0f, 16.0f);
    all->bestTimeShown = 1;
    all->lastLap = 0;
    all->bestTime = 0;
    all->bestTimeStart = all->bestRow = -1;
    all->lapTime[0] = all->lapTime[1] = all->lapTime[2] = 0;
    return 1;
}

/* Notes a lap's time. There are three rows; the original writes past them when the race is over or longer. */
static void SetLapTime(C2DAllTime *self, int32_t lap, int32_t time)
{
    if (lap >= 0 && lap < 3)
        self->lapTime[lap] = time;
}

/* @from 0x106bdc
   A new best lap blinks for 120 steps. */
int32_t C2DAllTime_StepPiece(C2DDecorationBase *self)
{
    C2DAllTime *all = (C2DAllTime *)self;
    const RaceInfo *ri;
    int32_t min, sec, ms, clock;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    if (self->state < 3)
        return 0;
    ri = g_raceInfo;
    clock = self->race->blink.time;
    C2DDecorationBase_SplitTime(self, ri->raceTime, &min, &sec, &ms);
    C2DAllTime_ShowRow(all, 1, min, sec, ms, 0, 1);
    if (all->bestTime != ri->bestLapTime) {
        if (all->bestTime) {
            all->bestTimeShown = 1;
            all->bestTimeStart = clock;
        }
        all->bestTime = ri->bestLapTime;
    }
    if (all->bestTimeStart > 0 && (clock - all->bestTimeStart) / 50 < 120)
        all->bestTimeShown = !(clock / 50 & 8);
    else
        all->bestTimeShown = 1;
    C2DDecorationBase_SplitTime(self, all->bestTime, &min, &sec, &ms);
    C2DAllTime_ShowRow(all, 0, min, sec, ms, 0, all->bestTimeShown);
    C2DDecorationBase_SplitTime(self, ri->timeLeft, &min, &sec, &ms);
    if (min < 6) {
        if (ri->timeLeft < 0)
            min = sec = ms = 0;
        C2DAllTime_ShowRow(all, 2, min, sec, ms, 0, 1);
    } else {
        C2DAllTime_ShowRow(all, 2, min, sec, ms, 0, 0);
    }
    if (all->lastLap != ri->lap) {
        SetLapTime(all, all->lastLap, ri->lastLapTime);
        if (ri->bestLapTime == ri->lastLapTime)
            all->bestRow = all->lastLap;
        all->lastLap = ri->lap;
    }
    SetLapTime(all, ri->lap, ri->lapClock);
    for (int32_t i = 0; i < 3; i++) {
        C2DDecorationBase_SplitTime(self, all->lapTime[i], &min, &sec, &ms);
        C2DAllTime_ShowRow(all, i + 3, min, sec, ms, all->bestRow == i, 1);
    }
    return 0;
}

/* @from 0x106e8c
   A row: the two marks, two digits each for minutes and seconds, three for the thousandths. A time of
   nothing shows strokes, but for the time left. */
void C2DAllTime_ShowRow(C2DAllTime *self, int32_t row, int32_t mn, int32_t sc, int32_t ms, int32_t color, uint8_t show)
{
    C2DDecorationBase *base = &self->base;
    int32_t s = row * 9;
    int32_t d[7];
    bool none;

    mn %= 100;
    sc %= 100;
    ms %= 1000;
    none = row != 2 && mn == 0 && (sc | ms) == 0;
    d[0] = mn / 10;
    d[1] = mn % 10;
    d[2] = sc / 10;
    d[3] = sc % 10;
    d[4] = ms / 100;
    d[5] = ms % 100 / 10;
    d[6] = ms % 10;
    for (int32_t i = 0; i < 2; i++) {
        Show(base, s + i, show);
        TintHandle(base, Handle(base, s + i), color);
    }
    for (int32_t i = 0; i < 7; i++) {
        Rect(base, s + 2 + i, g_infoDigitRects[none && i > 0 ? 11 : d[i]]);
        Show(base, s + 2 + i, i == 0 && d[0] == 0 ? 0 : show);
        TintHandle(base, Handle(base, s + 2 + i), color);
    }
}

/* @from 0x107564
   All but the time left. */
void C2DAllTime_SlideIn(C2DDecorationBase *self, float t)
{
    for (int32_t i = 0; i < 54; i++)
        if (i / 9 != 2)
            Fade(self, i, t);
}

/* @from 0x107e90 0x107e98 0x107ea8 */
PIECE_SPRITES(C2DAllTime, 54, g_spriteSetAllTime)
/* @from 0x107e88 0x106bd4 */
PIECE_CLASS(C2DAllTime, C2DAllTime, PIECE_ALL_TIME, C2DAllTime_SlideIn, ANCHOR_LEFT_COLUMN, TimeRowAnchor, 0)
