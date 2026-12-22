/* ItemTable.h: the cursor over a movie's buttons. ItemSelector itself is in swg/Swg.h, with the
 * functions a movie calls. */
#ifndef SYSTEM_ITEMTABLE_H
#define SYSTEM_ITEMTABLE_H

#include "swg/Swg.h"

/* What ItemSelector_RunCommand does with each event, by its type. */
typedef void (*ItemCommand)(ItemSelector *self, SwgEvent *event);
extern const ItemCommand g_itemCommands[7];     /* written out in ItemTable.c; NULL: nothing */
extern const int32_t g_linkOfDirection[4] RR_DATA(0x1d8470);    /* SwgSelectorItem.link of a direction */

void ItemSelector_SelectById(ItemSelector *self, int id);
void SetHotItem(ItemSelector *self, int index);
void ItemSelector_MoveHotItem(ItemSelector *self, SwgEvent *event);
void ItemSelector_SelectItemById(ItemSelector *self, SwgEvent *event);
void ItemSelector_SelectItemAt(ItemSelector *self, SwgEvent *event);
void ItemSelector_PressHotItem(ItemSelector *self, SwgEvent *event);
void ItemSelector_ReleaseHotItem(ItemSelector *self, SwgEvent *event);

#endif
