/* The main loop job: brings the game up behind the NOW LOADING text, runs a tick of it at a time, and
   takes it down again.

   A tick is a sixtieth of a second. The original ran up to two further ones without drawing when the
   console was late; here os_frame_wait decides how many ticks are due and returns at once while the
   game is behind, so every tick is a whole one, drawn and shown or not. */
#include <string.h>

#include "net/NetSession.h"
#include "race/MapReflect.h"
#include "rr/rr_math.h"
#include "rr/rr_os.h"
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "sound/Bgm.h"
#include "sound/RadioInterface.h"
#include "sound/Sound.h"
#include "sound/StreamChannels.h"
#include "sound/StreamManager.h"
#include "swg/Swg.h"
#include "system/BackToTitle.h"
#include "system/CustomController.h"
#include "system/DataBase.h"
#include "system/Dither.h"
#include "system/FileIo.h"
#include "system/Graphics.h"
#include "system/GraphicsDraw.h"
#include "system/Language.h"
#include "system/LoadJob.h"
#include "system/MainLoopJob.h"
#include "system/MoviePlayer.h"
#include "system/Pad.h"
#include "system/TextureManager.h"

enum { LOADING_TEXT_SIZE = 12 };        /* the height of a line */

CMainLoopJob *g_mainLoopJob;
CDisplayTiming g_displayTiming;
CCustomController g_pad[1];
CPackage g_soundCommonPackage;
CPackage g_engineSound;
CPackage g_rallyXCommonPackage;
CPackage g_rallyXBgmPackage;
CPackage g_dataBasePackage;
CPackage g_streamCommonPackage;
int32_t g_catchUpFrame;
int32_t g_startupStage;
int32_t g_frameStartHcount;
int32_t g_frameStartTime;

static Matrix s_matrixStacks[8 + 8 + 32];

static CPackage *const s_packages[] = {
    &g_soundCommonPackage, &g_engineSound, &g_rallyXCommonPackage, &g_rallyXBgmPackage,
    &g_dataBasePackage, &g_streamCommonPackage
};

static void Begin(CJob *self) { CMainLoopJob_Begin((CMainLoopJob *)self); }
static int  Step(CJob *self)  { return CMainLoopJob_Step((CMainLoopJob *)self); }
static void End(CJob *self)   { CMainLoopJob_End((CMainLoopJob *)self); }

const CJobVtbl g_CMainLoopJobVtbl = { Begin, Step, End };

/* @from 0x0013d0 0x001514 */
void MainLoopJob_InitStatics(void)
{
    int i;

    CDisplayTiming_Init(&g_displayTiming);
    CCustomController_Init(&g_pad[0]);
    for (i = 0; i < RR_COUNT(s_packages); i++)
        CPackage_Init(s_packages[i]);
}

/* @from 0x001534 */
void MainLoopJob_FiniStatics(void)
{
    int i;

    for (i = RR_COUNT(s_packages) - 1; i >= 0; i--)
        CPackage_Fini(s_packages[i]);
    CCustomController_Fini(&g_pad[0]);
}

void CMainLoopJob_Init(CMainLoopJob *self)
{
    memset(self, 0, sizeof *self);
    self->base.vt = &g_CMainLoopJobVtbl;
}

/* The text of the first screen, in the middle. The original's font had no umlauts: it wrote LADT and
   set two full stops above the A. */
static void DrawLoadingText(void)
{
    const char *text = GetLanguage() == LANG_GERMAN ? "L\xC3\x84" "DT" : g_loadingText[GetLanguage()];
    GfxList *l = BeginCallList();

    gfx_clear(l, GFX_CLEAR_COLOR | GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH, GFX_RGBA(0, 0, 0, 0), 0, 0);
    os_ui_text(l, 240.0f - os_ui_width(text, LOADING_TEXT_SIZE) / 2, 131.0f, LOADING_TEXT_SIZE,
               GFX_RGBA(255, 255, 255, 255), text);
    EndCallList();
}

/* @from 0x000810
   The first things: the drawing, the room for textures, the matrix stacks, and the NOW LOADING text,
   which stays for as long as the loading takes. */
void CMainLoopJob_InitSystem(CMainLoopJob *self)
{
    (void)self;
    InitGraphics(0x180000);
    InitTextureMemory(1000);
    InitMatrixStacks(s_matrixStacks, 8, 8, 32, 0);
    SetClearColor(0);
    DrawLoadingText();
    FlipFrame();
    DrawLoadingText();
}

/* A package of the sounds in the language of the game: _En for those without their own. */
static void LoadSoundPackage(CPackage *p, const char *const names[5])
{
    int i;

    switch (GetLanguage()) {
    case LANG_FRENCH:  i = 1; break;
    case LANG_SPANISH: i = 2; break;
    case LANG_GERMAN:  i = 3; break;
    case LANG_ITALIAN: i = 4; break;
    default:           i = 0; break;
    }
    CPackage_Allocate(p, names[i], NULL, 0);
    CPackage_Load(p, 0);
}

static void PushBank(CPackage *samples, const char *name)
{
    CSound_PushBank(&g_sound, CPackage_FindFile(&g_soundCommonPackage, name), CPackage_FindFile(samples, name),
                    0, NULL);
}

/* @from 0x0009b8
   Starts the game: the pad, the common sounds with their banks, the streams' tables, the databases
   and the packages of the menus and of Rally-X, then the first job. */
void CMainLoopJob_Begin(CMainLoopJob *self)
{
    static const char *const headers[5] = {
        "SoundCommonHD_En", "SoundCommonHD_Fr", "SoundCommonHD_Sp", "SoundCommonHD_Ge", "SoundCommonHD_It"
    };
    static const char *const banks[5] = {
        "SoundCommonBD_En", "SoundCommonBD_Fr", "SoundCommonBD_Sp", "SoundCommonBD_Ge", "SoundCommonBD_It"
    };
    CPackage samples;
    void *table;

    self->frame = 0;
    g_startupStage = 1;
    self->setAtStart8 = true;
    self->setAtStart9 = true;
    self->setAtStart10 = true;
    self->pauseMenuOpen = false;
    self->paused = false;
    self->clearedAtStart13 = false;
    self->catchUp = false;
    CCustomController_Open(&g_pad[0], 0, 10, 5);
    g_debugText.unk_0 = -1;
    g_displayTiming.resetValue60 = -1;
    CPad_InitPad(&g_padReader, 10, 5);
    CDisplayTiming_DisplayTimingSetStub(&g_displayTiming, 256, 8);
    CSequence_InitEnvironment(&g_sequence);
    g_startupStage = 2;

    LoadSoundPackage(&g_soundCommonPackage, headers);
    CSound_Start(&g_sound, CPackage_FindFile(&g_soundCommonPackage, "SndCnfg"));
    CPackage_Init(&samples);
    LoadSoundPackage(&samples, banks);
    PushBank(&samples, "System");
    PushBank(&samples, "RallyX");
    PushBank(&samples, "M_PLAYER");
    CPackage_Release(&samples);
    g_startupStage = 3;

    CSequence_AddScenePlayer(&g_sequence, &g_soundCommonPackage);
    CPackage_Allocate(&g_engineSound, "EngineSoundData", NULL, 0);
    CStreamManager_Create(&g_streamManager);
    CPackage_Allocate(&g_streamCommonPackage, "StreamCommon", NULL, 0);
    CPackage_Load(&g_streamCommonPackage, 0);
    CStreamData_SetPackHeader(g_streamManager.data, 0, CPackage_FindFile(&g_streamCommonPackage, "BgmHeader"));
    CBgm_Init(&g_bgm);
    table = CPackage_FindFile(&g_streamCommonPackage, "DjTbl");
    CRadioInterface_Create(&g_radioInterface, table, CPackage_FindFile(&g_streamCommonPackage, "DjDrive"));
    g_startupStage = 4;

    CPackage_Allocate(&g_dataBasePackage, "DB", NULL, 0);
    CPackage_Load(&g_dataBasePackage, 0);
    CDataBase_Set(&g_courseDataBase, CPackage_FindFile(&g_dataBasePackage, "Course"));
    CDataBase_Set(&g_carDataBase, CPackage_FindFile(&g_dataBasePackage, "Car"));
    CDataBase_Set(&g_raceDataBase, CPackage_FindFile(&g_dataBasePackage, "Race"));
    CDataBase_Set(&g_menuBgmDataBase, CPackage_FindFile(&g_dataBasePackage, "MenuBgm"));
    SelectReflectionScenery();
    SwgHeapInit(0x100000);
    ScreenMgr_Init(&g_screenManager);
    CPackage_Allocate(&g_rallyXCommonPackage, "RallyXCommon", NULL, 0);
    CPackage_Allocate(&g_rallyXBgmPackage, "RallyX_BGM", NULL, 0);
    CPackage_Allocate(&g_menuPackage, AddLanguageSuffix("MainMenuSwg"), NULL, 0);
    CJob_Begin(self->job);
    os_frame_resync();
}

/* @from 0x000f08
   Notes the display's line and the time at which this tick began. */
void CMainLoopJob_StartFrameTiming(CMainLoopJob *self)
{
    int line = os_line();

    (void)self;
    g_frameStartHcount = os_line_total() - line;
    g_frameStartTime = (int32_t)(os_time_low() - (uint32_t)(line * 16683 / OS_LINES));
}

/* @from 0x000f7c
   How much of the tick's sixtieth has gone, in percent. */
float FramePercent(void)
{
    return (float)(int32_t)(os_time_low() - (uint32_t)g_frameStartTime) * 100.0f / 16683.0f;
}

/* @from 0x000fcc
   Whether so many ticks have gone since this one began, five lines short of it. Never for a tick:
   os_line_total stands still at its end. */
int IsBehind(int frames)
{
    return os_line_total() - g_frameStartHcount > frames * OS_LINES - 5;
}

/* @from 0x001014
   How many ticks have gone since this one began; one counts from its 201st line on. */
int FramesElapsed(void)
{
    int t = os_line_total() - g_frameStartHcount - os_line();

    return t / OS_LINES + (t % OS_LINES >= 201);
}

/* @from 0x001088
   The time since the tick began. */
int FrameMicroseconds(void)
{
    return rr_f2i(FramePercent() * 166.83f);
}

/* @from 0x0010b8
   Ends the last tick, waits for the next and runs it. Not 0 once the player has closed the window:
   the main loop ends then. */
int CMainLoopJob_Step(CMainLoopJob *self)
{
    FlipFrame();
    CMainLoopJob_RunFrame(self, true);
    g_catchUpFrame = 1;
    return os_quit_requested();
}

/* @from 0x001154
   A tick: clears the picture, reads the pad, then steps the movie, the network, the job, the loading and the
   sound. first: false for one without drawing. */
int CMainLoopJob_RunFrame(CMainLoopJob *self, bool first)
{
    self->powerTickDefault = true;
    self->catchUp = !first;
    if (!self->catchUp) {
        CMainLoopJob_StartFrameTiming(self);
        self->frameStartTime = (int32_t)os_time_low();
        CountDitherFrame();
        BeginCallList();
        ClearScreen(GFX_CLEAR_COLOR | GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH);
        EndCallList();
    }
    CPad_ReadPad(&g_padReader);
    BackToTitle_Step();
    g_pad[0].base.vt->Update(&g_pad[0].base);
    if (!self->catchUp)
        StepMovie();
    NetSession_Step();
    CJob_Step(self->job);
    CSequence_StepSequence(&g_sequence);
    CSound_Update(&g_sound);
    WaitGraphics();
    self->frame++;
    return 0;
}

/* @from 0x00127c
   Takes the game down as far as it had come up: the job, the network game, the loading, the
   streams and the sound. */
void CMainLoopJob_End(CMainLoopJob *self)
{
    if (self->job) {
        CJob_End(self->job);
        self->job = NULL;
    }
    RemoveDiscMapping();
    if (g_startupStage > 0)
        NetSession_Leave();
    if (g_startupStage >= 2)
        CSequence_ShutdownLoader(&g_sequence);
    if (g_startupStage >= 4) {
        CRadioInterface_Delete(&g_radioInterface);
        CStreamManager_Delete(&g_streamManager);
    }
    if (g_startupStage >= 3) {
        FinishStreamChannel(0);
        CSound_PopAllBanks(&g_sound);
        EndNuSound();
    }
    g_startupStage = 0;
    ShutGraphics();
}

/* @from 0x001380
   Ends the job and begins another. */
void CMainLoopJob_SwitchJob(CMainLoopJob *self, CJob *next)
{
    CJob_End(self->job);
    self->job = next;
    CJob_Begin(self->job);
}
