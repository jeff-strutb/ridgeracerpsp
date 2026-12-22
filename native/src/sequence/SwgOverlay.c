/* SwgOverlay.c: the movie over the race (the scene file "Swg"). It is a pause menu of its own, whose texts are
 * the screen manager's; when the player has answered it, it starts over. */
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "sequence/SwgOverlay.h"

CPauseMenu g_swgOverlay;
bool g_swgOverlayRunning;
bool g_swgMessageTaken;

/* @from 0x017b18 0x017b94 0x017bb4 */
void SwgOverlay_InitStatics(void) { CPauseMenu_Init(&g_swgOverlay); }

/* @from 0x017970 */
CPauseMenu *GetSwgOverlay(void) { return &g_swgOverlay; }

/* @from 0x01797c */
void StartSwgOverlay(void)
{
    if (g_swgOverlayRunning)
        return;
    g_swgOverlayRunning = true;
    g_swgMessageTaken = false;
    const SwgData *movie = CSequence_FindNamedData(&g_sequence, "Swg");
    const TexPack *textures = CSequence_FindNamedData(&g_sequence, "SwgTex");
    g_swgOverlay.base.vt->Setup(&g_swgOverlay.base, movie, textures);
    CBaseMenu_SetMessageText(&g_swgOverlay.base, g_screenManager.text, g_screenManager.textTex);
}

/* @from 0x017a20 */
int StepSwgOverlay(void)
{
    if (g_swgMessageTaken) {
        g_swgMessageTaken = false;
        CBaseMenu_RestartMovie(&g_swgOverlay.base);
    }
    if (!CBaseMenu_Step(&g_swgOverlay.base))
        return 0;
    CPauseMenuData data;
    CPauseMenuData_Init(&data);
    g_swgOverlay.base.vt->GetSettings(&g_swgOverlay.base, &data.base, 0);
    int answer = data.answer;
    g_swgMessageTaken = true;
    CPauseMenuData_Fini(&data);
    return answer;
}

/* @from 0x017ad8
   The original then stops the menu's voice, which does nothing (0x09299c). */
void StopSwgOverlay(void)
{
    if (!g_swgOverlayRunning)
        return;
    g_swgOverlayRunning = false;
    g_swgOverlay.base.vt->Close(&g_swgOverlay.base);
}
