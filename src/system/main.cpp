/* The program's entry object file (retail 0x0003f0 to 0x000810): main, the exit and power
   callbacks, and loading the system modules the game needs from the disc. */

#include <stdio.h>
#include <string.h>
#include "psp/kernel.h"

extern "C" {
extern "C" void _Z14SelectLanguagei(int language);
void StopMovie(void);
void _ZN11CNetSession14EndWithFailureEv(void *);
void MarkResumedFromSleep(void);
}

namespace Ng {
class CJob {
public:
    virtual void Begin() = 0;
    virtual int Step() = 0;
    virtual void End() = 0;
    int frame;
    int m8;
    int m12;
    void *job;
    int m20[4];
};
}

namespace System {
class CMainLoopJob : public Ng::CJob {
public:
    CMainLoopJob() { job = 0; }
    void InitSystem();
    virtual void Begin();
    virtual int Step();
    virtual void End();
};
}


extern System::CMainLoopJob *g_mainLoopJob;
extern SceUID g_powerCallbackId;
extern char g_dataDir[];
extern char g_netSession[];
extern char g_gameModeJob[];

/* @implements 0x0003f0 us ExitCallback
   WHAT IT DOES: Runs when the player quits from the system menu. It lets the main loop job
   shut down the game, frees the job, and tells the system the callback succeeded. */
int ExitCallback(int arg1, int arg2, void *common)
{
    g_mainLoopJob->End();
    delete g_mainLoopJob;
    return 0;
}

/* @implements 0x000430 us PowerCallback
   WHAT IT DOES: Runs on power events. When the console has finished resuming from sleep, it
   restarts the three subsystems that do not survive suspend. */
int PowerCallback(int unknown, int powerInfo, void *common)
{
    if (powerInfo & 0x10000) {
        StopMovie();
        _ZN11CNetSession14EndWithFailureEv(g_netSession);
        MarkResumedFromSleep();
    }
    return 0;
}

/* @implements 0x000478 us SetDataDir
   WHAT IT DOES: Sets the folder every data file is loaded from, as disc0: followed by the
   given path. */
void SetDataDir(const char *dir)
{
    sprintf(g_dataDir, "disc0:%s", dir);
}

/* @draft 0x0004a4 us LoadModule
   WHAT IT DOES: Loads and starts one system module from the data folder into the given memory
   partition. It returns the module's id; 0 if the file cannot be opened; or, after undoing
   whatever had already succeeded, the error code of the load or start that failed.
   Remaining difference: 36 of 73 words differ (288 bytes against 292). Retail moves the
   file id into a0 before it tests StartModule's result and fills the branch slot with that
   move; here the slot takes the copy of the result, so the close call's slot takes the file
   id. */
SceUID LoadModule(const char *name, int partition)
{
    SceKernelLMOption option;
    char path[256];
    int status = 0;
    SceUID fd, mod;
    int ret;

    sprintf(path, "%s%s", g_dataDir, name);
    memset(&option, 0, sizeof(option));
    option.size = sizeof(option);
    option.mpidtext = partition;
    option.flags = 0;
    option.mpiddata = 0;
    option.position = 0;
    ret = sceIoOpen(path, 1, 0);
    fd = ret;
    if (ret < 0)
        return 0;
    ret = sceKernelLoadModuleByID(fd, 0, &option);
    mod = ret;
    if (ret < 0)
        goto closeFile;
    ret = sceKernelStartModule(mod, 0, 0, &status, 0);
    if (ret < 0)
        goto unload;
    sceIoClose(fd);
    return mod;
unload:
    if (mod > 0) {
        sceKernelStopModule(mod, 0, 0, &status, 0);
        sceKernelUnloadModule(mod);
    }
closeFile:
    if (fd > 0)
        sceIoClose(fd);
    return ret;
}

/* @implements 0x0005c8 us LoadSystemModules
   WHAT IT DOES: Points the data folder at the game's data on the disc and loads every system
   module the game uses: the kernel-side helpers, sound, video and audio codecs, networking
   for ad hoc play, movie playback and ATRAC3plus music. */
void LoadSystemModules(void)
{
    SetDataDir("/PSP_GAME/USRDIR/Data/");
    LoadModule("Module/kmodule/ifhandle.prx", 1);
    LoadModule("Module/kmodule/memab.prx", 1);
    LoadModule("Module/kmodule/pspnet_adhoc_auth.prx", 1);
    LoadModule("Module/kmodule/sc_sascore.prx", 1);
    LoadModule("Module/kmodule/videocodec.prx", 1);
    LoadModule("Module/kmodule/audiocodec.prx", 1);
    LoadModule("Module/kmodule/mpegbase.prx", 1);
    LoadModule("Module/module/pspnet.prx", 2);
    LoadModule("Module/module/pspnet_adhoc.prx", 2);
    LoadModule("Module/module/pspnet_adhocctl.prx", 2);
    LoadModule("Module/module/pspnet_adhoc_matching.prx", 2);
    LoadModule("Module/module/mpeg.prx", 2);
    LoadModule("Module/module/libatrac3plus.prx", 2);
}

/* @implements 0x0006b8 us main
   WHAT IT DOES: The game's entry point. It applies the console's language setting, installs the
   exit and power callbacks, lets this thread use the vector unit at the game's priority,
   creates the main loop job, maps the disc, loads the system modules and sets up the pad. Then
   it starts the job, steps it until it reports it is finished, stops it and frees it. */
int main(void)
{
    int language = 0;

    sceUtilityGetSystemParamInt(8, &language);
    _Z14SelectLanguagei(language);
    sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", ExitCallback, 0));
    g_powerCallbackId = sceKernelCreateCallback("PowerCallback", PowerCallback, 0);
    scePowerRegisterCallback(0, g_powerCallbackId);
    sceKernelChangeCurrentThreadAttr(0, 0x4000);
    sceKernelChangeThreadPriority(0, 111);
    g_mainLoopJob = new System::CMainLoopJob;
    g_mainLoopJob->InitSystem();
    sceIoAssign("disc0:", "umd0:", "isofs0:", 1, 0, 0);
    LoadSystemModules();
    sceCtrlSetSamplingMode(1);
    sceCtrlSetSamplingCycle(0);
    g_mainLoopJob->job = g_gameModeJob;
    g_mainLoopJob->Begin();
    while (!g_mainLoopJob->Step())
        ;
    g_mainLoopJob->End();
    delete g_mainLoopJob;
    return 0;
}
