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
uint32_t os_input_clock(void);      /* ticks, with those of the pause menu, during which the game stands still */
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
int  os_view_fps(void);             /* the setting: pictures a second are shown */
void os_view_set_fps(int on);
int  os_view_vibration(void);       /* the setting: what os_rumble says is felt */
void os_view_set_vibration(int on);
int  os_fps(void);                  /* pictures shown in the last second (os.c) */
void os_view_save(void);            /* writes what the player has changed */

/* ---- input.c ---- */
void os_input_init(void);           /* reads keys.cfg, writes one when there is none */
void os_input_key(int vk, int down);
void os_input_char(int ch);
void os_input_focus_lost(void);
void os_input_frame(void);          /* the state for the tick that begins */
int  os_input_device(void);         /* used last: 1 a controller, 0 the keyboard, 2 the screen; -1: nothing yet */
int  os_input_has_pad(void);        /* a controller is connected */

/* ---- rumble.c: the motors ---- */
void os_rumble_frame(void);         /* once a tick, of the pause menu too: what the game has said goes to them */
void os_rumble_stop(void);          /* still at once: no tick follows for a while */
void os_rumble_sample(void);        /* a short one, to feel that it is on */
int  os_rumble_can(void);           /* there may be a motor: a controller, or a phone that has one */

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
int  os_touch_controls(void);       /* three fingers asked for the pause menu */
void os_touch_keyboard(int on);     /* the phone's own keyboard */
int  os_touch_typing(void);         /* it is up */
void os_touch_escape(void);         /* the phone's back, outside the dialogs */
void os_touch_safe_area(float edge[4]);     /* host_safe_area: left, top, right, bottom */
void os_touch_foot(float *x, float *k, float *y);     /* rr_view_foot, for the pedals */
float os_touch_scale(void);          /* pixels in a point, on a computer's display too */
float os_touch_points(float n);      /* n points in game pixels */
void os_touch_hints(GfxList *l, const char *text, float y);     /* os_ui_hints as buttons to tap */
void os_pad_drive_buttons(uint32_t *gas, uint32_t *brake);      /* os_pad_set_drive_buttons' */
void os_touch_drive_buttons(uint32_t b[4]);     /* os_touch_set_drive_buttons': nitrous, view, gear up, gear down */
int  os_touch_in_race(void);        /* the player drives (os_touch_driving), with fingers or without */

/* What the dialogs hear: the buttons that went down this frame, directions again while held. */
enum { OS_UI_CONFIRM = 1 << 16, OS_UI_CANCEL = 1 << 17 };   /* Enter and Escape */
uint32_t os_ui_pressed(void);           /* OS_PAD_* of keyboard and controller, and OS_UI_* */
uint32_t os_ui_pressed_typing(void);    /* the same with the letters of the keyboard left out */
int  os_ui_char(void);                  /* the next character typed, 0: none */
int  os_ui_tap(float *x, float *y);     /* a finger tapped there, and is done with; the game hears no taps meanwhile */
void os_ui_flush(void);                 /* a dialog opens: what was pressed before is not for it */

/* What the player does, which is what keys and buttons are assigned to: while driving, and in the menus. */
enum {
    OS_ACT_ACCELERATE, OS_ACT_BRAKE, OS_ACT_STEER_LEFT, OS_ACT_STEER_RIGHT, OS_ACT_NITROUS, OS_ACT_SHIFT_UP,
    OS_ACT_SHIFT_DOWN, OS_ACT_VIEW, OS_ACT_DISPLAY, OS_ACT_PAUSE,
    OS_ACT_FOV_NARROW, OS_ACT_FOV_WIDE, OS_ACT_FOV_RESET,       /* the port's own: the field of view, in both */
    OS_ACT_UP, OS_ACT_DOWN, OS_ACT_LEFT, OS_ACT_RIGHT, OS_ACT_CONFIRM, OS_ACT_BACK, OS_ACT_START, OS_ACT_COLOUR,
    OS_ACT_TEXT_BACK, OS_ACT_TEXT_ON, OS_ACT_SHUFFLE, OS_ACT_REPEAT,
    OS_ACTS
};
void os_bind_label(int act, int is_pad, char *buf, size_t n);   /* "A  RT", the first two; empty: nothing */
/* A vk or a controller's button in place of those it had. Where something else has it that counts at the same time, the
   two change places. 0: it cannot be assigned. */
int  os_bind_set(int act, int is_pad, int code);
void os_bind_defaults(void);
void os_bind_save(void);                /* to keys.cfg */
int  os_ui_raw_key(void);               /* the key that went down this frame, 0: none */
unsigned os_ui_raw_pad(void);           /* the controller's buttons that did */
int  os_pad_banner(char *buf, size_t n);    /* a controller came or went a moment ago: its name */

/* ---- dialog.c ---- */
enum { OS_DLG_FREE, OS_DLG_MSG, OS_DLG_TEXT, OS_DLG_SAVE };
int  os_dialog_open(void);              /* one is up and hears the pad */
int  os_dialog_busy(void);              /* one is under way, shown or not: a save by itself too */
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

/* ---- pause.c: the pause menu: Escape, F1, both sticks pressed in, three fingers ---- */
int  os_menu_due(void);                 /* asked for this tick */
int  os_menu_open(void);
void os_menu_begin(void);
void os_menu_step(void);                /* a tick of it */
void os_menu_draw(GfxList *l);
void os_menu_mouse(float x, float y, int click);        /* the pointer, 0 to 1 across the picture and down it */
int  os_title_shown(void);              /* the game is at its title (os_title_here) */
void os_title_request(void);            /* it is to go there (os_title_requested) */
int  os_race_shown(void);               /* there is a race that can be left (os_race_here) */
void os_race_request(int way);          /* OS_RACE_RESTART or OS_RACE_QUIT (os_race_take) */

/* ---- overlay.c ---- */
void  os_ui_begin(GfxList *l);          /* the state everything here is drawn with */
/* os_ui_width and os_ui_text are in rr_os.h */
void  os_ui_center(GfxList *l, float x, float y, float size, GfxColor c, const char *text);
/* one line centred on x as the race's display writes: wide, leaning, pale and thick, in a glow */
float os_ui_neon_width(const char *text, float size);
void  os_ui_neon(GfxList *l, float x, float y, float size, GfxColor core, GfxColor glow, const char *text);
/* the text in lines no wider than width; returns their number (out: \n between them) */
int   os_ui_wrap(const char *text, float width, float size, char *out, size_t cap);
void  os_ui_rect(GfxList *l, float x, float y, float w, float h, GfxColor c);
void  os_ui_panel(GfxList *l, float x, float y, float w, float h);
/* the line at the screen's foot that says what the buttons do; or below a panel that ends there */
void  os_ui_hints(GfxList *l, const char *text);
void  os_ui_hints_below(GfxList *l, const char *text, float y);
/* such a line by itself, from x, y on; returns its width. draw 0: only that */
float os_ui_hint_line(GfxList *l, float x, float y, float size, const char *text, int draw);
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
