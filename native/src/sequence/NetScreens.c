/* The screens of the network battle. They keep to the main menu's look: its paper with crosses and pale cars, the grey panel with
 * the red cursor, the line of help at the foot; and to its pictures, which the main menu's package has.
 *
 * There are two arrangements. In a window that lies, the panel with the rows is on the left and the page's contents are beside it.
 * In one that stands, the contents are above and the rows below them, larger, where a thumb reaches. Everything is placed
 * from the window's edges, so that each fills any shape between.
 *
 * What is shown of the lobby is always g_net, never a copy: whatever a player changes comes back from there. */
#include "NetScreens.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mode_int.h"
#include "NetTexts.h"
#include "race/CarManager.h"
#include "race/CarModel.h"
#include "race/SpeedUnit.h"
#include "rr/rr_math.h"
#include "rr/rr_os.h"
#include "rr/rr_view.h"
#include "sequence/MenuBase.h"
#include "sequence/MenuMain.h"
#include "sequence/MenuTouch.h"
#include "sound/MenuVoice.h"
#include "system/CameraView.h"
#include "system/DialogFont.h"
#include "system/Pad.h"

NetPlayer g_netOwn;
int32_t g_netCourse = 1, g_netClass = 1, g_netCatchUp;

/* ---- the main menu's pictures, by their slots ---- */
enum { PICTURES = MAIN_MENU_TEXTURES };
enum { PIC_CROSSES = 17, PIC_OUTLINES = 35, PIC_CARS = 44, PIC_HOSTING = 194, PIC_SEARCHING = 195, PIC_RING = 221 };
enum { COURSES = 24, ONE_WAY = 12, CARS = 58, CLASSES = 7, COLOURS = 25, CATCH_UPS = 4 };
static const uint8_t s_outline[COURSES] = { 127, 200, 129, 196, 133, 199, 135, 197, 131, 198, 137, 201,
                                            210, 209, 212, 203, 213, 207, 202, 204, 208, 205, 206, 211 };
static const uint8_t s_logo[ONE_WAY] = { 101, 218, 102, 214, 104, 217, 105, 215, 103, 216, 106, 219 };
static const uint8_t s_series[ONE_WAY] = { 128, 128, 130, 130, 134, 134, 136, 136, 132, 132, 132, 132 };

/* ---- the game's messages ---- */
enum { MSG_HOST_RACE = 6002001, MSG_SEARCH_RACE = 6002002, MSG_BACK = 3001004, MSG_OK = 2010001, MSG_CONTINUE = 2002002,
       MSG_COURSE = 4007003, MSG_MACHINE = 6054012, MSG_MACHINE_SELECTION = 3003001, MSG_COLOUR = 7002001, MSG_AUTOMATIC = 3005010,
       MSG_MANUAL = 3005011, MSG_RESULTS = 9001038, MSG_SEARCHING = 6016001,
       MSG_COURSE_NAME = 13001000, MSG_CAR_NAME = 14002000, MSG_CLASS = 14004004, MSG_DRIFT = 14004001 };
static const int32_t s_handicap[CATCH_UPS] = { 6033003, 6033002, 6033006, 6033007 };

/* ---- colours: alpha, blue, green, red ---- */
#define WHITE      0xffffffffu
#define BLACK      0xff000000u
#define INK        0xff202020u
#define GREY       0xff808080u
#define RED        0xff2c2cf0u
#define ROAD       0x802828d8u
#define CLEAR(c)   ((c) & 0x00ffffffu)
static const GfxColor s_playerColour[NET_PLAYERS] = { 0xff2c2ce8, 0xffd87828, 0xff38a038, 0xff18b0f0 };

typedef struct Box { float x0, y0, x1, y1; } Box;
static float width(Box b) { return b.x1 - b.x0; }
static float height(Box b) { return b.y1 - b.y0; }

/* ---- the state ---- */
typedef enum Page { PAGE_FIRST, PAGE_SEARCH, PAGE_JOIN, PAGE_LOBBY, PAGE_CAR, PAGE_COURSE, PAGE_RESULTS, PAGE_NOTE } Page;
typedef enum Act {
    ACT_HOST, ACT_SEARCH, ACT_BACK, ACT_ENTER, ACT_START, ACT_READY, ACT_CAR, ACT_COURSE, ACT_CLASS, ACT_HANDICAP, ACT_LEAVE,
    ACT_OK, ACT_MACHINE, ACT_COLOUR, ACT_GEARS
} Act;
typedef struct Row {
    Act act;
    bool value;                 /* takes left and right */
    bool off;                   /* cannot be chosen now */
    bool box, ticked;           /* is on or off, which a box at its end shows */
    const char *help;
    char text[48];
} Row;
enum { MOST_ROWS = NET_GAMES + 1, FADE_TICKS = 12 };

/* The car on show, beside the choice of one. */
typedef struct Stand {
    CCarModel *model;
    CCarManager *list;
    CView view;
    int loading, shown;         /* cars; 0 none */
    bool active, reflection;    /* its files are the current sequence; the picture the paint reflects is in */
    float turn;
} Stand;

static struct {
    StartMenuRecord record;
    TexFile *picture[PICTURES];
    Page page;
    int age;                    /* ticks on the page */
    int cursor;
    float cursorAt;             /* where the red band is, on its way to the row */
    int remembered;             /* the lobby's cursor, while a page over it is open */
    Row row[MOST_ROWS];
    int rows;
    int answer;
    NetText note;
    Page afterNote;
    NetPlayer pick;             /* the car being chosen */
    int course;                 /* and the course */
    NetResult result[NET_PLAYERS];
    int results, resultCourse;
    int pauseCursor;
    Stand stand;
    float drift;                /* the paper's */
} s_ui;

/* ---- where everything is ---- */
static struct {
    bool tall;
    Box window, safe;
    Box panel, content;
    float rowTop, rowHeight, rowText;
    float text, small;          /* the sizes of the contents' lettering */
    float titleSize, headSize, footTop, footText;
} s_at;

static void lay_out(int rows)
{
    const RrView *v = rr_view();
    float h = v->h;

    s_at.tall = v->tall != 0;
    s_at.window = (Box){ v->x0, v->y0, v->x1, v->y1 };
    s_at.safe = (Box){ v->safe_x0, v->safe_y0, v->safe_x1, v->safe_y1 };
    if (s_at.tall) {
        float head = rr_clampf(h * 0.075f, 48.0f, 78.0f);

        s_at.rowHeight = rr_clampf(h * 0.05f, 29.0f, 54.0f);
        s_at.rowText = s_at.rowHeight * 0.46f;
        s_at.footText = rr_clampf(h * 0.02f, 15.0f, 19.0f);
        s_at.titleSize = rr_clampf(h * 0.04f, 28.0f, 40.0f);
        s_at.headSize = s_at.footText + 1.0f;
        s_at.text = rr_clampf(h * 0.021f, 15.0f, 21.0f);
        s_at.small = s_at.text * 0.78f;
        s_at.footTop = s_at.safe.y1 - s_at.footText * 1.9f;
        s_at.rowTop = s_at.footTop - (float)rows * s_at.rowHeight - 10.0f;
        s_at.panel = (Box){ v->x0, s_at.rowTop - 10.0f, v->x1, s_at.footTop };
        s_at.content = (Box){ s_at.safe.x0 + 14.0f, s_at.safe.y0 + head, s_at.safe.x1 - 14.0f, s_at.panel.y0 - 10.0f };
    } else {
        float top = s_at.safe.y0 + 34.0f, room, middle;

        s_at.footText = 15.0f;
        s_at.titleSize = 29.0f;
        s_at.headSize = 14.0f;
        s_at.text = 15.0f;
        s_at.small = 12.0f;
        s_at.footTop = s_at.safe.y1 - 26.0f;
        room = s_at.footTop - top - 6.0f;
        s_at.rowHeight = rows ? rr_clampf(room / (float)rows, 16.0f, 26.0f) : 26.0f;
        s_at.rowText = s_at.rowHeight * 0.58f;
        middle = (top + s_at.footTop) * 0.5f;
        s_at.rowTop = middle - (float)rows * s_at.rowHeight * 0.5f;
        s_at.panel = (Box){ v->x0, v->y0, s_at.safe.x0 + 145.0f, s_at.footTop };
        s_at.content = (Box){ s_at.panel.x1 + 10.0f, top, s_at.safe.x1 - 10.0f, s_at.footTop - 7.0f };
        /* in a very wide or a nearly square window the contents stay together in the middle */
        if (width(s_at.content) > 430.0f) {
            float over = (width(s_at.content) - 430.0f) * 0.5f;
            s_at.content.x0 += over;
            s_at.content.x1 -= over;
        }
        if (height(s_at.content) > 300.0f) {
            float over = (height(s_at.content) - 300.0f) * 0.5f;
            s_at.content.y0 += over;
            s_at.content.y1 -= over;
        }
        if (os_touch_active())              /* the round back button has the corner */
            s_at.content.x1 = rr_minf(s_at.content.x1, s_at.safe.x1 - 40.0f);
    }
}

/* ---- drawing ---- */
static GfxList *begin_2d(void)
{
    GfxList *l = gfx_frame();

    gfx_object(l, NULL, 0);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_place(l, 1.0f, 0.0f, 1.0f, 0.0f);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_enable(l, GFX_BLEND);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_shade_smooth(l, 1);
    gfx_color(l, WHITE);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    gfx_tex_level(l, GFX_LEVEL_AUTO, 0.0f);
    return l;
}

/* A rectangle with a colour in each corner: left and right above, left and right below. */
static void shade(Box b, GfxColor a, GfxColor c, GfxColor d, GfxColor e)
{
    GfxList *l = gfx_frame();
    GfxVtx *v = gfx_vtx(4);

    v[0] = (GfxVtx){ .x = b.x0, .y = b.y0, .color = a };
    v[1] = (GfxVtx){ .x = b.x1, .y = b.y0, .color = c };
    v[2] = (GfxVtx){ .x = b.x0, .y = b.y1, .color = d };
    v[3] = (GfxVtx){ .x = b.x1, .y = b.y1, .color = e };
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR, v, 4);
}

static void fill(Box b, GfxColor c) { shade(b, c, c, c, c); }

static void frame(Box b, float w, GfxColor c)
{
    fill((Box){ b.x0, b.y0, b.x1, b.y0 + w }, c);
    fill((Box){ b.x0, b.y1 - w, b.x1, b.y1 }, c);
    fill((Box){ b.x0, b.y0 + w, b.x0 + w, b.y1 - w }, c);
    fill((Box){ b.x1 - w, b.y0 + w, b.x1, b.y1 - w }, c);
}

/* An arrow to the left (way -1) or right (1), its middle at x, y. */
static void arrow(float x, float y, float size, int way, GfxColor c)
{
    GfxList *l = gfx_frame();
    GfxVtx *v = gfx_vtx(3);
    float tip = size * 0.5f * (float)way;

    v[0] = (GfxVtx){ .x = x + tip, .y = y, .color = c };
    v[1] = (GfxVtx){ .x = x - tip, .y = y - size * 0.6f, .color = c };
    v[2] = (GfxVtx){ .x = x - tip, .y = y + size * 0.6f, .color = c };
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_TRIANGLES, GFX_V_COLOR, v, 3);
}

/* A line from one point to another, w wide. */
static void stroke(float x0, float y0, float x1, float y1, float w, GfxColor c)
{
    GfxList *l = gfx_frame();
    GfxVtx *v = gfx_vtx(4);
    float dx = x1 - x0, dy = y1 - y0, k = w * 0.5f / sqrtf(dx * dx + dy * dy);

    dx *= k;
    dy *= k;
    v[0] = (GfxVtx){ .x = x0 - dx - dy, .y = y0 - dy + dx, .color = c };
    v[1] = (GfxVtx){ .x = x0 - dx + dy, .y = y0 - dy - dx, .color = c };
    v[2] = (GfxVtx){ .x = x1 + dx - dy, .y = y1 + dy + dx, .color = c };
    v[3] = (GfxVtx){ .x = x1 + dx + dy, .y = y1 + dy - dx, .color = c };
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR, v, 4);
}

/* A box, with a tick in it or empty. */
static void tick_box(Box b, bool ticked, GfxColor c)
{
    float s = width(b);

    frame(b, rr_maxf(s * 0.09f, 1.0f), c);
    if (!ticked)
        return;
    stroke(b.x0 + s * 0.24f, b.y0 + s * 0.52f, b.x0 + s * 0.43f, b.y0 + s * 0.72f, s * 0.14f, c);
    stroke(b.x0 + s * 0.43f, b.y0 + s * 0.72f, b.x0 + s * 0.78f, b.y0 + s * 0.28f, s * 0.14f, c);
}

/* A part of one of the menu's pictures; uv in its own pixels. */
static void picture(int slot, Box uv, Box b, GfxColor c)
{
    GfxList *l = gfx_frame();
    const TexFile *file = s_ui.picture[slot];
    GfxVtx *v;

    if (!file || !file->count)
        return;
    v = gfx_vtx(2);
    v[0] = (GfxVtx){ .x = b.x0, .y = b.y0, .u = uv.x0, .v = uv.y0, .color = c };
    v[1] = (GfxVtx){ .x = b.x1, .y = b.y1, .u = uv.x1, .v = uv.y1, .color = c };
    gfx_enable(l, GFX_TEXTURE);
    gfx_texture(l, &file->tex[0]);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_COLOR | GFX_V_UV, v, 2);
}

/* The largest rectangle of the shape w : h in the middle of a box. */
static Box fit(Box b, float w, float h)
{
    float k = rr_minf(width(b) / w, height(b) / h) * 0.5f;
    float x = (b.x0 + b.x1) * 0.5f, y = (b.y0 + b.y1) * 0.5f;

    return (Box){ x - w * k, y - h * k, x + w * k, y + h * k };
}

/* Lettering no wider than room: smaller when it would be. x is its left end, middle or right end by align -1, 0, 1. */
static float text(float x, float y, float size, float room, int align, GfxColor c, const char *s)
{
    float w = os_ui_width(s, size);

    if (w > room && w > 0.0f) {
        float k = rr_maxf(room / w, 0.45f);
        y += size * (1.0f - k) * 0.5f;
        size *= k;
        w *= k;
    }
    os_ui_text(gfx_frame(), align < 0 ? x : align > 0 ? x - w : x - w * 0.5f, y, size, c, s);
    return w;
}

/* The same across a box's middle; the letters' own middle is a little above that of their line. */
static void text_in(Box b, float size, int align, GfxColor c, const char *s)
{
    float x = align < 0 ? b.x0 : align > 0 ? b.x1 : (b.x0 + b.x1) * 0.5f;

    text(x, (b.y0 + b.y1) * 0.5f - size * 0.46f, size, width(b), align, c, s);
}

/* ---- what is known of cars and courses ---- */
static int class_of(int car) { return car >= 1 && car <= CARS ? s_ui.record.carClass[car] : 0; }

/* The cars of a class in the order of their numbers: how many, and which is the n-th. */
static int cars_of(int carClass, int n, int *car)
{
    int count = 0;

    for (int i = 1; i <= CARS; i++)
        if (class_of(i) == carClass) {
            if (count == n && car)
                *car = i;
            count++;
        }
    return count;
}

static int place_of(int car)
{
    int n = 0;

    for (int i = 1; i < car; i++)
        n += class_of(i) == class_of(car);
    return n;
}

int NetScreens_FitCar(int car, int carClass)
{
    int n, found = 1;

    if (class_of(car) == carClass)
        return car;
    n = class_of(car) ? place_of(car) : 0;
    cars_of(carClass, n % rr_maxi(cars_of(carClass, 0, NULL), 1), &found);
    return found;
}

void NetScreens_Setup(void) { LoadStartMenuRecord(&s_ui.record); }

static const char *course_name(int course) { return NetTexts_Message(MSG_COURSE_NAME + course); }
static const char *car_name(int car) { return NetTexts_Message(MSG_CAR_NAME + car); }
static const char *class_name(int carClass) { return NetTexts_Message(MSG_CLASS + carClass); }

static void course_length(int course, char *out, size_t size)
{
    int metres = s_ui.record.courseLength[(course - 1) % ONE_WAY + 1];
    int miles = (int)((float)metres / 1609.344f * 1000.0f);         /* thousandths */

    if (GetSpeedUnitMph())
        snprintf(out, size, "%d.%03d mi.", miles / 1000, miles % 1000);
    else
        snprintf(out, size, "%d m", metres);
}

static void draw_emblem(int car, Box b)
{
    if (car >= 1 && car <= CARS)
        picture(kMakerPictureOrder[s_ui.record.carMaker[car]], (Box){ 0.0f, 16.0f, 96.0f, 112.0f }, fit(b, 1.0f, 1.0f), WHITE);
}

static void draw_logo(int course, Box b)
{
    picture(s_logo[(course - 1) % ONE_WAY], (Box){ 1.0f, 1.0f, 46.0f, 46.0f }, fit(b, 1.0f, 1.0f), WHITE);
}

static void draw_outline(int course, Box b)
{
    picture(s_outline[course - 1], (Box){ 0.0f, 0.0f, 128.0f, 128.0f }, fit(b, 1.0f, 1.0f), WHITE);
}

/* ---- the paper, the panel, the title, the foot ---- */
static void draw_paper(void)
{
    GfxList *l = gfx_frame();
    Box w = s_at.window;
    float x, y;
    int line = 0;

    fill(w, WHITE);
    s_ui.drift += 0.12f;
    if (s_ui.drift >= 256.0f)
        s_ui.drift -= 256.0f;
    for (y = w.y0; y < w.y1; y += 96.0f, line++) {
        int slot = line % 2 ? PIC_OUTLINES : PIC_CARS;
        int n = line * 2;

        for (x = w.x0 - (line % 2 ? 256.0f - s_ui.drift : s_ui.drift); x < w.x1; x += 256.0f)
            picture(slot + n % 6, (Box){ 0.0f, 0.0f, 256.0f, 128.0f }, (Box){ x, y, x + 256.0f, y + 128.0f }, WHITE);
    }
    gfx_tex_wrap(l, 0, 0);
    picture(PIC_CROSSES, (Box){ 0.0f, 0.0f, width(w), height(w) }, w, WHITE);
    gfx_tex_wrap(l, 1, 1);
}

static void draw_title(const char *head)
{
    Box w = s_at.window, s = s_at.safe;
    float h = s_at.titleSize;

    shade((Box){ w.x0, w.y0, w.x1, s.y0 + h * 1.35f }, 0xe0000000, 0xe0000000, 0x00000000, 0x00000000);
    text(s.x1 - 6.0f, s.y0 + 1.0f, h, width(s) - 12.0f, 1, 0x60ffffff, NetworkBattleName());
    if (head && s_at.tall)
        text(s.x0 + 12.0f, s.y0 + h * 1.12f, s_at.headSize, width(s) * 0.7f, -1, 0xff404040, head);
    else if (head)
        text(s.x0 + 6.0f, s.y0 + 6.0f, s_at.headSize, 134.0f, -1, WHITE, head);
}

static void draw_foot(const char *help)
{
    Box b = { s_at.window.x0, s_at.footTop, s_at.window.x1, s_at.window.y1 };

    fill(b, 0xff7c7c7c);
    if (!help)
        return;
    /* the round arrow of the touch controls lies in the corner */
    text_in((Box){ s_at.safe.x0 + 7.0f, b.y0, s_at.safe.x1 - (os_touch_active() ? 60.0f : 7.0f), s_at.safe.y1 }, s_at.footText, -1,
            WHITE, help);
}

static Box row_box(int i)
{
    float y = s_at.rowTop + (float)i * s_at.rowHeight;

    return (Box){ s_at.panel.x0, y, s_at.panel.x1, y + s_at.rowHeight };
}

/* The two arrows of a row with a value: the middle of the one on the left or right. */
static float value_arrow(int way)
{
    float right = s_at.tall ? s_at.safe.x1 - 22.0f : s_at.panel.x1 - 9.0f;

    return way > 0 ? right : right - s_at.rowHeight * (s_at.tall ? 1.6f : 0.72f);
}

static void draw_rows(void)
{
    Box p = s_at.panel;
    float target = s_at.rowTop + (float)s_ui.cursor * s_at.rowHeight, y;

    fill(p, 0xd0ffffff);
    if (s_at.tall)
        shade(p, 0x90000000, 0x30000000, 0x18000000, 0x00000000);
    else
        shade(p, 0xc0000000, 0x20000000, 0x30000000, 0x00000000);
    if (s_ui.age <= 1)
        s_ui.cursorAt = target;
    s_ui.cursorAt += (target - s_ui.cursorAt) * 0.45f;
    if (!s_ui.rows)
        return;
    y = s_ui.cursorAt;
    shade((Box){ p.x0, y, p.x0 + width(p) * 0.72f, y + s_at.rowHeight }, RED, RED, 0xff3838f4, 0xff3838f4);
    shade((Box){ p.x0 + width(p) * 0.72f, y, p.x1, y + s_at.rowHeight }, RED, CLEAR(RED) | 0x30000000, 0xff3838f4,
          CLEAR(RED) | 0x30000000);
    for (int i = 0; i < s_ui.rows; i++) {
        const Row *r = &s_ui.row[i];
        Box b = row_box(i);
        bool here = i == s_ui.cursor;
        GfxColor c = here ? r->off ? 0xffb8b8ff : WHITE : r->off ? 0x70000000 : BLACK;

        b.x0 = s_at.safe.x0 + (s_at.tall ? 16.0f : 7.0f);
        b.x1 = r->value ? value_arrow(-1) - s_at.rowHeight * 0.3f : p.x1 - 5.0f;
        if (r->box) {
            float side = s_at.rowHeight * 0.56f, x = value_arrow(1), y0 = (b.y0 + b.y1 - side) * 0.5f;
            Box at = { x - side * 0.5f, y0, x + side * 0.5f, y0 + side };

            tick_box(at, r->ticked, c);
            b.x1 = at.x0 - s_at.rowHeight * 0.3f;
        }
        text_in(b, s_at.rowText, -1, c, r->text);
        if (r->value) {
            GfxColor a = here ? WHITE : 0xff585858;
            arrow(value_arrow(-1), (b.y0 + b.y1) * 0.5f, s_at.rowHeight * 0.34f, -1, a);
            arrow(value_arrow(1), (b.y0 + b.y1) * 0.5f, s_at.rowHeight * 0.34f, 1, a);
        }
    }
}

/* The road that runs down behind a page. */
static void draw_road(void)
{
    Box c = s_at.content;
    float x = c.x0 + (s_at.tall ? width(c) * 0.06f : 0.0f), w = s_at.tall ? 64.0f : 46.0f;

    shade((Box){ x, s_at.window.y0, x + w, c.y0 + height(c) * 0.5f }, CLEAR(ROAD), CLEAR(ROAD), ROAD, ROAD);
    fill((Box){ x, c.y0 + height(c) * 0.5f, x + w, s_at.tall ? s_at.panel.y0 : s_at.footTop }, ROAD);
}

/* The rings that go out while something is searched for. */
static void draw_rings(void)
{
    Box w = s_at.window;
    float far = sqrtf(width(w) * width(w) + height(w) * height(w)) * 0.5f;
    float x = (w.x0 + w.x1) * 0.5f, y = (w.y0 + w.y1) * 0.5f;

    fill(w, 0xff505050);
    for (int i = 2; i >= 0; i--) {
        float t = fmodf((float)s_ui.age / 180.0f + (float)i / 3.0f, 1.0f), r = 30.0f + far * t;
        int alpha = (int)(220.0f * (1.0f - t));

        picture(PIC_RING, (Box){ 0.0f, 0.0f, 256.0f, 256.0f }, (Box){ x - r, y - r, x + r, y + r },
                (GfxColor)alpha << 24 | 0xffffff);
    }
}

/* ---- a question over everything: a text and its answers, in the middle ---- */
static Box answer_box(int i)
{
    float x = (s_at.safe.x0 + s_at.safe.x1) * 0.5f, w = rr_minf(width(s_at.safe) * 0.5f, 210.0f);
    float y = (s_at.window.y0 + s_at.window.y1) * 0.5f + s_at.rowHeight * (0.6f + (float)i * 1.15f);

    return (Box){ x - w, y, x + w, y + s_at.rowHeight };
}

static void draw_question(const char *question, const char *const *answer, int n, int cursor)
{
    char part[200];
    float y = (s_at.window.y0 + s_at.window.y1) * 0.5f - s_at.text * 3.4f;

    while (question && *question) {
        size_t len = strcspn(question, "\n");

        snprintf(part, sizeof part, "%.*s", (int)len, question);
        text((s_at.safe.x0 + s_at.safe.x1) * 0.5f, y, s_at.text, width(s_at.safe) - 24.0f, 0, WHITE, part);
        y += s_at.text * 1.4f;
        question += len + (question[len] == '\n');
    }
    for (int i = 0; i < n; i++) {
        Box b = answer_box(i);
        float middle = (b.x0 + b.x1) * 0.5f, side = width(b) * 0.28f;

        if (i == cursor) {
            shade((Box){ b.x0, b.y0, b.x0 + side, b.y1 }, CLEAR(RED), 0xd02828d8, CLEAR(RED), 0xd02828d8);
            fill((Box){ b.x0 + side, b.y0, b.x1 - side, b.y1 }, 0xd02828d8);
            shade((Box){ b.x1 - side, b.y0, b.x1, b.y1 }, 0xd02828d8, CLEAR(RED), 0xd02828d8, CLEAR(RED));
        }
        text(middle, (b.y0 + b.y1) * 0.5f - s_at.rowText * 0.46f, s_at.rowText, width(b), 0, i == cursor ? WHITE : 0xffb0b0b0,
             answer[i]);
    }
}

/* ---- the car on show ---- */
enum { CAR_AREA = 2, REFLECTION = 1911 };       /* the car's textures; the picture its paint reflects */
/* The camera's own frame, a pixel larger all round than the 480 x 272, which would stand for the whole window. */
enum { FRAME_W = 482, FRAME_H = 274 };

static void open_stand(void)
{
    Stand *s = &s_ui.stand;

    memset(s, 0, sizeof *s);
    s->model = calloc(1, sizeof *s->model);
    s->list = calloc(1, sizeof *s->list);
    CCarModel_Init(s->model);
    CCarManager_CarListAllocate(s->list, 1);
    CCarManager_CarListSet(s->list, 0, s->model, 0, NULL);
}

/* The car goes, and its files when nothing is being loaded any more. */
static void clear_stand(void)
{
    Stand *s = &s_ui.stand;

    if (!s->model)
        return;
    CCarModel_Release(s->model);
    ReleaseTextureArea(CAR_AREA);
    if (s->reflection)
        ReleaseTexture(REFLECTION);
    s->reflection = false;
    if (s->active)
        CSequence_RequestReset(&g_sequence);
    s->active = false;
    s->loading = s->shown = 0;
}

static void close_stand(void)
{
    Stand *s = &s_ui.stand;

    if (!s->model)
        return;
    clear_stand();
    CCarManager_CarListFree(s->list);
    free(s->list);
    free(s->model);
    s->list = NULL;
    s->model = NULL;
}

/* Loads the car that is wanted; one that is asked for meanwhile follows when the first is in. */
static void step_stand(int car)
{
    Stand *s = &s_ui.stand;

    if (CSequence_IsSequenceBusy(&g_sequence))
        return;
    if (s->loading) {
        TexFile *reflection = CSequence_FindNamedData(&g_sequence, "Ref");

        s->shown = s->loading;
        s->loading = 0;
        LoadTexturesIntoArea(CAR_AREA, CSequence_FindNamedData(&g_sequence, "Tex"), 0);
        if (reflection) {
            EnterTextureFile(reflection, REFLECTION);
            s->reflection = true;
        }
        CCarModel_SetupCarModel(s->model, CSequence_FindNamedData(&g_sequence, "Mdl"), CAR_AREA,
                                CSequence_FindNamedData(&g_sequence, "Clut"), 0);
        gfx_object_cut(s->model);
    }
    if (car != s->shown) {
        CCarModel_Release(s->model);
        ReleaseTextureArea(CAR_AREA);
        if (s->reflection)
            ReleaseTexture(REFLECTION);
        s->reflection = false;
        s->shown = 0;
        preview_load(car, SEQUENCE_TIME_ATTACK);
        s->loading = car;
        s->active = true;
    }
}

/* As the main menu's: seen from a little above, with the car in the middle of the box. */
static void aim_camera(CView *v, Box b)
{
    enum { CAR_WIDTH = 236, CAR_HEIGHT = 112, CAR_MIDDLE = 122 };
    float k = rr_minf(width(b) / CAR_WIDTH, height(b) / CAR_HEIGHT);
    GfxList *l = gfx_frame();

    memset(v, 0, sizeof *v);
    v->widthSign = 1;
    v->ownFrame = 1;
    v->halfFov = 60.0f * 3.1415927f / 180.0f * 0.5f;
    v->scale = 1.0f / TanRational(v->halfFov) * (272.0f / FRAME_H);
    v->aspect = (float)FRAME_W / FRAME_H;
    v->zNear = 300.0f;
    v->zFar = 2000000.0f;
    v->x = v->y = 2048;
    v->w = FRAME_W;
    v->h = FRAME_H;
    v->clipHalfWidth = v->clipHalfHeight = 1400.0f;
    v->halfW = FRAME_W * 0.5f;
    v->halfH = FRAME_H * 0.5f;
    v->pos = (Vec4){ 0.0f, 1160.0f, 4680.0f, 0.0f };
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_place(l, k, (b.x0 + b.x1) * 0.5f - 240.0f * k, k, (b.y0 + b.y1) * 0.5f - (float)CAR_MIDDLE * k);
    CView_SetEuler(v, 0.23f, -0.0f, -0.0f);
    CView_Apply(v);
}

static void paint(CCarModel *model, int car, int colour)
{
    const CModelHeader *file = model->model.data;
    int set = s_ui.record.carGrade[car];

    if (set == 3)
        set = 0;
    model->model.texSet = set;
    if (colour) {
        model->model.colour[2] = model->model.colour[3] = GetLightColourPacked(colour - 1);
        PaintBody(&model->res, GetBodyColourRed(colour - 1), GetBodyColourGreen(colour - 1), GetBodyColourBlue(colour - 1));
    } else if (file) {
        model->model.colour[2] = model->model.colour[3] = file->colour2[set] & 0xffffff;
        PaintBody(&model->res, file->colour[set][0], file->colour[set][1], file->colour[set][2]);
    }
}

static void draw_stand(Box b, int colour)
{
    Stand *s = &s_ui.stand;
    CModel *body = &s->model->model;
    GfxList *l = gfx_frame();

    s->turn += 0.0087266443f;
    if (!s->shown)
        return;
    gfx_reset_state(l);                 /* the car needs depth, which the pages have turned off */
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
    aim_camera(&s->view, b);
    CCarModel_SetTexture(s->model, REFLECTION);
    s->model->pos = (Vec4){ 0 };
    s->model->rot = (Vec4){ 0.0f, s->turn, 0.0f, 0.0f };
    CCarModel_PlaceDefaultLight(s->model, &s->view.view);
    paint(s->model, s->shown, colour);
    CCarManager_DrawCars(s->list, CARDRAW_NO_PLAYER_TRAILS, &s->view, l);
    begin_2d();
}

/* ---- the pages' contents ---- */

/* What is raced: the course's sign, its name and length, the class and the handicap, and its outline on the right. */
static void draw_race(Box b, int course, int carClass, const char *more, bool outline)
{
    float h = height(b), x = b.x0 + h * 0.86f + 8.0f, room = b.x1 - (outline ? h + 6.0f : 0.0f) - x;
    float big = rr_minf(s_at.text, h * 0.33f), low = rr_minf(s_at.small, h * 0.27f);
    char length[32], line[96];

    draw_logo(course, (Box){ b.x0, b.y0 + h * 0.07f, b.x0 + h * 0.86f, b.y1 - h * 0.07f });
    course_length(course, length, sizeof length);
    snprintf(line, sizeof line, "%s   %s", class_name(carClass), more);
    text(x, b.y0 + h * 0.06f, low, room, -1, INK, line);
    text(x, b.y0 + h * 0.36f, big, room, -1, BLACK, course_name(course));
    text(x, b.y0 + h * 0.70f, low, room, -1, 0xff505050, length);
    if (outline)
        draw_outline(course, (Box){ b.x1 - h, b.y0, b.x1, b.y1 });
}

/* One of the four places of the lobby, or of the results: a number in its colour, the emblem of the car's maker, the name over the
   car, and on the right two short lines. */
static void draw_place(Box b, int number, GfxColor colour, const char *name, int car, int paintColour, bool me, const char *big,
                       GfxColor bigColour, const char *low)
{
    float h = height(b), tag = rr_minf(h * 0.62f, 56.0f), x = b.x0 + tag, face = rr_minf(h, 104.0f), side = width(b) * 0.38f;
    float size = rr_minf(s_at.text, h * 0.42f), lower = rr_minf(s_at.small, h * 0.34f);
    float top = (b.y0 + b.y1) * 0.5f - size * 1.02f, below = (b.y0 + b.y1) * 0.5f + size * 0.16f, under;
    char digit[4];

    snprintf(digit, sizeof digit, "%d", number);
    if (!name) {
        fill(b, 0x28000000);
        fill((Box){ b.x0, b.y0, x, b.y1 }, 0x40000000);
        text_in((Box){ b.x0, b.y0, x, b.y1 }, tag * 0.95f, 0, 0xa0ffffff, digit);
        text_in((Box){ x + 10.0f, b.y0, b.x1 - 8.0f, b.y1 }, size, -1, 0xff909090, big);
        return;
    }
    shade(b, 0xf0282828, 0xb0484848, 0xf0181818, 0xb0383838);
    fill((Box){ b.x0, b.y0, x, b.y1 }, colour);
    text_in((Box){ b.x0, b.y0, x, b.y1 }, tag * 0.95f, 0, WHITE, digit);
    if (me)
        frame(b, s_at.tall ? 2.0f : 1.0f, WHITE);
    draw_emblem(car, (Box){ x + 3.0f, b.y0 + 2.0f, x + face, b.y1 - 2.0f });
    x += face + 7.0f;
    text(b.x1 - 9.0f, top, size, side - 12.0f, 1, bigColour, big);
    under = b.x1 - 16.0f - text(b.x1 - 9.0f, below, lower, side - 12.0f, 1, 0xffc0c0c0, low);
    text(x, top, size, b.x1 - side - x, -1, WHITE, name);
    if (paintColour) {
        float s = lower * 0.62f, y = below + lower * 0.14f;
        fill((Box){ x, y, x + s, y + s }, 0xff000000 | (GfxColor)GetBodyColourPacked(paintColour - 1));
        frame((Box){ x, y, x + s, y + s }, 0.7f, 0xa0ffffff);
        text(x + s + 5.0f, below, lower, under - x - s - 5.0f, -1, 0xffd0d0d0, car_name(car));
    } else {
        text(x, below, lower, under - x, -1, 0xffd0d0d0, car_name(car));
    }
}

/* The lobby's contents: what is raced, then the four places below it. */
static Box race_box(void)
{
    Box c = s_at.content;

    c.y1 = c.y0 + rr_minf(height(c) * 0.27f, 130.0f);
    return c;
}

static Box place_box(int i)
{
    Box c = s_at.content;
    float gap = s_at.tall ? 7.0f : 3.0f, h;

    c.y0 = race_box().y1 + gap * 2.0f;
    h = rr_minf((height(c) - gap * 3.0f) / 4.0f, 132.0f);
    return (Box){ c.x0, c.y0 + (float)i * (h + gap), c.x1, c.y0 + (float)i * (h + gap) + h };
}

static void draw_lobby(void)
{
    const NetLobby *l = &g_net.lobby;

    draw_race(race_box(), l->course, l->carClass, NetTexts_Message(s_handicap[l->catchUp % CATCH_UPS]), true);
    for (int i = 0; i < NET_PLAYERS; i++) {
        const NetPlayer *p = &l->player[i];
        const char *state = NetTexts_Get(p->ready ? NT_READY : NT_NOT_READY);
        char low[32] = "";

        if (!p->present) {
            draw_place(place_box(i), i + 1, 0, NULL, 0, 0, false, NetTexts_Get(NT_OPEN_PLACE), 0, NULL);
            continue;
        }
        if (i)
            snprintf(low, sizeof low, "%s   %d ms", NetTexts_Message(p->manual ? MSG_MANUAL : MSG_AUTOMATIC), p->ping);
        else
            snprintf(low, sizeof low, "%s   %s", NetTexts_Message(p->manual ? MSG_MANUAL : MSG_AUTOMATIC), NetTexts_Get(NT_HOST));
        draw_place(place_box(i), i + 1, s_playerColour[i], p->name, p->car, p->colour, i == g_net.me, state,
                   p->ready ? 0xff60f060 : 0xffa0a0a0, low);
    }
}

static void draw_results(void)
{
    draw_race(race_box(), s_ui.resultCourse, class_of(s_ui.result[0].car), "", true);
    for (int i = 0; i < s_ui.results; i++) {
        const NetResult *r = &s_ui.result[i];
        int ms = (int)(r->time / 3);
        char time[32];

        if (r->how == NET_CAME_HOME)
            snprintf(time, sizeof time, "%s%d'%02d\"%03d", i ? "+" : "", ms / 60000, ms / 1000 % 60, ms % 1000);
        else
            snprintf(time, sizeof time, "%s", NetTexts_Get(r->how == NET_LEFT ? NT_LEFT : NT_TIME_UP));
        draw_place(place_box(i), i + 1, i ? 0xff606060 : 0xff20a8e0, r->name, r->car, r->colour, r->me, time, WHITE, "");
    }
}

/* ---- the choice of a car: the emblems of the class, three makers with three kinds of car each ---- */
static Box icons_box(void)
{
    Box c = s_at.content;
    int n = cars_of(class_of(s_ui.pick.car), 0, NULL);
    float h = s_at.tall ? rr_minf(height(c) * 0.44f, width(c) * 0.62f) : rr_minf(width(c) / 9.0f, 38.0f);

    if (n < 9 && s_at.tall)
        h = rr_minf(h, width(c) / 4.0f);
    c.y0 = c.y1 - h;
    return c;
}

static Box icon_box(int i)
{
    Box b = icons_box();
    int n = cars_of(class_of(s_ui.pick.car), 0, NULL);
    int across = s_at.tall && n == 9 ? 3 : rr_maxi(n, 1), down = (n + across - 1) / across;
    float h = height(b) / (float)rr_maxi(down, 1), w = rr_minf(width(b) / (float)across, s_at.tall ? h * 1.6f : h);
    float x = (b.x0 + b.x1) * 0.5f - w * (float)across * 0.5f + (float)(i % across) * w;
    float y = b.y0 + (float)(i / across) * h, gap = s_at.tall ? 3.0f : 1.5f;

    return (Box){ x + gap, y + gap, x + w - gap, y + h - gap };
}

static void draw_car_page(void)
{
    Box c = s_at.content, icons = icons_box();
    const StartMenuRecord *rec = &s_ui.record;
    int car = s_ui.pick.car, n = cars_of(class_of(car), 0, NULL);
    float line = s_at.text * 1.15f, low = s_at.small * 1.3f, y = icons.y0 - line - low * 1.25f - 5.0f;
    char figures[96];

    draw_road();
    draw_emblem(car, (Box){ c.x0, c.y0, c.x0 + (s_at.tall ? 92.0f : 58.0f), c.y0 + (s_at.tall ? 92.0f : 58.0f) });
    draw_stand((Box){ c.x0 + 12.0f, c.y0 + 4.0f, c.x1 - 12.0f, y - 2.0f }, s_ui.pick.colour);
    text(c.x0 + 2.0f, y, s_at.text, width(c) - 60.0f, -1, BLACK, car_name(car));
    text(c.x1 - 2.0f, y, s_at.small, 90.0f, 1, INK, class_name(class_of(car)));
    y += line;
    fill((Box){ c.x0, y, c.x1, y + 1.0f }, BLACK);
    snprintf(figures, sizeof figures, "%s     %d %s", NetTexts_Message(MSG_DRIFT + rec->carDriftType[car]),
             ConvertSpeed(rec->carMaxSpeed[car]), GetSpeedUnitMph() ? "mph" : "km/h");
    text(c.x0 + 2.0f, y + 3.0f, s_at.small, width(c), -1, INK, figures);
    for (int i = 0; i < n; i++) {
        Box b = icon_box(i);
        bool here = i == place_of(car);
        int which = car;

        cars_of(class_of(car), i, &which);
        if (here)
            fill((Box){ b.x0 - 2.0f, b.y0 - 2.0f, b.x1 + 2.0f, b.y1 + 2.0f }, RED);
        shade(b, 0xff484848, 0xff484848, 0xff202020, 0xff202020);
        draw_emblem(which, (Box){ b.x0 + 1.0f, b.y0 + 1.0f, b.x1 - 1.0f, b.y1 - 1.0f });
        /* which of the maker's kinds it is */
        if (n == 9) {
            static const char kind[3][2] = { "S", "R", "Z" };
            float size = height(b) * 0.34f;
            text(b.x1 - 2.0f, b.y1 - size, size, 40.0f, 1, WHITE, kind[rec->carGrade[which] % 3]);
        }
    }
}

/* ---- the choice of the course ---- */
static Box square_box(int i)
{
    Box c = s_at.content;
    int across = s_at.tall ? ONE_WAY : COURSES;
    float w = width(c) / (float)across, h = s_at.tall ? rr_minf(w, 34.0f) : rr_minf(w, 13.0f);
    float y = c.y1 - h * (float)(COURSES / across) + (float)(i / across) * h;

    return (Box){ c.x0 + (float)(i % across) * w, y, c.x0 + (float)(i % across + 1) * w - 1.0f, y + h - 1.0f };
}

/* The outline, with an arrow on either side. */
static Box course_box(void)
{
    Box c = s_at.content;

    c.y0 += height(c) * (s_at.tall ? 0.20f : 0.24f);
    c.y1 = square_box(0).y0 - 8.0f;
    return c;
}

static void draw_course_page(void)
{
    Box c = s_at.content, m = course_box(), series = fit(m, 2.0f, 1.0f);
    float h = m.y0 - c.y0 - 6.0f, x = c.x0 + h + 8.0f, y = (m.y0 + m.y1) * 0.5f, size = s_at.tall ? 26.0f : 14.0f;
    char length[32];

    draw_road();
    draw_logo(s_ui.course, (Box){ c.x0, c.y0, c.x0 + h, c.y0 + h });
    course_length(s_ui.course, length, sizeof length);
    text(x, c.y0 + h * 0.5f - s_at.small * 1.2f, s_at.small, c.x1 - x, -1, INK, length);
    text(x, c.y0 + h * 0.5f + 1.0f, s_at.text, c.x1 - x, -1, BLACK, course_name(s_ui.course));
    picture(s_series[(s_ui.course - 1) % ONE_WAY], (Box){ 0.0f, 0.0f, 256.0f, 128.0f }, series, WHITE);
    draw_outline(s_ui.course, m);
    arrow(c.x0 + size * 0.6f, y, size, -1, 0xff585858);
    arrow(c.x1 - size * 0.6f, y, size, 1, 0xff585858);
    for (int i = 0; i < COURSES; i++)
        fill(square_box(i), i == s_ui.course - 1 ? 0xff1010d8 : 0xff303030);
}

/* ---- the first page, and the games that were found ---- */
static void draw_first_page(void)
{
    Box c = s_at.content, b;
    float side = rr_minf(rr_minf(width(c), height(c)) * 0.82f, s_at.tall ? 320.0f : 190.0f);

    b = fit(c, 1.0f, 1.0f);
    b = (Box){ (b.x0 + b.x1 - side) * 0.5f, (b.y0 + b.y1 - side) * 0.5f, (b.x0 + b.x1 + side) * 0.5f, (b.y0 + b.y1 + side) * 0.5f };
    picture(s_ui.cursor == 1 ? PIC_SEARCHING : PIC_HOSTING, (Box){ 0.0f, 0.0f, 160.0f, 160.0f }, b, WHITE);
}

static void draw_game(const NetGame *g)
{
    Box c = s_at.content, b = race_box(), m;
    char line[64];

    draw_road();
    draw_race(b, g->course, g->carClass, "", false);
    m = (Box){ c.x0, b.y1 + 4.0f, c.x1, c.y1 - s_at.text * 1.8f };
    picture(s_series[(g->course - 1) % ONE_WAY], (Box){ 0.0f, 0.0f, 256.0f, 128.0f }, fit(m, 2.0f, 1.0f), WHITE);
    draw_outline(g->course, m);
    snprintf(line, sizeof line, "%s %d/%d", NetTexts_Get(NT_PLAYERS), g->players, NET_PLAYERS);
    text(c.x0 + 2.0f, c.y1 - s_at.text * 1.2f, s_at.text, width(c) * 0.5f, -1, BLACK, line);
    if (g->racing || g->players >= NET_PLAYERS)
        text(c.x1 - 2.0f, c.y1 - s_at.text * 1.2f, s_at.text, width(c) * 0.5f, 1, RED,
             NetTexts_Get(g->racing ? NT_NOW_RACING : NT_FULL_NOW));
}

/* ---- the rows of each page ---- */
static Row *add_row(Act act, const char *text, const char *help)
{
    Row *r = &s_ui.row[s_ui.rows++];

    memset(r, 0, sizeof *r);
    r->act = act;
    r->help = help;
    snprintf(r->text, sizeof r->text, "%s", text);
    return r;
}

static Row *add_value(Act act, const char *text, const char *help)
{
    Row *r = add_row(act, text, help);

    r->value = true;
    return r;
}

static void lobby_rows(void)
{
    const NetLobby *l = &g_net.lobby;
    bool ready = NetSession_Me()->ready != 0, can = NetSession_CanStart() != 0;
    /* what the host waits for */
    NetText start = can ? NT_HELP_START : NetSession_Players() < 2 ? NT_HELP_ALONE : NT_HELP_NOT_READY;
    Row *r = add_row(ACT_READY, NetTexts_Get(NT_READY),
                     NetTexts_Get(g_net.host ? ready ? start : NT_HELP_READY_HOST : ready ? NT_HELP_IS_READY : NT_HELP_READY));

    r->box = true;
    r->ticked = ready;
    if (g_net.host)
        add_row(ACT_START, NetTexts_Get(NT_START), NetTexts_Get(start))->off = !can;
    add_row(ACT_CAR, NetTexts_Message(MSG_MACHINE), NetTexts_Get(NT_HELP_MACHINE));
    if (g_net.host) {
        add_row(ACT_COURSE, NetTexts_Message(MSG_COURSE), NetTexts_Get(NT_HELP_COURSE));
        add_value(ACT_CLASS, class_name(l->carClass), NetTexts_Get(NT_HELP_CLASS));
        add_value(ACT_HANDICAP, NetTexts_Message(s_handicap[l->catchUp % CATCH_UPS]), NetTexts_Get(NT_HELP_HANDICAP));
    }
    add_row(ACT_LEAVE, NetTexts_Get(NT_LEAVE), NetTexts_Get(NT_HELP_LEAVE));
}

static void make_rows(void)
{
    char line[48];

    s_ui.rows = 0;
    switch (s_ui.page) {
    case PAGE_FIRST:
        add_row(ACT_HOST, NetTexts_Message(MSG_HOST_RACE), NetTexts_Get(os_net_has_near() ? NT_HELP_HOST_NEAR : NT_HELP_HOST));
        add_row(ACT_SEARCH, NetTexts_Message(MSG_SEARCH_RACE), NetTexts_Get(os_net_has_near() ? NT_HELP_SEARCH_NEAR : NT_HELP_SEARCH));
        add_row(ACT_BACK, NetTexts_Message(MSG_BACK), NetTexts_Get(NT_HELP_BACK));
        break;
    case PAGE_SEARCH:
        for (int i = 0; i < g_net.games && i < NET_GAMES; i++) {
            const NetGame *g = &g_net.found[i];
            NetText help = !g->same ? NT_HELP_VERSION : g->racing ? NT_HELP_RACING
                         : g->players >= NET_PLAYERS ? NT_HELP_FULL : NT_HELP_ENTER;

            add_row(ACT_ENTER, g->host, NetTexts_Get(help))->off = help != NT_HELP_ENTER;
        }
        add_row(ACT_BACK, NetTexts_Message(MSG_BACK), NetTexts_Get(NT_HELP_BACK));
        break;
    case PAGE_LOBBY:
        lobby_rows();
        break;
    case PAGE_CAR:
        add_value(ACT_MACHINE, NetTexts_Message(MSG_MACHINE), NetTexts_Get(NT_HELP_MACHINE));
        snprintf(line, sizeof line, "%s %d/%d", NetTexts_Message(MSG_COLOUR), s_ui.pick.colour + 1, COLOURS);
        add_value(ACT_COLOUR, line, NetTexts_Get(NT_HELP_COLOUR));
        add_value(ACT_GEARS, NetTexts_Message(s_ui.pick.manual ? MSG_MANUAL : MSG_AUTOMATIC), NetTexts_Get(NT_HELP_GEARS));
        add_row(ACT_OK, NetTexts_Message(MSG_OK), NetTexts_Get(NT_HELP_PICK));
        add_row(ACT_BACK, NetTexts_Message(MSG_BACK), NetTexts_Get(NT_HELP_BACK));
        break;
    case PAGE_COURSE:
        add_row(ACT_OK, NetTexts_Message(MSG_OK), NetTexts_Get(NT_HELP_COURSE));
        add_row(ACT_BACK, NetTexts_Message(MSG_BACK), NetTexts_Get(NT_HELP_BACK));
        break;
    case PAGE_RESULTS:
        add_row(ACT_OK, NetTexts_Get(NT_LOBBY), NetTexts_Get(NT_HELP_LOBBY));
        add_row(ACT_LEAVE, NetTexts_Get(NT_LEAVE), NetTexts_Get(NT_HELP_LEAVE));
        break;
    case PAGE_JOIN:
    case PAGE_NOTE:
        break;                          /* questions, without a panel */
    }
    s_ui.cursor = rr_clampi(s_ui.cursor, 0, rr_maxi(s_ui.rows - 1, 0));
    lay_out(s_ui.rows);
}

/* ---- going from page to page ---- */
static void sound_move(void) { CMenuVoice_PlayEvent(CMenuVoice_Get(), 1); }
static void sound_choose(void) { CMenuVoice_PlayEvent(CMenuVoice_Get(), 0); }

static void go_to(Page page)
{
    if (s_ui.page == PAGE_LOBBY)
        s_ui.remembered = s_ui.cursor;
    if (s_ui.page == PAGE_CAR)
        clear_stand();
    s_ui.cursor = page == PAGE_LOBBY && (s_ui.page == PAGE_CAR || s_ui.page == PAGE_COURSE) ? s_ui.remembered : 0;
    s_ui.page = page;
    s_ui.age = 0;
}

static void show_note(NetText note, Page after)
{
    s_ui.note = note;
    s_ui.afterNote = after;
    go_to(PAGE_NOTE);
}

static NetText note_of(int ended)
{
    switch (ended) {
    case NET_END_NO_NETWORK: return NT_NO_NETWORK;
    case NET_END_HOST_LEFT:  return NT_HOST_LEFT;
    case NET_END_FULL:       return NT_FULL;
    case NET_END_RACING:     return NT_RACING;
    case NET_END_VERSION:    return NT_VERSION;
    default:                 return NT_LOST;
    }
}

/* The session goes its own way: a game entered, or one that is no more. */
static void follow_session(void)
{
    bool inside = s_ui.page == PAGE_LOBBY || s_ui.page == PAGE_CAR || s_ui.page == PAGE_COURSE || s_ui.page == PAGE_RESULTS;

    if (g_net.ended != NET_END_NONE) {
        NetText note = note_of(g_net.ended);

        g_net.ended = NET_END_NONE;
        if (s_ui.page != PAGE_NOTE)
            show_note(note, g_net.state == NET_SEARCHING ? PAGE_SEARCH : PAGE_FIRST);
        return;
    }
    if (s_ui.page == PAGE_JOIN && g_net.state != NET_JOINING)
        go_to(g_net.state == NET_IN_GAME ? PAGE_LOBBY : g_net.state == NET_SEARCHING ? PAGE_SEARCH : PAGE_FIRST);
    else if ((inside && g_net.state != NET_IN_GAME) || (s_ui.page == PAGE_SEARCH && g_net.state != NET_SEARCHING))
        go_to(PAGE_FIRST);
    /* the host has chosen another class meanwhile */
    if (s_ui.page == PAGE_CAR)
        s_ui.pick.car = (uint8_t)NetScreens_FitCar(s_ui.pick.car, g_net.lobby.carClass);
}

static void leave_game(void)
{
    NetSession_Leave();
    go_to(PAGE_FIRST);
}

static void go_back(void)
{
    sound_choose();
    switch (s_ui.page) {
    case PAGE_FIRST:
        s_ui.answer = NET_SCREENS_LEAVE;
        break;
    case PAGE_SEARCH:
    case PAGE_JOIN:
    case PAGE_LOBBY:
        leave_game();
        break;
    case PAGE_CAR:
    case PAGE_COURSE:
    case PAGE_RESULTS:
        go_to(PAGE_LOBBY);
        break;
    case PAGE_NOTE:
        go_to(s_ui.afterNote);
        break;
    }
}

/* One on or one back, round the ends. */
static int turn(int value, int by, int first, int count) { return first + (value - first + by + count) % count; }

static void change_value(Act act, int by)
{
    const NetLobby *l = &g_net.lobby;
    int car;

    sound_move();
    switch (act) {
    case ACT_CLASS:
        g_netClass = turn(l->carClass, by, 1, CLASSES);
        NetSession_SetRace(l->course, g_netClass, l->catchUp);
        break;
    case ACT_HANDICAP:
        g_netCatchUp = turn(l->catchUp, by, 0, CATCH_UPS);
        NetSession_SetRace(l->course, l->carClass, g_netCatchUp);
        break;
    case ACT_MACHINE:
        car = s_ui.pick.car;
        cars_of(class_of(car), turn(place_of(car), by, 0, cars_of(class_of(car), 0, NULL)), &car);
        s_ui.pick.car = (uint8_t)car;
        break;
    case ACT_COLOUR:
        s_ui.pick.colour = (uint8_t)turn(s_ui.pick.colour, by, 0, COLOURS);
        break;
    case ACT_GEARS:
        s_ui.pick.manual = !s_ui.pick.manual;
        break;
    default:
        break;
    }
}

static void take_pick(void)
{
    if (s_ui.page == PAGE_CAR) {
        g_netOwn.car = s_ui.pick.car;
        g_netOwn.colour = s_ui.pick.colour;
        g_netOwn.manual = s_ui.pick.manual;
        NetSession_SetCar(g_netOwn.car, g_netOwn.colour, g_netOwn.manual);
    } else if (s_ui.page == PAGE_COURSE) {
        g_netCourse = s_ui.course;
        NetSession_SetRace(s_ui.course, g_net.lobby.carClass, g_net.lobby.catchUp);
    }
}

static void act_on(const Row *r)
{
    if (r->off)
        return;
    sound_choose();
    switch (r->act) {
    case ACT_HOST:
        g_netOwn.car = (uint8_t)NetScreens_FitCar(g_netOwn.car, g_netClass);
        if (NetSession_Host(&g_netOwn, g_netCourse, g_netClass) == 0) {
            NetSession_SetRace(g_netCourse, g_netClass, g_netCatchUp);
            go_to(PAGE_LOBBY);
        }
        break;
    case ACT_SEARCH:
        if (NetSession_Search(&g_netOwn) == 0)
            go_to(PAGE_SEARCH);
        break;
    case ACT_ENTER:
        NetSession_Join(&g_net.found[s_ui.cursor]);
        if (g_net.state == NET_JOINING)
            go_to(PAGE_JOIN);
        break;
    case ACT_START:
        NetSession_Start(game_random());
        break;
    case ACT_READY:
        NetSession_SetReady(!NetSession_Me()->ready);
        break;
    case ACT_CAR:
        NetSession_SetReady(0);
        s_ui.pick = *NetSession_Me();
        go_to(PAGE_CAR);
        break;
    case ACT_COURSE:
        s_ui.course = g_net.lobby.course;
        go_to(PAGE_COURSE);
        break;
    case ACT_LEAVE:
        leave_game();
        break;
    case ACT_OK:
    case ACT_MACHINE:                   /* a press on what is being chosen takes it */
    case ACT_COLOUR:
    case ACT_GEARS:
        take_pick();
        go_to(PAGE_LOBBY);
        break;
    case ACT_CLASS:
    case ACT_HANDICAP:
        change_value(r->act, 1);
        break;
    case ACT_BACK:
        if (s_ui.page == PAGE_FIRST)
            s_ui.answer = NET_SCREENS_LEAVE;
        else if (s_ui.page == PAGE_SEARCH)
            leave_game();
        else
            go_to(PAGE_LOBBY);
        break;
    }
}

/* ---- what the player does ---- */
static bool tapped(Box b) { return TouchTapped(b.x0, b.y0, b.x1, b.y1, GFX_ANCHOR_CENTRE) != 0; }

/* A tap that means nothing here must not go on to be a press of the cross. */
static void drop_tap(void)
{
    float x, y;

    if (os_touch_tap(&x, &y))
        os_touch_take();
}

/* As if the row that does it were chosen. */
static void choose(Act act)
{
    for (int i = 0; i < s_ui.rows; i++)
        if (s_ui.row[i].act == act) {
            s_ui.cursor = i;
            act_on(&s_ui.row[i]);
            return;
        }
}

/* Takes a tap on something of the page's contents. */
static bool tap_contents(void)
{
    Box m;

    switch (s_ui.page) {
    case PAGE_LOBBY:
        if (tapped(place_box(g_net.me))) {
            choose(ACT_CAR);                    /* the player's own place */
            return true;
        }
        if (g_net.host && tapped(race_box())) {
            choose(ACT_COURSE);
            return true;
        }
        break;
    case PAGE_CAR:
        for (int i = 0; i < cars_of(class_of(s_ui.pick.car), 0, NULL); i++)
            if (tapped(icon_box(i))) {
                int car = s_ui.pick.car;

                cars_of(class_of(car), i, &car);
                s_ui.pick.car = (uint8_t)car;
                sound_move();
                return true;
            }
        break;
    case PAGE_COURSE:
        for (int i = 0; i < COURSES; i++)
            if (tapped(square_box(i))) {
                s_ui.course = i + 1;
                sound_move();
                return true;
            }
        m = course_box();
        for (int side = 0; side < 2; side++) {
            float middle = (m.x0 + m.x1) * 0.5f;
            if (tapped(side ? (Box){ middle, m.y0, m.x1, m.y1 } : (Box){ m.x0, m.y0, middle, m.y1 })) {
                s_ui.course = turn(s_ui.course, side ? 1 : -1, 1, COURSES);
                sound_move();
                return true;
            }
        }
        break;
    default:
        break;
    }
    return false;
}

static bool tap_rows(void)
{
    for (int i = 0; i < s_ui.rows; i++) {
        const Row *r = &s_ui.row[i];
        Box b = row_box(i);

        if (r->value) {
            Box less = b;

            less.x1 = (value_arrow(-1) + value_arrow(1)) * 0.5f;
            less.x0 = value_arrow(-1) - (less.x1 - value_arrow(-1));
            if (tapped(less)) {
                s_ui.cursor = i;
                change_value(r->act, -1);
                return true;
            }
        }
        if (tapped(b)) {
            s_ui.cursor = i;
            s_ui.cursorAt = b.y0;               /* the band is there at once */
            if (r->value)
                change_value(r->act, 1);
            else
                act_on(r);
            return true;
        }
    }
    return false;
}

/* Up and down among n answers of a question; returns whether one is taken. */
static bool ask(int *cursor, int n)
{
    uint32_t repeat = g_padReader.repeat;
    int by = (repeat & PAD_DOWN ? 1 : 0) - (repeat & PAD_UP ? 1 : 0);

    if (by && n > 1) {
        *cursor = turn(*cursor, by, 0, n);
        sound_move();
    }
    for (int i = 0; i < n; i++)
        if (tapped(answer_box(i))) {
            *cursor = i;
            return true;
        }
    drop_tap();
    return (g_padReader.pressed & PAD_CROSS) != 0;
}

static void take_input(void)
{
    uint32_t pressed = g_padReader.pressed, repeat = g_padReader.repeat;
    int down = (repeat & PAD_DOWN ? 1 : 0) - (repeat & PAD_UP ? 1 : 0);
    int right = (repeat & PAD_RIGHT ? 1 : 0) - (repeat & PAD_LEFT ? 1 : 0);
    const Row *r = &s_ui.row[s_ui.cursor];
    int none = 0;

    if (s_ui.age < 2) {                 /* the press that led here */
        drop_tap();
        return;
    }
    os_touch_back(OS_PAD_CIRCLE);
    if (s_ui.page == PAGE_NOTE || s_ui.page == PAGE_JOIN) {
        if (ask(&none, 1) || (pressed & PAD_CIRCLE))
            go_back();
        return;
    }
    if (tap_rows() || tap_contents())
        return;
    drop_tap();
    if (s_ui.page == PAGE_COURSE || s_ui.page == PAGE_CAR)
        os_touch_value_across();
    if (down) {
        s_ui.cursor = turn(s_ui.cursor, down, 0, s_ui.rows);
        sound_move();
    } else if (right && s_ui.page == PAGE_COURSE) {
        s_ui.course = turn(s_ui.course, right, 1, COURSES);
        sound_move();
    } else if (right && r->value) {
        change_value(r->act, right);
    } else if (right && s_ui.page == PAGE_CAR) {
        change_value(ACT_MACHINE, right);
    } else if (pressed & PAD_CROSS) {
        act_on(r);
    } else if (pressed & PAD_CIRCLE) {
        go_back();
    }
}

/* ---- the whole picture ---- */
static const char *heading(void)
{
    switch (s_ui.page) {
    case PAGE_SEARCH:  return NetTexts_Message(MSG_SEARCH_RACE);
    case PAGE_LOBBY:   return NetTexts_Get(NT_LOBBY);
    case PAGE_CAR:     return NetTexts_Message(MSG_MACHINE_SELECTION);
    case PAGE_COURSE:  return NetTexts_Message(MSG_COURSE);
    case PAGE_RESULTS: return NetTexts_Message(MSG_RESULTS);
    default:           return NULL;
    }
}

static void draw_page(void)
{
    const char *back = NetTexts_Message(MSG_BACK), *ok = NetTexts_Message(MSG_OK);

    begin_2d();
    if (s_ui.page == PAGE_NOTE) {
        fill(s_at.window, 0xff282828);
        draw_question(NetTexts_Get(s_ui.note), &ok, 1, 0);
        return;
    }
    if (s_ui.page == PAGE_JOIN) {
        draw_rings();
        draw_question(NetTexts_Get(NT_JOINING), &back, 1, 0);
        return;
    }
    if (s_ui.page == PAGE_SEARCH && !g_net.games)
        draw_rings();
    else
        draw_paper();
    switch (s_ui.page) {
    case PAGE_FIRST:
        draw_first_page();
        break;
    case PAGE_SEARCH:
        if (s_ui.cursor < g_net.games)
            draw_game(&g_net.found[s_ui.cursor]);
        else if (!g_net.games)
            text_in(s_at.content, s_at.text, 0, WHITE, NetTexts_Message(MSG_SEARCHING));
        break;
    case PAGE_LOBBY:
        draw_lobby();
        break;
    case PAGE_CAR:
        draw_car_page();
        break;
    case PAGE_COURSE:
        draw_course_page();
        break;
    case PAGE_RESULTS:
        draw_results();
        break;
    default:
        break;
    }
    /* the contents come up out of the paper */
    if (s_ui.age < FADE_TICKS && !(s_ui.page == PAGE_SEARCH && !g_net.games)) {
        Box c = s_at.window;
        GfxColor white = (GfxColor)(255 * (FADE_TICKS - s_ui.age) / FADE_TICKS) << 24 | 0xffffff;

        fill(c, white);
    }
    draw_rows();
    draw_title(heading());
    draw_foot(s_ui.rows ? s_ui.row[s_ui.cursor].help : NULL);
}

void NetScreens_Open(const TexPack *pictures, const NetResult *result, int count, int course)
{
    memset(s_ui.picture, 0, sizeof s_ui.picture);
    MenuFillTextures(s_ui.picture, PICTURES, pictures);
    open_stand();
    s_ui.answer = NET_SCREENS_OPEN;
    s_ui.page = PAGE_FIRST;
    s_ui.cursor = s_ui.remembered = 0;
    s_ui.age = 0;
    s_ui.results = count;
    s_ui.resultCourse = course;
    for (int i = 0; i < count; i++)
        s_ui.result[i] = result[i];
    if (g_net.state == NET_IN_GAME)
        go_to(count ? PAGE_RESULTS : PAGE_LOBBY);
    gfx_cut();
}

int NetScreens_Step(void)
{
    follow_session();
    make_rows();
    take_input();
    make_rows();
    if (s_ui.page == PAGE_CAR)
        step_stand(s_ui.pick.car);
    draw_page();
    s_ui.age++;
    return s_ui.answer;
}

void NetScreens_Close(void)
{
    close_stand();
    memset(s_ui.picture, 0, sizeof s_ui.picture);
}

/* ---- over the race ---- */
void NetScreens_OpenPause(void) { s_ui.pauseCursor = 0; }

int NetScreens_StepPause(void)
{
    const char *answer[2] = { NetTexts_Message(MSG_CONTINUE), NetTexts_Get(g_net.host ? NT_QUIT_RACE : NT_LEAVE_RACE) };
    bool taken;

    lay_out(0);
    os_touch_escape_is(OS_PAD_CIRCLE);
    taken = ask(&s_ui.pauseCursor, 2);
    begin_2d();
    fill(s_at.window, 0x90000000);
    draw_question(NULL, answer, 2, s_ui.pauseCursor);
    if (taken || (g_padReader.pressed & PAD_CIRCLE)) {
        sound_choose();
        return taken && s_ui.pauseCursor == 1 ? 2 : 1;
    }
    return 0;
}

void NetScreens_DrawWaiting(void)
{
    Box b;

    lay_out(0);
    begin_2d();
    b = s_at.safe;
    b.y0 = (b.y0 + b.y1) * 0.5f - s_at.rowHeight * 0.5f;
    b.y1 = b.y0 + s_at.rowHeight;
    fill((Box){ s_at.window.x0, b.y0, s_at.window.x1, b.y1 }, 0x90000000);
    text_in(b, s_at.text, 0, WHITE, NetTexts_Get(NT_WAITING));
}
