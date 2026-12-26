/* os.c: time, the pace of ticks and pictures, the window's events, pause and quit, the machine's
 * settings.
 *
 * The game ticks sixty times a second of the monotonic clock. The picture is drawn once per refresh
 * of the display, at its own moment between the last two ticks. os_frame_wait does both: it stands
 * between two ticks, shows the pictures that fall there and returns when the next picture needs the
 * next tick.
 *
 * It keeps two times. s_show is when the next picture will be on the screen; it goes on by one
 * refresh with each picture, and is held to the display by when presenting returns, since that
 * waits for the vertical sync. s_due is when the newest tick is shown exactly as it is. A picture at
 * s_show stands at 1 - (s_due - s_show) / tick between the last two ticks, and once s_show has passed
 * s_due the next tick is wanted: none, one or several between two pictures, whatever the display.
 *
 * Presenting may not wait at all: the window is hidden or covered, there is none, or vsync is off.
 * Then the clock paces the pictures at the same rate, and the ticks stay the same.
 *
 * A display of 60 Hz, or 59.94, takes each tick once and as it is. There a tick lasts one refresh,
 * since any other length would sooner or later show one twice or not at all. Only a machine that keeps
 * step with another over the network (os_frame_follow) has to have the other's length. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "host/host.h"
#include "rr/rr_audio.h"
#include "os/os_int.h"
#include "render/rdr.h"

#define TICK_NS         (1e9 / 60.0)
#define QUIT_LIMIT_NS   3000000000ull
#define AHEAD           4.0             /* refreshes the pictures may run ahead when nothing blocks */
#define BEHIND_MAX      9.0             /* ticks made up for after a hold-up; more is let go */

static uint64_t s_start;                /* host ticks at the start */
static uint64_t s_away;                 /* ns that do not count: paused, the window being dragged */
static uint64_t s_virtual;              /* --fast: the time instead of the clock's */
static uint64_t s_tick_at;              /* when the present tick began */
static uint32_t s_ticks;
static uint32_t s_page_ticks;          /* of the pause menu */
static double   s_show, s_due;          /* see above, in ns of now_ns */
static double   s_refresh = TICK_NS;    /* between two pictures */
static double   s_hz;                   /* what the host says of the display */
static int      s_hz_age, s_submitted;
static int      s_focus = 1, s_paused, s_quit;
static uint64_t s_quit_at;
static int      s_follow;               /* the ticks keep step with another machine's */
static double   s_slew;                 /* what the next one lasts longer, in ticks */

/* ns of the game's time */
static uint64_t now_ns(void)
{
    if (os_args.fast)
        return s_virtual;
    return host_ticks_ns() - s_start - s_away;
}

void os_time_init(void)
{
    s_start = host_ticks_ns();
    s_show = s_refresh;
    s_due = 0;
}

uint64_t os_time_us(void) { return now_ns() / 1000u; }
uint32_t os_time_low(void) { return (uint32_t)os_time_us(); }

/* What sceRtcGetCurrentTick was. */
uint64_t os_rtc_tick(void)
{
    const uint64_t epoch = 62135596800000000ull;        /* the year 1 to 1970 */
    struct timespec ts;
    if (os_args.fast)
        return epoch + 1139875200000000ull + os_time_us();      /* the same day every time */
    timespec_get(&ts, TIME_UTC);
    return epoch + (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

void os_date(OsDate *d)
{
    time_t t = os_args.fast ? (time_t)1139875200 : time(NULL);
    struct tm *tm = os_args.fast ? gmtime(&t) : localtime(&t);
    memset(d, 0, sizeof *d);
    if (!tm)
        return;
    d->year = tm->tm_year + 1900;
    d->month = tm->tm_mon + 1;
    d->day = tm->tm_mday;
    d->hour = tm->tm_hour;
    d->minute = tm->tm_min;
    d->second = tm->tm_sec;
}

uint32_t os_random_seed(void)
{
    static uint64_t n;
    uint64_t x = 0x9E3779B97F4A7C15ull * ++n;
    if (!os_args.fast)
        x ^= host_ticks_ns() ^ (uint64_t)time(NULL) << 32 ^ (uint64_t)(uintptr_t)&x;
    x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ x >> 27) * 0x94D049BB133111EBull;
    return (uint32_t)(x ^ x >> 31);
}

/* ---- events, pause, quit ---- */
int os_focused(void) { return s_focus; }
int os_paused(void) { return s_paused; }
int os_quit_requested(void) { return s_quit; }

void os_request_quit(void)
{
    if (s_quit)
        return;
    s_quit = 1;
    s_quit_at = host_ticks_ns();
}

/* the game has had its time to end by itself */
static void check_quit(void)
{
    if (s_quit && host_ticks_ns() - s_quit_at > QUIT_LIMIT_NS) {
        os_shutdown();
        exit(0);
    }
}

void os_events(uint32_t wait_ms)
{
    host_event e;
    uint64_t t0 = host_ticks_ns(), took;
    while (host_poll_event(&e, wait_ms)) {
        wait_ms = 0;
        switch (e.type) {
        case HOST_EV_KEY:
            os_input_key(e.vk, e.down);
            break;
        case HOST_EV_CHAR:
            os_input_char(e.ch);
            break;
        case HOST_EV_FOCUS:
            s_focus = e.down;
            if (!s_focus) {
                os_input_focus_lost();
                os_touch_reset();
                if (HOST_MOBILE)
                    os_view_save();     /* the system may end the app without a word */
            }
            break;
        case HOST_EV_MOUSE:
            os_menu_mouse(e.x, e.y, e.down);
            break;
        case HOST_EV_TOUCH:
            os_touch_event(&e);
            break;
        case HOST_EV_CLOSE:
            os_request_quit();
            break;
        }
    }
    /* A window being moved or resized can hold the program inside the system. */
    took = host_ticks_ns() - t0;
    if (!s_paused && took > 100000000ull)
        s_away += took;
}

static int may_pause(void)
{
    return !s_focus && !s_quit && !os_args.nopause && !os_args.fast && !os_args.headless &&
           !os_args.frames && !os_args.shot_frame && !os_net_busy();
}

static void pause_here(void)
{
    uint64_t t0 = host_ticks_ns();
    s_paused = 1;
    aud_suspend(1);
    os_rumble_stop();
    while (may_pause()) {
        os_events(100);
        if (!HOST_MOBILE || host_window_visible())
            gfx_present(1.0f);          /* the window may have been resized or uncovered */
    }
    aud_suspend(0);
    s_paused = 0;
    s_away += host_ticks_ns() - t0;
}

/* ---- the way back to the title, which the pause menu offers and the game goes ---- */
static int s_title = 1, s_to_title;

void os_title_here(int yes) { s_title = yes; }
int  os_title_shown(void) { return s_title; }
void os_title_request(void) { s_to_title = 1; }
void os_title_done(void) { s_to_title = 0; }
int  os_title_requested(void) { return s_to_title && !os_dialog_busy(); }

/* ---- and out of a race, the same way ---- */
static int s_race, s_race_way;

void os_race_here(int yes)
{
    s_race = yes;
    if (!yes)
        s_race_way = OS_RACE_GO_ON;     /* it ended by itself */
}

int  os_race_shown(void) { return s_race; }
void os_race_request(int way) { s_race_way = way; }

int os_race_take(void)
{
    int way = s_race_way;
    s_race_way = OS_RACE_GO_ON;
    return way;
}

int os_menu_refused(void) { return os_menu_due() && os_net_busy(); }

/* ---- pictures ---- */
/* The display's refresh as the host knows it, followed when the window moves to another one. */
static void read_display(void)
{
    double hz;
    if (s_hz_age-- > 0)
        return;
    s_hz_age = 30;
    hz = host_window_visible() ? host_display_hz() : 60.0;
    if (hz < 10.0)
        hz = 60.0;
    if (fabs(hz - s_hz) > 0.01) {
        s_hz = hz;
        s_refresh = 1e9 / hz;
    }
}

/* Sleeps most of the time, then watches the clock. */
static void wait_until(double t)
{
    for (;;) {
        double left = t - (double)now_ns();
        if (left <= 0)
            return;
        if (left > 700000.0)
            host_sleep_ns((uint64_t)(left - 500000.0));
    }
}

/* The pictures a second for the counter, of the last half of one. */
static int s_fps;

int os_fps(void) { return s_fps; }

static void count_fps(double now)
{
    static double from;
    static int n;

    if (now - from > 2e9 || now < from) {       /* the first, or the game stood still */
        from = now;
        n = 0;
        return;
    }
    n++;
    if (now - from >= 5e8) {
        s_fps = (int)(n * 1e9 / (now - from) + 0.5);
        from = now;
        n = 0;
    }
}

/* RR_STATS=1: how the pictures came, told at the end. */
static struct { int pictures, late; double first, last, worst; } s_stats;

static void count_picture(double now)
{
    double gap = now - s_stats.last;

    if (s_stats.pictures++ == 0) {
        s_stats.first = now;
    } else {
        s_stats.late += gap > 1.5 * s_refresh;
        s_stats.worst = fmax(s_stats.worst, gap);
    }
    s_stats.last = now;
}

void os_stats_print(void)
{
    const char *e = getenv("RR_STATS");

    if (e && *e == '1' && s_stats.pictures > 1)
        fprintf(stderr, "%s: %d pictures, %u ticks, %.2f pictures a second on a %.2f Hz display, %d late, "
                "longest wait %.2f ms\n", rdr_name(), s_stats.pictures, s_ticks,
                (s_stats.pictures - 1) * 1e9 / (s_stats.last - s_stats.first), s_hz, s_stats.late,
                s_stats.worst / 1e6);
}

/* Shows one picture and moves s_show to the next. */
static void show(float alpha)
{
    static double from;                 /* the refresh measured over pictures that waited for it */
    static int count;
    double now, lead;
    gfx_present(alpha);
    count_picture((double)now_ns());
    count_fps((double)now_ns());
    s_show += s_refresh;
    now = (double)now_ns();
    lead = s_show - now;                /* one refresh, when presenting returned with the sync */
    if (lead > AHEAD * s_refresh) {     /* nothing held it: the clock does */
        wait_until(s_show - AHEAD * s_refresh);
        count = 0;
        return;
    }
    if (lead < 0.25 * s_refresh) {      /* refreshes were missed */
        s_show += ceil((0.25 * s_refresh - lead) / s_refresh) * s_refresh;
        count = 0;
        return;
    }
    s_show -= 0.02 * (lead - s_refresh);
    if (count++ == 0) {
        from = now;
    } else if (count > 120) {           /* what the display really does: 59.94, not 60 */
        double r = (now - from) / (count - 1);
        if (fabs(r * s_hz / 1e9 - 1.0) < 0.01)
            s_refresh = r;
        count = 0;
    }
}

void os_present(void)
{
    os_overlay_draw(gfx_frame());
    gfx_submit();
    s_submitted = 1;
}

void os_frame_follow(int on, double part)
{
    s_follow = on;
    s_slew = on ? fmin(fmax(part, -0.9), 0.9) : 0;
}

/* The pictures until the next tick. fresh: the game has drawn since the last time; otherwise the same
   two ticks are not run through again. */
static void pictures(int fresh)
{
    double tick = TICK_NS;
    int once;
    read_display();
    once = !s_follow && fabs(1e9 / s_refresh - 60.0) < 0.36;
    if (once)
        tick = s_refresh;
    tick += s_slew * tick;
    s_slew = 0;
    s_due += tick;
    if ((double)now_ns() > s_show + 0.25 * s_refresh)   /* the tick took longer than a picture lasts */
        s_show += ceil(((double)now_ns() - s_show) / s_refresh) * s_refresh;
    if (s_show - s_due > BEHIND_MAX * tick || s_due - s_show > BEHIND_MAX * tick)
        s_due = s_show;
    if (once) {
        /* each refresh the tick nearest to it, as it is; the ticks keep in step with the refreshes */
        while (s_show - s_due < 0.5 * tick && !s_quit) {
            if (s_due - s_show < 0.5 * tick)
                s_due = s_show;
            show(1.0f);
        }
        return;
    }
    while (s_show <= s_due + 0.01 * tick && !s_quit) {
        double a = 1.0 - (s_due - s_show) / tick;
        show(fresh ? (float)fmin(fmax(a, 0.0), 1.0) : 1.0f);
    }
}

/* The pause menu, in place of the game, which stands still as it does without the focus. */
static void menu_here(void)
{
    uint64_t t0 = now_ns(), took;
    aud_suspend(1);
    os_menu_begin();
    while (os_menu_open() && !s_quit) {
        os_menu_draw(gfx_frame());
        gfx_cut();
        gfx_submit();
        s_page_ticks++;
        if (os_args.fast)
            gfx_present(1.0f);
        else
            pictures(1);
        os_after_tick();
        os_events(0);
        check_quit();
        os_rumble_frame();
        os_input_frame();
        os_menu_step();
        os_view_update();
    }
    gfx_cut();                          /* the game's next picture has nothing to do with the menu */
    aud_suspend(0);
    if (!os_args.fast) {
        took = now_ns() - t0;           /* the game's clock goes back by it, and the pictures' with it */
        s_away += took;
        s_show -= (double)took;
        s_due -= (double)took;
    }
    s_tick_at = now_ns();
    os_frame_resync();
}

/* What sceDisplayWaitVblankStart was. */
void os_frame_wait(void)
{
    int fresh = s_submitted;
    s_submitted = 0;
    check_quit();
    os_rumble_frame();                  /* before the picture is waited for: a motor takes longer to start */
    if (s_quit) {
        s_due = s_show;                 /* the game's last frames go by at once */
    } else if (os_args.fast) {
        gfx_present(1.0f);
        count_fps((double)now_ns());
    } else if (fresh && os_shot_due()) {
        s_due += TICK_NS;
        show(1.0f);
    } else {
        pictures(fresh);
    }
    if (fresh)
        os_after_tick();

    if (os_args.fast)
        s_virtual += (uint64_t)TICK_NS;
    os_events(0);
    if (may_pause())
        pause_here();
    s_tick_at = now_ns();
    s_ticks++;
    aud_pump();
    os_net_poll();
    os_input_frame();
    if (os_menu_due() && !os_net_busy())
        menu_here();
    os_view_update();
}

uint32_t os_frame_count(void) { return s_ticks; }
uint32_t os_input_clock(void) { return s_ticks + s_page_ticks; }

/* What sceDisplayGetAccumulatedHcount was. A tick never sees itself late: ticks that fall behind are
   made up for by os_frame_wait, not by the game's own extra steps. */
int os_line_total(void)
{
    double e = (double)(now_ns() - s_tick_at) / TICK_NS * OS_LINES;
    return (int)(s_ticks * (uint32_t)OS_LINES + (uint32_t)fmin(e, OS_LINES - 6));
}

/* What sceDisplayGetCurrentHcount was. */
int os_line(void) { return (int)((uint32_t)os_line_total() % OS_LINES); }

void os_frame_resync(void)
{
    double now = (double)now_ns();
    if (now > s_show)
        s_show = now + s_refresh;
    s_due = s_show;
}

/* What sceKernelDelayThread was. */
void os_sleep_us(uint32_t us)
{
    check_quit();
    if (os_args.fast)
        s_virtual += (uint64_t)us * 1000u;
    if (!os_args.fast || os_net_busy())
        host_sleep_ns((uint64_t)us * 1000u);
    os_events(0);
    os_net_poll();
}

/* ---- the machine's settings ---- */
int os_language(void)
{
    static const struct { char code[4]; int lang; } map[] = {
        { "ja", OS_LANG_JAPANESE }, { "en", OS_LANG_ENGLISH }, { "fr", OS_LANG_FRENCH }, { "es", OS_LANG_SPANISH },
        { "de", OS_LANG_GERMAN }, { "it", OS_LANG_ITALIAN }, { "nl", OS_LANG_DUTCH }, { "pt", OS_LANG_PORTUGUESE },
        { "ru", OS_LANG_RUSSIAN }, { "ko", OS_LANG_KOREAN }
    };
    const char *l = getenv("RR_LANG");
    int i;
    if (!l || !l[0])
        l = host_locale();
    if (l[0] && l[1] && (l[2] == 0 || l[2] == '-' || l[2] == '_' || l[2] == '.')) {
        for (i = 0; i < RR_COUNT(map); i++)
            if ((l[0] | 32) == map[i].code[0] && (l[1] | 32) == map[i].code[1])
                return map[i].lang;
        if ((l[0] | 32) == 'z' && (l[1] | 32) == 'h')
            return strstr(l, "Hant") || strstr(l, "TW") || strstr(l, "HK") ? OS_LANG_CHINESE_T : OS_LANG_CHINESE_S;
    }
    return OS_LANG_ENGLISH;
}

const char *os_nickname(void)
{
    const char *e = getenv("RR_NICKNAME");
    if (!e || !e[0])
        e = host_user_name();
    return e[0] ? e : "Player";
}

/* ---- UTF-8 ---- */
uint32_t os_utf8_next(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    uint32_t c = p[0];
    int n = c < 0x80 ? 0 : c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0, i;
    if (!c)
        return 0;
    if (n)
        c &= 0x3Fu >> n;
    for (i = 1; i <= n; i++) {
        if ((p[i] & 0xC0) != 0x80)
            break;
        c = c << 6 | (p[i] & 0x3Fu);
    }
    *s += i;
    return c ? c : 0xFFFD;
}

int os_utf8_put(char *out, uint32_t c)
{
    if (c < 0x80) {
        out[0] = (char)c;
        return 1;
    }
    if (c < 0x800) {
        out[0] = (char)(0xC0 | c >> 6);
        out[1] = (char)(0x80 | (c & 0x3F));
        return 2;
    }
    if (c < 0x10000) {
        out[0] = (char)(0xE0 | c >> 12);
        out[1] = (char)(0x80 | (c >> 6 & 0x3F));
        out[2] = (char)(0x80 | (c & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (c >> 18 & 7));
    out[1] = (char)(0x80 | (c >> 12 & 0x3F));
    out[2] = (char)(0x80 | (c >> 6 & 0x3F));
    out[3] = (char)(0x80 | (c & 0x3F));
    return 4;
}
