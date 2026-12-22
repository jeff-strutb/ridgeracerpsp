/* StartMenuData.c: the settings of the title's menu. */
#include <stdlib.h>

#include "sequence/StartMenuData.h"

const CMenuDataVtbl g_CStartMenuDataVtbl = {
    (void (*)(CMenuData *))CStartMenuData_Fini,
    (void (*)(CMenuData *))CStartMenuData_Delete,
    (void (*)(CMenuData *))CStartMenuData_Reset,
};

/* @from 0x07ab80 0x07aba8 */
void CStartMenuData_Fini(CStartMenuData *self)
{
    self->base.vt = &g_CStartMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07abd0 */
void CStartMenuData_Delete(CStartMenuData *self)
{
    CStartMenuData_Fini(self);
    free(self);
}

/* @from 0x07ac08 */
void CStartMenuData_Reset(CStartMenuData *self)
{
    self->base.type = MENU_DATA_START;
    self->notice = 0;
    self->titleMenuFlag = true;
}
