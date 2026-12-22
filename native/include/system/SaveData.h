/* SaveData.h: saving to and loading from numbered slots. (SaveData.cpp, MemoryStickEvent.c.)
 *
 * The request goes to os_save_begin (rr/rr_os.h), which stands in for the console's save dialog and
 * gives the same results. */
#ifndef SYSTEM_SAVEDATA_H
#define SYSTEM_SAVEDATA_H

#include "rr/rr_os.h"
#include "rr/rr_types.h"

typedef struct CSaveData {
    OsSaveRequest param;                /* its texts and slots point at the copies below */
    char title[128], savedataTitle[128], detail[1024];
    char fileName[16];                  /* kept as the original has it; the slot's file is DATA.BIN */
    const void *icon1, *pic1;           /* the moving icon and the background: nothing shows them */
    int32_t icon1Size, pic1Size;
    int32_t result;                     /* of the dialog closed last: OS_SAVE_* */
    char names[1024][20];               /* the slots of a list */
} CSaveData;
extern CSaveData g_saveData;

int  GetMemoryStickFreeKB(void);        /* free space on the disk; -1: cannot tell */

void CSaveData_Init(CSaveData *self);
void CSaveData_Fini(CSaveData *self);
void CSaveData_InitRequest(CSaveData *self);
void CSaveData_SetDataBuffer(CSaveData *self, void *buf, int bufSize, int size);
void CSaveData_SetTitles(CSaveData *self, const char *title, const char *savedataTitle, const char *detail);
void CSaveData_SetIcon0(CSaveData *self, void *buf, int size);
void CSaveData_SetIcon1(CSaveData *self, void *buf, int size);
void CSaveData_SetPic1(CSaveData *self, void *buf, int size);
void CSaveData_ClearSnd0(CSaveData *self);
void CSaveData_SetGameName(CSaveData *self);
void CSaveData_SetSaveName(CSaveData *self, int n);
void CSaveData_SetFileName(CSaveData *self);
void CSaveData_SetSlot(CSaveData *self, int n);
void CSaveData_PrepareAutoLoad(CSaveData *self, int n);
void CSaveData_PrepareAutoSave(CSaveData *self, int n);
void CSaveData_PrepareLoad(CSaveData *self, int n);
void CSaveData_PrepareSave(CSaveData *self, int n);
void CSaveData_PrepareLoadList(CSaveData *self, int first, int count);
void CSaveData_PrepareSaveList(CSaveData *self, int first, int count);
void CSaveData_PrepareDeleteList(CSaveData *self, int first, int count);
void CSaveData_PrepareSizeQuery(CSaveData *self);
int  CSaveData_StartDialog(CSaveData *self);
int  CSaveData_UpdateDialog(CSaveData *self);   /* 1 once it has closed */
void OnDialogClosed(void);

/* Whether a memory stick was put in since the flag was cleared: the saves lie in a folder, so never. */
extern uint8_t g_stickInserted;
void ClearStickInserted(void);
uint8_t WasStickInserted(void);

#endif
