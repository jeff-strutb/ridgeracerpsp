/* MenuMainScene.c: the cars in the main menu: the one on the turntable, and the presentation of those won. */
#include <stdio.h>
#include <stdlib.h>

#include "MenuInt.h"
#include "race/SpeedUnit.h"
#include "rr/rr_math.h"
#include "rr/rr_view.h"
#include "sequence/MenuMain.h"
#include "sound/MenuBgm.h"
#include "sound/StreamChannels.h"
#include "system/FontText.h"
#include "system/GraphicsDraw.h"
#include "system/Language.h"
#include "system/Pad.h"

enum { REFLECTION = 1911 };
enum { SCENE_CAR_AND_COLOUR = 1, SCENE_CAR = 2, SCENE_WON_CARS = 3, SCENE_CHOSEN_CAR = 4, SCENE_WIRELESS = 5 };

static void begin_2d(GfxList *l)
{
    gfx_object(l, NULL, 0);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_enable(l, GFX_BLEND);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_enable(l, GFX_TEXTURE);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    gfx_tex_level(l, GFX_LEVEL_AUTO, 0.0f);
}

static int clamp255(int v) { return v > 255 ? 255 : v; }

/* ---- the cars just won ---- */
/* The whole window in black, alpha 0 to 255. */
static void draw_black(int alpha)
{
    static const Pos16 screen[2] = { { 0, 0, 0 }, { 480, 272, 0 } };
    DrawRect2D(screen, (GfxColor)alpha << 24);
}

/* A text whose glyphs come in one after another, from a frame of the presentation on. */
static void draw_won_text(CMainMenu *m, int from, int x, int y, float alpha, int text)
{
    if (m->viewerFrame > (float)from)
        SwgDrawTextFading(SwgMovieGetTextDrawer(menu_player(&m->base)), x, y, 1.0f, 1.0f, 1.0f, alpha, text, 480,
                          (void *const *)m->base.textures,
                          (float)((double)(m->viewerFrame - (float)from) * 0.1), 0.2f);
}

/* What is written over the presentation. It keeps to the window's edges: the maker and the heading to the top
   left, the car's name and figures below a line to the bottom left, the button's help to the bottom right. */
static void draw_won_car_texts(CMainMenu *m, GfxList *l)
{
    const StartMenuRecord *rec = &m->record;
    SwgTextDrawer *text = SwgMovieGetTextDrawer(menu_player(&m->base));
    const float frame = m->viewerFrame;
    const int car = m->newCars.item[m->viewerIndex];
    /* in an upright window all is larger, and the button's help needs the lowest line for itself */
    const RrView *view = rr_view();
    const int up = view->tall ? 20 : 0;

    if (frame > 360.0f) {
        static const Pos16 corner[2] = { { 0, 0, 0 }, { 96, 128, 0 } };
        static const UV16 uv[2] = { { 0, 0 }, { 96, 128 } };
        TexFile *maker = m->textures[kMakerPictureOrder[rec->carMaker[car]]];
        int alpha = clamp255((int)((frame - 360.0f) * 255.0f / 60.0f));
        gfx_anchor(l, GFX_ANCHOR_LEFT | GFX_ANCHOR_TOP);
        if (maker) {
            SendTextureToGe(maker, 0);
            DrawTexturedRect2D(corner, uv, (GfxColor)alpha << 24 | 0xffffff);
        }
        /* The line runs to ten pixels before the window's right edge. */
        float length = view->w / view->edge_k - 20.0f;
        int width = (int)rr_minf((frame - 360.0f) * length / 90.0f, length);
        Pos16 line[2] = { { 10, (uint16_t)(250 - up), 0 }, { (uint16_t)(width + 10), (uint16_t)(251 - up), 0 } };
        gfx_anchor(l, GFX_ANCHOR_LEFT | GFX_ANCHOR_BOTTOM);
        DrawRect2D(line, 0xffffffff);
    }
    gfx_enable(l, GFX_TEXTURE);

    gfx_anchor(l, GFX_ANCHOR_RIGHT | GFX_ANCHOR_BOTTOM);
    int language = GetLanguage();
    SwgDrawText(text, language == LANG_FRENCH || language == LANG_GERMAN ? 390 : 420, 254, 1.0f, 1.0f, 1.0f, 1.0f,
                5008002, 480, (void *const *)m->base.textures);

    gfx_anchor(l, GFX_ANCHOR_LEFT | GFX_ANCHOR_TOP);
    float alpha = 1.0f;
    if (frame > 240.0f)
        alpha -= (frame - 240.0f) / 60.0f;
    draw_won_text(m, 30, 50, 70, alpha < 0.0f ? 0.0f : alpha, 5008001);

    gfx_anchor(l, GFX_ANCHOR_LEFT | GFX_ANCHOR_BOTTOM);
    if (frame > 480.0f) {
        SwgSetTextRef(text, 0, rec->carClass[car] + 14004004);
        SwgSetTextRef(text, 1, car + 14002000);
        draw_won_text(m, 480, 12, 226 - up, 1.0f, 3003007);
    }
    if (frame > 630.0f) {
        SwgSetTextRef(text, 0, rec->carDriftType[car] + 14004001);
        draw_won_text(m, 630, 12, 254 - up, 1.0f, 3003008);
    }
    if (frame > 700.0f) {
        char speed[16];
        snprintf(speed, sizeof speed, "%d", ConvertSpeed(rec->carMaxSpeed[car]));
        SwgSetText(text, 0, speed, 0);
        draw_won_text(m, 700, 150, 254 - up, 1.0f, 3003009);
    }
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
}

/* The last car's part is over: the viewer goes, and the music comes back. */
static void end_won_cars(CMainMenu *m)
{
    m->newCars.count = 0;
    m->viewerIndex = 0;
    RcoViewer_Fini(m->viewer);
    free(m->viewer);
    m->viewer = NULL;
    m->newCars.item[0] = -1;
    m->viewerDone = true;
    CMenuBgm_Start(&g_menuBgm, m->musicMode, m->musicPart);
}

static void draw_won_cars(CMainMenu *m)
{
    gfx_place(gfx_frame(), 1.0f, 0.0f, 1.0f, 0.0f);     /* the whole window is theirs */
    RcoViewer *viewer = m->viewer;
    if (!viewer || m->viewerIndex == m->newCars.count)
        return;
    if (m->viewerFrame == -3.0f) {
        if (m->viewerWaiting)
            return;
        m->viewerIndex++;
        m->viewerWaiting = true;
        FinishStreamChannel(0);
        if (m->viewerIndex == m->newCars.count)
            end_won_cars(m);
        return;
    }
    GfxList *l = gfx_frame();
    if (m->viewerFrame >= 0.0f) {
        RcoViewerDraw(viewer, m->viewerFrame);
        l = gfx_frame();
        begin_2d(l);
        draw_won_car_texts(m, l);
        if (m->viewerFrame < 100.0f)
            draw_black(clamp255((int)(255.0f - m->viewerFrame * 255.0f / 100.0f)));
        float fade = RcoViewerLength(viewer) - 100.0f;
        if (fade <= m->viewerFrame)
            draw_black(clamp255((int)((m->viewerFrame - fade) * 255.0f / 100.0f)));
    } else {
        begin_2d(l);
        draw_black(255);
        gfx_enable(l, GFX_TEXTURE);
    }
    m->viewerFrame += 1.0f;
    if ((g_padReader.pressed & (PAD_CIRCLE | PAD_CROSS)) && m->viewerFrame > 0.0f)
        m->viewerFrame = RcoViewerLength(viewer);
    if (RcoViewerLength(viewer) <= m->viewerFrame) {
        m->viewerFrame = -6.0f;
        RcoViewerFree(viewer);
    }
}

/* ---- the car on the turntable ---- */
/* The original's camera shows all of its 480 x 272 with the car in the page's place for it. Here that is a frame of
   its own in the middle of the window, where the menu is: neither the window's shape nor the player's field of
   view changes the car's size and place among the texts. The frame is a pixel larger all round, and sees as much
   more, because 480 x 272 would stand for the whole window; what passes its edges is not cut off. */
enum { FRAME_W = 482, FRAME_H = 274 };
static void aim_camera(CView *v, int number)
{
    Vec4 eye = { -910.0f, 1160.0f, 4680.0f, 0.0f };
    float down = -0.23f, degrees = 60.0f;
    if (number == SCENE_CHOSEN_CAR) {
        eye.y = 1500.0f;
        eye.z = 5680.0f;
        down = -0.2f;
        degrees = 45.0f;
    }
    v->ownFrame = 1;
    v->halfFov = degrees * 3.1415927f / 180.0f * 0.5f;
    v->scale = 1.0f / TanRational(v->halfFov) * (272.0f / FRAME_H);
    v->aspect = (float)FRAME_W / FRAME_H;
    v->zNear = 300.0f;
    v->zFar = 2000000.0f;
    v->x = v->y = 2048;
    v->w = v->widthSign * FRAME_W;
    v->h = FRAME_H;
    v->halfW = FRAME_W * 0.5f;
    v->halfH = FRAME_H * 0.5f;
    v->pos = eye;
    gfx_anchor(gfx_frame(), GFX_ANCHOR_CENTRE);
    CView_SetEuler(v, -down, -0.0f, -0.0f);
    CView_Apply(v);
}

/* The car is in its own colour, or the one chosen for it. */
static void paint_car(CMainMenu *m, int car)
{
    CCarModel *model = m->carModel;
    const CModelHeader *file = model->model.data;
    int set = m->record.carGrade[car], colour = m->options.bodyColour[car];
    if (set == 3)
        set = 0;
    if (colour == 0) {
        if (!file)
            return;
        model->model.colour[2] = model->model.colour[3] = file->colour2[set] & 0xffffff;
        PaintBody(&model->res, file->colour[set][0], file->colour[set][1], file->colour[set][2]);
    } else {
        model->model.colour[2] = model->model.colour[3] = GetLightColourPacked(colour - 1);
        PaintBody(&model->res, GetBodyColourRed(colour - 1), GetBodyColourGreen(colour - 1),
                  GetBodyColourBlue(colour - 1));
    }
}

/* "03/25]" and its bracket; SELECT takes the next colour. */
static void draw_colour_number(CMainMenu *m, int car)
{
    int32_t *colour = &m->options.bodyColour[car];
    char text[32];
    TextStyle style;

    begin_2d(gfx_frame());
    ResetStyle(&style);
    SelectFirstGlyphSet(&style);
    SetTextures(&style, m->base.textures);
    snprintf(text, sizeof text, "%02d/25]", *colour + 1);
    DrawKanaProportional(&style, 474, 38, 0.0f, 0.0f, 0.0f, 1.0f, 2, text);
    DrawKanaProportional(&style, 428, 38, 0.0f, 0.0f, 0.0f, 1.0f, 2, "[");
    if ((g_padReader.pressed & PAD_SELECT) && m->screen != 551) {
        ++*colour;
        if ((uint32_t)*colour >= 25)
            *colour = 0;
    }
}

/* @from 0x0702cc */
void MainMenuDrawScene(CSwgSub *self, int number)
{
    static int s_lastNumber;
    CMainMenuSub *sub = (CMainMenuSub *)self;
    CMainMenu *m = sub->owner;
    CCarModel *model = m->carModel;
    CModel *body = &model->model;

    if (number == SCENE_WON_CARS) {
        draw_won_cars(m);
        return;
    }
    if (!m->carWanted || !m->carModelReady)
        return;
    if (number == SCENE_CAR_AND_COLOUR && m->screen != 555 && m->musicMode == 3 && !m->musicChanged) {
        m->musicPart = 2;
        m->musicChanged = true;
    }
    if (number != s_lastNumber)                 /* another camera */
        gfx_object_cut(model);
    s_lastNumber = number;

    Vec4 at = { 0 }, turned = { 0.0f, sub->turn, 0.0f, 0.0f };
    sub->turn += 0.0087266443f;

    GfxList *l = gfx_frame();
    gfx_specular_power(l, 50.0f);
    body->lightDir[0].x = 0.24789f;
    body->lightDir[0].y = 0.8369f;
    body->lightDir[0].z = -0.488006f;
    body->lightDiffuse[0] = 0xaaaaaa;
    body->lightAmbient[0] = 0xaaaaaa;
    body->lightSpecular[0] = 0x8c8c8c;
    gfx_enable(l, GFX_LIGHT0);
    gfx_disable(l, GFX_LIGHT1);
    gfx_disable(l, GFX_LIGHT2);
    gfx_disable(l, GFX_LIGHT3);
    gfx_enable(l, GFX_LIGHTING);
    gfx_ambient(l, 0xff000000);
    aim_camera(m->view, number);
    CCarModel_SetTexture(model, REFLECTION);

    /* A car that cannot be had yet is black. In the wireless battle the first three of each class can. */
    int car = number == SCENE_CHOSEN_CAR ? m->data.car : number == 0 ? 0 : m->carWanted;
    int had = m->progress.carUnlocked[m->carWanted] && m->data.carUnlockShown[m->carWanted];
    int black = !had && (number == SCENE_CAR_AND_COLOUR
                         || (number == SCENE_WIRELESS && ((m->carWanted - 1) % 9 >= 3 || m->carWanted == 57)));
    if (black) {
        body->lightDiffuse[0] = 0;
        body->lightAmbient[0] = 0;
        body->lightSpecular[0] = 0;
        body->envTex = NULL;
    }
    const CarPlace *place = m->carFiles.cameraPlace;
    if (place) {
        float q = sub->turn * RR_RAD_TO_QUARTER;
        at.x = place->x * rr_vcos(q) - place->z * rr_vsin(q);
        at.z = place->x * rr_vsin(q) + place->z * rr_vcos(q);
    }
    model->pos = at;
    model->rot = turned;
    CCarModel_PlaceDefaultLight(model, &m->view->view);
    int set = m->record.carGrade[m->carWanted];
    body->texSet = set == 3 ? 0 : set;
    if (car && !black)
        paint_car(m, car);
    CCarManager_DrawCars(m->carList, CARDRAW_NO_PLAYER_TRAILS, m->view, l);
    gfx_object(l, NULL, 0);
    if ((number == SCENE_CAR_AND_COLOUR || number == SCENE_WIRELESS) && car && !black)
        draw_colour_number(m, car);
}
