/* StartMenu.h: what the title job tells the start menu (the class is in sequence/MenuMovie.h). */
#ifndef SEQUENCE_STARTMENU_H
#define SEQUENCE_STARTMENU_H

#include "sequence/MenuData.h"
#include "sequence/MenuMovie.h"

/* Virtual: the packages the title loads are in. */
void CStartMenu_LoadingFinished(CStartMenu *self);
/* Virtual: the start menu hands no settings back; 0. */
int  CStartMenu_GetSettings(CStartMenu *self, CMenuData *data, int kind);
/* Virtual: the packages of the Rally-X game are in. */
void CStartMenu_RallyXLoaded(CStartMenu *self);
void ClearStartMenuRecord(StartMenuRecord *s);

#endif
