/* The menu music object file (retail 0x097344 to 0x0980b0): one global CMenuBgm that plays
   the menu music as 24 tones on 24 voices. The "MenuBgm" database gives, for each of the 27
   menu mode and part combinations, which tones sound, their fade time and their volume.
   Start keys the tones of a mode on; Change fades tones in and out to move to another mode
   (or restarts when nothing is playing); a start that has to wait for the previous tones
   to finish is reserved and played later. The static data's startup and shutdown entries
   close the object file. */

#include <string.h>

void SoundDebugPrint(const char *fmt, ...);

/* One sound voice (36 bytes); its methods are in the voice object file at 0x0fa28c. The
   key-off call (0x0fa640) is declared with three arguments: retail's callers leave a3 as
   it was. */
struct CVoice {
    CVoice();
    ~CVoice() {}
    int KeyOnIDVol(unsigned short id, unsigned short tone, int d, float vol) __asm__("_ZN6CVoice10KeyOnIDVolEttf");
    int KeyOff();
    int Fade(int time, float vol) __asm__("_ZN6CVoice4FadeEi");
    int FadeKeyOff(int time);
    int FadeKeyOnID(unsigned short id, unsigned short tone, float vol) __asm__("_ZN6CVoice11FadeKeyOnIDEttif");
    int IsFinished();
    int handle[9];
};

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int i, int *names, unsigned int count);

    void *vptr;
    unsigned int cols;
    unsigned int rows;
    int type;
    int offset;
    int colName;
    int rowName;
};
}

extern DB::CDataBase g_menuBgmDataBase;
extern unsigned char g_cellValue[];
extern const int s_cellSize[];

class CMenuBgm {
public:
    CMenuBgm();
    void Load();
    void Unload();
    void StepReserved();
    int Start(int mode, int part);
    int Change(int mode, int part);
    int Stop();
    int MenuModeToTableMode(int mode);
    int MenuPartToTablePart(int part);
    void LoadMenuToneTable();
    void ClearMenuToneTable();
    void ResetMenuPlayState();
    int MenuRowHasNoTone(unsigned int idx);
    int MenuAllVoicesFinished();

    int lastMode;
    int mode;
    int lastPart;
    int part;
    int reserved;           /* the table row of a start that waits for the voices, -1 for none */
    unsigned char playing;
    CVoice voice[24];
    int on[24];
    int tone[27][24];
    int fade[27][24];
    float vol[27][24];
};

static CMenuBgm g_menuBgm;

/* @implements 0x097344 us _ZN8CMenuBgmC2Ev
   WHAT IT DOES: Constructs the 24 voices, resets the play state and clears the tone table
   (base object constructor). */
/* @implements 0x097408 us _ZN8CMenuBgmC1Ev
   WHAT IT DOES: Same as the base object constructor (complete object constructor). */
CMenuBgm::CMenuBgm()
{
    ResetMenuPlayState();
    ClearMenuToneTable();
}

/* @implements 0x0974cc us _ZN8CMenuBgm4LoadEv
   WHAT IT DOES: Resets the play state and loads the tone table from the database. */
void CMenuBgm::Load()
{
    ResetMenuPlayState();
    LoadMenuToneTable();
}

/* @implements 0x0974f8 us _ZN8CMenuBgm6UnloadEv
   WHAT IT DOES: Resets the play state and clears the tone table. */
void CMenuBgm::Unload()
{
    ResetMenuPlayState();
    ClearMenuToneTable();
}

/* @implements 0x097524 us _ZN8CMenuBgm12StepReservedEv
   WHAT IT DOES: Plays a reserved start once every voice has finished: keys on the reserved
   mode's tones at their volumes, keys the others off, and marks the music playing. */
void CMenuBgm::StepReserved()
{
    int i;
    if (reserved < 0)
        return;
    if (MenuAllVoicesFinished() != 1)
        return;
    SoundDebugPrint("CMenuBgm: ReservePlay Mode[%d] Part[%d]  ", mode, part);
    for (i = 0; i < 24; i++) {
        if (tone[reserved][i]) {
            voice[i].KeyOnIDVol(609, i, 0, vol[reserved][i]);
            on[i] = 1;
            SoundDebugPrint("Tone[%d] Vol[%f]  ", i, vol[reserved][i]);
        } else {
            voice[i].FadeKeyOnID(609, i, 0.0f);
            on[i] = 0;
        }
    }
    SoundDebugPrint(" \n");
    playing = 1;
    reserved = -1;
}

/* @implements 0x097680 us _ZN8CMenuBgm5StartEii
   WHAT IT DOES: Starts the music of a menu mode and part: keys the mode's tones on (or
   reserves the start while the voices still sound); returns -1 for an invalid mode or
   part, else 0. */
int CMenuBgm::Start(int menuMode, int menuPart)
{
    int i;
    int m = MenuModeToTableMode(menuMode);
    int p = 0;
    if (menuPart >= 0)
        p = MenuPartToTablePart(menuPart);
    if (m < 0)
        return -1;
    if (p < 0)
        return -1;
    if (playing == 1)
        SoundDebugPrint("CMenuBgm: Start: Error! Multiple Start Function! Mode[%d] Part[%d]\n", m, p);
    lastMode = -1;
    mode = m;
    lastPart = -1;
    part = p;
    reserved = -1;
    int idx = m * 3 + p;
    SoundDebugPrint("CMenuBgm: Start: Mode[%d] Part[%d]  ", m, p);
    if (MenuRowHasNoTone(idx) == 1) {
        for (i = 0; i < 24; i++)
            on[i] = 0;
        SoundDebugPrint("Not KeyOn\n");
        return 0;
    }
    if (!MenuAllVoicesFinished()) {
        reserved = idx;
        SoundDebugPrint("Tone has not Finished\n");
        return 0;
    }
    for (i = 0; i < 24; i++) {
        if (tone[idx][i]) {
            voice[i].KeyOnIDVol(609, i, 0, vol[idx][i]);
            on[i] = 1;
            SoundDebugPrint("Tone[%d] Vol[%f]  ", i, vol[idx][i]);
        } else {
            voice[i].FadeKeyOnID(609, i, 0.0f);
            on[i] = 0;
        }
    }
    SoundDebugPrint(" \n");
    playing = 1;
    return 0;
}

/* @implements 0x097878 us _ZN8CMenuBgm6ChangeEii
   WHAT IT DOES: Changes the music to another menu mode and part. While playing, fades the
   new mode's tones in and the others out (or fades everything out when the new mode has no
   tones); when stopped, restarts like Start. Returns -1 for an invalid mode or part. */
int CMenuBgm::Change(int menuMode, int menuPart)
{
    int i;
    int m = MenuModeToTableMode(menuMode);
    int p = 0;
    if (menuPart >= 0)
        p = MenuPartToTablePart(menuPart);
    if (m < 0)
        return -1;
    if (p < 0)
        return -1;
    reserved = -1;
    lastMode = mode;
    mode = m;
    lastPart = part;
    part = p;
    int idx = m * 3 + p;
    SoundDebugPrint("CMenuBgm: Change: Mode[%d -> %d] Part[%d -> %d] ", lastMode, mode, lastPart, part);
    if (playing == 0) {
        if (MenuRowHasNoTone(idx) == 1) {
            for (i = 0; i < 24; i++)
                on[i] = 0;
            SoundDebugPrint("Not KeyOn\n");
            return 0;
        }
        if (!MenuAllVoicesFinished()) {
            reserved = idx;
            SoundDebugPrint("Tone has not Finished\n");
            return 0;
        }
        playing = 1;
        SoundDebugPrint(" Restart\n");
        for (i = 0; i < 24; i++) {
            if (tone[idx][i]) {
                voice[i].KeyOnIDVol(609, i, 0, vol[idx][i]);
                on[i] = 1;
                SoundDebugPrint("Tone[%d] Vol[%f]  ", i, vol[idx][i]);
            } else {
                voice[i].FadeKeyOnID(609, i, 0.0f);
                on[i] = 0;
            }
        }
        SoundDebugPrint("\n");
        return 0;
    }
    if (MenuRowHasNoTone(idx) == 1) {
        for (i = 0; i < 24; i++) {
            int t = fade[idx][i];
            voice[i].FadeKeyOff(t);
            on[i] = 0;
            SoundDebugPrint("FadeKeyOff: Tone[%d] FadeTime[%d]  ", i, t);
        }
        playing = 0;
        SoundDebugPrint("\n");
        return 0;
    }
    for (i = 0; i < 24; i++) {
        if (tone[idx][i]) {
            if (!on[i]) {
                int t = fade[idx][i];
                voice[i].Fade(t, vol[idx][i]);
                on[i] = 1;
                SoundDebugPrint("FadeIn: Tone[%d] FadeTime[%d] Vol[%f]  ", i, t, vol[idx][i]);
            }
        } else {
            if (on[i]) {
                int t = fade[idx][i];
                voice[i].Fade(t, 0.0f);
                on[i] = 0;
                SoundDebugPrint("FadeOut: Tone[%d] FadeTime[%d]  ", i, t);
            }
        }
    }
    SoundDebugPrint("\n");
    return 0;
}

/* @implements 0x097ba8 us _ZN8CMenuBgm4StopEv
   WHAT IT DOES: Stops the music: resets the play state and stops every voice. */
int CMenuBgm::Stop()
{
    int i;
    ResetMenuPlayState();
    for (i = 0; i < 24; i++) {
        voice[i].KeyOff();
        on[i] = 0;
    }
    SoundDebugPrint("CMenuBgm: Stop \n ");
    return 0;
}

/* @implements 0x097c14 us MenuModeToTableMode
   WHAT IT DOES: Converts a menu mode number (1 to 9) to a table mode (0 to 8); logs and
   returns -1 for any other number. */
int CMenuBgm::MenuModeToTableMode(int mode)
{
    int r;
    switch (mode) {
    case 1: r = 0; break;
    default:
        SoundDebugPrint("CMenuBgm: ConvertMode Failed! Invalid Mode[%d]\n", mode);
        r = -1;
        break;
    case 2: r = 1; break;
    case 3: r = 2; break;
    case 4: r = 3; break;
    case 5: r = 4; break;
    case 6: r = 5; break;
    case 7: r = 6; break;
    case 8: r = 7; break;
    case 9: r = 8; break;
    }
    return r;
}

/* @implements 0x097ca4 us MenuPartToTablePart
   WHAT IT DOES: Converts a part number (1 to 3) to a table part (0 to 2), else -1. */
int CMenuBgm::MenuPartToTablePart(int part)
{
    part--;
    if (part >= 3)
        part = -1;
    return part;
}

/* Lives while the tone table is read; its destructor has nothing to do. */
struct ToneTableGuard {
    ~ToneTableGuard() {}
};

/* @implements 0x097cbc us LoadMenuToneTable
   WHAT IT DOES: Loads the tone table from the menu music database: for each mode and part
   row, each tone's on flag, fade time and volume (three columns per tone).
   HOW: every cell is found by row number and column number and copied through g_cellValue; a
   local with an empty destructor lives through the whole load.
   WAITS: no
   entry: this; exit: tone, fade and vol filled */
void CMenuBgm::LoadMenuToneTable()
{
    ToneTableGuard guard;
    int m, p, i;
    DB::CDataBase *db = &g_menuBgmDataBase;
    for (m = 0; m < 9; m++) {
        for (p = 0; p < 3; p++) {
            for (i = 0; i < 24; i++) {
                char *f;
                tone[m * 3 + p][i] = (
                    f = db->Get(0, db->Lookup(0, m * 3 + p, (int *)db->rowName, db->rows), i * 3, 0),
                    memcpy(g_cellValue, f, s_cellSize[1]),
                    g_cellValue[0]);
                fade[m * 3 + p][i] = (
                    f = db->Get(0, db->Lookup(0, m * 3 + p, (int *)db->rowName, db->rows), i * 3 + 1, 0),
                    memcpy(g_cellValue, f, s_cellSize[2]),
                    *(short *)g_cellValue);
                vol[m * 3 + p][i] = (
                    f = db->Get(0, db->Lookup(0, m * 3 + p, (int *)db->rowName, db->rows), i * 3 + 2, 0),
                    memcpy(g_cellValue, f, s_cellSize[4]),
                    *(float *)g_cellValue);
            }
        }
    }
}

/* @implements 0x097e9c us ClearMenuToneTable
   WHAT IT DOES: Clears the tone table: no tone on, no fade time, full volume. */
void CMenuBgm::ClearMenuToneTable()
{
    int m, i;
    for (m = 0; m < 27; m++) {
        for (i = 0; i < 24; i++) {
            tone[m][i] = 0;
            fade[m][i] = 0;
            vol[m][i] = 1.0f;
        }
    }
}

/* @implements 0x097eec us ResetMenuPlayState
   WHAT IT DOES: Resets the play state: no reserved start, no mode or part, not playing, all
   tones off. */
void CMenuBgm::ResetMenuPlayState()
{
    int i;
    lastMode = -1;
    mode = -1;
    lastPart = -1;
    part = -1;
    playing = 0;
    reserved = -1;
    for (i = 0; i < 24; i++)
        on[i] = 0;
}

/* @implements 0x097f28 us MenuRowHasNoTone
   WHAT IT DOES: Returns 1 if a mode and part row has no tone on, else 0; logs and returns 0
   for an invalid row. */
int CMenuBgm::MenuRowHasNoTone(unsigned int idx)
{
    int i;
    if (idx >= 27) {
        SoundDebugPrint("CMenuBgm: IsAllToneOffForDB Failed! Invalid Mode[%d] \n", idx);
        return 0;
    }
    for (i = 0; i < 24; i++) {
        if (tone[idx][i])
            return 0;
    }
    return 1;
}

/* @implements 0x097f98 us MenuAllVoicesFinished
   WHAT IT DOES: Returns 1 if every voice has finished sounding, else 0. */
int CMenuBgm::MenuAllVoicesFinished()
{
    int i;
    for (i = 0; i < 24; i++) {
        if (!voice[i].IsFinished())
            return 0;
    }
    return 1;
}

/* @implements 0x097fec us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global menu music object at startup and destroys its voices
   at shutdown. */
/* @implements 0x098070 us _GLOBAL__I_
   WHAT IT DOES: Startup entry of the object file's static data. */
/* @implements 0x098090 us _GLOBAL__D_
   WHAT IT DOES: Shutdown entry of the object file's static data. */
