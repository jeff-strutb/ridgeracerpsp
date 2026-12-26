/* host.h: what each operating system supplies under the platform layer.
 *
 * platform/os, platform/audio and the renderers are written once, on top of this small interface;
 * each OS implements only this:
 *
 *   host/posix    time, threads, files, network (macOS, Linux)
 *   host/win32    the same on Windows
 *   host/macos    a Cocoa window and input, Core Audio, GameController pads
 *   host/windows  a Win32 window and input, WASAPI
 *   host/linux    a window, input and audio over SDL 3
 *   host/ios      an iPhone's or iPad's screen, touch, RemoteIO, GameController pads
 *   host/android  an activity's surface, touch, AAudio, controllers
 *   host/sdl      game controllers through SDL 3 (host/windows, host/linux)
 *   host/null     no window, input or audio device: runs without a screen
 *
 * Paths and texts are UTF-8 everywhere.
 *
 * Environment: RR_SAVEDIR (saves and settings), RR_RESDIR (the program's own files),
 * RR_NOACTIVATE=1 (macOS: the window opens without taking the focus).
 */
#ifndef RR_HOST_H
#define RR_HOST_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* 1: a phone or tablet. The system starts the app and owns its screen, the host runs os_main on a thread of its
   own, and fingers can play. */
#if defined(__ANDROID__)
#define HOST_MOBILE 1
#elif defined(__APPLE__)
#include <TargetConditionals.h>
#define HOST_MOBILE TARGET_OS_IPHONE
#else
#define HOST_MOBILE 0
#endif

/* ---- process ---- */
/* the program (platform/os/main.c): main calls it, and on a phone the host does. What it returns is the exit status. */
int  os_main(int argc, char **argv);
/* the program's name, before host_init: dir names the save folder, title the menus and dialogs */
void host_set_app_name(const char *dir, const char *title);
/* folders made, the window system started */
void host_init(int argc, char **argv);
void host_shutdown(void);

/* ---- time ---- */
uint64_t host_ticks_ns(void);           /* monotonic, arbitrary origin */
void     host_sleep_ns(uint64_t ns);
void     host_sleep_ms(uint32_t ms);

/* ---- threads and synchronisation ---- */
typedef struct host_mutex  host_mutex;  /* recursive */
typedef struct host_cond   host_cond;
typedef struct host_thread host_thread;

host_mutex  *host_mutex_new(void);
void         host_mutex_lock(host_mutex *m);
void         host_mutex_unlock(host_mutex *m);
void         host_mutex_free(host_mutex *m);
host_cond   *host_cond_new(void);
/* 0 when signalled, 1 on timeout; timeout_ms 0xFFFFFFFF waits for ever */
int          host_cond_wait(host_cond *c, host_mutex *m, uint32_t timeout_ms);
void         host_cond_broadcast(host_cond *c);
void         host_cond_free(host_cond *c);
host_thread *host_thread_start(void *(*fn)(void *), void *arg);
void         host_thread_join(host_thread *t);  /* waits for its end and frees it */
/* the calling thread keeps time for the game: ask the OS to wake it on time */
void         host_thread_interactive(void);

/* ---- files ---- */
typedef struct host_dir host_dir;
host_dir   *host_dir_open(const char *path);
/* the next entry's name, NULL at the end; *is_dir and *size describe it */
const char *host_dir_next(host_dir *d, int *is_dir, uint64_t *size);
void        host_dir_close(host_dir *d);
int         host_mkdir(const char *path);       /* and the folders above it; 1 when it is there */
int         host_remove(const char *path);      /* a file, or a folder that is empty */
FILE       *host_fopen(const char *path, const char *mode);
/* the whole file at once: written beside its place, flushed to the disk and renamed over it, so a
   crash leaves the old file or the new one. 1 done, 0 failed, -1 no room */
int         host_write_file(const char *path, const void *data, size_t n);
int64_t     host_free_bytes(const char *path);  /* on the disk that holds path; -1 unknown */
const char *host_save_dir(void);        /* the player's saves and settings */
const char *host_resource_dir(void);    /* the program's own files: a macOS app's Resources, else
                                           the executable's folder */

/* ---- the player's settings of the machine ---- */
const char *host_locale(void);          /* the first language, as "en-GB" or "fr_FR" */
const char *host_user_name(void);

/* ---- window and input ---- */
enum {
    HOST_EV_NONE,
    HOST_EV_KEY,        /* vk (a Win32 virtual key), down */
    HOST_EV_CHAR,       /* ch: a character typed, Unicode; 8 backspace, 13 return, 27 escape */
    HOST_EV_FOCUS,      /* down: 1 gained, 0 lost */
    HOST_EV_CLOSE,
    HOST_EV_TOUCH,      /* id, phase, x, y: a finger on the screen */
    HOST_EV_MOUSE       /* x, y: the pointer moved there; down 1: its main button went down */
};
typedef struct host_event {
    int type;
    int vk, down, ch;
    int id, phase;      /* id: the same from a finger's landing until it is lifted; HOST_TOUCH_* */
    float x, y;         /* across the drawing area, 0 to 1 from its top left */
} host_event;
enum { HOST_TOUCH_DOWN, HOST_TOUCH_MOVE, HOST_TOUCH_UP, HOST_TOUCH_CANCEL };

/* A window with a drawing area of width x height (points on macOS; made to fit the display). The player
   gives it any size and shape. */
int  host_window_open(int width, int height, int fullscreen, const char *title);
void host_window_close(void);
int  host_window_visible(void);         /* 1 while any of it can be seen */
void host_window_fullscreen(int on);    /* also the player's: Alt+Enter, F11, the View menu */
int  host_window_is_fullscreen(void);
/* The pointer is hidden over the picture in full screen; 1: something there can be pointed at, and it is not. */
void host_window_pointer(int show);
/* the refresh rate of the display the window is on now, its highest when it varies; 0 unknown */
double host_display_hz(void);
/* the next event, waiting up to wait_ms for one; 1 when *ev was filled. On a phone it hands on HOST_EV_FOCUS lost
   when the app leaves the front, and then does not return while the app is in the background: nothing is drawn or
   played there. */
int  host_poll_event(host_event *ev, uint32_t wait_ms);
void host_message_box(const char *text, const char *caption);
/* what a renderer draws into: the window's HWND on Windows, its CAMetalLayer on macOS, its
   SDL_Window on Linux; NULL without a window */
void *host_window_handle(void);
/* the drawing area in the display's own pixels, high-density displays too, the layer kept to it on
   macOS (0 x 0 without a window) */
void host_window_pixels(int *w, int *h);
/* pixels in a point: 1/160 inch or near it on a phone, the size of what a finger aims at; on a computer the unit its
   desktop is laid out in. 1 without a window */
float host_window_scale(void);
#if HOST_MOBILE
/* how much of each edge of the drawing area, in its pixels, a finger or the eye cannot use: the camera's housing,
   round corners, the system's own bars. The picture goes under them, what must be read or touched does not. */
void host_safe_area(float *left, float *top, float *right, float *bottom);
/* The phone's own keyboard comes up (1) or goes (0). What is typed comes as HOST_EV_CHAR, its return as 13, its delete
   as 8; put away by the player, it sends 27. host_safe_area's bottom covers it while it is up. */
void host_text_input(int on);
/* a short tap of the phone's own motor under a finger, where it has one */
void host_touch_feedback(void);
/* host_pad_rumble with the phone's own motor in place of a controller's; and whether it has one */
void host_phone_rumble(float heavy, float light);
int  host_phone_can_rumble(void);
#endif

#ifdef __ANDROID__
/* rrdata.bin inside the package, stored as it is: a descriptor, and where in it the file lies. -1: none */
int host_data_open(int64_t *offset, int64_t *size);
/* The surface comes and goes with the app. The renderer holds the window (an ANativeWindow) while it has a VkSurfaceKHR
   on it: take gives it or NULL; the host keeps the window alive until give is called. A renderer that finds
   host_window_handle different from what it holds lets go of its surface first. */
void *host_window_take(void);
void  host_window_give(void);
/* let_go is called when the window is about to go, on the thread that calls host_poll_event */
void  host_window_on_lost(void (*let_go)(void));
#elif defined(__linux__)
/* Vulkan on SDL's window: the instance extensions it needs, and a VkSurfaceKHR for window
   (host_window_handle) in instance into *surface. 1 when done. */
int host_linux_vk_extensions(const char *const **names, uint32_t *n);
int host_linux_vk_surface(void *window, void *instance, void *surface);
#endif
#ifdef _WIN32
void *host_win32_instance(void);        /* the module, for a renderer's surface */
#endif

/* ---- audio out ---- */
/* the mixer callback fills frames of interleaved stereo float, on the host's audio thread */
typedef void (*host_audio_fn)(float *lr, int frames, void *user);
int  host_audio_open(int rate, host_audio_fn fn, void *user);
void host_audio_close(void);
/* 0: host_audio_open finds no device (a run without sound) */
void host_audio_enable(int on);

/* ---- game controllers ---- */
/* the game controller used last (the first connected until one is used), its buttons named by place as an Xbox
 * pad's:
 *   lx, ly, rx, ry   the sticks, -1..1, y positive downward
 *   lt, rt           the triggers, 0..1 */
enum {
    HOST_PAD_A = 1 << 0, HOST_PAD_B = 1 << 1, HOST_PAD_X = 1 << 2, HOST_PAD_Y = 1 << 3,
    HOST_PAD_LB = 1 << 4, HOST_PAD_RB = 1 << 5, HOST_PAD_VIEW = 1 << 6, HOST_PAD_MENU = 1 << 7,
    HOST_PAD_L3 = 1 << 8, HOST_PAD_R3 = 1 << 9,
    HOST_PAD_LT = 1 << 10, HOST_PAD_RT = 1 << 11,       /* the triggers, past a third */
    HOST_PAD_UP = 1 << 12, HOST_PAD_RIGHT = 1 << 13, HOST_PAD_DOWN = 1 << 14, HOST_PAD_LEFT = 1 << 15
};
typedef struct host_pad {
    float    lx, ly, rx, ry, lt, rt;
    unsigned buttons;
} host_pad;
int host_pad_read(host_pad *p);         /* 0 when none is connected (*p reads centred) */
/* that controller's name, as its maker gives it, and what is printed on its buttons */
enum { HOST_PADS_NONE, HOST_PADS_XBOX, HOST_PADS_PLAYSTATION, HOST_PADS_NINTENDO };
int host_pad_kind(char *name, int n);   /* HOST_PADS_... */
/* The motors of the controller that plays, the heavy one and the light one, 0 to 1 each, where it has them. They run on
   until told otherwise, but where the system wants an end, no longer than HOST_RUMBLE_MS. */
enum { HOST_RUMBLE_MS = 800 };
void host_pad_rumble(float heavy, float light);
/* 1: a button is down, or a stick or trigger is moved on purpose, not only off its centre */
static inline int host_pad_in_use(const host_pad *p)
{
    return p->buttons || p->lx > 0.5f || p->lx < -0.5f || p->ly > 0.5f || p->ly < -0.5f || p->rx > 0.5f ||
           p->rx < -0.5f || p->ry > 0.5f || p->ry < -0.5f;
}

/* ---- network: IPv4 UDP ---- */
typedef struct host_addr {
    uint32_t ip;                        /* host byte order */
    uint16_t port;
} host_addr;
typedef struct host_sock host_sock;
/* a datagram socket on port (0: any free one); group != 0 also joins that multicast group, with
   the port shared among the programs of this machine */
host_sock *host_udp_open(uint16_t port, uint32_t group);
uint16_t   host_udp_port(host_sock *s);         /* the port it was given */
int        host_udp_send(host_sock *s, const host_addr *to, const void *p, int n);
/* one datagram into p: its size, or -1 when none arrives within wait_ms */
int        host_udp_recv(host_sock *s, host_addr *from, void *p, int cap, uint32_t wait_ms);
void       host_udp_close(host_sock *s);
#if HOST_MOBILE
int        host_udp_neighbours(void);           /* 1: on a network that can have others on it, not only the mobile one */

/* ---- phones near each other, by Bluetooth or directly by Wi-Fi, without a network (host/near) ----
   One is the host and the others look for it: every one in reach is linked to it by itself. A link carries datagrams
   and has a number, never 0; one by Wi-Fi has bit 23 set. On Android the direct Wi-Fi is a small network that the host
   makes: whoever is in it is reached by UDP, not by a link. */
enum { HOST_NEAR_MAX = 1400, HOST_NEAR_ALL = 0 };
enum {
    HOST_NEAR_OFF,                      /* the links go too, a moment later */
    HOST_NEAR_HOST,                     /* can be found */
    HOST_NEAR_SEARCH,                   /* finds hosts and links to them */
    HOST_NEAR_KEEP                      /* neither: the links there are stay, and the radio has nothing else to do */
};
/* The first time, the system asks the player for permission. Without it there is never a link. */
void       host_near_set(int mode);
/* to a link or to all: n, or -1 when there is none, or no room for a large one now */
/* Android's network from phone to phone: rr_os.h, os_net_direct_... */
int        host_direct_wanted(void);
int        host_direct_invite(void *p, int cap);
void       host_direct_join(const void *p, int n);
int        host_near_send(uint32_t to, const void *p, int n);
int        host_near_recv(uint32_t *from, void *p, int cap);    /* its size, or -1: none waits */
#endif

#endif
