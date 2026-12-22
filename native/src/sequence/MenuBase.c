/* MenuBase.c: what the menus share: opening a movie with its pictures, a tick of it, and its text. */
#include <stdlib.h>
#include <string.h>

#include "MenuInt.h"
#include "rr/rr_gfx.h"
#include "rr/rr_view.h"
#include "sequence/MenuTouch.h"
#include "sound/SeBank.h"
#include "system/MainLoopJob.h"
#include "system/Pad.h"

float g_menuScrollStep = 1.0f;
uint32_t g_menuFrames;
uint32_t g_menuRandomSeed;
bool g_menuRandomSeeded;
bool g_resumedFromSleep;

/* The buttons of the sequence that is entered at the top of the main menu, one after another. */
static const uint16_t s_sequence[7] = { PAD_LEFT, PAD_UP, PAD_L, PAD_RIGHT, PAD_SQUARE, PAD_TRIANGLE, PAD_R };
static uint32_t s_sequenceLastPad;
static int32_t s_sequenceStep;

/* @from 0x06c530 */
void MarkResumedFromSleep(void) { g_resumedFromSleep = true; }

uint32_t MenuRandom(void)
{
    if (!g_menuRandomSeeded) {
        g_menuRandomSeeded = true;
        g_menuRandomSeed = g_menuFrames;
    }
    g_menuRandomSeed = g_menuRandomSeed * 1664525u + 1013904223u;
    return g_menuRandomSeed;
}

/* ---- opening and closing ---- */
/* @from 0x06c540 0x06c568 */
void CBaseMenu_Init(CBaseMenu *self)
{
    self->vt = &g_CBaseMenuVtbl;
    SwgMovieConstruct(menu_player(self));
}

/* @from 0x06c590 0x06c5b8 */
void CBaseMenu_Fini(CBaseMenu *self)
{
    self->vt = &g_CBaseMenuVtbl;
    SwgMovieDestruct(menu_player(self));
}

/* @from 0x06c5e0 */
void CBaseMenu_Delete(CBaseMenu *self)
{
    CBaseMenu_Fini(self);
    free(self);
}

void MenuFillTextures(TexFile **table, int n, const TexPack *textures)
{
    for (int i = 0; textures && i < textures->count; i++) {
        const TexPackEntry *e = &textures->entry[i];
        if (e->slot >= 0 && e->slot < n)
            table[e->slot] = RelocateTextureFile(e->file);
    }
}

void MenuDropTextures(TexFile *const *table, int n)
{
    for (int i = 0; i < n; i++)
        if (table[i])
            DropTextureFile(table[i]);
}

void MenuOpenMovie(CBaseMenu *self, CSwgSub *hook, const SwgData *movie, const TexPack *textures,
                   TexFile **table, int n)
{
    SwgPlayer *p = menu_player(self);
    SwgMovieInit(p);
    p->hook = hook;
    memset(table, 0, (size_t)n * sizeof *table);
    MenuFillTextures(table, n, textures);
    SwgMovieCreate(p, movie, (void *const *)table, 0, NULL, NULL, NULL);
    if (!p->movie)
        return;
    SwgMovieSetCallback(p, PlayMenuMovieSound, NULL);
    gfx_cut();
}

/* @from 0x06c91c */
void CBaseMenu_RestartMovie(CBaseMenu *self) { SwgMovieRestart(menu_player(self)); }

/* @from 0x06c938 */
void MenuSetPaused(CBaseMenu *self, int paused) { SwgMovieSetPaused(menu_player(self), paused); }

/* @from 0x06c954 */
void CBaseMenu_SetMessageText(CBaseMenu *self, const void *text, const TexPack *pages)
{
    SwgPlayer *p = menu_player(self);
    if (!p->movie)
        return;
    SwgMovieAttachMessageText(p, (void *)text);
    MenuFillTextures(self->textures, MENU_FONT_PAGES, pages);
    SwgMovieSetTextureTable(p, (void *const *)self->textures);
}

/* ---- a tick ---- */
/* Left, up, L, right, square, triangle, R at the top of the main menu: MENU_TAKE_CODE. A button that is not
   the next one starts it over. */
static void step_sequence(CBaseMenu *self)
{
    if (self->vt->TakeResult(self, MENU_TAKE_GROUP) != 1 || self->codeEntered) {
        s_sequenceStep = 0;
        return;
    }
    uint32_t pad = g_padReader.buttons;
    if (pad && pad != s_sequenceLastPad) {
        if (!(pad & s_sequence[s_sequenceStep]))
            s_sequenceStep = 0;
        else if (++s_sequenceStep == RR_COUNT(s_sequence)) {
            s_sequenceStep = 0;
            CSeBank_Play(CSeBank_GetInstance(), 10);
            self->codeEntered = true;
        }
    }
    s_sequenceLastPad = pad;
}

/* @from 0x06c61c */
int CBaseMenu_Step(CBaseMenu *self)
{
    SwgPlayer *p = menu_player(self);
    if (!p->movie)
        return 1;
    if (self->moviePlaying) {
        self->vt->StepMovie(self);
        return 0;
    }
    self->scrolling = false;
    if (!g_mainLoopJob->paused) {
        SwgMovieStep(p);
        SwgMovieSendPad(p);
        step_sequence(self);
    }
    if (self->moviePlaying)
        return 0;
    if (g_mainLoopJob->catchUp) {
        g_menuScrollStep += 1.0f;
        MenuTouchHold();
        return 0;
    }
    if (self->vt->StepTakeover(self))
        return 0;

    GfxList *l = gfx_frame();
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_tex_wrap(l, 0, 0);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    g_menuFrames++;
    SwgMovieDraw(p);
    if (!g_mainLoopJob->paused)
        MenuTouchStep(self);
    g_menuScrollStep = 1.0f;
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_tex_wrap(l, 1, 1);

    self->vt->StepPad(self);
    if (!self->scrolling) {
        self->scroll = 0;
        self->scrollWait = 0;
    }
    g_resumedFromSleep = false;
    return p->state;
}

/* ---- the text ---- */
/* @from 0x06ca64 */
void CMenuLayer_SetTextRef(CMenuLayer *self, int slot, int text)
{
    SwgSetTextRef(SwgMovieGetTextDrawer(menu_player(self)), slot, text);
}

/* @from 0x06caa8 */
void CMenuLayer_SetText(CMenuLayer *self, int slot, const char *s, int unused)
{
    SwgSetText(SwgMovieGetTextDrawer(menu_player(self)), slot, s, unused);
}

/* @from 0x06cafc */
int CMenuLayer_CountTextLines(CMenuLayer *self, int text, int width)
{
    return SwgCountTextLines(SwgMovieGetTextDrawer(menu_player(self)), text, width);
}

/* The message drawer, with the state its glyphs want. Whoever wants a text to move smoothly names it with
   SwgNameDrawing. */
static SwgTextDrawer *begin_text(CMenuLayer *self)
{
    GfxList *l = gfx_frame();
    gfx_object(l, NULL, 0);
    gfx_enable(l, GFX_TEXTURE);
    return SwgMovieGetTextDrawer(menu_player(self));
}
static int end_text(int drawn)
{
    gfx_disable(gfx_frame(), GFX_TEXTURE);
    return drawn;
}
#define PAGES(self) ((void *const *)(self)->textures)

/* @from 0x06cb40 */
int CMenuLayer_DrawText(CMenuLayer *self, int x, int y, int text, int width, float r, float g, float b, float a)
{
    return end_text(SwgDrawText(begin_text(self), x, y, r, g, b, a, text, width, PAGES(self)));
}

/* @from 0x06cc1c */
int CMenuLayer_DrawTextCentred(CMenuLayer *self, int x, int y, int text, int width,
                               float r, float g, float b, float a)
{
    return end_text(SwgDrawTextCentred(begin_text(self), x, y, r, g, b, a, text, width, PAGES(self)));
}

/* @from 0x06ccf8 */
int CMenuLayer_DrawTextScaled(CMenuLayer *self, int x, int y, int text, int width, float sx, float sy,
                              float r, float g, float b, float a)
{
    return end_text(SwgDrawTextScaled(begin_text(self), x, y, sx, sy, r, g, b, a, text, width, PAGES(self)));
}

/* @from 0x06cdf4 */
int CMenuLayer_DrawTextFading(CMenuLayer *self, int x, int y, int text, int width,
                              float r, float g, float b, float a, float from, float step)
{
    return end_text(SwgDrawTextFading(begin_text(self), x, y, r, g, b, a, text, width, PAGES(self), from, step));
}

/* @from 0x06cef0 */
int CMenuLayer_DrawTextScrolling(CMenuLayer *self, int x, int y, int text, int width, int gap, float *scroll,
                                 float r, float g, float b, float a)
{
    return end_text(SwgDrawTextScrolling(begin_text(self), x, y, r, g, b, a, text, width, gap, PAGES(self),
                                         scroll));
}

int MenuLineRoom(void) { return rr_view()->tall ? (int)(MENU_LINE_WIDTH / SWG_HELP_SCALE) - 8 : MENU_LINE_WIDTH; }

int MenuDrawLongLine(CBaseMenu *self, int x, int y, float r, float g, float b, float a, int text,
                     int back, int fast)
{
    if (self->scrollWait > 120) {
        if (back)
            self->scroll += g_menuScrollStep;
        else
            self->scroll -= fast ? g_menuScrollStep + g_menuScrollStep : g_menuScrollStep;
    } else
        self->scrollWait++;
    SwgDrawTextScrollingLine(SwgMovieGetTextDrawer(menu_player(self)), x, y, r, g, b, a, text, 0, MENU_LINE_WIDTH, 150,
                             PAGES(self), &self->scroll);
    return 1;
}

/* ---- the base's virtual methods ---- */
/* @from 0x076a44 */
void CBaseMenu_SetTextures(CBaseMenu *self, const TexPack *textures) { (void)self; }
/* @from 0x076a4c */
void CBaseMenu_AddTextures(CBaseMenu *self, const TexPack *textures) { (void)self; }
/* @from 0x076a54 */
void CBaseMenu_RemoveTextures(CBaseMenu *self, const TexPack *textures) { (void)self; }
/* @from 0x076a5c */
void BaseMenuStepMovie(CBaseMenu *self) { (void)self; }
/* @from 0x076a64 */
int CBaseMenu_TakeResult(CBaseMenu *self, int kind) { return 0; }
/* @from 0x076a6c */
void CBaseMenu_ShowWirelessLanError(CBaseMenu *self) { (void)self; }
/* @from 0x076a74 */
void CBaseMenu_ShowWirelessSwitchOffType2(CBaseMenu *self) { (void)self; }
/* @from 0x076a7c */
void CBaseMenu_ShowWirelessCError(CBaseMenu *self) { (void)self; }
/* @from 0x076a84 */
int BaseMenuStepTakeover(CBaseMenu *self) { return 0; }
/* @from 0x076a8c */
void CBaseMenu_StepPad(CBaseMenu *self) { (void)self; }
/* @from 0x076a94 */
void BaseMenuReleaseCarModel(CBaseMenu *self) { (void)self; }
/* @from 0x076a9c */
void BaseMenuLoadingFinished(CBaseMenu *self) { (void)self; }
/* @from 0x076aa4 */
void BaseMenuRallyXLoaded(CBaseMenu *self) { (void)self; }
/* @from 0x076aac */
const StartMenuRecord *BaseMenuGetStartMenuRecord(CBaseMenu *self) { return NULL; }
/* @from 0x076ab4 */
const MusicText *BaseMenuGetMusicTextTable(CBaseMenu *self) { return NULL; }
/* @from 0x076abc */
void BaseMenuSetCourse(CBaseMenu *self, int course) { (void)self; }
/* @from 0x076ac4 */
int BaseMenuGetCourse(CBaseMenu *self) { return 0; }

/* The four without a body are pure in the original: every menu has its own. */
const CBaseMenuVtbl g_CBaseMenuVtbl = {
    .Fini = CBaseMenu_Fini, .Delete = CBaseMenu_Delete, .SetTextures = CBaseMenu_SetTextures,
    .AddTextures = CBaseMenu_AddTextures, .RemoveTextures = CBaseMenu_RemoveTextures,
    .StepMovie = BaseMenuStepMovie, .TakeResult = CBaseMenu_TakeResult,
    .ShowWirelessLanError = CBaseMenu_ShowWirelessLanError,
    .ShowWirelessSwitchOffType2 = CBaseMenu_ShowWirelessSwitchOffType2,
    .ShowWirelessCError = CBaseMenu_ShowWirelessCError, .StepTakeover = BaseMenuStepTakeover,
    .StepPad = CBaseMenu_StepPad, .ReleaseCarModel = BaseMenuReleaseCarModel,
    .LoadingFinished = BaseMenuLoadingFinished, .RallyXLoaded = BaseMenuRallyXLoaded,
    .GetStartMenuRecord = BaseMenuGetStartMenuRecord, .GetMusicTextTable = BaseMenuGetMusicTextTable,
    .SetCourse = BaseMenuSetCourse, .GetCourse = BaseMenuGetCourse,
};

/* ---- the object behind a movie ---- */
/* @from 0x076acc 0x076af4 0x076b3c 0x076b64 0x076bac 0x076bd4 0x076ce4 0x076d0c 0x076e30 0x076e58 */
void MenuSub_Fini(CSwgSub *self) { self->vt = &g_CSwgSubVtbl; }
int MenuSub_AnswerIndexedQuery(CSwgSub *self, int id, int index)
{
    return g_CSwgSubVtbl.answerIndexedQuery(self, id, index);
}
float MenuSub_AnswerFloatQuery(CSwgSub *self, int id) { return g_CSwgSubVtbl.answerFloatQuery(self, id); }
void MenuSub_HandleFloatEvent(CSwgSub *self, int id, float value)
{
    g_CSwgSubVtbl.handleFloatEvent(self, id, value);
}
void MenuSub_DrawModel(CSwgSub *self, int number) { g_CSwgSubVtbl.drawModel(self, number); }
void MenuSub_EmptySlot8(CSwgSub *self) { g_CSwgSubVtbl.emptySlot8(self); }
int MenuSub_DrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a)
{
    return g_CSwgSubVtbl.drawItem(self, name, x, y, r, g, b, a);
}
void MenuSub_HandleCommand(CSwgSub *self, const char *name) { g_CSwgSubVtbl.handleCommand(self, name); }
