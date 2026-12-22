/* The way into the Rally-X game from the title: start, a frame, stop. */
#include "sequence/RallyXSetup.h"

#include "rr/rr_os.h"
#include "sequence/RallyX.h"
#include "sequence/SpriteDisplayList.h"
#include "system/Graphics.h"
#include "system/MainLoopJob.h"
#include "system/Pad.h"
#include "system/TextureManager.h"

/* The number of the game's one texture. */
enum { RALLYX_TEXTURE = 0x5000000 };

static bool s_running;

int RallyXRunning(void) { return s_running; }

/* @from 0x0e7768 */
void RallyXStart(int demo)
{
    static const char *const name[6] = { "Map1", "Map2", "Map3", "Map4", "Map5", "Map6" };

    EnterTextureFile(CPackage_FindFile(&g_rallyXCommonPackage, "RallyXTex"), RALLYX_TEXTURE);
    for (int i = 0; i < 6; i++)
        g_rallyXMaps[i] = CPackage_FindFile(&g_rallyXCommonPackage, name[i]);
    RallyXBegin(demo);
    s_running = true;
    g_rallyXRandomSeed = FrameMicroseconds();
}

/* @from 0x0e7858
   The picture lies in the middle of the window; its own clipping keeps the window around it black. (An upright
   window has it in pieces: RallyX.c.) */
int RallyXFrame(void)
{
    static const struct {
        uint32_t button;
        int bit;
    } pad[10] = {
        { PAD_UP, 1 }, { PAD_DOWN, 2 }, { PAD_LEFT, 4 }, { PAD_RIGHT, 8 }, { PAD_CIRCLE, 0x10 },
        { PAD_START, 0x20 }, { PAD_R, 0x40 }, { PAD_L, 0x80 }, { PAD_CROSS, 0x100 }, { PAD_TRIANGLE, 0x200 },
    };
    int bits = 0;
    GfxList *l;

    os_touch_swipe_steers();
    for (int i = 0; i < RR_COUNT(pad); i++)
        if (g_padReader.buttons & pad[i].button)
            bits |= pad[i].bit;
    RallyXStep(bits);
    l = BeginCallList();
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_object(l, NULL, 0);
    SelectTexture(RALLYX_TEXTURE);
    gfx_tex_filter(l, GFX_NEAREST, GFX_NEAREST);
    gfx_enable(l, GFX_BLEND);
    SetSpriteListCursor(l);
    RallyXClearTall();
    RallyXDraw();
    gfx_place(l, 1.0f, 0.0f, 1.0f, 0.0f);
    gfx_scissor(l, 0, 0, 479, 271);
    EndCallList();
    return g_rallyXDemo && g_rallyXGameEnded;
}

/* @from 0x0e798c */
void RallyXStop(void)
{
    s_running = false;
    RallyXEnd();
    ReleaseTexture(RALLYX_TEXTURE);
}
