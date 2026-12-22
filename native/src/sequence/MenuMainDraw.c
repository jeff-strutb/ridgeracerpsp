/* MenuMainDraw.c: the texts of the main menu that depend on the game: names, numbers, records. */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "MenuInt.h"
#include "race/SpeedUnit.h"
#include "sequence/MenuMain.h"
#include "sequence/RallyX.h"
#include "system/FontText.h"
#include "system/Pad.h"

enum { CUSTOM_TOUR = 255, REVERSED = 24, LAST_CAR = 58 };
/* Where the messages of a kind begin. */
enum { TEXT_COURSE = 13001000, TEXT_COURSE_SHORT = 13002000, TEXT_CAR = 14002000, TEXT_CLASS = 14004004,
       TEXT_DRIFT = 14004001 };

/* A text on its way to the screen: its place, its colour, and what draws it. */
typedef struct Item {
    CMainMenuSub *sub;
    CMainMenu *m;
    SwgTextDrawer *text;
    TextStyle *style;                   /* for names in the race's font */
    int align;
    int x, y;
    float r, g, b, a;
} Item;

/* ---- what they are made of ---- */
static int draw(const Item *i, int id)
{
    SwgDrawText(i->text, i->x, i->y, i->r, i->g, i->b, i->a, id, 480, (void *const *)i->m->base.textures);
    return 1;
}
static int draw_centred(const Item *i, int id)
{
    SwgDrawTextCentred(i->text, i->x, i->y, i->r, i->g, i->b, i->a, id, 480, (void *const *)i->m->base.textures);
    return 1;
}
static int draw_name(const Item *i, int dy, int align, const char *s)
{
    DrawKanaProportionalNoAlign(i->style, i->x, i->y + dy, align, s, i->r, i->g, i->b, i->a);
    return 1;
}
/* These fill an argument of the text and leave the drawing to the movie. */
static int ref(const Item *i, int slot, int id)
{
    SwgSetTextRef(i->text, slot, id);
    return 0;
}
static int number(const Item *i, int slot, const char *format, int n)
{
    char buf[32];
    snprintf(buf, sizeof buf, format, n);
    SwgSetText(i->text, slot, buf, 0);
    return 0;
}

static int course_of(const CMainMenu *m) { return m->data.course > REVERSED ? m->data.course - REVERSED : m->data.course; }

/* A course's length, in miles with thousandths or in the original's unit. */
static int course_length(const Item *i, int course)
{
    char buf[32];
    int metres = i->m->record.courseLength[course];
    if (!GetSpeedUnitMph())
        return number(i, 0, "%d", ConvertSpeed(metres));
    float miles = (float)metres / 1609.344f;
    int whole = (int)miles;
    snprintf(buf, sizeof buf, "%d.%03d", whole, (int)((miles - (float)whole) * 1000.0f) % 1000);
    SwgSetText(i->text, 0, buf, 0);
    return 0;
}

/* The course of a tour's race. The custom tour's number is past the list: the original reads the byte that lies
   there, within the same record. */
static int tour_course(const CMainMenu *m, int race)
{
    return ((const uint8_t *)&m->record)[offsetof(StartMenuRecord, tourCourse) + (size_t)(m->data.tour * 10 + race)];
}

static int tour_name(const Item *i, int slot, int tour)
{
    ref(i, slot, TourFirstLineTextId(tour));
    return ref(i, slot + 1, TourSecondLineTextId(tour));
}

/* ---- the long lines ---- */
/* Fills the line; one that says something else now starts anew. */
static void set_line(const Item *i, int id)
{
    ref(i, 0, id);
    if (id == i->sub->lineText)
        return;
    i->sub->lineText = id;
    i->m->base.scrollWait = 0;
    i->m->base.scroll = 0;
}

static int draw_long_line(const Item *i, int id)
{
    CMainMenu *m = i->m;
    int t;

    m->base.scrolling = true;
    switch (id) {
    case 103001009:
        set_line(i, m->data.course + 113003000);
        break;
    case 103002009:
        set_line(i, m->record.carClass[m->data.car] + 114005000);
        break;
    case 103003012: {                   /* the car on show; in the wireless battle only those one can have */
        int car = m->carWanted;
        if (m->musicMode == 6 && ((car - 1) % 9 >= 3 || car == 57)
            && !(m->progress.carUnlocked[car] && m->data.carUnlockShown[car]))
            return 1;
        set_line(i, m->record.carTextId[m->carNameRow]);
        break;
    }
    case 103004007:
        set_line(i, m->disc >= 6 && m->disc <= 7 ? m->disc + 117005002 : m->disc + 117005000);
        break;
    case 103004008:
        set_line(i, MusicTrackTextId(&m->music, m->disc, m->trackOnDisc, 2));
        break;
    case 104010011:
        t = MenuTrackToCourse((uint32_t)m->player.track);
        set_line(i, t == 255 ? 104010005 : t == 0 ? 104010003 : t + 113003000);
        break;
    case 104016001:
        if (g_rallyXAttract)
            return draw(i, 104016004);
        break;
    case 105005007:
        set_line(i, TourScrollingLineTextId(m->data.tour));
        break;
    }
    int width = SwgMeasureText(i->text, id, MENU_LINE_WIDTH);
    if (id != i->sub->measuredText) {
        i->sub->measuredText = id;
        m->base.scrollWait = 0;
        m->base.scroll = 0;
    }
    if (width < MENU_LINE_WIDTH)
        return 0;
    if (g_padReader.repeat & PAD_L)
        m->base.scrollWait = 121;       /* it starts to run at once */
    return MenuDrawLongLine(&m->base, i->x, i->y, i->r, i->g, i->b, i->a, id, g_padReader.buttons & PAD_R,
                            g_padReader.buttons & PAD_L);
}

/* ---- the player's record in two lines ---- */
static int draw_record(const Item *i)
{
    const CMainMenu *m = i->m;
    const StartMenuRecord *rec = &m->record;
    const float miles = m->progress.base.distanceMiles;
    const uint32_t points = (uint32_t)m->progress.base.gamesPlayed;
    int won[7] = { 0 }, tours = 0, courses = 0;
    char pointsText[16] = "999+", distance[32] = "9999K+/9999M", buf[256];

    for (int k = 1; k < rec->tourCount; k++)
        tours += m->progress.cp >= rec->tourQualifyCP[k];
    for (int k = 1; k < rec->courseCount; k++)
        courses += m->progress.courseUnlocked[k] && m->data.courseUnlockShown[k];
    for (int k = 1; k < rec->carCount; k++)             /* nine cars to a class */
        if (m->progress.carUnlocked[k] && m->data.carUnlockShown[k] && (k - 1) / 9 < 7)
            won[(k - 1) / 9]++;
    char last = m->progress.carUnlocked[57] && m->data.carUnlockShown[57] ? '+' : '-';
    if (points < 1000)
        snprintf(pointsText, sizeof pointsText, "%03d", (int)points);
    if (miles < 10000.0f) {
        int km = (int)(miles * 1.609344f);
        if (km >= 10000)
            snprintf(distance, sizeof distance, "9999K+/%04dM", (int)miles);
        else
            snprintf(distance, sizeof distance, "%04dK/%04dM", km, (int)miles);
    }
    int all = tours == rec->tourCount - 1 && courses == 24 && won[6] == 4;
    for (int k = 0; k < 6; k++)
        all = all && won[k] == 9;

    snprintf(buf, sizeof buf, "WT%02d.CS%02d.CR/%d/%d/%d/%d/%d/%d.SP.%d.PC%c.", tours, courses, won[0], won[1], won[2],
             won[3], won[4], won[5], won[6], last);
    draw_name(i, 0, i->align, buf);
    snprintf(buf, sizeof buf, "WF%s.D%s.C%c.", pointsText, distance, all ? '+' : '-');
    return draw_name(i, 10, i->align, buf);
}

/* ---- what was won ---- */
static int draw_prize(const Item *i, int id)
{
    const CMainMenu *m = i->m;
    const StartMenuRecord *rec = &m->record;
    const int won = m->wonTour, prize = rec->tourPrize[won];

    switch (id) {
    case 5002003:
        return won ? tour_name(i, 0, won) : 1;
    case 5002004:
        return ref(i, 0, rec->tourType[won] >= 4 ? 5002027 : rec->tourType[won] + id);
    case 5002009:                       /* a car */
        if (rec->tourPrizeType[won] != 1)
            return 1;
        if (prize == LAST_CAR)
            return draw(i, 5002024);
        ref(i, 0, rec->carClass[prize] + id);
        return ref(i, 1, prize + 14001000);
    case 5002017:
        return ref(i, 0, m->newCourses.item[m->newCourses.count] + TEXT_COURSE);
    case 5002018:
        return ref(i, 0, prize + 18001000);
    case 5002019: {
        static const uint8_t order[5] = { 0, 3, 2, 4, 1 };
        int n = prize;
        if (rec->tourPrizeType[won] == 3 && prize < 5)
            n = order[prize];
        else if (rec->tourPrizeType[won] == 4)
            n = prize + 4;
        return ref(i, 0, n + 18002000);
    }
    case 5002020: {                     /* a distance driven */
        int n = m->distancePrizes.item[m->distancePrizes.count];
        return n > 0 ? ref(i, 0, kDistancePrizeKm[n - 1]) : 1;
    }
    case 5002021: {                     /* a type of tour is open */
        if (won <= 0)
            return 1;
        int before = m->progress.cp - rec->tourRaces[won];
        if (before < rec->minQualifyCP[1] && m->progress.cp >= rec->minQualifyCP[1])
            return draw_centred(i, 5002026);
        if (before < rec->minQualifyCP[2] && m->progress.cp >= rec->minQualifyCP[2])
            return draw_centred(i, 5002028);
        return 0;
    }
    default: {                          /* 5002022: a tour is open */
        int tour = m->newTours.item[m->newTours.count];
        if (tour <= 0)
            return 1;
        ref(i, 0, tour < 10 ? 5002005 : tour < 24 ? 5002006 : tour < 40 ? 5002007 : 5002027);
        return tour_name(i, 1, tour);
    }
    }
}

/* ---- the wireless battle ---- */
static int draw_wireless(const Item *i, int id)
{
    const CMainMenu *m = i->m;
    const CWirelessRaceEntryListData *players = &m->entryList;
    const CWirelessRaceListData *races = &m->raceList;
    char buf[256];
    int k, n;

    switch (id) {
    /* the players of the race: a number and a name; their points; their cars */
    case 6035018: case 6035019: case 6035020: case 6035021: case 6035022: case 6035023: case 6035024: case 6035025:
        k = id - 6035018;
        if (!players->names[k][0])
            return 1;
        snprintf(buf, sizeof buf, "%d %.8s", k + 1, players->names[k]);
        return draw_name(i, 0, 0, buf);
    case 6035026: case 6035027: case 6035028: case 6035029: case 6035030: case 6035031: case 6035032: case 6035033:
        k = id - 6035026;
        if (!players->names[k][0])
            return 1;
        n = players->consoleStats[k];
        number(i, 0, "%d", players->consoleStats[8 + k]);
        return number(i, 1, "%03d", n >= 1000 ? 999 : n);
    case 6054003: case 6054004: case 6054005: case 6054006: case 6054007: case 6054008: case 6054009: case 6054010:
        k = id - 6054003;
        if (!players->names[k][0])
            return 1;
        n = players->consoleStats[16 + k];
        return ref(i, 0, n ? n + TEXT_CAR : 6054011);
    /* the race found */
    case 6035007:
        if (!races->names || !races->pct || !races->games)
            return 1;
        n = races->games[m->raceRow];
        snprintf(buf, sizeof buf, "%s   %d%%(%d)", races->names[m->raceRow], races->pct[m->raceRow],
                 n >= 1000 ? 999 : n);
        return draw_name(i, 0, i->align, buf);
    case 6042004:                       /* the players in it, and the places left */
        if (!races->car)
            return 1;
        number(i, 0, "%d", races->car[m->raceRow]);
        return number(i, 1, "%d", 8 - races->car[m->raceRow]);
    case 6042007:
        return number(i, 0, "%02d", m->raceRow + 1);
    case 6042009:
        if (!races->group || !races->rank)
            return 1;
        ref(i, 0, races->group[m->raceRow] + TEXT_CLASS);
        return ref(i, 1, races->rank[m->raceRow] + 6042013);
    case 6042012:
        return races->color ? ref(i, 0, races->color[m->raceRow] + TEXT_COURSE) : 1;
    }
    return 0;
}

/* The texts of the choice made are blank from the choice until something else is chosen. */
static int hidden_after_choice(int id)
{
    return id == 3001007 || id == 3001008 || (id >= 3002010 && id <= 3002016) || (id >= 3003007 && id <= 3003009)
        || id == 3003013 || id == 3005009 || id == 3005015 || id == 5015007;
}
/* And those of a tour's races while a car is chosen. */
static int hidden_by_car(int id)
{
    return id == 5005005 || id == 5005006 || id == 5005009 || (id >= 5005013 && id <= 5005017)
        || (id >= 5006001 && id <= 5006003) || id == 5020001 || id == 15002001;
}

/* @from 0x06e8c8
   Returns 0 to let the movie draw the text, whose arguments may have been set here. */
int MainMenuDrawItem(CSwgSub *self, const char *name, float x, float y, float r, float g, float b, float a)
{
    CMainMenuSub *sub = (CMainMenuSub *)self;
    CMainMenu *m = sub->owner;
    const StartMenuRecord *rec = &m->record;
    TextStyle style;
    Item item = { sub, m, SwgMovieGetTextDrawer(menu_player(&m->base)), &style,
                  self->blend == 0 ? 1 : self->blend == 20 ? 2 : 3, (int)x, (int)y, r, g, b, a };
    const Item *i = &item;
    int id = atoi(name + 4), t;

    ResetStyle(&style);
    SetTextures(&style, m->base.textures);
    if (id > MENU_LONG_LINE)
        return draw_long_line(i, id);
    if ((m->choiceTextsHidden && hidden_after_choice(id)) || (m->musicChanged && hidden_by_car(id))
        || m->miniGameRunning)
        return 1;

    switch (id) {
    case 2007001:
        SwgSetTextSjis(i->text, 0, m->newPlayer == 1 ? m->newOptions.playerName : m->options.playerName, 0);
        return 0;
    case 5001003: case 5002001: case 5002002:
        SwgSetTextSjis(i->text, 0, m->options.playerName, 0);
        return 0;
    /* the race: its course, the car, the music */
    case 3001007:
        return course_length(i, course_of(m));
    case 3001008:
    case 6034003:
        return ref(i, 0, course_of(m) + TEXT_COURSE);
    case 3003003:                       /* the tour that has the car for a prize */
        return m->carWanted == LAST_CAR ? draw_centred(i, 3003015)
                                        : tour_name(i, 0, rec->carPrizeTour[m->carWanted]);
    case 3003007:
        ref(i, 0, rec->carClass[m->carNameRow] + TEXT_CLASS);
        return ref(i, 1, m->carNameRow + TEXT_CAR);
    case 3003008:
        return ref(i, 0, rec->carDriftType[m->carNameRow] + TEXT_DRIFT);
    case 3003009:
        return number(i, 0, "%d", ConvertSpeed(rec->carMaxSpeed[m->carNameRow]));
    case 3005008:
        return ref(i, 0, TourSecondLineTextId(m->data.tour));
    case 3005009:
        return ref(i, 0, m->data.carColor + id);
    case 3005015:
        t = m->data.bgmMenuNo;
        return ref(i, 0, t == 0 ? 17003044 : t == 255 ? 17007006 : t + 17003007);
    case 5015007:
        return m->data.car ? ref(i, 0, m->data.car + TEXT_CAR) : 1;
    /* the music player */
    case 3004005:
        t = MusicTrackTextId(&m->music, m->disc, m->trackOnDisc, 1);
        return t ? ref(i, 0, t) : 1;
    case 3004006:
        return ref(i, 0, m->disc + 17002000);
    case 4008004:
        return ref(i, 0, m->disc + 17001000);
    case 17008001: case 17008002: case 17008003: case 17008004: case 17008005: case 17008006:
        return ref(i, 0, id + m->disc * 6 - 4999);
    case 17008007:
        return ref(i, 0, 17003045);
    case 4003009: case 4003010: case 4003011:
        return 1;
    /* the replays' courses */
    case 4010009:
        t = MenuTrackToCourse((uint32_t)m->player.track);
        return ref(i, 0, t == 0 ? 4010002 : t == 255 ? 4010004 : t + TEXT_COURSE);
    case 4010010:
        t = MenuTrackToCourse((uint32_t)m->player.track);
        return t == 0 || t == 255 ? 1 : course_length(i, t);
    /* the player */
    case 5001004:
        SwgSetText(i->text, 0, m->options.playerText1, 0);
        return 0;
    case 5001005:
        SwgSetText(i->text, 0, m->options.playerText2, 0);
        return 0;
    case 5001006:
        return draw_record(i);
    case 5002003: case 5002004: case 5002009: case 5002017: case 5002018: case 5002019: case 5002020: case 5002021:
    case 5002022:
        return draw_prize(i, id);
    case 5002023:
        t = (int)(m->progress.base.distanceMiles * 1.609344f);
        return number(i, 0, "%d", ConvertSpeed(t >= 10000 ? 9999 : t));
    /* the tours */
    case 5002025: case 5006004: case 15001041: case 15004040:
        return number(i, 0, "%d", m->data.customTourMinutes);
    case 5005004:
        return ref(i, 0, TourFirstLineTextId(m->data.tour));
    case 5005005:
        return ref(i, 0, TourSecondLineTextId(m->data.tour));
    case 5005006:
        return ref(i, 0, tour_course(m, 1) + TEXT_COURSE_SHORT);
    case 5005013: case 5005014: case 5005015: case 5005016: case 5005017:
        return ref(i, 0, tour_course(m, id - 5005011) + TEXT_COURSE_SHORT);
    case 5005009:
        return ref(i, 0, (m->data.tour != CUSTOM_TOUR ? rec->tourCarLevel[m->data.tour]
                                                      : rec->carClass[m->data.car]) + TEXT_CLASS);
    case 5006005:
        return ref(i, 0, sub->customCarLevel + 3002001);
    case 5006014:
        return number(i, 0, "%d", m->data.customCourseCount);
    case 6034002:
        return ref(i, 0, m->raceLevel + TEXT_CLASS);
    case 6061002:
        SwgDrawTextScaled(i->text, i->x, i->y, 1.0f, 1.0f, r, g, b, a, 6061002, 480,
                          (void *const *)m->base.textures);
        return 1;
    }
    return draw_wireless(i, id);
}
