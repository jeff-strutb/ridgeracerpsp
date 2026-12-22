/* The music of the menus: 24 tones of one bank, started together on 24 voices. A table tells which of
   them are heard in each menu, how loud, and how fast they come and go: moving between menus fades
   single parts of the music in and out while it plays on. */
#include "sound/MenuBgm.h"

CMenuBgm g_menuBgm;

/* @from 0x097344 0x097408
   Constructs the 24 voices, resets the play state and clears the tone table. */
void CMenuBgm_Init(CMenuBgm *self)
{
    int i;

    for (i = 0; i < 24; i++)
        CVoice_Init(&self->voice[i]);
    CMenuBgm_ResetMenuPlayState(self);
    CMenuBgm_ClearMenuToneTable(self);
}

/* @from 0x0974cc
   Resets the play state and loads the tone table from the database. */
void CMenuBgm_Load(CMenuBgm *self)
{
    CMenuBgm_ResetMenuPlayState(self);
    CMenuBgm_LoadMenuToneTable(self);
}

/* @from 0x0974f8
   Resets the play state and clears the tone table. */
void CMenuBgm_Unload(CMenuBgm *self)
{
    CMenuBgm_ResetMenuPlayState(self);
    CMenuBgm_ClearMenuToneTable(self);
}

/* @from 0x097524
   Plays a reserved start once every voice has finished: keys on the reserved
   mode's tones at their volumes, keys the others off, and marks the music playing. */
void CMenuBgm_StepReserved(CMenuBgm *self)
{
    int i;
    if (self->reserved < 0)
        return;
    if (CMenuBgm_MenuAllVoicesFinished(self) != 1)
        return;
    for (i = 0; i < 24; i++) {
        if (self->tone[self->reserved][i]) {
            CVoice_KeyOnIDVol(&self->voice[i], 609, i, self->vol[self->reserved][i]);
            self->on[i] = 1;
        } else {
            CVoice_FadeKeyOnID(&self->voice[i], 609, i, 0, 0.0f);
            self->on[i] = 0;
        }
    }
    self->playing = 1;
    self->reserved = -1;
}

/* @from 0x097680
   Starts the music of a menu mode and part: keys the mode's tones on (or
   reserves the start while the voices still sound); returns -1 for an invalid mode or
   part, else 0. */
int CMenuBgm_Start(CMenuBgm *self, int menuMode, int menuPart)
{
    int i;
    int m = CMenuBgm_MenuModeToTableMode(self, menuMode);
    int p = 0;
    if (menuPart >= 0)
        p = CMenuBgm_MenuPartToTablePart(self, menuPart);
    if (m < 0)
        return -1;
    if (p < 0)
        return -1;
    self->lastMode = -1;
    self->mode = m;
    self->lastPart = -1;
    self->part = p;
    self->reserved = -1;
    int idx = m * 3 + p;
    if (CMenuBgm_MenuRowHasNoTone(self, idx) == 1) {
        for (i = 0; i < 24; i++)
            self->on[i] = 0;
        return 0;
    }
    if (!CMenuBgm_MenuAllVoicesFinished(self)) {
        self->reserved = idx;
        return 0;
    }
    for (i = 0; i < 24; i++) {
        if (self->tone[idx][i]) {
            CVoice_KeyOnIDVol(&self->voice[i], 609, i, self->vol[idx][i]);
            self->on[i] = 1;
        } else {
            CVoice_FadeKeyOnID(&self->voice[i], 609, i, 0, 0.0f);
            self->on[i] = 0;
        }
    }
    self->playing = 1;
    return 0;
}

/* @from 0x097878
   Changes the music to another menu mode and part. While playing, fades the
   new mode's tones in and the others out (or fades everything out when the new mode has no
   tones); when stopped, restarts like Start. Returns -1 for an invalid mode or part. */
int CMenuBgm_Change(CMenuBgm *self, int menuMode, int menuPart)
{
    int i;
    int m = CMenuBgm_MenuModeToTableMode(self, menuMode);
    int p = 0;
    if (menuPart >= 0)
        p = CMenuBgm_MenuPartToTablePart(self, menuPart);
    if (m < 0)
        return -1;
    if (p < 0)
        return -1;
    self->reserved = -1;
    self->lastMode = self->mode;
    self->mode = m;
    self->lastPart = self->part;
    self->part = p;
    int idx = m * 3 + p;
    if (self->playing == 0) {
        if (CMenuBgm_MenuRowHasNoTone(self, idx) == 1) {
            for (i = 0; i < 24; i++)
                self->on[i] = 0;
            return 0;
        }
        if (!CMenuBgm_MenuAllVoicesFinished(self)) {
            self->reserved = idx;
            return 0;
        }
        self->playing = 1;
        for (i = 0; i < 24; i++) {
            if (self->tone[idx][i]) {
                CVoice_KeyOnIDVol(&self->voice[i], 609, i, self->vol[idx][i]);
                self->on[i] = 1;
            } else {
                CVoice_FadeKeyOnID(&self->voice[i], 609, i, 0, 0.0f);
                self->on[i] = 0;
            }
        }
        return 0;
    }
    if (CMenuBgm_MenuRowHasNoTone(self, idx) == 1) {
        for (i = 0; i < 24; i++) {
            int t = self->fade[idx][i];
            CVoice_FadeKeyOff(&self->voice[i], t);
            self->on[i] = 0;
        }
        self->playing = 0;
        return 0;
    }
    for (i = 0; i < 24; i++) {
        if (self->tone[idx][i]) {
            if (!self->on[i]) {
                int t = self->fade[idx][i];
                CVoice_Fade(&self->voice[i], t, self->vol[idx][i]);
                self->on[i] = 1;
            }
        } else {
            if (self->on[i]) {
                int t = self->fade[idx][i];
                CVoice_Fade(&self->voice[i], t, 0.0f);
                self->on[i] = 0;
            }
        }
    }
    return 0;
}

/* @from 0x097ba8
   Stops the music: resets the play state and stops every voice. */
int CMenuBgm_Stop(CMenuBgm *self)
{
    int i;
    CMenuBgm_ResetMenuPlayState(self);
    for (i = 0; i < 24; i++) {
        CVoice_KeyOff(&self->voice[i]);
        self->on[i] = 0;
    }
    return 0;
}

/* @from 0x097c14
   Converts a menu mode number (1 to 9) to a table mode (0 to 8); returns -1 for any other number. */
int CMenuBgm_MenuModeToTableMode(CMenuBgm *self, int mode)
{
    int r;
    switch (mode) {
    case 1: r = 0; break;
    default:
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

/* @from 0x097ca4
   Converts a part number (1 to 3) to a table part (0 to 2), else -1. */
int CMenuBgm_MenuPartToTablePart(CMenuBgm *self, int part)
{
    part--;
    if (part >= 3)
        part = -1;
    return part;
}

/* @from 0x097cbc
   Loads the tone table from the menu music database: for each mode and part
   row, each tone's on flag, fade time and volume (three columns per tone). */
void CMenuBgm_LoadMenuToneTable(CMenuBgm *self)
{
    int m, p, i;
    CDataBase *db = &g_menuBgmDataBase;
    for (m = 0; m < 9; m++) {
        for (p = 0; p < 3; p++) {
            int n = m * 3 + p;
            const char *row = CDataBase_Lookup(db, NULL, n, db->rowName, db->rows);

            for (i = 0; i < 24; i++) {
                self->tone[n][i] = *(uint8_t *)CDataBase_Get(db, NULL, row, i * 3, 0);
                self->fade[n][i] = DbShort(CDataBase_Get(db, NULL, row, i * 3 + 1, 0));
                self->vol[n][i] = DbFloat(CDataBase_Get(db, NULL, row, i * 3 + 2, 0));
            }
        }
    }
}

/* @from 0x097e9c
   Clears the tone table: no tone on, no fade time, full volume. */
void CMenuBgm_ClearMenuToneTable(CMenuBgm *self)
{
    int m, i;
    for (m = 0; m < 27; m++) {
        for (i = 0; i < 24; i++) {
            self->tone[m][i] = 0;
            self->fade[m][i] = 0;
            self->vol[m][i] = 1.0f;
        }
    }
}

/* @from 0x097eec
   Resets the play state: no reserved start, no mode or part, not playing, all
   tones off. */
void CMenuBgm_ResetMenuPlayState(CMenuBgm *self)
{
    int i;
    self->lastMode = -1;
    self->mode = -1;
    self->lastPart = -1;
    self->part = -1;
    self->playing = 0;
    self->reserved = -1;
    for (i = 0; i < 24; i++)
        self->on[i] = 0;
}

/* @from 0x097f28
   Returns 1 if a mode and part row has no tone on, else 0; returns 0
   for an invalid row. */
int CMenuBgm_MenuRowHasNoTone(CMenuBgm *self, uint32_t idx)
{
    int i;
    if (idx >= 27)
        return 0;
    for (i = 0; i < 24; i++) {
        if (self->tone[idx][i])
            return 0;
    }
    return 1;
}

/* @from 0x097f98
   Returns 1 if every voice has finished sounding, else 0. */
int CMenuBgm_MenuAllVoicesFinished(CMenuBgm *self)
{
    int i;
    for (i = 0; i < 24; i++) {
        if (!CVoice_IsFinished(&self->voice[i]))
            return 0;
    }
    return 1;
}

