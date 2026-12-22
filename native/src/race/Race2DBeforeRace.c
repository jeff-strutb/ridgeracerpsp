/* The pieces of bars and text: the panel before a race, where the player picks the music, and those of the
 * replay and of the music player. */
#include "race/Race2DBeforeRace.h"

#include <stdio.h>

#include "rr/rr_math.h"
#include "rr/rr_os.h"
#include "rr/rr_view.h"
#include "sequence/InfoBase.h"
#include "sequence/MenuMovie.h"
#include "sequence/MenuTouch.h"
#include "sequence/ScreenManager.h"
#include "sequence/SwgOverlay.h"
#include "sound/AvPlayerManager.h"
#include "sound/Bgm.h"
#include "system/CustomController.h"
#include "system/Language.h"
#include "system/Pad.h"

/* ---- values ---- */
const C2DRect g_beforeRaceBars[4] = {
    { 4, 186, 444, 80 }, { 10, 227, 255, 2 }, { 4, 4, 444, 28 }, { 4, 240, 444, 28 },
};
const float g_beforeRaceBarColours[4][4][4] = {
    { { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 } },
    { { 1, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0.1f, 0.1f, 0.1f, 1 }, { 0.1f, 0.1f, 0.1f, 1 } },
    { { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 } },
    { { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0.9f }, { 0, 0, 0, 0 } },
};
const C2DRect g_replayBars[3] = { { 0, 226, 480, 22 }, { 0, 248, 480, 24 }, { 10, 250, 460, 2 } };
const float g_replayBarColours[3][4][4] = {
    { { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 1, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0.1f, 0.1f, 0.1f, 1 }, { 0.1f, 0.1f, 0.1f, 1 } },
};
const C2DRect g_avPlayerBars[5] = {
    { 0, 0, 480, 16 }, { 0, 16, 480, 22 }, { 0, 226, 480, 22 }, { 0, 248, 480, 24 }, { 10, 250, 460, 2 },
};
const float g_avPlayerBarColours[5][4][4] = {
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.01f } },
    { { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.01f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f }, { 0, 0, 0, 0.8f } },
    { { 1, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0.1f, 0.1f, 0.1f, 1 }, { 0.1f, 0.1f, 0.1f, 1 } },
};
ScreenPos g_replayTextPlaces[4] = { { 12, 254 }, { 415, 254 }, { 425, 254 }, { 439, 254 } };
/* By course (CRace2DBase.courseIndex). */
const int32_t g_courseNameTexts[25] = {
    0xc6651b, 0xc66527, 0xc66514, 0xc66520, 0xc66515, 0xc66521, 0xc66517, 0xc66523, 0xc66511,
    0xc6651d, 0xc66519, 0xc66525, 0xc6651c, 0xc66528, 0xc66513, 0xc6651f, 0xc66516, 0xc66522,
    0xc66518, 0xc66524, 0xc66512, 0xc6651e, 0xc6651a, 0xc66526, 0xc66529,
};

/* ---- bars and texts by the window's edges ---- */
/* The corner of the window a point of the original screen is nearest to. */
static int32_t CornerOf(float x, float y)
{
    return (x < 240.0f ? GFX_ANCHOR_LEFT : GFX_ANCHOR_RIGHT) | (y < 136.0f ? GFX_ANCHOR_TOP : GFX_ANCHOR_BOTTOM);
}

static void DrawBar(float x0, float y0, float x1, float y1, const float c[4][4])
{
    SpriteGroupDrawBar(x0, y0, c[0][0], c[0][1], c[0][2], c[0][3], x1, y0, c[1][0], c[1][1], c[1][2], c[1][3],
                       x0, y1, c[2][0], c[2][1], c[2][2], c[2][3], x1, y1, c[3][0], c[3][1], c[3][2], c[3][3]);
}

/* A bar that goes from one side of the screen to the other does so in a window of any width; one that ends
   short of the sides keeps its distance from them. */
static void DrawWideBar(const C2DRect *r, const float c[4][4])
{
    const RrView *view = rr_view();
    int32_t anchor = r->y < 136.0f ? GFX_ANCHOR_TOP : GFX_ANCHOR_BOTTOM;
    float x0 = view->x0, x1 = view->x1, y0 = r->y, y1 = r->y + r->h;

    if (view->tall) {                   /* larger, and past a phone's camera and line to the window's edge */
        float sx, ox, sy, oy;

        rr_view_place(anchor, &sx, &ox, &sy, &oy);
        x0 = (x0 - ox) / sx;
        x1 = (x1 - ox) / sx;
        if (y0 <= 0.0f)
            y0 = (view->y0 - oy) / sy;
        if (y1 >= 272.0f)
            y1 = (view->y1 - oy) / sy;
    }
    gfx_anchor(gfx_frame(), anchor);
    DrawBar(x0 + r->x, y0, x1 - (480.0f - (r->x + r->w)), y1, c);
}

/* ---- the panel before a race ---- */
/* C2DBeforeRace.mode */
enum { PANEL_PLAIN = 0, PANEL_TOUR = 1, PANEL_CUSTOM_TOUR = 2 };
/* C2DBeforeRace.step */
enum { PANEL_WAIT, PANEL_BAR, PANEL_LINE, PANEL_TEXT1, PANEL_TEXT2, PANEL_TEXT3, PANEL_GONE, PANEL_OVER };

/* @from 0x10996c */
int32_t C2DBeforeRace_BindPiece(C2DDecorationBase *base, SwgPlayer *group, C2DList *race)
{
    static const float pos[13] = { 30.0f, 30.0f, 30.0f, 30.0f, 60.0f, 60.0f, -1.0f, -1.0f, -1.0f, 30.0f, 30.0f,
                                   30.0f, 30.0f };
    static const float rate[13] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.2f, 0.2f, 0.15f, 1.0f, 1.0f, 1.0f,
                                    1.0f };
    C2DBeforeRace *self = (C2DBeforeRace *)base;

    C2DDecorationBase_BindPiece(base, group, race);
    for (int32_t i = 0; i < 13; i++) {
        self->pos[i] = pos[i];
        self->rate[i] = rate[i];
    }
    self->fade[0] = self->fade[1] = 0;
    self->fade[3] = self->fade[2] = 1.0f;
    self->course = C2DList_GetRaceMusicMenu(race);
    self->track = CBgm_MenuNumberToGroup(&g_bgm, self->course);
    self->setting = CBgm_MenuNumberToPlaceInGroup(&g_bgm, self->course);
    if (self->setting < 0)
        self->setting = 0;
    self->mode = PANEL_PLAIN;
    if (C2DList_GetRaceKind(race) == 1) {
        if (g_raceInfo && g_raceInfo->customTourRace >= 0)
            self->mode = PANEL_CUSTOM_TOUR;
    } else if (C2DList_GetRaceKind(race) == 4 || C2DList_GetRaceKind(race) == 5) {
        self->mode = PANEL_TOUR;
    }
    self->step = PANEL_WAIT;
    return 1;
}

/* A bar grows to its width in 30 steps of 50. */
static void GrowBar(C2DBeforeRace *self, int32_t i, int32_t next)
{
    int32_t c = self->base.race->blink.time;

    self->fade[i] = (float)((c - self->time) / 50) * (1.0f / 30);
    if (self->fade[i] > 1.0f) {
        self->fade[i] = 1.0f;
        self->time = c;
        self->step = next;
    }
}

/* Text i comes in, and the next step begins at a level of the start. */
static void BringText(C2DBeforeRace *self, int32_t i, int32_t level, int32_t next)
{
    self->pos[i] = (float)((self->base.race->blink.time - self->time) / 50) * self->rate[i];
    if (self->pos[i] > 60.0f)
        self->pos[i] = self->rate[i] + 60.0f;
    if (C2DList_GetStartLevel(self->base.race) == level) {
        self->time = self->base.race->blink.time;
        self->step = next;
    }
}

/* @from 0x109af8
   In a tour the two bars grow and the race's name, course and aim come in. Until the start's level is 16 left
   and right pick the disc of the music (1 to 7), up and down its track (0 to 6). */
int32_t C2DBeforeRace_StepPiece(C2DDecorationBase *base)
{
    C2DBeforeRace *self = (C2DBeforeRace *)base;

    switch (self->step) {
    case PANEL_WAIT:
        if (C2DList_GetStartLevel(base->race) == 1 && self->mode != PANEL_PLAIN) {
            self->time = base->race->blink.time;
            self->step = PANEL_BAR;
        }
        break;
    case PANEL_BAR:
        GrowBar(self, 0, PANEL_LINE);
        break;
    case PANEL_LINE:
        GrowBar(self, 1, PANEL_TEXT1);
        break;
    case PANEL_TEXT1:
        BringText(self, 6, 2, PANEL_TEXT2);
        break;
    case PANEL_TEXT2:
        BringText(self, 7, 3, PANEL_TEXT3);
        break;
    case PANEL_TEXT3:
        BringText(self, 8, 16, PANEL_OVER);
        break;
    case PANEL_GONE:
        self->step = PANEL_OVER;
        break;
    }
    if (C2DList_GetStartLevel(base->race) == 16)
        self->step = PANEL_GONE;
    if (self->step < PANEL_GONE) {
        uint32_t b = g_padReader.repeat;
        int ud = CCustomController_RepeatVertical(&g_pad[0]);
        int lr = CCustomController_RepeatHorizontal(&g_pad[0]);

        os_touch_value_row();           /* up and down change the track */
        /* A tap on the line of the disc or of the track: the first of its two signs goes back, all the rest on. */
        for (int32_t i = 0; i < 4; i++) {
            static const uint32_t press[4] = { OS_PAD_LEFT, OS_PAD_RIGHT, OS_PAD_UP, OS_PAD_DOWN };
            float x0 = i & 1 ? 21.0f : 0.0f, x1 = i & 1 ? 300.0f : 21.0f;

            if (TouchTapped(x0, i < 2 ? 0.0f : 17.0f, x1, i < 2 ? 17.0f : 38.0f,
                            GFX_ANCHOR_RACE | GFX_ANCHOR_LEFT | GFX_ANCHOR_TOP))
                os_touch_press(press[i]);
        }

        if ((b & PAD_LEFT) || lr < 0) {
            if (--self->track <= 0)
                self->track = 7;
            self->setting = 0;
        } else if ((b & PAD_RIGHT) || lr > 0) {
            if (++self->track >= 8)
                self->track = 1;
            self->setting = 0;
        }
        if (self->setting >= 0) {
            if ((b & PAD_UP) || ud > 0) {
                if (--self->setting < 0)
                    self->setting = 6;
            } else if ((b & PAD_DOWN) || ud < 0) {
                if (++self->setting >= 7)
                    self->setting = 0;
            }
        }
    }
    return 0;
}

/* A time as the texts' first three arguments. */
static void SetTimeTexts(C2DDecorationBase *self, CMenuLayer *s, int32_t time)
{
    char text[16];
    int32_t mn, sc, ms;

    C2DDecorationBase_SplitTime(self, time, &mn, &sc, &ms);
    snprintf(text, sizeof text, "%d", mn);
    CMenuLayer_SetText(s, 0, text, 0);
    snprintf(text, sizeof text, "%02d", sc);
    CMenuLayer_SetText(s, 1, text, 0);
    snprintf(text, sizeof text, "%03d", ms);
    CMenuLayer_SetText(s, 2, text, 0);
}

/* @from 0x109f04
   The bars (three; four in a time attack) and the texts (nine, or thirteen with the two records). Each lies by
   the corner of the window it lay by on the original screen. */
void C2DBeforeRace_DrawOverlay(C2DDecorationBase *base)
{
    C2DBeforeRace *self = (C2DBeforeRace *)base;
    C2DList *race = base->race;
    GfxList *l = gfx_frame();
    CMenuLayer *s;
    int32_t n = 9, bars = 3;

    if (!g_raceInfo)
        return;
    s = &GetSwgOverlay()->base;
    if (self->step >= PANEL_GONE)
        return;
    if (C2DList_GetRaceKind(race) == 2) {
        n = 13;
        bars = 4;
    }
    for (int32_t i = 0; i < bars; i++) {
        const C2DRect *r = &g_beforeRaceBars[i];
        int32_t anchor = GFX_ANCHOR_RACE | CornerOf(r->x, r->y);
        float w = r->w;

        if (rr_view()->tall) {          /* it ends in the window */
            float sx, ox, sy, oy;

            rr_view_place(anchor, &sx, &ox, &sy, &oy);
            w = rr_minf(w, (rr_view()->x1 - ox) / sx - r->x);
        }
        gfx_anchor(l, anchor);
        gfx_object(l, &self->fade[i], 0);
        DrawBar(r->x, r->y, r->x + w * self->fade[i], r->y + r->h, g_beforeRaceBarColours[i]);
    }
    gfx_object(l, NULL, 0);
    for (int32_t i = 0; i < n; i++) {
        const OverlayText *it = &g_beforeRaceTexts[i];
        const MusicText *music;
        int32_t text = it->text;
        int32_t id;

        if (self->pos[i] < 0)
            continue;
        switch (i) {
        case 4:                                         /* the disc */
            music = s->vt->GetMusicTextTable(s);
            CMenuLayer_SetTextRef(s, 0, MusicDiscNameTextId(music, self->track));
            break;
        case 5:                                         /* the track, which is the choice */
            music = s->vt->GetMusicTextTable(s);
            self->course = MusicTrackNumber(music, self->track, self->setting + 1);
            CMenuLayer_SetText(s, 0, " ", 0);
            CMenuLayer_SetText(s, 1, " ", 0);
            if (self->track < 6) {
                CMenuLayer_SetTextRef(s, 0, it->base + self->setting);
                CMenuLayer_SetTextRef(s, 1, MusicTextEntry(music, self->course, 0));
            }
            C2DList_SetRaceMusicMenu(race, self->course);
            break;
        case 6:                                         /* the tour and the number of the race */
            if (self->mode == PANEL_CUSTOM_TOUR) {
                text = g_raceInfo->customTourMinutes + 0xb722ec;
                CMenuLayer_SetTextRef(s, 0, g_raceNumberTexts[g_raceInfo->customTourRace]);
            } else {
                id = it->base + C2DList_GetTourNum(race) - 1;
                if (C2DList_GetTourNum(race) >= 40)
                    id = C2DList_GetTourNum(race) + 0xe4f162;
                CMenuLayer_SetTextRef(s, 0, id);
                CMenuLayer_SetTextRef(s, 1, g_raceNumberTexts[C2DList_GetTourSubNum(race)]);
            }
            break;
        case 7:                                         /* the course */
            CMenuLayer_SetTextRef(s, 0, g_courseNameTexts[C2DList_GetCourseIndex(race)]);
            break;
        case 8:                                         /* the place that is needed */
            id = it->base - C2DList_GetQualifyPosition(race) + 1;
            if (self->mode == PANEL_CUSTOM_TOUR)
                id = 0xb722de;
            CMenuLayer_SetTextRef(s, 0, id);
            break;
        case 10:                                        /* the records of the race and of a lap */
            SetTimeTexts(base, s, g_raceInfo->recordTime);
            break;
        case 12:
            SetTimeTexts(base, s, g_raceInfo->recordLapTime);
            break;
        }
        gfx_anchor(l, GFX_ANCHOR_RACE | CornerOf((float)it->x, (float)it->y));
        CMenuLayer_DrawTextFading(s, it->x, it->y, text, race->blink.time % 10 + 480, 1.0f, 1.0f, 1.0f, 1.0f,
                                  self->pos[i], self->rate[i]);
    }
}

/* ---- the replay ---- */
/* @from 0x10a4d4 */
int32_t C2DReplay_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    return 1;
}

/* @from 0x10a4fc */
int32_t C2DReplay_StepPiece(C2DDecorationBase *self)
{
    (void)self;
    return 0;
}

/* @from 0x10a504
   The band along the lower edge with the names of the buttons. Those at the right begin where the language's
   words fit. */
void C2DReplay_DrawOverlay(C2DDecorationBase *self)
{
    static const int32_t left[6] = { 0, 0, 393, 410, 391, 415 };
    int language = GetLanguage();
    GfxList *l = gfx_frame();
    CMenuLayer *s = &GetSwgOverlay()->base;

    (void)self;
    if (language >= 2 && language <= 5) {
        g_replayTextPlaces[1].x = left[language];
        g_replayTextPlaces[2].x = left[language] + 10;
        g_replayTextPlaces[3].x = left[language] + 24;
    }
    for (int32_t i = 0; i < 3; i++)
        DrawWideBar(&g_replayBars[i], g_replayBarColours[i]);
    for (int32_t i = 0; i < 4; i++) {
        const ScreenPos *p = &g_replayTextPlaces[i];

        gfx_anchor(l, CornerOf((float)p->x, (float)p->y));
        CMenuLayer_DrawText(s, p->x, p->y, g_replayTextIds[i], 480, 1.0f, 1.0f, 1.0f, 1.0f);
    }
}

/* ---- the music player ---- */
/* @from 0x10a74c */
int32_t C2DAvPlayer_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DDecorationBase_BindPiece(self, group, race);
    return 1;
}

/* Where the language's texts lie. */
static const OverlayText *AvPlayerTexts(void)
{
    switch (GetLanguage()) {
    case 2: return g_avPlayerTextsLanguage2;
    case 3: return g_avPlayerTextsLanguage3;
    case 4: return g_avPlayerTextsLanguage4;
    case 5: return g_avPlayerTextsLanguage5;
    }
    return g_avPlayerTextsEnglish;
}

/* A text and the corner it lies by. An upright window has no room for what is at the right of the two lines beside
   what is at the left: there it has two lines of its own below them. */
static OverlayText AvPlayerText(int32_t i, int32_t *anchor)
{
    const OverlayText *all = AvPlayerTexts();
    OverlayText t = all[i];

    *anchor = CornerOf((float)t.x, (float)t.y);
    if (!rr_view()->tall || i == 9)
        return t;
    *anchor = GFX_ANCHOR_BOTTOM | GFX_ANCHOR_LEFT;
    switch (i) {
    case 0: case 1: case 11:                            /* the track */
        t.y = 214;
        break;
    case 2: case 3: case 10:                            /* the disc */
        t.y = 196;
        break;
    case 6: case 12: case 14:                           /* shuffle */
        t.x += 12 - all[6].x;
        t.y = 236;
        break;
    case 7: case 13: case 15:                           /* repeat, and at the end of its line play and pause */
        t.x += 12 - all[7].x;
        t.y = 254;
        break;
    default:
        *anchor = GFX_ANCHOR_BOTTOM | GFX_ANCHOR_RIGHT;
        t.x += 387 - all[4].x;
        t.y = 254;
        break;
    }
    return t;
}

/* A tap on what a sign stands for, from it to the next one on its line, presses its button; beside them it does
   nothing. */
static void TapAvPlayer(void)
{
    static const struct {
        int32_t text;
        uint32_t press;
    } sign[7] = {
        { 0, OS_PAD_UP }, { 1, OS_PAD_DOWN }, { 2, OS_PAD_LEFT }, { 3, OS_PAD_RIGHT }, { 4, OS_PAD_CROSS },
        { 6, OS_PAD_TRIANGLE }, { 7, OS_PAD_SQUARE },
    };
    int tall = rr_view()->tall;
    float x, y;

    if (!os_touch_tap(&x, &y))
        return;
    for (int32_t i = 0; i < RR_COUNT(sign); i++) {
        int32_t anchor, beside;
        const OverlayText t = AvPlayerText(sign[i].text, &anchor);
        float x0 = t.x < 20 ? 0.0f : t.x - 1.0f, x1 = 480.0f;
        float y0 = tall ? t.y - 3.0f : t.y < 250 ? 226.0f : 251.0f, y1 = tall ? t.y + 15.0f : t.y < 250 ? 251.0f : 273.0f;

        for (int32_t k = 0; k < RR_COUNT(sign); k++) {
            const OverlayText next = AvPlayerText(sign[k].text, &beside);
            if (next.y == t.y && next.x > t.x && next.x - 1.0f < x1 && (!tall || beside == anchor))
                x1 = next.x - 1.0f;
        }
        if (TouchTapped(x0, y0, x1, y1, anchor)) {
            os_touch_press(sign[i].press);
            return;
        }
    }
    os_touch_take();
}

/* @from 0x10a774 */
int32_t C2DAvPlayer_StepPiece(C2DDecorationBase *self)
{
    (void)self;
    os_touch_value_row();               /* up and down change the track */
    TapAvPlayer();
    return 0;
}

/* @from 0x10a77c
   A band along the upper edge with the tune's artist, and one along the lower with its disc and title and
   the names of the buttons. */
void C2DAvPlayer_DrawOverlay(C2DDecorationBase *self)
{
    /* the last three in an upright window */
    static const C2DRect tallBars[3] = { { 0, 172, 480, 20 }, { 0, 192, 480, 80 }, { 10, 231, 460, 2 } };
    GfxList *l = gfx_frame();
    CMenuLayer *s = (CMenuLayer *)GetMainMenu();
    int32_t track = g_avPlayer.curTrack;
    int32_t title = g_avPlayer.trackNumber;

    (void)self;
    for (int32_t i = 0; i < 5; i++)
        DrawWideBar(i >= 2 && rr_view()->tall ? &tallBars[i - 2] : &g_avPlayerBars[i], g_avPlayerBarColours[i]);
    for (int32_t i = 0; i < 16; i++) {
        int32_t anchor;
        const OverlayText it = AvPlayerText(i, &anchor);
        int32_t text = it.text;

        switch (i) {
        case 9:
            CMenuLayer_SetTextRef(s, 0, MusicTextEntry(s->vt->GetMusicTextTable(s), title, 1));
            break;
        case 10:
            CMenuLayer_SetTextRef(s, 0, MusicDiscNameTextId(s->vt->GetMusicTextTable(s), g_avPlayer.curDisc));
            break;
        case 11:
            if (track >= 0)
                CMenuLayer_SetTextRef(s, 0, it.base + track);
            else
                CMenuLayer_SetText(s, 0, "", 0);
            CMenuLayer_SetTextRef(s, 1, MusicTextEntry(s->vt->GetMusicTextTable(s), title, 0));
            break;
        case 14:                                        /* ON lies before OFF */
            text -= g_avPlayer.shuffle != 0;
            break;
        case 15:
            text -= g_avPlayer.repeat != 0;
            break;
        }
        gfx_anchor(l, anchor);
        CMenuLayer_DrawText(s, it.x, it.y, text, 480, 1.0f, 1.0f, 1.0f, 1.0f);
    }
}

/* ---- the slots of the three ---- */
#define TEXT_PIECE(T, KIND) \
    int32_t T##_PieceKind(C2DDecorationBase *self) { (void)self; return KIND; } \
    int32_t T##_Draw(C2DDecorationBase *self) { (void)self; return 1; } \
    const C2DDecorationBaseVtbl T##_vtbl = { \
        .Fini = C2DDecorationBase_Fini, .Delete = C2DDecorationBase_Delete, .PieceKind = T##_PieceKind, \
        .SpriteCount = C2DDecorationBase_SpriteCount, .SpriteHandle = C2DDecorationBase_SpriteHandle, \
        .BindPiece = T##_BindPiece, .Draw = T##_Draw, .StepPiece = T##_StepPiece, .DrawOverlay = T##_DrawOverlay, \
        .SpriteSlot = C2DDecorationBase_SpriteSlot, .SpriteSetName = C2DDecorationBase_SpriteSetName, \
        .SlideIn = C2DDecorationBase_SlideIn, .anchor = GFX_ANCHOR_BOTTOM | GFX_ANCHOR_LEFT, \
    }; \
    void T##_Init(T *self) \
    { \
        C2DDecorationBase_Init(&self->base); \
        self->base.vt = &T##_vtbl; \
    }

/* @from 0x10aaf4 0x109af0 */
TEXT_PIECE(C2DBeforeRace, PIECE_BEFORE_RACE)
/* @from 0x10ab34 0x10a4f4 */
TEXT_PIECE(C2DReplay, PIECE_REPLAY)
/* @from 0x10ab74 0x10a76c */
TEXT_PIECE(C2DAvPlayer, PIECE_AV_PLAYER)
