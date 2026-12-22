/* MenuStart.h: the title's menu ("PRESS START BUTTON"), with the Rally-X game that is played while the
 * game loads. */
#ifndef SEQUENCE_MENUSTART_H
#define SEQUENCE_MENUSTART_H

#include "sequence/MenuBase.h"

struct CStartMenu;
/* The object behind the movie. */
typedef struct CStartMenuSub {
    CSwgSub base;
    struct CStartMenu *owner;
} CStartMenuSub;
RR_SIZE32(CStartMenuSub, 0x10);

typedef struct CStartMenu {
    CBaseMenu base;
    int32_t choice;                     /* MENU_TAKE_CHOICE: 1 START was pressed */
    CStartMenuSub sub;
    int32_t notice;                     /* CStartMenuData's */
    TexFile *textures[10];
    bool packagesLoaded;                /* the title's packages are in: Rally-X may end */
    bool miniGameOffered;               /* the movie has started Rally-X */
    bool titleMenuFlag;                 /* CStartMenuData's */
    bool miniGameLoaded;                /* Rally-X's packages are in: it may start */
} CStartMenu;
RR_SIZE32(CStartMenu, 0x20c);
RR_OFF32(CStartMenu, sub, 0x1cc);
RR_OFF32(CStartMenu, textures, 0x1e0);
RR_OFF32(CStartMenu, miniGameLoaded, 0x20b);

extern const CBaseMenuVtbl g_CStartMenuVtbl;
extern const CSwgSubVtbl g_CStartMenuSubVtbl;
extern bool g_rallyXStarted;

void CStartMenu_Init(CStartMenu *self);
void CStartMenu_Fini(CStartMenu *self);
void CStartMenu_Delete(CStartMenu *self);
int  CStartMenu_SetSettings(CStartMenu *self, const CMenuData *data, int unused);
void CStartMenu_Setup(CStartMenu *self, const SwgData *movie, const TexPack *textures);
void CStartMenu_Close(CStartMenu *self);
int  CStartMenu_TakeResult(CStartMenu *self, int kind);
/* A tick of Rally-X once the movie has started it; 1 while its packages are not in. */
int  CStartMenu_RunRallyX(CStartMenu *self);
/* GetSettings, LoadingFinished and RallyXLoaded are in sequence/StartMenu.h. */

int  CStartMenuSub_AnswerQuery(CSwgSub *self, int id);
void CStartMenuSub_HandleEvent(CSwgSub *self, int id, int value);
int  StartMenuDrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a);

#endif
