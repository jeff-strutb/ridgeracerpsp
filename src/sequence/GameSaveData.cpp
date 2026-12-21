/* The saved game and the memory stick requests (retail 0x01908c to 0x01c1e4). The game's
   settings, records and progress live in one global object, Sequence::CGameSaveData, which
   writes itself into a byte stream and reads itself back; a replay or ghost is written the same
   way by Sequence::CReplaySaveData. The stream signs what its objects wrote with a CRC-32. The
   memory stick object starts the system save and load dialogs with such a stream and turns
   their outcome into the flags the menus show. The object file ends with its static
   constructor and, emitted out of line, the saved game's assignment and size. */

#include <stdio.h>

struct CSequence;
int GetLanguage();
int FindFileIndex(const char *, const char *);
void * FindNamedData(CSequence *, const char *);

extern "C" {
int sceRtcGetCurrentTick(unsigned long long *tick);
}

const char *AddLanguageSuffix(const char *name);
extern "C" void Printf(void *log, int level, const char *fmt, ...);
extern "C" void ClearStickInserted(void);

extern char g_logBuffer[];
extern char g_sequence[];
class CSound {
public:
    void SetVolumePercent(int which, int percent);
};
extern CSound g_sound;
extern const char *g_gameTitleText[];
extern const char *g_saveTitleText[];
extern const char *g_replayTitleText[];
extern const char *g_replaySavedataTitleText[];
extern const char *g_saveDetailText[];
extern char g_defaultPlayerNames[][8];

/* A file of the data packages: its size is the word at +12. */
struct FileEntry {
    int m0[3];
    int size;
    int m16[2];
};
extern FileEntry g_fileTable[];

/* A data package: one archive file from the disc, whose entries are looked up by name. */
class CPackage {
public:
    void *FindFile(const char *name);
};
extern CPackage g_menuPackage;

/* The system save data dialog. */
class CSaveData {
public:
    void InitRequest();
    void SetBuffer(void *buf, int bufSize, int size);
    void SetTexts(const char *title, const char *savedataTitle, const char *detail);
    void SetIcon(void *buf, int size);
    void SetAnimatedIcon(void *buf, int size);
    void SetBackground(void *buf, int size);
    void ClearBackgroundSound();
    void PrepareAutoLoad(int n);
    void PrepareAutoSave(int n);
    void PrepareLoad(int n);
    void PrepareSave(int n);
    void PrepareLoadList(int first, int count);
    void PrepareSaveList(int first, int count);
    void PrepareSizeQuery();
    int OpenDialog();
    int StepDialog();
    void OnDialogClosed();
    char m0[1480];
    int result;
};
extern CSaveData g_saveDataDialog;

/* The pad controller, for its button layout. */
namespace Controller {
class CCustomController {
public:
    void SetAllAssignments(int layout);
};
}
extern Controller::CCustomController g_pad[];

/* The game mode job, for its random number generator. */
struct GameModeJobView {
    unsigned int Rand()
    {
        seed = seed * 0x19660d + 0x3c6ef35f;
        return seed;
    }
    int m0[4];
    unsigned int seed;
};
extern GameModeJobView g_gameModeJob;

/* The two game state words the race uses. */
struct SavedPair {
    int a;
    int b;
};
extern SavedPair g_raceSettingWords;

class CSaveStream;

namespace System {
/* One object a save stream writes and reads. Size is the number of bytes it writes, Save and
   Load write and read it, the other three give the texts the save dialog shows. */
class CSaveDataBase {
public:
    virtual int Size() = 0;
    virtual int Save(CSaveStream *s) = 0;
    virtual int Load(CSaveStream *s) = 0;
    virtual const char *GameTitle();
    virtual const char *Text1() = 0;
    virtual const char *Text2() = 0;
    int version;
    unsigned char *start;
};
}

/* The byte stream a save is written into and read from: a buffer, the read or write position
   and the objects it holds; the first four bytes are the signature of the rest. */
class CSaveStream {
public:
    CSaveStream() { count = 0; }
    ~CSaveStream() { Free(); }
    void Allocate(int n);
    void Free();
    void AddItem(System::CSaveDataBase *item);
    int TotalSize();
    void WriteAll();
    int ReadAll();
    void Put8(int v)
    {
        *cur++ = v;
    }
    void Put32(unsigned int v)
    {
        Put8(v);
        Put8(v >> 8);
        Put8(v >> 16);
        Put8(v >> 24);
    }
    int Get8()
    {
        return *cur++;
    }
    void Get32(int &v)
    {
        v = *cur++;
        v |= *cur++ << 8;
        v |= *cur++ << 16;
        v |= *cur++ << 24;
    }
    int size;
    unsigned char *buf;
    unsigned char *cur;
    int count;
    System::CSaveDataBase *items[4];
};

namespace Sequence {
struct Tri {
    int v[3];
};

/* The saved game: settings, records, unlocked items and the player's name. */
class CGameSaveData : public System::CSaveDataBase {
public:
    CGameSaveData();
    virtual int Size() { return 0x3f00; }
    virtual int Save(CSaveStream *s);
    virtual int Load(CSaveStream *s);
    virtual const char *Text1();
    virtual const char *Text2();
    void ApplySettings();
    void UnlockAll();
    void InitNewGame();
    void SetName(const char *name);

    int raceSettingWords[2]; /* +12, +16: one member (see 0x01be44) */
    int rallyXBonus;
    int courseRecord[336];
    int lapRecord[336];
    Tri courseRecordSectors[3][336];
    int m14808;
    int selectedMode;
    int tourCar;
    int tourCarColor;
    int singleRaceCar;
    int singleRaceCourse;
    int singleRaceCarColor;
    int timeAttackCar;
    int timeAttackCourse;
    int timeAttackCarColor;
    int wirelessCar;
    int wirelessTeam;
    int wirelessCarColor;
    int tourNumber;
    int tourRace;
    int customTourMinutes;
    int tourFinishShown[48];
    int carUnlockShown[60];
    int courseUnlockShown[28];
    int distancePrizeShown[10];
    int tourBgmMenuNo;
    int singleRaceBgmMenuNo;
    int timeAttackBgmMenuNo;
    int wirelessBgmMenuNo;
    int query12Answered;
    int gameCompleted;
    int m15480;
    int tourProgress[48];
    int bonusUnlocked;
    unsigned int distanceDriven;
    int gamesPlayed;
    int soundVolumeCh1; /* the three sound volumes in percent: ApplySettings sets the sound object's channels 1, 0 and 2 */
    int soundVolumeCh0;
    int soundVolumeCh2;
    int gamesWon;
    int autoSave;
    int m15708;
    int m15712;
    unsigned char name[8];
    int padLayout;
    int useMiles;
    int m15732;
    int disc;
    int demo;
    int createdTickHigh;
    int createdTickLow;
    int createdId;
    bool gameSaved;
};

/* A replay or ghost: a block of bytes with its size. */
class CReplaySaveData : public System::CSaveDataBase {
public:
    virtual int Size();
    virtual int Save(CSaveStream *s);
    virtual int Load(CSaveStream *s);
    virtual const char *Text1();
    virtual const char *Text2();
    unsigned char *data;
    int size;
    int m20;
};
}

/* The memory stick requests: the last result code, what went wrong, and the stream and
   objects of the request in progress. */
struct MemoryStick {
    int result;
    bool noStick;
    bool full;
    bool missing;
    bool broken;
    CSaveStream *stream;
    Sequence::CGameSaveData *game;
    Sequence::CReplaySaveData *replay;
    unsigned char *replayData;
    int replaySize;
    const char *replayText;
    int loadedSize;

    int Succeeded();
    int WasCancelled();
    void StartSave(bool automatic);
    int StepSave();
    void StartLoad(bool automatic);
    int StepLoad();
    void StartReplaySave();
    int StepReplaySave();
    void StartReplayLoad();
    int StepReplayLoad();
    void StartGhostSave(int slot);
    int StepGhostSave();
    void StartGhostLoad(int slot);
    int StepGhostLoad();
    void StartFreeSpaceQuery();
    int StepFreeSpaceQuery();
    void StartVerify();
    int StepVerify();
};

Sequence::CGameSaveData g_gameSaveData;
Sequence::CGameSaveData g_savedGameCopy;
MemoryStick g_memoryStick;
Sequence::CReplaySaveData g_replaySaveData;


/* @implements 0x01908c us Crc32
   WHAT IT DOES: Returns the CRC-32 of a block of bytes, building the lookup table on the
   stack first. */
unsigned int Crc32(const unsigned char *p, int n)
{
    unsigned int table[256];
    unsigned int i, j, c, crc;

    for (i = 0; i < 256; i++) {
        c = i;
        for (j = 0; j < 8; j++) {
            if (c & 1)
                c = (c >> 1) ^ 0xedb88320;
            else
                c >>= 1;
        }
        table[i] = c;
    }
    crc = 0xffffffff;
    while (--n >= 0)
        crc = (crc >> 8) ^ table[(crc & 0xff) ^ *p++];
    return ~crc;
}

/* @implements 0x019128 us CopyFourBytes
   WHAT IT DOES: Copies four bytes. */
void CopyFourBytes(unsigned char *d, const unsigned char *s)
{
    unsigned int i;

    for (i = 0; i < 4; i++)
        *d++ = *s++;
}

/* @implements 0x019150 us ToStreamByteOrder
   WHAT IT DOES: Puts a four byte value into the stream's byte order; on this machine it is
   already in it, so it does nothing. */
void ToStreamByteOrder(void *p)
{
}

/* @implements 0x019158 us FourBytesEqual
   WHAT IT DOES: Returns whether two four byte values are equal. */
int FourBytesEqual(unsigned char *a, unsigned char *b)
{
    unsigned int i;

    ToStreamByteOrder(a);
    ToStreamByteOrder(b);
    for (i = 0; i < 4; i++) {
        if (*a++ != *b++)
            return 0;
    }
    return 1;
}

/* @implements 0x0191c4 us _ZN11CSaveStream8AllocateEi
   WHAT IT DOES: Gives the stream a cleared buffer of the given size and starts at its
   beginning. */
void CSaveStream::Allocate(int n)
{
    size = n;
    buf = new unsigned char[n];
    for (int i = 0; i < size; i++)
        buf[i] = 0;
    cur = buf;
}

/* @implements 0x019228 us _ZN11CSaveStream4FreeEv
   WHAT IT DOES: Frees the stream's buffer. */
void CSaveStream::Free()
{
    if (buf) {
        delete[] buf;
        buf = 0;
    }
}

/* @implements 0x019264 us _ZN11CSaveStream7AddItemEPN6System13CSaveDataBaseE
   WHAT IT DOES: Adds an object to the stream. */
void CSaveStream::AddItem(System::CSaveDataBase *item)
{
    items[count++] = item;
}

/* @implements 0x019280 us _ZN11CSaveStream9TotalSizeEv
   WHAT IT DOES: Returns the number of bytes the stream's objects need, with the signature. */
int CSaveStream::TotalSize()
{
    int n = 4;

    for (int i = 0; i < count; i++)
        n += items[i]->Size();
    return n;
}

/* @implements 0x0192f8 us _ZN11CSaveStream8WriteAllEv
   WHAT IT DOES: Writes every object into the stream after room for the signature, then signs
   what they wrote with its CRC-32. */
void CSaveStream::WriteAll()
{
    unsigned char *sig = cur;
    unsigned char *body = sig + 4;
    unsigned int crc;

    cur = body;
    for (int i = 0; i < count; i++)
        items[i]->Save(this);
    crc = Crc32(body, cur - body);
    ToStreamByteOrder(&crc);
    CopyFourBytes(sig, (unsigned char *)&crc);
}

/* @implements 0x0193a8 us _ZN11CSaveStream7ReadAllEv
   WHAT IT DOES: Reads every object back from the stream and checks the signature. Returns 0,
   or -1 (with a message in the log) when an object's version or the signature is wrong. */
int CSaveStream::ReadAll()
{
    unsigned char *sig = cur;
    unsigned char *body = sig + 4;
    unsigned int crc;

    cur = body;
    for (int i = 0; i < count; i++) {
        if (items[i]->Load(this)) {
            Printf(g_logBuffer, 4, "DataVersion Error!\n");
            return -1;
        }
    }
    crc = Crc32(body, cur - body);
    if (FourBytesEqual((unsigned char *)&crc, sig))
        return 0;
    Printf(g_logBuffer, 4, "WholeSignature Error!\n");
    return -1;
}

/* @implements 0x019494 us _ZN6System13CSaveDataBase9GameTitleEv
   WHAT IT DOES: Returns the game's title in the console's language, as the save dialog shows
   it. */
const char *System::CSaveDataBase::GameTitle()
{
    return g_gameTitleText[GetLanguage()];
}

/* @implements 0x0194c4 us HasUnsavedChanges
   WHAT IT DOES: When the game has a saved game, returns whether its state differs from the
   copy taken at the last save or load, byte by byte (that is, whether there is anything new
   to save). */
int HasUnsavedChanges(void)
{
    int changed = 0;

    if (g_gameSaveData.autoSave) {
        const char *a = (const char *)&g_gameSaveData;
        const char *b = (const char *)&g_savedGameCopy;
        for (unsigned int i = 0; i < sizeof(Sequence::CGameSaveData); i++) {
            if (*a++ != *b++)
                return 1;
        }
        changed = 0;
    }
    return changed;
}

/* @implements 0x01951c us _ZN8Sequence13CGameSaveData5Text1
   WHAT IT DOES: Returns the saved game's title for the save dialog, in the console's
   language. */
const char *Sequence::CGameSaveData::Text1()
{
    return g_saveTitleText[GetLanguage()];
}

/* @implements 0x01954c us _ZN8Sequence13CGameSaveData5Text2
   WHAT IT DOES: Returns the saved game's description for the save dialog, in the console's
   language. */
const char *Sequence::CGameSaveData::Text2()
{
    return g_saveDetailText[GetLanguage()];
}

/* @implements 0x01957c us _ZN8Sequence13CGameSaveDataC2Ev
   WHAT IT DOES: Constructs a saved game as the base part of a larger object. */
/* @implements 0x01958c us _ZN8Sequence13CGameSaveDataC1Ev
   WHAT IT DOES: Constructs a saved game. */
Sequence::CGameSaveData::CGameSaveData()
{
}

/* @implements 0x01959c us _ZN8Sequence13CGameSaveData13ApplySettingsEv
   WHAT IT DOES: Applies the loaded settings: the button layout, the three sound volumes and
   the two race settings words. */
void Sequence::CGameSaveData::ApplySettings()
{
    g_pad[0].SetAllAssignments(padLayout - 1);
    g_sound.SetVolumePercent(1, soundVolumeCh1);
    g_sound.SetVolumePercent(0, soundVolumeCh0);
    g_sound.SetVolumePercent(2, soundVolumeCh2);
    g_raceSettingWords.a = raceSettingWords[0];
    g_raceSettingWords.b = raceSettingWords[1];
}

/* @implements 0x019628 us _ZN8Sequence13CGameSaveData9UnlockAllEv
   WHAT IT DOES: Unlocks everything: every car, course, colour and item, and sets every
   course's rank to the highest. */
void Sequence::CGameSaveData::UnlockAll()
{
    bonusUnlocked = 1;
    gameCompleted = 1;
    query12Answered = 1;
    for (int i = 0; i < 48; i++)
        tourFinishShown[i] = 1;
    for (int i = 0; i < 60; i++)
        carUnlockShown[i] = 1;
    for (int i = 0; i < 28; i++)
        courseUnlockShown[i] = 1;
    for (int i = 0; i < 10; i++)
        distancePrizeShown[i] = 1;
    for (int i = 0; i < 48; i++)
        tourProgress[i] = 10;
}

/* @implements 0x0196cc us _ZN8Sequence13CGameSaveData11InitNewGameEv
   WHAT IT DOES: Resets the saved game to a new game: default settings and records, nothing
   unlocked but the starting items, a random player name, miles for an English console, and
   the current time and a random number as the save's identity. */
void Sequence::CGameSaveData::InitNewGame()
{
    unsigned long long tick;

    rallyXBonus = 0;
    raceSettingWords[0] = 20000;
    raceSettingWords[1] = 2000;
    for (int i = 0; i < 336; i++) {
        courseRecord[i] = 0x525d7d;
        lapRecord[i] = 0x1b747f;
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 336; j++) {
            courseRecordSectors[i][j].v[0] = 0x7fffffff;
            courseRecordSectors[i][j].v[1] = 0x7fffffff;
            courseRecordSectors[i][j].v[2] = 0x7fffffff;
        }
    }
    m14808 = 1;
    selectedMode = 1;
    tourCar = 1;
    tourCarColor = 1;
    singleRaceCar = 1;
    singleRaceCourse = 1;
    singleRaceCarColor = 1;
    timeAttackCar = 1;
    timeAttackCourse = 1;
    timeAttackCarColor = 1;
    wirelessCar = 1;
    wirelessTeam = 1;
    wirelessCarColor = 1;
    tourNumber = 1;
    tourRace = 1;
    customTourMinutes = 0;
    for (int i = 0; i < 48; i++)
        tourFinishShown[i] = 0;
    for (int i = 0; i < 60; i++)
        carUnlockShown[i] = 0;
    for (int i = 0; i < 28; i++)
        courseUnlockShown[i] = 0;
    for (int i = 0; i < 10; i++)
        distancePrizeShown[i] = 0;
    tourBgmMenuNo = 1;
    singleRaceBgmMenuNo = 1;
    timeAttackBgmMenuNo = 1;
    wirelessBgmMenuNo = 1;
    query12Answered = 0;
    gameCompleted = 0;
    m15480 = 1;
    for (int i = 0; i < 48; i++)
        tourProgress[i] = 0;
    bonusUnlocked = 0;
    distanceDriven = 0;
    gamesPlayed = 0;
    soundVolumeCh1 = 100;
    soundVolumeCh0 = 100;
    soundVolumeCh2 = 100;
    gamesWon = 0;
    autoSave = 0;
    m15708 = 1;
    m15712 = 1;
    int idx = g_gameModeJob.Rand() % 10;
    SetName(g_defaultPlayerNames[idx]);
    if (GetLanguage() == 6)
        useMiles = 1;
    else
        useMiles = 0;
    padLayout = 1;
    m15732 = 0;
    disc = 1;
    demo = 1;
    courseUnlockShown[1] = 1;
    courseUnlockShown[3] = 1;
    courseUnlockShown[5] = 1;
    courseUnlockShown[7] = 1;
    courseUnlockShown[9] = 1;
    courseUnlockShown[11] = 1;
    carUnlockShown[1] = 1;
    carUnlockShown[2] = 1;
    carUnlockShown[3] = 1;
    sceRtcGetCurrentTick(&tick);
    createdTickHigh = tick >> 32;
    createdTickLow = tick;
    gameSaved = 0;
    createdId = g_gameModeJob.Rand();
}

/* @implements 0x019994 us _ZN8Sequence13CGameSaveData7SetNameEPKc
   WHAT IT DOES: Sets the player's name (seven characters). */
void Sequence::CGameSaveData::SetName(const char *s)
{
    for (int i = 0; i < 7; i++)
        name[i] = s[i];
    name[7] = 0;
}

/* @implements 0x0199c0 us _ZN8Sequence13CGameSaveData4Save
   WHAT IT DOES: Writes the saved game into the stream, little endian, after its version byte,
   and pads it to its fixed size with zeros. */
int Sequence::CGameSaveData::Save(CSaveStream *s)
{
    start = s->cur;
    version = 105;
    s->Put8(105);
    s->Put32(raceSettingWords[0]);
    s->Put32(raceSettingWords[1]);
    s->Put8(rallyXBonus);
    for (int i = 0; i < 336; i++) {
        s->Put32(courseRecord[i]);
        s->Put32(lapRecord[i]);
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 336; j++) {
            s->Put32(courseRecordSectors[i][j].v[0]);
            s->Put32(courseRecordSectors[i][j].v[1]);
            s->Put32(courseRecordSectors[i][j].v[2]);
        }
    }
    s->Put8(m14808);
    s->Put8(selectedMode);
    s->Put8(tourCar);
    s->Put8(tourCarColor);
    s->Put8(singleRaceCar);
    s->Put8(singleRaceCourse);
    s->Put8(singleRaceCarColor);
    s->Put8(timeAttackCar);
    s->Put8(timeAttackCourse);
    s->Put8(timeAttackCarColor);
    s->Put8(wirelessCar);
    s->Put8(wirelessTeam);
    s->Put8(wirelessCarColor);
    s->Put8(tourNumber);
    s->Put8(tourRace);
    s->Put32(customTourMinutes);
    for (int i = 0; i < 48; i++)
        s->Put8(tourFinishShown[i]);
    for (int i = 0; i < 60; i++)
        s->Put8(carUnlockShown[i]);
    for (int i = 0; i < 28; i++)
        s->Put8(courseUnlockShown[i]);
    for (int i = 0; i < 10; i++)
        s->Put8(distancePrizeShown[i]);
    s->Put8(tourBgmMenuNo);
    s->Put8(singleRaceBgmMenuNo);
    s->Put8(timeAttackBgmMenuNo);
    s->Put8(wirelessBgmMenuNo);
    s->Put8(query12Answered);
    s->Put8(gameCompleted);
    s->Put8(m15480);
    for (int i = 0; i < 48; i++)
        s->Put8(tourProgress[i]);
    s->Put8(bonusUnlocked);
    s->Put32(distanceDriven);
    s->Put32(gamesPlayed);
    s->Put8(soundVolumeCh1);
    s->Put8(soundVolumeCh0);
    s->Put8(soundVolumeCh2);
    s->Put32(gamesWon);
    s->Put8(autoSave);
    s->Put8(m15708);
    s->Put8(m15712);
    for (int i = 0; i < 8; i++)
        *s->cur++ = name[i];
    s->Put8(useMiles);
    s->Put8(padLayout);
    s->Put8(m15732);
    s->Put8(disc);
    s->Put8(demo);
    s->Put32(createdTickHigh);
    s->Put32(createdTickLow);
    s->Put32(createdId);
    int pad = start - s->cur + 0x3f00;
    for (int i = 0; i < pad; i++)
        s->Put8(0);
    return 0;
}

/* @implements 0x019e7c us _ZN8Sequence13CGameSaveData4Load
   WHAT IT DOES: Reads the saved game back from the stream. Returns -1 if the version byte is
   not this version's; otherwise skips the padding, clears the one value that must not
   survive a load and sets miles for an English console. */
int Sequence::CGameSaveData::Load(CSaveStream *s)
{
    start = s->cur;
    version = *s->cur++;
    if (version != 105)
        return -1;
    s->Get32(raceSettingWords[0]);
    s->Get32(raceSettingWords[1]);
    rallyXBonus = *s->cur++;
    for (int i = 0; i < 336; i++) {
        s->Get32(courseRecord[i]);
        s->Get32(lapRecord[i]);
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 336; j++) {
            s->Get32(courseRecordSectors[i][j].v[0]);
            s->Get32(courseRecordSectors[i][j].v[1]);
            s->Get32(courseRecordSectors[i][j].v[2]);
        }
    }
    m14808 = *s->cur++;
    selectedMode = *s->cur++;
    tourCar = *s->cur++;
    tourCarColor = *s->cur++;
    singleRaceCar = *s->cur++;
    singleRaceCourse = *s->cur++;
    singleRaceCarColor = *s->cur++;
    timeAttackCar = *s->cur++;
    timeAttackCourse = *s->cur++;
    timeAttackCarColor = *s->cur++;
    wirelessCar = *s->cur++;
    wirelessTeam = *s->cur++;
    wirelessCarColor = *s->cur++;
    tourNumber = *s->cur++;
    tourRace = *s->cur++;
    s->Get32(customTourMinutes);
    for (int i = 0; i < 48; i++)
        tourFinishShown[i] = *s->cur++;
    for (int i = 0; i < 60; i++)
        carUnlockShown[i] = *s->cur++;
    for (int i = 0; i < 28; i++)
        courseUnlockShown[i] = *s->cur++;
    for (int i = 0; i < 10; i++)
        distancePrizeShown[i] = *s->cur++;
    tourBgmMenuNo = *s->cur++;
    singleRaceBgmMenuNo = *s->cur++;
    timeAttackBgmMenuNo = *s->cur++;
    wirelessBgmMenuNo = *s->cur++;
    query12Answered = *s->cur++;
    gameCompleted = *s->cur++;
    m15480 = *s->cur++;
    for (int i = 0; i < 48; i++)
        tourProgress[i] = *s->cur++;
    bonusUnlocked = *s->cur++;
    s->Get32((int &)distanceDriven);
    s->Get32(gamesPlayed);
    soundVolumeCh1 = *s->cur++;
    soundVolumeCh0 = *s->cur++;
    soundVolumeCh2 = *s->cur++;
    s->Get32(gamesWon);
    autoSave = *s->cur++;
    m15708 = *s->cur++;
    m15712 = *s->cur++;
    for (int i = 0; i < 8; i++)
        name[i] = *s->cur++;
    useMiles = *s->cur++;
    padLayout = *s->cur++;
    m15732 = *s->cur++;
    disc = *s->cur++;
    demo = *s->cur++;
    s->Get32(createdTickHigh);
    s->Get32(createdTickLow);
    s->Get32(createdId);
    s->cur = start + 0x3f00;
    customTourMinutes = 0;
    if (GetLanguage() == 6)
        useMiles = 1;
    else
        useMiles = 0;
    return 0;
}

/* @implements 0x01a758 us _ZN8Sequence15CReplaySaveData5Text1
   WHAT IT DOES: Returns the replay's title for the save dialog, in the console's language. */
const char *Sequence::CReplaySaveData::Text1()
{
    return g_replayTitleText[GetLanguage()];
}

/* @implements 0x01a788 us _ZN8Sequence15CReplaySaveData5Text2
   WHAT IT DOES: Returns the replay's description for the save dialog, in the console's
   language. */
const char *Sequence::CReplaySaveData::Text2()
{
    return g_saveDetailText[GetLanguage()];
}

/* @implements 0x01a7b8 us _ZN8Sequence15CReplaySaveData4Size
   WHAT IT DOES: Returns the bytes a replay writes: its version, its size and its data. */
int Sequence::CReplaySaveData::Size()
{
    return size + 5;
}

/* @draft 0x01a7c4 us _ZN8Sequence15CReplaySaveData4Save
   WHAT IT DOES: Writes the replay into the stream: its version byte, its size and its
   bytes.
   Remaining difference (2 words): retail reloads the size before storing the stream position
   after the size is written; here the two are in the other order. sched1 sees the two as
   independent with equal priority (4) and keeps insn order, where the cur store (from the
   last Put8) comes first; retail needs the size load earlier in the insn stream. */
int Sequence::CReplaySaveData::Save(CSaveStream *s)
{
    start = s->cur;
    s->Put8(104);
    s->Put32(size);
    int n = size;
    unsigned char *d = data;
    for (int i = 0; i < n; i++)
        *s->cur++ = *d++;
    return 0;
}

/* @implements 0x01a840 us _ZN8Sequence15CReplaySaveData4Load
   WHAT IT DOES: Reads a replay back from the stream into its buffer. Returns -1 if the version
   byte is not a replay's. */
int Sequence::CReplaySaveData::Load(CSaveStream *s)
{
    start = s->cur;
    version = s->Get8();
    if (version != 104)
        return -1;
    s->Get32(size);
    int n = size;
    unsigned char *d = data;
    for (int i = 0; i < n; i++)
        *d++ = *s->cur++;
    return 0;
}

/* @implements 0x01a900 us _ZN11MemoryStick9SucceededEv
   WHAT IT DOES: Returns whether the last request succeeded. */
int MemoryStick::Succeeded()
{
    return result == 0;
}

/* @implements 0x01a90c us _ZN11MemoryStick12WasCancelledEv
   WHAT IT DOES: Returns whether the last request was cancelled by the player. */
int MemoryStick::WasCancelled()
{
    return result == 1;
}

/* @implements 0x01a91c us _ZN11MemoryStick9StartSaveEb
   WHAT IT DOES: Starts saving the game: writes the saved game into a new stream and opens the
   save dialog (automatic, or letting the player confirm) with the game's texts, the player's
   name and distance driven (in miles on an English console) and the menu package's icons and
   picture.
   Each file index is its own variable, as in StartReplaySave: the table address is first loaded
   after the first index call, which gives retail's s1 for the table and s2 for
   "MainMenuSwg", and retail's string order in .rodata. */
void MemoryStick::StartSave(bool automatic)
{
    char detail[1024];

    if (GetLanguage() == 6)
        sprintf(detail, g_saveDetailText[GetLanguage()], g_gameSaveData.name, (int)(g_gameSaveData.distanceDriven / 1609.34f));
    else
        sprintf(detail, g_saveDetailText[GetLanguage()], g_gameSaveData.name, g_gameSaveData.distanceDriven / 1000);
    stream = new CSaveStream;
    stream->Allocate(0x4000);
    stream->AddItem(&g_gameSaveData);
    stream->WriteAll();
    g_saveDataDialog.InitRequest();
    unsigned char *buf = stream->buf;
    g_saveDataDialog.SetBuffer(buf, 0x4000, stream->TotalSize());
    g_saveDataDialog.SetTexts(g_gameSaveData.GameTitle(), g_gameSaveData.Text1(), detail);
    void *p, *q;
    p = g_menuPackage.FindFile("Icon0");
    int icon0 = FindFileIndex("Icon0", AddLanguageSuffix("MainMenuSwg"));
    g_saveDataDialog.SetIcon(p, g_fileTable[icon0].size);
    p = g_menuPackage.FindFile("Icon1");
    int icon1 = FindFileIndex("Icon1", AddLanguageSuffix("MainMenuSwg"));
    g_saveDataDialog.SetAnimatedIcon(p, g_fileTable[icon1].size);
    q = g_menuPackage.FindFile("Pic");
    int pic = FindFileIndex("Pic", AddLanguageSuffix("MainMenuSwg"));
    g_saveDataDialog.SetBackground(q, g_fileTable[pic].size);
    g_saveDataDialog.ClearBackgroundSound();
    if (automatic)
        g_saveDataDialog.PrepareAutoSave(0);
    else
        g_saveDataDialog.PrepareSave(0);
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01abf4 us _ZN11MemoryStick8StepSaveEv
   WHAT IT DOES: Runs the save dialog for a frame. When it has closed, records its result
   (no memory stick, or not enough space) and, after a successful save, marks the game saved
   and keeps a copy of what was saved. Returns whether the dialog has closed. */
int MemoryStick::StepSave()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110381:
        case (int)0x80110382:
            noStick = 1;
            break;
        case (int)0x80110383:
            full = 1;
            break;
        }
        if (Succeeded()) {
            g_gameSaveData.gameSaved = 1;
            g_savedGameCopy = g_gameSaveData;
            ClearStickInserted();
        }
        delete stream;
    }
    return r;
}

/* @implements 0x01ad04 us _ZN11MemoryStick9StartLoadEb
   WHAT IT DOES: Starts loading the game: prepares a new saved game object and stream and
   opens the load dialog (automatic, or letting the player confirm). */
void MemoryStick::StartLoad(bool automatic)
{
    game = new Sequence::CGameSaveData;
    stream = new CSaveStream;
    stream->Allocate(0x4000);
    stream->AddItem(game);
    g_saveDataDialog.InitRequest();
    g_saveDataDialog.SetBuffer(stream->buf, 0x4000, 0x4000);
    g_saveDataDialog.SetTexts(g_gameSaveData.GameTitle(), g_gameSaveData.Text1(), g_gameSaveData.Text2());
    g_saveDataDialog.SetIcon(0, 0);
    g_saveDataDialog.SetAnimatedIcon(0, 0);
    g_saveDataDialog.SetBackground(0, 0);
    if (automatic)
        g_saveDataDialog.PrepareAutoLoad(0);
    else
        g_saveDataDialog.PrepareLoad(0);
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01ae50 us _ZN11MemoryStick8StepLoadEv
   WHAT IT DOES: Runs the load dialog for a frame. When it has closed, records its result (no
   memory stick, or no saved game) and, if the load succeeded and the data is intact, makes it
   the game's state, keeps a copy and applies its settings; damaged data is reported as
   broken. Returns whether the dialog has closed. */
int MemoryStick::StepLoad()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110301:
        case (int)0x80110302:
            noStick = 1;
            break;
        case (int)0x80110306:
            break;
        case (int)0x80110307:
            missing = 1;
            break;
        }
        if (Succeeded()) {
            if (!stream->ReadAll()) {
                g_gameSaveData = *game;
                g_gameSaveData.gameSaved = 1;
                g_savedGameCopy = g_gameSaveData;
                g_gameSaveData.ApplySettings();
                ClearStickInserted();
            } else {
                broken = 1;
                result = 0x80110306;
            }
        }
        delete game;
        delete stream;
    }
    return r;
}

/* @implements 0x01afa8 us _ZN11MemoryStick15StartReplaySaveEv
   WHAT IT DOES: Starts saving a replay: writes it into a new stream and opens the save dialog
   on a list of 99 slots, with the replay's texts and the result menu's icons and picture.
   Each file index is its own variable: the table address is then first loaded after the
   first index call, so its live range is shorter than "ResultMenu"'s and local-alloc gives
   it s1 first (retail: table in s1, "ResultMenu" in s2). */
void MemoryStick::StartReplaySave()
{
    char *ld = g_sequence;
    void *p, *q;
    g_replaySaveData.data = replayData;
    g_replaySaveData.size = replaySize;
    stream = new CSaveStream;
    stream->Allocate(0x80000);
    stream->AddItem(&g_replaySaveData);
    stream->WriteAll();
    g_saveDataDialog.InitRequest();
    unsigned char *buf = stream->buf;
    g_saveDataDialog.SetBuffer(buf, 0x4000, stream->TotalSize());
    g_saveDataDialog.SetTexts(g_replaySaveData.GameTitle(), g_replaySaveData.Text1(), replayText);
    p = FindNamedData((CSequence *)ld, "RIcon0");
    int icon0 = FindFileIndex("RIcon0", AddLanguageSuffix("ResultMenu"));
    g_saveDataDialog.SetIcon(p, g_fileTable[icon0].size);
    p = FindNamedData((CSequence *)ld, "RIcon1");
    int icon1 = FindFileIndex("RIcon1", AddLanguageSuffix("ResultMenu"));
    g_saveDataDialog.SetAnimatedIcon(p, g_fileTable[icon1].size);
    q = FindNamedData((CSequence *)ld, "Pic");
    int pic = FindFileIndex("Pic", AddLanguageSuffix("ResultMenu"));
    g_saveDataDialog.SetBackground(q, g_fileTable[pic].size);
    g_saveDataDialog.ClearBackgroundSound();
    g_saveDataDialog.PrepareSaveList(100, 99);
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01b1ac us _ZN11MemoryStick14StepReplaySaveEv
   WHAT IT DOES: Runs the replay save dialog for a frame and, when it has closed, records its
   result. Returns whether the dialog has closed. */
int MemoryStick::StepReplaySave()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110381:
        case (int)0x80110382:
            noStick = 1;
            break;
        case (int)0x80110383:
            full = 1;
            break;
        }
        delete stream;
    }
    return r;
}

/* @implements 0x01b284 us _ZN11MemoryStick15StartReplayLoadEv
   WHAT IT DOES: Starts loading a replay into the given buffer: opens the load dialog on a list
   of 99 slots. */
void MemoryStick::StartReplayLoad()
{
    replay = new Sequence::CReplaySaveData;
    replay->data = replayData;
    replay->size = replaySize;
    stream = new CSaveStream;
    stream->Allocate(0x80000);
    stream->AddItem(replay);
    g_saveDataDialog.InitRequest();
    g_saveDataDialog.SetBuffer(stream->buf, 0x80000, 0x80000);
    g_saveDataDialog.SetTexts(g_replaySaveData.GameTitle(), g_replaySaveData.Text1(), g_replaySaveData.Text2());
    g_saveDataDialog.SetIcon(0, 0);
    g_saveDataDialog.SetAnimatedIcon(0, 0);
    g_saveDataDialog.SetBackground(0, 0);
    g_saveDataDialog.PrepareLoadList(100, 99);
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01b3b8 us _ZN11MemoryStick14StepReplayLoadEv
   WHAT IT DOES: Runs the replay load dialog for a frame. When it has closed, records its
   result and, if the replay is intact, its size; damaged data is reported as broken. Returns
   whether the dialog has closed. */
int MemoryStick::StepReplayLoad()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110301:
        case (int)0x80110302:
            noStick = 1;
            break;
        case (int)0x80110306:
            broken = 1;
            break;
        case (int)0x80110307:
            missing = 1;
            break;
        }
        if (Succeeded()) {
            if (!stream->ReadAll()) {
                loadedSize = replay->size;
            } else {
                broken = 1;
                result = 0x80110306;
            }
        }
        delete replay;
        delete stream;
    }
    return r;
}

/* @draft 0x01b4e8 us _ZN11MemoryStick14StartGhostSaveEi
   WHAT IT DOES: Starts saving a ghost to the given course's slot: writes it into a new stream
   and opens the save dialog with the ghost's texts and the result menu's icons and
   picture.
   Remaining difference (8 words): register allocation. Retail has the slot (+200) in s6 and
   the icon pointer p in s5; here local-alloc gives the slot s5 (it is set once and dies once in
   the one block, so it is local, with ld in s4 ahead of it) and global-alloc then gives p
   (set twice, so global) s6. Splitting p into one variable per icon makes them local and
   fixes the slot (s6) but then p takes s4 ahead of ld; retail's mix (ld s4, p s5, slot s6)
   needs the slot to be a global-alloc pseudo, and what makes it one is not found ('slot += 200;'
   at the top compiles identically: the add is folded into one set). */
void MemoryStick::StartGhostSave(int slot)
{
    char *ld = g_sequence;
    g_replaySaveData.data = replayData;
    g_replaySaveData.size = replaySize;
    stream = new CSaveStream;
    stream->Allocate(0x80000);
    stream->AddItem(&g_replaySaveData);
    stream->WriteAll();
    g_saveDataDialog.InitRequest();
    unsigned char *buf = stream->buf;
    g_saveDataDialog.SetBuffer(buf, 0x4000, stream->TotalSize());
    const char *title = g_replaySaveData.GameTitle();
    g_saveDataDialog.SetTexts(title, g_replaySavedataTitleText[GetLanguage()], replayText);
    void *p, *q;
    p = FindNamedData((CSequence *)ld, "GIcon0");
    int icon0 = FindFileIndex("GIcon0", AddLanguageSuffix("ResultMenu"));
    g_saveDataDialog.SetIcon(p, g_fileTable[icon0].size);
    p = FindNamedData((CSequence *)ld, "GIcon1");
    int icon1 = FindFileIndex("GIcon1", AddLanguageSuffix("ResultMenu"));
    g_saveDataDialog.SetAnimatedIcon(p, g_fileTable[icon1].size);
    q = FindNamedData((CSequence *)ld, "Pic");
    int pic = FindFileIndex("Pic", AddLanguageSuffix("ResultMenu"));
    g_saveDataDialog.SetBackground(q, g_fileTable[pic].size);
    g_saveDataDialog.PrepareSave(slot + 200);
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01b6fc us _ZN11MemoryStick13StepGhostSaveEv
   WHAT IT DOES: Runs the ghost save dialog for a frame and, when it has closed, records its
   result. Returns whether the dialog has closed. */
int MemoryStick::StepGhostSave()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110381:
        case (int)0x80110382:
            noStick = 1;
            break;
        case (int)0x80110383:
            full = 1;
            break;
        }
        delete stream;
    }
    return r;
}

/* @implements 0x01b7d4 us _ZN11MemoryStick14StartGhostLoadEi
   WHAT IT DOES: Starts loading the ghost of the given course into the given buffer, without a
   dialog. */
void MemoryStick::StartGhostLoad(int slot)
{
    replay = new Sequence::CReplaySaveData;
    replay->data = replayData;
    replay->size = replaySize;
    stream = new CSaveStream;
    stream->Allocate(0x80000);
    stream->AddItem(replay);
    g_saveDataDialog.InitRequest();
    g_saveDataDialog.SetBuffer(stream->buf, 0x80000, 0x80000);
    const char *title = g_replaySaveData.GameTitle();
    g_saveDataDialog.SetTexts(title, g_replaySavedataTitleText[GetLanguage()], g_replaySaveData.Text2());
    g_saveDataDialog.SetIcon(0, 0);
    g_saveDataDialog.SetAnimatedIcon(0, 0);
    g_saveDataDialog.SetBackground(0, 0);
    g_saveDataDialog.PrepareAutoLoad(slot + 200);
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01b91c us _ZN11MemoryStick13StepGhostLoadEv
   WHAT IT DOES: Runs the ghost load for a frame, like the replay load. Returns whether it has
   finished. */
int MemoryStick::StepGhostLoad()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110301:
        case (int)0x80110302:
            noStick = 1;
            break;
        case (int)0x80110306:
            broken = 1;
            break;
        case (int)0x80110307:
            missing = 1;
            break;
        }
        if (Succeeded()) {
            if (!stream->ReadAll()) {
                loadedSize = replay->size;
            } else {
                broken = 1;
                result = 0x80110306;
            }
        }
        delete replay;
        delete stream;
    }
    return r;
}

/* @implements 0x01ba4c us _ZN11MemoryStick19StartFreeSpaceQueryEv
   WHAT IT DOES: Starts asking the system how much space the memory stick has. */
void MemoryStick::StartFreeSpaceQuery()
{
    g_saveDataDialog.InitRequest();
    g_saveDataDialog.PrepareSizeQuery();
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01ba88 us _ZN11MemoryStick18StepFreeSpaceQueryEv
   WHAT IT DOES: Runs the space query for a frame and, when it has finished, records whether
   the memory stick is missing or unusable. Returns whether it has finished. */
int MemoryStick::StepFreeSpaceQuery()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110341:
        case (int)0x80110342:
            noStick = 1;
            break;
        case (int)0x80110343:
            break;
        case (int)0x80110344:
            break;
        case (int)0x80110345:
            break;
        case (int)0x80110346:
            break;
        case (int)0x80110347:
            missing = 1;
            break;
        }
    }
    return r;
}

/* @implements 0x01bb3c us _ZN11MemoryStick11StartVerifyEv
   WHAT IT DOES: Starts reading the saved game back without a dialog, to compare it with the
   game's state. */
void MemoryStick::StartVerify()
{
    game = new Sequence::CGameSaveData;
    stream = new CSaveStream;
    stream->Allocate(0x4000);
    stream->AddItem(game);
    g_saveDataDialog.InitRequest();
    g_saveDataDialog.SetBuffer(stream->buf, 0x4000, 0x4000);
    g_saveDataDialog.SetTexts(g_gameSaveData.GameTitle(), g_gameSaveData.Text1(), g_gameSaveData.Text2());
    g_saveDataDialog.SetIcon(0, 0);
    g_saveDataDialog.SetAnimatedIcon(0, 0);
    g_saveDataDialog.SetBackground(0, 0);
    g_saveDataDialog.PrepareAutoLoad(0);
    g_saveDataDialog.OpenDialog();
}

/* @implements 0x01bc5c us _ZN11MemoryStick10StepVerifyEv
   WHAT IT DOES: Runs that read for a frame. When it has finished, records its result and
   reports the saved game as broken if it is damaged or is not the game's own save (its time
   and random identity differ). Returns whether it has finished. */
int MemoryStick::StepVerify()
{
    int r = g_saveDataDialog.StepDialog();

    if (r) {
        g_saveDataDialog.OnDialogClosed();
        noStick = 0;
        full = 0;
        missing = 0;
        broken = 0;
        result = g_saveDataDialog.result;
        switch (result) {
        case (int)0x80110301:
        case (int)0x80110302:
            noStick = 1;
            break;
        case (int)0x80110306:
            break;
        case (int)0x80110307:
            missing = 1;
            break;
        }
        if (Succeeded()) {
            if (!stream->ReadAll()) {
                if (g_gameSaveData.createdTickHigh != game->createdTickHigh || g_gameSaveData.createdTickLow != game->createdTickLow
                    || g_gameSaveData.createdId != game->createdId)
                    broken = 1;
                else
                    ClearStickInserted();
            } else {
                broken = 1;
                result = 0x80110306;
            }
        }
        delete game;
        delete stream;
    }
    return r;
}

/* @implements 0x01bdc4 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, builds the saved game, its copy and the replay object. */

/* @implements 0x01be24 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x01be44 us _ZN8Sequence13CGameSaveDataaSERKS0_
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: Copies a saved game, all but its vtable pointer. The words at +12 and +16 are
   one array member, copied as a block: its +16 load then depends on its +12 store, while the
   int at +20 (another field) stays free of both, which gives retail's order. */

/* @implements 0x01c1dc us _ZN8Sequence13CGameSaveData4SizeEv
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: Returns the fixed number of bytes a saved game takes in a save. */
