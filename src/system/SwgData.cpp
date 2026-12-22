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

/* A table of a data block: first, end and entry count. Attach lets go of the old entries (an
   empty loop for these plain types) and takes a buffer, empty so far; Resize moves the end and
   lets go of what falls behind it. */
template <class T>
struct Span {
    T *first;
    T *last;
    int n;
    Span() : first(0), last(0), n(0) {}
    void Release()
    {
        T *end = last;
        for (T *p = first; p != end; ++p) {
        }
    }
    void Take(T *p, int cnt)
    {
        first = p;
        last = p;
        n = cnt;
    }
    void Attach(T *p, int cnt)
    {
        Release();
        first = p;
        last = p;
        n = cnt;
    }
    void Resize(int cnt)
    {
        T *old = last;
        last = first + cnt;
        if (last < old)
            for (T *q = last; q != old; ++q) {
            }
    }
    T *Begin() { return first; }
    T *End() { return last; }
};

/* Points a table at its entries inside the block. */
#define SWG_TABLE(table, T, at, count) \
    {                                  \
        T *p = (T *)(at);              \
        int n = count;                 \
        table.Attach(p, n);            \
        table.Resize(n);               \
    }

struct SwgIndex {
    SwgOwner *owner;
    SwgIndexHeader *hdr;
    Span<Pair8> pairs;
    Span<KeyValue> keys;
    SwgIndex(SwgOwner *o, SwgIndexHeader *h);
    int Find(int key);
};

/* @implements 0x15acf8 us _ZN8SwgIndexC1EP8SwgOwnerP14SwgIndexHeader
   WHAT IT DOES: The complete object copy of the constructor below (the same bytes). */
/* @implements 0x15ac30 us _ZN8SwgIndexC2EP8SwgOwnerP14SwgIndexHeader
   WHAT IT DOES: Builds an index over a data block: a table of 8-byte pairs and a sorted table
   of key/value entries, both located by the header's offsets and counts.
   HOW: each range is pointed at owner->data + offset with its count; the key range releases
   (empty loop) its old entries first. The twin at 0x15acf8 has the same bytes.
   The pairs are released before they take their entries, in two steps: the compiler then keeps
   their start in one register. The keys take both steps at once (SWG_TABLE), and theirs is copied.
   WAITS: no
   entry: a0 this, a1 owner, a2 header; exit: none */
SwgIndex::SwgIndex(SwgOwner *o, SwgIndexHeader *h) : owner(o), hdr(h)
{
    Pair8 *p = (Pair8 *)(owner->data + hdr->pairsOffset);
    int count = hdr->pairsCount;

    pairs.Release();
    pairs.Take(p, count);
    pairs.Resize(count);
    SWG_TABLE(keys, KeyValue, owner->data + hdr->keysOffset, hdr->keysCount);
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

struct Rec64 { char b[64]; };
struct Rec32 { char b[32]; };
struct Rec12 { char b[12]; };
struct Rec12b { char b[12]; };
struct Rec40 { char b[40]; };
struct Rec8 { char b[8]; };
struct Rec4 { int v; };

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
    Span<Rec64> t8;
    Span<Rec32> t20;
    Span<Rec12> t32;
    Span<Rec40> t44;
    Span<Rec8> t56;
    Span<Rec12b> t68;
    Span<Rec4> t80;
    Span<Rec4> t92;
    Span<Rec4> t104;
    Span<Rec4> lists[8];
    void Open(char *block);
};

/* @implements 0x15a7b0 us _ZN8SwgBlock4OpenEPc
   WHAT IT DOES: Sets up a data block: remembers it and its header, and when the header checks
   out points every table at its place in the block.
   HOW: each table's range is released and then set to data + header offset with the header
   count.
   Pointer and count are read into locals first; the end is made from the stored start, which
   gives retail's reload of first.
   WAITS: no
   entry: a0 this, a1 block; exit: none */
void SwgBlock::Open(char *block)
{
    data = block;
    hdr = (SwgHeader *)block;
    if (block && SwgDataIsValid((int *)block)) {
        SWG_TABLE(t8, Rec64, data + hdr->o52, hdr->n52);
        SWG_TABLE(t20, Rec32, data + hdr->o60, hdr->n60);
        SWG_TABLE(t32, Rec12, data + hdr->o68, hdr->n68);
        SWG_TABLE(t44, Rec40, data + hdr->o76, hdr->n76);
        SWG_TABLE(t56, Rec8, data + hdr->o92, hdr->n92);
        SWG_TABLE(t80, Rec4, data + hdr->o100, hdr->n100);
        SWG_TABLE(t68, Rec12b, data + hdr->o84, hdr->n84);
        SWG_TABLE(t92, Rec4, data + hdr->o108, hdr->n108);
        SWG_TABLE(t104, Rec4, data + hdr->o116, hdr->n116);
        for (int i = 0; i < 8; i++)
            SWG_TABLE(lists[i], Rec4, data + hdr->lists[i].offset, hdr->lists[i].count);
    }
}
