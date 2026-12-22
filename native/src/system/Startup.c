/* The game's global objects. The original's static constructors made them before main, the files of
   the program one after another from the last to the first; this is their order. Objects that start
   as zeros or with values known when the program is built are not here: their files define them so. */
#include "race/CamSet.h"
#include "race/CarModel.h"
#include "race/DiscVertexTable.h"
#include "race/SlotResetChain.h"
#include "sequence/FadeColourState.h"
#include "sequence/GameSaveData.h"
#include "sequence/InfoBase.h"
#include "sequence/RacePace.h"
#include "sequence/RaceSetup.h"
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "sequence/SingleRaceModeJob.h"
#include "sequence/SwgOverlay.h"
#include "sequence/WirelessBattleModeJob.h"
#include "sound/Sound.h"
#include "swg/SwgPlayer.h"
#include "system/AdhocControl.h"
#include "system/DataBase.h"
#include "system/GameModeJob.h"
#include "system/GamePacketProc.h"
#include "system/LoadJob.h"
#include "system/MainLoopJob.h"
#include "system/NetSession.h"
#include "system/Pad.h"
#include "system/SaveData.h"
#include "system/Startup.h"

void InitStatics(void)
{
    /* The sound's objects lie among the others in the original, but none looks at another. */
    Sound_InitStatics();
    /* The cameras' speeds and tables, the ones of the television cameras among them. */
    RaceCameras_InitStatics();
    RallyXSeedGlobalCtor();
    RunDiscInit();
    BodyRecordConstruct(&g_bodyRecordStorage);
    CDebugText_Init(&g_debugText);
    CAdhocControl_Init(&g_adhocControl);
    CNetSession_Init(&g_netSession);
    GamePacketProc_Init(&g_gamePacketProc);
    SwgPlayerStaticConstruct();
    RacePace_InitStatics();
    InfoBase_InitStatics();
    CDataBase_Init(&g_raceDataBase);
    InitFlareOutlines();
    GameSaveData_InitStatics();
    ScreenManager_InitStatics();
    SwgOverlay_InitStatics();
    RaceSetup_InitStatics();
    WirelessBattleModeJob_InitStatics();
    SingleRaceModeJob_InitStatics();
    GameModeJob_InitStatics();
    CSaveData_Init(&g_saveData);
    SequenceManager_InitStatics();
    CLoadJob_Init(&g_loadJob);
    MainLoopJob_InitStatics();
}

/* The other way, for the objects that own something. */
void FiniStatics(void)
{
    MainLoopJob_FiniStatics();
    CSaveData_Fini(&g_saveData);
    CDataBase_Fini(&g_raceDataBase);
    SwgPlayerStaticDestroy();
    GamePacketProc_Fini(&g_gamePacketProc);
    CNetSession_Fini(&g_netSession);
    CAdhocControl_Fini(&g_adhocControl);
}
