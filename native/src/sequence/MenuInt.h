/* MenuInt.h: shared by the files of the menus only. */
#ifndef MENU_INT_H
#define MENU_INT_H

#include "sequence/MenuBase.h"

static inline SwgPlayer *menu_player(CBaseMenu *self) { return &self->player; }

/* The entries of a menu's method table: they take a CBaseMenu and call the menu's own method.
   MENU_COMMON_SLOTS makes those that every menu has. */
#define MENU_SLOT(ret, f, params, args)  static ret f##_slot params { return f args; }
#define MENU_VOID_SLOT(f, params, args)  static void f##_slot params { f args; }
#define MENU_COMMON_SLOTS(C) \
    MENU_VOID_SLOT(C##_Fini, (CBaseMenu *m), ((C *)m)) \
    MENU_VOID_SLOT(C##_Delete, (CBaseMenu *m), ((C *)m)) \
    MENU_SLOT(int, C##_SetSettings, (CBaseMenu *m, const CMenuData *d, int unused), ((C *)m, d, unused)) \
    MENU_SLOT(int, C##_GetSettings, (CBaseMenu *m, CMenuData *d, int unused), ((C *)m, d, unused)) \
    MENU_VOID_SLOT(C##_Setup, (CBaseMenu *m, const SwgData *movie, const TexPack *t), ((C *)m, movie, t)) \
    MENU_VOID_SLOT(C##_Close, (CBaseMenu *m), ((C *)m))
#define MENU_COMMON_ENTRIES(C) \
    .Fini = C##_Fini_slot, .Delete = C##_Delete_slot, .SetSettings = C##_SetSettings_slot, \
    .GetSettings = C##_GetSettings_slot, .Setup = C##_Setup_slot, .Close = C##_Close_slot

#endif
