/* The race pace object file (retail 0x03fe80 to 0x0414b4). It picks the computer cars' pace
   for a race from the "ComCarPace" and "Pace_%s" databases, draws the random choices among
   equally good candidates, and makes and clears the race's per car record and the pace
   database. */

#include <stdio.h>
#include <string.h>

namespace DB {
/* A database read from a package (its own object file). */
class CDataBase {
public:
    CDataBase() { Clear(); }
    virtual ~CDataBase() {}
    virtual void Set(void *data);
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void Clear();
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
    int m4[9];
    /* The pace tables read from the package. */
    float behindRate, behindDistMin, behindDistMax, behindSlope;
    float forwardRate, forwardDistMin, forwardDistMax, forwardSlope;
    float dashTime[13];
    float dashRate[13];
    float normalRate[13];
    float easyPaceBase, easyPaceRatio, easyPaceOffset;
    int bestCars[3];
};
}

/* The game database's tables (their own object file). */
struct CTable {
    int m0;
    int m4;
    int count;
    int m12[3];
    int *index;
};
extern CTable g_raceDataBase;
extern unsigned char g_cellValue[];
extern const int s_cellSizeByte;
extern const int s_cellSize[];

/* A record found in a database table. */
struct Rec {
    char *rec;
    int m4;
};

extern "C" void ReadComcarPaceTables(DB::CDataBase *db, void *data, int flag);

/* The sequence manager (its own object file). */
struct CSequence {
    void *FindNamedData(const char *name);
    void RequestScene(const char *name);
    char m0[276];
    Rec current;
};
extern CSequence g_sequence;

/* A wireless link name (its own object file; passed by reference as it has a destructor). */
struct NetName {
    char m0[17];
    signed char m17[11];
    ~NetName();
};

/* One player entry of the wireless link. */
struct LinkEntry {
    char m0[10];
    signed char state;
    signed char id;
    char m12[6];
    signed char used;
    unsigned char selectNum;
    unsigned int colours;
    char m24[16];
};

/* The wireless link. */
struct Link {
    int m0;
    int m4;
    char m8[85];
    signed char m93;
    char m94[74];
    LinkEntry entry[8];
    int CountMembers();
};
extern Link g_netSession;

/* The race's rivals: the cars the race runs against, chosen from the car table or made from
   the wireless link, with each one's paint colours and name (cleared by Clear, in
   InfoRaceNormalCircuit.cpp). */
struct RaceCars {
    Rec seq;
    unsigned int seed;
    int carClass;
    int rivalCount;
    Rec cars[13];
    int colour565[13];
    int colour555[13];
    int nameIndex[13];
    int linkId[13];
    int hostNameIndex;
    int hostLinkId;
    char names[8][20];
    RaceCars() { seed = 0; Clear(); }
    void Clear();
    void MakeFromTable(const int &mode, const Rec &seq, int bodyColour, int lightColour);
    void MakeFromLink(NetName n);
};

/* The rivals of the race and the computer cars' pace, made at start up. */
RaceCars g_rivalCars;
DB::CDataBase g_comcarPace;

/* @draft 0x040f54 us __static_initialization_and_destruction_0
   WHAT IT DOES: At start up, clears the rivals' record and makes the empty pace database; at
   exit, takes the database down.
   Remaining difference (144 of 156 bytes): retail's start up half is three instructions longer;
   the entries that call it (0x040ff0, 0x041010) match. */
/* @implements 0x040ff0 us _GLOBAL__I_
   WHAT IT DOES: Runs the start up half of the above. */
/* @implements 0x041010 us _GLOBAL__D_
   WHAT IT DOES: Runs the exit half of the above. */

/* A random source: a seed stepped by the usual linear congruence. */
struct RandOwner {
    int pad0[2];
    unsigned int seed;
};
extern CTable g_carDataBase;
void LoadComcarPace(int arg);
int PickRandomLowest(RandOwner *o, int *vals, int *pn);
int GetBodyColourPacked(int i);
int GetLightColourPacked(int i);

/* The first byte of a cell of a table, copied out. */
inline unsigned char ByteCell(CTable *t, const char *field, char *rec, int bs)
{
    memcpy(g_cellValue, ((DB::CDataBase *)t)->Get(field, rec, 0, 0), bs);
    return g_cellValue[0];
}

/* The same with the cell size read afresh after the lookup. */
inline unsigned char ByteCell(CTable *t, const char *field, char *rec)
{
    char *f = ((DB::CDataBase *)t)->Get(field, rec, 0, 0);
    memcpy(g_cellValue, f, s_cellSize[1]);
    return g_cellValue[0];
}

/* Whether a sequence record has the given sequence number (the cell size read afresh). */
inline bool IsSeqF(const Rec &r, int n)
{
    return ByteCell(&g_raceDataBase, "SequenceNumber", r.rec) == n;
}

/* Whether a sequence record has the given sequence number (the cell size already read). */
inline bool IsSeq(const Rec &r, int n, int bs)
{
    return ByteCell(&g_raceDataBase, "SequenceNumber", r.rec, bs) == n;
}

/* The record of a car table row: the key of the row, then the record under that key. */
inline char *CarRow(int i)
{
    char *k = ((DB::CDataBase *)&g_carDataBase)->Lookup(0, i, g_carDataBase.index, g_carDataBase.count);
    return k ? ((DB::CDataBase *)&g_carDataBase)->Lookup(k, 0, g_carDataBase.index, g_carDataBase.count) : 0;
}

/* The record a sequence record names in a car table column. */
inline char *RivalRec(const char *field, const Rec &r)
{
    char *k = ((DB::CDataBase *)&g_raceDataBase)->Get(field, r.rec, 0, 0);
    return k ? ((DB::CDataBase *)&g_carDataBase)->Lookup(k, 0, g_carDataBase.index, g_carDataBase.count) : 0;
}

/* @draft 0x03fe80 us _ZN8RaceCars13MakeFromTableERKiRK3Recii
   WHAT IT DOES: makes the race's per car record from the race table: the sequence, the class and
   number of the computer cars, the loading of the pace database for the story sequences, then
   for each computer car picks (at random among the best scored candidates of the class) a car
   from the car table, scoring a pick down against cars already chosen (the same car, the same
   make) and capping how many distinct picks and makes are allowed; unused slots are cleared,
   and the pace pairs (matching the two given selectors) are drawn by the same random pick.
   Remaining difference (2608 of 2616 bytes): two instructions short; the stack arrays are in
   retail's order, the register allocation of the scoring loops is not compared block by block. */
void RaceCars::MakeFromTable(const int &mode, const Rec &seq, int bodyColour, int lightColour)
{
    int vals[13];
    Rec pairs[13];
    unsigned char got[13];
    unsigned char same[13];
    Rec tmp;
    Rec z;
    int counts[24];
    int n;
    int n2;
    int makes;
    int picks;
    int i, j, k, s;
    int bs;
    char *f;

    this->seq = seq;
    seed = mode;
    f = ((DB::CDataBase *)&g_raceDataBase)->Get("CCar_Level", seq.rec, 0, 0);
    memcpy(g_cellValue, f, bs = s_cellSize[1]);
    carClass = g_cellValue[0];
    rivalCount = ByteCell(&g_raceDataBase, "CCar_Num", seq.rec, bs);
    hostNameIndex = 13;
    if (IsSeq(seq, 1, bs) || IsSeq(seq, 4, bs) || IsSeq(seq, 5, bs))
        LoadComcarPace(ByteCell(&g_raceDataBase, "CCar_Each", this->seq.rec));
    n = 0;
    makes = 0;
    picks = 0;
    for (i = 0; i < 13; i++) {
        vals[i] = 0;
        tmp.rec = 0;
        pairs[i] = tmp;
        got[i] = 0;
        same[i] = 0;
    }
    n = 0;
    if (carClass) {
        for (i = 0; i < g_carDataBase.count; i++) {
            tmp.rec = CarRow(i);
            if (ByteCell(&g_carDataBase, "Class", tmp.rec) == carClass) {
                pairs[n] = tmp;
                n++;
                if (n == 13)
                    break;
            }
        }
        for (k = 0; k < rivalCount; k++) {
            s = PickRandomLowest((RandOwner *)this, vals, &n);
            cars[k] = pairs[s];
            if (IsSeqF(this->seq, 5))
                nameIndex[k] = (k + 11) % 12;
            else
                nameIndex[k] = k;
            vals[s] += 9;
            if (!got[s]) {
                got[s] = 1;
                if (picks < 8)
                    picks++;
                else
                    for (j = 0; j < n; j++)
                        if (!got[j])
                            vals[j] += 999;
            }
            if (!same[s]) {
                for (j = 0; j < n; j++)
                    if (((DB::CDataBase *)&g_carDataBase)->Get("CarName", cars[k].rec, 0, 0) == ((DB::CDataBase *)&g_carDataBase)->Get("CarName", pairs[j].rec, 0, 0)) {
                        same[j] = 1;
                        vals[j] += 3;
                    }
                if (makes >= 2) {
                    for (j = 0; j < n; j++)
                        if (!same[j])
                            vals[j] += 999;
                } else {
                    makes++;
                }
            } else {
                for (j = 0; j < n; j++)
                    if (((DB::CDataBase *)&g_carDataBase)->Get("CarName", cars[k].rec, 0, 0) == ((DB::CDataBase *)&g_carDataBase)->Get("CarName", pairs[j].rec, 0, 0))
                        vals[j] += 3;
            }
        }
    } else {
        pairs[0].rec = RivalRec("CCar_Rival0", seq);
        pairs[1].rec = RivalRec("CCar_Rival1", seq);
        n = 2;
    }
    if (ByteCell(&g_raceDataBase, "CCar_Each", this->seq.rec)) {
        if (!carClass) {
            cars[0].rec = RivalRec("CCar_Rival0", seq);
            cars[1].rec = RivalRec("CCar_Rival1", seq);
            cars[2].rec = RivalRec("CCar_Rival2", seq);
        }
        nameIndex[0] = 22;
        nameIndex[1] = 23;
        nameIndex[2] = 24;
        hostNameIndex = 25;
    }
    for (k = rivalCount; k < 13; k++) {
        z.rec = 0;
        cars[k] = z;
        colour565[k] = -1;
        colour555[k] = -1;
        nameIndex[k] = -1;
    }
    n2 = 24;
    for (i = 0; i < n2; i++) {
        if (GetBodyColourPacked(i) == bodyColour && GetLightColourPacked(i) == lightColour)
            counts[i] = 1;
        else
            counts[i] = 0;
    }
    for (k = 0; k < rivalCount; k++) {
        if (ByteCell(&g_carDataBase, "Class", cars[k].rec) == 7) {
            colour565[k] = -1;
            colour555[k] = -1;
        } else {
            s = PickRandomLowest((RandOwner *)this, counts, &n2);
            colour565[k] = GetBodyColourPacked(s);
            colour555[k] = GetLightColourPacked(s);
            counts[s]++;
        }
    }
}

/* A 565 colour kept in the top half of a word, as 24 bit colour (-1 when the flag is set). */
inline int Colour565(unsigned int c)
{
    if (c & 0x8000)
        return -1;
    return ((c >> 27) * 255 / 31 << 16) + ((c >> 21 & 63) * 255 / 63 << 8) + (c >> 16 & 31) * 255 / 31;
}

/* A 555 colour kept in the bottom half of a word, as 24 bit colour (-1 when the flag is set). */
inline int Colour555(unsigned int c)
{
    if (c & 0x8000)
        return -1;
    return ((c >> 10 & 31) * 255 / 31 << 16) + ((c >> 5 & 31) * 255 / 31 << 8) + (c & 31) * 255 / 31;
}

/* @draft 0x0408b8 us _ZN8RaceCars12MakeFromLinkE7NetName
   WHAT IT DOES: makes the per car record from the wireless link: the player count (the link's
   count less one), the host's id and name, then for every player in use (entries 1 to 7) the
   car whose select number matches, both of its colours as 24 bit colours, its id, the name
   index of that id and the player's name; the unused slots are cleared.
   DRAFT: first transcription. Retail places the used-entry body out of line (handbook row:
   `if (!e->used) continue;` then the block gives exactly retail's loop layout, but i is then
   spilled to sp+24 where retail keeps it in s8 and other temporaries shift: 241 words, 1000 B,
   so not kept).
   Also tried: the car search as an inline function with `continue` in the loop: 1008 bytes
   against 984 (this form is 996), not kept. */
void RaceCars::MakeFromLink(NetName n)
{
    Rec z;
    int j;
    int i, k, s;
    LinkEntry *h;
    LinkEntry *e;

    rivalCount = g_netSession.CountMembers() - 1;
    h = &g_netSession.entry[0];
    hostLinkId = h->id;
    hostNameIndex = n.m17[h->id] + 13;
    strcpy(names[0], h->m0);
    j = 0;
    for (i = 1, e = &g_netSession.entry[1]; i < 8; i++, e++) {
        if (e->used) {
            Rec *c = &cars[j];
            int sel = e->selectNum;
            for (s = 0; s < g_carDataBase.count; s++) {
                memcpy(g_cellValue, ((DB::CDataBase *)&g_carDataBase)->Get("SelectNum", 0, 0, s), s_cellSize[1]);
                if (sel == g_cellValue[0])
                    break;
            }
            c->rec = CarRow(s);
            colour565[j] = Colour565(e->colours);
            colour555[j] = Colour555(e->colours);
            linkId[j] = e->id;
            nameIndex[j] = n.m17[e->id] + 13;
            strcpy(names[j], e->m0);
            j++;
        }
    }
    for (k = rivalCount; k < 13; k++) {
        z.rec = 0;
        cars[k] = z;
        colour565[k] = -1;
        colour555[k] = -1;
        nameIndex[k] = -1;
        linkId[j] = -1;
    }
}

/* Whether a sequence record has the given sequence number. */
inline bool IsSequence(const Rec &r, int n)
{
    char *f = ((DB::CDataBase *)&g_raceDataBase)->Get("SequenceNumber", r.rec, 0, 0);
    memcpy(g_cellValue, f, s_cellSizeByte);
    return g_cellValue[0] == n;
}

/* @draft 0x040c90 us LoadPacePackage
   WHAT IT DOES: for the sequences numbered 1, 4 and 5, loads the pace package named after the
   current sequence ("Pace_<name>").
   Remaining difference: only the saved register numbering. Retail gives the copy size
   (s_cellSizeByte) s1 and the table, field name and buffer addresses s2 to s5; here the size is s5
   (global-alloc takes the size last; same pattern as 0x0897ec). Reading the size into a local
   before the lookup moves its load above the call (66 words, worse). */
void LoadPacePackage()
{
    char name[64];
    Rec r = g_sequence.current;
    if (r.rec) {
        if (IsSequence(r, 1) || IsSequence(r, 4) || IsSequence(r, 5)) {
            Rec c = g_sequence.current;
            sprintf(name, "Pace_%s", c.rec);
            g_sequence.RequestScene(name);
        }
    }
}

/* @implements 0x040dfc us LoadComcarPace
   WHAT IT DOES: loads the computer car pace database from the "ComCarPace" package entry. */
void LoadComcarPace(int arg)
{
    ReadComcarPaceTables(&g_comcarPace, g_sequence.FindNamedData("ComCarPace"), arg);
}

/* @implements 0x040e44 us PickRandomLowest
   WHAT IT DOES: picks at random one of the indices whose value is the smallest of the n given
   values (below 99999), stepping the owner's random seed. */
int PickRandomLowest(RandOwner *o, int *vals, int *pn)
{
    int list[256];
    int best = 99999;
    int cnt = 0;
    for (int i = 0; i < *pn; i++)
        list[i] = -1;
    for (int j = 0; j < *pn; j++) {
        int v = vals[j];
        if (v < best) {
            best = v;
            list[0] = j;
            for (int k = 1; k < *pn; k++)
                list[k] = -1;
            cnt = 1;
        } else if (v == best) {
            list[cnt] = j;
            cnt++;
        }
    }
    o->seed = o->seed * 0x19660d + 0x3c6ef35f;
    return list[(int)((float)(int)(o->seed >> 8) * 5.9604645e-08f * (float)cnt)];
}

/* @implements 0x041030 us ReadComcarPaceTables
   WHAT IT DOES: reads the computer car pace tables from the loaded package into the database
   object: the rate and the minimum and maximum distances of the behind and the forward pace
   (with the slope between them), the dash time and rates and the normal rates of the 13 cars,
   and the easy pace base, ratio and offset; then picks the three cars with the best normal rate
   (among the first three when the flag is set), skipping a car already picked.
   */
#define S16 (*(short *)g_cellValue)
extern "C" void ReadComcarPaceTables(DB::CDataBase *db, void *data, int flag)
{
    int c, i, j;
    int a, b;
    char *f;
    float best;

    db->DB::CDataBase::Set(data);
    f = ((DB::CDataBase *)(CTable *)db)->Get("BHD_RATE", 0, 0, 0);
    memcpy(g_cellValue, f, a = s_cellSize[2]);
    db->behindRate = (float)S16 * 0.001f;
    f = ((DB::CDataBase *)(CTable *)db)->Get("BHD_DIST_MIN", 0, 0, 0);
    memcpy(g_cellValue, f, a);
    db->behindDistMin = (float)S16;
    f = ((DB::CDataBase *)(CTable *)db)->Get("BHD_DIST_MAX", 0, 0, 0);
    memcpy(g_cellValue, f, a);
    db->behindDistMax = (float)S16;
    db->behindSlope = (1.0f - db->behindRate) / (db->behindDistMax - db->behindDistMin);
    f = ((DB::CDataBase *)(CTable *)db)->Get("FWD_RATE", 0, 0, 0);
    memcpy(g_cellValue, f, a);
    db->forwardRate = (float)S16 * 0.001f;
    f = ((DB::CDataBase *)(CTable *)db)->Get("FWD_DIST_MIN", 0, 0, 0);
    memcpy(g_cellValue, f, a);
    db->forwardDistMin = (float)S16;
    f = ((DB::CDataBase *)(CTable *)db)->Get("FWD_DIST_MAX", 0, 0, 0);
    memcpy(g_cellValue, f, a);
    db->forwardDistMax = (float)S16;
    db->forwardSlope = (db->forwardRate - 1.0f) / (db->forwardDistMax - db->forwardDistMin);
    for (c = 0; c < 13; c++) {
        f = ((DB::CDataBase *)(CTable *)db)->Get("DSH_TIME_00", 0, c, 0);
        memcpy(g_cellValue, f, s_cellSize[1]);
        db->dashTime[c] = (float)g_cellValue[0];
        f = ((DB::CDataBase *)(CTable *)db)->Get("DSH_RATE_00", 0, c, 0);
        memcpy(g_cellValue, f, b = s_cellSize[2]);
        db->dashRate[c] = (float)S16 * 0.001f;
        f = ((DB::CDataBase *)(CTable *)db)->Get("NRM_RATE_00", 0, c, 0);
        memcpy(g_cellValue, f, b);
        db->normalRate[c] = (float)S16 * 0.001f;
    }
    f = ((DB::CDataBase *)(CTable *)db)->Get("EASY_PACE_BASE", 0, 0, 0);
    memcpy(g_cellValue, f, b);
    db->easyPaceBase = (float)S16 * 0.001f;
    f = ((DB::CDataBase *)(CTable *)db)->Get("EASY_PACE_RATIO", 0, 0, 0);
    memcpy(g_cellValue, f, b);
    db->easyPaceRatio = (float)S16 * 0.001f;
    f = ((DB::CDataBase *)(CTable *)db)->Get("EASY_PACE_OFFSET", 0, 0, 0);
    memcpy(g_cellValue, f, b);
    db->easyPaceOffset = (float)S16 * 0.001f;
    db->bestCars[2] = db->bestCars[1] = db->bestCars[0] = -1;
    for (j = 0; j < 3; j++) {
        best = 0.0f;
        for (i = 0; flag ? i < 3 : i < 13; i++)
            if (best < db->normalRate[i])
                if (i != db->bestCars[0] && i != db->bestCars[1]) {
                    db->bestCars[j] = i;
                    best = db->normalRate[i];
                }
    }
}
