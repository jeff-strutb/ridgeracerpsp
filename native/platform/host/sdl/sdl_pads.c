/* sdl_pads.c: game controllers through SDL 3's gamepad API (sdl_pads.h).
 *
 * Every controller SDL knows: Xbox, PlayStation, Switch, the Steam Deck's own, and the thousands
 * its database maps. SDL names the face buttons by place (south, east, west, north), so a
 * PlayStation pad's cross is A here and a Nintendo pad's B is A.
 *
 * The controllers are kept in the order they were connected. The first one plays until another is
 * used: a Steam Deck's own must not shut out the one plugged into it. One connected while the game
 * runs is picked up within 250 ms; one that goes is dropped at once. RR_PAD_LOG=1 names them. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/sdl/sdl_pads.h"

#define PADS 8
static SDL_Gamepad *s_pads[PADS];
static int s_npads, s_up;
static SDL_JoystickID s_playing;        /* the one used last */
static SDL_JoystickID s_shaking;        /* the one whose motors run */
static Uint64 s_looked;                 /* when the list was last looked at (ms) */

int sdl_pads_init(int own_thread)
{
    if (s_up)
        return 1;
    if (own_thread) {
        SDL_SetHint(SDL_HINT_JOYSTICK_THREAD, "1");
        /* (SDL has no window here: without this it would take the game for being in the background;
           platform/os drops the input itself when the window has no focus) */
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    }
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "host: gamepads: %s\n", SDL_GetError());
        return 0;
    }
    s_up = 1;
    return 1;
}

void sdl_pads_quit(void)
{
    int i;
    if (!s_up)
        return;
    for (i = 0; i < s_npads; i++)
        SDL_CloseGamepad(s_pads[i]);
    s_npads = 0;
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    s_up = 0;
}

/* the list brought up to date with what SDL sees, the order kept */
static void look(void)
{
    SDL_JoystickID *ids;
    Uint64 now = SDL_GetTicks();
    int n = 0, i, k;
    SDL_UpdateGamepads();
    for (i = 0; i < s_npads;)
        if (!SDL_GamepadConnected(s_pads[i])) {
            SDL_CloseGamepad(s_pads[i]);
            memmove(&s_pads[i], &s_pads[i + 1], (size_t)(s_npads - i - 1) * sizeof s_pads[0]);
            s_npads--;
        } else {
            i++;
        }
    if (s_looked && now - s_looked < 250)
        return;
    s_looked = now;
    ids = SDL_GetGamepads(&n);
    for (k = 0; ids && k < n && s_npads < PADS; k++) {
        SDL_Gamepad *g;
        for (i = 0; i < s_npads; i++)
            if (SDL_GetGamepadID(s_pads[i]) == ids[k])
                break;
        if (i < s_npads || !(g = SDL_OpenGamepad(ids[k])))
            continue;
        s_pads[s_npads++] = g;
        if (getenv("RR_PAD_LOG"))
            fprintf(stderr, "host: controller %d: %s (%04x:%04x)\n", s_npads, SDL_GetGamepadName(g),
                    SDL_GetGamepadVendor(g), SDL_GetGamepadProduct(g));
    }
    SDL_free(ids);
    /* (nothing drains SDL's event queue on Windows: what the reads put there goes) */
    SDL_FlushEvents(SDL_EVENT_JOYSTICK_AXIS_MOTION, SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED);
}

static float axis(SDL_Gamepad *g, SDL_GamepadAxis a)
{
    float v = SDL_GetGamepadAxis(g, a) / 32767.0f;
    return v < -1 ? -1 : v;
}

static void read_one(SDL_Gamepad *g, host_pad *o)
{
    static const struct { SDL_GamepadButton sdl; unsigned bit; } map[] = {
        { SDL_GAMEPAD_BUTTON_SOUTH, HOST_PAD_A }, { SDL_GAMEPAD_BUTTON_EAST, HOST_PAD_B },
        { SDL_GAMEPAD_BUTTON_WEST, HOST_PAD_X }, { SDL_GAMEPAD_BUTTON_NORTH, HOST_PAD_Y },
        { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, HOST_PAD_LB }, { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, HOST_PAD_RB },
        { SDL_GAMEPAD_BUTTON_BACK, HOST_PAD_VIEW }, { SDL_GAMEPAD_BUTTON_START, HOST_PAD_MENU },
        { SDL_GAMEPAD_BUTTON_LEFT_STICK, HOST_PAD_L3 }, { SDL_GAMEPAD_BUTTON_RIGHT_STICK, HOST_PAD_R3 },
        { SDL_GAMEPAD_BUTTON_DPAD_UP, HOST_PAD_UP }, { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, HOST_PAD_RIGHT },
        { SDL_GAMEPAD_BUTTON_DPAD_DOWN, HOST_PAD_DOWN }, { SDL_GAMEPAD_BUTTON_DPAD_LEFT, HOST_PAD_LEFT },
    };
    size_t i;
    memset(o, 0, sizeof *o);
    o->lx = axis(g, SDL_GAMEPAD_AXIS_LEFTX);
    o->ly = axis(g, SDL_GAMEPAD_AXIS_LEFTY);
    o->rx = axis(g, SDL_GAMEPAD_AXIS_RIGHTX);
    o->ry = axis(g, SDL_GAMEPAD_AXIS_RIGHTY);
    o->lt = axis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    o->rt = axis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    for (i = 0; i < sizeof map / sizeof map[0]; i++)
        if (SDL_GetGamepadButton(g, map[i].sdl))
            o->buttons |= map[i].bit;
    if (o->lt > 0.33f)
        o->buttons |= HOST_PAD_LT;
    if (o->rt > 0.33f)
        o->buttons |= HOST_PAD_RT;
}

/* the one that plays: its place in the list */
static int playing(void)
{
    int i;
    for (i = 0; i < s_npads; i++)
        if (SDL_GetGamepadID(s_pads[i]) == s_playing)
            return i;
    return 0;
}

int sdl_pads_read(host_pad *o)
{
    int i, now;
    memset(o, 0, sizeof *o);
    if (!s_up)
        return 0;
    look();
    if (!s_npads)
        return 0;
    now = playing();
    read_one(s_pads[now], o);
    for (i = 0; i < s_npads && !host_pad_in_use(o); i++) {      /* let go: another may take over */
        host_pad other;
        if (i == now)
            continue;
        read_one(s_pads[i], &other);
        if (host_pad_in_use(&other)) {
            *o = other;
            now = i;
        }
    }
    s_playing = SDL_GetGamepadID(s_pads[now]);
    return 1;
}

int sdl_pads_kind(char *name, int n)
{
    SDL_Gamepad *g;
    const char *s;
    if (n > 0)
        name[0] = 0;
    if (!s_up || !s_npads)
        return HOST_PADS_NONE;
    g = s_pads[playing()];
    s = SDL_GetGamepadName(g);
    snprintf(name, (size_t)n, "%s", s && *s ? s : "Controller");
    switch (SDL_GetGamepadType(g)) {
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return HOST_PADS_PLAYSTATION;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return HOST_PADS_NINTENDO;
    default:
        return HOST_PADS_XBOX;
    }
}

void sdl_pads_rumble(float heavy, float light)
{
    SDL_JoystickID id;
    int i, now, runs = heavy > 0 || light > 0;
    if (!s_up || !s_npads)
        return;
    now = playing();
    id = SDL_GetGamepadID(s_pads[now]);
    for (i = 0; i < s_npads; i++)       /* another has taken over */
        if (i != now && s_shaking == SDL_GetGamepadID(s_pads[i]))
            SDL_RumbleGamepad(s_pads[i], 0, 0, 0);
    if (runs || s_shaking == id)
        SDL_RumbleGamepad(s_pads[now], (Uint16)(heavy * 65535.0f), (Uint16)(light * 65535.0f), runs ? HOST_RUMBLE_MS : 0);
    s_shaking = runs ? id : 0;
}
