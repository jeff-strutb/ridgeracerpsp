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
extern "C" void f_0fa28c(void *voice);
struct CVoice {
    CVoice() { f_0fa28c(this); }
    ~CVoice() {}
    int f_0fa3c0(unsigned short id, unsigned short tone, int d, float vol);
    int f_0fa458();
    int f_0fa5a8(int time, float vol);
    int f_0fa5f4(int time);
    int f_0fa640(unsigned short id, unsigned short tone, float vol);
    int f_0fa6d4();
    int m[9];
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

extern DB::CDataBase D_24504c;
extern unsigned char g_cellValue[];
extern const int s_cellSize[];

class CMenuBgm {
public:
    CMenuBgm();
    void f_0974cc();
    void f_0974f8();
    void f_097524();
    int f_097680(int mode, int part);
    int f_097878(int mode, int part);
    int f_097ba8();
    int MenuModeToTableMode(int mode);
    int MenuPartToTablePart(int part);
    void LoadMenuToneTable();
    void ClearMenuToneTable();
    void ResetMenuPlayState();
    int MenuRowHasNoTone(unsigned int idx);
    int MenuAllVoicesFinished();

    int m0;
    int m4;
    int m8;
    int m12;
    int m16;
    unsigned char m20;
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

/* @implements 0x0974cc us f_0974cc
   WHAT IT DOES: Resets the play state and loads the tone table from the database. */
void CMenuBgm::f_0974cc()
{
    ResetMenuPlayState();
    LoadMenuToneTable();
}

/* @implements 0x0974f8 us f_0974f8
   WHAT IT DOES: Resets the play state and clears the tone table. */
void CMenuBgm::f_0974f8()
{
    ResetMenuPlayState();
    ClearMenuToneTable();
}

/* @implements 0x097524 us f_097524
   WHAT IT DOES: Plays a reserved start once every voice has finished: keys on the reserved
   mode's tones at their volumes, keys the others off, and marks the music playing. */
void CMenuBgm::f_097524()
{
    int i;
    if (m16 < 0)
        return;
    if (MenuAllVoicesFinished() != 1)
        return;
    SoundDebugPrint("CMenuBgm: ReservePlay Mode[%d] Part[%d]  ", m4, m12);
    for (i = 0; i < 24; i++) {
        if (tone[m16][i]) {
            voice[i].f_0fa3c0(609, i, 0, vol[m16][i]);
            on[i] = 1;
            SoundDebugPrint("Tone[%d] Vol[%f]  ", i, vol[m16][i]);
        } else {
            voice[i].f_0fa640(609, i, 0.0f);
            on[i] = 0;
        }
    }
    SoundDebugPrint(" \n");
    m20 = 1;
    m16 = -1;
}

/* @implements 0x097680 us f_097680
   WHAT IT DOES: Starts the music of a menu mode and part: keys the mode's tones on (or
   reserves the start while the voices still sound); returns -1 for an invalid mode or
   part, else 0. */
int CMenuBgm::f_097680(int mode, int part)
{
    int i;
    int m = MenuModeToTableMode(mode);
    int p = 0;
    if (part >= 0)
        p = MenuPartToTablePart(part);
    if (m < 0)
        return -1;
    if (p < 0)
        return -1;
    if (m20 == 1)
        SoundDebugPrint("CMenuBgm: Start: Error! Multiple Start Function! Mode[%d] Part[%d]\n", m, p);
    m0 = -1;
    m4 = m;
    m8 = -1;
    m12 = p;
    m16 = -1;
    int idx = m * 3 + p;
    SoundDebugPrint("CMenuBgm: Start: Mode[%d] Part[%d]  ", m, p);
    if (MenuRowHasNoTone(idx) == 1) {
        for (i = 0; i < 24; i++)
            on[i] = 0;
        SoundDebugPrint("Not KeyOn\n");
        return 0;
    }
    if (!MenuAllVoicesFinished()) {
        m16 = idx;
        SoundDebugPrint("Tone has not Finished\n");
        return 0;
    }
    for (i = 0; i < 24; i++) {
        if (tone[idx][i]) {
            voice[i].f_0fa3c0(609, i, 0, vol[idx][i]);
            on[i] = 1;
            SoundDebugPrint("Tone[%d] Vol[%f]  ", i, vol[idx][i]);
        } else {
            voice[i].f_0fa640(609, i, 0.0f);
            on[i] = 0;
        }
    }
    SoundDebugPrint(" \n");
    m20 = 1;
    return 0;
}

/* @implements 0x097878 us f_097878
   WHAT IT DOES: Changes the music to another menu mode and part. While playing, fades the
   new mode's tones in and the others out (or fades everything out when the new mode has no
   tones); when stopped, restarts like Start. Returns -1 for an invalid mode or part. */
int CMenuBgm::f_097878(int mode, int part)
{
    int i;
    int m = MenuModeToTableMode(mode);
    int p = 0;
    if (part >= 0)
        p = MenuPartToTablePart(part);
    if (m < 0)
        return -1;
    if (p < 0)
        return -1;
    m16 = -1;
    m0 = m4;
    m4 = m;
    m8 = m12;
    m12 = p;
    int idx = m * 3 + p;
    SoundDebugPrint("CMenuBgm: Change: Mode[%d -> %d] Part[%d -> %d] ", m0, m4, m8, m12);
    if (m20 == 0) {
        if (MenuRowHasNoTone(idx) == 1) {
            for (i = 0; i < 24; i++)
                on[i] = 0;
            SoundDebugPrint("Not KeyOn\n");
            return 0;
        }
        if (!MenuAllVoicesFinished()) {
            m16 = idx;
            SoundDebugPrint("Tone has not Finished\n");
            return 0;
        }
        m20 = 1;
        SoundDebugPrint(" Restart\n");
        for (i = 0; i < 24; i++) {
            if (tone[idx][i]) {
                voice[i].f_0fa3c0(609, i, 0, vol[idx][i]);
                on[i] = 1;
                SoundDebugPrint("Tone[%d] Vol[%f]  ", i, vol[idx][i]);
            } else {
                voice[i].f_0fa640(609, i, 0.0f);
                on[i] = 0;
            }
        }
        SoundDebugPrint("\n");
        return 0;
    }
    if (MenuRowHasNoTone(idx) == 1) {
        for (i = 0; i < 24; i++) {
            int t = fade[idx][i];
            voice[i].f_0fa5f4(t);
            on[i] = 0;
            SoundDebugPrint("FadeKeyOff: Tone[%d] FadeTime[%d]  ", i, t);
        }
        m20 = 0;
        SoundDebugPrint("\n");
        return 0;
    }
    for (i = 0; i < 24; i++) {
        if (tone[idx][i]) {
            if (!on[i]) {
                int t = fade[idx][i];
                voice[i].f_0fa5a8(t, vol[idx][i]);
                on[i] = 1;
                SoundDebugPrint("FadeIn: Tone[%d] FadeTime[%d] Vol[%f]  ", i, t, vol[idx][i]);
            }
        } else {
            if (on[i]) {
                int t = fade[idx][i];
                voice[i].f_0fa5a8(t, 0.0f);
                on[i] = 0;
                SoundDebugPrint("FadeOut: Tone[%d] FadeTime[%d]  ", i, t);
            }
        }
    }
    SoundDebugPrint("\n");
    return 0;
}

/* @implements 0x097ba8 us f_097ba8
   WHAT IT DOES: Stops the music: resets the play state and stops every voice. */
int CMenuBgm::f_097ba8()
{
    int i;
    ResetMenuPlayState();
    for (i = 0; i < 24; i++) {
        voice[i].f_0fa458();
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

/* @draft 0x097cbc us LoadMenuToneTable
   WHAT IT DOES: Loads the tone table from the menu music database: for each mode and part
   row, each tone's on flag, fade time and volume (three columns per tone).
   Remaining difference: retail rebuilds the addresses of g_cellValue and s_cellSize before each
   copy (only g_cellValue's high half is kept in s6) and keeps the tone counter in a stack slot
   (not reversed into a down-counter); here loop.c hoists both addresses into saved registers,
   reverses the counter and spills the mode and part instead. Five loop spellings (column
   as i * 3, a separate column counter, row local, database pointer inside the loop) give
   the same code. */
void CMenuBgm::LoadMenuToneTable()
{
    int m, p, i;
    DB::CDataBase *db = &D_24504c;
    for (m = 0; m < 9; m++) {
        for (p = 0; p < 3; p++) {
            for (i = 0; i < 24; i++) {
                char *f;
                f = db->Get(0, db->Lookup(0, m * 3 + p, (int *)db->rowName, db->rows), i * 3, 0);
                memcpy(g_cellValue, f, s_cellSize[1]);
                tone[m * 3 + p][i] = g_cellValue[0];
                f = db->Get(0, db->Lookup(0, m * 3 + p, (int *)db->rowName, db->rows), i * 3 + 1, 0);
                memcpy(g_cellValue, f, s_cellSize[2]);
                fade[m * 3 + p][i] = *(short *)g_cellValue;
                f = db->Get(0, db->Lookup(0, m * 3 + p, (int *)db->rowName, db->rows), i * 3 + 2, 0);
                memcpy(g_cellValue, f, s_cellSize[4]);
                vol[m * 3 + p][i] = *(float *)g_cellValue;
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
    m0 = -1;
    m4 = -1;
    m8 = -1;
    m12 = -1;
    m20 = 0;
    m16 = -1;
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
        if (!voice[i].f_0fa6d4())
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
