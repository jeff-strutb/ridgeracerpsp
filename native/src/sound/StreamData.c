/* The header of the one pack of tunes, and the pack of their starts that may go with it: how many
   tunes there are and how each is opened. */
#include <stdlib.h>
#include <string.h>

#include "sound/SoundPack.h"
#include "sound/StreamData.h"

/* Packs whose files are fixed rather than listed in a header (none). */
const int32_t g_packIsFixed[1] = {0};
/* Each pack's file name prefix. */
const char *const g_packPrefixes[1] = {NULL};

/* @from 0x095704 0x09575c
   Makes the pack data with no header and a new pre-load object. */
void CStreamData_Init(CStreamData *self)
{
    self->packHeader = 0;
    self->preLoad = malloc(sizeof *self->preLoad);
    CStreamPreLoad_Init(self->preLoad);
}

/* @from 0x0957b4 0x095804
   Deletes the pre-load object. */
void CStreamData_Fini(CStreamData *self)
{
    if (self->preLoad) {
        CStreamPreLoad_Fini(self->preLoad);
        free(self->preLoad);
    }
    self->preLoad = 0;
}

/* @from 0x095854
   Registers a pack's header. Returns 0, or -1 for a bad pack. */
int CStreamData_SetPackHeader(CStreamData *self, int pack, const PackDataHeader *header)
{
    if (pack < 0 || pack >= 1)
        return -1;
    self->packHeader = header;
    return 0;
}

/* @from 0x095890
   Returns the number of files in a pack, or -1. */
int CStreamData_GetFileNum(CStreamData *self, int pack)
{
    if (pack < 0 || pack >= 1)
        return -1;
    if (g_packIsFixed[pack])
        return FixedPackFileCount(pack);
    if (!self->packHeader)
        return -1;
    return PackFileCount(self->packHeader);
}

/* @from 0x09590c
   Returns where a file of a pack starts, or -1. */
int CStreamData_GetOffset(CStreamData *self, int pack, int file)
{
    if (pack < 0 || pack >= 1)
        return -1;
    if (g_packIsFixed[pack])
        return 0;
    if (!self->packHeader)
        return -1;
    return PackFileOffset(self->packHeader, file);
}

/* @from 0x095974
   Builds a file's name (the pack's prefix, the file's name and ".nps"). Returns
   0, or -1 for a bad file. */
int CStreamData_GetFileName(CStreamData *self, int pack, int file, char *out)
{
    const char *name = FixedPackFileName(pack, file);
    if (!name)
        return -1;
    strcpy(out, g_packPrefixes[pack]);
    strcat(out, name);
    strcat(out, ".nps");
    return 0;
}

/* @from 0x095a1c
   Gives a pack its pre-load buffer. Returns the result, or -1. */
int CStreamData_PreLoadSetBuff(CStreamData *self, int pack, void *buf)
{
    if (!self->preLoad)
        return -1;
    return CStreamPreLoad_SetBuff(self->preLoad, pack, buf);
}

/* @from 0x095a58
   Takes a pack's pre-load buffer away. Returns the result, or -1. */
int CStreamData_PreLoadResetBuff(CStreamData *self, int pack)
{
    if (!self->preLoad)
        return -1;
    return CStreamPreLoad_ResetBuff(self->preLoad, pack);
}

/* @from 0x095a94
   Whether a pack's pre-load header is registered. */
int CStreamData_PreLoadIsHeaderRegistered(CStreamData *self, int pack)
{
    if (!self->preLoad)
        return 0;
    return CStreamPreLoad_IsHeaderRegistered(self->preLoad, pack);
}

/* @from 0x095ad4
   Registers a pack's pre-load header. Returns the result, or -1. */
int CStreamData_PreLoadSetHeader(CStreamData *self, int pack, const PreloadHeader *header)
{
    if (!self->preLoad)
        return -1;
    return CStreamPreLoad_SetHeader(self->preLoad, pack, header);
}

/* @from 0x095b10
   Returns a pack's pre-load unit size, or -1. */
int CStreamData_PreLoadGetUnitSize(CStreamData *self, int pack)
{
    if (!self->preLoad)
        return -1;
    return CStreamPreLoad_GetUnitSize(self->preLoad, pack);
}

/* @from 0x095b4c
   Returns a pack's number of pre-loaded streams, or -1. */
int CStreamData_PreLoadGetStreamNum(CStreamData *self, int pack)
{
    if (!self->preLoad)
        return -1;
    return CStreamPreLoad_GetStreamNum(self->preLoad, pack);
}

/* @from 0x095b88
   Returns a pack's pre-load size, or -1. */
int CStreamData_PreLoadGetPackSize(CStreamData *self, int pack)
{
    if (!self->preLoad)
        return -1;
    return CStreamPreLoad_GetPackSize(self->preLoad, pack);
}

/* @from 0x095bc4
   Returns the address of a stream in a pack's pre-load buffer, or 0. */
void *CStreamData_PreLoadSearchBuff(CStreamData *self, int pack, int a)
{
    if (!self->preLoad)
        return 0;
    return CStreamPreLoad_SearchBuffAddr(self->preLoad, pack, a);
}

/* @from 0x095c04
   The number of files of a fixed pack: 30, or -1 for a bad pack. */
int FixedPackFileCount(int pack)
{
    return pack != 0 ? -1 : 30;
}

/* @from 0x095c14
   The name of a file of a fixed pack; there are no names (0). */
const char *FixedPackFileName(int pack, int file)
{
    return 0;
}
