/* The course's bank of surrounding sound: its header stands in the common sound package under
   "Env<course>", its samples come with a package of their own, "Env<course>_Free". */
#include <stdio.h>

#include "sequence/SequenceManager.h"
#include "sound/EnvBank.h"
#include "sound/Sound.h"
#include "system/DataBase.h"
#include "system/MainLoopJob.h"

/* The course's name as the packages have it. */
static const char *CourseName(void)
{
    return CDataBase_Get(&g_courseDataBase, "DjCourseName", CSequence_GetCourse(&g_sequence).name, 0, 0);
}

/* @from 0x0970c0 0x0970cc
   Clears the bank. */
void CEnvBank_Init(CEnvBank *self)
{
    self->loadCount = 0;
    self->bankHandle = 0;
}

/* @from 0x0970d8
   Clears the load count and the bank handle. */
void CEnvBank_Clear(CEnvBank *self)
{
    self->loadCount = 0;
    self->bankHandle = 0;
}

/* @from 0x0970e4
   Asks for the package with the bank's samples. */
int CEnvBank_RequestFreeScene(CEnvBank *self)
{
    return CEnvBank_FreeScene(self);
}

/* @from 0x097100
   Loads the course's bank into the sound system. */
int CEnvBank_Load(CEnvBank *self)
{
    return CEnvBank_TransferBank(self);
}

/* @from 0x09711c
   Returns 1 (always ready). */
int CEnvBank_IsReady(CEnvBank *self)
{
    return 1;
}

/* @from 0x097124
   Releases the bank from the sound system once per load and clears the
   handle. */
void CEnvBank_Unload(CEnvBank *self)
{
    while (self->loadCount > 0) {
        self->loadCount--;
        CSound_PopBank(&g_sound);
        self->bankHandle = 0;
    }
}

/* @from 0x097174
   Asks for the package with the samples of the current course. */
int CEnvBank_FreeScene(CEnvBank *self)
{
    char name[32];

    snprintf(name, sizeof name, "Env%s_Free", CourseName());
    CSequence_RequestScene(&g_sequence, name);
    return 0;
}

/* @from 0x097208
   Gives the bank's header and samples to the sound system and counts the load. */
int CEnvBank_TransferBank(CEnvBank *self)
{
    char name[32];
    BankHeader *hd;

    snprintf(name, sizeof name, "Env%s", CourseName());
    hd = CPackage_FindFile(&g_soundCommonPackage, name);
    snprintf(name, sizeof name, "Env%s_Free", CourseName());
    CSound_PushBank(&g_sound, hd, CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, name), "Bd"), 0,
                    &self->bankHandle);
    self->loadCount++;
    return 0;
}
