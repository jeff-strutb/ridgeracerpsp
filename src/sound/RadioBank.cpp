/* The radio DJ's voice bank object file (retail 0x0f99c8 to 0x0fa284, Radio::CTable; its debug
   prints say "Radio CBank"). The 24 byte object picks the two voice banks of a race: the DJ
   (normal, fake for some rival races, or female) and the race's own bank (the course's, or
   one of the shared ones by race mode, chosen at random), and loads and transfers them to the
   sound memory, naming each by the bank name and the language ("<bank>_<lang>_Free"). */

#include <stdio.h>
#include <string.h>

void SoundDebugPrint(const char *fmt, ...);

int GetLanguage();
extern "C" int SoundRandom(void);   /* the DJ's random number */

/* A pair of values handed back by value. */
struct Pair {
    int a;
    int b;
};

/* A data package: its entries are found by name. */
struct CPackage {
    void *FindFile(const char *name);
};
extern CPackage g_soundCommonPackage;

/* The sequence manager, as far as its settings and scene players are concerned. */
struct CSequence {
    Pair GetCourse();
    Pair GetRival(int i);
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
    char pad0[276];
    Pair raceSequence;
};
extern CSequence g_sequence;

/* The sound memory. */
struct CSound {
    int PushBank(void *header, void *body, int is3d, unsigned short *out);
    void PopBank();
};
extern CSound g_sound;

/* A game database table. */
namespace DB {
struct CDataBase {
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
};
}
typedef DB::CDataBase CTableDB;
extern CTableDB g_courseDataBase;   /* courses */
extern CTableDB g_raceDataBase;   /* sequences */
extern CTableDB g_carDataBase;   /* cars */

extern unsigned char g_cellValue[];
extern const int s_cellSize[];
extern int g_comCarCount;        /* number of computer cars */

/* The voice bank names. */
const char *g_voiceBankNames[20] = {
    "DjNormal", "DjFake",   "DjFemale", "DjBsAllM", "DjBsDuel", "DjBsNet",  "DjBsSing",
    "DjBsTime", "DjBsCrim", "DjBsCrys", "DjBsDiab", "DjBsDown", "DjBsGree", "DjBsLake",
    "DjBsMidt", "DjBsRidg", "DjBsSeas", "DjBsSilv", "DjBsSuns", "DjBsUnio",
};

/* Tells whether the sequence row read last has the given mode. */
static inline bool IsSeq(int k)
{
    return g_cellValue[0] == k;
}

/* Computer car i's settings row. */
static inline Pair Car(int i)
{
    Pair r = g_sequence.GetRival(i);
    return r;
}

namespace Radio {

class CTable {
public:
    CTable();
    void Clear();
    int RequestBanks();
    int TransferBanks();
    int AreBanksReady();
    void ReleaseBanks();
    int GetVoiceBank(int id);
    int RequestBankScene(int bank);
    int TransferBank(int bank);
    static int PickDjBank();
    int PickRaceBank();

    int transferred;    /* banks transferred */
    int djBank;    /* the DJ's bank */
    int raceBank;    /* the race's bank */
    int picked;   /* banks picked */
    int djBankId;   /* the DJ bank's sound memory id */
    int raceBankId;   /* the race bank's sound memory id */
};

/* @implements 0x0f99c8 us _ZN5Radio6CTableC2Ev
   WHAT IT DOES: Makes a table with no banks (base object constructor). */
/* @implements 0x0f99e8 us _ZN5Radio6CTableC1Ev
   WHAT IT DOES: The same, complete object constructor. */
CTable::CTable()
{
    transferred = 0;
    djBank = 0;
    raceBank = 0;
    picked = 0;
    djBankId = -1;
    raceBankId = -1;
}

/* @implements 0x0f9a08 us _ZN5Radio6CTable5ClearEv
   WHAT IT DOES: Clears the table: no banks. */
void CTable::Clear()
{
    transferred = 0;
    djBank = 0;
    raceBank = 0;
    picked = 0;
    djBankId = -1;
    raceBankId = -1;
}

/* @implements 0x0f9a28 us _ZN5Radio6CTable12RequestBanksEv
   WHAT IT DOES: Picks the two banks once and asks for both to be loaded. */
int CTable::RequestBanks()
{
    if (picked == 0) {
        djBank = PickDjBank();
        raceBank = PickRaceBank();
        picked = 1;
    }
    RequestBankScene(djBank);
    return RequestBankScene(raceBank);
}

/* @implements 0x0f9a8c us _ZN5Radio6CTable13TransferBanksEv
   WHAT IT DOES: Transfers both loaded banks to the sound memory (the result is whatever the
   last transfer left, as in retail). */
int CTable::TransferBanks()
{
    djBankId = TransferBank(djBank);
    raceBankId = TransferBank(raceBank);
    picked = 0;
}

/* @implements 0x0f9acc us _ZN5Radio6CTable13AreBanksReadyEv
   WHAT IT DOES: Tells whether the banks are ready: always 1. */
int CTable::AreBanksReady()
{
    return 1;
}

/* @implements 0x0f9ad4 us _ZN5Radio6CTable12ReleaseBanksEv
   WHAT IT DOES: Frees every transferred bank from the sound memory. */
void CTable::ReleaseBanks()
{
    while (transferred > 0) {
        transferred--;
        g_sound.PopBank();
    }
    djBankId = -1;
    raceBankId = -1;
}

/* @implements 0x0f9b30 us _ZN5Radio6CTable12GetVoiceBankEi
   WHAT IT DOES: The sound memory id of the bank holding a voice: the DJ's bank for voices 559
   to 561, else the race's bank. */
int CTable::GetVoiceBank(int id)
{
    if (id >= 559 && id <= 561)
        return djBankId;
    return raceBankId;
}

/* @implements 0x0f9b50 us _ZN5Radio6CTable16RequestBankSceneEi
   WHAT IT DOES: Asks for a bank's free scene to be loaded for the language. */
int CTable::RequestBankScene(int bank)
{
    char name[32];
    char lang[3];
    int l = GetLanguage();
    if (bank < 0 || bank >= 20) {
        SoundDebugPrint("Radio CBank: LoadRequest Failed:%d\n", bank);
        return -1;
    }
    switch (l) {
    case 2:
        strcpy(lang, "Fr");
        break;
    case 3:
        strcpy(lang, "Sp");
        break;
    case 4:
        strcpy(lang, "Ge");
        break;
    case 5:
        strcpy(lang, "It");
        break;
    default:
        strcpy(lang, "En");
        break;
    }
    sprintf(name, "%s_%s_Free", g_voiceBankNames[bank], lang);
    g_sequence.RequestScene(name);
    SoundDebugPrint("Radio CBank: LoadRequest[%s]\n", name);
    return 0;
}

/* @implements 0x0f9c68 us _ZN5Radio6CTable12TransferBankEi
   WHAT IT DOES: Transfers a loaded bank's data to the sound memory and returns its id there. */
int CTable::TransferBank(int bank)
{
    unsigned short id;
    char name[32];
    char lang[3];
    if (bank >= 0 && bank < 20) {
        strcpy(name, g_voiceBankNames[bank]);
        void *header = g_soundCommonPackage.FindFile(name);
        switch (GetLanguage()) {
        case 2:
            strcpy(lang, "Fr");
            break;
        case 3:
            strcpy(lang, "Sp");
            break;
        case 4:
            strcpy(lang, "Ge");
            break;
        case 5:
            strcpy(lang, "It");
            break;
        default:
            strcpy(lang, "En");
            break;
        }
        sprintf(name, "%s_%s_Free", g_voiceBankNames[bank], lang);
        void *body = g_sequence.FindScenePlayer(name)->FindFile("Bd");
        SoundDebugPrint("Radio CBank: Transfer[%s]\n", name);
        g_sound.PushBank(header, body, 0, &id);
        transferred++;
        return id;
    }
    SoundDebugPrint("Radio CBank: Transfer Failed:%d\n", bank);
    return -1;
}

/* @implements 0x0f9e04 us _ZN5Radio6CTable10PickDjBankEv
   WHAT IT DOES: Picks the DJ's bank: in a rival race the fake DJ for the computer car that has
   one (in languages 0, 1 and 6), the female DJ for a car that has her, else the normal DJ.
   HOW: the bank is built in one variable; only the failure returns on its own, past the copy of
   that variable to the result. */
int CTable::PickDjBank()
{
    int bank;
    Pair r = g_sequence.raceSequence;
    int language = GetLanguage();
    char *f = g_raceDataBase.Get("SequenceNumber", (char *)r.a, 0, 0);
    int size = s_cellSize[1];
    memcpy(g_cellValue, f, size);
    if (IsSeq(5)) {
        if (g_comCarCount <= 0) {
            SoundDebugPrint("Radio CBank: ReadData Failed! Invalid ComCar Num:%d\n", g_comCarCount);
            return -1;
        }
        Pair c = Car(0);
        char *fake = g_carDataBase.Get("DjFake", (char *)c.a, 0, 0);
        memcpy(g_cellValue, fake, size);
        if (g_cellValue[0] == 0) {
            char *female = g_carDataBase.Get("DjFemale", (char *)c.a, 0, 0);
            memcpy(g_cellValue, female, size);
            bank = (g_cellValue[0] != 0) * 2;
        } else {
            switch (language) {
            case 0:
            case 1:
            case 6:
                bank = 1;
                break;
            default:
                bank = 0;
                break;
            }
        }
    } else {
        bank = 0;
    }
    return bank;
}

/* @draft 0x0f9f88 us _ZN5Radio6CTable12PickRaceBankEv
   WHAT IT DOES: Picks the race's bank by the race's sequence: one of the shared banks or the
   course's own, at random, with the time attack, net and single race banks for their modes;
   -1 for an unknown mode or course.
   HOW: the draws share one variable for the remainder.
   DRAFT: 2 words: before the first lookup retail forms the column name's and the table's high halves,
   then loads the row; here the row comes first (the scheduler's register weight). */
int CTable::PickRaceBank()
{
    Pair r = g_sequence.raceSequence;
    Pair c = g_sequence.GetCourse();
    char name[32];
    char *cn = (char *)c.a;
    sprintf(name, "DjBs%s", g_courseDataBase.Get("DjCourseName", cn, 0, 0));
    int course = -1;
    for (int i = 0; i < 20; i++) {
        if (strcmp(name, g_voiceBankNames[i]) == 0) {
            course = i;
            break;
        }
    }
    if (course < 0) {
        SoundDebugPrint("Radio CBank: ReadData Failed! NotFound Course DataBlock:%s\n", name);
        return -1;
    }
    const char *col = "SequenceNumber";
    CTableDB *races = &g_raceDataBase;
    char *f = races->Get(col, (char *)r.a, 0, 0);
    int size = s_cellSize[1];
    memcpy(g_cellValue, f, size);
    int res;
    int k;
    if (IsSeq(1))
        goto single;
    memcpy(g_cellValue, races->Get(col, (char *)r.a, 0, 0), size);
    if (IsSeq(4)) {
single:
        k = SoundRandom() % 3;
        if (k == 0)
            res = 3;
        else if (k == 1)
            res = course;
        else
            res = 6;
    } else {
        memcpy(g_cellValue, races->Get(col, (char *)r.a, 0, 0), size);
        if (IsSeq(2)) {
            k = SoundRandom() % 2;
            if (k == 0)
                res = 3;
            else
                res = 7;
        } else {
            memcpy(g_cellValue, races->Get(col, (char *)r.a, 0, 0), size);
            if (IsSeq(5))
                return -1;
            memcpy(g_cellValue, races->Get(col, (char *)r.a, 0, 0), size);
            if (IsSeq(3)) {
                k = SoundRandom() % 3;
                if (k == 0)
                    res = 3;
                else if (k == 1)
                    res = course;
                else
                    res = 5;
            } else {
                SoundDebugPrint("Radio CBank: ReadData Failed! Invalid Mode:%s\n", (char *)c.a);
                res = -1;
            }
        }
    }
    return res;
}

}
