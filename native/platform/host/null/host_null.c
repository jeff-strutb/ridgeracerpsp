/* host_null.c: a host with no window, no input and no audio device. The game runs as it would on
 * screen; nothing is shown and nothing is pressed. host/posix or host/win32 is under it. */
#include <stdlib.h>
#include <string.h>

#include "host/host.h"

static char s_save[1024];
static const char *s_app_dir = "Ridge Racer";

void host_set_app_name(const char *dir, const char *title)
{
    (void)title;
    if (dir)
        s_app_dir = dir;
}

void host_init(int argc, char **argv)
{
    const char *e = getenv("RR_SAVEDIR");
    (void)argc;
    (void)argv;
    if (e && e[0])
        snprintf(s_save, sizeof s_save, "%s", e);
    else
        snprintf(s_save, sizeof s_save, "%s save", s_app_dir);
    host_mkdir(s_save);
}

void host_shutdown(void) {}

const char *host_save_dir(void) { return s_save; }

const char *host_resource_dir(void)
{
    const char *e = getenv("RR_RESDIR");
    return e && e[0] ? e : ".";
}

const char *host_locale(void)
{
    const char *e = getenv("LANG");
    return e && e[0] ? e : "en_US";
}

int host_window_open(int width, int height, int fullscreen, const char *title)
{
    (void)width;
    (void)height;
    (void)fullscreen;
    (void)title;
    return 1;
}

void   host_window_close(void) {}
int    host_window_visible(void) { return 0; }
void   host_window_fullscreen(int on) { (void)on; }
int    host_window_is_fullscreen(void) { return 0; }
void   host_window_pointer(int show) { (void)show; }
double host_display_hz(void) { return 0.0; }
void  *host_window_handle(void) { return NULL; }
void   host_window_pixels(int *w, int *h) { *w = *h = 0; }
float  host_window_scale(void) { return 1.0f; }

#if defined(__linux__) && !defined(__ANDROID__)
int host_linux_vk_extensions(const char *const **names, uint32_t *n)
{
    *names = NULL;
    *n = 0;
    return 0;
}

int host_linux_vk_surface(void *window, void *instance, void *surface)
{
    (void)window;
    (void)instance;
    (void)surface;
    return 0;
}
#endif
#ifdef _WIN32
void *host_win32_instance(void) { return NULL; }
#endif

int host_poll_event(host_event *ev, uint32_t wait_ms)
{
    (void)ev;
    if (wait_ms && wait_ms != 0xFFFFFFFFu)
        host_sleep_ms(wait_ms);
    return 0;
}

void host_message_box(const char *text, const char *caption)
{
    fprintf(stderr, "%s: %s\n", caption ? caption : "", text ? text : "");
}

int host_audio_open(int rate, host_audio_fn fn, void *user)
{
    (void)rate;
    (void)fn;
    (void)user;
    return 0;
}

void host_audio_close(void) {}
void host_audio_enable(int on) { (void)on; }

int host_pad_kind(char *name, int n)
{
    if (n > 0)
        name[0] = 0;
    return HOST_PADS_NONE;
}

void host_pad_rumble(float heavy, float light)
{
    (void)heavy;
    (void)light;
}

int host_pad_read(host_pad *p)
{
    memset(p, 0, sizeof *p);
    return 0;
}
