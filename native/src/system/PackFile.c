/* A reader for a block of data files packed into one buffer. The pack starts with a header (the
   entry count, a value kept as it is, and where the names are), followed by one record per entry
   with its offset from the start of the pack and its size. The names are zero-terminated strings one
   after another, in the order of the entries. */
#include <string.h>
#include "system/PackFile.h"

/* @from 0x0299b0 0x0299b8
   An empty reader. */
void PackFile_Init(PackFile *self)
{
    self->base = NULL;
}

/* @from 0x0299c0 0x0299dc
   A reader over the given pack. */
void PackFile_InitWithData(PackFile *self, const void *data)
{
    PackFile_Attach(self, data);
}

/* @from 0x0299f8
   Attaches the reader to a pack in memory and reads its header. */
void PackFile_Attach(PackFile *self, const void *data)
{
    self->base = data;
    PackFile_ReadHeader(self);
}

/* @from 0x029a18
   Reads the header: where the entries and the names are, and how many there are. */
void PackFile_ReadHeader(PackFile *self)
{
    const DiscPackHeader *h = (const DiscPackHeader *)self->base;

    self->entries = (const DiscPackEntry *)(h + 1);
    self->count = h->count;
    self->headerWord4Copy = h->word4;
    self->names = h->names ? self->base + h->names : NULL;
}

/* @from 0x029a44
   The number of entries. */
int PackFile_GetEntryCount(PackFile *self)
{
    return self->count;
}

/* @from 0x029a4c
   The size of entry i. */
int PackFile_GetEntrySize(PackFile *self, int i)
{
    return (int)self->entries[i].size;
}

/* @from 0x029a60
   Entry i's data. */
void *PackFile_GetEntryData(PackFile *self, int i)
{
    return (void *)(self->base + self->entries[i].offset);
}

/* @from 0x029a7c
   The data of the entry of that name, or NULL. */
void *PackFile_FindEntryByName(PackFile *self, const char *name)
{
    const char *s = self->names;
    int i;

    if (!s)
        return NULL;
    for (i = 0; i < self->count; i++) {
        if (strcmp(s, name) == 0)
            return PackFile_GetEntryData(self, i);
        s += strlen(s) + 1;
    }
    return NULL;
}

/* @from 0x029b20
   The name of entry i, or NULL when the pack has no names. */
const char *PackFile_GetEntryName(PackFile *self, int i)
{
    const char *s = self->names;
    int j;

    if (!s)
        return NULL;
    for (j = 0; j < i; j++)
        s += strlen(s) + 1;
    return s;
}
