/* input.c: the game's pad from the keyboard and the first controller, as the player has assigned them.
 *
 * What can be assigned is what the player does, not a button of the pad: accelerate, shift up, confirm. While the car is
 * driven (os_touch_driving, said each tick) the first group counts, everywhere else the second, so one key can
 * accelerate in a race and confirm in a menu. An action of driving presses the button that the layout chosen in the
 * game has for it.
 *
 * keys.cfg in the save folder keeps what the player has changed; the rest stands there as "usual". It is written when
 * there is none, read once at the start, and written again when the pause menu (pause.c) changes something. */
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#include "host/host.h"
#include "os/os_int.h"

/* The usual keys and buttons of each of the pad's buttons. The menus use them so; driving has those of the button that
   the game's layout gives an action, and the triggers. */
static const struct { uint32_t bit; const char *keys, *pads; } k_usual[] = {
    { OS_PAD_UP, "Up", "Up" }, { OS_PAD_DOWN, "Down", "Down" }, { OS_PAD_LEFT, "Left", "Left" },
    { OS_PAD_RIGHT, "Right", "Right" }, { OS_PAD_CROSS, "X", "A" }, { OS_PAD_CIRCLE, "Z", "B" },
    { OS_PAD_SQUARE, "S", "X" }, { OS_PAD_TRIANGLE, "A", "Y" }, { OS_PAD_L, "Q", "LB" }, { OS_PAD_R, "W", "RB" },
    { OS_PAD_START, "Enter", "Menu" }, { OS_PAD_SELECT, "Backspace", "View" },
};

/* Where an action counts, and the button it presses; 0: the layout's, or none. */
enum { IN_RACE = 1, IN_MENUS = 2 };
static const struct { const char *name; int where; uint32_t bit; const char *keys, *pads; } k_act[OS_ACTS] = {
    [OS_ACT_ACCELERATE]   = { "accelerate", IN_RACE, 0, "", "RT" },
    [OS_ACT_BRAKE]        = { "brake", IN_RACE, 0, "", "LT" },
    [OS_ACT_STEER_LEFT]   = { "steer_left", IN_RACE, OS_PAD_LEFT, "", "" },
    [OS_ACT_STEER_RIGHT]  = { "steer_right", IN_RACE, OS_PAD_RIGHT, "", "" },
    [OS_ACT_NITROUS]      = { "nitrous", IN_RACE, 0, "", "" },
    [OS_ACT_SHIFT_UP]     = { "shift_up", IN_RACE, 0, "", "" },
    [OS_ACT_SHIFT_DOWN]   = { "shift_down", IN_RACE, 0, "", "" },
    [OS_ACT_VIEW]         = { "change_view", IN_RACE, 0, "", "" },
    [OS_ACT_DISPLAY]      = { "race_display", IN_RACE, OS_PAD_SELECT, "", "" },
    [OS_ACT_PAUSE]        = { "pause", IN_RACE, OS_PAD_START, "", "" },
    [OS_ACT_FOV_NARROW]   = { "fov_narrow", IN_RACE | IN_MENUS, 0, "LeftBracket", "" },
    [OS_ACT_FOV_WIDE]     = { "fov_wide", IN_RACE | IN_MENUS, 0, "RightBracket", "" },
    [OS_ACT_FOV_RESET]    = { "fov_reset", IN_RACE | IN_MENUS, 0, "Backslash", "" },
    [OS_ACT_UP]           = { "menu_up", IN_MENUS, OS_PAD_UP, "", "" },
    [OS_ACT_DOWN]         = { "menu_down", IN_MENUS, OS_PAD_DOWN, "", "" },
    [OS_ACT_LEFT]         = { "menu_left", IN_MENUS, OS_PAD_LEFT, "", "" },
    [OS_ACT_RIGHT]        = { "menu_right", IN_MENUS, OS_PAD_RIGHT, "", "" },
    [OS_ACT_CONFIRM]      = { "confirm", IN_MENUS, OS_PAD_CROSS, "", "" },
    [OS_ACT_BACK]         = { "back", IN_MENUS, OS_PAD_CIRCLE, "", "" },
    [OS_ACT_START]        = { "start", IN_MENUS, OS_PAD_START, "", "" },
    [OS_ACT_COLOUR]       = { "change_colour", IN_MENUS, OS_PAD_SELECT, "", "" },
    [OS_ACT_TEXT_BACK]    = { "text_back", IN_MENUS, OS_PAD_L, "", "" },
    [OS_ACT_TEXT_ON]      = { "text_forward", IN_MENUS, OS_PAD_R, "", "" },
    [OS_ACT_SHUFFLE]      = { "shuffle", IN_MENUS, OS_PAD_TRIANGLE, "", "" },
    [OS_ACT_REPEAT]       = { "repeat", IN_MENUS, OS_PAD_SQUARE, "", "" },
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
static int      s_bind[2][OS_ACTS][EACH];       /* the keys (vk) and the controller's buttons (HOST_PAD_*), in order */
static uint8_t  s_own[2][OS_ACTS];      /* the player's choice; otherwise it is the usual, and follows the layout */
static uint32_t s_key_act[256];         /* by virtual key: a bit per action */
static unsigned s_pad_act[OS_ACTS];     /* by action: the controller's buttons */
static float    s_dead = 0.08f;
static float    s_from = 0, s_to = 1;   /* os_pad_set_stick_range */
static uint32_t s_gas = OS_PAD_CROSS, s_brake = OS_PAD_SQUARE;
static uint32_t s_layout[6];            /* the layout that the usual keys were made for */

static int      s_race;                 /* the car is driven: the first group counts */
static uint8_t  s_key_race[256];        /* went down in a race, and is that action until it is let go */
static unsigned s_pad_race;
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

static const char *key_label(int vk);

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

/* the button that an action presses now */
static uint32_t button_of(int act)
{
    uint32_t b[4];
    os_touch_drive_buttons(b);
    switch (act) {
    case OS_ACT_ACCELERATE: return s_gas;
    case OS_ACT_BRAKE:      return s_brake;
    case OS_ACT_NITROUS:    return b[0];
    case OS_ACT_VIEW:       return b[1];
    case OS_ACT_SHIFT_UP:   return b[2];
    case OS_ACT_SHIFT_DOWN: return b[3];
    default:                return k_act[act].bit;
    }
}

/* 1: another action that counts where this one does has the key or button; own: only one the player chose */
static int is_taken(int act, int is_pad, int code, int own)
{
    int a, i;
    for (a = 0; a < OS_ACTS; a++)
        for (i = 0; a != act && (k_act[a].where & k_act[act].where) && (!own || s_own[is_pad][a]) && i < EACH; i++)
            if (s_bind[is_pad][a][i] == code)
                return 1;
    return 0;
}

/* one action's keys or buttons, "X, Space", in place of those it had */
static void assign(int to[EACH], int is_pad, const char *list)
{
    char b[256], *p = b, *q;
    int n = 0;
    snprintf(b, sizeof b, "%s", list);
    memset(to, 0, sizeof *to * EACH);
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
                to[n++] = code;
        }
        p = q;
    }
}

/* the usual keys or buttons of an action, whoever may have them */
static void usual_of(int act, int is_pad, int to[EACH])
{
    uint32_t bit = button_of(act);
    char list[64];
    size_t i;
    snprintf(list, sizeof list, "%s", is_pad ? k_act[act].pads : k_act[act].keys);
    for (i = 0; bit && i < sizeof k_usual / sizeof k_usual[0]; i++)
        if (k_usual[i].bit == bit) {
            const char *more = is_pad ? k_act[act].pads : k_act[act].keys;
            snprintf(list, sizeof list, "%s%s%s", is_pad ? k_usual[i].pads : k_usual[i].keys, *more ? ", " : "", more);
        }
    assign(to, is_pad, list);
}

/* one of the usual keys or buttons that nothing uses where this action counts; 0: none */
static int spare_for(int act, int is_pad)
{
    size_t i;
    int one[EACH];
    for (i = 0; i < sizeof k_usual / sizeof k_usual[0]; i++) {
        assign(one, is_pad, is_pad ? k_usual[i].pads : k_usual[i].keys);
        if (!is_taken(act, is_pad, one[0], 0))
            return one[0];
    }
    return 0;
}

/* The usual ones laid around the player's own, and the tables that os_input_frame reads. */
static void bindings_changed(void)
{
    int a, i, n, is_pad, usual[EACH];
    for (is_pad = 0; is_pad < 2; is_pad++) {
        for (a = 0; a < OS_ACTS; a++)
            if (!s_own[is_pad][a])
                memset(s_bind[is_pad][a], 0, sizeof s_bind[is_pad][a]);
        for (a = 0; a < OS_ACTS; a++) {
            if (s_own[is_pad][a])
                continue;
            usual_of(a, is_pad, usual);
            for (i = n = 0; i < EACH; i++)
                if (usual[i] && !is_taken(a, is_pad, usual[i], 1))
                    s_bind[is_pad][a][n++] = usual[i];
        }
        for (a = 0; a < OS_ACTS; a++) {         /* the player gave all of them to others: it gets one that is free */
            usual_of(a, is_pad, usual);
            if (!s_own[is_pad][a] && usual[0] && !s_bind[is_pad][a][0])
                s_bind[is_pad][a][0] = spare_for(a, is_pad);
        }
    }
    memset(s_key_act, 0, sizeof s_key_act);
    memset(s_pad_act, 0, sizeof s_pad_act);
    for (a = 0; a < OS_ACTS; a++)
        for (i = 0; i < EACH; i++) {
            if (s_bind[0][a][i])
                s_key_act[s_bind[0][a][i]] |= 1u << a;
            s_pad_act[a] |= (unsigned)s_bind[1][a][i];
        }
    s_prompts++;
}

/* the player chose another layout in the game */
static void follow_layout(void)
{
    uint32_t now[6] = { s_gas, s_brake };
    os_touch_drive_buttons(now + 2);
    if (memcmp(now, s_layout, sizeof now)) {
        memcpy(s_layout, now, sizeof now);
        bindings_changed();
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
    int i, is_pad;
    if (!f)
        return;
    fprintf(f, "# Ridge Racer: the keys and the controller's buttons.\n"
               "#\n"
               "# The pause menu changes them: Escape, F1 or both sticks pressed in open it. Here each line gives\n"
               "# keys (key.NAME) or controller buttons (pad.NAME) to what the player does; several are separated by\n"
               "# commas, and none leaves it without one. \"usual\" is the usual one: for driving, that of the button\n"
               "# layout chosen in the game. Delete the file to have them all back.\n"
               "#\n"
               "# Those from accelerate to pause count while driving, those from menu_up to repeat everywhere else,\n"
               "# so both can have the same key. fov_narrow, fov_wide and fov_reset change the field of view.\n"
               "#\n"
               "# Keys: A to Z, 0 to 9, Up Down Left Right Enter Backspace Space Tab Shift Ctrl Alt\n"
               "#   PageUp PageDown Home End Insert Delete Num0 to Num9 F2 to F10 Comma Period Slash\n"
               "#   Semicolon Quote Minus Equals Grave LeftBracket RightBracket Backslash\n"
               "# Buttons, by their place on an Xbox controller: A B X Y LB RB LT RT View Menu L3 R3\n"
               "#   Up Down Left Right\n\nversion = 3\n");
    for (is_pad = 0; is_pad < 2; is_pad++) {
        fprintf(f, "\n");
        for (i = 0; i < OS_ACTS; i++)
            fprintf(f, "%s.%s = %s\n", is_pad ? "pad" : "key", k_act[i].name,
                    s_own[is_pad][i] ? list_of(i, is_pad, b, sizeof b) : "usual");
    }
    fprintf(f, "\n# How far the controller's stick moves before it counts, 0 to 0.9.\npad.deadzone = %g\n", (double)s_dead);
    fclose(f);
}

void os_bind_defaults(void)
{
    memset(s_own, 0, sizeof s_own);
    bindings_changed();
}

void os_bind_save(void)
{
    char path[1200];
    snprintf(path, sizeof path, "%s/keys.cfg", host_save_dir());
    write_file(path);
}

/* Escape opens the pause menu and leaves everything, F1 opens it too, F11 is the window's, and F12 is the system's. */
static int is_fixed(int vk) { return vk == 0x1B || vk == 0x70 || vk == 0x7A || vk == 0x7B; }

int os_bind_set(int act, int is_pad, int code)
{
    int old[EACH], a, i, k, usual[EACH];
    if (!is_pad && (is_fixed(code) || key_label(code)[0] == '-'))
        return 0;
    memcpy(old, s_bind[is_pad][act], sizeof old);
    memset(s_bind[is_pad][act], 0, sizeof s_bind[is_pad][act]);
    s_bind[is_pad][act][0] = code;
    s_own[is_pad][act] = 1;
    for (a = 0; a < OS_ACTS; a++)       /* whatever had it where this one counts gets this one's in its place */
        for (i = 0; a != act && (k_act[a].where & k_act[act].where) && i < EACH; i++)
            if (s_bind[is_pad][a][i] == code) {
                int *had = &s_bind[is_pad][a][i];
                *had = 0;
                for (k = 0; k < EACH && !*had; k++)
                    if (old[k] && old[k] != code && !is_taken(a, is_pad, old[k], 0))
                        *had = old[k];
                usual_of(a, is_pad, usual);
                for (k = 0; k < EACH && !*had; k++)
                    if (usual[k] && usual[k] != code && !is_taken(a, is_pad, usual[k], 0))
                        *had = usual[k];
                if (!*had && !s_bind[is_pad][a][i ? 0 : 1])
                    *had = spare_for(a, is_pad);
                for (k = i; !*had && k + 1 < EACH; k++) {      /* it has others: they move up */
                    s_bind[is_pad][a][k] = s_bind[is_pad][a][k + 1];
                    s_bind[is_pad][a][k + 1] = 0;
                }
                s_own[is_pad][a] = 1;
            }
    bindings_changed();
    return 1;
}

/* A line of a file from before the actions: a button of the pad, and what it was where. Those that the player had
   not changed stay the usual ones. */
static void take_old(const char *name, int is_pad, const char *list)
{
    static const struct { const char *name, *keys, *pads; int race, menu; } k[] = {
        { "up", "Up", "Up", -1, OS_ACT_UP }, { "down", "Down", "Down", -1, OS_ACT_DOWN },
        { "left", "Left", "Left", OS_ACT_STEER_LEFT, OS_ACT_LEFT },
        { "right", "Right", "Right", OS_ACT_STEER_RIGHT, OS_ACT_RIGHT },
        { "cross", "X", "A", OS_ACT_ACCELERATE, OS_ACT_CONFIRM }, { "circle", "Z", "B", OS_ACT_SHIFT_DOWN, OS_ACT_BACK },
        { "square", "S", "X", OS_ACT_BRAKE, OS_ACT_REPEAT }, { "triangle", "A", "Y", OS_ACT_SHIFT_UP, OS_ACT_SHUFFLE },
        { "l", "Q", "LB", OS_ACT_VIEW, OS_ACT_TEXT_BACK }, { "r", "W", "RB", OS_ACT_NITROUS, OS_ACT_TEXT_ON },
        { "start", "Enter", "Menu", OS_ACT_PAUSE, OS_ACT_START },
        { "select", "Backspace", "View", OS_ACT_DISPLAY, OS_ACT_COLOUR },
        { "gas", "", "RT", OS_ACT_ACCELERATE, -1 }, { "brake", "", "LT", OS_ACT_BRAKE, -1 },
        { "stick_left", "", "", OS_ACT_STEER_LEFT, -1 }, { "stick_right", "", "", OS_ACT_STEER_RIGHT, -1 },
        { "fov_narrow", "LeftBracket", "", OS_ACT_FOV_NARROW, -1 }, { "fov_wide", "RightBracket", "", OS_ACT_FOV_WIDE, -1 },
        { "fov_reset", "Backslash", "", OS_ACT_FOV_RESET, -1 },
    };
    int now[EACH], was[EACH], side, i, j, n;
    size_t e;
    for (e = 0; e < sizeof k / sizeof k[0] && !same(name, k[e].name); e++)
        ;
    if (e == sizeof k / sizeof k[0])
        return;
    assign(now, is_pad, list);
    assign(was, is_pad, is_pad ? k[e].pads : k[e].keys);
    if (!memcmp(now, was, sizeof now))
        return;
    for (side = 0; side < 2; side++) {
        int act = side ? k[e].menu : k[e].race, *to = act < 0 ? NULL : s_bind[is_pad][act];
        if (!to)
            continue;
        if (!s_own[is_pad][act])
            usual_of(act, is_pad, to);
        s_own[is_pad][act] = 1;
        for (i = n = 0; i < EACH; i++) {        /* the old ones out, the new ones in */
            int out = 0;
            for (j = 0; j < EACH; j++)
                out |= to[i] == was[j];
            if (to[i] && !out)
                to[n++] = to[i];
        }
        memset(to + n, 0, sizeof *to * (size_t)(EACH - n));
        for (j = 0; j < EACH && n < EACH; j++)
            if (now[j] && (is_pad || !is_fixed(now[j])))
                to[n++] = now[j];
    }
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
        if (version < 3) {
            take_old(k + 4, is_pad, v);
            continue;
        }
        for (i = 0; i < OS_ACTS; i++)
            if (same(k + 4, k_act[i].name)) {
                if (!same(v, "usual")) {
                    assign(s_bind[is_pad][i], is_pad, v);
                    s_own[is_pad][i] = 1;
                }
                break;
            }
        if (i == OS_ACTS)
            fprintf(stderr, "keys.cfg: nothing in the game is called \"%s\"\n", k + 4);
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
/* the actions that count of those a key or button has; race: it went down while driving */
static uint32_t counting(uint32_t acts, int race)
{
    static uint32_t in[2];
    int a;
    if (!in[0])
        for (a = 0; a < OS_ACTS; a++) {
            in[0] |= k_act[a].where & IN_RACE ? 1u << a : 0;
            in[1] |= k_act[a].where & IN_MENUS ? 1u << a : 0;
        }
    if (!race)
        return acts & in[1];
    /* down shows a hidden race display for as long as it is held; it is free unless driving has the key */
    return acts & in[0] ? acts & in[0] : acts & (1u << OS_ACT_UP | 1u << OS_ACT_DOWN);
}

static uint32_t buttons_of(uint32_t acts)
{
    uint32_t b = 0;
    int i;
    for (i = 0; i < OS_ACTS; i++)
        if (acts & 1u << i)
            b |= button_of(i);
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
   looking at a screen without a window (--headless --screenshot). MENU opens the pause menu. KEY.Space and PAD.LB are
   the key and the controller's button themselves, and MOUSE@0.3,0.5 is a click there. */
enum { S_MENU = 1 << 30 };
static unsigned s_script_pad;
static int      s_script_has_pad;       /* one of its buttons has been pressed: it counts as connected */

static void scripted_device(const char *what, size_t n, uint32_t tick, uint32_t from, uint32_t to)
{
    char name[32];
    float x, y;
    snprintf(name, sizeof name, "%.*s", (int)n, what);
    if (!strncmp(name, "PAD.", 4) && tick >= from && tick <= to)
        s_script_pad |= pad_by_name(name + 4);
    if (!strncmp(name, "KEY.", 4) && tick == from)
        os_input_key(key_by_name(name + 4), 1);
    if (!strncmp(name, "KEY.", 4) && tick == to)
        os_input_key(key_by_name(name + 4), 0);
    if (tick == from && sscanf(name, "MOUSE@%f,%f", &x, &y) == 2)
        os_menu_mouse(x, y, 1);
}

static uint32_t scripted_buttons(void)
{
    static const struct { const char *name; uint32_t bit; } names[] = {
        { "SELECT", OS_PAD_SELECT }, { "START", OS_PAD_START }, { "UP", OS_PAD_UP }, { "RIGHT", OS_PAD_RIGHT },
        { "DOWN", OS_PAD_DOWN }, { "LEFT", OS_PAD_LEFT }, { "L", OS_PAD_L }, { "R", OS_PAD_R },
        { "TRIANGLE", OS_PAD_TRIANGLE }, { "CIRCLE", OS_PAD_CIRCLE }, { "CROSS", OS_PAD_CROSS },
        { "SQUARE", OS_PAD_SQUARE }, { "MENU", S_MENU }
    };
    static const char *script;
    static int asked;
    uint32_t tick = os_input_clock(), out = 0;
    const char *p;

    if (!asked) {
        asked = 1;
        script = getenv("RR_PRESS");
    }
    s_script_pad = 0;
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
            scripted_device(end, n, tick, from, to);
            end += n;
        }
        p = end + strcspn(end, " ");
        p += strspn(p, " ");
    }
    return out;
}

static int s_ask_menu;

int os_menu_due(void)
{
    return s_ask_menu && !os_menu_open() && !os_dialog_open();
}

/* The pause menu's own, which nothing assigned can take away: the arrows, Enter, Escape and Backspace, and a controller's
   cross and lower and right button. */
static uint32_t menu_buttons(const host_pad *p)
{
    static const struct { unsigned pad; uint8_t vk; uint32_t bit; } k[] = {
        { HOST_PAD_A, 0x0D, OS_PAD_CROSS }, { HOST_PAD_B, 0x1B, OS_PAD_CIRCLE }, { 0, 0x08, OS_PAD_CIRCLE },
        { HOST_PAD_UP, 0, OS_PAD_UP }, { HOST_PAD_DOWN, 0, OS_PAD_DOWN },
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
    else if (host_pad_in_use(p) || s_script_pad)
        by = 1;
    else if (os_touch_active())
        by = 2;
    if (!os_input_has_pad() && by == 1)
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
    int a, k, turn, first = s_by_pad == 1;
    if (s_by_pad == 2) {                /* a button on the screen, with the name it has on the pad (touch.c) */
        *is_key = 0;
        return button == OS_PAD_CROSS ? OS_CH_CROSS : button == OS_PAD_CIRCLE ? OS_CH_CIRCLE
             : button == OS_PAD_SQUARE ? OS_CH_SQUARE : button == OS_PAD_TRIANGLE ? OS_CH_TRIANGLE
             : button == OS_PAD_START ? "START" : button == OS_PAD_SELECT ? "SELECT" : button == OS_PAD_L ? "L"
             : button == OS_PAD_R ? "R" : "-";
    }
    *is_key = !first;
    if (os_menu_open()) {               /* that has its own (menu_buttons) */
        if (first)
            return pad_label(button == OS_PAD_CROSS ? HOST_PAD_A : HOST_PAD_B);
        return button == OS_PAD_CROSS ? "Enter" : "Escape";
    }
    for (turn = s_race ? 0 : 1; turn < 2; turn++)       /* what presses it here; in a race, then what does elsewhere */
        for (k = 0; k < 2; k++) {       /* nothing on this device: the other's */
            int is_pad = k ? !first : first;
            for (a = 0; a < OS_ACTS && (!is_pad || s_pad_kind != HOST_PADS_NONE); a++)
                if (k_act[a].where == (turn ? IN_MENUS : IN_RACE) && button_of(a) == button && s_bind[is_pad][a][0]) {
                    *is_key = !is_pad;
                    return is_pad ? pad_label((unsigned)s_bind[1][a][0]) : key_label(s_bind[0][a][0]);
                }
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

/* the arrows' names in the player's language; the other keys have theirs printed on them */
static const char *spoken(const char *name)
{
    static const struct { const char *name, *text[5]; } k[] = {
        { "Up", { "UP", "HAUT", "ARRIBA", "HOCH", "SU" } }, { "Down", { "DOWN", "BAS", "ABAJO", "RUNTER", "GI\xC3\x99" } },
        { "Left", { "LEFT", "GAUCHE", "IZQ.", "LINKS", "SINISTRA" } },
        { "Right", { "RIGHT", "DROITE", "DCHA.", "RECHTS", "DESTRA" } },
        { "LeftBracket", { "[", "[", "[", "[", "[" } }, { "RightBracket", { "]", "]", "]", "]", "]" } },
        { "Backslash", { "\\", "\\", "\\", "\\", "\\" } }, { "Slash", { "/", "/", "/", "/", "/" } },
        { "Comma", { ",", ",", ",", ",", "," } }, { "Period", { ".", ".", ".", ".", "." } },
        { "Semicolon", { ";", ";", ";", ";", ";" } }, { "Quote", { "'", "'", "'", "'", "'" } },
        { "Minus", { "-", "-", "-", "-", "-" } }, { "Equals", { "=", "=", "=", "=", "=" } },
        { "Grave", { "`", "`", "`", "`", "`" } },
    };
    size_t i;
    for (i = 0; i < sizeof k / sizeof k[0]; i++)
        if (!strcmp(name, k[i].name))
            return k[i].text[os_dialog_lang(os_language())];
    return name;
}

void os_bind_label(int act, int is_pad, char *buf, size_t n)
{
    size_t o = 0;
    int i;
    buf[0] = 0;
    for (i = 0; i < 2 && o < n; i++)    /* no more than two: the place is small */
        if (s_bind[is_pad][act][i])
            o += (size_t)snprintf(buf + o, n - o, "%s%s", o ? "  " : "",
                                  spoken(is_pad ? pad_label((unsigned)s_bind[1][act][i]) : key_label(s_bind[0][act][i])));
    for (; *buf; buf++)                 /* all in capitals, as the menu writes */
        if (*buf >= 'a' && *buf <= 'z')
            *buf = (char)(*buf - 32);
}

int os_input_device(void) { return s_by_pad; }
int os_input_has_pad(void) { return s_pad_kind != HOST_PADS_NONE || s_script_has_pad; }

void os_input_frame(void)
{
    host_pad p;
    uint32_t keys = 0, pads = 0, arrows = 0, prev_all = s_all, prev_pad = s_pad_only, dirs, touch, game, script, any = 0;
    float x, y, steer;
    int i, typed = 0, race;

    script = scripted_buttons();
    follow_layout();
    if (s_held[0x25] || s_tapped[0x25]) arrows |= OS_PAD_LEFT;
    if (s_held[0x26] || s_tapped[0x26]) arrows |= OS_PAD_UP;
    if (s_held[0x27] || s_tapped[0x27]) arrows |= OS_PAD_RIGHT;
    if (s_held[0x28] || s_tapped[0x28]) arrows |= OS_PAD_DOWN;

    host_pad_read(&p);
    if (!os_focused())
        memset(&p, 0, sizeof p);
    p.buttons |= s_script_pad;
    s_script_has_pad |= s_script_pad != 0;
    s_raw_key = 0;
    for (i = 255; i > 0; i--)
        if (s_tapped[i])
            s_raw_key = i;
    /* the phone's back (below), and the keys that its own keyboard sends, are no keyboard in use */
    typed = s_raw_key != 0 && !(os_touch_screen() && (s_raw_key == 0x1B || os_touch_typing()));
    s_raw_pad = p.buttons & ~s_pad_was;
    s_pad_was = p.buttons;
    os_touch_frame();

    /* What is held when the driving begins drives at once: the gas in the countdown. What is held when it ends stays
       what it was until it is let go, so that the gas does not confirm the first menu after the finish. */
    race = os_touch_in_race() && !os_dialog_open();
    if (race != s_race) {
        s_race = race;
        s_prompts++;
    }
    for (i = 0; i < 256; i++) {
        int down = s_held[i] || s_tapped[i];
        s_key_race[i] = (uint8_t)(down && (race || s_key_race[i]));
        if (down)
            keys |= counting(s_key_act[i], s_key_race[i]);
    }
    s_pad_race = race ? p.buttons : s_pad_race & p.buttons;
    for (i = 0; i < 16; i++) {
        uint32_t acts = 0;
        int a;
        for (a = 0; (p.buttons & 1u << i) && a < OS_ACTS; a++)
            acts |= s_pad_act[a] & 1u << i ? 1u << a : 0;
        pads |= counting(acts, (s_pad_race & 1u << i) != 0);
    }

    /* A phone's back comes as Escape: pause in a race, circle in the menus; the dialogs and the pause menu take it as
       Escape themselves. */
    if (os_touch_screen() && s_tapped[0x1B] && !os_dialog_open() && !os_menu_open())
        os_touch_escape();
    follow_pad(&p, typed);
    touch = os_touch_buttons(&steer);

    if (!os_dialog_open() && !os_menu_open()) {
        uint32_t went = (keys | pads) & ~s_acts;
        if (went & 1u << OS_ACT_FOV_NARROW)
            os_view_fov_step(-1);
        if (went & 1u << OS_ACT_FOV_WIDE)
            os_view_fov_step(1);
        if (went & 1u << OS_ACT_FOV_RESET)
            os_view_fov_step(0);
    }
    s_acts = keys | pads;

    x = stick_axis(p.lx, s_dead);
    y = stick_axis(p.ly, s_dead);
    if (steer != 0)
        x = stick_axis(steer, 0);

    game = buttons_of(keys | pads) | script | touch;
    s_pad_only = buttons_of(pads) | arrows | script | touch;
    s_all = game | arrows;
    s_ask_menu = os_touch_controls() || s_tapped[0x70] || (script & S_MENU) || (s_tapped[0x1B] && !os_touch_screen()) ||
                 ((s_raw_pad & (HOST_PAD_L3 | HOST_PAD_R3)) && (p.buttons & HOST_PAD_L3) && (p.buttons & HOST_PAD_R3));
    if (os_menu_open())
        s_pad_only = s_all = arrows | script | menu_buttons(&p) | touch;
    /* the stick moves through the dialogs too */
    dirs = (p.lx < -0.6f ? OS_PAD_LEFT : 0) | (p.lx > 0.6f ? OS_PAD_RIGHT : 0) | (p.ly < -0.6f ? OS_PAD_UP : 0) |
           (p.ly > 0.6f ? OS_PAD_DOWN : 0);

    any = game | s_all;
    s_swallow &= any;
    s_now.time = os_time_low();
    if (os_dialog_open() || os_menu_open()) {
        s_swallow = any;
        s_now.buttons = 0;
        s_now.lx = s_now.ly = 128;
    } else {
        s_now.buttons = game & ~(s_swallow | S_MENU);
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
