/* MenuResult.h: the result menu, after a race and after a wireless race. The staff roll and the ending
 * run over it too. */
#ifndef SEQUENCE_MENURESULT_H
#define SEQUENCE_MENURESULT_H

#include "sequence/MenuBase.h"

struct CResultMenu;
typedef struct CResultMenuSub {
    CSwgSub base;
    struct CResultMenu *owner;
    bool unusedFlag16;                  /* cleared by the constructor, never read */
} CResultMenuSub;
RR_SIZE32(CResultMenuSub, 0x14);

typedef struct CResultMenu {
    CBaseMenu base;
    CResultMenuSub sub;
    TexFile *textures[101];
    int32_t mode;                       /* settings.mode as the menu was given it: 3 the time attack, 4 a
                                           wireless race */
    CRaceResultData race;
    CResultMenuData settings;           /* its mode is also what the movie sets last */
    CWirelessRaceResultData wireless;
    StartMenuRecord record;
    int32_t choice;                     /* MENU_TAKE_CHOICE: 1 to 4 */
    int32_t course;                     /* the next wireless race's course, which the host steps through */
} CResultMenu;
RR_SIZE32(CResultMenu, 0x1108);
RR_OFF32(CResultMenu, textures, 0x1dc);
RR_OFF32(CResultMenu, mode, 0x370);
RR_OFF32(CResultMenu, race, 0x374);
RR_OFF32(CResultMenu, settings, 0x3f4);
RR_OFF32(CResultMenu, wireless, 0x40c);
RR_OFF32(CResultMenu, record, 0x4f8);
RR_OFF32(CResultMenu, choice, 0x1100);

extern const CBaseMenuVtbl g_CResultMenuVtbl;
extern const CSwgSubVtbl g_CResultMenuSubVtbl;

void CResultMenu_Init(CResultMenu *self);
void CResultMenu_Fini(CResultMenu *self);
void CResultMenu_Delete(CResultMenu *self);
int  CResultMenu_SetSettings(CResultMenu *self, const CMenuData *data, int unused);
int  CResultMenu_GetSettings(CResultMenu *self, CMenuData *data, int unused);
void CResultMenu_Setup(CResultMenu *self, const SwgData *movie, const TexPack *textures);
void CResultMenu_Close(CResultMenu *self);
void ResultMenuStepMovie(CResultMenu *self);
int  CResultMenu_TakeResult(CResultMenu *self, int kind);
/* The host of a wireless race picks the next course with left and right. */
void CResultMenu_StepPad(CResultMenu *self);
void CResultMenu_SetCourse(CResultMenu *self, int course);
int  CResultMenu_GetCourse(CResultMenu *self);

int  ResultMenuAnswerQuery(CSwgSub *self, int id);
void CResultMenuSub_HandleEvent(CSwgSub *self, int id, int value);
int  ResultMenuDrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a);
void ResultMenuEmptySlot10(CSwgSub *self, const char *name);

#endif
