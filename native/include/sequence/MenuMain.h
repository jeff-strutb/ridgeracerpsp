/* MenuMain.h: the main menu: all its pages, from the choice of mode to the options, the records, the music
 * player and the wireless battle, the car on show, and the presentation of a car just won. */
#ifndef SEQUENCE_MENUMAIN_H
#define SEQUENCE_MENUMAIN_H

#include "race/CarManager.h"
#include "race/RcoViewer.h"
#include "sequence/EndRoll.h"
#include "sequence/MenuBase.h"
#include "system/CameraView.h"

struct CMainMenu;
typedef struct CMainMenuSub {
    CSwgSub base;
    struct CMainMenu *owner;
    int32_t customCarLevel;             /* the car level of the tour being made up, */
    int32_t customTourTime;             /* and its length in milliseconds */
    int32_t unusedWord24, unusedWord28, unusedWord32;   /* cleared by the constructor, never read */
    float turn;                         /* how far the car on show has turned */
    int32_t measuredText;               /* the long line shown last, */
    int32_t lineText;                   /* and what it was filled with */
} CMainMenuSub;
RR_SIZE32(CMainMenuSub, 0x30);
RR_OFF32(CMainMenuSub, turn, 0x24);

/* Things found by one question of the movie and taken off, last one first, by another. count is also where the
   one taken off last still stands. */
typedef struct MenuList {
    int32_t count;
    int32_t item[6];
} MenuList;
RR_SIZE32(MenuList, 0x1c);
typedef struct MenuCarList {
    int32_t count;
    int32_t item[60];
} MenuCarList;
RR_SIZE32(MenuCarList, 0xf4);
typedef struct MenuPrizeList {
    int32_t count;
    int32_t item[10];
} MenuPrizeList;
RR_SIZE32(MenuPrizeList, 0x2c);

enum { MAIN_MENU_TEXTURES = 300 };

typedef struct CMainMenu {
    CBaseMenu base;
    CMainMenuSub sub;
    bool carPageEntered;                /* page 525 */
    bool choiceTextsHidden;             /* the texts of the choice made are blank until it changes */
    CCarManager *carList;               /* one car: */
    CCarModel *carModel;                /* the car on show */
    CView *view;                        /* its camera */
    bool reflectionLoaded;              /* texture 1911, what its paint reflects */
    /* the presentation of the cars just won (newCars) */
    RcoViewer *viewer;                  /* NULL: none runs */
    float viewerFrame;                  /* below 0: the black before and after a car */
    int32_t viewerIndex;                /* in newCars */
    CCarGetObjMenuData viewerFiles;
    bool viewerDone;                    /* MENU_TAKE_WON_CAR has the next car */
    bool viewerWaiting;                 /* the car's part is over, the next one is not in */
    bool openedAtTours;                 /* the menu opened on the tours' page */
    int32_t wonTour;                    /* the tour whose win is being shown, 0 none */
    MenuList newCourses;                /* what it opened */
    MenuList newTours;
    MenuCarList newCars;
    CCarObjMenuData carFiles;
    int32_t unusedWord1200;
    int32_t carWanted;                  /* the car on show */
    int32_t carRequested;               /* MENU_TAKE_CAR */
    int32_t carSelected;
    CMainMenuData data;                 /* what is chosen */
    COptionMenuData options;
    COptionMenuData newOptions;         /* those of the player being made */
    CSaveMenuData save;
    CMainMenuSetData2 progress;
    CMusicPlayerData player;            /* only its track is used; the disc is `disc` */
    bool linkUsable;                    /* the wireless switch is on */
    bool linkReported;
    int32_t raceCar;                    /* the wireless race to open: CWirelessRaceOpenData's rank, group and */
    int32_t raceLevel;                  /* color: which cars may race, their level */
    int32_t raceCourse;                 /* and the course */
    bool joinReply;                     /* an answer of the wireless side has come */
    int32_t raceRow;                    /* the row of the race list the cursor is on */
    bool racePermitted;
    int32_t isHost;
    bool sessionClosed;
    bool musicChanged;                  /* the part of the music for a car on show has begun */
    int32_t wirelessState;              /* MENU_TAKE_WIRELESS */
    TexFile *textures[MAIN_MENU_TEXTURES];      /* the first eight: the makers' pictures */
    uint8_t unk_e0c[40];
    bool viewerFilesIn;                 /* the files of the next won car are in */
    int32_t resultCarPage;              /* MENU_TAKE_CAR_PAGE */
    int32_t resultChoice;               /* MENU_TAKE_CHOICE */
    int32_t resultPlayer;               /* MENU_TAKE_PLAYER */
    int32_t newPlayer;                  /* 1 while a new player is being made */
    StartMenuRecord record;
    MusicText music;
    int32_t unusedWord7216, unusedWord7220, unusedWord7224;
    int32_t screen;                     /* the page's number, as in its movie's label (rrm_300) */
    int32_t screenGroup;                /* MENU_TAKE_GROUP: 1 the top, 2 modes, 3 tours, 4 single race, 5 time attack,
                                           6 wireless battle, 7 records, 8 options, 9 music player */
    int32_t musicMode;                  /* the music that plays: a screenGroup, -1 none yet */
    uint8_t unk_1c48[4];
    int32_t disc;                       /* of the music player */
    int32_t trackOnDisc;
    MenuPrizeList distancePrizes;       /* those not shown before, 1 to 8 */
    CWirelessRaceEntryListData entryList;       /* the players of the race */
    CWirelessRaceListData raceList;             /* the races found */
    int32_t keyboardResult;             /* 1 a name was typed, 2 not */
    bool keyboardOpen;
    bool carModelReady;                 /* the car on show is in */
    int32_t carLevel;                   /* the level the race asks for */
    int32_t carNameRow;                 /* the car whose name and figures are shown */
    bool miniGameRunning;               /* Rally-X, from the options */
    int32_t moviePlayed;                /* the video asked for, 1 to 8 */
    uint8_t musicPart;                  /* the part of the music wanted, */
    uint8_t playingPart;                /* and the one that plays */
} CMainMenu;
RR_SIZE32(CMainMenu, 0x1d70);
RR_OFF32(CMainMenu, carPageEntered, 0x1f8);
RR_OFF32(CMainMenu, carList, 0x1fc);
RR_OFF32(CMainMenu, viewerFiles, 0x218);
RR_OFF32(CMainMenu, viewerDone, 0x360);
RR_OFF32(CMainMenu, wonTour, 0x364);
RR_OFF32(CMainMenu, newCars, 0x3a0);
RR_OFF32(CMainMenu, carFiles, 0x494);
RR_OFF32(CMainMenu, carWanted, 0x4b4);
RR_OFF32(CMainMenu, data, 0x4c0);
RR_OFF32(CMainMenu, options, 0x5e4);
RR_OFF32(CMainMenu, newOptions, 0x728);
RR_OFF32(CMainMenu, save, 0x86c);
RR_OFF32(CMainMenu, progress, 0x878);
RR_OFF32(CMainMenu, player, 0x924);
RR_OFF32(CMainMenu, linkUsable, 0x934);
RR_OFF32(CMainMenu, raceRow, 0x948);
RR_OFF32(CMainMenu, isHost, 0x950);
RR_OFF32(CMainMenu, musicChanged, 0x955);
RR_OFF32(CMainMenu, textures, 0x95c);
RR_OFF32(CMainMenu, viewerFilesIn, 0xe34);
RR_OFF32(CMainMenu, newPlayer, 0xe44);
RR_OFF32(CMainMenu, record, 0xe48);
RR_OFF32(CMainMenu, music, 0x1a50);
RR_OFF32(CMainMenu, screen, 0x1c3c);
RR_OFF32(CMainMenu, disc, 0x1c4c);
RR_OFF32(CMainMenu, distancePrizes, 0x1c54);
RR_OFF32(CMainMenu, entryList, 0x1c80);
RR_OFF32(CMainMenu, raceList, 0x1d2c);
RR_OFF32(CMainMenu, keyboardResult, 0x1d54);
RR_OFF32(CMainMenu, miniGameRunning, 0x1d64);
RR_OFF32(CMainMenu, playingPart, 0x1d6d);

extern const CBaseMenuVtbl g_CMainMenuVtbl;
extern const CSwgSubVtbl g_CMainMenuSubVtbl;

extern CEndRoll *g_menuEndRoll;         /* the staff roll over video 8, NULL when none runs */
extern bool g_wirelessMenuTuneOn;       /* the wireless battle's music plays */

/* ---- tables ---- */
extern const char kDefaultPlayerNames[10][8] RR_DATA(0x1a57a8);
extern const int32_t kDistancePrizeKm[8] RR_DATA(0x1a52d4);     /* the message ids of question 5002020 too */
extern const int32_t kMakerPictureOrder[9] RR_DATA(0x1a5e30);   /* a maker's picture in CMainMenu.textures */
extern const char kGlyphAccentedChars[48] RR_DATA(0x1a5ffc);
extern const char kGlyphSymbolChars[44] RR_DATA(0x1a602c);
/* The name keyboard's title in each language. */
extern const uint16_t g_nameKeyboardTitleEnglish[26] RR_DATA(0x1d3144);
extern const uint16_t g_nameKeyboardTitleFrench[28] RR_DATA(0x1d3178);
extern const uint16_t g_nameKeyboardTitleGerman[31] RR_DATA(0x1d31b0);
extern const uint16_t g_nameKeyboardTitleItalian[29] RR_DATA(0x1d31f0);
extern const uint16_t g_nameKeyboardTitleSpanish[32] RR_DATA(0x1d322c);
extern const uint16_t *const g_nameKeyboardTitles[7] RR_DATA(0x1d326c);

/* ---- the menu ---- */
/* The original has the constructor twice, MainMenuConstructBase and MainMenuConstruct. */
void MainMenuConstruct(CMainMenu *self);
void CMainMenu_Fini(CMainMenu *self);
void CMainMenu_Delete(CMainMenu *self);
int  MainMenuSetSettings(CMainMenu *self, const CMenuData *data, int unused);
int  CMainMenu_GetSettings(CMainMenu *self, CMenuData *data, int unused);
void CMainMenu_SetTextures(CMainMenu *self, const TexPack *textures);
void CMainMenu_Setup(CMainMenu *self, const SwgData *movie, const TexPack *textures);
void CMainMenu_AddTextures(CMainMenu *self, const TexPack *textures);
void CMainMenu_RemoveTextures(CMainMenu *self, const TexPack *textures);
void CMainMenu_Close(CMainMenu *self);
void CMainMenu_StepMovie(CMainMenu *self);
int  CMainMenu_TakeResult(CMainMenu *self, int kind);
void CMainMenu_ShowWirelessLanError(CMainMenu *self);
void CMainMenu_ShowWirelessSwitchOffType2(CMainMenu *self);
void CMainMenu_ShowWirelessCError(CMainMenu *self);
int  MainMenuStepKeyboard(CMainMenu *self);
void CMainMenu_StepPad(CMainMenu *self);
void CMainMenu_ReleaseCarModel(CMainMenu *self);
const StartMenuRecord *CMainMenu_GetStartMenuRecord(CMainMenu *self);
const MusicText *CMainMenu_GetMusicTextTable(CMainMenu *self);

/* The wireless pages as they start; returns 0. */
int  ResetWirelessMenuState(CMainMenu *self);
/* Opens the text entry for a name of at most seven characters; returns 0. */
int  OpenNameKeyboard(CMainMenu *unused, const uint16_t *title, const char *name);
/* The Rally-X game takes the options' page: hides the page's parts behind it, or shows them again. */
void MainMenuShowParts(CMainMenu *self, int shown);

/* ---- a custom tour ---- */
/* Courses (numbers from 1) that together take about limit milliseconds with cars of a level; out has room for 24.
   Returns how many. */
int  PickCustomTourCourses(CMainMenu *self, uint32_t limit, int level, int32_t *out);

/* ---- texts ---- */
/* The message ids of a tour's name. */
int  TourFirstLineTextId(int tour);
int  TourSecondLineTextId(int tour);
int  TourScrollingLineTextId(int tour);
/* A glyph number of the race's font as a character. */
char MenuGlyphCodeToChar(void *unused, int code);
void MenuGlyphEmptyHook(void);

/* ---- the object behind the movie ---- */
int  MainMenuAnswerQuery(CSwgSub *self, int id);
int  MainMenuAnswerEntryQuery(CSwgSub *self, int id, int entry);
void MainMenuHandleEvent(CSwgSub *self, int id, int value);
/* number: 1 the car on show, with the number of its colour; 2 the car alone; 3 the cars just won; 4 the car chosen, from
   further away; 5 as 1, in the wireless battle. */
void MainMenuDrawScene(CSwgSub *self, int number);
int  MainMenuDrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a);
void MainMenuEmptySlot10(CSwgSub *self, const char *name);

#endif
