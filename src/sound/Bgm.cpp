/* The background music object file (retail 0x0961e0 to 0x096e18, Stream::CBgm). The game's
   music stream: it takes the course's music number from the course database, turns a menu
   number into a music track (the "random" entries pick a track of their group), starts the
   music for a race, a replay or the music player, fades it out, pauses and resumes it, and
   pauses it while the disc is out and restarts it when the disc is back. The one music
   stream is a global object built at start up. */

#include <string.h>

void SoundDebugPrint(const char *fmt, ...);
extern "C" int SoundRandom(void);     /* the random number */

extern "C" {
int IsDiscOut(void);     /* 1 while the disc is out */
}

/* A pair of values the settings hand back by value. */
struct Pair {
    char *a;
    int b;
};

/* The sequence manager, as far as its settings and current race are concerned. */
struct CSequence {
    Pair GetRival(int i);
    int m0[69];
    Pair seq;           /* the current race's record */
};
extern CSequence g_sequence;

namespace DB {
class CDataBase {
public:
    CDataBase();
    virtual ~CDataBase();
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    int m4[9];
};
}
extern DB::CDataBase g_carDataBase;  /* the cars */
extern DB::CDataBase g_courseDataBase;  /* the courses */
extern DB::CDataBase g_raceDataBase;  /* the races */

extern unsigned char g_cellValue[];
extern const int s_cellSize[2];   /* the database field sizes */
extern const int D_1a2120;      /* the same, second entry */
extern int g_comCarCount;            /* the number of computer cars */

/* A computer car's settings. */
static inline Pair GetS(int i)
{
    Pair r = g_sequence.GetRival(i);
    return r;
}

/* Whether a race record has the given sequence number. */
static inline bool IsSequence(const Pair &r, int n)
{
    memcpy(g_cellValue, g_raceDataBase.Get("SequenceNumber", r.a, 0, 0), D_1a2120);
    return g_cellValue[0] == n;
}

/* Whether a car plays the Pac-Man music. */
static inline bool IsPackman(Pair car)
{
    memcpy(g_cellValue, g_carDataBase.Get("BgmPackman", car.a, 0, 0), D_1a2120);
    return g_cellValue[0] != 0;
}

namespace Stream {

class CStreamBase {
public:
    CStreamBase();
    virtual ~CStreamBase();
    int Setup(int ch, int pack);
    int Start(int a);
    int FadeOut(int fade);
    int Stop();
    int RestartAt(int cursor);
    int GetCursor();

    int defaultChannel;
    int channel;
    int dataId;
    char packName[256];
    int preloadSize;
    int entry;
    int packInUse;
    int crossFadeMode;
    int otherChannel;
};

class CBgm : public CStreamBase {
public:
    CBgm();
    virtual ~CBgm();
    void Init();
    void SetupCourse(Pair course);
    void StopAndClear();
    int StartGame(int menu);
    int StartAvPlayer(int menu);
    int StartReplay();
    int FadeOutGame();
    int FadeOutReplay();
    int GetTrackGroup();
    int GetTrackPlaceInGroup();
    int MenuNumberToGroup(int n);
    int MenuNumberToPlaceInGroup(int n);
    int f_0967c4();
    int PauseMusic();
    int ResumeMusic();
    int RetryPauseOff();
    int CheckDisc();
    int SaveCursorAndStop();
    int ResumeFromCursor();
    int SelectNo(int menu);
    void ClearTrack();

    int menuNo;           /* the menu number */
    int trackNo;           /* the track (-1 none) */
    int courseMenuNo;           /* the course's menu number */
    int retryResume;           /* 1 while a resume is still to be retried */
    int savedCursor;           /* the play cursor kept over a pause */
    unsigned char discOut; /* the disc is out */
    unsigned char paused; /* paused */
};

/* @implements 0x0961e0 us _ZN6Stream4CBgmC2Ev
   WHAT IT DOES: Makes the music stream with no track (base object constructor). */
/* @implements 0x096234 us _ZN6Stream4CBgmC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CBgm::CBgm()
{
    ClearTrack();
}

/* @implements 0x096288 us _ZN6Stream4CBgmD2Ev
   WHAT IT DOES: Forgets the stream channel and data (base object destructor). */
/* @implements 0x0962bc us _ZN6Stream4CBgmD1Ev
   WHAT IT DOES: The same (complete object destructor). */
/* @implements 0x0962f0 us _ZN6Stream4CBgmD0Ev
   WHAT IT DOES: The same, then frees the object (deleting destructor). */
CBgm::~CBgm()
{
    channel = -1;
    dataId = 0;
}

/* @implements 0x096334 us _ZN6Stream4CBgm4InitEv
   WHAT IT DOES: Clears the track and sets the stream up on channel 0 and pack 0. */
void CBgm::Init()
{
    ClearTrack();
    Setup(0, 0);
}

/* @implements 0x096368 us _ZN6Stream4CBgm11SetupCourseE4Pair
   WHAT IT DOES: Takes the course's music number from the course database (when there is a
   course) and clears the pause and the retry. */
void CBgm::SetupCourse(Pair course)
{
    if (course.a) {
        char *f = g_courseDataBase.Get("Bgm", course.a, 0, 0);
        memcpy(g_cellValue, f, s_cellSize[1]);
        int bgm = g_cellValue[0];
        courseMenuNo = bgm;
        SoundDebugPrint("Stream CBgm: Setup: Course BGM:%d\n", bgm);
    }
    retryResume = 0;
    paused = 0;
}

/* @implements 0x096408 us _ZN6Stream4CBgm12StopAndClearEv
   WHAT IT DOES: Clears the track and stops the stream. */
void CBgm::StopAndClear()
{
    ClearTrack();
    Stop();
}

/* @implements 0x096434 us _ZN6Stream4CBgm9StartGameEi
   WHAT IT DOES: Selects the race's music from the menu number (-1: the course's) and starts
   it, unless the disc is out (then the kept cursor is cleared). Returns the start's result,
   or -1. */
int CBgm::StartGame(int menu)
{
    int disc = IsDiscOut();
    if (SelectNo(menu) < 0)
        return -1;
    if (disc == 1) {
        savedCursor = 0;
        return -1;
    }
    SoundDebugPrint("Stream CBgm: StartGame: BGM:%d MenuNo:%d\n", trackNo, menuNo);
    retryResume = 0;
    discOut = 0;
    return Start(trackNo);
}

/* @implements 0x0964c4 us _ZN6Stream4CBgm13StartAvPlayerEi
   WHAT IT DOES: Selects the music player's music from the menu number and starts it, unless
   the disc is out. Returns the start's result, or -1. */
int CBgm::StartAvPlayer(int menu)
{
    int disc = IsDiscOut();
    if (SelectNo(menu) < 0)
        return -1;
    if (disc == 1)
        return -1;
    SoundDebugPrint("Stream CBgm: StartAvPlayer: BGM:%d MenuNo:%d\n", trackNo, menuNo);
    retryResume = 0;
    discOut = 0;
    return Start(trackNo);
}

/* @implements 0x09654c us _ZN6Stream4CBgm11StartReplayEv
   WHAT IT DOES: Starts the selected music again for the replay, unless the disc is out (then
   the kept cursor is cleared). Returns the start's result, or -1. */
int CBgm::StartReplay()
{
    if (IsDiscOut() == 1) {
        savedCursor = 0;
        return -1;
    }
    SoundDebugPrint("Stream CBgm: StartReplay: BGM:%d MenuNo:%d\n", trackNo, menuNo);
    retryResume = 0;
    discOut = 0;
    return Start(trackNo);
}

/* @implements 0x0965b4 us _ZN6Stream4CBgm11FadeOutGameEv
   WHAT IT DOES: Fades the race's music out over 1500. */
int CBgm::FadeOutGame()
{
    SoundDebugPrint("Stream CBgm: FadeOutGame\n");
    return FadeOut(1500);
}

/* @implements 0x0965ec us _ZN6Stream4CBgm13FadeOutReplayEv
   WHAT IT DOES: Clears the track and fades the replay's music out over 1500. */
int CBgm::FadeOutReplay()
{
    SoundDebugPrint("Stream CBgm: FadeOutReplay\n");
    ClearTrack();
    return FadeOut(1500);
}

/* @implements 0x09662c us _ZN6Stream4CBgm13GetTrackGroupEv
   WHAT IT DOES: Returns the group of the current track. */
int CBgm::GetTrackGroup()
{
    return MenuNumberToGroup(trackNo + 1);
}

/* @implements 0x09664c us _ZN6Stream4CBgm20GetTrackPlaceInGroupEv
   WHAT IT DOES: Returns the current track's place in its group. */
int CBgm::GetTrackPlaceInGroup()
{
    return MenuNumberToPlaceInGroup(trackNo + 1);
}

/* @implements 0x09666c us _ZN6Stream4CBgm17MenuNumberToGroupEi
   WHAT IT DOES: Returns the group (1 to 5) of a menu number: tracks 1-6, 7-12, 13-18, 19-24
   and 25-30, or the random pick 31 to 35 of each group; 6 for the random pick of all (255),
   7 for no music (0), -1 otherwise. */
int CBgm::MenuNumberToGroup(int n)
{
    switch (n) {
    case 0:
        return 7;
    case 31:
        return 1;
    case 32:
        return 2;
    case 33:
        return 3;
    case 34:
        return 4;
    case 35:
        return 5;
    case 255:
        return 6;
    }
    if (n >= 1 && n < 7)
        return 1;
    if (n >= 7 && n < 13)
        return 2;
    if (n >= 13 && n < 19)
        return 3;
    if (n >= 19 && n < 25)
        return 4;
    return (n >= 25 && n < 31) ? 5 : -1;
}

/* @implements 0x096728 us _ZN6Stream4CBgm24MenuNumberToPlaceInGroupEi
   WHAT IT DOES: Returns a menu number's place in its group (0 to 5), 6 for a random pick, or
   -1. */
int CBgm::MenuNumberToPlaceInGroup(int n)
{
    if (n >= 31 && n < 36)
        return 6;
    int g = MenuNumberToGroup(n);
    if (g < 0)
        return -1;
    int first;
    switch (g) {
    case 1:
        first = 1;
        break;
    case 2:
        first = 7;
        break;
    case 3:
        first = 13;
        break;
    case 4:
        first = 19;
        break;
    case 5:
        first = 25;
        break;
    default:
        return -1;
    }
    return n - first;
}

/* @draft 0x0967c4 us f_0967c4
   WHAT IT DOES: Says whether the current race plays the Pac-Man music: race type 5 with the
   first computer car's "BgmPackman" flag set.
   DRAFT: ten words: retail keeps the field size in s1 and the race record's address in s2
   (its lui of the size in v1); here the allocator swaps the two and uses v0.
   Remaining difference: greg (nmG) ranks the record address (pseudo 184, 3 refs over 58 insns) above the
   size (202, 3 refs over 74 insns, 3 calls); retail's order needs the size live shorter or the address longer. */
int CBgm::f_0967c4()
{
    bool r;
    Pair seq = g_sequence.seq;
    if (IsSequence(seq, 5)) {
        if (g_comCarCount > 0) {
            r = IsPackman(GetS(0));
        } else {
            SoundDebugPrint("CBgm: IsPackman Failed! Invalid ComCar Num:%d\n", g_comCarCount);
            r = false;
        }
    } else {
        r = false;
    }
    return r;
}

/* @implements 0x0968e0 us _ZN6Stream4CBgm10PauseMusicEv
   WHAT IT DOES: Pauses the music (the stream itself only while the disc is in). Returns 0. */
int CBgm::PauseMusic()
{
    paused = 1;
    if (!discOut)
        SaveCursorAndStop();
    return 0;
}

/* @implements 0x096918 us _ZN6Stream4CBgm11ResumeMusicEv
   WHAT IT DOES: Resumes the music (the stream itself only while the disc is in). Returns 0. */
int CBgm::ResumeMusic()
{
    paused = 0;
    if (!discOut)
        ResumeFromCursor();
    return 0;
}

/* @implements 0x09694c us _ZN6Stream4CBgm13RetryPauseOffEv
   WHAT IT DOES: Retries a failed resume. Returns 0, or -1 when it fails again. */
int CBgm::RetryPauseOff()
{
    if (retryResume != 1)
        return 0;
    if (RestartAt(savedCursor) < 0)
        return -1;
    SoundDebugPrint("Stream CBgm: RetryPauseOff Success\n");
    retryResume = 0;
    return 0;
}

/* @implements 0x0969ac us _ZN6Stream4CBgm9CheckDiscEv
   WHAT IT DOES: Watches the disc: pauses the music when it goes out, and when it is back
   restarts the track (no kept cursor) or resumes it, unless the music is paused. Returns 0. */
int CBgm::CheckDisc()
{
    int disc = IsDiscOut();
    if (!discOut) {
        if (disc == 1) {
            discOut = disc;
            if (!paused)
                SaveCursorAndStop();
            SoundDebugPrint("StreamInterface: No Disc!\n");
        }
    } else if (disc == 0) {
        discOut = 0;
        if (!paused) {
            if (savedCursor == 0 && trackNo >= 0)
                Start(trackNo);
            else
                ResumeFromCursor();
        }
        SoundDebugPrint("StreamInterface: Disc Ok\n");
    }
    return 0;
}

/* @implements 0x096a6c us _ZN6Stream4CBgm17SaveCursorAndStopEv
   WHAT IT DOES: Keeps the play cursor and stops the stream. Returns 0, or -1 with no track. */
int CBgm::SaveCursorAndStop()
{
    if (trackNo < 0)
        return -1;
    savedCursor = GetCursor();
    Stop();
    return 0;
}

/* @implements 0x096ab4 us _ZN6Stream4CBgm16ResumeFromCursorEv
   WHAT IT DOES: Plays the stream again from the kept cursor, marking a failure for a retry.
   Returns 0, or -1. */
int CBgm::ResumeFromCursor()
{
    if (trackNo < 0)
        return -1;
    if (RestartAt(savedCursor) < 0) {
        retryResume = 1;
        return -1;
    }
    return 0;
}

/* @implements 0x096b04 us _ZN6Stream4CBgm8SelectNoEi
   WHAT IT DOES: Turns a menu number (-1: the course's) into a track: 0 is no music, 31 to 35
   a random track of a group, 255 a random track of all 30, else the numbered track. Returns
   0, or -1 for no music. */
int CBgm::SelectNo(int menu)
{
    if (menu < 0)
        menuNo = courseMenuNo;
    else
        menuNo = menu;
    int r;
    switch (menuNo) {
    case 0:
        SoundDebugPrint("Stream CBgm: StartGame: BGM OFF\n");
        trackNo = -1;
        break;
    case 31:
        r = SoundRandom() % 6;
        trackNo = r + 1;
        break;
    case 32:
        r = SoundRandom() % 6;
        trackNo = r + 7;
        break;
    case 33:
        r = SoundRandom() % 6;
        trackNo = r + 13;
        break;
    case 34:
        r = SoundRandom() % 6;
        trackNo = r + 19;
        break;
    case 35:
        r = SoundRandom() % 6;
        trackNo = r + 25;
        break;
    case 255:
        r = SoundRandom() % 30;
        trackNo = r + 1;
        break;
    default:
        trackNo = menuNo;
        break;
    }
    if (trackNo > 0)
        trackNo--;
    if (trackNo < 0)
        return -1;
    SoundDebugPrint("Stream CBgm: SelectNo: BGM:%d MenuNo:%d\n", trackNo, menuNo);
    return 0;
}

/* @implements 0x096d38 us _ZN6Stream4CBgm10ClearTrackEv
   WHAT IT DOES: Clears the track, the menu numbers, the kept cursor, the pause and the disc
   state. */
void CBgm::ClearTrack()
{
    menuNo = -1;
    trackNo = -1;
    courseMenuNo = -1;
    retryResume = 0;
    savedCursor = -1;
    discOut = 0;
    paused = 0;
}

}

/* The music stream. */
Stream::CBgm g_bgm;

/* @implements 0x096d5c us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the music stream at start up and destroys it at exit. */
/* @implements 0x096dd8 us _GLOBAL__I
   WHAT IT DOES: Runs the start up half of the above. */
/* @implements 0x096df8 us _GLOBAL__D
   WHAT IT DOES: Runs the exit half of the above. */
