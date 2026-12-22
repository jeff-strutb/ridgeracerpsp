/* The 2D picture of a race: loads the panel for the car's meter and the pieces for the kind of race. */
#include "race/Race2DNormal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "race/CarData.h"
#include "race/DiscDisplayList.h"
#include "race/Race2DPieces.h"
#include "sequence/InfoBase.h"
#include "sequence/PauseMenuName.h"
#include "sequence/SequenceManager.h"
#include "swg/SwgFiles.h"
#include "swg/SwgPlayer.h"
#include "system/DataBase.h"
#include "system/LoadJob.h"
#include "system/TextureManager.h"

enum { PANEL_PACMAN = 20, PANEL_RALLYX = 21 };

const CRace2DBaseVtbl CRace2DNormal_vtbl = {
    .Fini = CRace2DNormal_Fini,
    .Delete = CRace2DNormal_Delete,
    .Begin = CRace2DNormal_Begin,
    .End = CRace2DNormal_End,
    .Step = CRace2DNormal_Step,
    .Draw = CRace2DNormal_Draw,
};

void CRace2DNormal_Init(CRace2DNormal *self)
{
    CRace2DBase_Init(&self->base);
    self->base.vt = &CRace2DNormal_vtbl;
}

/* @from 0x08a10c */
void CRace2DNormal_Fini(CRace2DBase *self)
{
    CRace2DBase_Fini(self);
}

/* @from 0x08a11c */
void CRace2DNormal_Delete(CRace2DBase *self)
{
    CRace2DNormal_Fini(self);
    free(self);
}

/* A cell of one byte of the race table, in the row of this race. */
static int32_t RaceCell(const char *col)
{
    return (uint8_t)*CDataBase_Get(&g_raceDataBase, col, g_raceInfo->sequence.name, 0, 0);
}

/* @from 0x0897ec
   a: the course runs mirrored. 0 when the panel cannot be loaded. */
int32_t CRace2DNormal_Begin(CRace2DBase *self, int32_t a, int32_t b)
{
    CRace2DBase_Begin(self, a, b);
    SwgHeapInit(0x200000);
    for (int32_t i = 0; i < PANEL_PARTS; i++) {
        self->panelPart[i] = NULL;
        self->panelIds[i] = 0;
        self->panelTextures[i] = 0;
    }
    self->qualifyPosition = 4;
    self->raceKind = 1;
    self->courseMirrored = a;
    self->panelType = 0;
    self->courseIndex = 0;
    self->tourNum = 0;
    self->tourSubNum = 0;
    if (g_raceInfo) {
        const char *course = g_raceInfo->course.name;

        self->raceKind = g_raceInfo->sequenceNumber;
        self->panelType = (uint8_t)*CDataBase_Get(&g_carDataBase, "PanelType", g_raceInfo->car.name, 0, 0);
        if (course)
            self->courseIndex = CRace2DNormal_FindCourseIndex((CRace2DNormal *)self, course);
        if (self->raceKind == 4 || self->raceKind == 5) {
            self->tourNum = RaceCell("TourNum");
            /* The tours beyond the first two sets have no second number. */
            self->tourSubNum = RaceCell("TourExtra") < 2 ? RaceCell("TourSubNum") : 0;
            self->qualifyPosition = g_raceInfo->qualifyPlace;
        }
    }
    if (CRace2DNormal_LoadPanelParts((CRace2DNormal *)self, b))
        return 0;
    self->movie = calloc(1, sizeof *self->movie);
    if (!self->movie)
        return -1;
    MovieConstruct(self->movie);
    MovieInit(self->movie);
    if (self->panelFile) {
        MovieLoad(self->movie, self->panelFile, self->panelTextures, NULL, self->panelIds);
        MovieMakeEntries(self->movie);
    }
    self->pieceList = calloc(1, sizeof *self->pieceList);
    if (self->pieceList) {
        C2DList_Init(self->pieceList);
        C2DList_Build(self->pieceList, self->raceKind >= 1 && self->raceKind <= 3 ? self->raceKind - 1 : 3, self);
    }
    return 1;
}

/* The parts of the panel type, and how many the table has. */
static const PanelPart *PanelParts(int32_t panelType, int32_t *count)
{
    if (panelType == PANEL_PACMAN) {
        *count = (int32_t)RR_COUNT(g_panelPartsPm);
        return g_panelPartsPm;
    }
    if (panelType == PANEL_RALLYX) {
        *count = (int32_t)RR_COUNT(g_panelPartsRx);
        return g_panelPartsRx;
    }
    *count = (int32_t)RR_COUNT(g_panelPartsNm);
    return g_panelPartsNm;
}

/* @from 0x089ad0
   The textures of area 1 go with the area; those entered by themselves are dropped here. */
int32_t CRace2DNormal_End(CRace2DBase *self)
{
    int32_t count;
    const PanelPart *part = PanelParts(self->panelType, &count);

    if (self->pieceList) {
        C2DList_FreePieces(self->pieceList);
        free(self->pieceList);
        self->pieceList = NULL;
    }
    if (self->movie) {
        SwgMovieRelease(self->movie);
        MovieFreeBlock(self->movie);
    }
    for (int32_t i = 0; i < count; i++) {
        if (self->panelPart[i]) {
            if (part[i].kind == 0)
                DropTextureFile(self->panelPart[i]);
            self->panelPart[i] = NULL;
        }
    }
    if (self->movie) {
        MovieDestruct(self->movie);
        free(self->movie);
        self->movie = NULL;
    }
    self->panelFile = NULL;
    return 1;
}

/* @from 0x089c30 */
int32_t CRace2DNormal_Step(CRace2DBase *self)
{
    if (self->pieceList)
        C2DList_StepPieces(self->pieceList);
    CFadeMask_Step(self->fade);
    return 0;
}

/* Where a quad of the panel sits in the window and what it is named with. */
typedef struct QuadPlace {
    const void *owner;
    int32_t anchor;
} QuadPlace;

/* The panel's sprites, each by the edge its piece sits at. (The original draws them all in one go with
   MovieDrawEntries, on a screen of one size.) */
static void DrawPanel(SwgPlayer *movie, C2DList *list)
{
    GfxList *l = gfx_frame();
    SwgDrawState state;
    QuadPlace *place;
    int32_t anchor = -1;

    if (!movie->quads || movie->quadCount <= 0)
        return;
    place = gfx_frame_alloc((size_t)movie->quadCount * sizeof *place);
    for (int32_t i = 0; i < movie->quadCount; i++)
        place[i] = (QuadPlace){ NULL, GFX_ANCHOR_CENTRE };
    for (int32_t p = 0; list && p < list->count; p++) {
        C2DDecorationBase *piece = list->piece[p];
        int32_t n = piece ? piece->vt->SpriteCount(piece) : 0;

        for (int32_t i = 0; i < n; i++) {
            int32_t q = piece->vt->SpriteHandle(piece, i);

            if (q >= 0 && q < movie->quadCount)
                place[q] = (QuadPlace){ C2DDecorationBase_GetSpriteOwner(piece, i),
                                        C2DDecorationBase_GetSpriteAnchor(piece, i) };
        }
    }

    SwgBeginQuadState(&state);
    for (int32_t i = 0; i < movie->quadCount; i++) {
        const SwgQuad *q = &movie->quads[i];

        if (!q->visible && !q->mask)
            continue;
        if (place[i].anchor != anchor) {
            anchor = place[i].anchor;
            gfx_anchor(l, anchor);
        }
        gfx_object(l, place[i].owner, 0);
        if (q->visible)
            SwgWriteQuad(l, &state, q, movie->textures);
        else if (q->mask == 1)
            WriteDiscMask(l);
        else if (q->mask == 2)
            EndDiscMask(l);
    }
    SwgEndQuadState();
    gfx_object(l, NULL, 0);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
}

/* @from 0x089c78 */
void CRace2DNormal_Draw(CRace2DBase *self)
{
    MovieDrawBegin();
    if (self->pieceList)
        C2DList_DrawPieces(self->pieceList);
    MovieDrawState();
    DrawPanel(self->movie, self->pieceList);
    CFadeMask_Draw(self->fade);
}

/* A part from the package of the player's car. */
static void *FindCarPart(const char *name)
{
    snprintf(g_sceneName, sizeof g_sceneName, "%s_M",
             CDataBase_Get(&g_carDataBase, "CarName", g_raceInfo->car.name, 0, 0));
    return CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, g_sceneName), name);
}

/* A part from the panel's package in the console's language. */
static void *FindPanelPart(const char *name)
{
    return CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, GetPauseMenuName()), name);
}

/* The parts that show the speed's unit, which American English has in miles. */
static bool IsSpeedUnitPart(int32_t panelType, uint32_t id)
{
    if (panelType == PANEL_PACMAN)
        return id == 0x400001f;
    if (panelType == PANEL_RALLYX)
        return id == 0x400001e;
    return id == 0x4000022 || id == 0x4000023;
}

/* @from 0x089cd4
   Part 27 is the course's map, found among all the packages; those after it are the meter's, in the car's own
   package. */
int32_t CRace2DNormal_LoadPanelParts(CRace2DNormal *race, int32_t arg)
{
    CRace2DBase *self = &race->base;
    int32_t count;
    const PanelPart *part = PanelParts(self->panelType, &count);

    (void)arg;
    if (self->panelType == PANEL_PACMAN)
        self->panelFile = FindPanelPart("soukou_pm_swg");
    else if (self->panelType == PANEL_RALLYX)
        self->panelFile = FindPanelPart("soukou_rx_swg");
    else
        self->panelFile = FindPanelPart("soukou_nm_swg");
    for (int32_t i = 0; i < count; i++) {
        uint32_t id = part[i].id;
        void *obj;

        if (part[i].kind == -1)
            return 0;
        if (i == 27) {
            obj = CSequence_FindNamedData(&g_sequence, part[i].name);
        } else if (i >= 28) {
            char name[32];

            snprintf(name, sizeof name, "%s%s", part[i].name,
                     IsSpeedUnitPart(self->panelType, id) && IsAmericanEnglish() ? "_MPH" : "");
            obj = FindCarPart(name);
        } else {
            obj = FindPanelPart(part[i].name);
        }
        if (part[i].kind == 0)
            EnterTextureFile(obj, (int)id);
        else
            LoadTexturesIntoArea(1, obj, (int)id);
        self->panelIds[i] = self->panelTextures[i] = (int32_t)id;
        self->panelPart[i] = obj;
    }
    return 0;
}

/* @from 0x08a060 */
int32_t CRace2DNormal_FindCourseIndex(CRace2DNormal *self, const char *course)
{
    static const char *const names[25] = {
        "Mountain_N", "Mountain_R", "Advanced_N", "Advanced_R", "OverPassCity_N",
        "OverPassCity_R", "HeavenAndHell_N", "HeavenAndHell_R", "Short_N", "Short_R",
        "City_N", "City_R", "Plateau_N", "Plateau_R", "Novice_N", "Novice_R",
        "LakeSideGate_N", "LakeSideGate_R", "WonderHill_N", "WonderHill_R", "Long_N",
        "Long_R", "Town_N", "Town_R", "Test_Course",
    };

    (void)self;
    for (int32_t i = 0; i < 25; i++)
        if (strcmp(course, names[i]) == 0)
            return i;
    return 0;
}
