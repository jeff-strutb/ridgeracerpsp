/* rr_os.h: what the game asks of the system, as native services: time and the frame's pace, the
 * pad, the player's settings, saves, the system's dialogs, and play with other machines nearby.
 *
 * Everything here belongs to the game's thread unless it says otherwise, and nothing waits except
 * os_frame_wait and os_sleep_us. Each tick of the game ends like this:
 *
 *     os_present();        the dialogs over the picture, then gfx_submit
 *     os_frame_wait();     shows pictures until the next sixtieth is due (sceDisplayWaitVblankStart)
 *
 * and its main loop runs until it ends by itself or os_quit_requested() says so.
 */
#ifndef RR_OS_H
#define RR_OS_H

#include "rr/rr_types.h"
#include "rr/rr_gfx.h"

/* The game's entry, from src/system/main.cpp: returns when the game has ended. platform/os/main.c
   calls it with the window, the drawing, the sound and the data ready. */
int rr_main(void);

/* ============================================================================================
   Time and frames
   ============================================================================================ */

/* Microseconds since the program started; stands still while the game is paused. The low word is
   what sceKernelGetSystemTimeLow gave. */
uint64_t os_time_us(void);
uint32_t os_time_low(void);
/* Microseconds since the year 1, UTC (sceRtcGetCurrentTick). */
uint64_t os_rtc_tick(void);
/* Waits, and keeps the window, the pad and the network alive meanwhile: the game's loops that wait
   for a network event with sceKernelDelayThread end through this. */
void os_sleep_us(uint32_t us);

/* The end of a tick's drawing. */
void os_present(void);
/* Until the next tick: shows pictures at the display's refresh rate (gfx_present), sixty ticks a second
   whatever that is; then reads the window's events, the pad and the network, and brings rr_view up to
   date. When the game or the display was too slow it returns at once, without a picture, until the
   ticks have caught up: the game itself never has to skip or repeat a step. */
void os_frame_wait(void);
uint32_t os_frame_count(void);          /* ticks begun since the start */
/* The PSP's display has 286 lines in a frame, 272 of them the picture. A tick is one frame, and is never
   seen to take longer. */
enum { OS_LINES = 286 };
int  os_line(void);                     /* sceDisplayGetCurrentHcount: 0 .. 285 */
int  os_line_total(void);               /* sceDisplayGetAccumulatedHcount: lines since the start */
/* Time spent since the last tick is not made up for: after a long load. */
void os_frame_resync(void);

/* The player closed the window or left through the menu (the exit callback of the PSP's HOME menu).
   The main loop ends when this turns 1. From then on os_frame_wait does not wait, and the program
   leaves by itself when the game has not ended after three seconds. */
int  os_quit_requested(void);
void os_request_quit(void);
/* The pause menu's way back to the title. The game says each tick whether it is there, and goes there once
   os_title_requested says 1 (never while a dialog or a save is under way), and then says so with os_title_done. */
void os_title_here(int yes);
int  os_title_requested(void);
void os_title_done(void);
/* The pause menu's other ways out of a race: from its start again, or to the end of it. The game says each tick whether there
   is a race that can be left, and takes what was chosen, once. */
enum { OS_RACE_GO_ON, OS_RACE_RESTART, OS_RACE_QUIT };
void os_race_here(int yes);
int  os_race_take(void);
/* 1 in the tick in which the pause menu was asked for and did not open, because the game plays with other machines. The
   game has a menu of its own then. */
int  os_menu_refused(void);
/* 1 while the game stands still because its window has lost the focus. os_frame_wait does not
   return meanwhile, so the game itself never sees it. */
int  os_paused(void);

/* A number that differs with every start, for a seed that is taken only once. */
uint32_t os_random_seed(void);

/* ============================================================================================
   The pad
   ============================================================================================ */

enum {
    OS_PAD_SELECT = 0x0001, OS_PAD_START = 0x0008,
    OS_PAD_UP = 0x0010, OS_PAD_RIGHT = 0x0020, OS_PAD_DOWN = 0x0040, OS_PAD_LEFT = 0x0080,
    OS_PAD_L = 0x0100, OS_PAD_R = 0x0200,
    OS_PAD_TRIANGLE = 0x1000, OS_PAD_CIRCLE = 0x2000, OS_PAD_CROSS = 0x4000, OS_PAD_SQUARE = 0x8000
};

/* As sceCtrlReadBufferPositive filled it: the keyboard and the first controller together. */
typedef struct OsPad {
    uint32_t time;              /* os_time_low of the reading */
    uint32_t buttons;           /* OS_PAD_* */
    uint8_t  lx, ly;            /* 0 left or up .. 128 centre .. 255 right or down */
    uint8_t  pad[6];
} OsPad;
/* The state at this tick's start: read once per tick. While one of the system's dialogs is up, and until the buttons
   that closed it are let go, it reads as untouched. */
void os_pad_read(OsPad *p);

/* The buttons the controller's right and left trigger press: whatever the player's button layout
   has for gas and brake (OS_PAD_CROSS and OS_PAD_SQUARE at first). */
void os_pad_set_drive_buttons(uint32_t gas, uint32_t brake);
/* Where on the stick's way, 0 to 1, the game's own dead zone ends and its steering is full: a controller's
   stick, which needs far less of one than the PSP's, begins at the one and has the other near its end. */
void os_pad_set_stick_range(float from, float to);

/* What the player's car does to the hands, 0 to 1: the controller's heavy motor and its light one, or a phone's own
   while fingers play. Said each tick; not said for a tick, they stand still. */
void os_rumble(float heavy, float light);

/* ============================================================================================
   Fingers on the screen (phones and tablets; elsewhere nothing ever comes)
   ============================================================================================ */

/* 1: the screen was touched last, not a controller or keyboard */
int  os_touch_active(void);
/* The race says each tick whether the player drives: then the fingers steer and hold pedals. Not said for a tick:
   they tap and swipe. manual: with gears to change. */
void os_touch_driving(int manual);
/* beside it: the three nitrous bottles, 0 to 100, for the boost's button */
void os_touch_nitrous(const float level[3]);
/* The race has something at the middle of the upper edge, down to y of its 272 (each tick): pause and view go below. */
void os_touch_below(float y);
/* A tap that no one has taken yet this tick, in the game's 480 x 272 (rr_view.h: also beyond its edges); 1 when there
   is one. Whoever knows what lies there takes it and acts. One that nobody takes presses OS_PAD_CROSS. */
int  os_touch_tap(float *x, float *y);
void os_touch_take(void);
/* Presses buttons for the next tick, as if on the pad. Presses given together or one after the other are played one a
   tick, with a tick between them. */
void os_touch_press(uint32_t buttons);
/* This screen can go back (called each tick it can), and this button does it there: while touch is in use there is a
   round button with an arrow in the lower right corner that presses it. Never while the player drives. */
void os_touch_back(uint32_t button);
/* What a phone's own back presses on a screen of the race that shows no such button (called each tick). It is START
   while the player drives anyway, and circle where nothing is said. */
void os_touch_escape_is(uint32_t button);
/* A text on the screen now names this button (called each tick it is drawn). Where that is START and nothing else, a
   tap that nobody takes is START instead of cross. */
void os_touch_named(uint32_t button);
/* The same for a text that is a button itself, drawn there in the game's 480 x 272: a tap on it presses that. */
void os_touch_box(uint32_t button, float x0, float y0, float x1, float y1);
/* What is chosen takes up and down as a value (called each tick): it goes up with the finger, where a list's content
   would follow it. */
void os_touch_value_row(void);
/* The page is of settings that take left and right as values (called each tick): these go with the finger too. */
void os_touch_value_across(void);
/* A swipe steers something (called each tick): every direction is the finger's own, and counts while it moves. */
void os_touch_swipe_steers(void);
/* The buttons that the game's layout has for the nitrous, the view and the gears: what the touch controls press for
   them, beside those of os_pad_set_drive_buttons. */
void os_touch_set_drive_buttons(uint32_t nitro, uint32_t view, uint32_t gear_up, uint32_t gear_down);

/* ============================================================================================
   The player's settings of the machine
   ============================================================================================ */

enum { OS_LANG_JAPANESE, OS_LANG_ENGLISH, OS_LANG_FRENCH, OS_LANG_SPANISH, OS_LANG_GERMAN,
       OS_LANG_ITALIAN, OS_LANG_DUTCH, OS_LANG_PORTUGUESE, OS_LANG_RUSSIAN, OS_LANG_KOREAN,
       OS_LANG_CHINESE_T, OS_LANG_CHINESE_S };
int os_language(void);                  /* system parameter 8, from the system's own language */
const char *os_nickname(void);          /* UTF-8 */

typedef struct OsDate {
    int year, month, day, hour, minute, second;     /* month and day from 1, local time */
} OsDate;
void os_date(OsDate *d);

/* ============================================================================================
   The system's dialogs
   ============================================================================================ */

/* Every dialog runs the same way. begin starts it; from then on, once a frame:
       switch (os_X_status()) {
       case OS_DIALOG_VISIBLE:  os_X_update(); break;       steps it
       case OS_DIALOG_FINISHED: os_X_shutdown(); break;     the player is done with it
       case OS_DIALOG_NONE:     closed: the result is valid
       }
   One dialog at a time. begin returns 0, or -1 when another one is still open. What the request
   points at must stay until the dialog has closed. os_present draws it. */
typedef enum OsDialogStatus {
    OS_DIALOG_NONE, OS_DIALOG_INIT, OS_DIALOG_VISIBLE, OS_DIALOG_FINISHED, OS_DIALOG_SHUTDOWN
} OsDialogStatus;

/* ---- a message with an OK button ---- */
typedef struct OsMsgRequest {
    int32_t language;           /* OS_LANG_*: of the buttons' names */
    int32_t result;             /* 0 when closed */
    int32_t mode;               /* 0: the message that belongs to error; 1: text */
    uint32_t error;
    char text[512];             /* UTF-8, lines separated by \n */
} OsMsgRequest;
int  os_msg_begin(OsMsgRequest *r);
int  os_msg_status(void);
int  os_msg_update(void);
int  os_msg_shutdown(void);

/* ---- typing a text ---- */
enum { OS_TEXT_DIGITS = 1, OS_TEXT_SYMBOLS = 2, OS_TEXT_LOWER = 4, OS_TEXT_UPPER = 8 };
enum { OS_TEXT_UNCHANGED, OS_TEXT_CANCELLED, OS_TEXT_CHANGED };
typedef struct OsTextRequest {
    int32_t language;
    int32_t allowed;            /* OS_TEXT_* bits; the game's names use 13 */
    const uint16_t *title;      /* UTF-16, ends with 0 */
    const uint16_t *initial;
    uint16_t *out;              /* room for limit + 1 characters */
    int32_t limit;              /* the most characters */
    int32_t result;             /* OS_TEXT_UNCHANGED .. */
} OsTextRequest;
int  os_text_begin(OsTextRequest *r);
int  os_text_status(void);
int  os_text_update(void);
int  os_text_shutdown(void);

/* ---- saves ---- */
/* A save is a folder in the player's save folder, named by the game and the slot, with DATA.BIN,
   SAVE.TXT (its titles and time) and ICON0.PNG. Writing replaces a file whole or not at all. */
typedef enum OsSaveMode {
    OS_SAVE_AUTOLOAD, OS_SAVE_AUTOSAVE,                 /* show nothing */
    OS_SAVE_LOAD, OS_SAVE_SAVE,                         /* one slot, the player confirms */
    OS_SAVE_LIST_LOAD, OS_SAVE_LIST_SAVE, OS_SAVE_LIST_DELETE,  /* the player picks a slot */
    OS_SAVE_SIZES                                       /* asks whether there is room at all */
} OsSaveMode;

enum { /* results, with the numbers the game compares */
    OS_SAVE_OK = 0,
    OS_SAVE_CANCELLED = 1,
    OS_SAVE_LOAD_NO_STICK = (int)0x80110301,            /* the save folder cannot be used */
    OS_SAVE_LOAD_ACCESS = (int)0x80110305,
    OS_SAVE_LOAD_BROKEN = (int)0x80110306,
    OS_SAVE_LOAD_NO_DATA = (int)0x80110307,
    OS_SAVE_DELETE_NO_STICK = (int)0x80110321,
    OS_SAVE_DELETE_ACCESS = (int)0x80110325,
    OS_SAVE_DELETE_NO_DATA = (int)0x80110327,
    OS_SAVE_SIZES_NO_STICK = (int)0x80110341,
    OS_SAVE_SAVE_NO_STICK = (int)0x80110381,
    OS_SAVE_SAVE_FULL = (int)0x80110383,
    OS_SAVE_SAVE_ACCESS = (int)0x80110385
};

typedef struct OsSaveRequest {
    int32_t mode;               /* OsSaveMode */
    int32_t language;           /* OS_LANG_* */
    int32_t result;             /* valid when closed */
    int32_t focus;              /* reserved: 0, the list starts at its first entry */
    char game[16];              /* "ULUS10001" */
    char slot[20];              /* "000"; after a list mode, the slot the player picked */
    const char (*slots)[20];    /* list modes: the slots offered, an empty name ends them */
    void *data;                 /* written from here or read into here */
    int32_t data_cap;           /* loading: the room at data */
    int32_t data_size;          /* saving: the bytes to write; loading: set to the bytes read */
    const char *title, *save_title, *detail;    /* UTF-8 */
    const void *icon;           /* a PNG file, or NULL */
    int32_t icon_size;
} OsSaveRequest;
int  os_save_begin(OsSaveRequest *r);
int  os_save_status(void);
int  os_save_update(void);
int  os_save_shutdown(void);
/* Free space for saves in kilobytes, -1 when the save folder cannot be used. */
int  os_save_free_kb(void);

/* ---- how the dialogs are drawn ---- */
/* os_present does this; call it yourself only when you end a tick with gfx_submit. */
void os_overlay_draw(GfxList *l);
/* The font of the dialogs: a built-in one, until the game gives its own. Texts are UTF-8 with \n;
   the private characters below are the pad's buttons. size is the height of a line. */
#define OS_CH_CROSS    "\xEE\x80\x80"   /* U+E000 */
#define OS_CH_CIRCLE   "\xEE\x80\x81"
#define OS_CH_SQUARE   "\xEE\x80\x82"
#define OS_CH_TRIANGLE "\xEE\x80\x83"
/* in the hints at a dialog's foot, which show what the player presses for each: these two as well */
#define OS_CH_START    "\xEE\x80\x84"
#define OS_CH_SELECT   "\xEE\x80\x85"
/* What the player presses for a button of the pad (OS_PAD_*): the key, or the name on the controller's button
   when a controller was used last; a PlayStation controller's four are the characters above. */
const char *os_pad_prompt(uint32_t button);
int         os_pad_prompt_is_key(uint32_t button);      /* a key of the keyboard */
uint32_t    os_pad_prompt_version(void);        /* another number once the answers may have changed */
typedef struct OsFont {
    float (*width)(void *user, const char *text, float size);
    void  (*draw)(void *user, GfxList *l, float x, float y, float size, GfxColor color, const char *text);
    void *user;
    /* one line in the wide letters of the race's display, leaning by so much of its height; NULL: there are none */
    float (*wide_width)(void *user, const char *text, float size);
    void  (*wide_draw)(void *user, GfxList *l, float x, float y, float size, float lean, GfxColor color,
                       const char *text);
} OsFont;
void os_overlay_font(const OsFont *f);      /* NULL: the built-in one */
/* A text of the game's own in that font, for when nothing else can draw one yet: y is its top. */
float os_ui_width(const char *text, float size);
void  os_ui_text(GfxList *l, float x, float y, float size, GfxColor c, const char *text);

/* ============================================================================================
   Other machines on the local network, and phones nearby
   ============================================================================================ */

/* Datagrams, which may be lost, come twice or in another order. What is said with them is in net/NetSession.h. */
typedef struct OsNetAddr {
    uint32_t ip;                /* 192.168.0.1 is 0xC0A80001; below 1 << 24 a phone's that is linked to directly */
    uint16_t port;
} OsNetAddr;
/* The better of two ways to a machine is the higher one: 2 a network, 1 Wi-Fi without one, 0 Bluetooth. */
static inline int os_net_rank(const OsNetAddr *a) { return a->ip >> 24 ? 2 : (int)(a->ip >> 23); }
enum { OS_NET_MAX_DATA = 1400 };

/* host: this machine has a game that others may find; else it looks for one. 0, or -1: there is no network to use */
int  os_net_open(int host);
int  os_net_has_near(void);                 /* 1: this machine also plays with those nearby, with no network */
void os_net_close(void);
int  os_net_send(const OsNetAddr *to, const void *data, int len);   /* 0, or -1: not now */
/* To every machine nearby, and to the other programs on this one. An iPhone may not, and sends to each of the
   nearest 254 addresses instead: at most about once a second. */
void os_net_send_all(const void *data, int len);
int  os_net_recv(OsNetAddr *from, void *data, int cap);     /* the size of the next one, or -1: none waits */
void os_net_poll(void);                     /* os_frame_wait and os_sleep_us call it */
/* A number of this program's own, never 0: two on one machine have different ones. */
uint64_t os_net_id(void);
/* Milliseconds of a clock that never stands still, not even while the game is paused. */
double os_net_ms(void);
/* 1: others are in a game with this one. It then does not stand still without the focus, nor for the page of the
   controls. */
void os_net_playing(int on);
/* A guest's: 1: it has the way to its host that it will use. Nothing more is searched for nearby, which would take the
   radio's time from the race. */
void os_net_settled(int on);
/* Android phones that are linked by Bluetooth can go over to a network that the host's phone makes, for which they need
   its name and password. A guest's: 1: it could come into one. The host's: what a guest needs, its size, 0 while there
   is none; the first question makes it. A guest's again: go in. Elsewhere there is no such thing. */
int  os_net_direct_wanted(void);
int  os_net_direct_invite(void *p, int cap);
void os_net_direct_join(const void *p, int n);

/* The ticks of machines that play together have to stay in step. on: a tick lasts a sixtieth of a second to the
   microsecond, whatever the display's refresh rate is, and lasts part of a tick longer (part above 0) or shorter,
   once. on 0: as always. */
void os_frame_follow(int on, double part);

#endif
