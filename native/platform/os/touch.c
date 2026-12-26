/* touch.c: the game played with fingers.
 *
 * All sizes are in points (host_window_scale), so that a thumb finds the same room on a phone and on a tablet.
 *
 * While the player drives (os_touch_driving, said each tick):
 *   the wheel   a finger on the right 70% of the screen, anywhere there. A wheel is drawn where it lands and turns
 *               with it. Its radius is the way to full lock: a thumb on the rim is the stick at its end. Past that
 *               the wheel slides along, and near the edge of the screen it is smaller, so that the rim is always
 *               within reach. The steering is as fine as a controller's stick. The gas is held for as long as the
 *               finger is there: there is no pad for it.
 *   the pedals  the left 30%: BOOST above and BRAKE below. All of the zone belongs to one of them, and a finger
 *               slides from one to the other. BOOST holds the gas too; the brake is stronger than the gas.
 *   the gears   with the manual transmission only: two small pads, one right of each pedal. A finger that slides there
 *               keeps the brake it comes from.
 *   the top     pause, two bars in the middle (also a tap with two fingers right of the pedals), and the view; below
 *               the mirror where there is one.
 * They press the buttons that the player's layout in the game has for them (os_pad_set_drive_buttons,
 * os_touch_set_drive_buttons).
 *
 * Elsewhere:
 *   a tap       is the game's (os_touch_tap). On a text that names a button (os_touch_box) it presses that one, and
 *               one that nobody has a use for presses cross.
 *   a swipe     of 30 points or more is one step in a direction, and the content follows the finger: to the left is
 *               right, up is down. A value (os_touch_value_row) goes up with the finger.
 *   a finger    that rests while another taps holds SELECT, for the two things that the game asks that of.
 *   back        where a menu can go back (os_touch_back), a red band with an arrow at the lower right. There is none in
 *               a race; the dialogs have it for their cancel, over a race too.
 *
 * Anywhere a tap with two fingers is START, and one with three opens the pause menu. The phone's own back,
 * where it has one, is pause in a race and goes on from there, and elsewhere does what the red band would.
 *
 * Nothing here is drawn or pressed until a finger has touched the screen, or, on a phone, a controller or keyboard
 * has been used last. */
#include <math.h>
#include <stdlib.h>

#include "os/os_int.h"
#include "rr/rr_view.h"

#define WHEEL_RADIUS  60.0f             /* to the middle of the rim, in points: sideways, the way to full lock */
#define WHEEL_LEAST   24.0f             /* the same beside the edge of the screen */
#define WHEEL_EDGE    6.0f              /* a thumb gets no nearer to the edge */
#define WHEEL_RIM     44.0f             /* the rim's middle in the wheel's drawing, which is 100 wide */
#define WHEEL_TURN    (90.0f * 3.14159265f / 180.0f)        /* at full lock; 120 would look like none */
#define PEDAL_ZONE    0.3f              /* of the screen's width */
#define TAP_TICKS     15                /* a quarter of a second */
#define TAP_POINTS    12.0f
#define SWIPE_POINTS  30.0f

enum { FINGERS = 10, QUEUE = 16, TAPS = 4, BUTTONS = 10, BOXES = 16 };
enum { ROLE_NONE, ROLE_WHEEL, ROLE_PEDAL, ROLE_PAUSE, ROLE_VIEW, ROLE_BUTTON, ROLE_MENU, ROLE_HOLD };
enum { PAD_NONE, PAD_BRAKE, PAD_BOOST, PAD_UP, PAD_DOWN };

typedef struct Point { float x, y; } Point;
typedef struct Rect { float x, y, w, h; } Rect;

typedef struct Finger {
    int id, used, role;
    Point from, at;                     /* where it landed, and is, in points */
    uint32_t since;
    int pad, pedal;                     /* ROLE_PEDAL: the pad it is on, and the pedal it holds */
    uint32_t button;                    /* ROLE_BUTTON */
} Finger;

static Finger   s_finger[FINGERS];
static int      s_active;               /* the screen was touched last */
static int      s_said, s_driving, s_manual;
static float    s_nitrous[3];           /* the bottles, 0 to 1 */
static float    s_below;                /* where the mirror ends, in the game's pixels */
static int      s_below_ticks;          /* until it is gone */
static int      s_value, s_value_said;
static int      s_across, s_across_said;
static int      s_direct, s_direct_said;        /* swipes steer */
static uint32_t s_back, s_back_said;    /* what goes back on this screen */
static uint32_t s_escape, s_escape_said;        /* and what the phone's own back does, where that has no button */
static float    s_wheel_x, s_wheel_y, s_wheel_r = WHEEL_RADIUS, s_steer;

static uint32_t s_gesture_at;           /* from the first finger down to the last up */
static int      s_gesture_fingers, s_gesture_moved, s_gesture_wheel;

static uint32_t s_latch;                /* pressed since the last tick, if only for a moment */
static uint32_t s_queue[QUEUE], s_out;  /* os_touch_press; the one that is down this tick */
static int      s_queued, s_gap;
static Point    s_tap[TAPS];            /* taps to come, in points */
static int      s_taps;
static Point    s_tap_now;
static int      s_tap_live;
static int      s_controls;             /* three fingers */

static uint32_t s_named, s_named_last;  /* the buttons that texts name: this tick, and in the last moment */
static uint32_t s_named_at[16];
static struct { Rect r; uint32_t bits; char label[32]; } s_button[BUTTONS];     /* those drawn last */
static int      s_buttons;
static struct { uint32_t button; float x0, y0, x1, y1; } s_box[2][BOXES];      /* this tick's and the last's */
static int      s_boxes[2];

static uint32_t s_nitro = OS_PAD_R, s_view = OS_PAD_L, s_up = OS_PAD_TRIANGLE, s_down = OS_PAD_CIRCLE;

/* ---- the phone, or in a run without a window what stands for it ---- */
/* RR_TOUCH="1200:0.5,0.5 7900-9000:0.7,0.6>0.8,0.6 ..." in a run without a window: fingers at those ticks, each place
   across the picture and down it, 0 to 1. One place with one tick is a tap, one with two is held; several are gone
   through evenly. "3000:=NAME" types, ^ in it is the keyboard's return and < the phone's back. "scale=3" and "safe=177,0,177,63" say
   what the phone would (pixels in a point; left, top, right, bottom); otherwise they are guessed from the window's
   shape. */
static const char *s_script;
static float s_script_scale, s_script_safe[4];
static int   s_script_keyboard;

static void script_open(void)
{
    static int asked;
    const RrView *v = rr_view();
    const char *p;
    float w = (float)v->win_w, h = (float)v->win_h;

    if (asked)
        return;
    asked = 1;
    if (HOST_MOBILE || !os_args.headless || !(s_script = getenv("RR_TOUCH")))
        return;
    if (w > h * 1.9f) {                 /* a phone with its camera at one side */
        s_script_scale = h / 393.0f;
        s_script_safe[0] = s_script_safe[2] = 59.0f * s_script_scale;
        s_script_safe[3] = 21.0f * s_script_scale;
    } else if (h > w * 1.6f) {          /* the same upright */
        s_script_scale = w / 393.0f;
        s_script_safe[1] = 59.0f * s_script_scale;
        s_script_safe[3] = 34.0f * s_script_scale;
    } else if (w > h * 1.6f) {          /* a small one without */
        s_script_scale = h / 375.0f;
    } else {
        s_script_scale = h / 1032.0f;
        s_script_safe[3] = 20.0f * s_script_scale;
    }
    if ((p = strstr(s_script, "scale=")) != NULL && atof(p + 6) > 0)
        s_script_scale = (float)atof(p + 6);
    if ((p = strstr(s_script, "safe=")) != NULL)
        sscanf(p + 5, "%f,%f,%f,%f", &s_script_safe[0], &s_script_safe[1], &s_script_safe[2], &s_script_safe[3]);
}

int os_touch_screen(void)
{
    script_open();
    return HOST_MOBILE || s_script != NULL;
}

/* pixels in a point */
float os_touch_scale(void)
{
    float k;
    script_open();
    k = s_script ? s_script_scale : host_window_scale();
    return k > 0.1f ? k : 1.0f;
}

void os_touch_safe_area(float edge[4])
{
    int i;
    script_open();
    for (i = 0; i < 4; i++)
        edge[i] = s_script_safe[i];
#if HOST_MOBILE
    host_safe_area(&edge[0], &edge[1], &edge[2], &edge[3]);
#endif
    if (s_script_keyboard) {
        float up = (float)rr_view()->win_h * 0.53f;
        edge[3] = edge[3] > up ? edge[3] : up;
    }
}

static int s_typing;

int os_touch_typing(void) { return s_typing; }

void os_touch_keyboard(int on)
{
    s_typing = on;
#if HOST_MOBILE
    host_text_input(on);
#else
    s_script_keyboard = on && s_script;
#endif
}

static void feedback(void)
{
#if HOST_MOBILE
    host_touch_feedback();
#endif
}

/* The screen in points: its size, and what of it is free of the camera's housing. */
typedef struct Screen {
    float w, h, x0, y0, x1, y1;
    float game;                         /* game pixels in a point */
} Screen;

static Screen screen(void)
{
    const RrView *v = rr_view();
    float k = os_touch_scale(), edge[4];
    Screen s;

    os_touch_safe_area(edge);
    s.w = (float)v->win_w / k;
    s.h = (float)v->win_h / k;
    s.x0 = edge[0] / k;
    s.y0 = edge[1] / k;
    s.x1 = s.w - edge[2] / k;
    s.y1 = s.h - edge[3] / k;
    s.game = v->w / s.w;
    return s;
}

static Point to_game(Point p)
{
    const RrView *v = rr_view();
    float k = v->w * os_touch_scale() / (float)v->win_w;
    return (Point){ v->x0 + p.x * k, v->y0 + p.y * k };
}

static int inside(const Rect *r, Point p, float more)
{
    return p.x >= r->x - more && p.x < r->x + r->w + more && p.y >= r->y - more && p.y < r->y + r->h + more;
}

/* ---- where the controls of a race are ---- */
typedef struct Pads {
    Rect boost, brake, up, down, pause, view;
    float zone;                         /* the pedals' part of the screen ends here */
    float split;                        /* between the boost and the brake */
    float right;                        /* where the pads end */
} Pads;

static Pads pads(const Screen *s)
{
    Pads p;
    float left = fmaxf(s->x0 + 4, 16), foot = fmaxf(s->h - s->y1 + 6, 14), wide, tall, top;

    /* What is drawn is small; what a finger finds is the whole zone (pad_at). A phone is held at its ends, the thumbs
       at the lower corners; a tablet, further up. */
    foot += fminf(fmaxf((s->h - 430) * 0.22f, 0), 150);
    p.zone = s->w * PEDAL_ZONE;
    wide = fminf(fmaxf((p.zone - left - 6) * 0.75f, 104), 168);
    tall = fminf(fmaxf(s->h * 0.145f, 48), wide / 2);
    tall = fminf(tall, (s->h * 0.428f - foot - 8) / 1.64f);     /* a phone's are below the nitrous gauges */
    top = s->h - foot - tall;
    p.brake = (Rect){ left, top, wide, tall };
    p.boost = (Rect){ left, top - 8 - tall * 0.64f, wide, tall * 0.64f };
    p.split = top - 4;
    p.up = (Rect){ left + wide + 10, p.boost.y, 36, p.boost.h };        /* one beside each */
    p.down = (Rect){ left + wide + 10, top + (tall - p.boost.h) / 2, 36, p.boost.h };
    p.right = s_manual ? p.up.x + p.up.w : left + wide;
    top = fmaxf(s->y0, 6) + 2;
    if (s_below_ticks) {
        const RrView *v = rr_view();
        top = fmaxf(top, (v->safe_y0 - v->y0 + s_below * v->race_k) * (float)v->win_w / (v->w * os_touch_scale()) + 2);
    }
    p.pause = (Rect){ s->w / 2 - 28, top, 56, 44 };
    p.view = (Rect){ s->w / 2 + 34, top, 56, 44 };
    if (rr_view()->tall) {              /* on either side of the mirror, above the race's display */
        const RrView *v = rr_view();
        float beside = (v->w - 182 * v->edge_k * v->race_k) / 2 / s->game;
        top = fmaxf(s->y0 + v->race_top / s->game / 2 - 22, 6);
        p.pause = (Rect){ fminf(fmaxf(beside / 2 - 28, 0), 24), top, 56, 44 };
        p.view = (Rect){ s->w - p.pause.x - 56, top, 56, 44 };
    }
    return p;
}

/* The pad under a finger on the pedals; was: the one it is on, which it leaves only for good. */
static int pad_at(const Pads *p, Point at, int was)
{
    float stay = 5;

    if (s_manual && at.x > p->up.x - 5 && at.x < p->up.x + p->up.w + 14 && at.y > p->up.y - 14
        && at.y < p->down.y + p->down.h + 30) {
        float half = p->split + (was == PAD_UP ? stay : was == PAD_DOWN ? -stay : 0);
        return at.y < half ? PAD_UP : PAD_DOWN;
    }
    return at.y < p->split + (was == PAD_BOOST ? stay : was ? -stay : 0) ? PAD_BOOST : PAD_BRAKE;
}

/* ---- presses ---- */
void os_touch_press(uint32_t buttons)
{
    if (buttons && s_queued < QUEUE)
        s_queue[s_queued++] = buttons;
}

/* a button under a finger goes down */
static void press_down(uint32_t buttons)
{
    s_latch |= buttons;
    feedback();
}

static uint32_t pad_buttons(const Finger *f)
{
    uint32_t gas, brake, b = 0;

    os_pad_drive_buttons(&gas, &brake);
    if (f->role == ROLE_WHEEL)
        return gas;
    if (f->pedal == PAD_BOOST)
        b |= gas;
    if (f->pedal == PAD_BRAKE)
        b |= brake;
    return b | (f->pad == PAD_BOOST ? s_nitro : f->pad == PAD_UP ? s_up : f->pad == PAD_DOWN ? s_down : 0);
}

static int has(int role)
{
    int i;
    for (i = 0; i < FINGERS; i++)
        if (s_finger[i].used && s_finger[i].role == role)
            return 1;
    return 0;
}

/* the fingers that a gesture is made of: one that holds a button or rests has nothing to do with the others */
static int gesture_down(void)
{
    int i, n = 0;
    for (i = 0; i < FINGERS; i++)
        n += s_finger[i].used && s_finger[i].role != ROLE_BUTTON && s_finger[i].role != ROLE_HOLD;
    return n;
}

/* ---- fingers ---- */
static void set_pad(Finger *f, int pad)
{
    if (pad == f->pad)
        return;
    f->pad = pad;
    if (pad == PAD_BRAKE || pad == PAD_BOOST)
        f->pedal = pad;
    press_down(pad_buttons(f));
}

/* What a finger that is at this place does from here on. */
static void give_role(Finger *f)
{
    Screen s = screen();
    int i;

    f->role = ROLE_NONE;
    f->pad = f->pedal = PAD_NONE;
    f->from = f->at;
    if (s_driving) {
        Pads p = pads(&s);
        if (inside(&p.pause, f->at, 4)) {
            f->role = ROLE_PAUSE;
            press_down(OS_PAD_START);
        } else if (inside(&p.view, f->at, 4)) {
            f->role = ROLE_VIEW;
            press_down(s_view);
        } else if (f->at.x < p.zone || (s_manual && inside(&p.up, f->at, 14)) || (s_manual && inside(&p.down, f->at, 14))) {
            f->role = ROLE_PEDAL;
            set_pad(f, pad_at(&p, f->at, PAD_NONE));
        } else if (!has(ROLE_WHEEL)) {
            f->role = ROLE_WHEEL;
            s_wheel_r = fminf(fmaxf(s.w - WHEEL_EDGE - f->at.x, WHEEL_LEAST), WHEEL_RADIUS);
            s_wheel_x = fminf(f->at.x, s.w - WHEEL_EDGE - s_wheel_r);
            s_wheel_y = f->at.y;
            s_steer = 0;
        }
        return;
    }
    for (i = 0; i < s_buttons && !s_said; i++)
        if (inside(&s_button[i].r, f->at, 6)) {
            f->role = ROLE_BUTTON;
            f->button = s_button[i].bits;
            press_down(f->button);
            return;
        }
    if (!has(ROLE_MENU))
        f->role = ROLE_MENU;
}

static void steer_to(float x)
{
    float d = x - s_wheel_x;

    if (d > s_wheel_r)
        s_wheel_x = x - s_wheel_r;
    else if (d < -s_wheel_r)
        s_wheel_x = x + s_wheel_r;
    s_steer = (x - s_wheel_x) / s_wheel_r;
    s_steer = s_steer > 1 ? 1 : s_steer < -1 ? -1 : s_steer;
}

/* The content goes with the finger, so the choice goes the other way. */
static void swipe(float dx, float dy)
{
    if (s_direct) {
        dx = -dx;
        dy = -dy;
    }
    if (fabsf(dx) >= fabsf(dy))
        os_touch_press((dx < 0) == !s_across ? OS_PAD_RIGHT : OS_PAD_LEFT);
    else
        os_touch_press((dy < 0) == !s_value ? OS_PAD_DOWN : OS_PAD_UP);
}

static void move(Finger *f, Point to)
{
    f->at = to;
    if (hypotf(to.x - f->from.x, to.y - f->from.y) > TAP_POINTS)
        s_gesture_moved = 1;
    if (f->role == ROLE_WHEEL) {
        steer_to(to.x);
    } else if (f->role == ROLE_PEDAL) {
        Screen s = screen();
        Pads p = pads(&s);
        set_pad(f, pad_at(&p, to, f->pad));
    } else if (f->role == ROLE_MENU && s_direct && s_gesture_fingers == 1
               && hypotf(to.x - f->from.x, to.y - f->from.y) >= SWIPE_POINTS) {
        swipe(to.x - f->from.x, to.y - f->from.y);
        f->from = to;
    }
}

static void lift(Finger *f, int cancelled)
{
    uint32_t now = os_input_clock();

    f->used = 0;
    if (f->role == ROLE_WHEEL)
        s_steer = 0;
    if (cancelled) {
        s_gesture_moved = 1;
    } else if (f->role == ROLE_MENU && s_gesture_fingers == 1) {
        float dx = f->at.x - f->from.x, dy = f->at.y - f->from.y;
        if (hypotf(dx, dy) >= SWIPE_POINTS && !s_direct)
            swipe(dx, dy);
        else if (!s_gesture_moved && now - f->since <= TAP_TICKS && s_taps < TAPS)
            s_tap[s_taps++] = f->from;
    }
    if (f->role == ROLE_BUTTON || f->role == ROLE_HOLD || gesture_down() || s_gesture_moved || now - s_gesture_at > TAP_TICKS + 9)
        return;
    if (s_gesture_fingers == 3)
        s_controls = 1;
    else if (s_gesture_fingers == 2 && (!s_driving || s_gesture_wheel == 2))    /* (a thumb on each side drives) */
        os_touch_press(OS_PAD_START);
}

/* A finger that has rested on a menu when another comes holds SELECT for what that one does. */
static void rest_fingers(void)
{
    int i;
    for (i = 0; i < FINGERS && !s_driving && !s_direct; i++) {
        Finger *f = &s_finger[i];
        if (f->used && f->role == ROLE_MENU && os_input_clock() - f->since > TAP_TICKS
            && hypotf(f->at.x - f->from.x, f->at.y - f->from.y) <= TAP_POINTS)
            f->role = ROLE_HOLD;
    }
}

void os_touch_event(const host_event *e)
{
    const RrView *v = rr_view();
    float k = os_touch_scale();
    Point at = { e->x * (float)v->win_w / k, e->y * (float)v->win_h / k };
    Finger *f = NULL;
    int i;

    for (i = 0; i < FINGERS && !f; i++)
        if (s_finger[i].used && s_finger[i].id == e->id)
            f = &s_finger[i];
    if (e->phase == HOST_TOUCH_DOWN) {
        s_active = 1;
        for (i = 0; i < FINGERS && !f; i++)
            if (!s_finger[i].used)
                f = &s_finger[i];
        if (!f)
            return;
        rest_fingers();
        *f = (Finger){ .id = e->id, .at = at, .since = os_input_clock() };
        give_role(f);
        if (f->role != ROLE_BUTTON) {
            if (!gesture_down()) {
                s_gesture_at = os_input_clock();
                s_gesture_fingers = s_gesture_moved = s_gesture_wheel = 0;
            }
            s_gesture_fingers++;
        }
        f->used = 1;
        s_gesture_wheel += f->role == ROLE_WHEEL || f->role == ROLE_NONE;
        return;
    }
    if (!f)
        return;
    if (e->phase != HOST_TOUCH_CANCEL)
        move(f, at);
    if (e->phase != HOST_TOUCH_MOVE)
        lift(f, e->phase == HOST_TOUCH_CANCEL);
}

void os_touch_reset(void)
{
    memset(s_finger, 0, sizeof s_finger);
    s_steer = 0;
    s_latch = 0;
    s_queued = s_taps = s_tap_live = s_controls = 0;
}

/* a controller or a key was used */
void os_touch_leave(void)
{
    if (s_active) {
        s_active = 0;
        os_touch_reset();
    }
}

/* The button named by the text there: the smallest around it, or the nearest, since a thumb is wider than a line. */
static uint32_t box_at(Point p)
{
    float best = 1e30f;
    uint32_t button = 0;
    int i;

    for (i = 0; i < s_boxes[1]; i++) {
        float dx = fmaxf(fmaxf(s_box[1][i].x0 - p.x, p.x - s_box[1][i].x1), 0);
        float dy = fmaxf(fmaxf(s_box[1][i].y0 - p.y, p.y - s_box[1][i].y1), 0);
        float size = (s_box[1][i].x1 - s_box[1][i].x0) * (s_box[1][i].y1 - s_box[1][i].y0);
        if (dx * dx + dy * dy <= 10 * 10 && size < best) {
            best = size;
            button = s_box[1][i].button;
        }
    }
    return button;
}

static void script_step(void)
{
    uint32_t now = os_input_clock();
    const char *p = s_script;
    int id = 0;

    for (; p && *p; p += strcspn(p, " "), p += strspn(p, " "), id++) {
        char *end;
        uint32_t from = (uint32_t)strtoul(p, &end, 10), to = from + 6;
        Point way[16];
        int n = 0;
        host_event e = { .type = HOST_EV_TOUCH, .id = 1000 + id };

        if (end == p)
            continue;
        if (*end == '-')
            to = (uint32_t)strtoul(end + 1, &end, 10);
        if (*end != ':' || now < from || now > to)
            continue;
        if (end[1] == '=') {
            size_t at = now - from, len = strcspn(end + 2, " ");
            if (at < len && end[2 + at] == '<') {
                os_input_key(0x1B, 1);
                os_input_key(0x1B, 0);
                os_input_char(27);
            } else if (at < len) {
                os_input_char(end[2 + at] == '^' ? 13 : end[2 + at]);
            }
            continue;
        }
        while (n < 16 && (*end == ':' || *end == '>') && sscanf(end + 1, "%f,%f", &way[n].x, &way[n].y) == 2) {
            end += 1 + strcspn(end + 1, "> ");
            n++;
        }
        if (n) {
            float t = to > from ? (float)(now - from) / (float)(to - from) * (float)(n - 1) : 0;
            int i = (int)t < n - 1 ? (int)t : n > 1 ? n - 2 : 0, j = n > 1 ? i + 1 : i;
            t -= (float)i;
            e.x = way[i].x + (way[j].x - way[i].x) * t;
            e.y = way[i].y + (way[j].y - way[i].y) * t;
            e.phase = now == from ? HOST_TOUCH_DOWN : now == to ? HOST_TOUCH_UP : HOST_TOUCH_MOVE;
            os_touch_event(&e);
        }
    }
}

void os_touch_frame(void)
{
    int i;

    if (os_touch_screen())
        script_step();

    if (s_said != s_driving) {          /* another screen: what is down begins again there, and is no tap */
        s_driving = s_said;
        s_steer = 0;
        for (i = 0; i < FINGERS; i++)
            s_finger[i].role = ROLE_NONE;
        for (i = 0; i < FINGERS && s_driving; i++)
            if (s_finger[i].used)
                give_role(&s_finger[i]);
        s_gesture_moved = 1;
        s_taps = 0;
    }
    s_said = 0;
    s_below_ticks -= s_below_ticks > 0;
    s_value = s_value_said;
    s_value_said = 0;
    s_across = s_across_said;
    s_across_said = 0;
    s_direct = s_direct_said;
    s_direct_said = 0;
    s_escape = s_escape_said;
    s_escape_said = 0;

    if (s_tap_live) {                   /* nobody had a use for it */
        s_tap_live = 0;
        os_touch_press((s_named_last & ~OS_PAD_CIRCLE) == OS_PAD_START ? OS_PAD_START : OS_PAD_CROSS);
    }
    if (s_taps) {
        uint32_t button = os_dialog_open() || os_menu_open() ? 0 : box_at(to_game(s_tap[0]));
        if (button) {
            os_touch_press(button);
            feedback();
        } else {
            s_tap_live = 1;
            s_tap_now = s_tap[0];
        }
        memmove(s_tap, s_tap + 1, sizeof s_tap[0] * (size_t)--s_taps);
    }

    s_out = 0;
    if (s_gap) {
        s_gap = 0;
    } else if (s_queued) {
        s_out = s_queue[0];
        memmove(s_queue, s_queue + 1, sizeof s_queue[0] * (size_t)--s_queued);
        s_gap = 1;
    }
}

uint32_t os_touch_buttons(float *steer)
{
    uint32_t b = s_latch | s_out, gas, brake;
    int i;

    s_latch = 0;
    *steer = has(ROLE_WHEEL) ? s_steer : 0;
    for (i = 0; i < FINGERS; i++) {
        const Finger *f = &s_finger[i];
        if (!f->used)
            continue;
        b |= f->role == ROLE_PEDAL || f->role == ROLE_WHEEL ? pad_buttons(f) : f->role == ROLE_PAUSE ? OS_PAD_START : f->role == ROLE_VIEW ? s_view
           : f->role == ROLE_BUTTON ? f->button : f->role == ROLE_HOLD ? OS_PAD_SELECT : 0;
    }
    os_pad_drive_buttons(&gas, &brake);
    if (s_driving && (b & brake))       /* the brake is stronger */
        b &= ~(gas & ~brake);
    return b;
}

/* ---- what the game asks and says ---- */
int  os_touch_active(void) { return s_active; }
void os_touch_begin(void) { s_active = 1; }
void os_touch_take(void) { s_tap_live = 0; }
void os_touch_back(uint32_t button) { s_back_said = button; }
void os_touch_escape_is(uint32_t button) { s_escape_said = button; }

void os_touch_escape(void)
{
    os_touch_press(s_driving ? OS_PAD_START : s_escape ? s_escape : s_direct ? OS_PAD_SELECT    /* out of Rally-X */
                   : s_back ? s_back : OS_PAD_CIRCLE);
}

void os_touch_driving(int manual)
{
    s_said = 1;
    s_manual = manual;
}

void os_touch_below(float y)
{
    s_below = y;
    s_below_ticks = 4;
}

int os_touch_tap(float *x, float *y)
{
    Point p = to_game(s_tap_now);
    *x = p.x;
    *y = p.y;
    return s_tap_live && !os_dialog_open() && !os_menu_open();
}

int os_ui_tap(float *x, float *y)
{
    Point p = to_game(s_tap_now);
    int live = s_tap_live;
    *x = p.x;
    *y = p.y;
    s_tap_live = 0;
    return live;
}

int os_touch_controls(void)
{
    int r = s_controls;
    s_controls = 0;
    return r;
}

void os_touch_named(uint32_t button) { s_named |= button; }
void os_touch_value_row(void) { s_value_said = 1; }
void os_touch_value_across(void) { s_across_said = 1; }
void os_touch_swipe_steers(void) { s_direct_said = 1; }

void os_touch_box(uint32_t button, float x0, float y0, float x1, float y1)
{
    int n = s_boxes[0];
    if (n == BOXES)
        return;
    s_box[0][n].button = button;
    s_box[0][n].x0 = x0;
    s_box[0][n].y0 = y0;
    s_box[0][n].x1 = x1;
    s_box[0][n].y1 = y1;
    s_boxes[0]++;
}

void os_touch_nitrous(const float level[3])
{
    int i;
    for (i = 0; i < 3; i++)
        s_nitrous[i] = fminf(fmaxf(level[i] / 100, 0), 1);
}

void os_touch_set_drive_buttons(uint32_t nitro, uint32_t view, uint32_t gear_up, uint32_t gear_down)
{
    s_nitro = nitro;
    s_view = view;
    s_up = gear_up;
    s_down = gear_down;
}

void os_touch_drive_buttons(uint32_t b[4])
{
    b[0] = s_nitro;
    b[1] = s_view;
    b[2] = s_up;
    b[3] = s_down;
}

int os_touch_in_race(void) { return s_driving; }

/* What the game shows in the lower left corner of a race stands beside the pedals, small enough to leave the car
   in the middle free; in an upright window, above them. */
void os_touch_foot(float *x, float *k, float *y)
{
    *x = *y = 0;
    *k = 1;
    if (s_active && s_driving) {
        Screen s = screen();
        Pads p = pads(&s);
        const RrView *v = rr_view();
        *x = (p.right + 6) * s.game;
        *k = fminf(fmaxf((v->w / 2 - 70 - *x) / 115, 0.6f), 1);
        *y = (s.h - p.boost.y + 8) * s.game;
    }
}

/* ---- drawing: shapes with soft edges, one pixel wide, in points ---- */
enum { PATH = 72 };
typedef struct Ink { float r, g, b, a; } Ink;

static GfxVtx s_v[6000];
static int    s_n;
static GfxList *s_list;
static float  s_soft, s_k, s_x, s_y;    /* a pixel in points; game pixels in a point, and the screen's corner in them */

static Ink ink(unsigned rgb, float a)
{
    return (Ink){ (float)(rgb >> 16 & 255), (float)(rgb >> 8 & 255), (float)(rgb & 255), a };
}

static void put(Point p, Ink c, float a)
{
    GfxVtx *v = &s_v[s_n++];
    a *= c.a * 255;
    memset(v, 0, sizeof *v);
    v->x = s_x + p.x * s_k;
    v->y = s_y + p.y * s_k;
    v->color = GFX_RGBA((uint32_t)c.r, (uint32_t)c.g, (uint32_t)c.b, (uint32_t)(a < 0 ? 0 : a > 255 ? 255 : a + 0.5f));
}

static void flush(GfxList *l)
{
    if (s_n) {
        GfxVtx *v = gfx_vtx(s_n);
        memcpy(v, s_v, sizeof *v * (size_t)s_n);
        gfx_disable(l, GFX_TEXTURE);
        gfx_draw_2d(l, GFX_TRIANGLES, GFX_V_COLOR, v, s_n);
    }
    s_n = 0;
}

/* for n more, which come after those there */
static void room_for(int n)
{
    if (s_n + n > RR_COUNT(s_v))
        flush(s_list);
}

static void quad(Point a, Point b, Point c, Point d, Ink col, float in, float out)      /* a, b at in; c, d at out */
{
    room_for(6);
    put(a, col, in);
    put(b, col, in);
    put(c, col, out);
    put(b, col, in);
    put(d, col, out);
    put(c, col, out);
}

/* the path moved outwards by d (it runs clockwise as seen) */
static void offset(const Point *p, int n, int closed, float d, Point *out)
{
    int i;
    for (i = 0; i < n; i++) {
        Point a = p[closed ? (i + n - 1) % n : i ? i - 1 : 0], b = p[i], c = p[closed ? (i + 1) % n : i < n - 1 ? i + 1 : i];
        float ax = b.x - a.x, ay = b.y - a.y, cx = c.x - b.x, cy = c.y - b.y, l, x, y, m;
        l = hypotf(ax, ay);
        if (l > 0) ax /= l, ay /= l;
        l = hypotf(cx, cy);
        if (l > 0) cx /= l, cy /= l;
        x = ay + cy;
        y = -ax - cx;
        l = hypotf(x, y);
        if (l > 0) x /= l, y /= l;
        m = ax || ay ? x * ay - y * ax : x * cy - y * cx;       /* the corner's mitre */
        m = m > 0.35f ? 1 / m : 1 / 0.35f;
        out[i] = (Point){ b.x + x * d * m, b.y + y * d * m };
    }
}

static void fringe(const Point *in, const Point *out, int n, int closed, Ink c, float from, float to)
{
    int i;
    for (i = 0; i < n - !closed; i++) {
        int j = (i + 1) % n;
        quad(in[i], in[j], out[i], out[j], c, from, to);
    }
}

static void fill(const Point *p, int n, Ink c)      /* convex */
{
    Point in[PATH], out[PATH];
    int i;
    offset(p, n, 1, -s_soft / 2, in);
    offset(p, n, 1, s_soft / 2, out);
    for (i = 1; i + 1 < n; i++) {
        room_for(3);
        put(in[0], c, 1);
        put(in[i], c, 1);
        put(in[i + 1], c, 1);
    }
    fringe(in, out, n, 1, c, 1, 0);
}

static void line(const Point *p, int n, int closed, float width, Ink c)
{
    Point a[PATH], b[PATH];
    float half = width / 2;
    offset(p, n, closed, -half + s_soft / 2, a);
    offset(p, n, closed, half - s_soft / 2, b);
    fringe(a, b, n, closed, c, 1, 1);
    offset(p, n, closed, -half - s_soft / 2, a);
    offset(p, n, closed, -half + s_soft / 2, b);
    fringe(a, b, n, closed, c, 0, 1);
    offset(p, n, closed, half - s_soft / 2, a);
    offset(p, n, closed, half + s_soft / 2, b);
    fringe(a, b, n, closed, c, 1, 0);
}

static int circle_path(Point *p, float x, float y, float r)
{
    int i, n = 64;
    for (i = 0; i < n; i++) {
        float t = (float)i * 6.2831853f / (float)n;
        p[i] = (Point){ x + r * cosf(t), y + r * sinf(t) };
    }
    return n;
}

static int box_path(Point *p, Rect r, float round)
{
    int i, k, n = 0;
    round = fminf(round, fminf(r.w, r.h) / 2);
    for (k = 0; k < 4; k++) {
        float cx = k == 0 || k == 3 ? r.x + r.w - round : r.x + round, cy = k < 2 ? r.y + r.h - round : r.y + round;
        for (i = 0; i <= 8; i++) {
            float t = ((float)k + (float)i / 8) * 1.5707963f;
            p[n++] = (Point){ cx + round * cosf(t), cy + round * sinf(t) };
        }
    }
    return n;
}

static int bar_path(Point *p, Point a, Point b, float width)        /* with round ends */
{
    float t = atan2f(b.y - a.y, b.x - a.x);
    int i, n = 0;
    for (i = 0; i <= 8; i++)
        p[n++] = (Point){ b.x + width / 2 * cosf(t - 1.5707963f + (float)i * 0.3926991f),
                          b.y + width / 2 * sinf(t - 1.5707963f + (float)i * 0.3926991f) };
    for (i = 0; i <= 8; i++)
        p[n++] = (Point){ a.x + width / 2 * cosf(t + 1.5707963f + (float)i * 0.3926991f),
                          a.y + width / 2 * sinf(t + 1.5707963f + (float)i * 0.3926991f) };
    return n;
}

static void bar(Point a, Point b, float width, Ink c)
{
    Point p[PATH];
    fill(p, bar_path(p, a, b, width), c);
}

static void draw_begin(GfxList *l)
{
    const RrView *v = rr_view();
    os_ui_begin(l);
    gfx_shade_smooth(l, 1);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    s_n = 0;
    s_list = l;
    s_soft = 1 / os_touch_scale();
    s_k = v->w * os_touch_scale() / (float)v->win_w;
    s_x = v->x0;
    s_y = v->y0;
}

/* a text around a point; size: a line's height */
static void word(GfxList *l, float x, float y, float size, Ink c, const char *text)
{
    flush(l);
    os_ui_center(l, s_x + x * s_k, s_y + (y - size * 0.46f) * s_k, size * s_k,
                 GFX_RGBA((uint32_t)c.r, (uint32_t)c.g, (uint32_t)c.b, (uint32_t)(c.a * 255)), text);
}

/* ---- the controls of a race ---- */
/* ---- as the race's display draws ---- */
/* The controls are made of what is on that display: the map's tube of light and its points; the wide letters in a glow;
   the nitrous bottle, a thin pale line on a dark edge, with what is in it; the rev counter's thin red line on the same
   edge, and its panels with lit segments. */
#define CYAN    0x2C9CE4                /* round the map's line */
#define PALE    0xD6F2F2                /* that line */
#define DEEP    0x0A38E8                /* round the small white figures */
#define CRIMSON 0xE81040
#define ROSE    0xFFE2EA
#define FRAME   0xDCDEDC                /* a bottle's line, */
#define EDGE    0x101820                /* what is round it, */
#define FULL    0xE6DE36                /* and what is in it, above */
#define EMPTY   0xA07A18                /* and below */
#define REV     0xE0341A                /* the rev counter's line and its red zone */

/* light around a closed shape, outwards */
static void glow_round(const Point *p, int n, float reach, Ink c)
{
    Point a[PATH], b[PATH];
    offset(p, n, 1, reach * 0.35f, a);
    fringe(p, a, n, 1, c, 0.6f, 0.26f);
    offset(p, n, 1, reach, b);
    fringe(a, b, n, 1, c, 0.26f, 0);
}

/* and on both sides of a line */
static void glow_along(const Point *p, int n, int closed, float half, float reach, Ink c)
{
    Point a[PATH], b[PATH];
    int side;
    for (side = -1; side <= 1; side += 2) {
        offset(p, n, closed, (float)side * half, a);
        offset(p, n, closed, (float)side * (half + reach * 0.35f), b);
        fringe(a, b, n, closed, c, 0.6f, 0.26f);
        offset(p, n, closed, (float)side * (half + reach), a);
        fringe(b, a, n, closed, c, 0.26f, 0);
    }
}

/* the map's line: a pale one in a light that fades to both sides */
static void tube(const Point *p, int n, int closed, float width, float reach, float a)
{
    glow_along(p, n, closed, width / 2 - s_soft / 2, reach, ink(CYAN, a));
    line(p, n, closed, width, ink(PALE, a));
}

/* a bottle's or the rev counter's: thin, on a dark edge */
static void frame(const Point *p, int n, int closed, unsigned rgb, float a)
{
    line(p, n, closed, 4.6f, ink(EDGE, a * 0.55f));
    line(p, n, closed, 1.7f, ink(rgb, a));
}

static Rect smaller(Rect r, int pressed)
{
    float d = pressed ? 0.03f : 0;
    return (Rect){ r.x + r.w * d, r.y + r.h * d, r.w * (1 - 2 * d), r.h * (1 - 2 * d) };
}

/* a box that leans as the letters do */
static int lean_path(Point *p, Rect r, float round, float lean)
{
    int i, n = box_path(p, (Rect){ r.x + lean / 2, r.y, r.w - lean, r.h }, round);
    for (i = 0; i < n; i++)
        p[i].x -= (p[i].y - r.y - r.h / 2) / r.h * lean;
    return n;
}

/* a word as high as that, or as wide */
static void neon(GfxList *l, float x, float y, float high, float wide, unsigned core, unsigned light, float a,
                 const char *text)
{
    float w = os_ui_neon_width(text, 100), size = high * (12.0f / 7.0f);
    if (w > 0)
        size = fminf(size, wide * 100 / w);
    flush(l);
    os_ui_neon(l, s_x + x * s_k, s_y + (y - size * 0.46f) * s_k, size * s_k,
               GFX_RGBA(core >> 16 & 255, core >> 8 & 255, core & 255, (uint32_t)(a * 255)),
               GFX_RGBA(light >> 16 & 255, light >> 8 & 255, light & 255, (uint32_t)(a * 255)), text);
}

/* The bottle's body: square behind, round shoulders and a blunt nose in front. to: how much of its length */
static int bottle_path(Point *p, Rect r, float to)
{
    float rx = r.h * 0.42f, ry = r.h * 0.36f, end = r.x + r.w * to;
    int i, n = 0;
    for (i = 0; i <= 12; i++) {
        float t = (float)i * 0.1308997f;
        p[n++] = (Point){ r.x + r.w - rx + rx * sinf(t), r.y + ry - ry * cosf(t) };
    }
    for (i = 12; i >= 0; i--) {
        float t = (float)i * 0.1308997f;
        p[n++] = (Point){ r.x + r.w - rx + rx * sinf(t), r.y + r.h - ry + ry * cosf(t) };
    }
    p[n++] = (Point){ r.x, r.y + r.h };
    p[n++] = (Point){ r.x, r.y };
    for (i = 0; i < n; i++)
        p[i].x = fminf(p[i].x, end);
    return n;
}

/* one of the two lobes of its valve */
static void lobe(float x, float y, float rx, float ry, float lean, unsigned rgb, float a)
{
    Point p[PATH];
    int i, n = 24;
    for (i = 0; i < n; i++) {
        float t = (float)i * 6.2831853f / (float)n, u = rx * cosf(t), v = ry * sinf(t);
        p[i] = (Point){ x + u * cosf(lean) - v * sinf(lean), y + u * sinf(lean) + v * cosf(lean) };
    }
    frame(p, n, 1, rgb, a);
}

/* convex, one colour above and another below */
static void fill_down(const Point *p, int n, float y0, float y1, unsigned above, unsigned below, float a)
{
    const Ink u = ink(above, a), d = ink(below, a);
    int i, k;
    for (i = 1; i + 1 < n; i++) {
        const Point t[3] = { p[0], p[i], p[i + 1] };
        room_for(3);
        for (k = 0; k < 3; k++) {
            float f = (t[k].y - y0) / (y1 - y0);
            put(t[k], (Ink){ u.r + (d.r - u.r) * f, u.g + (d.g - u.g) * f, u.b + (d.b - u.b) * f, a }, 1);
        }
    }
}

/* The boost is one of the display's bottles, and shows how far the fullest has come. With a full one it is lit and
   pulses as they do. */
static void draw_boost(GfxList *l, Rect r, int pressed)
{
    float level = fmaxf(s_nitrous[0], fmaxf(s_nitrous[1], s_nitrous[2])), a, pulse, x, y, valve;
    int full = level >= 1, n;
    unsigned rgb = pressed || full ? 0xFFFFFF : FRAME;
    Rect body, in;
    Point p[PATH];

    pulse = full ? 0.5f + 0.5f * sinf((float)(os_input_clock() % 60) * 0.10471976f) : 0;
    a = pressed || full ? 1 : 0.8f;
    r = smaller(r, pressed);
    valve = r.h * 0.42f;
    body = (Rect){ r.x + 2, r.y + 2, r.w - valve - 2, r.h - 4 };
    x = body.x + body.w;
    y = body.y + body.h / 2;

    n = bottle_path(p, body, 1);
    if (full || pressed)
        glow_round(p, n, 8 + 4 * pulse, ink(CYAN, 0.6f + 0.4f * pulse));
    fill(p, n, ink(EDGE, 0.36f));
    if (level > 0.02f) {
        in = (Rect){ body.x + 2, body.y + 2, body.w - 4, body.h - 4 };
        n = bottle_path(p, in, level);
        fill_down(p, n, in.y, in.y + in.h, FULL, EMPTY, pressed || full ? 0.95f : 0.75f);
    }
    lobe(x + valve * 0.5f, y - body.h * 0.15f, valve * 0.46f, body.h * 0.17f, -0.5f, rgb, a);
    lobe(x + valve * 0.38f, y + body.h * 0.15f, valve * 0.34f, body.h * 0.12f, 0.4f, rgb, a);
    frame(p, bottle_path(p, body, 1), 1, rgb, a);
    neon(l, body.x + body.w * 0.47f, y, body.h * 0.42f, body.w * 0.74f, 0xF4FCFF, 0x1464E8, fmaxf(a, 0.9f), "BOOST");
}

/* The brake is a plate of the rev counter's, and its red zone when it is down. */
static void draw_brake(GfxList *l, Rect r, int pressed)
{
    float a = pressed ? 1 : 0.9f, lean;
    Point p[PATH];
    int n;

    r = smaller(r, pressed);
    r = (Rect){ r.x + 2, r.y + 2, r.w - 4, r.h - 4 };
    lean = r.h * 0.26f;                 /* as the letters */
    n = lean_path(p, r, 4, lean);
    if (pressed)
        glow_round(p, n, 10, ink(CRIMSON, 0.9f));
    fill(p, n, pressed ? ink(REV, 0.72f) : ink(EDGE, 0.36f));
    frame(p, n, 1, pressed ? 0xFF7A5C : REV, a);
    neon(l, r.x + r.w / 2, r.y + r.h / 2, r.h * 0.36f, (r.w - lean) * 0.8f, ROSE, CRIMSON, a, "BRAKE");
}

/* A gear is one of the counter's panels. */
static void gear(Rect r, int up, int pressed)
{
    float x, y, d = up ? -4.5f : 4.5f;
    Ink lit = ink(pressed ? 0xFF6050 : 0xF01810, 1);
    Point p[PATH];
    int n;

    r = smaller(r, pressed);
    x = r.x + r.w / 2;
    y = r.y + r.h / 2;
    n = box_path(p, r, 3.5f);
    if (pressed)
        glow_round(p, n, 8, ink(0xFF1A10, 0.8f));
    fill(p, n, ink(0x050202, 0.85f));
    fill(p, box_path(p, (Rect){ r.x + 2.5f, r.y + 2.5f, r.w - 5, r.h - 5 }, 2), ink(pressed ? 0x7A1C14 : 0x4C1814, 0.92f));
    bar((Point){ x - 8, y - d }, (Point){ x - 1.2f, y + d }, 3.6f, lit);
    bar((Point){ x + 1.2f, y + d }, (Point){ x + 8, y - d }, 3.6f, lit);
}

/* small signs, in the white and blue of the lap times */
static void sign(const Point *p, int n, int pressed)
{
    glow_round(p, n, pressed ? 7 : 4, ink(pressed ? CYAN : DEEP, pressed ? 1 : 0.8f));
    fill(p, n, ink(pressed ? 0xFFFFFF : 0xF0F2FF, pressed ? 1 : 0.92f));
}

static void draw_pause(Rect r, int pressed)
{
    float x = r.x + r.w / 2, y = r.y + r.h / 2;
    Point p[PATH];
    int i;
    for (i = -1; i <= 1; i += 2)
        sign(p, lean_path(p, (Rect){ x + (float)i * 5 - 5, y - 9, 10, 18 }, 0.8f, 4.7f), pressed);
}

static void draw_view(Rect r, int pressed)      /* a camera */
{
    float x = r.x + r.w / 2 - 3, y = r.y + r.h / 2;
    Point p[PATH];

    /* (clockwise from the lower right, as box_path) */
    p[0] = (Point){ x + 15, y + 6 };
    p[1] = (Point){ x + 9, y + 2.3f };
    p[2] = (Point){ x + 9, y - 2.3f };
    p[3] = (Point){ x + 15, y - 6 };
    sign(p, 4, pressed);
    sign(p, box_path(p, (Rect){ x - 10.5f, y - 7, 17.5f, 14 }, 1.5f), pressed);
    fill(p, circle_path(p, x - 1.8f, y, 3.4f), ink(DEEP, 0.9f));
}

static Point turned(float x, float y, float cs, float sn)       /* from the wheel's middle, 0 to 100 as drawn upright */
{
    float k = s_wheel_r / WHEEL_RIM;
    x = (x - 50) * k;
    y = (y - 50) * k;
    return (Point){ s_wheel_x + x * cs - y * sn, s_wheel_y + x * sn + y * cs };
}

/* one of the map's: white, in a ring of its colour */
static void map_point(Point at, float r, unsigned rgb)
{
    Point p[PATH];
    int n = circle_path(p, at.x, at.y, r);
    glow_round(p, n, r * 0.9f, ink(rgb, 0.9f));
    fill(p, n, ink(rgb, 1));
    fill(p, circle_path(p, at.x, at.y, r * 0.56f), ink(0xFFFFFF, 1));
}

/* The wheel is drawn as the map is: the course's tube of light, its blue point in the middle and the red one of a car
   at the top. Thin, since the road is behind it. */
static void draw_wheel(void)
{
    static const float spoke[3][4] = { { 42, 50, 8, 46 }, { 58, 50, 92, 46 }, { 50, 58, 50, 92 } };
    float k = s_wheel_r / WHEEL_RIM, cs = cosf(s_steer * WHEEL_TURN), sn = sinf(s_steer * WHEEL_TURN);
    Point rim[PATH], arm[2];
    int i, n;

    for (i = 0; i < 3; i++) {
        arm[0] = turned(spoke[i][0], spoke[i][1], cs, sn);
        arm[1] = turned(spoke[i][2], spoke[i][3], cs, sn);
        tube(arm, 2, 0, 1.9f * k, 4 * k, 0.9f);
    }
    n = circle_path(rim, s_wheel_x, s_wheel_y, WHEEL_RIM * k);
    tube(rim, n, 1, 2.8f * k, 5.5f * k, 1);
    map_point((Point){ s_wheel_x, s_wheel_y }, 5.5f * k, 0x1C7CF4);
    map_point(turned(50, 50 - WHEEL_RIM, cs, sn), 5 * k, CRIMSON);
}

static int pad_down(int pad)
{
    int i;
    for (i = 0; i < FINGERS; i++) {
        const Finger *f = &s_finger[i];
        if (f->used && f->role == ROLE_PEDAL && (f->pad == pad || f->pedal == pad))
            return 1;
    }
    return 0;
}

static void draw_driving(GfxList *l)
{
    Screen s = screen();
    Pads p = pads(&s);

    draw_boost(l, p.boost, pad_down(PAD_BOOST));
    draw_brake(l, p.brake, pad_down(PAD_BRAKE));
    if (s_manual) {
        gear(p.up, 1, pad_down(PAD_UP));
        gear(p.down, 0, pad_down(PAD_DOWN));
    }
    draw_pause(p.pause, has(ROLE_PAUSE));
    draw_view(p.view, has(ROLE_VIEW));
    if (has(ROLE_WHEEL))
        draw_wheel();
    flush(l);
}

/* ---- buttons elsewhere ---- */
static void add_button(Rect r, uint32_t bits, const char *label)
{
    if (s_buttons == BUTTONS)
        return;
    s_button[s_buttons].r = r;
    s_button[s_buttons].bits = bits;
    snprintf(s_button[s_buttons++].label, sizeof s_button[0].label, "%s", label);
}

static int button_down(uint32_t bits)
{
    int i;
    for (i = 0; i < FINGERS; i++)
        if (s_finger[i].used && s_finger[i].role == ROLE_BUTTON && s_finger[i].button == bits)
            return 1;
    return 0;
}

/* In the menus' style: the way back is their red band, fading out as the one behind the chosen row does, from the
   screen's right edge with a white arrow; the others are plain dark plates that turn red. */
static void draw_button(GfxList *l, int i, int plain)
{
    Rect r = s_button[i].r;
    int pressed = button_down(s_button[i].bits), n;
    Point p[PATH];

    if (!s_button[i].label[0]) {
        const Ink band = ink(pressed ? 0xFFFFFF : 0xF52A2E, 1), in = ink(pressed ? 0xE01C22 : 0xFFFFFF, 1);
        Point c = { r.x + r.h / 2 + 2, r.y + r.h / 2 };
        float y0 = c.y - 15, y1 = c.y + 15, x0 = r.x - 24, x1 = r.x + 16, end = screen().w + 1;
        quad((Point){ x1, y0 }, (Point){ x1, y1 }, (Point){ x0, y0 }, (Point){ x0, y1 }, band, 0.95f, 0);
        quad((Point){ x1, y0 }, (Point){ x1, y1 }, (Point){ end, y0 }, (Point){ end, y1 }, band, 0.95f, 0.95f);
        p[0] = (Point){ c.x - 11, c.y };        /* the menus' own arrow, on a shaft */
        p[1] = (Point){ c.x, c.y - 7 };
        p[2] = (Point){ c.x, c.y + 7 };
        fill(p, 3, in);
        n = box_path(p, (Rect){ c.x - 1, c.y - 2, 12, 4 }, 0.5f);
        fill(p, n, in);
        return;
    }
    r = smaller(r, pressed);
    r = (Rect){ r.x + 1.5f, r.y + 1.5f, r.w - 3, r.h - 3 };
    n = box_path(p, r, 3);
    fill(p, n, pressed ? ink(0xF52A2E, 0.95f) : ink(0x14161C, plain ? 0.92f : 0.6f));
    line(p, n, 1, 1.5f, ink(0xFFFFFF, plain ? 0.55f : 0.8f));
    word(l, r.x + r.w / 2, r.y + r.h / 2, s_button[i].label[0] == '\xEE' ? 24 : 17, ink(0xFFFFFF, 1), s_button[i].label);
}

static float pill_width(const Screen *s, const char *label, float tall)
{
    return fmaxf(tall, os_ui_width(label, 17 * s->game) / s->game + 28);
}

/* The way back: a red band from the right edge, in the lower corner, the same on every screen. On a phone that is above the line
   of help at the menus' foot, which is as wide as the screen; a tablet has a strip free below it. */
static void add_back(uint32_t button)
{
    enum { SIZE = 48 };
    const RrView *v = rr_view();
    Screen s = screen();
    float right = fminf(s.x1 - 2, s.w - 10), below = (v->y1 - 272) / s.game - (s.h - s.y1);
    float y = below >= SIZE + 4 ? s.y1 - (below + SIZE) / 2 : fminf((245 - v->y0) / s.game, s.y1 - 2) - SIZE;

    if (v->tall)                        /* above the menus' line of help, which is 39 high there (SwgTall.c) */
        y = (v->safe_y1 - 47 - v->y0) / s.game - SIZE;

    add_button((Rect){ right - SIZE, y, s.w - (right - SIZE), SIZE }, button, "");
}

/* What the texts of this tick named, and those of the last third of a second: they may blink. */
static void take_names(void)
{
    uint32_t now = os_input_clock();
    int i;

    s_named_last = 0;
    for (i = 0; i < 16; i++) {
        if (s_named & 1u << i)
            s_named_at[i] = now + 20;
        if (s_named_at[i] > now)
            s_named_last |= 1u << i;
    }
    s_named = 0;
    s_back = s_said || s_driving ? 0 : s_back_said;
    s_back_said = 0;
    memcpy(s_box[1], s_box[0], sizeof s_box[0]);
    s_boxes[1] = s_boxes[0];
    s_boxes[0] = 0;
}

void os_touch_draw(GfxList *l)
{
    take_names();
    s_buttons = 0;
    if (!s_active || os_dialog_open())
        return;
    if (s_said) {
        draw_begin(l);
        draw_driving(l);
    } else if (s_back) {
        draw_begin(l);
        add_back(s_back);
        draw_button(l, 0, 0);
        flush(l);
    } else {
        return;
    }
    gfx_reset_state(l);
}

/* n points in game pixels */
float os_touch_points(float n) { return n * screen().game; }

/* The line at a dialog's foot as buttons to tap, named by its words. Circle is the way back, in the corner as everywhere;
   cross has none, since a tap on the thing itself does that. y: their middle, in game pixels. */
void os_touch_hints(GfxList *l, const char *text, float y)
{
    static const uint32_t bit[6] = { OS_PAD_CROSS, OS_PAD_CIRCLE, OS_PAD_SQUARE, OS_PAD_TRIANGLE, OS_PAD_START,
                                     OS_PAD_SELECT };
    const RrView *v = rr_view();
    Screen s = screen();
    const float tall = 36;
    float w = 0, x, at = (y - v->y0) / s.game;
    int i, back = 0;

    draw_begin(l);
    s_buttons = 0;
    at = fminf(at, s.y1 - tall / 2 - 1);
    while ((text = strchr(text, '\xEE')) != NULL) {
        const char *p = text;
        uint32_t c = os_utf8_next(&p);
        char label[32];
        size_t n;
        p += strspn(p, " ");
        n = strcspn(p, "\xEE");
        text = p + n;
        while (n && p[n - 1] == ' ')
            n--;
        snprintf(label, sizeof label, "%.*s", (int)n, p);
        if (c == 0xE001)
            back = 1;
        else if (c > 0xE001 && c < 0xE006)
            add_button((Rect){ 0, at - tall / 2, pill_width(&s, label, tall) + 12, tall }, bit[c - 0xE000], label);
    }
    for (i = 0; i < s_buttons; i++)
        w += s_button[i].r.w + (i ? 14 : 0);
    x = (s.w - w) / 2;
    for (i = 0; i < s_buttons; i++) {
        s_button[i].r.x = x;
        x += s_button[i].r.w + 14;
        draw_button(l, i, 1);
    }
    if (back) {
        add_back(OS_PAD_CIRCLE);
        draw_button(l, s_buttons - 1, 0);
    }
    flush(l);
}
