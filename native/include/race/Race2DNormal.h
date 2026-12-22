/* Race2DNormal.h: CRace2DNormal, the 2D picture of a race: loads the panel of the car's meter type and
 * the pieces of the kind of race. */
#ifndef RACE_RACE2DNORMAL_H
#define RACE_RACE2DNORMAL_H

#include "race/Race2DBase.h"
#include "rr/rr_types.h"

typedef struct CRace2DNormal {
    CRace2DBase base;
} CRace2DNormal;
RR_SIZE32(CRace2DNormal, 0x63c);

/* A texture of a panel. */
typedef struct PanelPart {
    int32_t kind;               /* 0: held as a file and dropped at the end, 1: loaded into area 1, -1: end */
    uint32_t id;
    char name[16];              /* in the panel's package; entries 28 on in the car's "<car>_M" */
} PanelPart;
RR_SIZE32(PanelPart, 0x18);

extern const CRace2DBaseVtbl CRace2DNormal_vtbl;
extern CRace2DNormal g_race2DNormal;
extern const PanelPart g_panelPartsNm[36] RR_DATA(0x1d3d44);    /* most cars; no end entry, the loader stops at 36 */
extern const PanelPart g_panelPartsPm[35] RR_DATA(0x1d40a4);    /* the Pac-Man car */
extern const PanelPart g_panelPartsRx[32] RR_DATA(0x1d43ec);    /* the Rally-X car */

void CRace2DNormal_Init(CRace2DNormal *self);
void CRace2DNormal_Fini(CRace2DBase *self);
void CRace2DNormal_Delete(CRace2DBase *self);
int32_t CRace2DNormal_Begin(CRace2DBase *self, int32_t a, int32_t b);
int32_t CRace2DNormal_End(CRace2DBase *self);
int32_t CRace2DNormal_Step(CRace2DBase *self);
void CRace2DNormal_Draw(CRace2DBase *self);
int32_t CRace2DNormal_LoadPanelParts(CRace2DNormal *self, int32_t arg);
int32_t CRace2DNormal_FindCourseIndex(CRace2DNormal *self, const char *course);

#endif
