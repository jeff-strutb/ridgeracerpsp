/* MenuTouch.c: the menus by tapping what one sees.
 *
 * Nothing here knows the pages. A tap is matched against what the page's movie has just drawn, where it has drawn
 * it, and becomes presses of the pad, so that the movie does what it always does, sounds and all:
 *
 *   a row       the page's band is the cursor: a wide low sprite with a text in it. The texts lined up with that
 *               one are the list. Up or down is pressed until the tapped one lies in the band, looking at the
 *               page after each press (some lists run below a band that stands still, in others it moves),
 *               and then cross.
 *   an arrow    left or right; one beside another row of values goes to that row first.
 *   between     a page's two arrows: cross, for what they choose.
 *   a square    in the line below a chooser: left or right until it is the marked one.
 *   a prompt    a text that names a button presses it.
 *
 * The way there is not seen or heard: the movie runs through it at once, within the tick of the tap (rush).
 *
 * In an upright window the page's parts lie elsewhere; a tap is taken back to where the page has them first.
 *
 * What lies before the last thing that covers the whole screen is a page behind a question, and not looked at.
 * On a page without anything to choose the tap is left alone, and is cross; on any other a tap beside
 * everything does nothing. */
#include <stdlib.h>
#include <string.h>

#include "sequence/MenuTouch.h"

#include "MenuInt.h"
#include "rr/rr_math.h"
#include "rr/rr_os.h"
#include "rr/rr_view.h"
#include "sequence/MenuMain.h"
#include "sequence/MenuPause.h"
#include "sequence/RallyX.h"
#include "sequence/RallyXSetup.h"
#include "system/Pad.h"

enum { ITEMS = 384, ROWS = 24, STEPS = 64 };
#define SEEN       0.08f                /* less alpha than this is no text to tap */
#define PAGE_TOP   38.0f                /* the title above, and the line of help below, are no rows */
#define PAGE_END   246.0f
#define IN_BAND    7.0f                 /* from the band's middle to that of the text in it */
#define ROW_PITCH  34.0f                /* rows are not further apart */
#define THUMB      14.0f                /* around a small thing */

static SwgDrawn s_item[ITEMS];
static int s_n, s_front;                /* the first item of the page in front */

/* On the way to a row or square. */
static struct {
    uint32_t press;                     /* once there; 0: not on the way */
    int square;                         /* sideways, to a square */
    int text;                           /* the message it shows; 0: a picture */
    const MovieController *clip;        /* only compared */
    float x, at, band;                  /* where it begins, its middle, and the band's, a tick ago */
    int still, wait, lost, steps, stuck;
    float pressedAt;                    /* how far it was when a direction was last pressed */
} s_go;

/* The movie runs ahead, unseen: directions go straight into it. */
static SwgPlayer *s_rushing;
/* A main menu entry chosen by its name: cross follows once the page has turned. */
static int s_crossIn;
static uint32_t s_turnBy;               /* the direction it is to turn, not pressed yet */
/* The main menu is turning this many ticks more: it hears nothing, so a tap waits. */
enum { TURN = 42 };
static int s_turning;
/* A tap that came in a tick that drew nothing. */
static struct { float x, y; int held; } s_tap;

/* ---- what lies on the page ---- */
static float mid_x(const SwgDrawn *d) { return (d->x0 + d->x1) * 0.5f; }
static float mid_y(const SwgDrawn *d) { return (d->y0 + d->y1) * 0.5f; }
static float width(const SwgDrawn *d) { return d->x1 - d->x0; }
static float height(const SwgDrawn *d) { return d->y1 - d->y0; }
/* The message's number, read as the menus read it: one movie says TEX005015002. */
static int text_id(const SwgDrawn *d) { return d->text && !strncmp(d->text, "TEX", 3) ? atoi(d->text + 4) : 0; }

static int near_box(const SwgDrawn *d, float x, float y, float dx, float dy)
{
    return x >= d->x0 - dx && x <= d->x1 + dx && y >= d->y0 - dy && y <= d->y1 + dy;
}

static int within(const MovieController *clip, const char *name)
{
    for (; clip; clip = clip->parentClip)
        if (!strcmp(SwgClipName(clip), name))
            return 1;
    return 0;
}

static int below(const MovieController *clip, const MovieController *ancestor)
{
    while (clip && clip != ancestor)
        clip = clip->parentClip;
    return clip != NULL;
}

/* Pages that are not shown wait beside the window. */
static void look(const SwgPlayer *p)
{
    const RrView *v = rr_view();
    float x0 = v->tall ? 0.0f : v->x0, x1 = v->tall ? 480.0f : v->x1;
    int n = SwgMovieDrawnCount(p);

    s_n = s_front = 0;
    for (int i = 0; i < n && s_n < ITEMS; i++) {
        SwgDrawn *d = &s_item[s_n];

        SwgMovieGetDrawn(p, i, d);
        if (d->alpha < SEEN || width(d) <= 0.0f || height(d) <= 0.0f || d->x1 <= x0 || d->x0 >= x1
            || d->y1 <= v->y0 || d->y0 >= v->y1)
            continue;
        s_n++;
        if (d->sprite >= 0 && d->alpha > 0.3f && d->x0 <= 3.0f && d->y0 <= 3.0f && d->x1 >= 477.0f && d->y1 >= 269.0f)
            s_front = s_n;
    }
}

/* The title's choices are pictures of their words: NEW GAME beside CONTINUE, or alone when nothing is saved. */
static int in_title(const SwgDrawn *d) { return within(d->clip, "TitleText") || within(d->clip, "NewGameLogo"); }
static int is_row_text(const SwgDrawn *d)
{
    int id = text_id(d);

    if (mid_y(d) < PAGE_TOP || mid_y(d) > PAGE_END)
        return 0;
    return id ? id < MENU_LONG_LINE : d->sprite >= 0 && height(d) < 20.0f && in_title(d);
}

/* The page's band and the text in it. */
static const SwgDrawn *find_band(const SwgDrawn **chosen)
{
    for (int i = s_n - 1; i >= s_front; i--) {
        const SwgDrawn *b = &s_item[i], *best = NULL;
        float least = 1e9f;

        if (b->sprite < 0 || width(b) < 100.0f || height(b) < 12.0f || height(b) > 30.0f || mid_y(b) < PAGE_TOP
            || mid_y(b) > PAGE_END)
            continue;
        for (int k = i + 1; k < s_n; k++) {
            const SwgDrawn *t = &s_item[k];
            float dy = fabsf(mid_y(t) - mid_y(b)), far;

            if (dy > 14.0f || t->x1 < b->x0 || t->x0 > b->x1 || !is_row_text(t))
                continue;
            far = dy * 4.0f + (b->x0 <= 3.0f && !in_title(t) ? t->x0 - b->x0
                                                                              : fabsf(mid_x(t) - mid_x(b)));
            if (far < least) {
                least = far;
                best = t;
            }
        }
        if (best) {
            *chosen = best;
            return b;
        }
    }
    return NULL;
}

/* One above the other: their left ends or middles in line, or like stairs. */
static int lined_up(const SwgDrawn *a, const SwgDrawn *b)
{
    float dx = a->x0 - b->x0;

    return fabsf(dx) <= 4.0f || fabsf(mid_x(a) - mid_x(b)) <= 6.0f || fabsf(dx - (mid_y(a) - mid_y(b))) <= 4.0f;
}

/* The texts of the list the chosen one is in, from the top: those lined up with it in the smallest clip that has
   more than one, as far as they follow each other without a gap. */
static int find_rows(const SwgDrawn *chosen, const SwgDrawn **row)
{
    int n = 0, at = 0, first, last;

    for (const MovieController *clip = chosen->clip; clip && n < 2; clip = clip->parentClip) {
        n = 0;
        for (int i = s_front; i < s_n && n < ROWS; i++)
            if (is_row_text(&s_item[i]) && lined_up(&s_item[i], chosen) && below(s_item[i].clip, clip))
                row[n++] = &s_item[i];
    }
    for (int i = 1; i < n; i++)
        for (int k = i; k > 0 && mid_y(row[k]) < mid_y(row[k - 1]); k--) {
            const SwgDrawn *t = row[k];
            row[k] = row[k - 1];
            row[k - 1] = t;
        }
    while (at < n && row[at] != chosen)
        at++;
    for (first = at; first > 0 && mid_y(row[first]) - mid_y(row[first - 1]) <= ROW_PITCH; first--)
        ;
    for (last = at; last + 1 < n && mid_y(row[last + 1]) - mid_y(row[last]) <= ROW_PITCH; last++)
        ;
    memmove(row, row + first, (size_t)(last - first + 1) * sizeof *row);
    return last - first + 1;
}

static const SwgDrawn *row_at(const SwgDrawn **row, int n, float y)
{
    const SwgDrawn *best = NULL;
    float least = 13.0f;                /* half of what lies between most rows */

    for (int i = 0; i < n; i++)
        if (fabsf(mid_y(row[i]) - y) < least) {
            least = fabsf(mid_y(row[i]) - y);
            best = row[i];
        }
    return best;
}

/* A chooser's arrows are a sprite of 24 by 24 and its mirror image, one on either side of the screen's middle. The
   one across from it: */
static int is_arrow(const SwgDrawn *d)
{
    return d->sprite >= 0 && d->alpha > 0.3f && fabsf(width(d) - 24.0f) < 1.5f && fabsf(height(d) - 24.0f) < 1.5f;
}
static const SwgDrawn *across(const SwgDrawn *a)
{
    for (int i = s_front; i < s_n; i++) {
        const SwgDrawn *b = &s_item[i];
        if (is_arrow(b) && b->sprite == a->sprite && fabsf(b->y0 - a->y0) < 3.0f
            && (mid_x(b) < 240.0f) != (mid_x(a) < 240.0f))
            return b;
    }
    return NULL;
}

/* Several rows with arrows: settings, each with a value between its two. */
static int has_values(void)
{
    int n = 0;

    for (int i = s_front; i < s_n; i++)
        n += is_arrow(&s_item[i]) && across(&s_item[i]);
    return n > 2;
}

/* The squares Navi1, Navi2 ... below a chooser, all one clip with eight frames: Nav_001 plain, Nav_002 marked, and
   three more such pairs for what is locked, done and the like. */
static int is_square(const SwgDrawn *d)
{
    return d->sprite >= 0 && fabsf(width(d) - 12.0f) < 1.5f && fabsf(height(d) - 12.0f) < 1.5f
        && !strncmp(SwgClipName(d->clip), "Navi", 4);
}

static int is_marked_square(const SwgDrawn *d)
{
    return is_square(d) && (d->clip->shownFrame & 1);
}

/* ---- on the way ---- */
static void press_direction(uint32_t button)
{
    if (s_rushing)
        SwgMovieSendKey(s_rushing, button == OS_PAD_UP ? 'w' : button == OS_PAD_DOWN ? 'x' : button == OS_PAD_LEFT ? 'a' : 'd');
    else
        os_touch_press(button);
}

static void go_to(const SwgDrawn *d, uint32_t press)
{
    memset(&s_go, 0, sizeof s_go);
    s_go.press = press;
    s_go.square = is_square(d);
    s_go.clip = d->clip;
    s_go.at = s_go.square ? mid_x(d) : mid_y(d);
    s_go.x = d->x0;
    s_go.pressedAt = 1e9f;
    s_go.text = text_id(d);
}

/* The one nearest to where it was: the same text may stand at both ends of a list that goes round, and the title's
   words are other pictures when they are chosen. */
static const SwgDrawn *find_goal(void)
{
    const SwgDrawn *best = NULL;
    float least = 1e9f;

    for (int i = s_front; i < s_n; i++) {
        const SwgDrawn *d = &s_item[i];
        float far = s_go.square ? 0.0f : fabsf(mid_y(d) - s_go.at) + fabsf(d->x0 - s_go.x);
        int same = s_go.square ? is_square(d) && d->clip == s_go.clip : text_id(d) == s_go.text && is_row_text(d);

        if (same && far < least) {
            least = far;
            best = d;
        }
    }
    return best;
}

/* When the movie does not come along unseen, as when it waits for a car's files: the rest at its own pace. */
static int walk_on(void)
{
    if (!s_rushing)
        return 0;
    s_go.lost = s_go.stuck = 0;
    s_rushing = NULL;
    return 1;
}

static void go_on(void)
{
    const SwgDrawn *goal = find_goal(), *band = NULL, *chosen;
    float at, mark, off;

    if (s_go.square) {
        for (int i = s_front; i < s_n; i++)
            if (is_marked_square(&s_item[i]))
                band = &s_item[i];
    } else
        band = find_band(&chosen);
    if (!goal || !band) {
        if (++s_go.lost > 20 && !walk_on())
            s_go.press = 0;             /* another page */
        return;
    }
    s_go.lost = 0;
    at = s_go.square ? mid_x(goal) : mid_y(goal);
    mark = s_go.square ? mid_x(band) : mid_y(band);
    if (fabsf(at - s_go.at) > 0.3f || fabsf(mark - s_go.band) > 0.3f)
        s_go.still = 0;
    else
        s_go.still++;
    s_go.x = goal->x0;
    s_go.at = at;
    s_go.band = mark;
    if (s_go.wait > 0) {
        s_go.wait--;
        return;
    }
    off = at - mark;
    if (fabsf(off) <= IN_BAND) {
        if (s_go.still < 6 && !s_go.square)
            return;                     /* a page takes no button while it moves */
        if (!s_go.square)
            os_touch_press(s_go.press);
        s_go.press = 0;
        return;
    }
    if (s_go.still < 2)
        return;
    if (fabsf(off - s_go.pressedAt) < 1.0f) {
        if (++s_go.stuck > 3) {
            if (!walk_on())
                s_go.press = 0;
            return;
        }
    } else {
        s_go.stuck = 0;
        if (s_go.square && s_go.pressedAt < 1e8f && (off < 0.0f) != (s_go.pressedAt < 0.0f)) {
            s_go.press = 0;             /* it went past: that one is passed over */
            return;
        }
    }
    if (++s_go.steps > STEPS) {
        s_go.press = 0;
        return;
    }
    s_go.pressedAt = off;
    s_go.wait = 6;
    press_direction(s_go.square ? (off < 0.0f ? OS_PAD_LEFT : OS_PAD_RIGHT) : (off < 0.0f ? OS_PAD_UP : OS_PAD_DOWN));
}

/* ---- a tap ---- */
/* The button a text of the movie names. */
static uint32_t button_named(const SwgDrawn *d)
{
    switch (text_id(d)) {
    case 2001002:                       /* PRESS START BUTTON */
    case 6035008:                       /* ... to start the race */
        return OS_PAD_START;
    case 3003013: case 3003014:         /* SELECT BUTTON : CHANGE COLOR */
    case 104016002:                     /* ... to go on from Rally-X to the title */
        return OS_PAD_SELECT;
    case 104016001:                     /* of Rally-X: how to play and leave it, or to begin */
        return g_rallyXAttract ? OS_PAD_START : OS_PAD_SELECT;
    }
    return 0;
}

static int tap_prompt(float x, float y)
{
    for (int i = s_front; i < s_n; i++) {
        uint32_t button = button_named(&s_item[i]);
        if (button && near_box(&s_item[i], x, y, THUMB, 10.0f)) {
            os_touch_press(button);
            return 1;
        }
        /* The next race's course, which a guest in a wireless race proposes. */
        if (text_id(&s_item[i]) == 9002050 && near_box(&s_item[i], x, y, THUMB, 10.0f)) {
            os_touch_press(x < mid_x(&s_item[i]) ? OS_PAD_LEFT : OS_PAD_RIGHT);
            return 1;
        }
    }
    return 0;
}

/* 1: the page has arrows, and the tap was for them. -1: it has, and it was not. */
static int tap_arrow(float x, float y, const SwgDrawn *band, const SwgDrawn **row, int rows)
{
    const SwgDrawn *best = NULL, *other = NULL;
    float least = 1e9f;
    int pairs = 0;

    for (int i = s_front; i < s_n; i++) {
        const SwgDrawn *a = &s_item[i], *b = is_arrow(a) ? across(a) : NULL;
        float far = fabsf(mid_x(a) - x) + fabsf(mid_y(a) - y) * 2.0f;

        if (!b)
            continue;
        pairs++;
        if (near_box(a, x, y, THUMB, THUMB) && far < least) {
            least = far;
            best = a;
        }
        other = a->x0 < b->x0 ? a : b;
    }
    if (best) {
        uint32_t press = best->x0 < across(best)->x0 ? OS_PAD_LEFT : OS_PAD_RIGHT;
        const SwgDrawn *line = pairs > 2 ? row_at(row, rows, mid_y(best)) : NULL;

        if (line && band && fabsf(mid_y(line) - mid_y(band)) > IN_BAND)
            go_to(line, press);
        else
            os_touch_press(press);
        return 1;
    }
    if (pairs == 2 && x > other->x1 && x < across(other)->x0 && y > PAGE_TOP && y < 220.0f) {
        os_touch_press(OS_PAD_CROSS);
        return 1;
    }
    return pairs ? -1 : 0;
}

static int tap_square(float x, float y)
{
    const SwgDrawn *best = NULL;

    for (int i = s_front; i < s_n; i++)
        if (is_square(&s_item[i]) && near_box(&s_item[i], x, y, 7.0f, 8.0f)
            && (!best || fabsf(mid_x(&s_item[i]) - x) < fabsf(mid_x(best) - x)))
            best = &s_item[i];
    if (best)
        go_to(best, OS_PAD_CROSS);
    return best != NULL;
}

/* The main menu turns like a drum: the entry in the middle, the names of those before and after it above and
   below, and at the left the arrows, on either side of the band. */
static int tap_main_menu(float x, float y)
{
    const SwgDrawn *band = NULL;
    float off;

    for (int i = s_front; i < s_n; i++)
        if (!strcmp(SwgClipName(s_item[i].clip), "NextLineBar"))
            band = &s_item[i];
    if (!band)
        return 0;
    off = y - mid_y(band);
    if (s_crossIn || y > PAGE_END)
        return 1;                       /* it is turning */
    if (x < 85.0f) {
        if (fabsf(off) < 55.0f)
            os_touch_press(off < 0.0f ? OS_PAD_UP : OS_PAD_DOWN);
    } else if (off < -60.0f || off > 60.0f) {
        if (x > 200.0f || off > 0.0f) {         /* the game's own name is at the upper left */
            s_turnBy = off < 0.0f ? OS_PAD_UP : OS_PAD_DOWN;
            s_crossIn = TURN;
        }
    } else
        os_touch_press(OS_PAD_CROSS);
    return 1;
}

/* 1: the tap is taken. */
static int tap(const SwgPlayer *p, float x, float y)
{
    const SwgDrawn *row[ROWS], *chosen = NULL, *band, *hit;
    int rows = 0, arrows;

    s_go.press = 0;
    SwgMoviePoint(p, &x, &y);
    if (RallyXRunning()) {
        if (!tap_prompt(x, y))
            os_touch_press(g_rallyXAttract ? OS_PAD_START : OS_PAD_CIRCLE);     /* circle is the smoke screen */
        return 1;
    }
    if (tap_prompt(x, y) || tap_main_menu(x, y))
        return 1;
    band = find_band(&chosen);
    if (band)
        rows = find_rows(chosen, row);
    arrows = tap_arrow(x, y, band, row, rows);
    if (arrows > 0 || tap_square(x, y))
        return 1;
    hit = row_at(row, rows, y);
    if (hit && (x >= band->x0 || band->x0 <= 3.0f || x >= hit->x0 - 30.0f) && x <= rr_maxf(band->x1, hit->x1 + 30.0f)) {
        go_to(hit, OS_PAD_CROSS);
        return 1;
    }
    /* The question whether the driver's name is right: a tap on the name writes it anew, as NO does. */
    for (int i = s_front; i < s_n; i++)
        if (text_id(&s_item[i]) == 2007001 && near_box(&s_item[i], x, y, THUMB, 4.0f))
            for (int k = 0; k < rows; k++)
                if (text_id(row[k]) == 2007005)
                    go_to(row[k], OS_PAD_CROSS);
    return arrows || rows > 1 || (!rows && SwgMovieKeyClip(p, 'x'));
}

/* The way to what was tapped, all of it in this tick: the movie's steps up to there are neither drawn nor heard, as
   are those of a tick that came late. What is left when the movie does not come along goes on tick by tick. */
static void rush(CBaseMenu *self)
{
    enum { MOST = 900 };                /* steps */
    SwgPlayer *p = menu_player(self);

    s_rushing = p;
    SwgMovieSetCallback(p, NULL, NULL);
    if (s_turnBy)
        press_direction(s_turnBy);
    s_turnBy = 0;
    for (int i = 0; i < MOST && s_rushing && (s_go.press || s_crossIn) && !self->moviePlaying && !p->state; i++) {
        SwgMovieStep(p);
        if (s_crossIn) {
            if (--s_crossIn == 0)
                os_touch_press(OS_PAD_CROSS);
            continue;
        }
        SwgMovieMeasure(p);
        look(p);
        go_on();
    }
    SwgMovieSetCallback(p, PlayMenuMovieSound, NULL);
    s_rushing = NULL;
}

/* ---- each tick ---- */
void MenuTouchStep(CBaseMenu *self)
{
    const SwgPlayer *p = menu_player(self);
    float x, y;
    int tapped = os_touch_tap(&x, &y), held = s_tap.held && !tapped;

    s_tap.held = 0;
    if (held) {
        x = s_tap.x;
        y = s_tap.y;
    }
    if (os_touch_active() && !RallyXRunning() && self->vt != &g_CPauseMenuVtbl) {
        /* Every page that can go back does it with triangle and square. The title does not count: it hears them only
           while NEW GAME is chosen beside CONTINUE. Over a game there is no button for it: a paused race has
           CONTINUE, and Rally-X a line of text that quits. */
        const MovieController *back = SwgMovieKeyClip(p, 'e');
        if (back && !within(back, "rrm200"))
            os_touch_back(OS_PAD_TRIANGLE);
        look(p);
        if (has_values())
            os_touch_value_across();
    }
    if (s_crossIn && --s_crossIn == 0)
        os_touch_press(OS_PAD_CROSS);
    s_turning -= s_turning > 0;
    if ((g_padReader.repeat & (PAD_UP | PAD_DOWN)) && !s_turning && self->vt == &g_CMainMenuVtbl)
        s_turning = TURN;
    if ((tapped || held) && s_turning && !s_crossIn) {
        os_touch_take();
        s_tap.x = x;
        s_tap.y = y;
        s_tap.held = 1;
        return;
    }
    if (!tapped && !held && !s_go.press)
        return;
    look(p);
    if (!tapped && !held)
        go_on();
    else if (tap(p, x, y)) {
        os_touch_take();
        if (s_go.press || s_turnBy)
            rush(self);
    } else if (held)
        os_touch_press(OS_PAD_CROSS);   /* it was taken when it came */
}

void MenuTouchHold(void)
{
    if (os_touch_tap(&s_tap.x, &s_tap.y)) {
        os_touch_take();
        s_tap.held = 1;
    }
}

int TouchTapped(float x0, float y0, float x1, float y1, int anchor)
{
    float x, y, sx, ox, sy, oy;

    if (!os_touch_tap(&x, &y))
        return 0;
    rr_view_place(anchor, &sx, &ox, &sy, &oy);
    x = (x - ox) / sx;
    y = (y - oy) / sy;
    if (x < x0 || x >= x1 || y < y0 || y >= y1)
        return 0;
    os_touch_take();
    return 1;
}
