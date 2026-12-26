/* host_linux.c: the Linux host: a window, the keyboard, game controllers and sound out over SDL 3
 * (linked statically; X11, Wayland, PipeWire, PulseAudio and ALSA are each loaded at run time when
 * the machine has them). host/posix under it supplies time, threads, files and network.
 *
 * The game keeps its own loop on the main thread: host_poll_event pumps SDL's queue. The Vulkan
 * renderer draws on a surface SDL makes for the window (host_linux_vk_surface). Alt+Enter and F11
 * switch to full screen and back.
 *
 * Saves go to $XDG_DATA_HOME/Ridge Racer, else ~/.local/share/Ridge Racer.
 */
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "host/host.h"
#include "host/sdl/sdl_pads.h"

static char s_save[1024], s_res[1024], s_locale[64];
static const char *s_app_dir = "Ridge Racer", *s_app_title = "Ridge Racer";

void host_set_app_name(const char *dir, const char *title)
{
    if (dir)
        s_app_dir = dir;
    if (title)
        s_app_title = title;
}

/* ---- process ---- */
static void exe_dir(char *out, size_t n)
{
    ssize_t k = readlink("/proc/self/exe", out, n - 1);
    char *s;
    if (k <= 0) {
        snprintf(out, n, ".");
        return;
    }
    out[k] = 0;
    if ((s = strrchr(out, '/')) != NULL)
        *s = 0;
}

void host_init(int argc, char **argv)
{
    const char *e;
    char id[128];
    size_t i;
    (void)argc;
    (void)argv;
    e = getenv("RR_RESDIR");
    if (e && e[0])
        snprintf(s_res, sizeof s_res, "%s", e);
    else
        exe_dir(s_res, sizeof s_res);
    e = getenv("RR_SAVEDIR");
    if (e && e[0])
        snprintf(s_save, sizeof s_save, "%s", e);
    else if ((e = getenv("XDG_DATA_HOME")) && e[0] == '/')
        snprintf(s_save, sizeof s_save, "%s/%s", e, s_app_dir);
    else if ((e = getenv("HOME")) && e[0])
        snprintf(s_save, sizeof s_save, "%s/.local/share/%s", e, s_app_dir);
    else
        snprintf(s_save, sizeof s_save, "%s/save", s_res);
    host_mkdir(s_save);

    /* the app's id is the window's class, which a .desktop file's StartupWMClass names */
    for (i = 0; s_app_dir[i] && i < sizeof id - 1; i++)
        id[i] = s_app_dir[i] == ' ' ? '-' : (char)SDL_tolower((unsigned char)s_app_dir[i]);
    id[i] = 0;
    SDL_SetAppMetadata(s_app_title, NULL, id);
    /* the game has a keyboard of its own on the screen */
    SDL_SetHint(SDL_HINT_ENABLE_SCREEN_KEYBOARD, "0");
    if (!SDL_Init(SDL_INIT_VIDEO))
        fprintf(stderr, "host: SDL: %s\n", SDL_GetError());
    sdl_pads_init(0);

    snprintf(s_locale, sizeof s_locale, "en_US");
    {
        int n = 0;
        SDL_Locale **l = SDL_GetPreferredLocales(&n);
        if (l && n > 0 && l[0]->language)
            snprintf(s_locale, sizeof s_locale, "%s%s%s", l[0]->language, l[0]->country ? "_" : "",
                     l[0]->country ? l[0]->country : "");
        SDL_free(l);
    }
}

void host_shutdown(void)
{
    host_audio_close();
    host_window_close();
    sdl_pads_quit();
    SDL_Quit();
}

const char *host_save_dir(void) { return s_save; }
const char *host_resource_dir(void) { return s_res; }
const char *host_locale(void) { return s_locale; }

/* ---- keys: SDL scan code (the key's place, whatever the layout) -> Win32 virtual key ---- */
static const struct { uint16_t sc; uint8_t vk; } k_keys[] = {
    { SDL_SCANCODE_ESCAPE, 0x1B }, { SDL_SCANCODE_RETURN, 0x0D }, { SDL_SCANCODE_KP_ENTER, 0x0D },
    { SDL_SCANCODE_SPACE, 0x20 }, { SDL_SCANCODE_TAB, 0x09 }, { SDL_SCANCODE_BACKSPACE, 0x08 },
    { SDL_SCANCODE_LEFT, 0x25 }, { SDL_SCANCODE_RIGHT, 0x27 }, { SDL_SCANCODE_UP, 0x26 },
    { SDL_SCANCODE_DOWN, 0x28 },
    { SDL_SCANCODE_LSHIFT, 0x10 }, { SDL_SCANCODE_RSHIFT, 0x10 }, { SDL_SCANCODE_LCTRL, 0x11 },
    { SDL_SCANCODE_RCTRL, 0x11 }, { SDL_SCANCODE_LALT, 0x12 }, { SDL_SCANCODE_RALT, 0x12 },
    { SDL_SCANCODE_A, 'A' }, { SDL_SCANCODE_B, 'B' }, { SDL_SCANCODE_C, 'C' }, { SDL_SCANCODE_D, 'D' },
    { SDL_SCANCODE_E, 'E' }, { SDL_SCANCODE_F, 'F' }, { SDL_SCANCODE_G, 'G' }, { SDL_SCANCODE_H, 'H' },
    { SDL_SCANCODE_I, 'I' }, { SDL_SCANCODE_J, 'J' }, { SDL_SCANCODE_K, 'K' }, { SDL_SCANCODE_L, 'L' },
    { SDL_SCANCODE_M, 'M' }, { SDL_SCANCODE_N, 'N' }, { SDL_SCANCODE_O, 'O' }, { SDL_SCANCODE_P, 'P' },
    { SDL_SCANCODE_Q, 'Q' }, { SDL_SCANCODE_R, 'R' }, { SDL_SCANCODE_S, 'S' }, { SDL_SCANCODE_T, 'T' },
    { SDL_SCANCODE_U, 'U' }, { SDL_SCANCODE_V, 'V' }, { SDL_SCANCODE_W, 'W' }, { SDL_SCANCODE_X, 'X' },
    { SDL_SCANCODE_Y, 'Y' }, { SDL_SCANCODE_Z, 'Z' },
    { SDL_SCANCODE_1, '1' }, { SDL_SCANCODE_2, '2' }, { SDL_SCANCODE_3, '3' }, { SDL_SCANCODE_4, '4' },
    { SDL_SCANCODE_5, '5' }, { SDL_SCANCODE_6, '6' }, { SDL_SCANCODE_7, '7' }, { SDL_SCANCODE_8, '8' },
    { SDL_SCANCODE_9, '9' }, { SDL_SCANCODE_0, '0' },
    { SDL_SCANCODE_F1, 0x70 }, { SDL_SCANCODE_F2, 0x71 }, { SDL_SCANCODE_F3, 0x72 },
    { SDL_SCANCODE_F4, 0x73 }, { SDL_SCANCODE_F5, 0x74 }, { SDL_SCANCODE_F6, 0x75 },
    { SDL_SCANCODE_F7, 0x76 }, { SDL_SCANCODE_F8, 0x77 }, { SDL_SCANCODE_F9, 0x78 },
    { SDL_SCANCODE_F10, 0x79 }, { SDL_SCANCODE_F11, 0x7A }, { SDL_SCANCODE_F12, 0x7B },
    { SDL_SCANCODE_GRAVE, 0xC0 }, { SDL_SCANCODE_MINUS, 0xBD }, { SDL_SCANCODE_EQUALS, 0xBB },
    { SDL_SCANCODE_LEFTBRACKET, 0xDB }, { SDL_SCANCODE_RIGHTBRACKET, 0xDD },
    { SDL_SCANCODE_BACKSLASH, 0xDC }, { SDL_SCANCODE_SEMICOLON, 0xBA },
    { SDL_SCANCODE_APOSTROPHE, 0xDE }, { SDL_SCANCODE_COMMA, 0xBC }, { SDL_SCANCODE_PERIOD, 0xBE },
    { SDL_SCANCODE_SLASH, 0xBF },
    { SDL_SCANCODE_HOME, 0x24 }, { SDL_SCANCODE_PAGEUP, 0x21 }, { SDL_SCANCODE_END, 0x23 },
    { SDL_SCANCODE_PAGEDOWN, 0x22 }, { SDL_SCANCODE_INSERT, 0x2D }, { SDL_SCANCODE_DELETE, 0x2E },
    { SDL_SCANCODE_KP_0, 0x60 }, { SDL_SCANCODE_KP_1, 0x61 }, { SDL_SCANCODE_KP_2, 0x62 },
    { SDL_SCANCODE_KP_3, 0x63 }, { SDL_SCANCODE_KP_4, 0x64 }, { SDL_SCANCODE_KP_5, 0x65 },
    { SDL_SCANCODE_KP_6, 0x66 }, { SDL_SCANCODE_KP_7, 0x67 }, { SDL_SCANCODE_KP_8, 0x68 },
    { SDL_SCANCODE_KP_9, 0x69 }, { SDL_SCANCODE_KP_PERIOD, 0x6E }, { SDL_SCANCODE_KP_MULTIPLY, 0x6A },
    { SDL_SCANCODE_KP_PLUS, 0x6B }, { SDL_SCANCODE_KP_MINUS, 0x6D }, { SDL_SCANCODE_KP_DIVIDE, 0x6F },
};

/* ---- the event queue the host fills and host_poll_event drains ---- */
#define QMAX 256
static host_event s_q[QMAX];
static int s_qh, s_qt;
static uint8_t s_down[SDL_SCANCODE_COUNT];      /* held, so focus loss lets them go */

static void qpush(int type, int vk, int down, int ch)
{
    int n = (s_qt + 1) % QMAX;
    if (n != s_qh) {
        s_q[s_qt] = (host_event){ type, vk, down, ch };
        s_qt = n;
    }
}

static void key_event(SDL_Scancode sc, int down)
{
    size_t i;
    if ((unsigned)sc < SDL_SCANCODE_COUNT) {
        if (s_down[sc] == down)
            return;                     /* auto-repeat */
        s_down[sc] = (uint8_t)down;
    }
    for (i = 0; i < sizeof k_keys / sizeof k_keys[0]; i++)
        if (k_keys[i].sc == sc) {
            qpush(HOST_EV_KEY, k_keys[i].vk, down, 0);
            return;
        }
}

/* ---- the window ---- */
static SDL_Window *s_win;

int host_window_open(int width, int height, int fullscreen, const char *title)
{
    SDL_WindowFlags f = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_VULKAN;
    SDL_Rect vis;
    if (s_win)
        return 1;
    if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &vis) && vis.w > 0 && vis.h > 0 &&
        (width > vis.w || height > vis.h)) {
        float k = SDL_min((float)vis.w / (float)width, (float)vis.h / (float)height) * 0.95f;
        width = (int)((float)width * k);
        height = (int)((float)height * k);
    }
    if (fullscreen)
        f |= SDL_WINDOW_FULLSCREEN;
    s_win = SDL_CreateWindow(title ? title : s_app_title, width, height, f);
    if (!s_win) {
        fprintf(stderr, "host: window: %s\n", SDL_GetError());
        return 0;
    }
    SDL_SetWindowMinimumSize(s_win, 120, 120);
    {   /* the window's icon, when there is an icon.png beside the game */
        char png[1100];
        SDL_Surface *ic;
        snprintf(png, sizeof png, "%s/icon.png", s_res);
        if ((ic = SDL_LoadPNG(png)) != NULL) {
            SDL_SetWindowIcon(s_win, ic);
            SDL_DestroySurface(ic);
        }
    }
    if (fullscreen)
        SDL_HideCursor();
    SDL_StartTextInput(s_win);
    SDL_ShowWindow(s_win);
    SDL_RaiseWindow(s_win);
    return 1;
}

void host_window_close(void)
{
    if (s_win) {
        SDL_StopTextInput(s_win);
        SDL_DestroyWindow(s_win);
        s_win = NULL;
    }
}

int host_window_visible(void)
{
    return s_win && !(SDL_GetWindowFlags(s_win) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED));
}

int host_window_is_fullscreen(void) { return s_win && (SDL_GetWindowFlags(s_win) & SDL_WINDOW_FULLSCREEN) != 0; }

void host_window_fullscreen(int on)
{
    if (!s_win || !on == !host_window_is_fullscreen())
        return;
    SDL_SetWindowFullscreen(s_win, on != 0);
}

double host_display_hz(void)
{
    const SDL_DisplayMode *m = s_win ? SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(s_win)) : NULL;
    return m ? (double)m->refresh_rate : 0.0;
}

void *host_window_handle(void) { return s_win; }

void host_window_pixels(int *w, int *h)
{
    *w = *h = 0;
    if (s_win && !SDL_GetWindowSizeInPixels(s_win, w, h))
        *w = *h = 0;
}

float host_window_scale(void)
{
    float k = s_win ? SDL_GetWindowDisplayScale(s_win) : 1.0f;
    return k > 0.0f ? k : 1.0f;
}

int host_linux_vk_extensions(const char *const **names, uint32_t *n)
{
    static int loaded;
    Uint32 k = 0;
    const char *const *v;
    if (!loaded)                        /* (a Vulkan window has loaded it already) */
        loaded = SDL_Vulkan_LoadLibrary(NULL) ? 1 : -1;
    v = loaded > 0 ? SDL_Vulkan_GetInstanceExtensions(&k) : NULL;
    *names = v;
    *n = v ? k : 0;
    return v != NULL;
}

int host_linux_vk_surface(void *window, void *instance, void *surface)
{
    if (!window || !instance)
        return 0;
    if (!SDL_Vulkan_CreateSurface((SDL_Window *)window, (VkInstance)instance, NULL, (VkSurfaceKHR *)surface)) {
        fprintf(stderr, "host: vulkan surface: %s\n", SDL_GetError());
        return 0;
    }
    return 1;
}

static int s_pointer;                   /* host_window_pointer */

void host_window_pointer(int show)
{
    s_pointer = show;
    if (!s_win)
        return;
    if (show || !host_window_is_fullscreen())
        SDL_ShowCursor();
    else
        SDL_HideCursor();
}

static void pointer_event(float x, float y, int down)
{
    int w = 0, h = 0, was = s_qt;
    if (!s_win || !SDL_GetWindowSize(s_win, &w, &h) || w < 1 || h < 1)
        return;
    qpush(HOST_EV_MOUSE, 0, down, 0);
    if (s_qt != was) {
        s_q[was].x = x / (float)w;
        s_q[was].y = y / (float)h;
    }
}

static void translate(const SDL_Event *ev)
{
    int i;
    switch (ev->type) {
    case SDL_EVENT_KEY_DOWN:
        if ((ev->key.scancode == SDL_SCANCODE_RETURN && (ev->key.mod & SDL_KMOD_ALT)) ||
            ev->key.scancode == SDL_SCANCODE_F11) {
            if (!ev->key.repeat)
                host_window_fullscreen(!host_window_is_fullscreen());
            return;                     /* full screen: not the game's key */
        }
        key_event(ev->key.scancode, 1);
        /* Enter, Backspace and Escape are characters too (text input gives none) */
        if (ev->key.scancode == SDL_SCANCODE_RETURN || ev->key.scancode == SDL_SCANCODE_KP_ENTER)
            qpush(HOST_EV_CHAR, 0, 1, 13);
        else if (ev->key.scancode == SDL_SCANCODE_BACKSPACE)
            qpush(HOST_EV_CHAR, 0, 1, 8);
        else if (ev->key.scancode == SDL_SCANCODE_ESCAPE)
            qpush(HOST_EV_CHAR, 0, 1, 27);
        break;
    case SDL_EVENT_KEY_UP:
        key_event(ev->key.scancode, 0);
        break;
    case SDL_EVENT_TEXT_INPUT: {
        const char *t = ev->text.text;
        Uint32 c;
        while ((c = SDL_StepUTF8(&t, NULL)) != 0)
            if (c >= 0x20 && c != 0x7F)
                qpush(HOST_EV_CHAR, 0, 1, (int)c);
        break;
    }
    case SDL_EVENT_MOUSE_MOTION:
        pointer_event(ev->motion.x, ev->motion.y, 0);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (ev->button.button == SDL_BUTTON_LEFT)
            pointer_event(ev->button.x, ev->button.y, 1);
        break;
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
        if (!s_pointer)
            SDL_HideCursor();
        break;
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
        SDL_ShowCursor();
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        qpush(HOST_EV_FOCUS, 0, 1, 0);
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        for (i = 0; i < SDL_SCANCODE_COUNT; i++)        /* keys held when focus leaves go up */
            if (s_down[i])
                key_event((SDL_Scancode)i, 0);
        qpush(HOST_EV_FOCUS, 0, 0, 0);
        break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
    case SDL_EVENT_QUIT:
        qpush(HOST_EV_CLOSE, 0, 0, 0);  /* the game ends its own loop */
        break;
    default:
        break;
    }
}

int host_poll_event(host_event *ev, uint32_t wait_ms)
{
    SDL_Event e;
    int first = 1;
    while (s_qh == s_qt) {
        int got;
        if (first && wait_ms)
            got = SDL_WaitEventTimeout(&e, wait_ms == 0xFFFFFFFFu ? -1 : (Sint32)wait_ms);
        else
            got = SDL_PollEvent(&e);
        first = 0;
        if (!got)
            break;
        translate(&e);
    }
    if (s_qh == s_qt)
        return 0;
    *ev = s_q[s_qh];
    s_qh = (s_qh + 1) % QMAX;
    return 1;
}

void host_message_box(const char *text, const char *caption)
{
    fprintf(stderr, "%s: %s\n", caption ? caption : s_app_title, text ? text : "");
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, caption ? caption : s_app_title, text ? text : "", s_win);
}

/* ---- audio out: an SDL audio stream pulling the platform's mixer ---- */
static SDL_AudioStream *s_out;
static host_audio_fn s_afn;
static void *s_auser;

static void SDLCALL pull(void *user, SDL_AudioStream *st, int want, int total)
{
    float buf[2 * 1024];
    (void)user;
    (void)total;
    while (want > 0) {
        int frames = (want + 7) / 8;
        if (frames > 1024)
            frames = 1024;
        s_afn(buf, frames, s_auser);
        SDL_PutAudioStreamData(st, buf, frames * 8);
        want -= frames * 8;
    }
}

static int s_audio_off;
void host_audio_enable(int on) { s_audio_off = !on; }

int host_audio_open(int rate, host_audio_fn fn, void *user)
{
    SDL_AudioSpec spec;
    if (s_out)
        return 1;
    if (s_audio_off)
        return 0;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "host: audio: %s\n", SDL_GetError());
        return 0;
    }
    spec.format = SDL_AUDIO_F32;
    spec.channels = 2;
    spec.freq = rate;
    s_afn = fn;
    s_auser = user;
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    s_out = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, pull, NULL);
    if (!s_out) {
        fprintf(stderr, "host: audio: %s\n", SDL_GetError());
        return 0;
    }
    SDL_ResumeAudioStreamDevice(s_out);
    return 1;
}

void host_audio_close(void)
{
    if (s_out) {
        SDL_DestroyAudioStream(s_out);
        s_out = NULL;
    }
}

/* ---- game controllers: SDL's (host/sdl/sdl_pads.c) ---- */
int host_pad_read(host_pad *o) { return sdl_pads_read(o); }
int host_pad_kind(char *name, int n) { return sdl_pads_kind(name, n); }
void host_pad_rumble(float heavy, float light) { sdl_pads_rumble(heavy, light); }
