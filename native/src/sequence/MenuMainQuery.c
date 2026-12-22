/* MenuMainQuery.c: what the main menu's movie asks about the game. */
#include <stddef.h>
#include <string.h>

#include "MenuInt.h"
#include "sequence/MenuMain.h"
#include "sound/MenuBgm.h"
#include "system/Pad.h"

#define OWNER (((CMainMenuSub *)self)->owner)

enum { TOUR_WON = 10, CUSTOM_TOUR = 255, REVERSED = 24 };
enum { PRIZE_CAR = 1, PRIZE_COURSE = 2, PRIZE_TYPE3 = 3, PRIZE_TYPE4 = 4 };

/* A flag that is asked for once. */
static int take_flag(bool *flag)
{
    bool was = *flag;
    *flag = false;
    return was;
}

/* The tour just won gave a prize of a type. */
static int prize_is(const CMainMenu *m, int type) { return m->record.tourPrizeType[m->wonTour] == type; }

/* Whether the points of the tour just won passed a mark. */
static int passed(const CMainMenu *m, int mark)
{
    return m->progress.cp - m->record.tourRaces[m->wonTour] < mark && m->progress.cp >= mark;
}

/* Every tour (of a type, 0 for all) is won. */
static int all_won(const CMainMenu *m, int type)
{
    for (int i = 1; i < m->record.tourCount; i++)
        if ((!type || m->record.tourType[i] == type) && m->progress.base.tourProgress[i] != TOUR_WON)
            return 0;
    return 1;
}

/* The first tour won whose win has not been shown. */
static int next_won_tour(CMainMenu *m)
{
    m->wonTour = 0;
    for (int i = 1; i < m->record.tourCount; i++)
        if (m->progress.base.tourProgress[i] == TOUR_WON && !m->data.tourFinishShown[i]) {
            m->data.tourFinishShown[i] = 1;
            m->wonTour = i;
            return i;
        }
    return 0;
}

static int list_new_courses(CMainMenu *m)
{
    memset(&m->newCourses, 0, sizeof m->newCourses);
    for (int i = 1; i < m->record.courseCount; i++)
        if (m->progress.courseUnlocked[i] && !m->data.courseUnlockShown[i]) {
            m->data.courseUnlockShown[i] = true;
            if (m->newCourses.count < RR_COUNT(m->newCourses.item))
                m->newCourses.item[m->newCourses.count++] = i;
        }
    return m->newCourses.count;
}

/* The tours that the points of the last win opened, the last one first. */
static void list_new_tours(CMainMenu *m)
{
    int32_t reached[RR_COUNT(m->newTours.item)];
    int n = 0;
    memset(&m->newTours, 0, sizeof m->newTours);
    for (int i = 1; i < m->record.tourCount; i++)
        if (passed(m, m->record.tourQualifyCP[i]) && n < RR_COUNT(reached))
            reached[n++] = i;
    for (int i = 0; i < n; i++)
        m->newTours.item[n - 1 - i] = reached[i];
    m->newTours.count = n;
}

/* The distances driven that have not been shown. */
static int list_distance_prizes(CMainMenu *m)
{
    static const uint32_t step[8] = { 50, 100, 333, 765, 1000, 1250, 1500, 2000 };
    uint32_t kilometres = (uint32_t)(int64_t)((double)m->progress.base.distanceMiles * 1.609344);
    memset(&m->distancePrizes, 0, sizeof m->distancePrizes);
    for (int i = 0; i < 8; i++)
        if (!m->data.distancePrizeShown[i] && kilometres >= step[i]) {
            m->data.distancePrizeShown[i] = true;
            m->distancePrizes.item[m->distancePrizes.count++] = i + 1;
        }
    return m->distancePrizes.count;
}

/* The cars newly open; the music stops while they are shown. */
static int list_new_cars(CMainMenu *m)
{
    memset(&m->newCars, 0, sizeof m->newCars);
    m->viewerIndex = 0;
    for (int i = 1; i < m->record.carCount; i++)
        if (m->progress.carUnlocked[i] && !m->data.carUnlockShown[i]) {
            m->data.carUnlockShown[i] = true;
            m->newCars.item[m->newCars.count++] = i;
        }
    if (m->newCars.count)
        CMenuBgm_Stop(&g_menuBgm);
    return m->newCars.count;
}

/* The custom tour's number is past the lists: the original reads the byte that lies there, within the same
   record. */
static int tour_byte(const StartMenuRecord *rec, size_t list, int tour) { return ((const uint8_t *)rec)[list + (size_t)tour]; }

/* @from 0x06cfec */
int MainMenuAnswerQuery(CSwgSub *self, int id)
{
    CMainMenu *m = OWNER;
    const StartMenuRecord *rec = &m->record;
    const int won = m->wonTour;

    switch (id) {
    case 1:
        return m->save.dataPresent;
    case 2: {
        int result = m->keyboardResult;
        m->keyboardResult = 0;
        return result;
    }
    case 3:
    case 45:
        return m->data.mode;
    case 4:
        return m->options.titleMenuFlag;
    case 5: case 74: case 77: case 78: case 79:
        return take_flag(&m->base.eventPending);
    case 7:                             /* every tour is won */
        return won ? all_won(m, 0) : 0;
    case 8:
        return 1;
    case 9:                             /* a custom tour is set up */
        return m->data.tour == CUSTOM_TOUR && m->data.customTourMinutes;
    case 11:
        return m->options.query11Answer;
    case 12:
        if (m->data.query12Answered)
            return 1;
        m->data.query12Answered = true;
        return 0;
    case 13:
        return take_flag(&m->openedAtTours);
    case 14:
        return next_won_tour(m);
    case 15:                            /* the type of the tour won, when every tour of that type is */
        return won && all_won(m, rec->tourType[won]) ? rec->tourType[won] : 0;
    case 16:
        return prize_is(m, PRIZE_CAR);
    case 17:
        return prize_is(m, PRIZE_CAR) ? rec->tourPrize[won] : 0;
    case 18:
        return prize_is(m, PRIZE_COURSE);
    case 19:
        return prize_is(m, PRIZE_COURSE) ? rec->tourPrize[won] : 0;
    case 20:
        return prize_is(m, PRIZE_TYPE3);
    case 21:
        return prize_is(m, PRIZE_TYPE3) ? rec->tourPrize[won] : 0;
    case 22:
        return prize_is(m, PRIZE_TYPE4);
    case 23:
        return prize_is(m, PRIZE_TYPE4) ? rec->tourPrize[won] : 1;
    case 24:
        return won ? list_new_courses(m) : 0;
    case 25:
        return won && m->newCourses.count > 0 ? m->newCourses.item[--m->newCourses.count] : 0;
    case 26:                            /* the win opened the second or third type of tour */
        return won && (passed(m, rec->minQualifyCP[0]) || passed(m, rec->minQualifyCP[1]));
    case 27:                            /* which type it opened */
        if (won)
            for (int i = 0; i < 3; i++)
                if (passed(m, rec->minQualifyCP[i]))
                    return i + 2;
        return 0;
    case 28:
        if (won)
            list_new_tours(m);
        return 0;
    case 29:
        return won && m->newTours.count > 0 ? m->newTours.item[--m->newTours.count] : 0;
    case 30:
        return list_distance_prizes(m);
    case 31:
        return m->distancePrizes.count > 0 ? m->distancePrizes.item[--m->distancePrizes.count] : 0;
    case 32:
        return 0;
    case 33:                            /* the highest type of tour open */
        for (int i = 2; i >= 0; i--)
            if (m->progress.cp >= rec->minQualifyCP[i])
                return i + 2;
        return 1;
    case 41:                            /* the course, whichever way round */
    case 68:
        return m->data.course > REVERSED ? m->data.course - REVERSED : m->data.course;
    case 42:
        return m->data.car;
    case 43:
        return m->carLevel;
    case 47:
        return (g_padReader.buttons & PAD_SELECT) && m->data.gameCompleted;
    case 48:
        return m->data.tour;
    case 49:
        return 0;
    case 50:
        return tour_byte(rec, offsetof(StartMenuRecord, tourType), m->data.tour);
    case 52:
        return m->options.autoSave;
    case 58:
        return m->options.padLayout;
    case 59:
        return m->player.track;
    case 61:
        return m->options.soundVolumeCh1;
    case 62:
        return m->options.soundVolumeCh0;
    case 63:
        return m->options.soundVolumeCh2;
    case 66:
        return !m->miniGameRunning;
    case 69:
        return m->data.showGhost;
    case 71:
        return list_new_cars(m);
    case 72:
        return !m->viewerWaiting;
    case 73:
        if (!m->viewerFilesIn)
            return 1;
        m->viewerFilesIn = false;
        m->viewerWaiting = false;
        return 0;
    case 84: {                          /* the last car is open and has not been shown */
        int last = rec->carCount - 1;
        return m->progress.carUnlocked[last] && !m->data.carUnlockShown[last];
    }
    case 85:
        return m->disc;
    case 86:
        return m->data.gameCompleted;
    case 87:                            /* there are more new cars to show */
        m->viewerDone = m->viewerIndex != m->newCars.count;
        return m->viewerDone;
    case 201:
        ResetWirelessMenuState(m);
        return 0;
    case 202:
        return take_flag(&m->joinReply);
    case 203:
        return m->raceList.count;
    case 204:
        return m->racePermitted;
    case 206:
        return m->joinReply;
    case 207:
        return m->raceList.group ? m->raceList.group[m->raceRow] : 0;
    case 208:
        return m->entryList.count;
    case 209:
        return m->sessionClosed;
    case 210:
        return take_flag(&m->linkReported);
    case 211:
        return m->linkUsable;
    case 222:
        return 8;
    case 250:
        return tour_byte(rec, offsetof(StartMenuRecord, tourCarLevel), m->data.tour);
    }
    return 0;
}

/* @from 0x06dac0
   Questions about an entry of a list. */
int MainMenuAnswerEntryQuery(CSwgSub *self, int id, int entry)
{
    const CMainMenu *m = OWNER;
    const StartMenuRecord *rec = &m->record;

    switch (id) {
    case 34:                            /* no car of this class can be had yet */
        if (entry < 1 || entry > 7)
            return 0;
        for (int i = 1; i < rec->carCount; i++)
            if (m->progress.carUnlocked[i] && m->data.carUnlockShown[i] && rec->carClass[i] == entry)
                return 0;
        return 1;
    case 35:                            /* a tour's progress, 11 while its points are not reached */
        if (entry < 0)
            return 0;
        return m->progress.cp < rec->tourQualifyCP[entry] ? 11 : m->progress.base.tourProgress[entry];
    case 36:                            /* the game has a car good enough for the tour */
        for (int i = 1; i < rec->carCount; i++)
            if (rec->carClass[i] >= rec->tourCarLevel[entry])
                return 1;
        return 0;
    case 40:                            /* a course that is closed, or whose opening was not shown */
        return entry >= 0 && !(m->progress.courseUnlocked[entry] && m->data.courseUnlockShown[entry]);
    case 44:                            /* the same of a car */
        return entry >= 0 && !(m->progress.carUnlocked[entry] && m->data.carUnlockShown[entry]);
    case 64:
        return entry >= 0 ? rec->carMaker[entry] + 1 : 0;
    case 51:
    case 65:
        return entry >= 0 ? rec->tourRaces[entry] : 0;
    case 38:
    case 83:                            /* prizes: 1 to 6 of the third type of tour, 7 to 9 of the fourth, 100 the
                                           whole game */
        if (entry >= 0 && entry < 7)
            return m->progress.type3PrizeWon[entry];
        if (entry >= 7 && entry < 10)
            return m->progress.type4PrizeWon[entry - 6];
        return entry == 100 && m->data.gameCompleted;
    }
    return 0;
}
