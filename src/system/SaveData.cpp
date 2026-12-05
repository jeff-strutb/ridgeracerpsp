/* The memory stick and the system save and load dialog (retail 0x006040 to 0x0067b4): watching
   the stick, measuring its free space, and the one save data request the game hands to the
   system utility. The two functions at 0x006774 and 0x006794 are the object file's own static
   constructor and destructor entry points, which the compiler generates. */

#include <stdio.h>
#include <string.h>
#include "psp/kernel.h"

int GetLanguage();
void WaitGraphics();

extern "C" {
int sceIoDevctl(const char *dev, unsigned int cmd, void *indata, int inlen, void *outdata, int outlen);
int sceUtilitySavedataInitStart(void *params);
int sceUtilitySavedataGetStatus(void);
int sceUtilitySavedataUpdate(int unknown);
int sceUtilitySavedataShutdownStart(void);
}

extern "C" int MemoryStickCallback(int arg1, int arg2, void *common);
extern "C" const char *GetProductCode(void);

/* The part of the main loop job this object file reads: a flag byte set while the game is
   held (the system menu or a suspend) and the utility dialog must not be advanced. */
struct MainLoopJobView {
    char m0[14];
    unsigned char held;
};
extern MainLoopJobView *g_mainLoopJob;

struct MsSize {
    unsigned int maxClusters;
    unsigned int m4;
    unsigned int freeClusters;
    unsigned int sectorSize;
    unsigned int sectorCount;
};

struct SavedataFileData {
    void *buf;
    int bufSize;
    int size;
    int unknown;
};

struct SavedataSFOParam {
    char title[128];
    char savedataTitle[128];
    char detail[1024];
    unsigned char parentalLevel;
    char pad[3];
};

struct SavedataParam {
    int size;
    int language;
    int buttonSwap;
    int graphicsThread;
    int accessThread;
    int fontThread;
    int soundThread;
    int result;
    int reserved[4];
    int mode;
    int bind;
    int overwrite;
    char gameName[16];
    char saveName[20];
    char *saveNameList;
    char fileName[16];
    void *dataBuf;
    int dataBufSize;
    int dataSize;
    SavedataSFOParam sfoParam;
    SavedataFileData icon0FileData;
    SavedataFileData icon1FileData;
    SavedataFileData pic1FileData;
    SavedataFileData snd0FileData;
    int focus;
};

class CSaveData {
public:
    CSaveData() { InitRequest(); }
    ~CSaveData() {}
    void InitRequest();
    void SetDataBuffer(void *buf, int bufSize, int size);
    void SetTitles(const char *title, const char *savedataTitle, const char *detail);
    void SetIcon0(void *buf, int size);
    void SetIcon1(void *buf, int size);
    void SetPic1(void *buf, int size);
    void ClearSnd0();
    void SetGameName();
    void SetSaveName(int n);
    void SetFileName();
    void SetSlot(int n);
    void PrepareAutoLoad(int n);
    void PrepareAutoSave(int n);
    void PrepareLoad(int n);
    void PrepareSave(int n);
    void PrepareLoadList(int first, int count);
    void PrepareSaveList(int first, int count);
    void PrepareDeleteList(int first, int count);
    void PrepareSizeQuery();
    int StartDialog();
    int UpdateDialog();

    SavedataParam param;
    int result;
    char names[1024][20];
};

/* @implements 0x006040 us _Z27RegisterMemoryStickCallbackv
   WHAT IT DOES: Registers a callback with the memory stick driver so the game hears when a
   stick is inserted or removed. */
void RegisterMemoryStickCallback(void)
{
    SceUID cb = sceKernelCreateCallback("MS", MemoryStickCallback, 0);
    sceIoDevctl("mscmhc0:", 0x02015804, &cb, 4, 0, 0);
}

/* @implements 0x006094 us _Z20GetMemoryStickFreeKBv
   WHAT IT DOES: Returns the free space on the memory stick in kilobytes, or -1 when the stick
   cannot be asked. */
int GetMemoryStickFreeKB(void)
{
    MsSize info;
    MsSize *p = &info;
    int cluster;
    int ret;

    ret = sceIoDevctl("ms0:", 0x02425818, &p, 4, 0, 0);
    if (ret != 0)
        return -1;
    cluster = info.sectorSize * info.sectorCount;
    if (cluster < 1024) {
        ret = info.freeClusters * cluster / 1024;
    } else {
        cluster /= 1024;
        ret = info.freeClusters * cluster;
    }
    return ret;
}

/* @implements 0x00612c us _ZN9CSaveData11InitRequestEv
   WHAT IT DOES: Clears the save data request and fills in the dialog's common settings: the
   console's language (one language the dialog lacks falls back to English), the confirm
   button and the four utility thread priorities. */
void CSaveData::InitRequest()
{
    int language;

    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    language = GetLanguage();
    if (language == 6)
        language = 1;
    param.language = language;
    param.buttonSwap = 1;
    param.graphicsThread = 17;
    param.accessThread = 19;
    param.fontThread = 18;
    param.soundThread = 16;
}

/* @implements 0x0061a0 us _ZN9CSaveData13SetDataBufferEPvii
   WHAT IT DOES: Sets the buffer the saved game is written from or read into. */
void CSaveData::SetDataBuffer(void *buf, int bufSize, int size)
{
    param.dataBuf = buf;
    param.dataBufSize = bufSize;
    param.dataSize = size;
}

/* @implements 0x0061b0 us _ZN9CSaveData9SetTitlesEPKcS1_S1_
   WHAT IT DOES: Sets the three texts the system shows for the save (the game title, the save's
   title and its details) and marks it suitable for all ages. */
void CSaveData::SetTitles(const char *title, const char *savedataTitle, const char *detail)
{
    SavedataSFOParam *sfo = &param.sfoParam;

    memcpy(sfo->title, title, strlen(title) + 1);
    memcpy(sfo->savedataTitle, savedataTitle, strlen(savedataTitle) + 1);
    memcpy(sfo->detail, detail, strlen(detail) + 1);
    sfo->parentalLevel = 1;
}

/* @implements 0x006260 us _ZN9CSaveData8SetIcon0EPvi
   WHAT IT DOES: Sets the icon image shown for the save. */
void CSaveData::SetIcon0(void *buf, int size)
{
    param.icon0FileData.buf = buf;
    param.icon0FileData.bufSize = size;
    param.icon0FileData.size = size;
    param.icon0FileData.unknown = 0;
}

/* @implements 0x006274 us _ZN9CSaveData8SetIcon1EPvi
   WHAT IT DOES: Sets the animated icon shown for the save. */
void CSaveData::SetIcon1(void *buf, int size)
{
    param.icon1FileData.buf = buf;
    param.icon1FileData.bufSize = size;
    param.icon1FileData.size = size;
    param.icon1FileData.unknown = 0;
}

/* @implements 0x006288 us _ZN9CSaveData7SetPic1EPvi
   WHAT IT DOES: Sets the background picture shown behind the save. */
void CSaveData::SetPic1(void *buf, int size)
{
    param.pic1FileData.buf = buf;
    param.pic1FileData.bufSize = size;
    param.pic1FileData.size = size;
    param.pic1FileData.unknown = 0;
}

/* @implements 0x00629c us _ZN9CSaveData9ClearSnd0Ev
   WHAT IT DOES: Gives the save no background sound. */
void CSaveData::ClearSnd0()
{
    param.snd0FileData.buf = 0;
    param.snd0FileData.bufSize = 0;
    param.snd0FileData.size = 0;
}

/* @implements 0x0062ac us _ZN9CSaveData11SetGameNameEv
   WHAT IT DOES: Copies the game's product code into the request as the save's game name. */
void CSaveData::SetGameName()
{
    int n = strlen(GetProductCode());
    memcpy(param.gameName, GetProductCode(), n);
    param.gameName[n] = 0;
}

/* @implements 0x006300 us _ZN9CSaveData11SetSaveNameEi
   WHAT IT DOES: Names the save slot by its number, as three digits. */
void CSaveData::SetSaveName(int n)
{
    sprintf(param.saveName, "%03d", n);
}

/* @implements 0x006328 us _ZN9CSaveData11SetFileNameEv
   WHAT IT DOES: Names the file inside the save folder. */
void CSaveData::SetFileName()
{
    sprintf(param.fileName, "DATA.BIN");
}

/* @implements 0x00634c us _ZN9CSaveData7SetSlotEi
   WHAT IT DOES: Fills in the game name, the slot and the file name for one slot, and puts the
   dialog's cursor on its default entry. */
void CSaveData::SetSlot(int n)
{
    SetGameName();
    SetSaveName(n);
    SetFileName();
    param.focus = 0;
}

/* @implements 0x006394 us _ZN9CSaveData15PrepareAutoLoadEi
   WHAT IT DOES: Prepares an automatic load of one slot. */
void CSaveData::PrepareAutoLoad(int n)
{
    param.mode = 0;
    SetSlot(n);
}

/* @implements 0x0063b4 us _ZN9CSaveData15PrepareAutoSaveEi
   WHAT IT DOES: Prepares an automatic save to one slot. */
void CSaveData::PrepareAutoSave(int n)
{
    param.mode = 1;
    SetSlot(n);
}

/* @implements 0x0063d8 us _ZN9CSaveData11PrepareLoadEi
   WHAT IT DOES: Prepares a load of one slot through the dialog. */
void CSaveData::PrepareLoad(int n)
{
    param.mode = 2;
    SetSlot(n);
}

/* @implements 0x0063fc us _ZN9CSaveData11PrepareSaveEi
   WHAT IT DOES: Prepares a save to one slot through the dialog. */
void CSaveData::PrepareSave(int n)
{
    param.mode = 3;
    SetSlot(n);
}

/* @implements 0x006420 us _ZN9CSaveData15PrepareLoadListEii
   WHAT IT DOES: Prepares a load dialog that lists count slots numbered from first, so the
   player picks which save to load. */
void CSaveData::PrepareLoadList(int first, int count)
{
    int i;

    param.mode = 4;
    SetGameName();
    for (i = 0; i < count; i++)
        sprintf(names[i], "%03d", first + i);
    if (i < 1024)
        names[i][0] = 0;
    param.saveNameList = names[0];
    SetFileName();
}

/* @implements 0x0064dc us _ZN9CSaveData15PrepareSaveListEii
   WHAT IT DOES: Prepares a save dialog that lists count slots numbered from first, so the
   player picks where to save, with the cursor on the first entry. */
void CSaveData::PrepareSaveList(int first, int count)
{
    int i;

    param.mode = 5;
    SetGameName();
    for (i = 0; i < count; i++)
        sprintf(names[i], "%03d", first + i);
    if (i < 1024)
        names[i][0] = 0;
    param.saveNameList = names[0];
    SetFileName();
    param.focus = 0;
}

/* @implements 0x00659c us _ZN9CSaveData17PrepareDeleteListEii
   WHAT IT DOES: Prepares a delete dialog that lists count slots numbered from first. */
void CSaveData::PrepareDeleteList(int first, int count)
{
    int i;

    param.mode = 6;
    SetGameName();
    for (i = 0; i < count; i++)
        sprintf(names[i], "%03d", first + i);
    if (i < 1024)
        names[i][0] = 0;
    param.saveNameList = names[0];
    SetFileName();
}

/* @implements 0x006658 us _ZN9CSaveData16PrepareSizeQueryEv
   WHAT IT DOES: Switches the request to the size query mode. */
void CSaveData::PrepareSizeQuery()
{
    param.mode = 7;
}

/* @implements 0x006664 us _ZN9CSaveData11StartDialogEv
   WHAT IT DOES: Opens the system save data dialog with the prepared request. */
int CSaveData::StartDialog()
{
    return sceUtilitySavedataInitStart(&param);
}

/* @implements 0x006680 us _ZN9CSaveData12UpdateDialogEv
   WHAT IT DOES: Advances the save data dialog by one frame (not while the game is held). When
   the dialog has closed it keeps the outcome and returns 1; while it is on screen it draws it;
   when the player has finished it starts closing it. */
int CSaveData::UpdateDialog()
{
    int r;

    if (g_mainLoopJob->held)
        return 0;
    WaitGraphics();
    r = 0;
    switch (sceUtilitySavedataGetStatus()) {
    case 1:
        break;
    case 2:
        r = sceUtilitySavedataUpdate(1);
        break;
    case 0:
        result = param.result;
        r = 1;
        break;
    case 3:
        r = sceUtilitySavedataShutdownStart();
        break;
    case 4:
        break;
    }
    return r;
}

/* @implements 0x006728 us f_006728
   WHAT IT DOES: Does nothing. */
void f_006728(void)
{
}

CSaveData g_saveData;

/* @implements 0x006730 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, prepares the save data request's common settings. */

/* @implements 0x006774 us _GLOBAL__I__Z27RegisterMemoryStickCallbackv
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x006794 us _GLOBAL__D__Z27RegisterMemoryStickCallbackv
   WHAT IT DOES: The shutdown entry for this file's static data. */
