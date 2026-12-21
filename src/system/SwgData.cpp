/* The header and tables of an SWG movie data block (retail 0x15a754 to 0x15aedc, one object
   file just before the movie classes). A block starts with the tag "SWG\0" and a version word;
   the header then gives, for each table, a byte offset and an entry count. */

#define _IN_GCC_LIB
#include <algorithm>

extern "C" int memcmp(const void *a, const void *b, unsigned n);
extern "C" int strcmp(const char *a, const char *b);

struct KeyValue {
    int key;
    int value;
};

struct NameList {
    int *begin;
    int *end;
    int count;
};

/* One block: the data pointer at +0, the lookup tables from +8. */
struct SwgTables {
    char *data;
    int pad[4];
    KeyValue *kvBegin;
    KeyValue *kvEnd;
    int kvCount;
    int pad2[21];
    NameList lists[8];
};

/* Orders the name offsets of one list by the strings they point at. */
struct NameLess {
    int index;
    SwgTables *tables;
    const char *key;
    NameLess(int i, SwgTables *t, const char *k) : index(i), tables(t), key(k) {}
    bool operator()(int offset, int) const
    {
        return strcmp(tables->data + offset, key) < 0;
    }
};

/* @implements 0x15ae2c us _ZSt11lower_boundIPii8NameLessET_S2_S2_RKT0_T1_
   WHAT IT DOES: std::lower_bound over the name offsets of a list, ordered by NameLess.
   HOW: the library's halving loop from <algorithm>, instantiated for int* and NameLess.
   WAITS: no
   entry: first, last, the (unused) value, the comparator by value; exit: the position found */

extern "C" KeyValue *LowerBoundKeyValue(KeyValue *first, KeyValue *last, const KeyValue &unused, int key);

static const char kSwgTag[] = "SWG";

/* @implements 0x15a754 us SwgDataIsValid
   WHAT IT DOES: Checks that a data block is an SWG block of the supported version with bit 3 of
   its flag word set.
   HOW: compares the 4 tag bytes, then the version word at +4; the answer is bit 3 of +40.
   WAITS: no
   entry: a0 the block; exit: v0 1 when valid, else 0 */
extern "C" int SwgDataIsValid(const int *block)
{
    int ok = 0;

    if (memcmp(block, kSwgTag, 4) == 0 && block[1] == 0x77731e58) {
        unsigned bit = block[10] & 8;
        ok = bit != 0;
    }
    return ok;
}

/* @implements 0x15ab74 us SwgFindName
   WHAT IT DOES: Looks a name up in one of the 8 sorted name lists of a block; returns its
   position in the list, or -1 when the name is not there.
   HOW: binary search over the offsets with strcmp against the strings they point at, then one
   more strcmp to rule out a near miss.
   WAITS: no
   entry: a0 the block tables, a1 the list number 0 to 7, a2 the name; exit: v0 index or -1 */
extern "C" int SwgFindName(SwgTables *t, int list, const char *name)
{
    NameList &l = t->lists[list];
    int *at = std::lower_bound(l.begin, l.end, 0, NameLess(list, t, name));

    if (at != l.end && strcmp(t->data + *at, name) == 0)
        return at - l.begin;
    return -1;
}

/* A range of a data block: first, end and entry count. Init points it at a table inside the
   block; its guard loop (end below first) never runs. */
struct SwgOwner {
    char *data;
};

struct SwgIndexHeader {
    int pad0;
    int keysOffset;   /* +4 */
    int keysCount;    /* +8 */
    int pairsOffset;  /* +12 */
    int pairsCount;   /* +16 */
};

struct Pair8 {
    int a, b;
};

struct PairSpan {
    Pair8 *first;
    Pair8 *last;
    int n;
    PairSpan() : n(0) {}
    void Init(Pair8 *p, int cnt)
    {
        first = p;
        last = first + cnt;
        n = cnt;
        if (last < p)
            for (Pair8 *q = last; q != p; ++q) {
            }
    }
};

struct KeySpan {
    KeyValue *first;
    KeyValue *last;
    int n;
    KeySpan() : first(0), last(0), n(0) {}
    void Release()
    {
        for (KeyValue *p = first; p != last; ++p) {
        }
    }
    void Init(KeyValue *p, int cnt)
    {
        first = p;
        last = first + cnt;
        n = cnt;
        if (last < p)
            for (KeyValue *q = last; q != p; ++q) {
            }
    }
    void Set(KeyValue *p, int cnt)
    {
        Release();
        Init(p, cnt);
    }
    KeyValue *Begin() { return first; }
    KeyValue *End() { return last; }
};

struct SwgIndex {
    SwgOwner *owner;
    SwgIndexHeader *hdr;
    PairSpan pairs;
    KeySpan keys;
    SwgIndex(SwgOwner *o, SwgIndexHeader *h);
    int Find(int key);
};

/* @draft 0x15acf8 us _ZN8SwgIndexC1EP8SwgOwnerP14SwgIndexHeader
   WHAT IT DOES: The complete object copy of the constructor below (the same bytes). */
/* @draft 0x15ac30 us _ZN8SwgIndexC2EP8SwgOwnerP14SwgIndexHeader
   WHAT IT DOES: Builds an index over a data block: a table of 8-byte pairs and a sorted table
   of key/value entries, both located by the header's offsets and counts.
   HOW: each range is pointed at owner->data + offset with its count; the key range releases
   (empty loop) its old entries first. The twin at 0x15acf8 has the same bytes.
   Not exact: retail copies this to t0 first and keeps &pairs in a0, &keys in t1, and orders the
   stores owner, hdr, keys.first, keys.last, pairs.first; ours allocates this to t1 and moves the
   keys.first store earlier. Cause not named.
   WAITS: no
   entry: a0 this, a1 owner, a2 header; exit: none */
SwgIndex::SwgIndex(SwgOwner *o, SwgIndexHeader *h) : owner(o), hdr(h)
{
    pairs.Init((Pair8 *)(owner->data + hdr->pairsOffset), hdr->pairsCount);
    keys.Set((KeyValue *)(owner->data + hdr->keysOffset), hdr->keysCount);
}

/* @implements 0x15adc0 us _ZN8SwgIndex4FindEi
   WHAT IT DOES: Returns the value stored for a key in the sorted key/value table, or -1.
   HOW: lower bound over the table, then an exact key check.
   WAITS: no
   entry: a0 this, a1 key; exit: v0 value or -1 */
int SwgIndex::Find(int key)
{
    KeyValue none = { 0, 0 };
    KeyValue *at = LowerBoundKeyValue(keys.Begin(), keys.End(), none, key);

    if (at == keys.End())
        return -1;
    if (at->key == key)
        return at->value;
    return -1;
}

#define SWG_SPAN(Name, Elem)                                  \
    struct Name {                                             \
        Elem *first;                                          \
        Elem *last;                                           \
        int n;                                                \
        void Release()                                        \
        {                                                     \
            for (Elem *p = first; p != last; ++p) {           \
            }                                                 \
        }                                                     \
        void Init(Elem *p, int cnt)                           \
        {                                                     \
            first = p;                                        \
            last = first + cnt;                               \
            n = cnt;                                          \
            if (last < p)                                     \
                for (Elem *q = last; q != p; ++q) {           \
                }                                             \
        }                                                     \
        void Set(Elem *p, int cnt)                            \
        {                                                     \
            Release();                                        \
            Init(p, cnt);                                     \
        }                                                     \
    }

struct Rec64 { char b[64]; };
struct Rec32 { char b[32]; };
struct Rec12 { char b[12]; };
struct Rec12b { char b[12]; };
struct Rec40 { char b[40]; };
struct Rec8 { char b[8]; };
struct Rec4 { int v; };

SWG_SPAN(Span64, Rec64);
SWG_SPAN(Span32, Rec32);
SWG_SPAN(Span12, Rec12);
SWG_SPAN(Span12b, Rec12b);
SWG_SPAN(Span40, Rec40);
SWG_SPAN(Span8, Rec8);
SWG_SPAN(Span4, Rec4);

/* The file header of a data block: tag, version, flags and, per table, an offset and a count. */
struct SwgHeader {
    int tag, version;
    int pad[8];
    int flags;                /* +40 */
    int pad2[2];
    int o52, n52;             /* Rec64 */
    int o60, n60;             /* Rec32 */
    int o68, n68;             /* Rec12 */
    int o76, n76;             /* Rec40 */
    int o84, n84;             /* Rec12b */
    int o92, n92;             /* Rec8 */
    int o100, n100;           /* Rec4 */
    int o108, n108;           /* Rec4 */
    int o116, n116;           /* Rec4 */
    int pad3[1];
    struct { int count, offset; } lists[8];
};

struct SwgBlock {
    char *data;
    SwgHeader *hdr;
    Span64 t8;
    Span32 t20;
    Span12 t32;
    Span40 t44;
    Span8 t56;
    Span12b t68;
    Span4 t80;
    Span4 t92;
    Span4 t104;
    Span4 lists[8];
    void Open(char *block);
};

/* @draft 0x15a7b0 us _ZN8SwgBlock4OpenEPc
   WHAT IT DOES: Sets up a data block: remembers it and its header, and when the header checks
   out points every table at its place in the block.
   HOW: each table's range is released and then set to data + header offset with the header
   count.
   Not exact (996 against 964 bytes): retail computes each end from a re-read of first (a load
   through this, not forwarded from the store through the member pointer) and compares it with
   the base register; ours forwards the base. The first 16 words and the loop shapes match.
   WAITS: no
   entry: a0 this, a1 block; exit: none */
void SwgBlock::Open(char *block)
{
    data = block;
    hdr = (SwgHeader *)block;
    if (block && SwgDataIsValid((int *)block)) {
        t8.Set((Rec64 *)(data + hdr->o52), hdr->n52);
        t20.Set((Rec32 *)(data + hdr->o60), hdr->n60);
        t32.Set((Rec12 *)(data + hdr->o68), hdr->n68);
        t44.Set((Rec40 *)(data + hdr->o76), hdr->n76);
        t56.Set((Rec8 *)(data + hdr->o92), hdr->n92);
        t80.Set((Rec4 *)(data + hdr->o100), hdr->n100);
        t68.Set((Rec12b *)(data + hdr->o84), hdr->n84);
        t92.Set((Rec4 *)(data + hdr->o108), hdr->n108);
        t104.Set((Rec4 *)(data + hdr->o116), hdr->n116);
        for (int i = 0; i < 8; i++)
            lists[i].Set((Rec4 *)(data + hdr->lists[i].offset), hdr->lists[i].count);
    }
}
