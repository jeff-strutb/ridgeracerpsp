/* MenuData.c: the settings objects of the menus, the tables of tours, courses and cars the menus
   show, and the music player's lists. */
#include <stdlib.h>

#include "system/DataBase.h"
#include "sequence/MenuData.h"
#include "sequence/StartMenu.h"

/* A cell of one, two or four bytes; the menus' small numbers are unsigned bytes. */
static int cell_byte(CDataBase *db, const char *col, const char *row)
{
    return *(const uint8_t *)CDataBase_Get(db, col, row, 0, 0);
}

static int cell_short(CDataBase *db, const char *col, const char *row)
{
    return DbShort(CDataBase_Get(db, col, row, 0, 0));
}

/* The name of a table's row i. */
static const char *row_name(CDataBase *db, int i)
{
    return DbFindRow(db, CDataBase_Lookup(db, NULL, i, db->rowName, db->rows), 0).name;
}

/* @from 0x076f98
   Reads every car, course and tour of the tables into the record. The tours are the races of kind 4
   and 5: each race names its tour and its course. A tour's prize is a car (type 1), or a maker and
   a grade in one number (type 2). */
void LoadStartMenuRecord(StartMenuRecord *s)
{
    static const char *const classTime[8] = {
        NULL, "CLASS1TIME", "CLASS2TIME", "CLASS3TIME", "CLASS4TIME", "CLASS5TIME", "CLASS6TIME", "CLASS7TIME"
    };
    CDataBase *cars = &g_carDataBase, *courses = &g_courseDataBase, *races = &g_raceDataBase;

    ClearStartMenuRecord(s);

    s->carCount = 0;
    for (int i = 0; i < (int)cars->rows; i++) {
        const char *car = row_name(cars, i);
        int k = cell_byte(cars, "SelectNum", car);

        s->carClass[k] = cell_byte(cars, "Class", car);
        s->carMaker[k] = cell_byte(cars, "SelectMaker", car);
        s->carGrade[k] = cell_byte(cars, "Grade", car);
        s->carDriftType[k] = cell_byte(cars, "DriftType", car);
        s->carTextId[k] = DbInt(CDataBase_Get(cars, "SelectTextID", car, 0, 0));
        s->carMaxSpeed[k] = cell_short(cars, "SelectMaxSpeed", car);
        if (s->carCount < k)
            s->carCount = k;
    }
    s->carCount++;

    s->courseCount = 0;
    for (int i = 0; i < (int)courses->rows; i++) {
        const char *course = row_name(courses, i);
        int k = cell_byte(courses, "SelectNum", course);

        s->courseLength[k] = cell_short(courses, "SelectLength", course);
        if (s->courseCount < k)
            s->courseCount = k;
        for (int c = 1; c < 8; c++)
            s->courseClassTime[c][k] = cell_short(courses, classTime[c], course) * 1000;
        s->courseRow[k] = course;
    }
    s->courseCount++;

    s->minQualifyCP[0] = 255;
    s->minQualifyCP[1] = 255;
    s->minQualifyCP[2] = 255;
    s->tourCount = 0;
    int lastTour = 0, raceInTour = 0;
    for (int i = 0; i < (int)races->rows; i++) {
        const char *race = row_name(races, i);
        int number = cell_byte(races, "SequenceNumber", race);

        if (number != 4 && number != 5)
            continue;
        int tour = cell_byte(races, "TourNum", race);
        s->tourRaces[tour]++;
        s->tourQualifyCP[tour] = cell_byte(races, "QualifyCP", race);
        s->tourCarLevel[tour] = cell_byte(races, "MyCar_Level", race);
        s->tourPrizeType[tour] = cell_byte(races, "PrizeType", race);
        s->tourPrize[tour] = cell_byte(races, "Prize", race);
        if (lastTour != tour) {
            raceInTour = 0;
            lastTour = tour;
        }
        raceInTour++;
        if (s->tourCount < tour)
            s->tourCount = tour;
        const char *course = DbFindRow(courses, CDataBase_Get(races, "CourseNumber", race, 0, 0), 0).name;
        s->tourCourse[tour][raceInTour] = cell_byte(courses, "SelectNum", course);
        int type = s->tourType[tour] = cell_byte(races, "TourType", race);
        if (type >= 2 && type <= 4) {
            int cp = cell_byte(races, "QualifyCP", race);
            if (cp < s->minQualifyCP[type - 2])
                s->minQualifyCP[type - 2] = cp;
        }
    }
    s->tourCount++;

    for (int i = 0; i < s->tourCount; i++) {
        if (s->tourPrizeType[i] == 1) {
            s->carPrizeTour[s->tourPrize[i]] = i;
        } else if (s->tourPrizeType[i] == 2) {
            int code = s->tourPrize[i] + 1;
            int maker = code / 2;
            int grade = code % 2 + 1;

            for (int j = 1; j < s->carCount - 4; j++)
                if (maker == s->carMaker[j] && grade == s->carGrade[j])
                    s->carPrizeTour[j] = i;
        }
    }
}

/* ---- the music player's texts ---- */
/* @from 0x077b0c
   Tracks 1 to 6 of the five discs are numbered through, and each disc's seventh follows them all. */
int MusicTrackNumber(const MusicText *t, int disc, int track)
{
    (void)t;
    if (disc == 6)
        return 255;
    if (disc < 1 || disc > 5 || track < 1 || track > 7)
        return 0;
    return track == 7 ? 30 + disc : 6 * (disc - 1) + track;
}

/* @from 0x077d38 */
int RaceMusicMenuForCourse(const MusicText *t, int n)
{
    static const uint8_t order[12] = { 7, 9, 4, 10, 3, 5, 8, 11, 2, 6, 1, 12 };

    (void)t;
    return n < 1 || n > 48 ? 0 : order[(n - 1) % 12];
}

/* @from 0x077dc4 */
int MusicMenuTextId(const MusicText *t, int n)
{
    (void)t;
    return n + 0x01036e10;
}

/* @from 0x077dd4 */
int MusicDiscNameTextId(const MusicText *t, int n)
{
    (void)t;
    return n + 0x01038198;
}

/* @from 0x077de4
   A disc's track numbered 255 (the shuffle of disc 6) has no text of its own: the original read
   beyond the lists for it, and the menus never ask. */
int MusicTrackTextId(const MusicText *t, int disc, int track, int which)
{
    return MusicTextEntry(t, MusicTrackNumber(t, disc, track), which);
}

/* @from 0x077e74 */
int MusicTextEntry(const MusicText *t, int n, int which)
{
    if (n < 0 || n >= RR_COUNT(t->title))
        return 0;
    switch (which) {
    case 0:
        return t->title[n];
    case 1:
        return t->artist[n];
    case 2:
        return t->third[n];
    }
    return 0;
}

/* @from 0x077ecc */
void FillMusicTextTable(MusicText *t)
{
    /* The artists of tracks 1 to 30, as places in the texts from 0x010375e0. */
    static const uint8_t artist[31] = {
        0, 1, 2, 3, 4, 5, 6, 3, 6, 7, 8, 9, 10, 1, 1, 2, 5, 8, 9, 15, 16, 17, 18, 19, 19, 19, 19, 19, 20, 20, 20
    };

    memset(t, 0, sizeof *t);
    for (int i = 1; i < 36; i++)
        t->title[i] = i + 0x010371ff;
    for (int i = 1; i < 31; i++)
        t->third[i] = i + 0x06f95eb0;
    for (int i = 31; i < 36; i++)
        t->third[i] = 0x06f95edb;
    for (int i = 1; i < 31; i++)
        t->artist[i] = artist[i] + 0x010375e0;
}

/* ---- the base ----
   A constructor empties the object first: the original left whatever its Reset does not set as the
   stack had it. */
/* The base is abstract, so its vtable has no Reset; no object keeps it. */
static const CMenuDataVtbl g_CMenuDataVtbl = { CMenuData_Fini, CMenuData_Delete, NULL };

/* @from 0x078078 0x078088 */
void CMenuData_Init(CMenuData *self)
{
    self->vt = &g_CMenuDataVtbl;
}

/* @from 0x078098 0x0780a8 */
void CMenuData_Fini(CMenuData *self)
{
    self->vt = &g_CMenuDataVtbl;
}

/* @from 0x0780b8 */
void CMenuData_Delete(CMenuData *self)
{
    CMenuData_Fini(self);
    free(self);
}

/* @from 0x0780e0 */
int CMenuData_Type(const CMenuData *self)
{
    return self->type;
}

/* ---- CTextureMenuData ---- */
const CMenuDataVtbl g_CTextureMenuDataVtbl = {
    (void (*)(CMenuData *))CTextureMenuData_Fini,
    (void (*)(CMenuData *))CTextureMenuData_Delete,
    (void (*)(CMenuData *))CTextureMenuData_Reset,
};

/* @from 0x0780e8 0x07813c */
void CTextureMenuData_Init(CTextureMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CTextureMenuDataVtbl;
    CTextureMenuData_Reset(self);
}

/* @from 0x078190 0x0781b8 */
void CTextureMenuData_Fini(CTextureMenuData *self)
{
    self->base.vt = &g_CTextureMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x0781e0 */
void CTextureMenuData_Delete(CTextureMenuData *self)
{
    CTextureMenuData_Fini(self);
    free(self);
}

/* @from 0x078218 */
void CTextureMenuData_Reset(CTextureMenuData *self)
{
    self->base.type = MENU_DATA_TEXTURE;
    self->texture = NULL;
}

/* ---- CCarObjMenuData ---- */
const CMenuDataVtbl g_CCarObjMenuDataVtbl = {
    (void (*)(CMenuData *))CCarObjMenuData_Fini,
    (void (*)(CMenuData *))CCarObjMenuData_Delete,
    (void (*)(CMenuData *))CCarObjMenuData_Reset,
};

/* @from 0x078228 0x07827c */
void CCarObjMenuData_Init(CCarObjMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CCarObjMenuDataVtbl;
    CCarObjMenuData_Reset(self);
}

/* @from 0x0782d0 0x0782f8 */
void CCarObjMenuData_Fini(CCarObjMenuData *self)
{
    self->base.vt = &g_CCarObjMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x078320 */
void CCarObjMenuData_Delete(CCarObjMenuData *self)
{
    CCarObjMenuData_Fini(self);
    free(self);
}

/* @from 0x078358 */
void CCarObjMenuData_Reset(CCarObjMenuData *self)
{
    self->base.type = MENU_DATA_CAR_OBJ;
    self->model = NULL;
    self->clut = NULL;
    self->texture = NULL;
    self->cameraPlace = 0;
    self->reflection = NULL;
}

/* ---- CCarGetObjMenuData ---- */
const CMenuDataVtbl g_CCarGetObjMenuDataVtbl = {
    (void (*)(CMenuData *))CCarGetObjMenuData_Fini,
    (void (*)(CMenuData *))CCarGetObjMenuData_Delete,
    (void (*)(CMenuData *))CCarGetObjMenuData_Reset,
};

/* @from 0x078378 0x0783cc */
void CCarGetObjMenuData_Init(CCarGetObjMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CCarGetObjMenuDataVtbl;
    CCarGetObjMenuData_Reset(self);
}

/* @from 0x078420 0x078448 */
void CCarGetObjMenuData_Fini(CCarGetObjMenuData *self)
{
    self->base.vt = &g_CCarGetObjMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x078470 */
void CCarGetObjMenuData_Delete(CCarGetObjMenuData *self)
{
    CCarGetObjMenuData_Fini(self);
    free(self);
}

/* @from 0x0784a8 */
void CCarGetObjMenuData_Reset(CCarGetObjMenuData *self)
{
    self->base.type = MENU_DATA_CAR_GET_OBJ;
    memset(self->file, 0, sizeof self->file);
}

/* ---- CCarGetNumberMenuData ---- */
const CMenuDataVtbl g_CCarGetNumberMenuDataVtbl = {
    (void (*)(CMenuData *))CCarGetNumberMenuData_Fini,
    (void (*)(CMenuData *))CCarGetNumberMenuData_Delete,
    (void (*)(CMenuData *))CCarGetNumberMenuData_Reset,
};

/* @from 0x078508 0x07855c */
void CCarGetNumberMenuData_Init(CCarGetNumberMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CCarGetNumberMenuDataVtbl;
    CCarGetNumberMenuData_Reset(self);
}

/* @from 0x0785b0 0x0785d8 */
void CCarGetNumberMenuData_Fini(CCarGetNumberMenuData *self)
{
    self->base.vt = &g_CCarGetNumberMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x078600 */
void CCarGetNumberMenuData_Delete(CCarGetNumberMenuData *self)
{
    CCarGetNumberMenuData_Fini(self);
    free(self);
}

/* @from 0x078638 */
void CCarGetNumberMenuData_Reset(CCarGetNumberMenuData *self)
{
    self->base.type = MENU_DATA_CAR_GET_NUMBER;
    self->count = 0;
    memset(self->car, 0, sizeof self->car);
}

/* ---- CSaveMenuData ---- */
const CMenuDataVtbl g_CSaveMenuDataVtbl = {
    (void (*)(CMenuData *))CSaveMenuData_Fini,
    (void (*)(CMenuData *))CSaveMenuData_Delete,
    (void (*)(CMenuData *))CSaveMenuData_Reset,
};

/* @from 0x078664 0x0786b8 */
void CSaveMenuData_Init(CSaveMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CSaveMenuDataVtbl;
    CSaveMenuData_Reset(self);
}

/* @from 0x07870c 0x078734 */
void CSaveMenuData_Fini(CSaveMenuData *self)
{
    self->base.vt = &g_CSaveMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07875c */
void CSaveMenuData_Delete(CSaveMenuData *self)
{
    CSaveMenuData_Fini(self);
    free(self);
}

/* @from 0x078794 */
void CSaveMenuData_Reset(CSaveMenuData *self)
{
    self->base.type = MENU_DATA_SAVE;
    self->dataPresent = false;
    self->stickInserted = false;
}

/* ---- CGhostSaveMenuData ---- */
const CMenuDataVtbl g_CGhostSaveMenuDataVtbl = {
    (void (*)(CMenuData *))CGhostSaveMenuData_Fini,
    (void (*)(CMenuData *))CGhostSaveMenuData_Delete,
    (void (*)(CMenuData *))CGhostSaveMenuData_Reset,
};

/* @from 0x0787a8 0x0787fc */
void CGhostSaveMenuData_Init(CGhostSaveMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CGhostSaveMenuDataVtbl;
    CGhostSaveMenuData_Reset(self);
}

/* @from 0x078850 0x078878 */
void CGhostSaveMenuData_Fini(CGhostSaveMenuData *self)
{
    self->base.vt = &g_CGhostSaveMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x0788a0 */
void CGhostSaveMenuData_Delete(CGhostSaveMenuData *self)
{
    CGhostSaveMenuData_Fini(self);
    free(self);
}

/* @from 0x0788d8 */
void CGhostSaveMenuData_Reset(CGhostSaveMenuData *self)
{
    self->base.type = MENU_DATA_GHOST_SAVE;
    self->unusedFlag8 = false;
    self->unusedFlag9 = false;
    self->unusedWord12 = 1;
}

/* ---- CSoundMenuData ---- */
const CMenuDataVtbl g_CSoundMenuDataVtbl = {
    (void (*)(CMenuData *))CSoundMenuData_Fini,
    (void (*)(CMenuData *))CSoundMenuData_Delete,
    (void (*)(CMenuData *))CSoundMenuData_Reset,
};

/* @from 0x0788f4 0x078948 */
void CSoundMenuData_Init(CSoundMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CSoundMenuDataVtbl;
    CSoundMenuData_Reset(self);
}

/* @from 0x07899c 0x0789c4 */
void CSoundMenuData_Fini(CSoundMenuData *self)
{
    self->base.vt = &g_CSoundMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x0789ec */
void CSoundMenuData_Delete(CSoundMenuData *self)
{
    CSoundMenuData_Fini(self);
    free(self);
}

/* @from 0x078a24 */
void CSoundMenuData_Reset(CSoundMenuData *self)
{
    self->unusedWord12 = 1;
    self->base.type = MENU_DATA_SOUND;
    self->unusedWord20 = 0;
    self->unusedWord24 = 0;
    self->unusedFlag8 = false;
    self->unusedWord16 = 0;
}

/* ---- CBestTimeData ---- */
const CMenuDataVtbl g_CBestTimeDataVtbl = {
    (void (*)(CMenuData *))CBestTimeData_Fini,
    (void (*)(CMenuData *))CBestTimeData_Delete,
    (void (*)(CMenuData *))CBestTimeData_Reset,
};

/* @from 0x078a48 0x078a9c */
void CBestTimeData_Init(CBestTimeData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CBestTimeDataVtbl;
    CBestTimeData_Reset(self);
}

/* @from 0x078af0 0x078b18 */
void CBestTimeData_Fini(CBestTimeData *self)
{
    self->base.vt = &g_CBestTimeDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x078b40 */
void CBestTimeData_Delete(CBestTimeData *self)
{
    CBestTimeData_Fini(self);
    free(self);
}

/* @from 0x078b78 */
void CBestTimeData_Reset(CBestTimeData *self)
{
    self->base.type = MENU_DATA_BEST_TIME;
    memset(self->table, 0, sizeof self->table);
}

/* ---- CMainMenuSetData ---- */
const CMenuDataVtbl g_CMainMenuSetDataVtbl = {
    (void (*)(CMenuData *))CMainMenuSetData_Fini,
    (void (*)(CMenuData *))CMainMenuSetData_Delete,
    (void (*)(CMenuData *))CMainMenuSetData_Reset,
};

/* @from 0x078ba4 0x078bf8 */
void CMainMenuSetData_Init(CMainMenuSetData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CMainMenuSetDataVtbl;
    CMainMenuSetData_Reset(self);
}

/* @from 0x078c4c 0x078c74 */
void CMainMenuSetData_Fini(CMainMenuSetData *self)
{
    self->base.vt = &g_CMainMenuSetDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x078c9c */
void CMainMenuSetData_Delete(CMainMenuSetData *self)
{
    CMainMenuSetData_Fini(self);
    free(self);
}

/* @from 0x078cd4 */
void CMainMenuSetData_Reset(CMainMenuSetData *self)
{
    self->base.type = MENU_DATA_MAIN_MENU_SET;
    memset(self->tourProgress, 0, sizeof self->tourProgress);
    self->distanceMiles = 0;
    self->gamesPlayed = 0;
    self->bonusUnlocked = false;
}

/* ---- CMainMenuSetData2 ---- */
const CMenuDataVtbl g_CMainMenuSetData2Vtbl = {
    (void (*)(CMenuData *))CMainMenuSetData2_Fini,
    (void (*)(CMenuData *))CMainMenuSetData2_Delete,
    (void (*)(CMenuData *))CMainMenuSetData2_Reset,
};

/* @from 0x078d1c 0x078d70 */
void CMainMenuSetData2_Init(CMainMenuSetData2 *self)
{
    memset(self, 0, sizeof *self);
    CMainMenuSetData_Init(&self->base);
    self->base.base.vt = &g_CMainMenuSetData2Vtbl;
    CMainMenuSetData2_Reset(self);
}

/* @from 0x078dc4 0x078dec */
void CMainMenuSetData2_Fini(CMainMenuSetData2 *self)
{
    self->base.base.vt = &g_CMainMenuSetData2Vtbl;
    CMainMenuSetData_Fini(&self->base);
}

/* @from 0x078e14 */
void CMainMenuSetData2_Delete(CMainMenuSetData2 *self)
{
    CMainMenuSetData2_Fini(self);
    free(self);
}

/* @from 0x078e4c */
void CMainMenuSetData2_Reset(CMainMenuSetData2 *self)
{
    memset(self->base.tourProgress, 0, sizeof self->base.tourProgress);
    self->base.base.type = MENU_DATA_MAIN_MENU_SET;
    memset(self->carUnlocked, 0, sizeof self->carUnlocked);
    self->carUnlocked[1] = true;
    self->carUnlocked[3] = true;
    self->carUnlocked[2] = true;
    memset(self->courseUnlocked, 0, sizeof self->courseUnlocked);
    self->courseUnlocked[1] = true;
    self->courseUnlocked[3] = true;
    self->courseUnlocked[5] = true;
    self->courseUnlocked[7] = true;
    self->courseUnlocked[9] = true;
    self->courseUnlocked[11] = true;
    memset(self->type3PrizeWon, 0, sizeof self->type3PrizeWon);
    memset(self->type4PrizeWon, 0, sizeof self->type4PrizeWon);
    self->base.bonusUnlocked = false;
    self->base.distanceMiles = 0;
    self->base.gamesPlayed = 0;
    self->cp = 0;
}

/* @from 0x078f20
   Every tour won (10) gives its races as points and its prize, and every tour the courses of the
   races driven in it so far. A prize car of a maker and grade also needs the same car a grade lower. */
void CMainMenuSetData2_ApplyTourProgress(CMainMenuSetData2 *self, const StartMenuRecord *d)
{
    memset(self->carUnlocked, 0, sizeof self->carUnlocked);
    self->carUnlocked[1] = true;
    self->carUnlocked[3] = true;
    self->carUnlocked[2] = true;
    if (self->base.bonusUnlocked && self->base.tourProgress[18] == 10)
        self->carUnlocked[58] = true;
    memset(self->courseUnlocked, 0, sizeof self->courseUnlocked);
    for (int i = 1; i <= 11; i += 2)
        self->courseUnlocked[i] = true;
    memset(self->type3PrizeWon, 0, sizeof self->type3PrizeWon);
    memset(self->type4PrizeWon, 0, sizeof self->type4PrizeWon);
    self->cp = 0;

    for (int i = 1; i < d->tourCount; i++) {
        int progress = self->base.tourProgress[i];

        if (progress == 10) {
            int prize = d->tourPrize[i];

            self->cp += d->tourRaces[i];
            switch (d->tourPrizeType[i]) {
            case 1:
                self->carUnlocked[prize] = true;
                break;
            case 2: {
                int maker = (prize + 1) / 2;
                int grade = (prize + 1) % 2 + 1;

                for (int k = 1; k < d->carCount - 4; k++)
                    if (maker == d->carMaker[k] && grade == d->carGrade[k] && k >= 3 * grade
                        && self->carUnlocked[k - 3 * grade])
                        self->carUnlocked[k] = true;
                break;
            }
            case 3:
                self->type3PrizeWon[prize] = true;
                break;
            case 4:
                self->type4PrizeWon[prize] = true;
                break;
            }
            progress = 6;
        }
        if (progress > 6)
            continue;
        for (int race = progress; race >= 1; race--)
            if (d->tourCourse[i][race])
                self->courseUnlocked[d->tourCourse[i][race]] = true;
    }
}

/* ---- CRaceResultData ---- */
const CMenuDataVtbl g_CRaceResultDataVtbl = {
    (void (*)(CMenuData *))CRaceResultData_Fini,
    (void (*)(CMenuData *))CRaceResultData_Delete,
    (void (*)(CMenuData *))CRaceResultData_Reset,
};

/* @from 0x07924c 0x0792a0 */
void CRaceResultData_Init(CRaceResultData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CRaceResultDataVtbl;
    CRaceResultData_Reset(self);
}

/* @from 0x0792f4 0x07931c */
void CRaceResultData_Fini(CRaceResultData *self)
{
    self->base.vt = &g_CRaceResultDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x079344 */
void CRaceResultData_Delete(CRaceResultData *self)
{
    CRaceResultData_Fini(self);
    free(self);
}

/* @from 0x07937c */
void CRaceResultData_Reset(CRaceResultData *self)
{
    self->base.type = MENU_DATA_RACE_RESULT;
    self->place = 1;
    self->car = 1;
    self->course = 1;
    self->tour = 1;
    self->bestLap = -1;
    self->raceTime = 0;
    memset(self->laps, 0, sizeof self->laps);
    self->average = 0;
    memset(self->lapMs, 0, sizeof self->lapMs);
    self->newRecord = false;
    self->race = 1;
    memset(self->text, 0, sizeof self->text);
    self->tourOutcome = 0;
    self->customTourMinutes = 0;
    self->spare = 0;
    self->record = 0;
    self->customTourRaces = 0;
}

/* ---- CWirelessLanSwitchData ---- */
const CMenuDataVtbl g_CWirelessLanSwitchDataVtbl = {
    (void (*)(CMenuData *))CWirelessLanSwitchData_Fini,
    (void (*)(CMenuData *))CWirelessLanSwitchData_Delete,
    (void (*)(CMenuData *))CWirelessLanSwitchData_Reset,
};

/* @from 0x079424 0x079478 */
void CWirelessLanSwitchData_Init(CWirelessLanSwitchData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessLanSwitchDataVtbl;
    CWirelessLanSwitchData_Reset(self);
}

/* @from 0x0794cc 0x0794f4 */
void CWirelessLanSwitchData_Fini(CWirelessLanSwitchData *self)
{
    self->base.vt = &g_CWirelessLanSwitchDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07951c */
void CWirelessLanSwitchData_Delete(CWirelessLanSwitchData *self)
{
    CWirelessLanSwitchData_Fini(self);
    free(self);
}

/* @from 0x079554 */
void CWirelessLanSwitchData_Reset(CWirelessLanSwitchData *self)
{
    self->base.type = MENU_DATA_WIRELESS_LAN_SWITCH;
    self->linkUsable = true;
}

/* ---- CWirelessRaceOpenData ---- */
const CMenuDataVtbl g_CWirelessRaceOpenDataVtbl = {
    (void (*)(CMenuData *))CWirelessRaceOpenData_Fini,
    (void (*)(CMenuData *))CWirelessRaceOpenData_Delete,
    (void (*)(CMenuData *))CWirelessRaceOpenData_Reset,
};

/* @from 0x079568 0x0795bc */
void CWirelessRaceOpenData_Init(CWirelessRaceOpenData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRaceOpenDataVtbl;
    CWirelessRaceOpenData_Reset(self);
}

/* @from 0x079610 0x079638 */
void CWirelessRaceOpenData_Fini(CWirelessRaceOpenData *self)
{
    self->base.vt = &g_CWirelessRaceOpenDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x079660 */
void CWirelessRaceOpenData_Delete(CWirelessRaceOpenData *self)
{
    CWirelessRaceOpenData_Fini(self);
    free(self);
}

/* @from 0x079698 */
void CWirelessRaceOpenData_Reset(CWirelessRaceOpenData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_OPEN;
    self->rank = 0;
    self->group = 1;
    self->color = 1;
}

/* ---- CWirelessRaceOpenOpponentData ---- */
const CMenuDataVtbl g_CWirelessRaceOpenOpponentDataVtbl = {
    (void (*)(CMenuData *))CWirelessRaceOpenOpponentData_Fini,
    (void (*)(CMenuData *))CWirelessRaceOpenOpponentData_Delete,
    (void (*)(CMenuData *))CWirelessRaceOpenOpponentData_Reset,
};

/* @from 0x0796b4 0x079708 */
void CWirelessRaceOpenOpponentData_Init(CWirelessRaceOpenOpponentData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRaceOpenOpponentDataVtbl;
    CWirelessRaceOpenOpponentData_Reset(self);
}

/* @from 0x07975c 0x079784 */
void CWirelessRaceOpenOpponentData_Fini(CWirelessRaceOpenOpponentData *self)
{
    self->base.vt = &g_CWirelessRaceOpenOpponentDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x0797ac */
void CWirelessRaceOpenOpponentData_Delete(CWirelessRaceOpenOpponentData *self)
{
    CWirelessRaceOpenOpponentData_Fini(self);
    free(self);
}

/* @from 0x0797e4 */
void CWirelessRaceOpenOpponentData_Reset(CWirelessRaceOpenOpponentData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_OPEN_OPPONENT;
    self->unusedWord8 = 0;
    self->unusedWord12 = 0;
    self->unusedWord16 = 0;
    self->unusedWord20 = 0;
}

/* ---- CWirelessRaceEntryListData ---- */
const CMenuDataVtbl g_CWirelessRaceEntryListDataVtbl = {
    (void (*)(CMenuData *))CWirelessRaceEntryListData_Fini,
    (void (*)(CMenuData *))CWirelessRaceEntryListData_Delete,
    (void (*)(CMenuData *))CWirelessRaceEntryListData_Reset,
};

/* @from 0x079800 0x079854 */
void CWirelessRaceEntryListData_Init(CWirelessRaceEntryListData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRaceEntryListDataVtbl;
    CWirelessRaceEntryListData_Reset(self);
}

/* @from 0x0798a8 0x0798d0 */
void CWirelessRaceEntryListData_Fini(CWirelessRaceEntryListData *self)
{
    self->base.vt = &g_CWirelessRaceEntryListDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x0798f8 */
void CWirelessRaceEntryListData_Delete(CWirelessRaceEntryListData *self)
{
    CWirelessRaceEntryListData_Fini(self);
    free(self);
}

/* @from 0x079930 */
void CWirelessRaceEntryListData_Reset(CWirelessRaceEntryListData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_ENTRY_LIST;
    self->count = 0;
    memset(self->names, 0, sizeof self->names);
    memset(self->consoleStats, 0, sizeof self->consoleStats);
}

/* ---- CWirelessRaceListData ---- */
const CMenuDataVtbl g_CWirelessRaceListDataVtbl = {
    (void (*)(CMenuData *))CWirelessRaceListData_Fini,
    (void (*)(CMenuData *))CWirelessRaceListData_Delete,
    (void (*)(CMenuData *))CWirelessRaceListData_Reset,
};

/* @from 0x0799cc 0x079a20 */
void CWirelessRaceListData_Init(CWirelessRaceListData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRaceListDataVtbl;
    CWirelessRaceListData_Reset(self);
}

/* @from 0x079a74 0x079a9c */
void CWirelessRaceListData_Fini(CWirelessRaceListData *self)
{
    self->base.vt = &g_CWirelessRaceListDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x079ac4 */
void CWirelessRaceListData_Delete(CWirelessRaceListData *self)
{
    CWirelessRaceListData_Fini(self);
    free(self);
}

/* @from 0x079afc */
void CWirelessRaceListData_Reset(CWirelessRaceListData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_LIST;
    self->count = 0;
    self->car = NULL;
    self->names = NULL;
    self->pct = NULL;
    self->rank = NULL;
    self->group = NULL;
    self->color = NULL;
}

/* ---- CWirelessRacePermData ---- */
const CMenuDataVtbl g_CWirelessRacePermDataVtbl = {
    (void (*)(CMenuData *))CWirelessRacePermData_Fini,
    (void (*)(CMenuData *))CWirelessRacePermData_Delete,
    (void (*)(CMenuData *))CWirelessRacePermData_Reset,
};

/* @from 0x079b24 0x079b78 */
void CWirelessRacePermData_Init(CWirelessRacePermData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRacePermDataVtbl;
    CWirelessRacePermData_Reset(self);
}

/* @from 0x079bcc 0x079bf4 */
void CWirelessRacePermData_Fini(CWirelessRacePermData *self)
{
    self->base.vt = &g_CWirelessRacePermDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x079c1c */
void CWirelessRacePermData_Delete(CWirelessRacePermData *self)
{
    CWirelessRacePermData_Fini(self);
    free(self);
}

/* @from 0x079c54 */
void CWirelessRacePermData_Reset(CWirelessRacePermData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_PERM;
    self->permitted = false;
}

/* ---- CWirelessRaceEntryInfoData ---- */
const CMenuDataVtbl g_CWirelessRaceEntryInfoDataVtbl = {
    (void (*)(CMenuData *))CWirelessRaceEntryInfoData_Fini,
    (void (*)(CMenuData *))CWirelessRaceEntryInfoData_Delete,
    (void (*)(CMenuData *))CWirelessRaceEntryInfoData_Reset,
};

/* @from 0x079c64 0x079cb8 */
void CWirelessRaceEntryInfoData_Init(CWirelessRaceEntryInfoData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRaceEntryInfoDataVtbl;
    CWirelessRaceEntryInfoData_Reset(self);
}

/* @from 0x079d0c 0x079d34 */
void CWirelessRaceEntryInfoData_Fini(CWirelessRaceEntryInfoData *self)
{
    self->base.vt = &g_CWirelessRaceEntryInfoDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x079d5c */
void CWirelessRaceEntryInfoData_Delete(CWirelessRaceEntryInfoData *self)
{
    CWirelessRaceEntryInfoData_Fini(self);
    free(self);
}

/* @from 0x079d94 */
void CWirelessRaceEntryInfoData_Reset(CWirelessRaceEntryInfoData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_ENTRY_INFO;
    self->sessionClosed = false;
}

/* ---- CWirelessRaceEntryData ---- */
const CMenuDataVtbl g_CWirelessRaceEntryDataVtbl = {
    (void (*)(CMenuData *))CWirelessRaceEntryData_Fini,
    (void (*)(CMenuData *))CWirelessRaceEntryData_Delete,
    (void (*)(CMenuData *))CWirelessRaceEntryData_Reset,
};

/* @from 0x079da4 0x079df8 */
void CWirelessRaceEntryData_Init(CWirelessRaceEntryData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRaceEntryDataVtbl;
    CWirelessRaceEntryData_Reset(self);
}

/* @from 0x079e4c 0x079e74 */
void CWirelessRaceEntryData_Fini(CWirelessRaceEntryData *self)
{
    self->base.vt = &g_CWirelessRaceEntryDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x079e9c */
void CWirelessRaceEntryData_Delete(CWirelessRaceEntryData *self)
{
    CWirelessRaceEntryData_Fini(self);
    free(self);
}

/* @from 0x079ed4 */
void CWirelessRaceEntryData_Reset(CWirelessRaceEntryData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_ENTRY;
    self->index = 0;
}

/* ---- CWirelessOpponentListData ---- */
const CMenuDataVtbl g_CWirelessOpponentListDataVtbl = {
    (void (*)(CMenuData *))CWirelessOpponentListData_Fini,
    (void (*)(CMenuData *))CWirelessOpponentListData_Delete,
    (void (*)(CMenuData *))CWirelessOpponentListData_Reset,
};

/* @from 0x079ee4 0x079f38 */
void CWirelessOpponentListData_Init(CWirelessOpponentListData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessOpponentListDataVtbl;
    CWirelessOpponentListData_Reset(self);
}

/* @from 0x079f8c 0x079fb4 */
void CWirelessOpponentListData_Fini(CWirelessOpponentListData *self)
{
    self->base.vt = &g_CWirelessOpponentListDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x079fdc */
void CWirelessOpponentListData_Delete(CWirelessOpponentListData *self)
{
    CWirelessOpponentListData_Fini(self);
    free(self);
}

/* @from 0x07a014 */
void CWirelessOpponentListData_Reset(CWirelessOpponentListData *self)
{
    self->base.type = MENU_DATA_WIRELESS_OPPONENT_LIST;
    self->unusedWord8 = 0;
    self->unusedWord12 = 0;
    self->unusedWord16 = 0;
    self->unusedWord20 = 0;
    self->unusedWord24 = 0;
    self->unusedWord28 = 0;
}

/* ---- CWirelessRaceResultData ---- */
const CMenuDataVtbl g_CWirelessRaceResultDataVtbl = {
    (void (*)(CMenuData *))CWirelessRaceResultData_Fini,
    (void (*)(CMenuData *))CWirelessRaceResultData_Delete,
    (void (*)(CMenuData *))CWirelessRaceResultData_Reset,
};

/* @from 0x07a038 0x07a08c */
void CWirelessRaceResultData_Init(CWirelessRaceResultData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CWirelessRaceResultDataVtbl;
    CWirelessRaceResultData_Reset(self);
}

/* @from 0x07a0e0 0x07a108 */
void CWirelessRaceResultData_Fini(CWirelessRaceResultData *self)
{
    self->base.vt = &g_CWirelessRaceResultDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07a130 */
void CWirelessRaceResultData_Delete(CWirelessRaceResultData *self)
{
    CWirelessRaceResultData_Fini(self);
    free(self);
}

/* @from 0x07a168 */
void CWirelessRaceResultData_Reset(CWirelessRaceResultData *self)
{
    self->base.type = MENU_DATA_WIRELESS_RACE_RESULT;
    self->count = 0;
    memset(self->row, 0, sizeof self->row);
}

/* @from 0x07a19c */
void CWirelessRaceResultData_SortRows(CWirelessRaceResultData *self)
{
    for (int i = 0; i < self->count - 1; i++)
        for (int j = i; j < self->count; j++)
            if (self->row[j].rank < self->row[i].rank) {
                WirelessResult t = self->row[i];
                self->row[i] = self->row[j];
                self->row[j] = t;
            }
}

/* ---- CMainMenuData ---- */
const CMenuDataVtbl g_CMainMenuDataVtbl = {
    (void (*)(CMenuData *))CMainMenuData_Fini,
    (void (*)(CMenuData *))CMainMenuData_Delete,
    (void (*)(CMenuData *))CMainMenuData_Reset,
};

/* @from 0x07a2c0 0x07a314 */
void CMainMenuData_Init(CMainMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CMainMenuDataVtbl;
    CMainMenuData_Reset(self);
}

/* @from 0x07a368 0x07a390 */
void CMainMenuData_Fini(CMainMenuData *self)
{
    self->base.vt = &g_CMainMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07a3b8 */
void CMainMenuData_Delete(CMainMenuData *self)
{
    CMainMenuData_Fini(self);
    free(self);
}

/* @from 0x07a3f0 */
void CMainMenuData_Reset(CMainMenuData *self)
{
    self->base.type = MENU_DATA_MAIN;
    self->mode = 1;
    self->car = 1;
    self->course = 1;
    self->tour = 1;
    self->startPage = 1;
    self->carColor = 1;
    self->race = 1;
    self->bgmMenuNo = 0;
    self->gameCompleted = false;
    self->query12Answered = false;
    self->showGhost = false;
    self->nitroEndless = false;
    for (int i = 0; i < 10; i++)
        self->customCourse[i] = 0;
    self->customCourseCount = 0;
    self->customTourMinutes = 0;
    memset(self->tourFinishShown, 0, sizeof self->tourFinishShown);
    memset(self->carUnlockShown, 0, sizeof self->carUnlockShown);
    memset(self->courseUnlockShown, 0, sizeof self->courseUnlockShown);
    memset(self->distancePrizeShown, 0, sizeof self->distancePrizeShown);
    self->courseUnlockShown[1] = true;
    self->courseUnlockShown[3] = true;
    self->courseUnlockShown[5] = true;
    self->courseUnlockShown[7] = true;
    self->courseUnlockShown[9] = true;
    self->courseUnlockShown[11] = true;
    self->carUnlockShown[1] = true;
    self->carUnlockShown[2] = true;
    self->carUnlockShown[3] = true;
}

/* ---- COptionMenuData ---- */
const CMenuDataVtbl g_COptionMenuDataVtbl = {
    (void (*)(CMenuData *))COptionMenuData_Fini,
    (void (*)(CMenuData *))COptionMenuData_Delete,
    (void (*)(CMenuData *))COptionMenuData_Reset,
};

/* @from 0x07a504 0x07a558 */
void COptionMenuData_Init(COptionMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_COptionMenuDataVtbl;
    COptionMenuData_Reset(self);
}

/* @from 0x07a5ac 0x07a5d4 */
void COptionMenuData_Fini(COptionMenuData *self)
{
    self->base.vt = &g_COptionMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07a5fc */
void COptionMenuData_Delete(COptionMenuData *self)
{
    COptionMenuData_Fini(self);
    free(self);
}

/* @from 0x07a634 */
void COptionMenuData_Reset(COptionMenuData *self)
{
    self->base.type = MENU_DATA_OPTION;
    self->titleMenuFlag = true;
    self->saved15712 = true;
    self->soundVolumeCh1 = 100;
    self->soundVolumeCh0 = 100;
    self->soundVolumeCh2 = 100;
    self->autoSave = false;
    self->padLayout = 1;
    self->gamesPlayed = 0;
    self->gamesWon = 0;
    memset(self->playerName, 0, sizeof self->playerName);
    memset(self->playerText1, 0, sizeof self->playerText1);
    memset(self->playerText2, 0, sizeof self->playerText2);
    self->useMiles = true;
    memset(self->bodyColour, 0, sizeof self->bodyColour);
}

/* ---- CMusicPlayerData ---- */
const CMenuDataVtbl g_CMusicPlayerDataVtbl = {
    (void (*)(CMenuData *))CMusicPlayerData_Fini,
    (void (*)(CMenuData *))CMusicPlayerData_Delete,
    (void (*)(CMenuData *))CMusicPlayerData_Reset,
};

/* @from 0x07a6f0 0x07a744 */
void CMusicPlayerData_Init(CMusicPlayerData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CMusicPlayerDataVtbl;
    CMusicPlayerData_Reset(self);
}

/* @from 0x07a798 0x07a7c0 */
void CMusicPlayerData_Fini(CMusicPlayerData *self)
{
    self->base.vt = &g_CMusicPlayerDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07a7e8 */
void CMusicPlayerData_Delete(CMusicPlayerData *self)
{
    CMusicPlayerData_Fini(self);
    free(self);
}

/* @from 0x07a820 */
void CMusicPlayerData_Reset(CMusicPlayerData *self)
{
    self->base.type = MENU_DATA_MUSIC_PLAYER;
    self->disc = 1;
    self->track = 1;
}

/* ---- CPauseMenuData ---- */
const CMenuDataVtbl g_CPauseMenuDataVtbl = {
    (void (*)(CMenuData *))CPauseMenuData_Fini,
    (void (*)(CMenuData *))CPauseMenuData_Delete,
    (void (*)(CMenuData *))CPauseMenuData_Reset,
};

/* @from 0x07a838 0x07a88c */
void CPauseMenuData_Init(CPauseMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CPauseMenuDataVtbl;
    CPauseMenuData_Reset(self);
}

/* @from 0x07a8e0 0x07a908 */
void CPauseMenuData_Fini(CPauseMenuData *self)
{
    self->base.vt = &g_CPauseMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07a930 */
void CPauseMenuData_Delete(CPauseMenuData *self)
{
    CPauseMenuData_Fini(self);
    free(self);
}

/* @from 0x07a968 */
void CPauseMenuData_Reset(CPauseMenuData *self)
{
    self->base.type = MENU_DATA_PAUSE;
    self->answer = 0;
    self->passedWord12 = 0;
    self->unusedFlag16 = false;
    self->role = 0;
}

/* ---- CResultMenuData ---- */
const CMenuDataVtbl g_CResultMenuDataVtbl = {
    (void (*)(CMenuData *))CResultMenuData_Fini,
    (void (*)(CMenuData *))CResultMenuData_Delete,
    (void (*)(CMenuData *))CResultMenuData_Reset,
};

/* @from 0x07a984 0x07a9d8 */
void CResultMenuData_Init(CResultMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CResultMenuDataVtbl;
    CResultMenuData_Reset(self);
}

/* @from 0x07aa2c 0x07aa54 */
void CResultMenuData_Fini(CResultMenuData *self)
{
    self->base.vt = &g_CResultMenuDataVtbl;
    CMenuData_Fini(&self->base);
}

/* @from 0x07aa7c */
void CResultMenuData_Delete(CResultMenuData *self)
{
    CResultMenuData_Fini(self);
    free(self);
}

/* @from 0x07aab4 */
void CResultMenuData_Reset(CResultMenuData *self)
{
    self->base.type = MENU_DATA_RESULT;
    self->mode = 1;
    self->finished = false;
    self->ghostSavable = false;
    self->isClient = false;
    self->useMiles = false;
}

/* ---- CStartMenuData: the rest of it is in StartMenuData.c ---- */
/* @from 0x07aad8 0x07ab2c */
void CStartMenuData_Init(CStartMenuData *self)
{
    memset(self, 0, sizeof *self);
    CMenuData_Init(&self->base);
    self->base.vt = &g_CStartMenuDataVtbl;
    CStartMenuData_Reset(self);
}
