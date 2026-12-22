/* The pack file object files (retail 0x0299b0 to 0x029b58): a reader for a block of data files
   packed into one buffer. The pack starts with a header (the entry count, a value kept as is,
   and the offset of the name table), followed at +16 by one record per entry holding its
   offset from the start of the pack and its size. The name table holds the entry names as
   consecutive zero terminated strings, in entry order. */

#include <string.h>

struct PackEntry {
    int offset;
    int size;
};

struct PackHeader {
    int count;
    int headerWord4;
    int names;
    int p12;
    PackEntry entries[1];
};

class PackFile {
public:
    PackFile();
    PackFile(void *data);
    void Attach(void *data);
    void ReadHeader();
    int GetEntryCount();
    int GetEntrySize(int i);
    void *GetEntryData(int i);
    void *FindEntryByName(const char *name);
    const char *GetEntryName(int i);

    char *base;
    const char *names;
    PackEntry *entries;
    int count;
    int headerWord4Copy;
};

/* @implements 0x0299b0 us _ZN8PackFileC2Ev
   WHAT IT DOES: Makes an empty reader with no pack attached (base object constructor). */
/* @implements 0x0299b8 us _ZN8PackFileC1Ev
   WHAT IT DOES: Makes an empty reader with no pack attached (complete object constructor). */
PackFile::PackFile()
{
    base = 0;
}

/* @implements 0x0299c0 us _ZN8PackFileC2EPv
   WHAT IT DOES: Makes a reader over the given pack (base object constructor). */
/* @implements 0x0299dc us _ZN8PackFileC1EPv
   WHAT IT DOES: Makes a reader over the given pack (complete object constructor). */
PackFile::PackFile(void *data)
{
    Attach(data);
}

/* @implements 0x0299f8 us _ZN8PackFile6AttachEPv
   WHAT IT DOES: Attaches the reader to a pack in memory and reads its header. */
void PackFile::Attach(void *data)
{
    base = (char *)data;
    ReadHeader();
}

/* @implements 0x029a18 us _ZN8PackFile10ReadHeaderEv
   WHAT IT DOES: Reads the pack header: where the entry records and the name table are, and
   how many entries there are. */
void PackFile::ReadHeader()
{
    PackHeader *h = (PackHeader *)base;
    entries = h->entries;
    count = h->count;
    headerWord4Copy = h->headerWord4;
    names = base + h->names;
}

/* @implements 0x029a44 us _ZN8PackFile13GetEntryCountEv
   WHAT IT DOES: Returns the number of entries. */
int PackFile::GetEntryCount()
{
    return count;
}

/* @implements 0x029a4c us _ZN8PackFile12GetEntrySizeEi
   WHAT IT DOES: Returns the size of entry i. */
int PackFile::GetEntrySize(int i)
{
    return entries[i].size;
}

/* @implements 0x029a60 us _ZN8PackFile12GetEntryDataEi
   WHAT IT DOES: Returns the address of entry i's data. */
void *PackFile::GetEntryData(int i)
{
    return base + entries[i].offset;
}

/* @implements 0x029a7c us _ZN8PackFile15FindEntryByNameEPKc
   WHAT IT DOES: Looks an entry up by name and returns its data, or 0 if no entry has that
   name. */
void *PackFile::FindEntryByName(const char *name)
{
    const char *s = names;
    int i;

    for (i = 0; i < count; i++) {
        if (strcmp(s, name) == 0)
            return GetEntryData(i);
        while (*s)
            s++;
        s++;
    }
    return 0;
}

/* @implements 0x029b20 us _ZN8PackFile12GetEntryNameEi
   WHAT IT DOES: Returns the name of entry i. */
const char *PackFile::GetEntryName(int i)
{
    const char *s = names;
    int j;

    for (j = 0; j < i; j++) {
        while (*s)
            s++;
        s++;
    }
    return s;
}
