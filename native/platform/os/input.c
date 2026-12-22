/* input.c: the game's pad from the keyboard and the first controller, as the player's keys.cfg
 * assigns them. The file is in the save folder; it is written with the usual keys when there is
 * none, read once at the start, and written again when the player changes something on the page of
 * the controls (controls.c). */
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#include "host/host.h"
#include "os/os_int.h"

/* what can be assigned: the pad's buttons, the stick, and gas and brake, which press the button
   the game's own layout has for them */
enum {
    A_UP, A_DOWN, A_LEFT, A_RIGHT, A_CROSS, A_CIRCLE, A_SQUARE, A_TRIANGLE, A_L, A_R, A_START, A_SELECT,
    A_GAS, A_BRAKE, A_STICK_UP, A_STICK_DOWN, A_STICK_LEFT, A_STICK_RIGHT,
    A_FOV_NARROW, A_FOV_WIDE, A_FOV_RESET,      /* the port's own: the field of view */
    A_COUNT
};
static const struct { const char *name; uint32_t bit; const char *keys, *pads; } k_act[A_COUNT] = {
    { "up", OS_PAD_UP, "Up", "Up" },
    { "down", OS_PAD_DOWN, "Down", "Down" },
    { "left", OS_PAD_LEFT, "Left", "Left" },
    { "right", OS_PAD_RIGHT, "Right", "Right" },
    { "cross", OS_PAD_CROSS, "X", "A" },
    { "circle", OS_PAD_CIRCLE, "Z", "B" },
    { "square", OS_PAD_SQUARE, "S", "X" },
    { "triangle", OS_PAD_TRIANGLE, "A", "Y" },
    { "l", OS_PAD_L, "Q", "LB" },
    { "r", OS_PAD_R, "W", "RB" },
    { "start", OS_PAD_START, "Enter", "Menu" },
    { "select", OS_PAD_SELECT, "Backspace", "View" },
    { "gas", 0, "", "RT" },
    { "brake", 0, "", "LT" },
    { "stick_up", 0, "", "" },
    { "stick_down", 0, "", "" },
    { "stick_left", 0, "", "" },
    { "stick_right", 0, "", "" },
    { "fov_narrow", 0, "LeftBracket", "" },
    { "fov_wide", 0, "RightBracket", "" },
    { "fov_reset", 0, "Backslash", "" },
};

static const struct { const char *name; uint8_t vk; } k_keys[] = {
    { "Enter", 0x0D }, { "Return", 0x0D }, { "Backspace", 0x08 }, { "Space", 0x20 }, { "Tab", 0x09 }, { "Escape", 0x1B },
    { "Shift", 0x10 }, { "Ctrl", 0x11 }, { "Alt", 0x12 }, { "Left", 0x25 }, { "Up", 0x26 }, { "Right", 0x27 },
    { "Down", 0x28 }, { "PageUp", 0x21 }, { "PageDown", 0x22 }, { "End", 0x23 }, { "Home", 0x24 }, { "Insert", 0x2D },
    { "Delete", 0x2E }, { "Num0", 0x60 }, { "Num1", 0x61 }, { "Num2", 0x62 }, { "Num3", 0x63 }, { "Num4", 0x64 },
    { "Num5", 0x65 }, { "Num6", 0x66 }, { "Num7", 0x67 }, { "Num8", 0x68 }, { "Num9", 0x69 }, { "F1", 0x70 },
    { "F2", 0x71 }, { "F3", 0x72 }, { "F4", 0x73 }, { "F5", 0x74 }, { "F6", 0x75 }, { "F7", 0x76 }, { "F8", 0x77 },
    { "F9", 0x78 }, { "F10", 0x79 }, { "F12", 0x7B }, { "Semicolon", 0xBA }, { "Equals", 0xBB }, { "Comma", 0xBC },
    { "Minus", 0xBD }, { "Period", 0xBE }, { "Slash", 0xBF }, { "Grave", 0xC0 }, { "LeftBracket", 0xDB },
    { "Backslash", 0xDC }, { "RightBracket", 0xDD }, { "Quote", 0xDE },
};
static const struct { const char *name; unsigned bit; } k_pads[] = {
    { "A", HOST_PAD_A }, { "B", HOST_PAD_B }, { "X", HOST_PAD_X }, { "Y", HOST_PAD_Y }, { "LB", HOST_PAD_LB },
    { "RB", HOST_PAD_RB }, { "LT", HOST_PAD_LT }, { "RT", HOST_PAD_RT }, { "View", HOST_PAD_VIEW },
    { "Menu", HOST_PAD_MENU }, { "L3", HOST_PAD_L3 }, { "R3", HOST_PAD_R3 }, { "Up", HOST_PAD_UP },
    { "Down", HOST_PAD_DOWN }, { "Left", HOST_PAD_LEFT }, { "Right", HOST_PAD_RIGHT },
};

enum { EACH = 4 };                      /* keys or buttons an action can have */
static int      s_bind[2][A_COUNT][EACH];       /* the keys (vk) and the controller's buttons (HOST_PAD_*), in order */
static uint32_t s_key_act[256];         /* by virtual key: a bit per action */
static unsigned s_pad_act[A_COUNT];     /* by action: the controller's buttons */
static float    s_dead = 0.08f;
static float    s_from = 0, s_to = 1;   /* os_pad_set_stick_range */
static uint32_t s_gas = OS_PAD_CROSS, s_brake = OS_PAD_SQUARE;

static uint8_t  s_held[256];
static uint8_t  s_tapped[256];          /* went down since the last frame, if only for a moment */
static OsPad    s_now;                  /* what the game reads */
static uint32_t s_all;                  /* keyboard and controller, whoever listens */
static uint32_t s_pad_only;             /* the controller, with the arrow keys */
static uint32_t s_swallow;              /* buttons of a closed dialog not let go yet */
static uint32_t s_acts;                 /* the actions held at the last tick */
static int      s_repeat;               /* frames until a held direction counts again */
static uint32_t s_edge_all, s_edge_pad;
static int      s_chars[32], s_ch, s_ct;
static int      s_raw_key;              /* went down this frame, whatever they are assigned to */
static unsigned s_raw_pad, s_pad_was;
static int      s_by_pad = -1;          /* used last: 1 the controller, 0 the keyboard, 2 the screen; -1: nothing yet */
static int      s_pad_kind;             /* HOST_PADS_* */
static char     s_pad_name[64];
static uint32_t s_prompts = 1;          /* os_pad_prompt_version */
static int      s_look, s_settle = 120, s_banner;       /* ticks */

/* ---- keys.cfg ---- */
static int same(const char *a, const char *b)
{
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b))
        a++, b++;
    return !*a && !*b;
}

static int key_by_name(const char *n)
{
    size_t i;
    if (n[0] && !n[1] && isalnum((unsigned char)n[0]))
        return toupper((unsigned char)n[0]);
    for (i = 0; i < sizeof k_keys / sizeof k_keys[0]; i++)
        if (same(n, k_keys[i].name))
            return k_keys[i].vk;
    return 0;
}

static unsigned pad_by_name(const char *n)
{
    size_t i;
    for (i = 0; i < sizeof k_pads / sizeof k_pads[0]; i++)
        if (same(n, k_pads[i].name))
            return k_pads[i].bit;
    return 0;
}

static char *trim(char *s)
{
    char *e;
    while (isspace((unsigned char)*s))
        s++;
    e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1]))
        *--e = 0;
    return s;
}

/* the tables that os_input_frame reads, from the lists */
static void bindings_changed(void)
{
    int a, i;
    memset(s_key_act, 0, sizeof s_key_act);
    memset(s_pad_act, 0, sizeof s_pad_act);
    for (a = 0; a < A_COUNT; a++)
        for (i = 0; i < EACH; i++) {
            if (s_bind[0][a][i])
                s_key_act[s_bind[0][a][i]] |= 1u << a;
            s_pad_act[a] |= (unsigned)s_bind[1][a][i];
        }
    s_prompts++;
}

/* one action's keys or buttons, "X, Space", in place of those it had */
static void assign(int act, int is_pad, const char *list)
{
    char b[256], *p = b, *q;
    int n = 0;
    snprintf(b, sizeof b, "%s", list);
    memset(s_bind[is_pad][act], 0, sizeof s_bind[is_pad][act]);
    while (p) {
        q = strchr(p, ',');
        if (q)
            *q++ = 0;
        p = trim(p);
        if (*p) {
            int code = is_pad ? (int)pad_by_name(p) : key_by_name(p);
            if (!code)
                fprintf(stderr, "keys.cfg: no %s is called \"%s\"\n", is_pad ? "controller button" : "key", p);
            else if (n < EACH)
                s_bind[is_pad][act][n++] = code;
        }
        p = q;
    }
}

/* an action's keys or buttons by their names in the file */
static const char *list_of(int act, int is_pad, char *b, size_t n)
{
    size_t o = 0, k;
    int i;
    b[0] = 0;
    for (i = 0; i < EACH && o < n; i++) {
        int code = s_bind[is_pad][act][i];
        char one[2] = { (char)code, 0 };
        const char *name = !is_pad && code < 0x60 && isalnum(code) ? one : NULL;
        if (!code)
            continue;
        for (k = 0; is_pad && !name && k < sizeof k_pads / sizeof k_pads[0]; k++)
            if (k_pads[k].bit == (unsigned)code)
                name = k_pads[k].name;
        for (k = 0; !is_pad && !name && k < sizeof k_keys / sizeof k_keys[0]; k++)
            if (k_keys[k].vk == code)
                name = k_keys[k].name;
        if (name)
            o += (size_t)snprintf(b + o, n - o, "%s%s", o ? ", " : "", name);
    }
    return b;
}

/* the assignments as they are now */
static void write_file(const char *path)
{
    FILE *f = host_fopen(path, "w");
    char b[256];
    int i;
    if (!f)
        return;
    fprintf(f, "# Ridge Racer: the keys and the controller's buttons.\n"
               "#\n"
               "# Each line assigns keys (key.NAME) or controller buttons (pad.NAME) to one of the game's\n"
               "# buttons; several are separated by commas, and none leaves it without one. Delete the file\n"
               "# to have the usual ones back. In the game, F1 or both sticks pressed in open a page for this.\n"
               "#\n"
               "# Keys: A to Z, 0 to 9, Up Down Left Right Enter Backspace Space Tab Escape Shift Ctrl Alt\n"
               "#   PageUp PageDown Home End Insert Delete Num0 to Num9 F1 to F10 F12 Comma Period Slash\n"
               "#   Semicolon Quote Minus Equals Grave LeftBracket RightBracket Backslash\n"
               "# Buttons, by their place on an Xbox controller: A B X Y LB RB LT RT View Menu L3 R3\n"
               "#   Up Down Left Right\n"
               "#\n"
               "# gas and brake press the button that the button layout chosen in the game has for them.\n"
               "# fov_narrow, fov_wide and fov_reset change the field of view.\n\nversion = 2\n\n");
    for (i = 0; i < A_COUNT; i++)
        fprintf(f, "key.%s = %s\n", k_act[i].name, list_of(i, 0, b, sizeof b));
    fprintf(f, "\n");
    for (i = 0; i < A_COUNT; i++)
        if (i < A_STICK_UP || i > A_STICK_RIGHT || s_bind[1][i][0])
            fprintf(f, "pad.%s = %s\n", k_act[i].name, list_of(i, 1, b, sizeof b));
    fprintf(f, "\n# How far the controller's stick moves before it counts, 0 to 0.9.\npad.deadzone = %g\n", (double)s_dead);
    fclose(f);
}

void os_bind_defaults(void)
{
    int i;
    for (i = 0; i < A_COUNT; i++) {
        assign(i, 0, k_act[i].keys);
        assign(i, 1, k_act[i].pads);
    }
    bindings_changed();
}

void os_bind_save(void)
{
    char path[1200];
    snprintf(path, sizeof path, "%s/keys.cfg", host_save_dir());
    write_file(path);
}

int os_bind_count(void) { return A_COUNT; }
const char *os_bind_name(int act) { return k_act[act].name; }

void os_bind_set(int act, int is_pad, int code)
{
    int a, i, n;
    for (a = 0; a < A_COUNT && code; a++) {     /* one action a key or button */
        for (i = n = 0; i < EACH; i++)
            if (s_bind[is_pad][a][i] && s_bind[is_pad][a][i] != code)
                s_bind[is_pad][a][n++] = s_bind[is_pad][a][i];
        while (n < EACH)
            s_bind[is_pad][a][n++] = 0;
    }
    memset(s_bind[is_pad][act], 0, sizeof s_bind[is_pad][act]);
    s_bind[is_pad][act][0] = code;
    bindings_changed();
}

void os_input_init(void)
{
    char path[1200], line[512];
    float dead = -1;
    FILE *f;
    int i, version = 1;
    os_bind_defaults();
    s_now.lx = s_now.ly = 128;
    snprintf(path, sizeof path, "%s/keys.cfg", host_save_dir());
    if (!(f = host_fopen(path, "r"))) {
        write_file(path);
        return;
    }
    while (fgets(line, sizeof line, f)) {
        char *p, *k, *v;
        int is_pad;
        if ((p = strchr(line, '#')) != NULL)
            *p = 0;
        if (!(v = strchr(line, '=')))
            continue;
        *v++ = 0;
        k = trim(line);
        v = trim(v);
        if (same(k, "pad.deadzone")) {
            dead = (float)atof(v);
            continue;
        }
        if (same(k, "version"))
            version = atoi(v);
        is_pad = strncmp(k, "pad.", 4) == 0;
        if (!is_pad && strncmp(k, "key.", 4) != 0)
            continue;
        for (i = 0; i < A_COUNT; i++)
            if (same(k + 4, k_act[i].name)) {
                assign(i, is_pad, v);
                break;
            }
        if (i == A_COUNT)
            fprintf(stderr, "keys.cfg: the game has no button \"%s\"\n", k + 4);
    }
    fclose(f);
    bindings_changed();
    if (dead >= 0 && (version > 1 || dead != 0.15f))    /* 0.15 was the first files' own, not the player's */
        s_dead = dead > 0.9f ? 0.9f : dead;
}

/* ---- what the window hands on ---- */
void os_input_key(int vk, int down)
{
    vk &= 255;
    if (down && !s_held[vk])
        s_tapped[vk] = 1;
    s_held[vk] = (uint8_t)down;
}

void os_input_char(int ch)
{
    int n = (s_ct + 1) % RR_COUNT(s_chars);
    if (n != s_ch) {
        s_chars[s_ct] = ch;
        s_ct = n;
    }
}

void os_input_focus_lost(void)
{
    memset(s_held, 0, sizeof s_held);
    memset(s_tapped, 0, sizeof s_tapped);
}

/* ---- the state of a tick ---- */
static uint32_t buttons_of(uint32_t acts)
{
    uint32_t b = 0;
    int i;
    for (i = 0; i < A_COUNT; i++)
        if (acts & 1u << i)
            b |= i == A_GAS ? s_gas : i == A_BRAKE ? s_brake : k_act[i].bit;
    return b;
}

/* -1..1 with the dead zone taken out, to the PSP's 0..255 */
static uint8_t stick_byte(float v)
{
    int i = (int)floorf(v * 127.5f + 128.0f);
    return (uint8_t)(i < 0 ? 0 : i > 255 ? 255 : i);
}

/* One axis past the dead zone, laid on the part of its way that the game steers by; the last bit of it goes on to
   the end, for what reads the whole of it. */
static float stick_axis(float v, float dead)
{
    float a = fabsf(v), t;
    if (a <= dead)
        return 0;
    t = a >= 1 ? 1 : (a - dead) / (1 - dead);
    a = t < 0.95f ? s_from + (s_to - s_from) * t / 0.95f : s_to + (1 - s_to) * (t - 0.95f) / 0.05f;
    return v < 0 ? -a : a;
}

/* RR_PRESS="120:START 300-420:CROSS+RIGHT ...": buttons held at those ticks (one tick at 120, or from-to), for
   looking at a screen without a window (--headless --screenshot). */
enum { S_CONTROLS = 1 << 30 };          /* what opens the page of the controls */

static uint32_t scripted_buttons(void)
{
    static const struct { const char *name; uint32_t bit; } names[] = {
        { "SELECT", OS_PAD_SELECT }, { "START", OS_PAD_START }, { "UP", OS_PAD_UP }, { "RIGHT", OS_PAD_RIGHT },
        { "DOWN", OS_PAD_DOWN }, { "LEFT", OS_PAD_LEFT }, { "L", OS_PAD_L }, { "R", OS_PAD_R },
        { "TRIANGLE", OS_PAD_TRIANGLE }, { "CIRCLE", OS_PAD_CIRCLE }, { "CROSS", OS_PAD_CROSS },
        { "SQUARE", OS_PAD_SQUARE }, { "CONTROLS", S_CONTROLS }
    };
    static const char *script;
    static int asked;
    uint32_t tick = os_input_clock(), out = 0;
    const char *p;

    if (!asked) {
        asked = 1;
        script = getenv("RR_PRESS");
    }
    for (p = script; p && *p;) {
        char *end;
        uint32_t from = (uint32_t)strtoul(p, &end, 10), to = from;

        if (*end == '-')
            to = (uint32_t)strtoul(end + 1, &end, 10);
        while (*end == ':' || *end == '+') {
            size_t n = strcspn(++end, "+ ");

            for (size_t i = 0; i < sizeof names / sizeof *names; i++)
                if (strlen(names[i].name) == n && !strncmp(names[i].name, end, n) && tick >= from && tick <= to)
                    out |= names[i].bit;
            end += n;
        }
        p = end + strcspn(end, " ");
        p += strspn(p, " ");
    }
    return out;
}

static int s_ask_controls;

int os_controls_due(void)
{
    return s_ask_controls && !os_controls_open() && !os_dialog_open();
}

/* the page of the controls: Enter, Escape, Delete, and a controller's lower, right and left button and cross */
static uint32_t page_buttons(const host_pad *p)
{
    static const struct { unsigned pad; uint8_t vk; uint32_t bit; } k[] = {
        { HOST_PAD_A, 0x0D, OS_PAD_CROSS }, { HOST_PAD_B, 0x1B, OS_PAD_CIRCLE }, { HOST_PAD_X, 0x2E, OS_PAD_SQUARE },
        { 0, 0x08, OS_PAD_SQUARE }, { HOST_PAD_UP, 0, OS_PAD_UP }, { HOST_PAD_DOWN, 0, OS_PAD_DOWN },
        { HOST_PAD_LEFT, 0, OS_PAD_LEFT }, { HOST_PAD_RIGHT, 0, OS_PAD_RIGHT },
    };
    uint32_t b = 0;
    size_t i;
    for (i = 0; i < sizeof k / sizeof k[0]; i++)
        if ((p->buttons & k[i].pad) || (k[i].vk && (s_held[k[i].vk] || s_tapped[k[i].vk])))
            b |= k[i].bit;
    return b;
}

/* RR_PAD="playstation:DualSense Wireless Controller" (or xbox:, nintendo:) in a run without a window: a controller
   nobody touches, for looking at what the game says about one. */
static int pad_kind(char *name, int n)
{
    static const char *const kind[] = { "xbox:", "playstation:", "nintendo:" };
    const char *e = os_args.headless ? getenv("RR_PAD") : NULL;
    int i;
    for (i = 0; e && i < 3; i++)
        if (!strncmp(e, kind[i], strlen(kind[i]))) {
            snprintf(name, (size_t)n, "%s", e + strlen(kind[i]));
            return HOST_PADS_XBOX + i;
        }
    return host_pad_kind(name, n);
}

/* Which device was used last, and which controller that is; a controller that comes or goes is told of. */
static void follow_pad(const host_pad *p, int typed)       /* and whether fingers were it */
{
    int by = s_by_pad;

    if (s_settle)
        s_settle--;
    if (s_banner)
        s_banner--;
    if (s_look-- <= 0) {                /* four times a second */
        char name[sizeof s_pad_name];
        int kind = pad_kind(name, sizeof name);
        s_look = 15;
        if (kind != s_pad_kind || strcmp(name, s_pad_name)) {
            s_pad_kind = kind;
            memcpy(s_pad_name, name, sizeof name);
            s_prompts++;
            if (!s_settle)              /* those there at the start are no news */
                s_banner = 180;
        }
        if (by < 0 && kind != HOST_PADS_NONE)
            by = 1;                     /* a machine with a controller, till a key is pressed */
        if (by < 0 && os_touch_screen())
            by = 2;
        if (by == 2)
            os_touch_begin();
    }
    if (typed)
        by = 0;
    else if (host_pad_in_use(p))
        by = 1;
    else if (os_touch_active())
        by = 2;
    if (s_pad_kind == HOST_PADS_NONE && by == 1)
        by = 0;
    if (by == 0 && os_touch_screen() && !typed && s_by_pad == 1) {      /* it went: a phone has its screen left */
        by = 2;
        os_touch_begin();
    }
    if (by != 2)
        os_touch_leave();
    if (by != s_by_pad) {
        s_by_pad = by;
        s_prompts++;
    }
}

int os_pad_banner(char *buf, size_t n)
{
    static const char *const keyboard[5] = { "Keyboard", "Clavier", "Teclado", "Tastatur", "Tastiera" };
    if (!s_banner)
        return 0;
    snprintf(buf, n, "%s", s_pad_kind == HOST_PADS_NONE ? keyboard[os_dialog_lang(os_language())] : s_pad_name);
    return 1;
}

int      os_ui_raw_key(void) { return s_raw_key; }
unsigned os_ui_raw_pad(void) { return s_raw_pad; }

/* ---- what the player presses ---- */
static const char *key_label(int vk)
{
    static char one[2];
    size_t i;
    if (isalnum(vk) && vk < 0x60) {
        one[0] = (char)vk;
        return one;
    }
    for (i = 0; i < sizeof k_keys / sizeof k_keys[0]; i++)
        if (k_keys[i].vk == vk)
            return k_keys[i].name;
    return "-";
}

/* what is printed on the button at that place */
static const char *pad_label(unsigned bit)
{
    static const char *const name[3][16] = {
        { "A", "B", "X", "Y", "LB", "RB", "View", "Menu", "L3", "R3", "LT", "RT", "Up", "Right", "Down", "Left" },
        { OS_CH_CROSS, OS_CH_CIRCLE, OS_CH_SQUARE, OS_CH_TRIANGLE, "L1", "R1", "Create", "Options", "L3", "R3", "L2",
          "R2", "Up", "Right", "Down", "Left" },
        { "B", "A", "Y", "X", "L", "R", "-", "+", "L3", "R3", "ZL", "ZR", "Up", "Right", "Down", "Left" },
    };
    int k = s_pad_kind == HOST_PADS_PLAYSTATION ? 1 : s_pad_kind == HOST_PADS_NINTENDO ? 2 : 0, i;
    if (k == 1 && bit == HOST_PAD_VIEW && !strstr(s_pad_name, "DualSense"))
        return "Share";
    for (i = 0; i < 16; i++)
        if (bit == 1u << i)
            return name[k][i];
    return "-";
}

static const char *prompt_of(uint32_t button, int *is_key)
{
    int a, k, first = s_by_pad == 1;
    if (s_by_pad == 2) {                /* a button on the screen, with the name it has on the pad (touch.c) */
        *is_key = 0;
        return button == OS_PAD_CROSS ? OS_CH_CROSS : button == OS_PAD_CIRCLE ? OS_CH_CIRCLE
             : button == OS_PAD_SQUARE ? OS_CH_SQUARE : button == OS_PAD_TRIANGLE ? OS_CH_TRIANGLE
             : button == OS_PAD_START ? "START" : button == OS_PAD_SELECT ? "SELECT" : button == OS_PAD_L ? "L"
             : button == OS_PAD_R ? "R" : "-";
    }
    *is_key = !first;
    if (os_controls_open()) {           /* that page's own (page_buttons) */
        if (first)
            return pad_label(button == OS_PAD_CROSS ? HOST_PAD_A : button == OS_PAD_CIRCLE ? HOST_PAD_B : HOST_PAD_X);
        return button == OS_PAD_CROSS ? "Enter" : button == OS_PAD_CIRCLE ? "Escape" : "Delete";
    }
    for (a = 0; a < A_COUNT; a++)
        if (k_act[a].bit == button)
            for (k = 0; k < 2; k++) {   /* nothing on this device: the other's */
                int is_pad = k ? !first : first;
                *is_key = !is_pad;
                if (s_bind[is_pad][a][0] && (!is_pad || s_pad_kind != HOST_PADS_NONE))
                    return is_pad ? pad_label((unsigned)s_bind[1][a][0]) : key_label(s_bind[0][a][0]);
            }
    return "-";
}

const char *os_pad_prompt(uint32_t button)
{
    int is_key;
    return prompt_of(button, &is_key);
}

int os_pad_prompt_is_key(uint32_t button)
{
    int is_key;
    prompt_of(button, &is_key);
    return is_key;
}

uint32_t os_pad_prompt_version(void) { return s_prompts; }

void os_bind_label(int act, int is_pad, char *buf, size_t n)
{
    size_t o = 0;
    int i;
    snprintf(buf, n, "-");
    for (i = 0; i < EACH && o < n; i++)
        if (s_bind[is_pad][act][i])
            o += (size_t)snprintf(buf + o, n - o, "%s%s", o ? ", " : "",
                                  is_pad ? pad_label((unsigned)s_bind[1][act][i]) : key_label(s_bind[0][act][i]));
}

void os_input_frame(void)
{
    host_pad p;
    uint32_t keys = 0, pads = 0, arrows = 0, prev_all = s_all, prev_pad = s_pad_only, dirs, touch;
    float x, y, steer;
    int i, typed = 0;

    for (i = 0; i < 256; i++)
        if ((s_held[i] || s_tapped[i]) && !(i == 0x1B && os_touch_screen()))
            keys |= s_key_act[i];
    if (s_held[0x25] || s_tapped[0x25]) arrows |= OS_PAD_LEFT;
    if (s_held[0x26] || s_tapped[0x26]) arrows |= OS_PAD_UP;
    if (s_held[0x27] || s_tapped[0x27]) arrows |= OS_PAD_RIGHT;
    if (s_held[0x28] || s_tapped[0x28]) arrows |= OS_PAD_DOWN;

    host_pad_read(&p);
    if (!os_focused())
        memset(&p, 0, sizeof p);
    for (i = 0; i < A_COUNT; i++)
        if (p.buttons & s_pad_act[i])
            pads |= 1u << i;
    s_raw_key = 0;
    for (i = 255; i > 0; i--)
        if (s_tapped[i])
            s_raw_key = i;
    /* the phone's back (below), and the keys that its own keyboard sends, are no keyboard in use */
    typed = s_raw_key != 0 && !(os_touch_screen() && (s_raw_key == 0x1B || os_touch_typing()));
    s_raw_pad = p.buttons & ~s_pad_was;
    s_pad_was = p.buttons;
    os_touch_frame();
    /* A phone's back comes as Escape: pause in a race, circle in the menus; the dialogs and the page of the
       controls take it as Escape themselves. */
    if (os_touch_screen() && s_tapped[0x1B] && !os_dialog_open() && !os_controls_open())
        os_touch_escape();
    follow_pad(&p, typed);
    touch = os_touch_buttons(&steer);

    if (!os_dialog_open()) {
        uint32_t went = (keys | pads) & ~s_acts;
        if (went & 1u << A_FOV_NARROW)
            os_view_fov_step(-1);
        if (went & 1u << A_FOV_WIDE)
            os_view_fov_step(1);
        if (went & 1u << A_FOV_RESET)
            os_view_fov_step(0);
    }
    s_acts = keys | pads;

    x = stick_axis(p.lx, s_dead);
    y = stick_axis(p.ly, s_dead);
    if (steer != 0)
        x = stick_axis(steer, 0);
    if ((keys | pads) & 1u << A_STICK_LEFT)  x = -1;
    if ((keys | pads) & 1u << A_STICK_RIGHT) x = 1;
    if ((keys | pads) & 1u << A_STICK_UP)    y = -1;
    if ((keys | pads) & 1u << A_STICK_DOWN)  y = 1;

    s_pad_only = buttons_of(pads) | arrows | scripted_buttons() | touch;
    s_all = buttons_of(keys | pads) | arrows | scripted_buttons() | touch;
    s_ask_controls = os_touch_controls() || s_tapped[0x70] || (s_all & S_CONTROLS) ||
                     ((s_raw_pad & (HOST_PAD_L3 | HOST_PAD_R3)) && (p.buttons & HOST_PAD_L3) && (p.buttons & HOST_PAD_R3));
    if (os_controls_open())             /* its keys are its own: what is assigned may be anything */
        s_pad_only = s_all = arrows | scripted_buttons() | page_buttons(&p) | touch;
    /* the stick moves through the dialogs too */
    dirs = (p.lx < -0.6f ? OS_PAD_LEFT : 0) | (p.lx > 0.6f ? OS_PAD_RIGHT : 0) | (p.ly < -0.6f ? OS_PAD_UP : 0) |
           (p.ly > 0.6f ? OS_PAD_DOWN : 0);

    s_swallow &= s_all;
    s_now.time = os_time_low();
    if (os_dialog_open() || os_controls_open()) {
        s_swallow = s_all | buttons_of(keys | pads);
        s_now.buttons = 0;
        s_now.lx = s_now.ly = 128;
    } else {
        s_now.buttons = s_all & ~(s_swallow | S_CONTROLS);
        s_now.lx = stick_byte(x);
        s_now.ly = stick_byte(y);
        s_ch = s_ct = 0;                /* nobody is typing */
    }

    s_all |= dirs;
    s_pad_only |= dirs;
    s_edge_all = s_all & ~prev_all;
    s_edge_pad = s_pad_only & ~prev_pad;
    dirs = s_all & (OS_PAD_UP | OS_PAD_DOWN | OS_PAD_LEFT | OS_PAD_RIGHT);
    if (!dirs || (s_edge_all & dirs)) {
        s_repeat = 24;
    } else if (--s_repeat <= 0) {
        s_repeat = 5;
        s_edge_all |= dirs;
        s_edge_pad |= dirs & s_pad_only;
    }
    if (s_tapped[0x0D]) {
        s_edge_all |= OS_UI_CONFIRM;
        s_edge_pad |= OS_UI_CONFIRM;
    }
    if (s_tapped[0x1B]) {
        s_edge_all |= OS_UI_CANCEL;
        s_edge_pad |= OS_UI_CANCEL;
    }
    memset(s_tapped, 0, sizeof s_tapped);
}

void os_pad_read(OsPad *p) { *p = s_now; }

void os_pad_set_drive_buttons(uint32_t gas, uint32_t brake)
{
    s_gas = gas;
    s_brake = brake;
}

void os_pad_drive_buttons(uint32_t *gas, uint32_t *brake)
{
    *gas = s_gas;
    *brake = s_brake;
}

void os_pad_set_stick_range(float from, float to)
{
    s_from = from;
    s_to = to;
}

/* ---- for the dialogs ---- */
uint32_t os_ui_pressed(void) { return s_edge_all; }
uint32_t os_ui_pressed_typing(void) { return s_edge_pad; }

int os_ui_char(void)
{
    int c;
    if (s_ch == s_ct)
        return 0;
    c = s_chars[s_ch];
    s_ch = (s_ch + 1) % RR_COUNT(s_chars);
    return c;
}

void os_ui_flush(void)
{
    s_ch = s_ct = 0;
    s_edge_all = s_edge_pad = 0;
}
