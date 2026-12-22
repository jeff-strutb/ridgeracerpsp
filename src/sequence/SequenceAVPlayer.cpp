/* The movie player sequence object file (retail 0x041a74 to 0x041d34,
   "RacePSP::CSequenceAVPlayer"). The sequence that plays a movie: it sets the music up, selects
   the movie overlay and fades it in, and runs one state until the overlay's fade out has reached
   its end, then returns to the idle state. */

/* The stream manager (src/sound/StreamManager.cpp). */
class CStreamManager {
public:
    void UpdateBgm();
};
extern CStreamManager g_streamManager;

/* A record found in a database table. */
struct Pair {
    char *a;
    int b;
};

/* The background music (src/sound/Bgm.cpp). */
class CBgm {
public:
    void SetupCourseBgm(Pair course);
};
extern CBgm g_bgm;

void SelectOverlay(int mode);

namespace Fj {
/* The race 2D overlay in use (src/race/Race2DBase.cpp): started, ended, stepped and drawn each
   frame, with a screen fade of its own. */
class CRace2DBase {
public:
    virtual ~CRace2DBase();
    virtual int Begin(int a, int b);
    virtual int End(int a);
    virtual int Step();
    virtual void Draw();
    void StartFadeIn(int frames);
    void StartFadeOut(int frames);
};
}
extern Fj::CRace2DBase *g_currentOverlay;

namespace RacePSP {
class CSequenceBase;
typedef int (CSequenceBase::*Handler)();

/* The base of every sequence (made by its own object file). */
class CSequenceBase {
public:
    CSequenceBase();
    virtual ~CSequenceBase();
    virtual void Begin(int arg);
    virtual int Step();
    virtual void End();
    int IsEndRequested();
    int GetResult() __asm__("_ZN7RacePSP13CSequenceBase9GetResultEv");
    int sequenceRow;
    int m8;
    int m12;
    int m16;
    int m20;
    int endRequested;
    int m28;
    void *m32;
    void *m36;
    void *m40;
    int m44;
    int m48;
    int m52;
    int state;
    int valueKeptAtEnd;
    int m64;
    int m68;
    int m72;
    int m76;
};

class CSequenceStandard : public CSequenceBase {
public:
    CSequenceStandard() {}
    virtual ~CSequenceStandard() {}
};

class CSequenceAVPlayer : public CSequenceStandard {
public:
    CSequenceAVPlayer();
    virtual ~CSequenceAVPlayer();
    virtual int Step();
    virtual void End();
    int StartMovie();
    int StatePlay();
    int fade;
};
}

using namespace RacePSP;

extern Handler g_avPlayerStates[];

/* @implements 0x041a74 us _ZN7RacePSP17CSequenceAVPlayerC2Ev
   WHAT IT DOES: builds the sequence on its base. */
CSequenceAVPlayer::CSequenceAVPlayer()
{
}

/* @implements 0x041aa4 us _ZN7RacePSP17CSequenceAVPlayerC1Ev
   WHAT IT DOES: the complete-object copy of the constructor above. */

/* @implements 0x041ad4 us _ZN7RacePSP17CSequenceAVPlayerD2Ev
   WHAT IT DOES: tears the sequence down through its base. */
CSequenceAVPlayer::~CSequenceAVPlayer()
{
}

/* @implements 0x041afc us _ZN7RacePSP17CSequenceAVPlayerD1Ev
   WHAT IT DOES: the complete-object copy of the destructor above. */

/* @implements 0x041b24 us _ZN7RacePSP17CSequenceAVPlayerD0Ev
   WHAT IT DOES: the deleting destructor. */

/* @implements 0x041b5c us _ZN7RacePSP17CSequenceAVPlayer10StartMovieEv
   WHAT IT DOES: starts the movie: the fade counter at -9000, the play state, the end request
   cleared; sets the course music up with no course, selects the movie overlay (mode 2), begins
   it and starts its fade in over 3000. */
int CSequenceAVPlayer::StartMovie()
{
    state = 1;
    fade = -9000;
    endRequested = 0;
    Pair r;
    r.a = 0;
    g_bgm.SetupCourseBgm(r);
    SelectOverlay(2);
    g_currentOverlay->Begin(0, 0);
    g_currentOverlay->StartFadeIn(3000);
}

/* @implements 0x041bd4 us _ZN7RacePSP17CSequenceAVPlayer4StepEv
   WHAT IT DOES: runs the handler of the current state. */
int CSequenceAVPlayer::Step()
{
    return (this->*g_avPlayerStates[state])();
}

/* @implements 0x041c4c us _ZN7RacePSP17CSequenceAVPlayer3EndEv
   WHAT IT DOES: ends the sequence by ending the overlay in use. */
void CSequenceAVPlayer::End()
{
    g_currentOverlay->End(0);
}

/* @implements 0x041c78 us _ZN7RacePSP17CSequenceAVPlayer9StatePlayEv
   WHAT IT DOES: the play state: advances the fade counter, starts the overlay's fade out once
   the end is requested, steps the stream manager, steps and draws the overlay, and goes idle
   when the fade counter is complete. */
int CSequenceAVPlayer::StatePlay()
{
    if (fade)
        fade += 50;
    if (IsEndRequested() && fade == 0) {
        fade = 50;
        g_currentOverlay->StartFadeOut(3000);
    }
    g_streamManager.UpdateBgm();
    g_currentOverlay->Step();
    g_currentOverlay->Draw();
    if (fade >= 9000)
        state = 0;
    return 0;
}
