/* The two banks the DJ's lines of a race come from: his own voice's, and the race's, shared or made for
   the course or the kind of race. Their headers are in the common sound package, their samples in a
   package of the player's language. */
#include <stdio.h>
#include <string.h>

#include "sequence/RacePace.h"
#include "sequence/SequenceManager.h"
#include "sound/RadioBank.h"
#include "sound/Sound.h"
#include "sound/SoundMath.h"
#include "system/DataBase.h"
#include "system/Language.h"
#include "system/MainLoopJob.h"

const char *const g_voiceBankNames[20] = {
    "DjNormal", "DjFake", "DjFemale", "DjBsAllM", "DjBsDuel", "DjBsNet", "DjBsSing", "DjBsTime", "DjBsCrim", "DjBsCrys",
    "DjBsDiab", "DjBsDown", "DjBsGree", "DjBsLake", "DjBsMidt", "DjBsRidg", "DjBsSeas", "DjBsSilv", "DjBsSuns", "DjBsUnio"
};

/* The kind of the race about to be run. */
static int RaceKind(void)
{
    return *(uint8_t *)CDataBase_Get(&g_raceDataBase, "SequenceNumber", g_sequence.race.name, 0, 0);
}

/* The package with a bank's samples in the player's language. */
static void SamplesName(char *out, size_t size, int bank)
{
    static const char *const language[7] = {"En", "En", "Fr", "Sp", "Ge", "It", "En"};
    int l = GetLanguage();

    snprintf(out, size, "%s_%s_Free", g_voiceBankNames[bank], l >= 0 && l < 7 ? language[l] : "En");
}

/* @from 0x0f99c8 0x0f99e8
   Makes a table with no banks. */
void CRadioTable_Init(CRadioTable *self)
{
    self->transferred = 0;
    self->djBank = 0;
    self->raceBank = 0;
    self->picked = 0;
    self->djBankId = -1;
    self->raceBankId = -1;
}

/* @from 0x0f9a08
   Clears the table: no banks. */
void CRadioTable_Clear(CRadioTable *self)
{
    self->transferred = 0;
    self->djBank = 0;
    self->raceBank = 0;
    self->picked = 0;
    self->djBankId = -1;
    self->raceBankId = -1;
}

/* @from 0x0f9a28
   Picks the two banks once and asks for both to be loaded. */
int CRadioTable_RequestBanks(CRadioTable *self)
{
    if (self->picked == 0) {
        self->djBank = CRadioTable_PickDjBank();
        self->raceBank = CRadioTable_PickRaceBank(self);
        self->picked = 1;
    }
    CRadioTable_RequestBankScene(self, self->djBank);
    return CRadioTable_RequestBankScene(self, self->raceBank);
}

/* @from 0x0f9a8c
   Transfers both loaded banks to the sound memory. Returns the slot of the second. */
int CRadioTable_TransferBanks(CRadioTable *self)
{
    self->djBankId = CRadioTable_TransferBank(self, self->djBank);
    self->raceBankId = CRadioTable_TransferBank(self, self->raceBank);
    self->picked = 0;
    return self->raceBankId;
}

/* @from 0x0f9acc
   Tells whether the banks are ready: always 1. */
int CRadioTable_AreBanksReady(CRadioTable *self)
{
    return 1;
}

/* @from 0x0f9ad4
   Frees every transferred bank from the sound memory. */
int CRadioTable_ReleaseBanks(CRadioTable *self)
{
    while (self->transferred > 0) {
        self->transferred--;
        CSound_PopBank(&g_sound);
    }
    self->djBankId = -1;
    self->raceBankId = -1;
    return 0;
}

/* @from 0x0f9b30
   The sound memory id of the bank holding a voice: the DJ's bank for voices 559
   to 561, else the race's bank. */
int CRadioTable_GetVoiceBank(CRadioTable *self, int id)
{
    if (id >= 559 && id <= 561)
        return self->djBankId;
    return self->raceBankId;
}

/* @from 0x0f9b50
   Asks for the package with a bank's samples. */
int CRadioTable_RequestBankScene(CRadioTable *self, int bank)
{
    char name[32];

    if (bank < 0 || bank >= 20)
        return -1;
    SamplesName(name, sizeof name, bank);
    CSequence_RequestScene(&g_sequence, name);
    return 0;
}

/* @from 0x0f9c68
   Gives a bank to the sound system and returns its slot. */
int CRadioTable_TransferBank(CRadioTable *self, int bank)
{
    uint16_t id = 0;
    char name[32];
    BankHeader *hd;

    if (bank < 0 || bank >= 20)
        return -1;
    hd = CPackage_FindFile(&g_soundCommonPackage, g_voiceBankNames[bank]);
    SamplesName(name, sizeof name, bank);
    CSound_PushBank(&g_sound, hd, CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, name), "Bd"), 0, &id);
    self->transferred++;
    return id;
}

/* @from 0x0f9e04
   Picks the DJ's bank: in a duel the false DJ for a rival's car that has him (in English and
   Japanese only), the female DJ for a car that has her, else the normal one. */
int CRadioTable_PickDjBank(void)
{
    const char *car;
    int language = GetLanguage();

    if (RaceKind() != 5)
        return 0;
    if (g_rivalCars.rivalCount <= 0)
        return -1;
    car = CSequence_GetRival(&g_sequence, 0).name;
    if (*(uint8_t *)CDataBase_Get(&g_carDataBase, "DjFake", car, 0, 0) == 0)
        return *(uint8_t *)CDataBase_Get(&g_carDataBase, "DjFemale", car, 0, 0) != 0 ? 2 : 0;
    return language == 0 || language == 1 || language == 6;
}

/* @from 0x0f9f88
   Picks the race's bank by its kind: the one for all races, the course's own or the kind's, at
   random; -1 for a duel, which has none, and for an unknown kind or course. */
int CRadioTable_PickRaceBank(CRadioTable *self)
{
    char name[32];
    int course = -1, i;

    snprintf(name, sizeof name, "DjBs%s",
             CDataBase_Get(&g_courseDataBase, "DjCourseName", CSequence_GetCourse(&g_sequence).name, 0, 0));
    for (i = 0; i < 20; i++) {
        if (strcmp(name, g_voiceBankNames[i]) == 0) {
            course = i;
            break;
        }
    }
    if (course < 0)
        return -1;
    switch (RaceKind()) {
    case 1:
    case 4:
        i = SoundRandom() % 3;
        return i == 0 ? 3 : i == 1 ? course : 6;
    case 2:
        return SoundRandom() % 2 == 0 ? 3 : 7;
    case 3:
        i = SoundRandom() % 3;
        return i == 0 ? 3 : i == 1 ? course : 5;
    }
    return -1;
}
