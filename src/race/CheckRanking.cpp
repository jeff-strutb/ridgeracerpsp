/* The race ranking checker (retail 0x0edc98 to 0x0eee20, "Component::CCheckRanking"). It keeps
   one 28-byte standing record per car of the race (the car, its lap, its distance along the
   course, two finishing times and a finished flag), sorts the records into race order after
   every update and copies the sorted cars into a standing table. It also writes the finishing
   order and times into the race result (g_raceResult) and decides each car's final time when the
   leader crosses the line. */

extern "C" {
void Printf(void *log, int level, const char *fmt, ...);
}
extern char g_logBuffer[];

struct Pair {
    int a;
    int b;
};

/* A car (made elsewhere); only the fields read here. */
struct CCar {
    char p0[76];
    int inRanking;         /* taking part in the ranking */
    int stateFlags;         /* state flags: bit 0 finished, bit 1 the player's car */
    char p84[8];
    Pair resultPair;        /* copied into the race result */
    char p100[24];
    int finishRecorded;        /* finish recorded */
    char p128[2000];
    char posTracker[16];  /* the course position tracker */
    float lapDistance;     /* distance along the lap */
    char p2148[64];
    int lapsDone;       /* laps done */
    bool IsRunning() { int state = stateFlags; return !(state & 1); }
};

/* The car job controller (src/race/CarJobCtrl.cpp). */
struct CCarJobCtrlPSP {
    char p0[12];
    int playerCars;  /* the player's cars */
    int otherCars;  /* the other cars */
    CCar *GetMyCar(int i);
    CCar *GetOtherCar(int i);
};

/* The race state's lap timing record. */
struct RaceLaps {
    char p0[1188];
    int bestTimes[298];  /* the best time per lap and sector, three sectors a lap */
    int sector;       /* current sector */
    int m2384;
    int lap;       /* current lap */
    float sectorEnd[3];  /* where each sector ends */
    int sectorCount;       /* sectors */
};

/* The current race (made elsewhere). */
struct Race {
    char p0[36];
    int laps;  /* laps of the race */
    char p40[8];
    int clock;  /* race clock */
    char p52[148];
    RaceLaps *lapTimes;
};
extern Race *g_raceInfoOwner;

/* The race result (see src/sequence/SingleRaceModeJob.cpp). */
struct RaceResult {
    int m0;
    int count;
    Pair car[14];
    int time[14];
};
extern RaceResult g_raceResult;

extern int g_lapOffset; /* lap offset added to every car's lap count */
extern int g_rankByLaps; /* the ranking is by laps */

extern "C" int CrossingStep(void *pos, float *at, int a, int b, int c);

namespace Component {

/* One car's standing record. */
struct Entry {
    CCar *car;
    int lap;
    float dist;
    int time;   /* finishing time used by the first order */
    int time2;  /* finishing time used by the second order */
    int done;   /* finished */
    int index;  /* the car's number in the controller */

    int IsBehind(int lap, int time, int done, float dist);
    int IsBehindSecondOrder(int lap, int time, int done, float dist);
    void Refresh();
    void Finish(int t)
    {
        done = 1;
        time = t;
        time2 = t;
        dist = 0;
        car->finishRecorded = 1;
    }
};

class CCheckRanking {
public:
    CCheckRanking();
    ~CCheckRanking();
    void InitCheckRanking(CCarJobCtrlPSP *ctrl, Pair laps, int single, float f);
    void RefreshAll();
    void SortFirstOrder(int from);
    void SortSecondOrder();
    void WriteResult();
    void FreeRecords();
    int GetPlayerPlace();
    CCar *GetPlayerCar();
    void MarkPlayerFinished(int time, int time2);
    void UpdateRace();
    void UpdateTimeAttack();
    void UpdateRaceRanking();
    void UpdateTimeAttackRanking();

    Entry *m_pSortBuffers;
    int count;
    CCar *playerCar;  /* the player's car */
    Pair lapPair;
    int carFinished;
    CCar **m_pStandingCarBuffer;
    CCarJobCtrlPSP *carCtrl;
    float m32;
};

}

using namespace Component;

/* @implements 0x0edc98 us CompareFirstOrder
   WHAT IT DOES: Compares record a with record b in the first order (by the first finishing
   time): returns nonzero when b is ahead of a. */
extern "C" int CompareFirstOrder(Entry *a, Entry *b)
{
    int lap = b->lap;
    return a->IsBehind(lap, b->time, b->done, b->dist);
}

/* @implements 0x0edcc4 us CompareSecondOrder
   WHAT IT DOES: The same comparison in the second order (by the second finishing time). */
extern "C" int CompareSecondOrder(Entry *a, Entry *b)
{
    int lap = b->lap;
    return a->IsBehind(lap, b->time2, b->done, b->dist);
}

/* @implements 0x0edcf0 us _ZN9Component5Entry8IsBehindEiiif
   WHAT IT DOES: Returns 1 when a car with the given lap, distance, first finishing time and
   finished flag is ahead of this record: more laps wins; on equal laps two finished cars
   compare times, a finished car is ahead of a running one only when the ranking is by laps,
   and two running cars compare distance. */
int Entry::IsBehind(int l, int t, int f, float d)
{
    if (l < lap)
        return 1;
    if (lap < l)
        return 0;
    if (done) {
        if (f) {
            if (t < time)
                return 0;
            return time < t;
        }
        return g_rankByLaps == 0;
    }
    if (f)
        return g_rankByLaps != 0;
    if (d < dist)
        return 1;
    return 0;
}

/* @implements 0x0edd74 us _ZN9Component5Entry19IsBehindSecondOrderEiiif
   WHAT IT DOES: The same test with the second finishing time. */
int Entry::IsBehindSecondOrder(int l, int t, int f, float d)
{
    if (l < lap)
        return 1;
    if (lap < l)
        return 0;
    if (done) {
        if (f) {
            if (t < time2)
                return 0;
            return time2 < t;
        }
        return g_rankByLaps == 0;
    }
    if (f)
        return g_rankByLaps != 0;
    if (d < dist)
        return 1;
    return 0;
}

/* @implements 0x0eddf8 us _ZN9Component5Entry7RefreshEv
   WHAT IT DOES: Until the car has finished, copies its distance along the lap and (when the
   ranking is by laps) its lap count plus the lap offset into the record; otherwise the lap is
   zero. */
void Entry::Refresh()
{
    if (!done) {
        CCar *c = car;
        dist = c->lapDistance;
        if (g_rankByLaps)
            lap = c->lapsDone + g_lapOffset;
        else
            lap = 0;
    }
}

/* @implements 0x0ede40 us _ZN9Component13CCheckRankingC2Ev
   WHAT IT DOES: Clears the record and standing buffers (base object constructor). */
/* @implements 0x0ede54 us _ZN9Component13CCheckRankingC1Ev
   WHAT IT DOES: Clears the record and standing buffers (complete object constructor). */
CCheckRanking::CCheckRanking()
{
    m_pSortBuffers = 0;
    count = 0;
    playerCar = 0;
    m_pStandingCarBuffer = 0;
}

/* @implements 0x0ede68 us _ZN9Component13CCheckRankingD2Ev
   WHAT IT DOES: Frees the record and standing buffers (base object destructor). */
/* @implements 0x0edec0 us _ZN9Component13CCheckRankingD1Ev
   WHAT IT DOES: Frees the record and standing buffers (complete object destructor). */
CCheckRanking::~CCheckRanking()
{
    if (m_pSortBuffers)
        delete[] m_pSortBuffers;
    if (m_pStandingCarBuffer)
        delete[] m_pStandingCarBuffer;
}

/* @implements 0x0edf18 us InitCheckRanking
   WHAT IT DOES: Builds one record per car of the controller (warning and freeing first when
   the buffers already exist) and the standing table, sets the ranking to be by laps and clears
   the race's lap counters. The first record is the player's car; in a single player race the
   other records are the controller's other cars, otherwise the second record is the player's
   second car. Every record starts unfinished with both times at three hours. Then sorts.
   HOW: the record buffer is read before each car lookup and the record's address is formed
   from it after the lookup; the rest of the record is filled through a pointer read again.
   WAITS: no
   entry: this, the car controller, the lap pair, nonzero for a two player race, a value kept
   at +32; exit: nothing */
void CCheckRanking::InitCheckRanking(CCarJobCtrlPSP *ctrl, Pair laps, int single, float f)
{
    Race *race = g_raceInfoOwner;

    if (m_pSortBuffers) {
        delete[] m_pSortBuffers;
        Printf(g_logBuffer, 16, "Warning(%s): %s\n", "Component::CCheckRanking::InitCheckRanking",
                 "re-create m_pSortBuffers because already exist");
    }
    if (m_pStandingCarBuffer) {
        delete[] m_pStandingCarBuffer;
        Printf(g_logBuffer, 16, "Warning(%s): %s\n", "Component::CCheckRanking::InitCheckRanking",
                 "re-create m_pStandingCarBuffer because already exist");
    }
    count = ctrl->playerCars + ctrl->otherCars;
    m_pSortBuffers = new Entry[count];
    lapPair = laps;
    carFinished = 0;
    m_pStandingCarBuffer = new CCar *[count];
    g_rankByLaps = 1;
    race->lapTimes->lap = 0;
    race->lapTimes->sector = 0;
    playerCar = ctrl->GetMyCar(0);
    m_pSortBuffers[0].car = playerCar;
    m_pSortBuffers[0].done = 0;
    m_pSortBuffers[0].time = 10800000;
    m_pSortBuffers[0].time2 = 10800000;
    m_pSortBuffers[0].Refresh();
    m_pSortBuffers[0].index = -1;
    if (single) {
        m_pSortBuffers[1].car = ctrl->GetMyCar(1);
        m_pSortBuffers[1].done = 0;
        m_pSortBuffers[1].time = 10800000;
        m_pSortBuffers[1].time2 = 10800000;
        m_pSortBuffers[1].index = 0;
        m_pSortBuffers[1].Refresh();
    } else {
        for (int i = 1; i < count; i++) {
            Entry *records = m_pSortBuffers;
            CCar *other = ctrl->GetOtherCar(i - 1);
            records[i].car = other;
            m_pSortBuffers[i].index = i - 1;
            m_pSortBuffers[i].done = 0;
            m_pSortBuffers[i].time = 10800000;
            m_pSortBuffers[i].time2 = 10800000;
            m_pSortBuffers[i].Refresh();
        }
    }
    SortFirstOrder(0);
    carCtrl = ctrl;
    m32 = f;
}

/* @implements 0x0ee178 us _ZN9Component13CCheckRanking10RefreshAllEv
   WHAT IT DOES: Refreshes every record from its car. */
void CCheckRanking::RefreshAll()
{
    for (int i = 0; i < count; i++)
        m_pSortBuffers[i].Refresh();
}

/* @draft 0x0ee1d8 us _ZN9Component13CCheckRanking14SortFirstOrderEi
   WHAT IT DOES: Insertion-sorts the records after index from into the first order, from the
   back: each record moves down past the records it is ahead of (records of cars not taking
   part stop the move), then copies the sorted cars into the standing table.
   Remaining difference: retail keeps this in s5 and the moving record pointer in s6 (swapped
   here), and loads the distance before the guard of the inner loop.
   Cycle 2026-11-16 (lreg/greg dumps): the swap is global-alloc order between pseudo 181 (this,
   6 refs / 78 insns) and 243 (loop-hoisted copy of &e[i] for e[i].car, 2 refs / 34 insns), both
   crossing the call; 3.3 ranks by frequency-weighted refs, not printed, so no source lever is
   derivable from the dumps. The other 4 words are sched1: ours issues the time2/index stack
   stores before the lap load; retail loads car, lap, then stores, then dist. No change made. */
void CCheckRanking::SortFirstOrder(int from)
{
    Entry *e = m_pSortBuffers;
    int i, j;

    if (!e)
        return;
    for (i = count - 1; from < i; i--) {
        int time = e[i - 1].time;
        int time2 = e[i - 1].time2;
        int done = e[i - 1].done;
        int index = e[i - 1].index;
        CCar *car = e[i - 1].car;
        int lap = e[i - 1].lap;
        float dist = e[i - 1].dist;
        for (j = i; j < count; j++) {
            if (!e[i].car->inRanking)
                break;
            if (car->inRanking && !e[j].IsBehind(lap, time, done, dist))
                break;
            e[j - 1] = e[j];
        }
        if (j != i) {
            e[j - 1].car = car;
            e[j - 1].lap = lap;
            e[j - 1].dist = dist;
            e[j - 1].time = time;
            e[j - 1].time2 = time2;
            e[j - 1].done = done;
            e[j - 1].index = index;
        }
    }
    for (i = 0; i < count; i++)
        m_pStandingCarBuffer[i] = e[i].car;
}

/* @draft 0x0ee3cc us _ZN9Component13CCheckRanking15SortSecondOrderEv
   WHAT IT DOES: The same insertion sort of all the records in the second order, without the
   standing table copy.
   Remaining difference: the order of the loads of the moved record and of two closing stores.
   Cycle 2026-11-16: retail loads and stores dist after done/index; declaring dist last (as in
   SortFirstOrder) fixed the s8 load slot, 10 -> 9 words. Still: sched1 places move s1,s3 and the dist
   lwc1 earlier than retail, and stores dist before done. Untried: closing stores with done
   before dist (retail order car, lap, index, time, done, dist, time2). */
void CCheckRanking::SortSecondOrder()
{
    Entry *e = m_pSortBuffers;
    int i, j;

    if (!e)
        return;
    for (i = count - 1; i > 0; i--) {
        CCar *car = e[i - 1].car;
        int lap = e[i - 1].lap;
        int time = e[i - 1].time;
        int time2 = e[i - 1].time2;
        int done = e[i - 1].done;
        int index = e[i - 1].index;
        float dist = e[i - 1].dist;
        for (j = i; j < count; j++) {
            if (!e[i].car->inRanking)
                break;
            if (car->inRanking && !e[j].IsBehindSecondOrder(lap, time2, done, dist))
                break;
            e[j - 1] = e[j];
        }
        if (j != i) {
            e[j - 1].car = car;
            e[j - 1].lap = lap;
            e[j - 1].dist = dist;
            e[j - 1].time = time;
            e[j - 1].time2 = time2;
            e[j - 1].done = done;
            e[j - 1].index = index;
        }
    }
}

/* @implements 0x0ee584 us _ZN9Component13CCheckRanking11WriteResultEv
   WHAT IT DOES: Sorts, then writes the finishing order into the race result: the number of
   cars, each car's result pair and its second finishing time (-1 when it has not
   finished). */
void CCheckRanking::WriteResult()
{
    SortFirstOrder(0);
    g_raceResult.count = count;
    for (int i = 0; i < count; i++) {
        Pair p = m_pSortBuffers[i].car->resultPair;
        g_raceResult.car[i] = p;
        if (m_pSortBuffers[i].done)
            g_raceResult.time[i] = m_pSortBuffers[i].time2;
        else
            g_raceResult.time[i] = -1;
    }
}

/* @implements 0x0ee624 us _ZN9Component13CCheckRanking11FreeRecordsEv
   WHAT IT DOES: Frees the records and clears the buffer, the count and the player's car. */
void CCheckRanking::FreeRecords()
{
    if (m_pSortBuffers)
        delete[] m_pSortBuffers;
    m_pSortBuffers = 0;
    count = 0;
    playerCar = 0;
}

/* @implements 0x0ee66c us _ZN9Component13CCheckRanking14GetPlayerPlaceEv
   WHAT IT DOES: Returns the player's car's place in the standing (0 with no records, -1 when
   it is not found). */
int CCheckRanking::GetPlayerPlace()
{
    if (!m_pSortBuffers)
        return 0;
    for (int i = 0; i < count; i++)
        if (playerCar == m_pSortBuffers[i].car)
            return i;
    return -1;
}

/* @implements 0x0ee6b8 us _ZN9Component13CCheckRanking12GetPlayerCarEv
   WHAT IT DOES: Returns the first car in the standing flagged as the player's (state bit
   1), or 0. */
CCar *CCheckRanking::GetPlayerCar()
{
    if (!m_pSortBuffers)
        return 0;
    for (int i = 0; i < count; i++) {
        CCar *c = m_pSortBuffers[i].car;
        if (c->stateFlags & 2)
            return c;
    }
    return 0;
}

/* @implements 0x0ee704 us _ZN9Component13CCheckRanking18MarkPlayerFinishedEii
   WHAT IT DOES: Marks the player's car's record finished with the two given times and a
   zero distance. */
void CCheckRanking::MarkPlayerFinished(int t, int t2)
{
    int i = GetPlayerPlace();
    if (i >= 0) {
        m_pSortBuffers[i].time2 = t2;
        m_pSortBuffers[i].done = 1;
        m_pSortBuffers[i].time = t;
        m_pSortBuffers[i].dist = 0;
    }
}

/* @implements 0x0ee76c us _ZN9Component13CCheckRanking10UpdateRaceEv
   WHAT IT DOES: Runs the race's ranking step (0x0ee7a4). */
void CCheckRanking::UpdateRace()
{
    UpdateRaceRanking();
}

/* @implements 0x0ee788 us _ZN9Component13CCheckRanking16UpdateTimeAttackEv
   WHAT IT DOES: Runs the time attack ranking step (0x0eec50). */
void CCheckRanking::UpdateTimeAttack()
{
    UpdateTimeAttackRanking();
}

/* @draft 0x0ee7a4 us _ZN9Component13CCheckRanking17UpdateRaceRankingEv
   WHAT IT DOES: The race ranking step. Refreshes the records and sorts the cars after the
   leading cars whose finish is already recorded. Once a car has finished, every unfinished
   car still running is given its finishing time (the race clock plus the time the position
   tracker says it needs to reach the line) when it is on the last lap. Before that, it
   watches the leader: while the race is short of the last sector of a lap, it takes the
   smallest time any running car needs to reach the current sector's end (stopping at a car
   already past it) and, when one is close (under 51), records the clock plus that time as
   the sector's best time and moves to the next sector; at the last sector of a lap other
   than the last it does the same for the line and moves to the next lap; on the last lap it
   gives every car on that lap reaching the line its finishing time, recording the first as
   the race's best and marking the ranking finished.
   HOW: four arms of one test chain, each with its own loop over the records; the tracker is
   given the clock's remainder by 3 as the step within its interval.
   Remaining difference (1200 of 1196 bytes): in the first arm the finishing time and the record's
   address are swapped between a0 and a1; in the last lap's loop the record offset's step is moved
   up over the test for a car past the line, where retail keeps it at the loop's end. Cause of both
   not known; an early `continue` for that test is worse.
   WAITS: no
   entry: this; exit: nothing */
void CCheckRanking::UpdateRaceRanking()
{
    Race *race = g_raceInfoOwner;
    int best = 51;
    int clock = race->clock;
    int lap = race->lapTimes->lap;
    int sector = race->lapTimes->sector;
    int sectors = race->lapTimes->sectorCount;
    int k = 0;
    int r;

    RefreshAll();
    while (m_pSortBuffers[k].car->finishRecorded == 1)
        k++;
    SortFirstOrder(k);
    if (k) {
        for (int i = k; i < count; i++) {
            if (m_pSortBuffers[i].done)
                continue;
            CCar *c = m_pSortBuffers[i].car;
            if (c->stateFlags & 1)
                continue;
            float at = 0;
            int step = clock % 3;
            int t = clock + CrossingStep(c->posTracker, &at, 50, 3, step);
            if (m_pSortBuffers[i].lap == race->laps) {
                m_pSortBuffers[i].Finish(t);
            }
        }
    } else if (sector == sectors - 1) {
        if (lap == race->laps - 1) {
            for (int i = 0; i < count; i++) {
                CCar *c = m_pSortBuffers[i].car;
                float at = 0;
                int step = clock % 3;
                r = CrossingStep(c->posTracker, &at, 50, 3, step);
                m_pSortBuffers[i].time = r;
                if (r >= -2 && m_pSortBuffers[i].lap == race->laps && m_pSortBuffers[i].car->IsRunning()) {
                    int t = clock + r;
                    if (r < best) {
                        RaceLaps *times = race->lapTimes;
                        best = r;
                        times->bestTimes[lap * 3 + sector] = t;
                        times->sector = 0;
                        times->lap = race->laps;
                    }
                    m_pSortBuffers[i].done = 1;
                    m_pSortBuffers[i].time = t;
                    m_pSortBuffers[i].time2 = t;
                    m_pSortBuffers[i].dist = 0;
                    m_pSortBuffers[i].car->finishRecorded = 1;
                    carFinished = 1;
                }
            }
        } else {
            for (int i = 0; i < count; i++) {
                CCar *c = m_pSortBuffers[i].car;
                if (c->stateFlags & 1)
                    continue;
                float at = 0;
                int step = clock % 3;
                r = CrossingStep(c->posTracker, &at, 50, 3, step);
                m_pSortBuffers[i].time = r;
                if (r < -2)
                    break;
                if (r < best)
                    best = r;
            }
            if (best < 51) {
                RaceLaps *times = race->lapTimes;
                times->bestTimes[lap * 3 + sector] = clock + best;
                times->lap++;
                times->sector = 0;
            }
        }
    } else {
        float end = race->lapTimes->sectorEnd[sector];
        for (int i = 0; i < count; i++) {
            CCar *c = m_pSortBuffers[i].car;
            if (c->stateFlags & 1)
                continue;
            float at = end;
            int step = clock % 3;
            r = CrossingStep(c->posTracker, &at, 50, 3, step);
            m_pSortBuffers[i].time = r;
            if (r < -2)
                break;
            if (r < best)
                best = r;
        }
        if (best < 51) {
            RaceLaps *times = race->lapTimes;
            times->bestTimes[lap * 3 + sector] = clock + best;
            times->sector++;
        }
    }
}

/* @draft 0x0eec50 us _ZN9Component13CCheckRanking23UpdateTimeAttackRankingEv
   WHAT IT DOES: The time attack ranking step: refreshes the records, sorts the cars after the
   leading cars whose finish is already recorded, and gives every unfinished running car on
   the last lap its finishing time (the race clock plus the time the position tracker says it
   needs to reach the line), recording the finish on the car.
   Remaining difference (8 of 100 words, same size): the finishing time and the record's address
   are swapped between a0 and a1, as in the race step above. */
void CCheckRanking::UpdateTimeAttackRanking()
{
    Race *race = g_raceInfoOwner;
    int clock = race->clock;
    int k = 0;
    int i;

    RefreshAll();
    int n = count;
    if (n > 0 && m_pSortBuffers[0].car->finishRecorded == 1) {
        do
            k++;
        while (k < n && m_pSortBuffers[k].car->finishRecorded == 1);
    }
    SortFirstOrder(k);
    for (i = k; i < count; i++) {
        if (m_pSortBuffers[i].done)
            continue;
        CCar *c = m_pSortBuffers[i].car;
        if (c->stateFlags & 1)
            continue;
        float at = 0;
        int step = clock % 3;
        int t = clock + CrossingStep(c->posTracker, &at, 50, 3, step);
        if (m_pSortBuffers[i].lap == race->laps) {
            m_pSortBuffers[i].Finish(t);
        }
    }
}

/* @implements 0x0eede0 us SectorDistanceToTime
   WHAT IT DOES: Converts a sector distance into a time: zero when count is not positive,
   otherwise x * 10800 * n / count * 1.024. */
extern "C" float SectorDistanceToTime(int count, int n, float x)
{
    if (count <= 0)
        return 0;
    return x * 10800.0f * n / count * 1.024f;
}
