/* os_int.h: what the files of platform/os share. The game sees only rr/rr_os.h. */
#ifndef RR_OS_INT_H
#define RR_OS_INT_H

#include <stdio.h>
#include "host/host.h"
#include "rr/rr_os.h"

/* ---- args.c: the command line and the environment ---- */
typedef struct OsArgs {
    int  frames;                /* --frames N, RR_FRAMES: leave after N frames; 0: play on */
    int  shot_frame;            /* --screenshot N FILE, RR_SCREENSHOT="N FILE": 0 none */
    char shot_file[1024];
    int  win_w, win_h;          /* --window WxH, RR_WINDOW; 0: as large as suits the display */
    char data[1024];            /* --data FILE, RR_DATA; empty: the usual places */
    int  fullscreen;            /* --fullscreen, RR_FULLSCREEN=1 */
    int  fast;                  /* --fast, RR_FAST=1: no waiting; every frame counts one sixtieth */
    int  headless;              /* --headless, RR_HEADLESS=1: no window, no sound */
    int  nopause;               /* --nopause, RR_NOPAUSE=1: play on without the focus */
    int  novsync;               /* RR_VSYNC=0 */
    float fov;                  /* --fov N, RR_FOV: in place of the setting for this run; 0: none */
} OsArgs;
extern OsArgs os_args;
/* 1: go on; 0: leave with *status (help was asked for, or an argument is wrong) */
int os_args_parse(int argc, char **argv, int *status);

/* ---- os.c: time, frames, the window's events ---- */
uint32_t os_input_clock(void);      /* ticks, with those of the controls' page, during which the game stands still */
void os_time_init(void);
void os_events(uint32_t wait_ms);   /* takes what the window has, waiting up to wait_ms */
int  os_focused(void);

/* ---- main.c ---- */
void os_shutdown(void);             /* sound, drawing and window closed */
int  os_shot_due(void);             /* --screenshot wants the tick just drawn */
void os_stats_print(void);          /* RR_STATS=1 */
void os_after_tick(void);           /* --screenshot and --frames */

/* ---- view.c: the window's view, and settings.cfg ---- */
void os_view_init(void);            /* reads the settings */
int  os_view_fullscreen(void);      /* the setting: the window opens so */
void os_view_update(void);          /* between ticks: rr_view follows the window and the setting */
void os_view_fov_step(int dir);     /* 1 wider, -1 narrower, 0 the original's */
float os_view_fov(void);            /* a multiple of the original's */
void os_view_save(void);            /* writes what the player has changed */

/* ---- input.c ---- */
void os_input_init(void);           /* reads keys.cfg, writes one when there is none */
void os_input_key(int vk, int down);
void os_input_char(int ch);
void os_input_focus_lost(void);
void os_input_frame(void);          /* the state for the tick that begins */

/* ---- touch.c: fingers ---- */
void os_touch_event(const host_event *e);
void os_touch_reset(void);          /* all fingers are off */
void os_touch_frame(void);          /* once a tick, before the pad is read */
/* what the fingers hold down this tick: OS_PAD_*, and the steering, -1 to 1 */
uint32_t os_touch_buttons(float *steer);
void os_touch_draw(GfxList *l);     /* the wheel, pedals and buttons, over the game's picture */
int  os_touch_screen(void);         /* there is one, or RR_TOUCH stands for it */
void os_touch_begin(void);          /* touch is what plays until something else is used */
void os_touch_leave(void);          /* a controller or key was used */
int  os_touch_controls(void);       /* three fingers asked for the page of the controls */
void os_touch_keyboard(int on);     /* the phone's own keyboard */
int  os_touch_typing(void);         /* it is up */
void os_touch_escape(void);         /* the phone's back, outside the dialogs */
void os_touch_safe_area(float edge[4]);     /* host_safe_area: left, top, right, bottom */
void os_touch_foot(float *x, float *k, float *y);     /* rr_view_foot, for the pedals */
float os_touch_points(float n);      /* n points in game pixels */
void os_touch_hints(GfxList *l, const char *text, float y);     /* os_ui_hints as buttons to tap */
void os_pad_drive_buttons(uint32_t *gas, uint32_t *brake);      /* os_pad_set_drive_buttons' */

/* What the dialogs hear: the buttons that went down this frame, directions again while held. */
enum { OS_UI_CONFIRM = 1 << 16, OS_UI_CANCEL = 1 << 17 };   /* Enter and Escape */
uint32_t os_ui_pressed(void);           /* OS_PAD_* of keyboard and controller, and OS_UI_* */
uint32_t os_ui_pressed_typing(void);    /* the same with the letters of the keyboard left out */
int  os_ui_char(void);                  /* the next character typed, 0: none */
int  os_ui_tap(float *x, float *y);     /* a finger tapped there, and is done with; the game hears no taps meanwhile */
void os_ui_flush(void);                 /* a dialog opens: what was pressed before is not for it */

/* What is assigned, for the page of the controls: act is 0 .. os_bind_count() - 1. */
int  os_bind_count(void);
const char *os_bind_name(int act);      /* as keys.cfg has it */
void os_bind_label(int act, int is_pad, char *buf, size_t n);   /* "X, Space"; "-": nothing */
void os_bind_set(int act, int is_pad, int code);    /* a vk or a controller's button, taken from any other; 0: none */
void os_bind_defaults(void);
void os_bind_save(void);                /* to keys.cfg */
int  os_ui_raw_key(void);               /* the key that went down this frame, 0: none */
unsigned os_ui_raw_pad(void);           /* the controller's buttons that did */
int  os_pad_banner(char *buf, size_t n);    /* a controller came or went a moment ago: its name */

/* ---- dialog.c ---- */
enum { OS_DLG_FREE, OS_DLG_MSG, OS_DLG_TEXT, OS_DLG_SAVE };
int  os_dialog_open(void);              /* one is up and hears the pad */
/* the common course of a dialog: kind is one of the above */
int  os_dialog_begin(int kind, int visible);
int  os_dialog_status(int kind);
int  os_dialog_shutdown(int kind);
void os_dialog_finish(int kind);        /* the player is done with it */
int  os_dialog_running(int kind);       /* open to updates */
int  os_dialog_shown(int kind);         /* and on the screen */
int  os_dialog_lang(int language);      /* 0 English, 1 French, 2 Spanish, 3 German, 4 Italian */
void os_msg_draw(GfxList *l);
void os_text_draw(GfxList *l);
void os_save_draw(GfxList *l);

/* ---- controls.c: the page of the controls, F1 or both sticks pressed in ---- */
int  os_controls_due(void);             /* asked for this tick */
int  os_controls_open(void);
void os_controls_begin(void);
void os_controls_step(void);            /* a tick of it */
void os_controls_draw(GfxList *l);

/* ---- overlay.c ---- */
void  os_ui_begin(GfxList *l);          /* the state everything here is drawn with */
/* os_ui_width and os_ui_text are in rr_os.h */
void  os_ui_center(GfxList *l, float x, float y, float size, GfxColor c, const char *text);
/* one line centred on x as the race's display writes: wide, leaning, pale and thick, in a glow */
void  os_ui_neon(GfxList *l, float x, float y, float size, GfxColor core, GfxColor glow, const char *text);
/* the text in lines no wider than width; returns their number (out: \n between them) */
int   os_ui_wrap(const char *text, float width, float size, char *out, size_t cap);
void  os_ui_rect(GfxList *l, float x, float y, float w, float h, GfxColor c);
void  os_ui_panel(GfxList *l, float x, float y, float w, float h);
/* the line at the screen's foot that says what the buttons do; or below a panel that ends there */
void  os_ui_hints(GfxList *l, const char *text);
void  os_ui_hints_below(GfxList *l, const char *text, float y);
/* In an upright window dialogs are this much larger, 1 elsewhere: their page is then 480 / that wide, about the same
   middle. os_ui_page draws so from there on, os_ui_on_page brings a tap to the page. */
float os_ui_page_scale(void);
void  os_ui_page(GfxList *l, float k, float mid_y);
void  os_ui_on_page(float k, float mid_y, float *x, float *y);

/* ---- net.c ---- */
int  os_net_busy(void);                 /* others play with this one: the game must not stand still */

/* ---- png.c ---- */
int  os_png_write(const char *path, const uint32_t *rgba, int w, int h);

/* UTF-8: the next character, *s moved behind it; 0 at the end */
uint32_t os_utf8_next(const char **s);
int      os_utf8_put(char *out, uint32_t c);    /* the bytes written, 1..4 */

#endif
