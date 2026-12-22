/* RaceSetup.c: the setup of a race. What the menus chose is looked up in the race, course and car
   tables and becomes g_setup; from there it goes to the sequence manager, which loads the race, and to
   the rules of the race. The setup and the recorded input of a race together are a replay or a
   ghost, saved here in the PSP game's own format, so either can load what the other saved. */
#include <stdio.h>
#include <stdlib.h>

#include "race/CarModel.h"
#include "race/MapManager.h"
#include "race/NetRacePacket.h"
#include "race/PlayerInputProxy.h"
#include "race/StartingGrid.h"
#include "sequence/InfoBase.h"
#include "sequence/MenuData.h"
#include "sequence/RacePace.h"
#include "sequence/RaceSetup.h"
#include "sequence/SequenceBase.h"
#include "sequence/SequenceManager.h"
#include "sequence/SwgOverlay.h"
#include "sound/Bgm.h"
#include "system/Huffman.h"
#include "system/NetSession.h"

/* The menus' choices. */
int32_t g_chosenMusicMenu;
uint32_t g_chosenSeed;
uint32_t g_chosenRivalSeed;
int32_t g_chosenRecordTime;
int32_t g_chosenRecordLapTime;
int32_t g_chosenRecordSplits[3][3];
int32_t g_chosenPlayers;
int32_t g_chosenCar[2];
int32_t g_chosenCarColour[2];
int32_t g_chosenCarOption[2];
int32_t g_chosenUseMiles;
int32_t g_chosenEmblem[2] = { -1, -1 };
int32_t g_chosenMenuAnswer109 = 1;
int32_t g_chosenCustomTourMinutes = 5;
int32_t g_chosenCustomTourRace = -1;
int32_t g_bgmMenuNo = 1;

/* The race. */
RaceSetup g_setup;
CSequenceBase *g_raceSequence;
CPlayerInputProxy g_playerInputRecord;
CPlayerInputProxy g_ghostInputRecord;
int32_t g_playersSwapped;

CStartingGridManager g_startingGrid;
int32_t g_startingGridCount;
int32_t g_startingGridDue = 1;
uint8_t g_startingGridSteps;

char g_tourRaceName[32];
char g_singleRaceName[32];
char g_timeAttackName[32];
char g_wirelessBattleName[32];

static const DbRow no_row = { NULL, 0 };

enum { MUSIC_PACKMAN = 27, MEMBER_IN_RACE = 6, MEMBER_LEFT = 5 };

/* ---- the tables ---- */
static int race_byte(const char *col, const char *race)
{
    return *(const uint8_t *)CDataBase_Get(&g_raceDataBase, col, race, 0, 0);
}

static DbRow race_by_name(const char *name)
{
    return DbFindRow(&g_raceDataBase, name, 0);
}

static DbRow course_of(const char *race)
{
    return DbFindRow(&g_courseDataBase, CDataBase_Get(&g_raceDataBase, "CourseNumber", race, 0, 0), 0);
}

static int row_number(CDataBase *t, const char *name)
{
    return CDataBase_Find(t, name, t->rowName, t->rows);
}

/* The row whose number in the menus is num. */
static DbRow row_by_select_number(CDataBase *t, int num)
{
    int i;

    for (i = 0; i < (int)t->rows; i++)
        if (num == *(const uint8_t *)CDataBase_Get(t, "SelectNum", NULL, 0, i))
            break;
    return DbFindRow(t, CDataBase_Lookup(t, NULL, i, t->rowName, t->rows), 0);
}

/* ---- the setup ---- */
static void clear_player(int i)
{
    CarList *c = &g_setup.cars;

    CSequence_SetPlayerCar(&g_sequence, i, no_row);
    c->my[i] = no_row;
    c->gridSlot[i] = -1;
    c->bodyColour[i] = -1;
    c->lightColour[i] = -1;
    c->myTransmission[i] = 0;
    c->myNitroSupply[i] = 0;
}

/* @from 0x014950 */
void ClearSecondCarAndGhosts(void)
{
    g_setup.keptSequenceValue = -1;
    g_setup.endFrame = -1;
    g_setup.ghostTime = -1;
    g_setup.newGhost = 0;
    g_playersSwapped = 0;
    clear_player(1);
}

/* @from 0x0149e8 */
int IsGhostMode(void)
{
    return g_raceResult.finalPhase == 2 || g_raceResult.finalPhase == 6;
}

/* @from 0x014a08 */
int IsRaceRunning(void)
{
    const CInfoRace *info = g_raceSequence->info;

    return info ? info->raceRunning : 0;
}

/* @from 0x014a28 */
int TakeStartEvent(void)
{
    CInfoRace *info = g_raceSequence->info;
    int event = 0;

    if (info) {
        event = info->startEvent;
        info->startEvent = 0;
    }
    return event;
}

/* @from 0x014a4c */
int CourseSequenceNumber(int course, bool *reverse)
{
    *reverse = false;
    if (course >= 25) {
        *reverse = true;
        course -= 24;
    }
    return s_courseSequenceNumber[row_number(&g_courseDataBase, row_by_select_number(&g_courseDataBase, course).name)];
}

/* @from 0x014b9c */
int CarClassOf(int car)
{
    DbRow row = row_by_select_number(&g_carDataBase, car);
    int c = *(const uint8_t *)CDataBase_Get(&g_carDataBase, "Class", row.name, 0, 0);

    return c >= 7 ? 6 : c;
}

static void select_race(const char *name, bool reverse)
{
    g_setup.sequence = race_by_name(name);
    g_setup.mirrored = reverse;
    g_sequence.race = g_setup.sequence;
}

/* @from 0x014cf8 */
void SelectTourRace(int tour, int race)
{
    snprintf(g_tourRaceName, sizeof g_tourRaceName, "wt_%d_%d", tour, race);
    select_race(g_tourRaceName, false);
}

/* @from 0x014dd0 */
void SelectSingleRace(int course, int car)
{
    bool reverse;
    int number = CourseSequenceNumber(course, &reverse);

    snprintf(g_singleRaceName, sizeof g_singleRaceName, "sr_%02d_c%d", number, CarClassOf(car));
    select_race(g_singleRaceName, reverse);
}

/* @from 0x014ec8 */
void SelectTimeAttack(int course)
{
    bool reverse;
    int number = CourseSequenceNumber(course, &reverse);

    snprintf(g_timeAttackName, sizeof g_timeAttackName, "ta_%02d", number);
    g_setup.newGhost = 0;
    select_race(g_timeAttackName, reverse);
}

/* @from 0x014fb0 */
void SelectWirelessBattle(int course)
{
    bool reverse;
    int number = CourseSequenceNumber(course, &reverse);

    snprintf(g_wirelessBattleName, sizeof g_wirelessBattleName, "wb_%02d_c1", number);
    select_race(g_wirelessBattleName, reverse);
}

/* @from 0x015094 */
const char *RaceSequenceName(void)
{
    return g_setup.sequence.name;
}

/* @from 0x0150a0 */
DbRow RaceCourse(void)
{
    return course_of(race_by_name(g_setup.sequence.name).name);
}

/* @from 0x01515c */
int RaceLaps(void)
{
    return race_byte("Laps", race_by_name(g_setup.sequence.name).name);
}

/* @from 0x0151e8 */
int IsNewGhost(void)
{
    return g_setup.newGhost;
}

/* @from 0x0151f4 */
bool IsReverseCourse(void)
{
    return g_setup.mirrored != 0;
}

/* @from 0x015204 */
void BuildRaceSetup(void)
{
    RaceSetup *s = &g_setup;
    CarList *c = &s->cars;
    const char *race = race_by_name(s->sequence.name).name;

    CPlayerInputProxy_SetControllerNumber(&g_playerInputRecord, 0, 0);
    CPlayerInputProxy_SetControllerNumber(&g_ghostInputRecord, 0, 1);
    s->playerInput = !g_playersSwapped ? &g_playerInputRecord : &g_ghostInputRecord;
    s->ghostInput = !g_playersSwapped ? &g_ghostInputRecord : &g_playerInputRecord;
    s->replay = 0;
    RaceCars_Clear(&g_rivalCars);
    s->recordTime = g_chosenRecordTime;
    s->recordLapTime = g_chosenRecordLapTime;
    memcpy(s->recordSplits, g_chosenRecordSplits, sizeof s->recordSplits);
    s->useMiles = g_chosenUseMiles;
    if (race_byte("SequenceNumber", s->sequence.name) != 2)
        clear_player(1);
    for (int i = 0; i < 13; i++) {
        CSequence_SetRival(&g_sequence, i, no_row);
        c->other[i] = no_row;
        c->otherGridSlot[i] = -1;
        c->otherBodyColour[i] = -1;
        c->otherLightColour[i] = -1;
    }
    s->seed = (int32_t)g_chosenSeed;
    s->rivalSeed = (int32_t)g_chosenRivalSeed;
    s->showGhost = g_chosenMenuAnswer109;
    s->customTourMinutes = g_chosenCustomTourMinutes;
    s->customTourRace = g_chosenCustomTourRace;
    s->laps = race_byte("Laps", race);
    s->carLevel = race_byte("CCar_Level", race);
    for (int i = 0; i < g_chosenPlayers; i++) {
        c->my[i] = row_by_select_number(&g_carDataBase, g_chosenCar[i]);
        if (g_chosenEmblem[i] < 0) {
            c->bodyColour[i] = -1;
            c->lightColour[i] = -1;
        } else {
            c->bodyColour[i] = (int32_t)GetBodyColourPacked(g_chosenEmblem[i]);
            c->lightColour[i] = (int32_t)GetLightColourPacked(g_chosenEmblem[i]);
        }
        c->gridSlot[i] = i;
        c->myTransmission[i] = g_chosenCarColour[i];
        c->myNitroSupply[i] = g_chosenCarOption[i];
    }
    CSequence_ResetSequence(&g_sequence);
    CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_TITLE);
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

/* Tells the sequence manager to load the race of the setup. */
static void request_race(const char *race)
{
    CSequence_SetCourse(&g_sequence, course_of(race));
    g_sequence.race = g_setup.sequence;
    g_sequence.carLevel = g_setup.carLevel;
    CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_RACE);
    CSequence_SetPlayerCar(&g_sequence, 0, g_setup.cars.my[0]);
}

/* @from 0x0156d4
   The other cars of any race, not only a wireless one: from the tables, or in a wireless battle the
   players of the session. The names are read one place on from where RaceCars_MakeFromLink puts them,
   as in the original. */
void BuildWirelessRaceSetup(void)
{
    CarList *c = &g_setup.cars;
    RaceCars *r = &g_rivalCars;
    DbRow race = race_by_name(g_setup.sequence.name);
    bool wireless = race_byte("SequenceNumber", race.name) == 3;
    int n;

    if (wireless)
        RaceCars_MakeFromLink(r, &g_startingGrid);
    else
        RaceCars_MakeFromTable(r, (uint32_t)g_setup.rivalSeed, &race, c->bodyColour[0], c->lightColour[0]);
    n = r->rivalCount;
    if (CNetSession_IsUp(&g_netSession))
        n = CNetSession_CountMembers(&g_netSession) - 1;
    for (int i = 0; i < n; i++) {
        if (r->rivalCount > 0)
            c->other[i] = r->cars[i % r->rivalCount];
        else
            c->other[i] = DbFindRow(&g_carDataBase, "fiera_0_s", 0);
        c->otherGridSlot[i] = r->nameIndex[i];
        c->otherLinkId[i] = r->linkId[i];
        if (wireless)
            strcpy(c->name[i + 1], r->names[i + 1]);
        c->otherBodyColour[i] = r->colour565[i];
        c->otherLightColour[i] = r->colour555[i];
        CSequence_SetRival(&g_sequence, i, c->other[i]);
    }
    c->gridSlot[0] = r->hostNameIndex;
    c->myLinkId[0] = r->hostLinkId;
    if (wireless) {
        strcpy(c->name[0], r->names[0]);
        c->bodyColour[0] = body_colour(g_netSession.ent[0].colours);
        c->lightColour[0] = light_colour(g_netSession.ent[0].colours);
    }
    request_race(race.name);
    g_sequence.clearedForRace = 0;
}

/* @from 0x015ce4
   The host deals the places on the grid once and sends them every 16 steps until every other player
   is ready, and then closes the session for the race. A client waits for the places, and says that it
   is ready when it has them. */
int WaitLinkPlayers(void)
{
    CNetSession *net = &g_netSession;
    bool host = net->mode == 0;

    if (host && g_startingGridDue) {
        CStartingGridManager_BeginEntry(&g_startingGrid, NET_MEMBERS);
        for (int i = 0; i < NET_MEMBERS; i++)
            if (net->ent[i].present)
                CStartingGridManager_TakeEntry(&g_startingGrid, net->ent[i].number);
        CStartingGridManager_DealPositions(&g_startingGrid);
        g_startingGridDue = 0;
    }
    if (net->self.sessionStatus != MEMBER_IN_RACE && host) {
        bool ready = true;

        for (int i = 1; i < NET_MEMBERS; i++)
            if (net->ent[i].present && net->ent[i].status != MEMBER_IN_RACE) {
                ready = false;
                break;
            }
        if (ready) {
            net->self.sessionStatus = MEMBER_IN_RACE;
            CNetSession_AnnounceSessionStatus(net);
        } else {
            if ((g_startingGridSteps & 0xf) == 0)
                CNetRacePacket_SendStartingGrid(&g_netRacePacket, &g_startingGrid);
            g_startingGridSteps++;
        }
        return 0;
    }
    if (net->self.sessionStatus != MEMBER_IN_RACE && net->self.sessionStatus != MEMBER_LEFT && net->mode == 1) {
        if (CNetRacePacket_TakeStartingGrid(&g_netRacePacket, &g_startingGrid) != -1)
            net->ent[0].status = MEMBER_IN_RACE;
        CNetSession_AnnounceMemberState(net);
        return 0;
    }
    g_startingGridDue = 1;
    return 1;
}

/* @from 0x015ec0 */
void MarkSetupFromReplay(void)
{
    g_setup.replay = 1;
}

/* @from 0x015ed0 */
void RaceSetupEmptyHook(void)
{
}

/* ---- the race's life ---- */
/* @from 0x015ed8 */
void StartRaceRules(void)
{
    const char *race = race_by_name(g_setup.sequence.name).name;
    const char *course = course_of(race).name;

    StartRaceEffects(0);
    if (g_chosenMusicMenu == -1) {
        if (CBgm_IsPackman(&g_bgm) == 1) {
            g_bgmMenuNo = MUSIC_PACKMAN;
        } else {
            CBaseMenu *overlay = &GetSwgOverlay()->base;

            g_bgmMenuNo = RaceMusicMenuForCourse(overlay->vt->GetMusicTextTable(overlay),
                *(const uint8_t *)CDataBase_Get(&g_courseDataBase, "SelectNum", course, 0, 0));
        }
    }
    CInfoBase_CreateInfo();
    g_raceSequence = CSequenceBase_CreateSequence((uint32_t)race_byte("SequenceNumber", race));
}

/* @from 0x0160bc */
void HandSetupToRules(void)
{
    g_setup.recordTime = g_chosenRecordTime;
    g_raceSequence->vt->Start(g_raceSequence, &g_setup);
}

/* @from 0x0160fc */
int GetRulesResult(void)
{
    return g_raceSequence->vt->Step(g_raceSequence);
}

/* @from 0x016138 */
void AbandonRace(void)
{
    g_raceSequence->finished = 1;
}

/* @from 0x01614c */
void StartRaceEffects(int unused)
{
    (void)unused;
    StartSwgOverlay();
}

/* @from 0x016168 */
int StepRaceRulesAndEffects(void)
{
    g_raceSequence->vt->Step(g_raceSequence);
    return StepSwgOverlay();
}

/* @from 0x01619c */
void StopRaceEffects(void)
{
    StopSwgOverlay();
}

/* @from 0x0161b8 */
void EndRaceKeepResults(void)
{
    CSequenceBase *r = g_raceSequence;

    r->vt->End(r);
    g_setup.endFrame = r->finishFrame;
    g_setup.keptSequenceValue = r->valueKeptAtEnd;
    if (g_setup.replay == 0) {
        g_setup.ghostTime = r->ghostTime;
        g_setup.newGhost = r->newGhost;
    }
}

/* @from 0x016220 */
void EndRace(void)
{
    StopRaceEffects();
    if (g_raceSequence)
        g_raceSequence->vt->Delete(g_raceSequence);
    g_raceSequence = NULL;
    MapManager_Delete(&g_mapManager);
    CInfoBase_DeleteInfo();
}

/* ---- the stream ---- */
/* @from 0x016280 */
void Stream_Begin(Stream *self, uint8_t *buf, uint32_t n)
{
    self->p = buf;
    self->size = n;
    self->pos = 0;
}

/* @from 0x016290 */
uint32_t Stream_Write(Stream *self, const uint8_t *src, uint32_t n)
{
    uint32_t k = self->size - self->pos;

    if (n < k)
        k = n;
    memcpy(self->p, src, k);
    self->p += k;
    self->pos += k;
    return k;
}

/* @from 0x0162ec */
uint32_t Stream_Read(Stream *self, uint8_t *dst, uint32_t n)
{
    uint32_t k = self->size - self->pos;

    if (n < k)
        k = n;
    memcpy(dst, self->p, k);
    self->p += k;
    self->pos += k;
    return k;
}

/* ---- replays ---- */
enum { PACKER_BLOCKS = 512, PACKER_WORK = 0x20000, PACKER_CHANNELS = 16 };

static uint8_t *new_bytes(size_t n)
{
    uint8_t *p = calloc(1, n);

    if (!p) {
        fprintf(stderr, "out of memory (%zu bytes)\n", n);
        abort();
    }
    return p;
}

/* A row as the file has it. The PSP's own name address means nothing to anybody: any that is not 0
   says that there is a row. */
static SavedDbRow save_row(DbRow r)
{
    return (SavedDbRow){ r.name != NULL, r.row };
}

/* The row of a file, its name still to be found by its number. */
static DbRow load_row(SavedDbRow r)
{
    return (DbRow){ r.name ? "" : NULL, r.row };
}

/* Saves the setup as the PSP's bytes. The input records' addresses are left 0: loading puts its own. */
static void save_setup(SavedRaceSetup *d, const RaceSetup *s)
{
    const CarList *c = &s->cars;

    memset(d, 0, sizeof *d);
    d->sequence = save_row(s->sequence);
    d->seed = s->seed;
    d->laps = s->laps;
    d->carLevel = s->carLevel;
    d->rivalSeed = s->rivalSeed;
    d->replay = s->replay;
    d->endFrame = s->endFrame;
    for (int i = 0; i < 2; i++) {
        d->my[i] = save_row(c->my[i]);
        d->gridSlot[i] = c->gridSlot[i];
        d->myLinkId[i] = c->myLinkId[i];
        d->myTransmission[i] = c->myTransmission[i];
        d->myNitroSupply[i] = c->myNitroSupply[i];
        d->bodyColour[i] = c->bodyColour[i];
        d->lightColour[i] = c->lightColour[i];
    }
    for (int i = 0; i < 13; i++) {
        d->other[i] = save_row(c->other[i]);
        d->otherGridSlot[i] = c->otherGridSlot[i];
        d->otherLinkId[i] = c->otherLinkId[i];
        d->otherBodyColour[i] = c->otherBodyColour[i];
        d->otherLightColour[i] = c->otherLightColour[i];
    }
    memcpy(d->name, c->name, sizeof d->name);
    d->keptSequenceValue = s->keptSequenceValue;
    d->ghostTime = s->ghostTime;
    d->newGhost = s->newGhost;
    d->recordTime = s->recordTime;
    d->recordLapTime = s->recordLapTime;
    d->useMiles = s->useMiles;
    memcpy(d->recordSplits, s->recordSplits, sizeof d->recordSplits);
    d->mirrored = s->mirrored;
    d->showGhost = s->showGhost;
    d->customTourMinutes = s->customTourMinutes;
    d->customTourRace = s->customTourRace;
}

static void load_setup(RaceSetup *s, const SavedRaceSetup *d)
{
    CarList *c = &s->cars;

    s->sequence = load_row(d->sequence);
    s->seed = d->seed;
    s->laps = d->laps;
    s->carLevel = d->carLevel;
    s->rivalSeed = d->rivalSeed;
    s->replay = d->replay;
    s->endFrame = d->endFrame;
    for (int i = 0; i < 2; i++) {
        c->my[i] = load_row(d->my[i]);
        c->gridSlot[i] = d->gridSlot[i];
        c->myLinkId[i] = d->myLinkId[i];
        c->myTransmission[i] = d->myTransmission[i];
        c->myNitroSupply[i] = d->myNitroSupply[i];
        c->bodyColour[i] = d->bodyColour[i];
        c->lightColour[i] = d->lightColour[i];
    }
    for (int i = 0; i < 13; i++) {
        c->other[i] = load_row(d->other[i]);
        c->otherGridSlot[i] = d->otherGridSlot[i];
        c->otherLinkId[i] = d->otherLinkId[i];
        c->otherBodyColour[i] = d->otherBodyColour[i];
        c->otherLightColour[i] = d->otherLightColour[i];
    }
    memcpy(c->name, d->name, sizeof c->name);
    s->keptSequenceValue = d->keptSequenceValue;
    s->ghostTime = d->ghostTime;
    s->newGhost = d->newGhost;
    s->recordTime = d->recordTime;
    s->recordLapTime = d->recordLapTime;
    s->useMiles = d->useMiles;
    memcpy(s->recordSplits, d->recordSplits, sizeof s->recordSplits);
    s->mirrored = d->mirrored;
    s->showGhost = d->showGhost;
    s->customTourMinutes = d->customTourMinutes;
    s->customTourRace = d->customTourRace;
}

static void number_row(CDataBase *t, DbRow *r)
{
    if (r->name)
        r->row = row_number(t, r->name);
}

/* Finds a row's name by its number. A number the table does not have leaves no row. */
static bool name_row(CDataBase *t, DbRow *r)
{
    bool there = r->row >= 0 && r->row < (int)t->rows;

    r->name = there ? CDataBase_Lookup(t, NULL, r->row, t->rowName, t->rows) : NULL;
    return there;
}

/* Finds all the names of a loaded setup. Returns whether they are the race and cars that were saved:
   race is the number the file gives the race besides. */
static bool name_rows(RaceSetup *s, int32_t race)
{
    bool good = name_row(&g_raceDataBase, &s->sequence);

    for (int i = 0; i < 2; i++)
        if (s->cars.my[i].name)
            good &= name_row(&g_carDataBase, &s->cars.my[i]);
    for (int i = 0; i < 13; i++)
        if (s->cars.other[i].name)
            good &= name_row(&g_carDataBase, &s->cars.other[i]);
    return good && race == row_number(&g_raceDataBase, s->sequence.name);
}

/* Writes a size and as many bytes; whether they fit. */
static bool put_block(Stream *st, const uint8_t *bytes, int32_t size)
{
    uint8_t *blk = new_bytes((size_t)size + 4);
    uint32_t n;

    memcpy(blk, &size, 4);
    memcpy(blk + 4, bytes, (size_t)size);
    n = Stream_Write(st, blk, (uint32_t)size + 4);
    free(blk);
    return n == (uint32_t)size + 4;
}

/* Writes the 16 channels of an input record. */
static bool put_record(Stream *st, CPlayerInputProxy *record)
{
    CCodec *codec = &record->codec;
    int32_t size = 0;
    uint8_t *bytes, *q;
    bool fits;

    for (int i = 0; i < PACKER_CHANNELS; i++)
        size += CCodec_SavedSize(codec, i);
    bytes = q = new_bytes((size_t)size + 1);
    for (int i = 0; i < PACKER_CHANNELS; i++) {
        CCodec_StartSave(codec, i);
        for (int k = CCodec_SavedSize(codec, i); k > 0; k--)
            *q++ = (uint8_t)CCodec_SaveByte(codec, i);
    }
    fits = put_block(st, bytes, size);
    free(bytes);
    return fits;
}

/* Packs the setup and writes it. */
static bool put_setup(Stream *st)
{
    CCodec codec;
    SavedRaceSetup saved;
    uint8_t *work = new_bytes(PACKER_WORK), *bytes;
    int32_t size;
    bool fits;

    save_setup(&saved, &g_setup);
    CCodec_Init(&codec);
    CCodec_SetUp(&codec, work, PACKER_BLOCKS);
    CCodec_OpenChannel(&codec, 0, 1);
    for (int i = 0; i < (int)sizeof saved; i++)
        CCodec_PutByte(&codec, 0, ((const uint8_t *)&saved)[i]);
    CCodec_EndFrame(&codec, 0);
    size = CCodec_SavedSize(&codec, 0);
    bytes = new_bytes((size_t)size + 1);
    CCodec_StartSave(&codec, 0);
    for (int k = 0; k < size; k++)
        bytes[k] = (uint8_t)CCodec_SaveByte(&codec, 0);
    fits = put_block(st, bytes, size);
    free(bytes);
    CCodec_CloseChannel(&codec, 0);
    CCodec_CodecEmptyHook(&codec);
    CCodec_Fini(&codec);
    free(work);
    return fits;
}

static int put_replay(Stream *st, int32_t *firstEnd, int32_t *total)
{
    CarList *c = &g_setup.cars;
    int32_t zero = 0, race = row_number(&g_raceDataBase, g_setup.sequence.name);
    CPlayerInputProxy *first = &g_playerInputRecord, *second = &g_ghostInputRecord;
    int noFirst = -4, noSecond = -5;

    if (Stream_Write(st, (const uint8_t *)&zero, 4) != 4)
        return -2;
    if (Stream_Write(st, (const uint8_t *)&race, 4) != 4)
        return -2;
    g_setup.sequence.row = race;
    for (int i = 0; i < 2; i++)
        number_row(&g_carDataBase, &c->my[i]);
    for (int i = 0; i < 13; i++)
        number_row(&g_carDataBase, &c->other[i]);
    if (!put_setup(st))
        return -7;
    if (g_playersSwapped) {
        first = &g_ghostInputRecord;
        second = &g_playerInputRecord;
        noFirst = -5;
        noSecond = -4;
    }
    if (!put_record(st, first))
        return noFirst;
    *firstEnd = (int32_t)st->pos;
    if (!put_record(st, second))
        return noSecond;
    *total = (int32_t)st->pos;
    return 0;
}

/* @from 0x016348
   After a time attack with a new ghost the players change places: the run just saved is the ghost
   to beat from now on. */
int SaveRaceSetupAndGhosts(uint8_t *data, int32_t *firstEnd, int32_t *total)
{
    Stream st;
    int status;

    Stream_Begin(&st, data, (uint32_t)*total);
    status = put_replay(&st, firstEnd, total);
    if (race_byte("SequenceNumber", g_setup.sequence.name) == 2 && IsNewGhost())
        SwapRacePlayers();
    return status;
}

/* Reads a size and gives the bytes after it; NULL when they are not all there. An empty block, which
   *size tells, changes nothing in its reader. */
static const uint8_t *take_block(Stream *st, int32_t *size, bool *sized)
{
    const uint8_t *p;

    *sized = Stream_Read(st, (uint8_t *)size, 4) == 4;
    if (!*sized)
        return NULL;
    if (*size <= 0)
        return st->p;
    if ((uint32_t)*size > st->size - st->pos)
        return NULL;
    p = st->p;
    st->p += *size;
    st->pos += (uint32_t)*size;
    return p;
}

/* Reads the leading zero, the race's number and the packed setup. */
static int take_setup(Stream *st, RaceSetup *s, int32_t *race)
{
    int32_t zero, size;
    const uint8_t *packed;
    bool sized;

    if (Stream_Read(st, (uint8_t *)&zero, 4) != 4 || zero != 0)
        return -2;
    if (Stream_Read(st, (uint8_t *)race, 4) != 4)
        return -2;
    packed = take_block(st, &size, &sized);
    if (!packed)
        return -3;
    if (size > 0) {
        CCodec codec;
        SavedRaceSetup saved;
        uint8_t *work = new_bytes(PACKER_WORK);

        CCodec_Init(&codec);
        CCodec_SetUp(&codec, work, PACKER_BLOCKS);
        CCodec_LoadChannels(&codec, packed, size);
        for (int i = 0; i < (int)sizeof saved; i++)
            ((uint8_t *)&saved)[i] = (uint8_t)CCodec_GetByte(&codec, 0);
        for (int i = 0; i < PACKER_CHANNELS; i++)
            CCodec_CloseChannel(&codec, i);
        CCodec_CodecEmptyHook(&codec);
        CCodec_Fini(&codec);
        free(work);
        load_setup(s, &saved);
    }
    g_setup.playerInput = &g_playerInputRecord;
    g_setup.ghostInput = &g_ghostInputRecord;
    g_playersSwapped = 0;
    return 0;
}

static int take_record(Stream *st, CPlayerInputProxy *record)
{
    int32_t size;
    bool sized;
    const uint8_t *packed = take_block(st, &size, &sized);

    if (!packed)
        return -2;
    if (size > 0) {
        for (int i = 0; i < PACKER_CHANNELS; i++)
            CCodec_CloseChannel(&record->codec, i);
        CCodec_LoadChannels(&record->codec, packed, size);
    }
    return 0;
}

/* @from 0x016b28 */
int LoadSetup(const uint8_t *data, uint32_t total)
{
    Stream st;
    int32_t race;
    int status;

    Stream_Begin(&st, (uint8_t *)data, total);
    status = take_setup(&st, &g_setup, &race);
    if (status)
        return status;
    if (!name_rows(&g_setup, race))
        return -3;
    status = take_record(&st, &g_playerInputRecord);
    if (status)
        return status;
    return take_record(&st, &g_ghostInputRecord);
}

/* @from 0x016fd4 */
void PrepareReplay(void)
{
    g_sequence.race = g_setup.sequence;
    g_setup.replay = 2;
    RaceCars_Clear(&g_rivalCars);
    CSequence_ResetSequence(&g_sequence);
    CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_TITLE);
}

/* @from 0x0170a8
   The other cars are dealt again, so that the pace and the random numbers are those of the race; the
   cars themselves are the setup's. */
void BuildWirelessSequenceView(void)
{
    const CarList *c = &g_setup.cars;
    DbRow race = race_by_name(g_setup.sequence.name);

    RaceCars_MakeFromTable(&g_rivalCars, (uint32_t)g_setup.rivalSeed, &race, c->bodyColour[0], c->lightColour[0]);
    for (int i = 0; i < g_rivalCars.rivalCount; i++)
        CSequence_SetRival(&g_sequence, i, c->other[i]);
    request_race(race.name);
    CSequence_SetPlayerCar(&g_sequence, 1, c->my[1]);
    g_sequence.clearedForRace = 0;
}

/* @from 0x01730c */
int LoadReplayIntoSecondPlayer(const uint8_t *data, uint32_t total)
{
    CarList *c = &g_setup.cars;
    RaceSetup saved;
    Stream st;
    int32_t race;
    int status;

    memset(&saved, 0, sizeof saved);
    Stream_Begin(&st, (uint8_t *)data, total);
    status = take_setup(&st, &saved, &race);
    if (status)
        return status;
    if (!name_rows(&saved, race))
        return -3;
    status = take_record(&st, &g_ghostInputRecord);
    if (status)
        return status;
    c->my[1] = saved.cars.my[0];
    g_setup.ghostTime = saved.ghostTime;
    c->myTransmission[1] = saved.cars.myTransmission[0];
    c->myNitroSupply[1] = saved.cars.myNitroSupply[0];
    c->bodyColour[1] = saved.cars.bodyColour[0];
    c->lightColour[1] = saved.cars.lightColour[0];
    CSequence_SetPlayerCar(&g_sequence, 1, saved.cars.my[0]);
    return 0;
}

/* @from 0x017788 */
void SetReplayEndFrame(int course)
{
    int frame = s_courseEndFrame[course - 1];

    if (frame > 0)
        g_setup.endFrame = frame;
}

static void swap_values(int32_t v[2])
{
    int32_t first = v[0];

    v[0] = v[1];
    v[1] = first;
}

/* @from 0x0177b0 */
void SwapRacePlayers(void)
{
    CarList *c = &g_setup.cars;
    DbRow first = c->my[0];

    g_playersSwapped = 1 - g_playersSwapped;
    c->my[0] = c->my[1];
    c->my[1] = first;
    swap_values(c->myTransmission);
    swap_values(c->myNitroSupply);
    swap_values(c->bodyColour);
    swap_values(c->lightColour);
}

/* @from 0x017868 0x017928 0x017948 */
void RaceSetup_InitStatics(void)
{
    memset(&g_setup, 0, sizeof g_setup);
    CPlayerInputProxy_Init(&g_playerInputRecord);
    CPlayerInputProxy_Init(&g_ghostInputRecord);
    CStartingGridManager_Init(&g_startingGrid);
    g_startingGridCount = 0;
}
