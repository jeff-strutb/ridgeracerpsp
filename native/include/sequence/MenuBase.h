/* MenuBase.h: what every menu screen is made of: a movie (swg/Swg.h) that shows the screen and steers
 * it, the object behind the movie that answers its questions and hears its commands, and the text of
 * the screen. The menus themselves: MenuStart.h, MenuMain.h, MenuPause.h, MenuResult.h and
 * MenuLoading.h; MenuMovie.h has them all.
 *
 * A menu is laid out for 480 x 272. The movie player fits it to the window and names what it draws for the
 * motion between ticks (src/swg/SwgLayout.c); while the movie is drawn the anchor is GFX_ANCHOR_CENTRE. */
#ifndef SEQUENCE_MENUBASE_H
#define SEQUENCE_MENUBASE_H

#include "rr/rr_gfx.h"
#include "rr/rr_types.h"
#include "sequence/MenuData.h"
#include "swg/Swg.h"
#include "swg/SwgPlayer.h"
#include "system/TextureManager.h"      /* TexFile, TexPack */

/* Select::CBaseMenu. The files that only draw text with a menu call it CMenuLayer. */
typedef struct CMenuLayer CMenuLayer;
typedef struct CMenuLayer CBaseMenu;

/* What TakeResult is asked for. */
enum {
    MENU_TAKE_CAR_PAGE = 1,             /* main menu: 6 the car page was entered, 7 left */
    MENU_TAKE_WIRELESS = 2,             /* main menu: the wireless state wanted; 8 stays until it is reset */
    MENU_TAKE_CHOICE = 3,               /* what the player chose */
    MENU_TAKE_PLAYER = 4,               /* main menu: 1 a new player was made, 2 not */
    MENU_TAKE_GROUP = 6,                /* main menu: the group of pages it is in; not cleared */
    MENU_TAKE_CAR = 7,                  /* main menu: the car whose model is wanted, -1 to let it go */
    MENU_TAKE_WON_CAR = 8,              /* main menu: the next won car to be presented */
    MENU_TAKE_CODE = 9                  /* main menu: the button sequence was entered */
};

/* The virtual methods. Call them through the menu's vt: ScreenManager and the jobs know a menu only as a
   CBaseMenu. */
typedef struct CBaseMenuVtbl {
    void (*Fini)(CBaseMenu *self);
    void (*Delete)(CBaseMenu *self);
    /* Takes a block of settings; 1 when the menu knows its type. The last argument is not used. */
    int (*SetSettings)(CBaseMenu *self, const CMenuData *data, int unused);
    /* Fills a block of settings; 1 when the menu knows its type. */
    int (*GetSettings)(CBaseMenu *self, CMenuData *data, int unused);
    /* Another set of pictures for the open movie. */
    void (*SetTextures)(CBaseMenu *self, const TexPack *textures);
    /* Opens the menu: its movie and the movie's pictures. */
    void (*Setup)(CBaseMenu *self, const SwgData *movie, const TexPack *textures);
    void (*AddTextures)(CBaseMenu *self, const TexPack *textures);
    void (*RemoveTextures)(CBaseMenu *self, const TexPack *textures);
    void (*Close)(CBaseMenu *self);
    /* A tick while a full-screen video plays over the menu. */
    void (*StepMovie)(CBaseMenu *self);
    /* Takes what the player did, and clears it: MENU_TAKE_*. 0: nothing. */
    int (*TakeResult)(CBaseMenu *self, int kind);
    void (*ShowWirelessLanError)(CBaseMenu *self);
    void (*ShowWirelessSwitchOffType2)(CBaseMenu *self);
    void (*ShowWirelessCError)(CBaseMenu *self);
    /* Not 0: something else has the screen this tick (Rally-X that is not loaded, the name keyboard). */
    int (*StepTakeover)(CBaseMenu *self);
    void (*StepPad)(CBaseMenu *self);
    void (*ReleaseCarModel)(CBaseMenu *self);
    void (*LoadingFinished)(CBaseMenu *self);
    void (*RallyXLoaded)(CBaseMenu *self);
    const StartMenuRecord *(*GetStartMenuRecord)(CBaseMenu *self);
    const MusicText *(*GetMusicTextTable)(CBaseMenu *self);
    void (*SetCourse)(CBaseMenu *self, int course);
    int (*GetCourse)(CBaseMenu *self);
} CBaseMenuVtbl;
RR_SIZE32(CBaseMenuVtbl, 23 * 4);

/* On the PSP the players of the menus and of the sprite groups are two records; here SwgPlayer is both,
   and longer than the menus' was. */
#if defined(RR_LAYOUT32)
typedef struct MenuPlayer { Movie *movie; int32_t word[7]; } MenuPlayer;
#else
typedef SwgPlayer MenuPlayer;
#endif

enum { MENU_FONT_PAGES = 100 };

struct CMenuLayer {
    const CBaseMenuVtbl *vt;
    MenuPlayer player;                  /* its movie is NULL while the menu is closed; state 1 ends the menu */
    bool moviePlaying;                  /* a full-screen video plays: the menu stands still */
    uint8_t unk_28[4];
    TexFile *textures[MENU_FONT_PAGES]; /* the pages of the text's font */
    float scroll;                       /* how far the line that is too long has run, */
    int32_t scrollWait;                 /* and the ticks it has stood still */
    bool scrolling;                     /* there was such a line this tick */
    bool eventPending;                  /* the movie asks for it once */
    bool codeEntered;                   /* the button sequence of the main menu: MENU_TAKE_CODE */
};
RR_SIZE32(CMenuLayer, 0x1c8);
RR_OFF32(CMenuLayer, moviePlaying, 0x24);
RR_OFF32(CMenuLayer, textures, 0x2c);
RR_OFF32(CMenuLayer, scroll, 0x1bc);
RR_OFF32(CMenuLayer, codeEntered, 0x1c6);

extern const CBaseMenuVtbl g_CBaseMenuVtbl;

/* A slot of a menu's picture table that holds no file is NULL (-1 in the original). */

extern float g_menuScrollStep;          /* how far a long line runs this tick: 1, more after ticks that were
                                           not drawn */
extern uint32_t g_menuFrames;           /* the ticks the menus were drawn: seeds the random numbers below
                                           (g_menuRandomSeedInit) */
extern uint32_t g_menuRandomSeed;
extern bool g_menuRandomSeeded;
extern bool g_resumedFromSleep;         /* the console woke up: a video or the ending is cut short */
/* The parts of the console's dither patterns; which one is used changes from tick to tick there. The
   renderer has 8 bits a channel and needs none. */

void MarkResumedFromSleep(void);
/* The next of the menus' random numbers. */
uint32_t MenuRandom(void);

/* ---- the base: opening, a tick, closing ---- */
void CBaseMenu_Init(CBaseMenu *self);
void CBaseMenu_Fini(CBaseMenu *self);
void CBaseMenu_Delete(CBaseMenu *self);
/* A tick: steps the movie, sends it the pad and draws it. Not 0 once the menu is over. */
int  CBaseMenu_Step(CBaseMenu *self);
/* The movie from its start. */
void CBaseMenu_RestartMovie(CBaseMenu *self);
void MenuSetPaused(CBaseMenu *self, int paused);
/* The message list's text and the pages of its font. */
void CBaseMenu_SetMessageText(CBaseMenu *self, const void *text, const TexPack *pages);

/* The base's virtual methods: they do nothing and answer 0. */
void CBaseMenu_SetTextures(CBaseMenu *self, const TexPack *textures);
void CBaseMenu_AddTextures(CBaseMenu *self, const TexPack *textures);
void CBaseMenu_RemoveTextures(CBaseMenu *self, const TexPack *textures);
void BaseMenuStepMovie(CBaseMenu *self);
int  CBaseMenu_TakeResult(CBaseMenu *self, int kind);
void CBaseMenu_ShowWirelessLanError(CBaseMenu *self);
void CBaseMenu_ShowWirelessSwitchOffType2(CBaseMenu *self);
void CBaseMenu_ShowWirelessCError(CBaseMenu *self);
int  BaseMenuStepTakeover(CBaseMenu *self);
void CBaseMenu_StepPad(CBaseMenu *self);
void BaseMenuReleaseCarModel(CBaseMenu *self);
void BaseMenuLoadingFinished(CBaseMenu *self);
void BaseMenuRallyXLoaded(CBaseMenu *self);
const StartMenuRecord *BaseMenuGetStartMenuRecord(CBaseMenu *self);
const MusicText *BaseMenuGetMusicTextTable(CBaseMenu *self);
void BaseMenuSetCourse(CBaseMenu *self, int course);
int  BaseMenuGetCourse(CBaseMenu *self);

/* ---- what the menus share ---- */
/* Opens the movie with its pictures: table is the menu's own table of n files, hook the object behind the
   movie. */
void MenuOpenMovie(CBaseMenu *self, CSwgSub *hook, const SwgData *movie, const TexPack *textures,
                   TexFile **table, int n);
/* Puts the files of a set of pictures into their slots. */
void MenuFillTextures(TexFile **table, int n, const TexPack *textures);
void MenuDropTextures(TexFile *const *table, int n);
/* A text too long for its line stands for two seconds, then runs round and round: draws it, after moving it
   on. back: the pad drives it backwards; fast: forwards at twice the speed. Returns 1 when it was drawn. */
int MenuDrawLongLine(CBaseMenu *self, int x, int y, float r, float g, float b, float a, int text,
                     int back, int fast);
/* The numbers of the lines that may be too long: they are above this. */
enum { MENU_LONG_LINE = 99999999, MENU_LINE_WIDTH = 480 };
/* How long a line of help may be and still stand: the window's width, which holds less of it when it is upright. */
int MenuLineRoom(void);

/* The object behind a movie: what the menus' own do not answer. */
void  MenuSub_Fini(CSwgSub *self);
int   MenuSub_AnswerIndexedQuery(CSwgSub *self, int id, int index);     /* 0 */
float MenuSub_AnswerFloatQuery(CSwgSub *self, int id);                  /* 0 */
void  MenuSub_HandleFloatEvent(CSwgSub *self, int id, float value);
void  MenuSub_DrawModel(CSwgSub *self, int number);
void  MenuSub_EmptySlot8(CSwgSub *self);
int   MenuSub_DrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a);
void  MenuSub_HandleCommand(CSwgSub *self, const char *name);

/* ---- the text of a menu ----
   x, y: the text's corner (the middle of its lines for Centred and Scaled); text: the message's number; width:
   where lines wrap; colours are 0 to 1. The draw functions return 0 when there was nothing to draw. They
   leave the list's anchor to the caller. */
/* Argument number slot of the messages: another message, or a string. */
void CMenuLayer_SetTextRef(CMenuLayer *self, int slot, int text);
void CMenuLayer_SetText(CMenuLayer *self, int slot, const char *s, int unused);
int  CMenuLayer_CountTextLines(CMenuLayer *self, int text, int width);
int  CMenuLayer_DrawText(CMenuLayer *self, int x, int y, int text, int width, float r, float g, float b, float a);
int  CMenuLayer_DrawTextCentred(CMenuLayer *self, int x, int y, int text, int width,
                                float r, float g, float b, float a);
int  CMenuLayer_DrawTextScaled(CMenuLayer *self, int x, int y, int text, int width, float sx, float sy,
                               float r, float g, float b, float a);
/* The glyphs come in one after another: from is how far the text has come, step what each glyph waits. */
int  CMenuLayer_DrawTextFading(CMenuLayer *self, int x, int y, int text, int width,
                               float r, float g, float b, float a, float from, float step);
int  CMenuLayer_DrawTextScrolling(CMenuLayer *self, int x, int y, int text, int width, int gap, float *scroll,
                                  float r, float g, float b, float a);

/* ---- the sounds of the movies ---- */
/* Plays the sound a movie names ("sound" and a number of nine digits); returns 0. */
int PlayMenuMovieSound(const char *name);

#endif
