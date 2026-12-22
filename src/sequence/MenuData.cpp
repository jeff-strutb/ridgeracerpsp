/* The menu settings objects (retail 0x076f98 to 0x07ab80): the base Select::CMenuData and the
   settings object of every menu, each with its constructors, destructors and Init, which sets
   the menu's id in the base word and resets the menu's own fields. The constructors run Init
   directly. Functions are in retail order, which is this file's definition order. */

extern "C" void *memset(void *, int, unsigned int);

/* The music text table: three lists of 40 text ids (titles, artists, and the third list),
   indexed by track number. */
struct MusicText {
    int title[40];
    int artist[40];
    int third[40];
};

/* The game database (src/system/DataBase.cpp): the part this file uses. */
namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
    void *vtable;
    unsigned int cols;
    unsigned int rows;
    int type;
    int offset;
    int colName;
    int *rowName;
};
}
extern DB::CDataBase g_carDataBase;
extern DB::CDataBase g_courseDataBase;
extern DB::CDataBase g_raceDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[];
extern "C" void *memcpy(void *d, const void *s, unsigned int n) throw();

/* A database row handle: the row's name, as the cell lookups take it. */
struct DbRow {
    char *name;
    int pad;
};

/* The row of a table named name (the table's own copy of the name), or none. */
static inline DbRow RowNamed(DB::CDataBase &db, const char *name)
{
    DbRow r;
    if (name)
        r.name = db.Lookup(name, 0, db.rowName, db.rows);
    else
        r.name = 0;
    return r;
}

/* A cell of a row, size bytes copied out through g_cellCopy, read as a byte, a short and a word. */
#define CELL(db, col, row, size) (memcpy(g_cellCopy, (db).Get(col, row, 0, 0), size), g_cellCopy)
#define CellByte(db, col, row, size) (*(unsigned char *)CELL(db, col, row, size))

/* The start menu's settings record: the tours, courses and cars of the game as the start
   menu shows them, read from the car, course and race tables. Indexes are the tables' own
   numbers (TourNum, SelectNum). */
struct StartMenuRecord {
    unsigned char tourRaces[48];        /* races in each tour */
    unsigned char tourQualifyCP[48];
    unsigned char tourCarLevel[48];     /* MyCar_Level */
    unsigned char tourCourse[48][10];   /* course SelectNum of each race (from 1) */
    unsigned char tourPrize[48];
    unsigned char tourPrizeType[48];
    unsigned char tourCount;
    unsigned char tourType[48];
    int tourSpare[48];                  /* cleared with the record, never filled or read */
    int courseLength[26];
    int courseSpare[26];                /* the same */
    int courseClassTime[8][26];         /* CLASS1TIME..CLASS7TIME in 1..7, times 1000 */
    unsigned char courseCount;
    unsigned char carClass[60];
    unsigned char carMaker[60];
    unsigned char carGrade[60];
    unsigned char carDriftType[60];
    int carTextId[60];
    int carMaxSpeed[60];
    int carPrizeTour[60];               /* the tour whose prize is the car */
    unsigned char carCount;
    char *courseRow[26];
    unsigned char minQualifyCP[3];      /* lowest QualifyCP of tour types 2, 3 and 4 */
};

extern "C" void ClearStartMenuRecord(StartMenuRecord *s);

namespace Select {

struct CMenuData {
    CMenuData();
    virtual ~CMenuData();
    virtual void Init() = 0;
    int Type() const;
    int type; /* the menu id */
};
struct CTextureMenuData : CMenuData {
    CTextureMenuData();
    ~CTextureMenuData();
    void Init();
    int texture;
};
struct CCarObjMenuData : CMenuData {
    CCarObjMenuData();
    ~CCarObjMenuData();
    void Init();
    int model;
    int clut;
    int texture;
    int cameraPlace;
    int reflection;
};
struct CCarGetObjMenuData : CMenuData {
    CCarGetObjMenuData();
    ~CCarGetObjMenuData();
    void Init();
    int file[16][5];
};
struct CCarGetNumberMenuData : CMenuData {
    CCarGetNumberMenuData();
    ~CCarGetNumberMenuData();
    void Init();
    int car[5];
    int count;
};
struct CSaveMenuData : CMenuData {
    CSaveMenuData();
    ~CSaveMenuData();
    void Init();
    bool dataPresent;
    bool stickInserted;
};
struct CGhostSaveMenuData : CMenuData {
    CGhostSaveMenuData();
    ~CGhostSaveMenuData();
    void Init();
    bool unusedFlag8;
    bool unusedFlag9;
    int unusedWord12;
};
struct CSoundMenuData : CMenuData {
    CSoundMenuData();
    ~CSoundMenuData();
    void Init();
    bool unusedFlag8;
    int unusedWord12;
    int unusedWord16;
    int unusedWord20;
    int unusedWord24;
};
struct CBestTimeData : CMenuData {
    CBestTimeData();
    ~CBestTimeData();
    void Init();
    char table[0xd200];
};
struct CMainMenuSetData : CMenuData {
    CMainMenuSetData();
    ~CMainMenuSetData();
    void Init();
    int tourProgress[12]; /* one byte per tour (48), cleared as 12 words */
    bool bonusUnlocked;
    float distanceMiles;
    int gamesPlayed;
};
struct CMainMenuSetData2 : CMainMenuSetData {
    CMainMenuSetData2();
    ~CMainMenuSetData2();
    void Init();
    void ApplyTourProgress(StartMenuRecord *d);
    bool carUnlocked[60];
    bool courseUnlocked[26];
    bool type3PrizeWon[8];
    bool type4PrizeWon[5];
    int cp;
};
struct CRaceResultData : CMenuData {
    CRaceResultData();
    ~CRaceResultData();
    void Init();
    int place;
    int car;
    int course;
    int tour;
    int race;
    int times[14];
    int record;
    int bestLap;
    bool newRecord;
    char text[16];
    int tourOutcome;
    int customTourMinutes;
    int customTourRaces;
    int spare;
};
struct CWirelessLanSwitchData : CMenuData {
    CWirelessLanSwitchData();
    ~CWirelessLanSwitchData();
    void Init();
    bool linkUsable;
};
struct CWirelessRaceOpenData : CMenuData {
    CWirelessRaceOpenData();
    ~CWirelessRaceOpenData();
    void Init();
    int rank;
    int group;
    int color;
};
struct CWirelessRaceOpenOpponentData : CMenuData {
    CWirelessRaceOpenOpponentData();
    ~CWirelessRaceOpenOpponentData();
    void Init();
    int unusedWord8;
    int unusedWord12;
    int unusedWord16;
    int unusedWord20;
};
struct CWirelessRaceEntryListData : CMenuData {
    CWirelessRaceEntryListData();
    ~CWirelessRaceEntryListData();
    void Init();
    int count;
    char names[64]; /* eight names of eight characters */
    int consoleStats[24]; /* the games, win percentage and car of each of the eight consoles */
};
struct CWirelessRaceListData : CMenuData {
    CWirelessRaceListData();
    ~CWirelessRaceListData();
    void Init();
    int count;
    int names;
    int car;
    int pct;
    int games;
    int rank;
    int group;
    int color;
};
struct CWirelessRacePermData : CMenuData {
    CWirelessRacePermData();
    ~CWirelessRacePermData();
    void Init();
    bool permitted;
};
struct CWirelessRaceEntryInfoData : CMenuData {
    CWirelessRaceEntryInfoData();
    ~CWirelessRaceEntryInfoData();
    void Init();
    bool sessionClosed;
};
struct CWirelessRaceEntryData : CMenuData {
    CWirelessRaceEntryData();
    ~CWirelessRaceEntryData();
    void Init();
    int index;
};
struct CWirelessOpponentListData : CMenuData {
    CWirelessOpponentListData();
    ~CWirelessOpponentListData();
    void Init();
    int unusedWord8;
    int unusedWord12;
    int unusedWord16;
    int unusedWord20;
    int unusedWord24;
    int unusedWord28;
};
/* One wireless race result row (RankLine in the wireless battle job): the place, then the six words
   of the car, the gap to the winner, a flag and the name. */
struct WirelessResult {
    unsigned int rank;
    int rest[6];
};
struct CWirelessRaceResultData : CMenuData {
    CWirelessRaceResultData();
    ~CWirelessRaceResultData();
    void Init();
    void SortRows();
    int count;
    WirelessResult row[8];
};
struct CMainMenuData : CMenuData {
    CMainMenuData();
    ~CMainMenuData();
    void Init();
    int mode;
    int car;
    int course;
    int carColor;
    int tour;
    int race;
    int customCourse[10];
    int customCourseRest[14];
    char customTourState[56];
    bool carUnlockShown[60];
    bool courseUnlockShown[26];
    bool distancePrizeShown[10];
    int startPage;
    int bgmMenuNo;
    bool query12Answered;
    bool gameCompleted;
    bool showGhost;
    bool nitroEndless;
};
struct COptionMenuData : CMenuData {
    COptionMenuData();
    ~COptionMenuData();
    void Init();
    int soundVolumeCh1;
    int soundVolumeCh0;
    int soundVolumeCh2;
    int gamesPlayed;
    int gamesWon;
    bool autoSave;
    bool titleMenuFlag;
    bool saved15712;
    bool playerName0;
    bool playerName1;
    bool playerName2;
    bool playerName3;
    bool playerName4;
    bool playerName5;
    bool playerName6;
    bool playerName7;
    char playerText1[18];
    char playerText2[18];
    bool useMiles;
    int padLayout;
    int query11Answer;
    int bodyColour[60];
};
struct CMusicPlayerData : CMenuData {
    CMusicPlayerData();
    ~CMusicPlayerData();
    void Init();
    int disc;
    int track;
};
struct CPauseMenuData : CMenuData {
    CPauseMenuData();
    ~CPauseMenuData();
    void Init();
    int answer;
    int passedWord12;
    bool unusedFlag16;
    int role;
};
struct CResultMenuData : CMenuData {
    CResultMenuData();
    ~CResultMenuData();
    void Init();
    bool isClient;
    int mode;
    bool useMiles;
    bool finished;
    bool ghostSavable;
};
struct CStartMenuData : CMenuData {
    CStartMenuData();
    ~CStartMenuData();
    void Init();
    int notice;
    bool titleMenuFlag;
};
}


/* the size of a cell of the given type */
static inline int CellSize(int type) { return s_cellSize[type]; }

/* A cell of a row copied out through g_cellCopy, its size read after the lookup and kept in size
   for the cells of the same type that follow. */
#define MDT01_CELL(cell, find, size, type)                                      \
    ((cell) = (find), memcpy(g_cellCopy, (cell), (size) = CellSize(type)), g_cellCopy)

static inline char *FindCell(DB::CDataBase &db, const char *col, const char *row)
{
    return db.Get(col, row, 0, 0);
}

static inline short ReadShort(DB::CDataBase &db, const char *col, const char *row, int size)
{
    memcpy(g_cellCopy, db.Get(col, row, 0, 0), size);
    return *(short *)g_cellCopy;
}

static inline unsigned char ReadByte(DB::CDataBase &db, const char *col, const char *row, int size)
{
    memcpy(g_cellCopy, db.Get(col, row, 0, 0), size);
    return *(unsigned char *)g_cellCopy;
}

/* @implements 0x076f98 us LoadStartMenuRecord
   WHAT IT DOES: Fills the start menu's settings record from the game tables: each car's class,
   maker, grade, drift type, text id and top speed (car table, by SelectNum); each course's
   length, class times and row (course table, by SelectNum); and for each race of sequence 4
   or 5 its tour's race count, QualifyCP, car level, prize, the course of each race and the
   tour's type, keeping the lowest QualifyCP of tour types 2 to 4 (race table). Then marks
   which tour awards each car: prize type 1 names the car, prize type 2 a maker and grade.
   HOW: every row of each table by index; each cell copied through g_cellCopy
   WAITS: no
   entry: the record; reads g_carDataBase, g_courseDataBase, g_raceDataBase; exit: the record filled
   Settled from the listing: the three row handles are separate function-scope locals (retail
   slots 0/16/32; block-scope ones share one slot); the nested course row is the by-value return
   of RowNamed (temp at 64 copied to 48); byte stores are written `dst = Cell(...)` so the
   destination address is computed before the cell read's calls and combine (which never merges
   across a call) leaves the field-offset split `addiu base,2000; sb 5(base)`; the cell size is a
   variable read after the first Get (the const load is not reused across calls); each loop's
   count reset follows its bound read (it fills the blez delay slot); the tour type test is an
   if/else chain with the minimum read into an int first (lbu before the call, signed slt).
   The award code is unsigned (srl for the halving), the car bound is read once before the inner
   loop (which is counted down).
   The word and short cells of a car are read before their place in the record is worked out
   (retail shifts the car number after the copy of SelectTextID); a course's length is the other
   way round (the course number is shifted before the Get of SelectLength). Where a size is read
   and kept, it is read after the Get, as the last argument of the copy. The test for sequence 4
   or 5 goes into a bool first: tested in the if itself, cse carries the g_cellCopy address of the
   test into the tour's block, where retail has one of its own.
   The size comes from an inline taking the cell type: its index is worked out beside the table's
   address, which lives long enough to be moved out of the race loop. The course cell and its size
   have variables of their own, not those of the sequence number. The reads by inline functions
   load the row name into a register of its own, so it reaches a2 after the addresses. */
extern "C" void LoadStartMenuRecord(StartMenuRecord *s)
{
    int i;
    DbRow car, course, race;

    ClearStartMenuRecord(s);
    int cars = g_carDataBase.rows;
    s->carCount = 0;
    for (i = 0; i < cars; i++) {
        char *name = g_carDataBase.Lookup(0, i, g_carDataBase.rowName, g_carDataBase.rows);
        if (name)
            car.name = g_carDataBase.Lookup(name, 0, g_carDataBase.rowName, g_carDataBase.rows);
        else
            car.name = 0;
        char *cell = g_carDataBase.Get("SelectNum", car.name, 0, 0);
        int n = CellSize(1);
        memcpy(g_cellCopy, cell, n);
        int k = g_cellCopy[0];
        s->carClass[k] = CellByte(g_carDataBase, "Class", car.name, n);
        s->carMaker[k] = CellByte(g_carDataBase, "SelectMaker", car.name, n);
        s->carGrade[k] = CellByte(g_carDataBase, "Grade", car.name, n);
        s->carDriftType[k] = CellByte(g_carDataBase, "DriftType", car.name, n);
        int textId = *(int *)MDT01_CELL(cell, g_carDataBase.Get("SelectTextID", car.name, 0, 0), n, 3);
        s->carTextId[k] = textId;
        int maxSpeed = *(short *)MDT01_CELL(cell, g_carDataBase.Get("SelectMaxSpeed", car.name, 0, 0), n, 2);
        s->carMaxSpeed[k] = maxSpeed;
        if (s->carCount < k)
            s->carCount = k;
    }
    s->carCount++;

    int courses = g_courseDataBase.rows;
    s->courseCount = 0;
    for (i = 0; i < courses; i++) {
        char *name = g_courseDataBase.Lookup(0, i, g_courseDataBase.rowName, g_courseDataBase.rows);
        if (name)
            course.name = g_courseDataBase.Lookup(name, 0, g_courseDataBase.rowName, g_courseDataBase.rows);
        else
            course.name = 0;
        char *cell = FindCell(g_courseDataBase, "SelectNum", course.name);
        memcpy(g_cellCopy, cell, CellSize(1));
        int k = g_cellCopy[0];
        int n;
        s->courseLength[k] = *(short *)MDT01_CELL(cell, g_courseDataBase.Get("SelectLength", course.name, 0, 0), n, 2);
        if (s->courseCount < k)
            s->courseCount = k;
        s->courseClassTime[1][k] = ReadShort(g_courseDataBase, "CLASS1TIME", course.name, n) * 1000;
        s->courseClassTime[2][k] = ReadShort(g_courseDataBase, "CLASS2TIME", course.name, n) * 1000;
        s->courseClassTime[3][k] = ReadShort(g_courseDataBase, "CLASS3TIME", course.name, n) * 1000;
        s->courseClassTime[4][k] = ReadShort(g_courseDataBase, "CLASS4TIME", course.name, n) * 1000;
        s->courseClassTime[5][k] = ReadShort(g_courseDataBase, "CLASS5TIME", course.name, n) * 1000;
        s->courseClassTime[6][k] = ReadShort(g_courseDataBase, "CLASS6TIME", course.name, n) * 1000;
        s->courseClassTime[7][k] = ReadShort(g_courseDataBase, "CLASS7TIME", course.name, n) * 1000;
        s->courseRow[k] = course.name;
    }
    s->courseCount++;

    s->minQualifyCP[0] = 255;
    s->minQualifyCP[1] = 255;
    s->minQualifyCP[2] = 255;
    int lastTour = 0;
    int raceInTour = 0;
    int races = g_raceDataBase.rows;
    s->tourCount = 0;
    for (i = 0; i < races; i++) {
        char *name = g_raceDataBase.Lookup(0, i, g_raceDataBase.rowName, g_raceDataBase.rows);
        if (name)
            race.name = g_raceDataBase.Lookup(name, 0, g_raceDataBase.rowName, g_raceDataBase.rows);
        else
            race.name = 0;
        const char *key = "SequenceNumber";
        char *cell = FindCell(g_raceDataBase, key, race.name);
        int n = CellSize(1);
        memcpy(g_cellCopy, cell, n);
        bool tourRace = g_cellCopy[0] == 4 || ReadByte(g_raceDataBase, key, race.name, n) == 5;
        if (tourRace) {
            int tour = ReadByte(g_raceDataBase, "TourNum", race.name, n);
            s->tourRaces[tour]++;
            s->tourQualifyCP[tour] = ReadByte(g_raceDataBase, "QualifyCP", race.name, n);
            s->tourCarLevel[tour] = ReadByte(g_raceDataBase, "MyCar_Level", race.name, n);
            s->tourPrizeType[tour] = ReadByte(g_raceDataBase, "PrizeType", race.name, n);
            s->tourPrize[tour] = ReadByte(g_raceDataBase, "Prize", race.name, n);
            if (lastTour != tour) {
                raceInTour = 0;
                lastTour = tour;
            }
            raceInTour++;
            if (s->tourCount < tour)
                s->tourCount = tour;
            int size;
            char *courseCell;
            s->tourCourse[tour][raceInTour] = *(unsigned char *)MDT01_CELL(courseCell,
                g_courseDataBase.Get("SelectNum",
                    RowNamed(g_courseDataBase, g_raceDataBase.Get("CourseNumber", race.name, 0, 0)).name, 0, 0),
                size, 1);
            int type = s->tourType[tour] = ReadByte(g_raceDataBase, "TourType", race.name, size);
            if (type == 2) {
                int m = s->minQualifyCP[0];
                if (ReadByte(g_raceDataBase, "QualifyCP", race.name, size) < m)
                    s->minQualifyCP[0] = ReadByte(g_raceDataBase, "QualifyCP", race.name, size);
            } else if (type == 3) {
                int m = s->minQualifyCP[1];
                if (ReadByte(g_raceDataBase, "QualifyCP", race.name, size) < m)
                    s->minQualifyCP[1] = ReadByte(g_raceDataBase, "QualifyCP", race.name, size);
            } else if (type == 4) {
                int m = s->minQualifyCP[2];
                if (ReadByte(g_raceDataBase, "QualifyCP", race.name, size) < m)
                    s->minQualifyCP[2] = ReadByte(g_raceDataBase, "QualifyCP", race.name, size);
            }
        }
    }
    s->tourCount++;

    for (i = 0; i < s->tourCount; i++) {
        if (s->tourPrizeType[i] == 1) {
            s->carPrizeTour[s->tourPrize[i]] = i;
        } else if (s->tourPrizeType[i] == 2) {
            unsigned int code = s->tourPrize[i] + 1;
            unsigned int maker = code / 2;
            unsigned int grade = code - maker * 2 + 1;
            int end = s->carCount - 4;
            for (int j = 1; j < end; j++) {
                if (maker == s->carMaker[j] && grade == s->carGrade[j])
                    s->carPrizeTour[j] = i;
            }
        }
    }
}

extern "C" {

/* @implements 0x077b0c us MusicTrackNumber
   WHAT IT DOES: Maps a disc (1 to 5) and a track on it (1 to 7) to a track number: tracks 1 to
   6 of disc n are 6(n-1)+1 to 6n, track 7 of disc n is 30+n. Disc 6 gives 255; anything else
   gives 0. */
int MusicTrackNumber(MusicText *t, int disc, int track)
{
    if (disc == 7)
        return 0;
    if (disc == 6)
        return 255;
    switch (disc) {
    case 1:
        switch (track) {
        case 1:
            return 1;
        case 2:
            return 2;
        case 3:
            return 3;
        case 4:
            return 4;
        case 5:
            return 5;
        case 6:
            return 6;
        case 7:
            return 31;
        }
        break;
    case 2:
        switch (track) {
        case 1:
            return 7;
        case 2:
            return 8;
        case 3:
            return 9;
        case 4:
            return 10;
        case 5:
            return 11;
        case 6:
            return 12;
        case 7:
            return 32;
        }
        break;
    case 3:
        switch (track) {
        case 1:
            return 13;
        case 2:
            return 14;
        case 3:
            return 15;
        case 4:
            return 16;
        case 5:
            return 17;
        case 6:
            return 18;
        case 7:
            return 33;
        }
        break;
    case 4:
        switch (track) {
        case 1:
            return 19;
        case 2:
            return 20;
        case 3:
            return 21;
        case 4:
            return 22;
        case 5:
            return 23;
        case 6:
            return 24;
        case 7:
            return 34;
        }
        break;
    case 5:
        switch (track) {
        case 1:
            return 25;
        case 2:
            return 26;
        case 3:
            return 27;
        case 4:
            return 28;
        case 5:
            return 29;
        case 6:
            return 30;
        case 7:
            return 35;
        }
        break;
    }
    return 0;
}

/* @implements 0x077d38 us RaceMusicMenuForCourse
   WHAT IT DOES: Maps a track number (1 to 48) to its slot in a repeating order of twelve:
   7, 9, 4, 10, 3, 5, 8, 11, 2, 6, 1, 12; 0 for anything else. */
int RaceMusicMenuForCourse(MusicText *t, int n)
{
    switch (n) {
    case 11: case 23: case 35: case 47:
        return 1;
    default:
        return 0;
    case 1: case 13: case 25: case 37:
        return 7;
    case 2: case 14: case 26: case 38:
        return 9;
    case 3: case 15: case 27: case 39:
        return 4;
    case 4: case 16: case 28: case 40:
        return 10;
    case 5: case 17: case 29: case 41:
        return 3;
    case 6: case 18: case 30: case 42:
        return 5;
    case 7: case 19: case 31: case 43:
        return 8;
    case 8: case 20: case 32: case 44:
        return 11;
    case 9: case 21: case 33: case 45:
        return 2;
    case 10: case 22: case 34: case 46:
        return 6;
    case 12: case 24: case 36: case 48:
        return 12;
    }
}

/* @implements 0x077dc4 us MusicMenuTextId
   WHAT IT DOES: Returns the text id of entry n of the 0x01036e10 text block. */
int MusicMenuTextId(MusicText *t, int n)
{
    return n + 0x01036e10;
}

/* @implements 0x077dd4 us MusicDiscNameTextId
   WHAT IT DOES: Returns the text id of entry n of the 0x01038198 text block. */
int MusicDiscNameTextId(MusicText *t, int n)
{
    return n + 0x01038198;
}

/* @implements 0x077de4 us MusicTrackTextId
   WHAT IT DOES: Returns the text id of a disc's track from list which (0 titles, 1 artists, 2
   the third list); 0 for any other list. */
int MusicTrackTextId(MusicText *t, int disc, int track, int which)
{
    switch (which) {
    case 0:
        return t->title[MusicTrackNumber(t, disc, track)];
    case 1:
        return t->artist[MusicTrackNumber(t, disc, track)];
    case 2:
        return t->third[MusicTrackNumber(t, disc, track)];
    }
    return 0;
}

/* @implements 0x077e74 us MusicTextEntry
   WHAT IT DOES: Returns entry n of list which (0 titles, 1 artists, 2 the third list); 0 for
   any other list. */
int MusicTextEntry(MusicText *t, int n, int which)
{
    switch (which) {
    case 0:
        return t->title[n];
    case 1:
        return t->artist[n];
    case 2:
        return t->third[n];
    }
    return 0;
}

/* @implements 0x077ecc us FillMusicTextTable
   WHAT IT DOES: Fills the music text table: clears all three lists, numbers titles 1 to 35 and
   third-list entries 1 to 30 from their text blocks (31 to 35 share one id), numbers artists 1
   to 6 and sets the rest of the artists one by one. */
void FillMusicTextTable(MusicText *t)
{
    int i;

    for (i = 0; i < 40; i++) {
        t->title[i] = 0;
        t->artist[i] = 0;
        t->third[i] = 0;
    }
    for (i = 1; i < 36; i++)
        t->title[i] = i + 0x010371ff;
    for (i = 1; i < 31; i++)
        t->third[i] = i + 0x06f95eb0;
    for (; i < 36; i++)
        t->third[i] = 0x06f95edb;
    for (i = 1; i < 7; i++)
        t->artist[i] = i + 0x010375e0;
    t->artist[7] = 0x010375e3;
    t->artist[8] = 0x010375e6;
    t->artist[9] = 0x010375e7;
    t->artist[10] = 0x010375e8;
    t->artist[11] = 0x010375e9;
    t->artist[12] = 0x010375ea;
    t->artist[13] = 0x010375e1;
    t->artist[14] = 0x010375e1;
    t->artist[15] = 0x010375e2;
    t->artist[16] = 0x010375e5;
    t->artist[17] = 0x010375e8;
    t->artist[18] = 0x010375e9;
    t->artist[19] = 0x010375ef;
    t->artist[20] = 0x010375f0;
    t->artist[21] = 0x010375f1;
    t->artist[22] = 0x010375f2;
    t->artist[23] = 0x010375f3;
    t->artist[24] = 0x010375f3;
    t->artist[25] = 0x010375f3;
    t->artist[26] = 0x010375f3;
    t->artist[27] = 0x010375f3;
    t->artist[28] = 0x010375f4;
    t->artist[29] = 0x010375f4;
    t->artist[30] = 0x010375f4;
}

}


namespace Select {

/* @implements 0x078078 us _ZN6Select9CMenuDataC2Ev
   WHAT IT DOES: Base object constructor: sets the vtable. */
/* @implements 0x078088 us _ZN6Select9CMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CMenuData::CMenuData()
{
}

/* @implements 0x078098 us _ZN6Select9CMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable. */
/* @implements 0x0780a8 us _ZN6Select9CMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x0780b8 us _ZN6Select9CMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CMenuData::~CMenuData()
{
}

/* @implements 0x0780e0 us _ZNK6Select9CMenuData4TypeEv
   WHAT IT DOES: Returns the menu id kept in the base word. */
int CMenuData::Type() const
{
    return type;
}

/* @implements 0x0780e8 us _ZN6Select16CTextureMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the texture menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07813c us _ZN6Select16CTextureMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CTextureMenuData::CTextureMenuData()
{
    Init();
}

/* @implements 0x078190 us _ZN6Select16CTextureMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x0781b8 us _ZN6Select16CTextureMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x0781e0 us _ZN6Select16CTextureMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CTextureMenuData::~CTextureMenuData()
{
}

/* @implements 0x078218 us _ZN6Select16CTextureMenuData4InitEv
   WHAT IT DOES: Sets the menu id (4) and clears the word at +8. */
void CTextureMenuData::Init()
{
    type = 4;
    texture = 0;
}

/* @implements 0x078228 us _ZN6Select15CCarObjMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the car model menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07827c us _ZN6Select15CCarObjMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CCarObjMenuData::CCarObjMenuData()
{
    Init();
}

/* @implements 0x0782d0 us _ZN6Select15CCarObjMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x0782f8 us _ZN6Select15CCarObjMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x078320 us _ZN6Select15CCarObjMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CCarObjMenuData::~CCarObjMenuData()
{
}

/* @implements 0x078358 us _ZN6Select15CCarObjMenuData4InitEv
   WHAT IT DOES: Sets the menu id (20) and clears the five words after it. */
void CCarObjMenuData::Init()
{
    type = 20;
    model = 0;
    clut = 0;
    texture = 0;
    cameraPlace = 0;
    reflection = 0;
}

/* @implements 0x078378 us _ZN6Select18CCarGetObjMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the car award menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x0783cc us _ZN6Select18CCarGetObjMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CCarGetObjMenuData::CCarGetObjMenuData()
{
    Init();
}

/* @implements 0x078420 us _ZN6Select18CCarGetObjMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x078448 us _ZN6Select18CCarGetObjMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x078470 us _ZN6Select18CCarGetObjMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CCarGetObjMenuData::~CCarGetObjMenuData()
{
}

/* @implements 0x0784a8 us _ZN6Select18CCarGetObjMenuData4InitEv
   WHAT IT DOES: Sets the menu id (26) and clears the 16 rows of five words. */
void CCarGetObjMenuData::Init()
{
    int i;

    type = 26;
    for (i = 0; i < 5; i++) {
        file[0][i] = 0;
        file[1][i] = 0;
        file[2][i] = 0;
        file[3][i] = 0;
        file[4][i] = 0;
        file[5][i] = 0;
        file[6][i] = 0;
        file[7][i] = 0;
        file[8][i] = 0;
        file[9][i] = 0;
        file[10][i] = 0;
        file[11][i] = 0;
        file[12][i] = 0;
        file[13][i] = 0;
        file[14][i] = 0;
        file[15][i] = 0;
    }
}

/* @implements 0x078508 us _ZN6Select21CCarGetNumberMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the car award count menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07855c us _ZN6Select21CCarGetNumberMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CCarGetNumberMenuData::CCarGetNumberMenuData()
{
    Init();
}

/* @implements 0x0785b0 us _ZN6Select21CCarGetNumberMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x0785d8 us _ZN6Select21CCarGetNumberMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x078600 us _ZN6Select21CCarGetNumberMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CCarGetNumberMenuData::~CCarGetNumberMenuData()
{
}

/* @implements 0x078638 us _ZN6Select21CCarGetNumberMenuData4InitEv
   WHAT IT DOES: Sets the menu id (27) and clears the five words at +8 and the word at +28. */
void CCarGetNumberMenuData::Init()
{
    int i;

    type = 27;
    count = 0;
    for (i = 0; i < 5; i++)
        car[i] = 0;
}

/* @implements 0x078664 us _ZN6Select13CSaveMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the save menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x0786b8 us _ZN6Select13CSaveMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CSaveMenuData::CSaveMenuData()
{
    Init();
}

/* @implements 0x07870c us _ZN6Select13CSaveMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x078734 us _ZN6Select13CSaveMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07875c us _ZN6Select13CSaveMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CSaveMenuData::~CSaveMenuData()
{
}

/* @implements 0x078794 us _ZN6Select13CSaveMenuData4InitEv
   WHAT IT DOES: Sets the menu id (11) and clears both flags. */
void CSaveMenuData::Init()
{
    type = 11;
    dataPresent = 0;
    stickInserted = 0;
}

/* @implements 0x0787a8 us _ZN6Select18CGhostSaveMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the ghost save menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x0787fc us _ZN6Select18CGhostSaveMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CGhostSaveMenuData::CGhostSaveMenuData()
{
    Init();
}

/* @implements 0x078850 us _ZN6Select18CGhostSaveMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x078878 us _ZN6Select18CGhostSaveMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x0788a0 us _ZN6Select18CGhostSaveMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CGhostSaveMenuData::~CGhostSaveMenuData()
{
}

/* @implements 0x0788d8 us _ZN6Select18CGhostSaveMenuData4InitEv
   WHAT IT DOES: Sets the menu id (12), clears both flags and sets the word at +12 to 1. */
void CGhostSaveMenuData::Init()
{
    type = 12;
    unusedFlag8 = 0;
    unusedFlag9 = 0;
    unusedWord12 = 1;
}

/* @implements 0x0788f4 us _ZN6Select14CSoundMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the sound menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x078948 us _ZN6Select14CSoundMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CSoundMenuData::CSoundMenuData()
{
    Init();
}

/* @implements 0x07899c us _ZN6Select14CSoundMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x0789c4 us _ZN6Select14CSoundMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x0789ec us _ZN6Select14CSoundMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CSoundMenuData::~CSoundMenuData()
{
}

/* @implements 0x078a24 us _ZN6Select14CSoundMenuData4InitEv
   WHAT IT DOES: Sets the menu id (2), clears the flag, sets the word at +12 to 1 and clears the three after it. */
void CSoundMenuData::Init()
{
    unusedWord12 = 1;
    type = 2;
    unusedWord20 = 0;
    unusedWord24 = 0;
    unusedFlag8 = 0;
    unusedWord16 = 0;
}

/* @implements 0x078a48 us _ZN6Select13CBestTimeDataC2Ev
   WHAT IT DOES: Base object constructor of the best time table settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x078a9c us _ZN6Select13CBestTimeDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CBestTimeData::CBestTimeData()
{
    Init();
}

/* @implements 0x078af0 us _ZN6Select13CBestTimeDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x078b18 us _ZN6Select13CBestTimeDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x078b40 us _ZN6Select13CBestTimeDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CBestTimeData::~CBestTimeData()
{
}

/* @implements 0x078b78 us _ZN6Select13CBestTimeData4InitEv
   WHAT IT DOES: Sets the menu id (17) and clears the 0xd200-byte table. */
void CBestTimeData::Init()
{
    type = 17;
    memset(table, 0, sizeof table);
}

/* @implements 0x078ba4 us _ZN6Select16CMainMenuSetDataC2Ev
   WHAT IT DOES: Base object constructor of the main menu set-up settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x078bf8 us _ZN6Select16CMainMenuSetDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CMainMenuSetData::CMainMenuSetData()
{
    Init();
}

/* @implements 0x078c4c us _ZN6Select16CMainMenuSetDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x078c74 us _ZN6Select16CMainMenuSetDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x078c9c us _ZN6Select16CMainMenuSetDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CMainMenuSetData::~CMainMenuSetData()
{
}

/* @implements 0x078cd4 us _ZN6Select16CMainMenuSetData4InitEv
   WHAT IT DOES: Sets the menu id (19) and clears every field. */
void CMainMenuSetData::Init()
{
    type = 19;
    tourProgress[0] = 0;
    tourProgress[1] = 0;
    tourProgress[2] = 0;
    tourProgress[3] = 0;
    tourProgress[4] = 0;
    tourProgress[5] = 0;
    tourProgress[6] = 0;
    tourProgress[7] = 0;
    tourProgress[8] = 0;
    tourProgress[9] = 0;
    tourProgress[10] = 0;
    tourProgress[11] = 0;
    distanceMiles = 0;
    gamesPlayed = 0;
    bonusUnlocked = 0;
}

/* @implements 0x078d1c us _ZN6Select17CMainMenuSetData2C2Ev
   WHAT IT DOES: Base object constructor of the second main menu set-up settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x078d70 us _ZN6Select17CMainMenuSetData2C1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CMainMenuSetData2::CMainMenuSetData2()
{
    Init();
}

/* @implements 0x078dc4 us _ZN6Select17CMainMenuSetData2D2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x078dec us _ZN6Select17CMainMenuSetData2D1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x078e14 us _ZN6Select17CMainMenuSetData2D0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CMainMenuSetData2::~CMainMenuSetData2()
{
}

/* @implements 0x078e4c us _ZN6Select17CMainMenuSetData24InitEv
   WHAT IT DOES: Sets the menu id (19), clears the base settings and every flag table, then sets
   the flags at +69 to +71 and every other flag from +129 to +139. */
void CMainMenuSetData2::Init()
{
    tourProgress[0] = 0;
    tourProgress[1] = 0;
    tourProgress[2] = 0;
    tourProgress[3] = 0;
    tourProgress[4] = 0;
    tourProgress[5] = 0;
    tourProgress[6] = 0;
    tourProgress[7] = 0;
    tourProgress[8] = 0;
    tourProgress[9] = 0;
    tourProgress[10] = 0;
    tourProgress[11] = 0;
    type = 19;
    int i;
    for (i = 0; i < 60; i++)
        carUnlocked[i] = 0;
    carUnlocked[1] = 1;
    carUnlocked[3] = 1;
    carUnlocked[2] = 1;
    for (i = 0; i < 26; i++)
        courseUnlocked[i] = 0;
    courseUnlocked[1] = 1;
    courseUnlocked[3] = 1;
    courseUnlocked[5] = 1;
    courseUnlocked[7] = 1;
    courseUnlocked[9] = 1;
    courseUnlocked[11] = 1;
    for (i = 0; i < 8; i++)
        type3PrizeWon[i] = 0;
    type4PrizeWon[0] = 0;
    type4PrizeWon[1] = 0;
    type4PrizeWon[2] = 0;
    type4PrizeWon[3] = 0;
    type4PrizeWon[4] = 0;
    bonusUnlocked = 0;
    distanceMiles = 0;
    gamesPlayed = 0;
    cp = 0;
}

/* @implements 0x078f20 us _ZN6Select17CMainMenuSetData217ApplyTourProgressEP15StartMenuRecord
   WHAT IT DOES: Rebuilds the flag tables from a save record: clears them and sets the default
   flags as Init does (plus the flag at +126 when the flag at +56 is set and selection byte 18 is
   10), then for every selection byte from index 1 up to the record's count: type 10 adds the
   record's points to the word at +168 and, by the record's kind, sets one flag in the first,
   third or fourth table, or (kind 2) sets each first-table flag whose record entry matches the
   pair derived from the record's value and whose flag three or six places back is set; types 1
   to 6 (and 10) then set the second-table flags named by the record's first 1 to 6 entries.
   The record is the start menu record LoadStartMenuRecord fills (both get self+3656 from the
   main menu's Setup). Its layout matters: carMaker at 2065 and carGrade at 2125 expand as
   (d+k)+2064 and (d+k)+2112 plus a byte offset, two givs loop.c finds worth reducing (the old
   flat layout gave one d+k giv of benefit 4, not reduced). */
void CMainMenuSetData2::ApplyTourProgress(StartMenuRecord *d)
{
    int i;
    for (i = 0; i < 60; i++)
        carUnlocked[i] = 0;
    carUnlocked[1] = 1;
    carUnlocked[3] = 1;
    carUnlocked[2] = 1;
    if (bonusUnlocked && ((unsigned char *)tourProgress)[18] == 10)
        carUnlocked[58] = bonusUnlocked;
    for (i = 0; i < 26; i++)
        courseUnlocked[i] = 0;
    courseUnlocked[1] = 1;
    courseUnlocked[3] = 1;
    courseUnlocked[5] = 1;
    courseUnlocked[7] = 1;
    courseUnlocked[9] = 1;
    courseUnlocked[11] = 1;
    for (i = 0; i < 8; i++)
        type3PrizeWon[i] = 0;
    type4PrizeWon[0] = 0;
    type4PrizeWon[1] = 0;
    type4PrizeWon[2] = 0;
    type4PrizeWon[3] = 0;
    type4PrizeWon[4] = 0;
    cp = 0;
    for (i = 1; i < d->tourCount; i++) {
        switch (((unsigned char *)tourProgress)[i]) {
        case 10:
            cp += d->tourRaces[i];
            switch (d->tourPrizeType[i]) {
            case 1:
                carUnlocked[d->tourPrize[i]] = 1;
                break;
            case 2: {
                int a = (d->tourPrize[i] + 1) / 2;
                int b = (d->tourPrize[i] + 1) % 2 + 1;
                for (int k = 1; k < d->carCount - 4; k++) {
                    if (a == d->carMaker[k] && b == d->carGrade[k] && carUnlocked[k - 3 * b])
                        carUnlocked[k] = 1;
                }
                break;
            }
            case 3:
                type3PrizeWon[d->tourPrize[i]] = 1;
                break;
            case 4:
                type4PrizeWon[d->tourPrize[i]] = 1;
                break;
            }
        case 6:
            if (d->tourCourse[i][6])
                courseUnlocked[d->tourCourse[i][6]] = 1;
        case 5:
            if (d->tourCourse[i][5])
                courseUnlocked[d->tourCourse[i][5]] = 1;
        case 4:
            if (d->tourCourse[i][4])
                courseUnlocked[d->tourCourse[i][4]] = 1;
        case 3:
            if (d->tourCourse[i][3])
                courseUnlocked[d->tourCourse[i][3]] = 1;
        case 2:
            if (d->tourCourse[i][2])
                courseUnlocked[d->tourCourse[i][2]] = 1;
        case 1:
            if (d->tourCourse[i][1])
                courseUnlocked[d->tourCourse[i][1]] = 1;
            break;
        }
    }
}

/* @implements 0x07924c us _ZN6Select15CRaceResultDataC2Ev
   WHAT IT DOES: Base object constructor of the race result settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x0792a0 us _ZN6Select15CRaceResultDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CRaceResultData::CRaceResultData()
{
    Init();
}

/* @implements 0x0792f4 us _ZN6Select15CRaceResultDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x07931c us _ZN6Select15CRaceResultDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x079344 us _ZN6Select15CRaceResultDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CRaceResultData::~CRaceResultData()
{
}

/* @implements 0x07937c us _ZN6Select15CRaceResultData4InitEv
   WHAT IT DOES: Sets the menu id (8), the five words at +8 to 1 and the one at +88 to -1, and clears every other field. */
void CRaceResultData::Init()
{
    type = 8;
    place = 1;
    car = 1;
    course = 1;
    tour = 1;
    bestLap = -1;
    times[0] = 0;
    times[1] = 0;
    times[2] = 0;
    times[3] = 0;
    times[4] = 0;
    times[5] = 0;
    times[6] = 0;
    times[7] = 0;
    times[8] = 0;
    times[9] = 0;
    times[10] = 0;
    times[11] = 0;
    times[12] = 0;
    times[13] = 0;
    newRecord = 0;
    race = 1;
    memset(text, 0, sizeof text);
    tourOutcome = 0;
    customTourMinutes = 0;
    spare = 0;
    record = 0;
    customTourRaces = 0;
}

/* @implements 0x079424 us _ZN6Select22CWirelessLanSwitchDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless switch settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079478 us _ZN6Select22CWirelessLanSwitchDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessLanSwitchData::CWirelessLanSwitchData()
{
    Init();
}

/* @implements 0x0794cc us _ZN6Select22CWirelessLanSwitchDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x0794f4 us _ZN6Select22CWirelessLanSwitchDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07951c us _ZN6Select22CWirelessLanSwitchDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessLanSwitchData::~CWirelessLanSwitchData()
{
}

/* @implements 0x079554 us _ZN6Select22CWirelessLanSwitchData4InitEv
   WHAT IT DOES: Sets the menu id (16) and sets the flag. */
void CWirelessLanSwitchData::Init()
{
    type = 16;
    linkUsable = 1;
}

/* @implements 0x079568 us _ZN6Select21CWirelessRaceOpenDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race open settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x0795bc us _ZN6Select21CWirelessRaceOpenDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRaceOpenData::CWirelessRaceOpenData()
{
    Init();
}

/* @implements 0x079610 us _ZN6Select21CWirelessRaceOpenDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x079638 us _ZN6Select21CWirelessRaceOpenDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x079660 us _ZN6Select21CWirelessRaceOpenDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRaceOpenData::~CWirelessRaceOpenData()
{
}

/* @implements 0x079698 us _ZN6Select21CWirelessRaceOpenData4InitEv
   WHAT IT DOES: Sets the menu id (21), clears the word at +8 and sets the two after it to 1. */
void CWirelessRaceOpenData::Init()
{
    type = 21;
    rank = 0;
    group = 1;
    color = 1;
}

/* @implements 0x0796b4 us _ZN6Select29CWirelessRaceOpenOpponentDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race open opponent settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079708 us _ZN6Select29CWirelessRaceOpenOpponentDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRaceOpenOpponentData::CWirelessRaceOpenOpponentData()
{
    Init();
}

/* @implements 0x07975c us _ZN6Select29CWirelessRaceOpenOpponentDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x079784 us _ZN6Select29CWirelessRaceOpenOpponentDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x0797ac us _ZN6Select29CWirelessRaceOpenOpponentDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRaceOpenOpponentData::~CWirelessRaceOpenOpponentData()
{
}

/* @implements 0x0797e4 us _ZN6Select29CWirelessRaceOpenOpponentData4InitEv
   WHAT IT DOES: Sets the menu id (22) and clears the four words after it. */
void CWirelessRaceOpenOpponentData::Init()
{
    type = 22;
    unusedWord8 = 0;
    unusedWord12 = 0;
    unusedWord16 = 0;
    unusedWord20 = 0;
}

/* @implements 0x079800 us _ZN6Select26CWirelessRaceEntryListDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race entry list settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079854 us _ZN6Select26CWirelessRaceEntryListDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRaceEntryListData::CWirelessRaceEntryListData()
{
    Init();
}

/* @implements 0x0798a8 us _ZN6Select26CWirelessRaceEntryListDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x0798d0 us _ZN6Select26CWirelessRaceEntryListDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x0798f8 us _ZN6Select26CWirelessRaceEntryListDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRaceEntryListData::~CWirelessRaceEntryListData()
{
}

/* @implements 0x079930 us _ZN6Select26CWirelessRaceEntryListData4InitEv
   WHAT IT DOES: Sets the menu id (25) and clears every field. */
void CWirelessRaceEntryListData::Init()
{
    type = 25;
    count = 0;
    memset(names, 0, sizeof names);
    consoleStats[0] = 0;
    consoleStats[1] = 0;
    consoleStats[2] = 0;
    consoleStats[3] = 0;
    consoleStats[4] = 0;
    consoleStats[5] = 0;
    consoleStats[6] = 0;
    consoleStats[7] = 0;
    consoleStats[8] = 0;
    consoleStats[9] = 0;
    consoleStats[10] = 0;
    consoleStats[11] = 0;
    consoleStats[12] = 0;
    consoleStats[13] = 0;
    consoleStats[14] = 0;
    consoleStats[15] = 0;
    consoleStats[16] = 0;
    consoleStats[17] = 0;
    consoleStats[18] = 0;
    consoleStats[19] = 0;
    consoleStats[20] = 0;
    consoleStats[21] = 0;
    consoleStats[22] = 0;
    consoleStats[23] = 0;
}

/* @implements 0x0799cc us _ZN6Select21CWirelessRaceListDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race list settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079a20 us _ZN6Select21CWirelessRaceListDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRaceListData::CWirelessRaceListData()
{
    Init();
}

/* @implements 0x079a74 us _ZN6Select21CWirelessRaceListDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x079a9c us _ZN6Select21CWirelessRaceListDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x079ac4 us _ZN6Select21CWirelessRaceListDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRaceListData::~CWirelessRaceListData()
{
}

/* @implements 0x079afc us _ZN6Select21CWirelessRaceListData4InitEv
   WHAT IT DOES: Sets the menu id (13) and clears every word but the one at +24. */
void CWirelessRaceListData::Init()
{
    type = 13;
    count = 0;
    car = 0;
    names = 0;
    pct = 0;
    rank = 0;
    group = 0;
    color = 0;
}

/* @implements 0x079b24 us _ZN6Select21CWirelessRacePermDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race permission settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079b78 us _ZN6Select21CWirelessRacePermDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRacePermData::CWirelessRacePermData()
{
    Init();
}

/* @implements 0x079bcc us _ZN6Select21CWirelessRacePermDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x079bf4 us _ZN6Select21CWirelessRacePermDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x079c1c us _ZN6Select21CWirelessRacePermDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRacePermData::~CWirelessRacePermData()
{
}

/* @implements 0x079c54 us _ZN6Select21CWirelessRacePermData4InitEv
   WHAT IT DOES: Sets the menu id (23) and clears the flag. */
void CWirelessRacePermData::Init()
{
    type = 23;
    permitted = 0;
}

/* @implements 0x079c64 us _ZN6Select26CWirelessRaceEntryInfoDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race entry information settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079cb8 us _ZN6Select26CWirelessRaceEntryInfoDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRaceEntryInfoData::CWirelessRaceEntryInfoData()
{
    Init();
}

/* @implements 0x079d0c us _ZN6Select26CWirelessRaceEntryInfoDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x079d34 us _ZN6Select26CWirelessRaceEntryInfoDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x079d5c us _ZN6Select26CWirelessRaceEntryInfoDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRaceEntryInfoData::~CWirelessRaceEntryInfoData()
{
}

/* @implements 0x079d94 us _ZN6Select26CWirelessRaceEntryInfoData4InitEv
   WHAT IT DOES: Sets the menu id (28) and clears the flag. */
void CWirelessRaceEntryInfoData::Init()
{
    type = 28;
    sessionClosed = 0;
}

/* @implements 0x079da4 us _ZN6Select22CWirelessRaceEntryDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race entry settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079df8 us _ZN6Select22CWirelessRaceEntryDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRaceEntryData::CWirelessRaceEntryData()
{
    Init();
}

/* @implements 0x079e4c us _ZN6Select22CWirelessRaceEntryDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x079e74 us _ZN6Select22CWirelessRaceEntryDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x079e9c us _ZN6Select22CWirelessRaceEntryDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRaceEntryData::~CWirelessRaceEntryData()
{
}

/* @implements 0x079ed4 us _ZN6Select22CWirelessRaceEntryData4InitEv
   WHAT IT DOES: Sets the menu id (24) and clears the word at +8. */
void CWirelessRaceEntryData::Init()
{
    type = 24;
    index = 0;
}

/* @implements 0x079ee4 us _ZN6Select25CWirelessOpponentListDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless opponent list settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x079f38 us _ZN6Select25CWirelessOpponentListDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessOpponentListData::CWirelessOpponentListData()
{
    Init();
}

/* @implements 0x079f8c us _ZN6Select25CWirelessOpponentListDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x079fb4 us _ZN6Select25CWirelessOpponentListDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x079fdc us _ZN6Select25CWirelessOpponentListDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessOpponentListData::~CWirelessOpponentListData()
{
}

/* @implements 0x07a014 us _ZN6Select25CWirelessOpponentListData4InitEv
   WHAT IT DOES: Sets the menu id (14) and clears the six words after it. */
void CWirelessOpponentListData::Init()
{
    type = 14;
    unusedWord8 = 0;
    unusedWord12 = 0;
    unusedWord16 = 0;
    unusedWord20 = 0;
    unusedWord24 = 0;
    unusedWord28 = 0;
}

/* @implements 0x07a038 us _ZN6Select23CWirelessRaceResultDataC2Ev
   WHAT IT DOES: Base object constructor of the wireless race result settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07a08c us _ZN6Select23CWirelessRaceResultDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CWirelessRaceResultData::CWirelessRaceResultData()
{
    Init();
}

/* @implements 0x07a0e0 us _ZN6Select23CWirelessRaceResultDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x07a108 us _ZN6Select23CWirelessRaceResultDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07a130 us _ZN6Select23CWirelessRaceResultDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CWirelessRaceResultData::~CWirelessRaceResultData()
{
}

/* @implements 0x07a168 us _ZN6Select23CWirelessRaceResultData4InitEv
   WHAT IT DOES: Sets the menu id (15), clears the word at +8 and the 224-byte table after it. */
void CWirelessRaceResultData::Init()
{
    type = 15;
    count = 0;
    memset(row, 0, sizeof row);
}

/* @implements 0x07a19c us _ZN6Select23CWirelessRaceResultData8SortRowsEv
   WHAT IT DOES: Sorts the result rows into ascending order of their place (a selection-style
   exchange sort over the row count), swapping whole rows. */
void CWirelessRaceResultData::SortRows()
{
    for (int i = 0; i < count - 1; i++) {
        for (int j = i; j < count; j++) {
            if (row[j].rank < row[i].rank) {
                WirelessResult t = row[i];
                row[i] = row[j];
                row[j] = t;
            }
        }
    }
}

/* @implements 0x07a2c0 us _ZN6Select13CMainMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the main menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07a314 us _ZN6Select13CMainMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CMainMenuData::CMainMenuData()
{
    Init();
}

/* @implements 0x07a368 us _ZN6Select13CMainMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x07a390 us _ZN6Select13CMainMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07a3b8 us _ZN6Select13CMainMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CMainMenuData::~CMainMenuData()
{
}

/* @implements 0x07a3f0 us _ZN6Select13CMainMenuData4InitEv
   WHAT IT DOES: Sets the menu id (5), the six words from +8 and the word at +280 to 1, clears
   the rest of the settings and the three flag tables, then sets the flags at +185 to +187 and
   every other flag from +245 to +255. */
void CMainMenuData::Init()
{
    type = 5;
    mode = 1;
    car = 1;
    course = 1;
    tour = 1;
    startPage = 1;
    carColor = 1;
    race = 1;
    bgmMenuNo = 0;
    gameCompleted = 0;
    query12Answered = 0;
    showGhost = 0;
    nitroEndless = 0;
    customCourse[0] = 0;
    customCourse[1] = 0;
    customCourse[2] = 0;
    customCourse[3] = 0;
    customCourse[4] = 0;
    customCourse[5] = 0;
    customCourse[6] = 0;
    customCourse[7] = 0;
    customCourse[8] = 0;
    customCourse[9] = 0;
    memset(customTourState, 0, sizeof customTourState);
    int i;
    for (i = 0; i < 60; i++)
        carUnlockShown[i] = 0;
    for (i = 0; i < 32; i++)
        courseUnlockShown[i] = 0;
    for (i = 0; i < 10; i++)
        distancePrizeShown[i] = 0;
    courseUnlockShown[1] = 1;
    courseUnlockShown[3] = 1;
    courseUnlockShown[5] = 1;
    courseUnlockShown[7] = 1;
    courseUnlockShown[9] = 1;
    courseUnlockShown[11] = 1;
    customTourState[9] = 0;
    carUnlockShown[1] = 1;
    carUnlockShown[2] = 1;
    carUnlockShown[3] = 1;
}

/* @implements 0x07a504 us _ZN6Select15COptionMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the option menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07a558 us _ZN6Select15COptionMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
COptionMenuData::COptionMenuData()
{
    Init();
}

/* @implements 0x07a5ac us _ZN6Select15COptionMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x07a5d4 us _ZN6Select15COptionMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07a5fc us _ZN6Select15COptionMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
COptionMenuData::~COptionMenuData()
{
}

/* @implements 0x07a634 us _ZN6Select15COptionMenuData4InitEv
   WHAT IT DOES: Sets the menu id (10), the three level words to 100, clears the flags and
   both name buffers, sets the flags at +29, +30, +75 and the word at +76 to 1, and clears the
   60-word table at +84. */
void COptionMenuData::Init()
{
    type = 10;
    titleMenuFlag = 1;
    saved15712 = 1;
    soundVolumeCh1 = 100;
    soundVolumeCh0 = 100;
    soundVolumeCh2 = 100;
    autoSave = 0;
    padLayout = 1;
    gamesPlayed = 0;
    gamesWon = 0;
    playerName0 = 0;
    playerName1 = 0;
    playerName2 = 0;
    playerName3 = 0;
    playerName4 = 0;
    playerName5 = 0;
    playerName6 = 0;
    playerName7 = 0;
    memset(playerText1, 0, sizeof playerText1);
    memset(playerText2, 0, sizeof playerText2);
    useMiles = 1;
    for (int i = 0; i < 60; i++)
        bodyColour[i] = 0;
}

/* @implements 0x07a6f0 us _ZN6Select16CMusicPlayerDataC2Ev
   WHAT IT DOES: Base object constructor of the music player settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07a744 us _ZN6Select16CMusicPlayerDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CMusicPlayerData::CMusicPlayerData()
{
    Init();
}

/* @implements 0x07a798 us _ZN6Select16CMusicPlayerDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x07a7c0 us _ZN6Select16CMusicPlayerDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07a7e8 us _ZN6Select16CMusicPlayerDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CMusicPlayerData::~CMusicPlayerData()
{
}

/* @implements 0x07a820 us _ZN6Select16CMusicPlayerData4InitEv
   WHAT IT DOES: Sets the menu id (18) and both words after it to 1. */
void CMusicPlayerData::Init()
{
    type = 18;
    disc = 1;
    track = 1;
}

/* @implements 0x07a838 us _ZN6Select14CPauseMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the pause menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07a88c us _ZN6Select14CPauseMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CPauseMenuData::CPauseMenuData()
{
    Init();
}

/* @implements 0x07a8e0 us _ZN6Select14CPauseMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x07a908 us _ZN6Select14CPauseMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07a930 us _ZN6Select14CPauseMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CPauseMenuData::~CPauseMenuData()
{
}

/* @implements 0x07a968 us _ZN6Select14CPauseMenuData4InitEv
   WHAT IT DOES: Sets the menu id (1) and clears every field. */
void CPauseMenuData::Init()
{
    type = 1;
    answer = 0;
    passedWord12 = 0;
    unusedFlag16 = 0;
    role = 0;
}

/* @implements 0x07a984 us _ZN6Select15CResultMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the result menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07a9d8 us _ZN6Select15CResultMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CResultMenuData::CResultMenuData()
{
    Init();
}

/* @implements 0x07aa2c us _ZN6Select15CResultMenuDataD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and runs the base's destructor. */
/* @implements 0x07aa54 us _ZN6Select15CResultMenuDataD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
/* @implements 0x07aa7c us _ZN6Select15CResultMenuDataD0Ev
   WHAT IT DOES: Deleting destructor: destroys the object and frees it. */
CResultMenuData::~CResultMenuData()
{
}

/* @implements 0x07aab4 us _ZN6Select15CResultMenuData4InitEv
   WHAT IT DOES: Sets the menu id (3), clears the flags and sets the word at +12 to 1. */
void CResultMenuData::Init()
{
    type = 3;
    mode = 1;
    finished = 0;
    ghostSavable = 0;
    isClient = 0;
    useMiles = 0;
}

/* @implements 0x07aad8 us _ZN6Select14CStartMenuDataC2Ev
   WHAT IT DOES: Base object constructor of the start menu settings: builds the base, sets the
   vtable and resets the settings with Init. */
/* @implements 0x07ab2c us _ZN6Select14CStartMenuDataC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
CStartMenuData::CStartMenuData()
{
    Init();
}

}
