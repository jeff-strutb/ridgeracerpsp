/* Saving and loading: the one request the game hands to the system's save dialog, and the dialog's
   steps. A slot is named by its number, as three digits. */
#include <stdio.h>
#include <string.h>
#include "sound/NuSound.h"
#include "system/Graphics.h"
#include "system/Language.h"
#include "system/MainLoopJob.h"
#include "system/SaveData.h"

CSaveData g_saveData;
uint8_t g_stickInserted;

/* @from 0x00600c
   Forgets that a memory stick was put in. */
void ClearStickInserted(void)
{
    g_stickInserted = 0;
}

/* @from 0x006018
   Whether one was put in since then. The saves lie in a folder, which is always there: never. */
uint8_t WasStickInserted(void)
{
    return g_stickInserted;
}

/* @from 0x006094
   The free space for saves in kilobytes, or -1 when it cannot be told. */
int GetMemoryStickFreeKB(void)
{
    return os_save_free_kb();
}

/* @from 0x006730 0x006774
   Prepares the request's common settings. */
void CSaveData_Init(CSaveData *self)
{
    CSaveData_InitRequest(self);
}

/* @from 0x006794
   Nothing to release. */
void CSaveData_Fini(CSaveData *self)
{
    (void)self;
}

/* @from 0x00612c
   Empties the request and sets the dialog's language. */
void CSaveData_InitRequest(CSaveData *self)
{
    int language = GetLanguage();

    memset(&self->param, 0, sizeof self->param);
    self->title[0] = self->savedataTitle[0] = self->detail[0] = 0;
    self->fileName[0] = 0;
    self->icon1 = self->pic1 = NULL;
    self->icon1Size = self->pic1Size = 0;
    self->param.title = self->title;
    self->param.save_title = self->savedataTitle;
    self->param.detail = self->detail;
    self->param.language = language == LANG_AMERICAN ? LANG_ENGLISH : language;
}

/* @from 0x0061a0
   What is written, or where to read it to: the buffer, its room, and the bytes in it. */
void CSaveData_SetDataBuffer(CSaveData *self, void *buf, int bufSize, int size)
{
    self->param.data = buf;
    self->param.data_cap = bufSize;
    self->param.data_size = size;
}

/* @from 0x0061b0
   The three texts shown for the save: the game's title, the save's, and its details. */
void CSaveData_SetTitles(CSaveData *self, const char *title, const char *savedataTitle, const char *detail)
{
    snprintf(self->title, sizeof self->title, "%s", title);
    snprintf(self->savedataTitle, sizeof self->savedataTitle, "%s", savedataTitle);
    snprintf(self->detail, sizeof self->detail, "%s", detail);
}

/* @from 0x006260
   The picture shown for it. */
void CSaveData_SetIcon0(CSaveData *self, void *buf, int size)
{
    self->param.icon = buf;
    self->param.icon_size = size;
}

/* @from 0x006274
   The moving picture. */
void CSaveData_SetIcon1(CSaveData *self, void *buf, int size)
{
    self->icon1 = buf;
    self->icon1Size = size;
}

/* @from 0x006288
   The picture behind it. */
void CSaveData_SetPic1(CSaveData *self, void *buf, int size)
{
    self->pic1 = buf;
    self->pic1Size = size;
}

/* @from 0x00629c
   No sound for it: the request has none. */
void CSaveData_ClearSnd0(CSaveData *self)
{
    (void)self;
}

/* @from 0x0062ac
   The saves are the game's own: named by its product code. */
void CSaveData_SetGameName(CSaveData *self)
{
    snprintf(self->param.game, sizeof self->param.game, "%s", GetProductCode());
}

/* @from 0x006300
   Names the slot by its number. */
void CSaveData_SetSaveName(CSaveData *self, int n)
{
    snprintf(self->param.slot, sizeof self->param.slot, "%03d", n);
}

/* @from 0x006328
   Names the file in the slot. */
void CSaveData_SetFileName(CSaveData *self)
{
    snprintf(self->fileName, sizeof self->fileName, "DATA.BIN");
}

/* @from 0x00634c
   One slot, by its number. */
void CSaveData_SetSlot(CSaveData *self, int n)
{
    CSaveData_SetGameName(self);
    CSaveData_SetSaveName(self, n);
    CSaveData_SetFileName(self);
    self->param.focus = 0;
}

/* @from 0x006394
   Loads a slot without a word. */
void CSaveData_PrepareAutoLoad(CSaveData *self, int n)
{
    self->param.mode = OS_SAVE_AUTOLOAD;
    CSaveData_SetSlot(self, n);
}

/* @from 0x0063b4
   Saves to a slot without a word. */
void CSaveData_PrepareAutoSave(CSaveData *self, int n)
{
    self->param.mode = OS_SAVE_AUTOSAVE;
    CSaveData_SetSlot(self, n);
}

/* @from 0x0063d8
   Loads a slot through the dialog. */
void CSaveData_PrepareLoad(CSaveData *self, int n)
{
    self->param.mode = OS_SAVE_LOAD;
    CSaveData_SetSlot(self, n);
}

/* @from 0x0063fc
   Saves to a slot through the dialog. */
void CSaveData_PrepareSave(CSaveData *self, int n)
{
    self->param.mode = OS_SAVE_SAVE;
    CSaveData_SetSlot(self, n);
}

/* The slots of a list: count of them, numbered from first. */
static void SetList(CSaveData *self, int mode, int first, int count)
{
    int i;

    self->param.mode = mode;
    CSaveData_SetGameName(self);
    for (i = 0; i < count && i < RR_COUNT(self->names); i++)
        snprintf(self->names[i], sizeof self->names[i], "%03d", first + i);
    if (i < RR_COUNT(self->names))
        self->names[i][0] = 0;
    self->param.slots = (const char (*)[20])self->names;
    CSaveData_SetFileName(self);
}

/* @from 0x006420
   The player picks a slot to load. */
void CSaveData_PrepareLoadList(CSaveData *self, int first, int count)
{
    SetList(self, OS_SAVE_LIST_LOAD, first, count);
}

/* @from 0x0064dc
   The player picks a slot to save to. */
void CSaveData_PrepareSaveList(CSaveData *self, int first, int count)
{
    SetList(self, OS_SAVE_LIST_SAVE, first, count);
    self->param.focus = 0;
}

/* @from 0x00659c
   The player picks a slot to delete. */
void CSaveData_PrepareDeleteList(CSaveData *self, int first, int count)
{
    SetList(self, OS_SAVE_LIST_DELETE, first, count);
}

/* @from 0x006658
   Asks only whether there is room. */
void CSaveData_PrepareSizeQuery(CSaveData *self)
{
    self->param.mode = OS_SAVE_SIZES;
}

/* @from 0x006664
   Opens the dialog with the prepared request. */
int CSaveData_StartDialog(CSaveData *self)
{
    return os_save_begin(&self->param);
}

/* @from 0x006680
   A step of the dialog, not in a tick that is not drawn. 1 once it has closed, with its result
   kept. */
int CSaveData_UpdateDialog(CSaveData *self)
{
    if (g_mainLoopJob->catchUp)
        return 0;
    WaitGraphics();
    switch (os_save_status()) {
    case OS_DIALOG_VISIBLE:
        return os_save_update();
    case OS_DIALOG_FINISHED:
        return os_save_shutdown();
    case OS_DIALOG_NONE:
        self->result = self->param.result;
        return 1;
    }
    return 0;
}

/* @from 0x006728
   Does nothing. */
void OnDialogClosed(void)
{
}
