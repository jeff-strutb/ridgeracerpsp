/* Race2DBase.h: CRace2DBase, the 2D picture over a race: its panel, its pieces and the mask that fades
 * the screen. There are two: the race's own, and the one while a movie plays. */
#ifndef RACE_RACE2DBASE_H
#define RACE_RACE2DBASE_H

#include "race/Race2DParts.h"
#include "rr/rr_gfx.h"
#include "rr/rr_types.h"
#include "swg/Swg.h"

/* ---- the fade mask ---- */
typedef struct CFadeMask CFadeMask;
typedef struct CFadeMaskVtbl {
    void (*Fini)(CFadeMask *self);
    void (*Delete)(CFadeMask *self);
} CFadeMaskVtbl;
struct CFadeMask {
    const CFadeMaskVtbl *vt;
    uint8_t on;
    int32_t hold;               /* it stays when the fade is done */
    GfxColor color;
    uint32_t alpha;
    float frames;               /* 0: no fade runs */
    float rate;
    float frame;
};
RR_SIZE32(CFadeMask, 0x20);
extern const CFadeMaskVtbl CFadeMask_vtbl;
extern CFadeMask g_fadeMask;

void CFadeMask_Init(CFadeMask *self);
void CFadeMask_Fini(CFadeMask *self);
void CFadeMask_Delete(CFadeMask *self);
int32_t CFadeMask_Step(CFadeMask *self);
void CFadeMask_Draw(CFadeMask *self);           /* over the whole window (GFX_ANCHOR_FILL) */

/* ---- the overlay ---- */
enum { PANEL_PARTS = 128 };

typedef struct CRace2DBaseVtbl {
    void (*Fini)(CRace2DBase *self);
    void (*Delete)(CRace2DBase *self);
    int32_t (*Begin)(CRace2DBase *self, int32_t a, int32_t b);
    int32_t (*End)(CRace2DBase *self);
    int32_t (*Step)(CRace2DBase *self);
    void (*Draw)(CRace2DBase *self);
} CRace2DBaseVtbl;
struct CRace2DBase {
    const CRace2DBaseVtbl *vt;
    int32_t mode;               /* 0 the race, 1 a replay, 2 a movie: SelectOverlay */
    int32_t raceKind;           /* 1..5 */
    int32_t qualifyPosition;
    int32_t tourNum, tourSubNum;
    int32_t startLevel;         /* the pieces slide in at 16 */
    int32_t panelType;          /* the car's meter, g_meterLayouts */
    int32_t courseIndex;        /* 0..24 */
    int32_t courseMirrored;
    int32_t recordsShown;
    void *panelPart[PANEL_PARTS];           /* the textures of the panel: files, */
    int32_t panelIds[PANEL_PARTS];          /* and texture numbers, by the movie's sprites */
    int32_t panelTextures[PANEL_PARTS];
    void *panelFile;            /* the panel's movie */
    SwgPlayer *movie;
    CFadeMask *fade;
    C2DList *pieceList;
};
RR_SIZE32(CRace2DBase, 0x63c);
RR_OFF32(CRace2DBase, panelPart, 0x2c);
RR_OFF32(CRace2DBase, panelFile, 0x62c);

extern CRace2DBase *g_currentOverlay;

void SelectOverlay(int32_t mode);
void CRace2DBase_Init(CRace2DBase *self);
void CRace2DBase_Fini(CRace2DBase *self);
void CRace2DBase_Delete(CRace2DBase *self);
int32_t CRace2DBase_Begin(CRace2DBase *self, int32_t a, int32_t b);
void CRace2DBase_ShowPieceKind(CRace2DBase *self, int32_t kind, int32_t on);
void CRace2DBase_SetFadeVisible(CRace2DBase *self, bool on);
void CRace2DBase_FadeFromBlack(CRace2DBase *self, int32_t frames);
void CRace2DBase_FadeToBlack(CRace2DBase *self, int32_t frames);

#endif
