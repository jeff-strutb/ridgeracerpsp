/* RacePace.c: the other cars of a race, picked from the car table or taken from the wireless session,
   and the pace of the computer's cars, read from the tables "ComCarPace" and "Pace_<race>". */
#include <stdio.h>

#include "race/CarModel.h"
#include "race/StartingGrid.h"
#include "sequence/RacePace.h"
#include "sequence/SequenceManager.h"
#include "system/NetSession.h"

RaceCars g_rivalCars;
ComcarPace g_comcarPace;

static int race_byte(const char *col, const char *race)
{
    return *(const uint8_t *)CDataBase_Get(&g_raceDataBase, col, race, 0, 0);
}

static int car_byte(const char *col, const char *car)
{
    return *(const uint8_t *)CDataBase_Get(&g_carDataBase, col, car, 0, 0);
}

static DbRow car_by_number(int row)
{
    CDataBase *t = &g_carDataBase;

    return DbFindRow(t, CDataBase_Lookup(t, NULL, row, t->rowName, t->rows), 0);
}

/* The car a race names in one of its columns. */
static DbRow named_rival(const char *col, const char *race)
{
    return DbFindRow(&g_carDataBase, CDataBase_Get(&g_raceDataBase, col, race, 0, 0), 0);
}

/* The car whose number in the menus is num. */
static DbRow car_by_select_number(int num)
{
    int row;

    for (row = 0; row < (int)g_carDataBase.rows; row++)
        if (num == *(const uint8_t *)CDataBase_Get(&g_carDataBase, "SelectNum", NULL, 0, row))
            break;
    return car_by_number(row);
}

/* A car's name. Cars of one name share the text itself, so the addresses compare. */
static const char *car_name(const char *car)
{
    return CDataBase_Get(&g_carDataBase, "CarName", car, 0, 0);
}

/* The colours of a player as the session sends them: the body's as 5, 6 and 5 bits in the upper half
   of the word, the lights' as 5, 5 and 5 in the lower, where bit 15 says that there are none. */
static int body_colour(uint32_t c)
{
    if (c & 0x8000)
        return -1;
    return (int)(((c >> 27) * 255 / 31 << 16) + ((c >> 21 & 63) * 255 / 63 << 8) + (c >> 16 & 31) * 255 / 31);
}

static int light_colour(uint32_t c)
{
    if (c & 0x8000)
        return -1;
    return (int)(((c >> 10 & 31) * 255 / 31 << 16) + ((c >> 5 & 31) * 255 / 31 << 8) + (c & 31) * 255 / 31);
}

static bool runs_by_pace(const char *race)
{
    int number = race_byte("SequenceNumber", race);

    return number == 1 || number == 4 || number == 5;
}

void RaceCars_Init(RaceCars *self)
{
    memset(self, 0, sizeof *self);
    RaceCars_Clear(self);
}

/* @from 0x03fe80
   A class of 0 means that the race names its rivals itself. Otherwise every car of the class is a
   candidate with a score, and each place takes one of the lowest at random. Being picked costs a car 9,
   and every car of the same name 3; after nine different cars, or three different names, those not
   picked yet are out. The colours are dealt the same way, the player's own pair starting one
   behind; cars of class 7 keep theirs. */
void RaceCars_MakeFromTable(RaceCars *self, uint32_t seed, const DbRow *sequence, int bodyColour, int lightColour)
{
    enum { CARS = 13, COLOURS = 24, PICKED_CAR = 9, PICKED_NAME = 3, OUT = 999 };
    const DbRow race = *sequence;
    int32_t score[CARS] = { 0 };
    DbRow candidate[CARS] = { { NULL, 0 } };
    bool picked[CARS] = { false };
    bool namePicked[CARS] = { false };
    int32_t used[COLOURS];
    int32_t n = 0, colours = COLOURS;
    int names = 0, cars = 0;

    self->sequence = race;
    self->seed = seed;
    self->carClass = race_byte("CCar_Level", race.name);
    self->rivalCount = race_byte("CCar_Num", race.name);
    self->hostNameIndex = 13;
    if (runs_by_pace(race.name))
        LoadComcarPace(race_byte("CCar_Each", race.name));

    if (!self->carClass) {
        candidate[0] = named_rival("CCar_Rival0", race.name);
        candidate[1] = named_rival("CCar_Rival1", race.name);
        n = 2;
    } else {
        for (int row = 0; row < (int)g_carDataBase.rows; row++) {
            DbRow car = car_by_number(row);

            if (car_byte("Class", car.name) == self->carClass) {
                candidate[n++] = car;
                if (n == CARS)
                    break;
            }
        }
    }

    for (int k = 0; k < self->rivalCount; k++) {
        int s = PickRandomLowest(self, score, &n);
        const char *name;

        self->cars[k] = candidate[s];
        self->nameIndex[k] = race_byte("SequenceNumber", race.name) == 5 ? (k + 11) % 12 : k;
        score[s] += PICKED_CAR;
        if (!picked[s]) {
            picked[s] = true;
            if (cars < 8) {
                cars++;
            } else {
                for (int j = 0; j < n; j++)
                    if (!picked[j])
                        score[j] += OUT;
            }
        }
        name = car_name(self->cars[k].name);
        if (!namePicked[s]) {
            for (int j = 0; j < n; j++)
                if (name == car_name(candidate[j].name)) {
                    namePicked[j] = true;
                    score[j] += PICKED_NAME;
                }
            if (names < 2) {
                names++;
            } else {
                for (int j = 0; j < n; j++)
                    if (!namePicked[j])
                        score[j] += OUT;
            }
        } else {
            for (int j = 0; j < n; j++)
                if (name == car_name(candidate[j].name))
                    score[j] += PICKED_NAME;
        }
    }
    if (race_byte("CCar_Each", race.name)) {
        if (!self->carClass) {
            self->cars[0] = named_rival("CCar_Rival0", race.name);
            self->cars[1] = named_rival("CCar_Rival1", race.name);
            self->cars[2] = named_rival("CCar_Rival2", race.name);
        }
        self->nameIndex[0] = 22;
        self->nameIndex[1] = 23;
        self->nameIndex[2] = 24;
        self->hostNameIndex = 25;
    }
    for (int k = self->rivalCount; k < CARS; k++) {
        self->cars[k] = (DbRow){ NULL, 0 };
        self->colour565[k] = -1;
        self->colour555[k] = -1;
        self->nameIndex[k] = -1;
    }

    for (int i = 0; i < COLOURS; i++)
        used[i] = (int)GetBodyColourPacked(i) == bodyColour && (int)GetLightColourPacked(i) == lightColour;
    for (int k = 0; k < self->rivalCount; k++) {
        if (car_byte("Class", self->cars[k].name) == 7) {
            self->colour565[k] = -1;
            self->colour555[k] = -1;
        } else {
            int s = PickRandomLowest(self, used, &colours);

            self->colour565[k] = (int)GetBodyColourPacked(s);
            self->colour555[k] = (int)GetLightColourPacked(s);
            used[s]++;
        }
    }
}

/* @from 0x0408b8
   As the original has it, the first other player's name takes the place of this console's own in names,
   and the last loop empties the session number of one place only, the one after the last player. */
void RaceCars_MakeFromLink(RaceCars *self, const CStartingGridManager *grid)
{
    const NetEntry *member = g_netSession.ent;
    int j = 0;

    self->rivalCount = CNetSession_CountMembers(&g_netSession) - 1;
    self->hostLinkId = member[0].number;
    self->hostNameIndex = grid->pos[(int)member[0].number] + 13;
    strcpy(self->names[0], member[0].name);
    for (int i = 1; i < NET_MEMBERS; i++) {
        const NetEntry *e = &member[i];

        if (!e->present)
            continue;
        self->cars[j] = car_by_select_number(e->car);
        self->colour565[j] = body_colour(e->colours);
        self->colour555[j] = light_colour(e->colours);
        self->linkId[j] = e->number;
        self->nameIndex[j] = grid->pos[(int)e->number] + 13;
        strcpy(self->names[j], e->name);
        j++;
    }
    for (int k = self->rivalCount; k < 13; k++) {
        self->cars[k] = (DbRow){ NULL, 0 };
        self->colour565[k] = -1;
        self->colour555[k] = -1;
        self->nameIndex[k] = -1;
        self->linkId[j] = -1;
    }
}

/* @from 0x040c90 */
void LoadPacePackage(void)
{
    const char *race = g_sequence.race.name;
    char name[64];

    if (race && runs_by_pace(race)) {
        snprintf(name, sizeof name, "Pace_%s", race);
        CSequence_RequestScene(&g_sequence, name);
    }
}

/* @from 0x040dfc */
void LoadComcarPace(int firstThree)
{
    ReadComcarPaceTables(&g_comcarPace, CSequence_FindNamedData(&g_sequence, "ComCarPace"), firstThree);
}

/* @from 0x040e44 */
int PickRandomLowest(RaceCars *self, const int32_t *vals, const int32_t *n)
{
    int list[256];
    int best = 99999;
    int count = 0;

    list[0] = -1;
    for (int j = 0; j < *n; j++) {
        if (vals[j] < best) {
            best = vals[j];
            list[0] = j;
            count = 1;
        } else if (vals[j] == best) {
            list[count++] = j;
        }
    }
    self->seed = self->seed * 0x19660d + 0x3c6ef35f;
    return list[(int)((float)(int)(self->seed >> 8) * 5.9604645e-08f * (float)count)];
}

/* A number of the pace tables, by column and columns on. */
static float pace_short(ComcarPace *self, const char *col, int add)
{
    return (float)DbShort(CDataBase_Get(&self->base, col, NULL, add, 0));
}

/* @from 0x041030
   The rates are thousandths. */
void ReadComcarPaceTables(ComcarPace *self, const void *data, int firstThree)
{
    CDataBase_Set(&self->base, (void *)data);
    self->behindRate = pace_short(self, "BHD_RATE", 0) * 0.001f;
    self->behindDistMin = pace_short(self, "BHD_DIST_MIN", 0);
    self->behindDistMax = pace_short(self, "BHD_DIST_MAX", 0);
    self->behindSlope = (1.0f - self->behindRate) / (self->behindDistMax - self->behindDistMin);
    self->forwardRate = pace_short(self, "FWD_RATE", 0) * 0.001f;
    self->forwardDistMin = pace_short(self, "FWD_DIST_MIN", 0);
    self->forwardDistMax = pace_short(self, "FWD_DIST_MAX", 0);
    self->forwardSlope = (self->forwardRate - 1.0f) / (self->forwardDistMax - self->forwardDistMin);
    for (int c = 0; c < 13; c++) {
        self->dashTime[c] = (float)*(const uint8_t *)CDataBase_Get(&self->base, "DSH_TIME_00", NULL, c, 0);
        self->dashRate[c] = pace_short(self, "DSH_RATE_00", c) * 0.001f;
        self->normalRate[c] = pace_short(self, "NRM_RATE_00", c) * 0.001f;
    }
    self->easyPaceBase = pace_short(self, "EASY_PACE_BASE", 0) * 0.001f;
    self->easyPaceRatio = pace_short(self, "EASY_PACE_RATIO", 0) * 0.001f;
    self->easyPaceOffset = pace_short(self, "EASY_PACE_OFFSET", 0) * 0.001f;

    self->bestCars[0] = self->bestCars[1] = self->bestCars[2] = -1;
    for (int j = 0; j < 3; j++) {
        float best = 0.0f;

        for (int i = 0; i < (firstThree ? 3 : 13); i++)
            if (best < self->normalRate[i] && i != self->bestCars[0] && i != self->bestCars[1]) {
                self->bestCars[j] = i;
                best = self->normalRate[i];
            }
    }
}

/* @from 0x040f54 0x040ff0 0x041010 */
void RacePace_InitStatics(void)
{
    RaceCars_Init(&g_rivalCars);
    memset(&g_comcarPace, 0, sizeof g_comcarPace);
    CDataBase_Init(&g_comcarPace.base);
}
