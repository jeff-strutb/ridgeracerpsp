/* The DJ as the race sees him: he is made with his scripts and what he knows of the courses, set up for
   a course, given his two banks, and asked to talk about conditions. */
#include <stdlib.h>

#include "rr/rr_os.h"
#include "sound/RadioInterface.h"
#include "sound/SoundMath.h"

CRadioInterface g_radioInterface;

/* @from 0x093fb8 0x093fcc
   Makes an interface with nothing created. */
void CRadioInterface_Init(CRadioInterface *self)
{
    self->drive = 0;
    self->banks = 0;
    self->conditionPending = 0;
    self->stoppedBeforeStart = 0;
}

/* Forgets everything. */
void CRadioInterface_Clear(CRadioInterface *self)
{
    self->drive = NULL;
    self->banks = NULL;
    self->conditionPending = 0;
    self->stoppedBeforeStart = 0;
}

/* @from 0x093fe0
   Makes the DJ, his knowledge of the courses and his banks, gives the first two
   their data, and seeds the DJ's random choices from the system clock. */
void CRadioInterface_Create(CRadioInterface *self, const void *streamData, const void *driveData)
{
    g_radioPlayer = malloc(sizeof *g_radioPlayer);
    CRadioPlayer_Init(g_radioPlayer);
    self->drive = malloc(sizeof *self->drive);
    RadioDrive_Init(self->drive);
    self->banks = malloc(sizeof *self->banks);
    CRadioTable_Init(self->banks);
    CRadioPlayer_Initialize(g_radioPlayer, streamData);
    RadioDrive_Attach(self->drive, driveData);
    CRadioTable_Clear(self->banks);
    self->conditionPending = 0;
    self->stoppedBeforeStart = 0;
    SeedSoundRandom(os_time_low());
}

/* @from 0x0940e8
   The per frame step: the DJ's own. */
void CRadioInterface_Update(CRadioInterface *self)
{
    CRadioPlayer_Update(g_radioPlayer);
    RadioDrive_Update(self->drive);
}

/* @from 0x09411c
   Deletes the three and clears the interface. */
void CRadioInterface_Delete(CRadioInterface *self)
{
    if (self->drive) {
        RadioDrive_Fini(self->drive);
        free(self->drive);
    }
    if (g_radioPlayer) {
        CRadioPlayer_Fini(g_radioPlayer);
        free(g_radioPlayer);
    }
    free(self->banks);
    g_radioPlayer = NULL;
    CRadioInterface_Clear(self);
}

/* @from 0x0941c8
   Sets up the player and the drive data for a course. */
void CRadioInterface_SetupCourse(CRadioInterface *self, const char *course)
{
    CRadioPlayer_ResetPlayback(g_radioPlayer);
    RadioDrive_SelectCourse(self->drive, course);
    self->conditionPending = 0;
    self->stoppedBeforeStart = 0;
}

/* @from 0x094214
   Resets the player and the drive data. */
void CRadioInterface_Reset(CRadioInterface *self)
{
    CRadioPlayer_Reset(g_radioPlayer);
    RadioDrive_ClearSelection(self->drive);
    self->conditionPending = 0;
    self->stoppedBeforeStart = 0;
}

/* @from 0x094254
   Whether a condition (50 to 62, 78) is pending and the DJ has fallen silent:
   the DJ has finished saying it. */
int CRadioInterface_HasFinishedPendingCondition(CRadioInterface *self)
{
    int r = 0;
    if (self->conditionPending)
        r = CRadioPlayer_IsSilent(g_radioPlayer) == 1;
    return r;
}

/* @from 0x094290
   Stops the DJ talking (stops the select channel). */
void CRadioInterface_StopSpeech(CRadioInterface *self)
{
    CRadioPlayer_StopSelect(g_radioPlayer);
}

/* @from 0x0942b4
   Stops the DJ before the race starts and remembers that. */
void CRadioInterface_StopBeforeStart(CRadioInterface *self)
{
    self->stoppedBeforeStart = 1;
    CRadioInterface_StopSpeech(self);
}

/* @from 0x0942f0
   Pauses the DJ. */
void CRadioInterface_Pause(CRadioInterface *self)
{
    CRadioPlayer_Pause(g_radioPlayer);
}

/* @from 0x094310
   Resumes the DJ. */
void CRadioInterface_Resume(CRadioInterface *self)
{
    CRadioPlayer_Resume(g_radioPlayer);
}

/* @from 0x094330
   Whether the DJ is paused. */
int CRadioInterface_IsPaused(CRadioInterface *self)
{
    return g_radioPlayer->stopped != 0;
}

/* @from 0x094344
   Asks for the two voice banks of the race to be loaded. */
int CRadioInterface_RequestBanks(CRadioInterface *self)
{
    return CRadioTable_RequestBanks(self->banks);
}

/* @from 0x094360
   Frees the voice banks from the sound memory. */
int CRadioInterface_ReleaseBanks(CRadioInterface *self)
{
    return CRadioTable_ReleaseBanks(self->banks);
}

/* @from 0x09437c
   Transfers the loaded voice banks to the sound memory. */
int CRadioInterface_TransferBanks(CRadioInterface *self)
{
    return CRadioTable_TransferBanks(self->banks);
}

/* @from 0x094398
   Whether the voice banks are ready (always 1). */
int CRadioInterface_AreBanksReady(CRadioInterface *self)
{
    return CRadioTable_AreBanksReady(self->banks);
}

/* @from 0x0943b4
   The sound memory id of the bank holding a voice. */
int CRadioInterface_GetVoiceBank(CRadioInterface *self, int id)
{
    return CRadioTable_GetVoiceBank(self->banks, id);
}

/* @from 0x0943d0
   Asks the DJ to talk about a condition. Conditions 50 to 62 and 78 mark a
   condition pending. Condition 0 is dropped once the player was stopped before the start.
   Returns 0, or -1 when the player refused. */
int CRadioInterface_SetCondition(CRadioInterface *self, int16_t cond)
{
    int c = cond;
    int bank;
    if (c >= 50) {
        if (c < 63)
            self->conditionPending = 1;
        else if (c == 78)
            self->conditionPending = 1;
    }
    if (c == 0) {
        if (self->stoppedBeforeStart)
            return -1;
        bank = self->banks->raceBank;
    } else {
        bank = self->banks->djBank;
    }
    int table = CRadioPlayer_GetTableNo(g_radioPlayer, bank);
    if (CRadioPlayer_PickAndQueue(g_radioPlayer, (uint16_t)table, cond, 0, -1) < 0)
        return -1;
    return 0;
}

