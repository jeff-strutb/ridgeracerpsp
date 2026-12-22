/* The 2D picture over a replay and a movie: only bars and text, no panel. */
#include "race/Race2DAvPlayer.h"

#include <stdlib.h>

#include "swg/SwgPlayer.h"
#include "swg/SwgFiles.h"

const CRace2DBaseVtbl CRace2DAvPlayer_vtbl = {
    .Fini = CRace2DAvPlayer_Fini,
    .Delete = CRace2DAvPlayer_Delete,
    .Begin = CRace2DAvPlayer_Begin,
    .End = CRace2DAvPlayer_End,
    .Step = CRace2DAvPlayer_Step,
    .Draw = CRace2DAvPlayer_Draw,
};

void CRace2DAvPlayer_Init(CRace2DAvPlayer *self)
{
    CRace2DBase_Init(&self->base);
    self->base.vt = &CRace2DAvPlayer_vtbl;
}

/* @from 0x08a388 */
void CRace2DAvPlayer_Fini(CRace2DBase *self)
{
    CRace2DBase_Fini(self);
}

/* @from 0x08a398 */
void CRace2DAvPlayer_Delete(CRace2DBase *self)
{
    CRace2DAvPlayer_Fini(self);
    free(self);
}

/* @from 0x08a144
   Mode 2 is the movie player's, the other a replay's. */
int32_t CRace2DAvPlayer_Begin(CRace2DBase *self, int32_t a, int32_t b)
{
    CRace2DBase_Begin(self, a, b);
    SwgHeapInit(0x200000);
    for (int32_t i = 0; i < PANEL_PARTS; i++) {
        self->panelPart[i] = NULL;
        self->panelIds[i] = 0;
        self->panelTextures[i] = 0;
    }
    self->qualifyPosition = 4;
    self->courseMirrored = a;
    self->raceKind = 1;
    self->panelType = 0;
    self->courseIndex = 0;
    self->tourNum = 0;
    self->tourSubNum = 0;
    self->panelFile = NULL;
    self->movie = calloc(1, sizeof *self->movie);
    if (!self->movie)
        return -1;
    MovieConstruct(self->movie);
    MovieInit(self->movie);
    self->pieceList = calloc(1, sizeof *self->pieceList);
    if (self->pieceList) {
        C2DList_Init(self->pieceList);
        C2DList_Build(self->pieceList, self->mode == 2 ? 4 : 5, self);
    }
    return 1;
}

/* @from 0x08a244 */
int32_t CRace2DAvPlayer_End(CRace2DBase *self)
{
    if (self->pieceList) {
        C2DList_FreePieces(self->pieceList);
        free(self->pieceList);
        self->pieceList = NULL;
    }
    if (self->movie) {
        MovieFreeBlock(self->movie);
        MovieDestruct(self->movie);
        free(self->movie);
        self->movie = NULL;
    }
    self->panelFile = NULL;
    return 1;
}

/* @from 0x08a2ec */
int32_t CRace2DAvPlayer_Step(CRace2DBase *self)
{
    if (self->pieceList)
        C2DList_StepPieces(self->pieceList);
    CFadeMask_Step(self->fade);
    return 0;
}

/* @from 0x08a334 */
void CRace2DAvPlayer_Draw(CRace2DBase *self)
{
    MovieDrawBegin();
    if (self->pieceList)
        C2DList_DrawPieces(self->pieceList);
    MovieDrawState();
    CFadeMask_Draw(self->fade);
}
