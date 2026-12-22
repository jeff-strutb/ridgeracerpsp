/* The game mode job (retail 0x0067b4 to 0x006bbc): the job the main loop steps every frame. It
   owns one job per game mode (title, main menu, single race, wireless battle, options, save and
   load), runs the current one and switches to another when a mode asks for it. The two
   functions at 0x006b7c and 0x006b9c are the object file's own static constructor and
   destructor entry points, which the compiler generates. */

#include "psp/kernel.h"

extern "C" {
unsigned int sceKernelGetSystemTimeLow(void);
}

namespace Sequence {
/* The saved game, as far as this file calls it. */
class CGameSaveData {
public:
    void ResetToNewGame();
    void ApplySettings();
};
}
extern Sequence::CGameSaveData g_gameSaveData;

namespace Ng {
class CJob {
public:
    virtual void Begin() = 0;
    virtual int Step() = 0;
    virtual void End() = 0;
};
}

namespace Sequence {
/* The base of every mode job. Its two virtual functions after the job's own (named here by
   their vtable slot) run a state handler and queue a state; each mode job adds its own virtual
   destructor, which is why the static destruction below keeps one guard per object. */
class CModeJob : public Ng::CJob {
public:
    virtual void f_3(int);
    virtual void f_4(int);
};

class CTitleModeJob : public CModeJob {
public:
    CTitleModeJob();
    virtual ~CTitleModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int);
    virtual void f_4(int);
    char m4[0xf8 - 4];
};

class CMainMenuModeJob : public CModeJob {
public:
    CMainMenuModeJob();
    virtual ~CMainMenuModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int);
    virtual void f_4(int);
    char m4[0xd8 - 4];
};

class CSingleRaceModeJob : public CModeJob {
public:
    CSingleRaceModeJob();
    virtual ~CSingleRaceModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int);
    virtual void f_4(int);
    char m4[0x3e9c - 4];
};

class CWirelessBattleModeJob : public CModeJob {
public:
    CWirelessBattleModeJob();
    virtual ~CWirelessBattleModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int);
    virtual void f_4(int);
    char m4[0xc94 - 4];
};

class COptionModeJob : public CModeJob {
public:
    COptionModeJob();
    virtual ~COptionModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int);
    virtual void f_4(int);
    char m4[0x204 - 4];
};

class CSaveLoadModeJob : public CModeJob {
public:
    CSaveLoadModeJob();
    virtual ~CSaveLoadModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int);
    virtual void f_4(int);
    char m4[4];
};
}

/* The part of the main loop job this object file reads: a flag byte set while the game is
   paused, when the play time stops counting. */
struct MainLoopJobView {
    char m0[12];
    unsigned char paused;
};
extern MainLoopJobView *g_mainLoopJob;

namespace System {
class CGameModeJob : public Ng::CJob {
public:
    CGameModeJob();
    virtual void Begin();
    virtual int Step();
    virtual void End();
    Sequence::CModeJob *SelectJob(int mode);
    void RequestMode(int mode);
    void SwitchMode();

    int mode;
    int nextMode;
    Sequence::CModeJob *job;
    unsigned int seed;
    int frames;
    unsigned char clearedAtStart24;
};
}

System::CGameModeJob g_gameModeJob;
Sequence::CTitleModeJob g_titleModeJob;
Sequence::CMainMenuModeJob g_mainMenuModeJob;
Sequence::CSingleRaceModeJob g_singleRaceModeJob;
Sequence::CWirelessBattleModeJob g_wirelessBattleModeJob;
Sequence::COptionModeJob g_optionModeJob;
Sequence::CSaveLoadModeJob g_saveLoadModeJob;

/* @implements 0x0067b4 us _ZN6System12CGameModeJobC2Ev
   WHAT IT DOES: Constructs the game mode job with no mode job running and seeds its random
   number generator from the system clock. */
/* @implements 0x0067fc us _ZN6System12CGameModeJobC1Ev
   WHAT IT DOES: The same constructor, for a complete object. */
System::CGameModeJob::CGameModeJob()
{
    volatile unsigned int t;

    seed = 0;
    job = 0;
    clearedAtStart24 = 0;
    t = sceKernelGetSystemTimeLow();
    seed = t;
}

/* @implements 0x006844 us _ZN6System12CGameModeJob5BeginEv
   WHAT IT DOES: Starts the game: clears the play time, resets two shared systems and starts
   the title screen mode.
   HOW: clears the frame count, resets then applies the saved game, starts the title mode's job
   WAITS: no
   entry: this; exit: frames = 0, job = title mode job, begun */
void System::CGameModeJob::Begin()
{
    clearedAtStart24 = 0;
    frames = 0;
    g_gameSaveData.ResetToNewGame();
    g_gameSaveData.ApplySettings();
    job = SelectJob(0);
    job->Begin();
}

/* @implements 0x0068b0 us _ZN6System12CGameModeJob4StepEv
   WHAT IT DOES: Runs one frame of the current mode, counts the frame unless the game is
   paused, switches mode if one was requested and steps the random number generator. It never
   reports itself finished.
   HOW: steps the job, bumps frames unless g_mainLoopJob->paused, runs SwitchMode, steps the seed (x * 0x19660d + 0x3c6ef35f)
   WAITS: no
   entry: this; exit: 0, seed advanced */
int System::CGameModeJob::Step()
{
    job->Step();
    if (!g_mainLoopJob->paused)
        frames++;
    SwitchMode();
    seed = seed * 0x19660d + 0x3c6ef35f;
    return 0;
}

/* @implements 0x006934 us _ZN6System12CGameModeJob3EndEv
   WHAT IT DOES: Stops the current mode, if one is running.
   HOW: calls the job's End and clears it
   WAITS: no
   entry: this; exit: job = 0 */
void System::CGameModeJob::End()
{
    if (job) {
        job->End();
        job = 0;
    }
}

/* @implements 0x006978 us _ZN6System12CGameModeJob9SelectJobEi
   WHAT IT DOES: Makes the given mode the current and the requested one, and returns the job
   that runs it. Several mode numbers share a job (the single race job serves three of them,
   and any unknown number).
   HOW: switch on the mode number, returning the static job for it
   WAITS: no
   entry: this, mode; exit: the job to run, mode and nextMode set */
Sequence::CModeJob *System::CGameModeJob::SelectJob(int m)
{
    mode = nextMode = m;
    switch (m) {
    case 0:
        return &g_titleModeJob;
    case 1:
        return &g_mainMenuModeJob;
    case 2:
    case 3:
    case 4:
    default:
        return &g_singleRaceModeJob;
    case 5:
    case 6:
        return &g_wirelessBattleModeJob;
    case 7:
        return &g_saveLoadModeJob;
    case 8:
        return &g_optionModeJob;
    }
}

/* @implements 0x0069ec us _ZN6System12CGameModeJob11RequestModeEi
   WHAT IT DOES: Requests a switch to another mode, done at the end of the current frame.
   HOW: stores the requested mode
   WAITS: no
   entry: this, mode; exit: nextMode set */
void System::CGameModeJob::RequestMode(int m)
{
    nextMode = m;
}

/* @implements 0x0069f4 us _ZN6System12CGameModeJob10SwitchModeEv
   WHAT IT DOES: When another mode has been requested, stops the current mode's job and starts
   the new one.
   HOW: if nextMode differs from mode, End the old job, SelectJob and Begin the new one
   WAITS: no
   entry: this; exit: job and mode changed */
void System::CGameModeJob::SwitchMode()
{
    if (mode != nextMode) {
        job->End();
        job = SelectJob(nextMode);
        job->Begin();
    }
}

/* @implements 0x006a58 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the game mode job and every mode job; at shutdown,
   destroys the mode jobs in the reverse order. */

/* @implements 0x006b7c us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x006b9c us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */
