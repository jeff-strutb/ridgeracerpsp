/* The header and the buffer of the one pack of tunes' starts: the size of a start, how many there are
   and where each one stands in the buffer. */
#include "sound/SoundPack.h"
#include "sound/StreamPreLoad.h"

/* @from 0x095cb8 0x095cc4
   Makes the pre-load data with no header and no buffer. */
void CStreamPreLoad_Init(CStreamPreLoad *self)
{
    self->packHeader = 0;
    self->buffer = 0;
}

/* @from 0x095cd0 0x095cd8
   Nothing to release. */
void CStreamPreLoad_Fini(CStreamPreLoad *self)
{
}

/* @from 0x095ce0
   Takes the pack's pre-load buffer. Returns 0, or -1 for a bad pack or no
   buffer. */
int CStreamPreLoad_SetBuff(CStreamPreLoad *self, int pack, void *buf)
{
    if (pack < 0 || pack >= 1)
        return -1;
    if (!buf)
        return -1;
    self->buffer = (char *)buf;
    return 0;
}

/* @from 0x095d44
   Forgets the pack's pre-load buffer. Returns 0, or -1 for a bad pack. */
int CStreamPreLoad_ResetBuff(CStreamPreLoad *self, int pack)
{
    if (pack < 0 || pack >= 1)
        return -1;
    self->buffer = 0;
    return 0;
}

/* @from 0x095d8c
   Registers the pack's pre-load header. Returns 0, or -1 for a bad pack. */
int CStreamPreLoad_SetHeader(CStreamPreLoad *self, int pack, const PreloadHeader *header)
{
    if (pack >= 0 && pack < 1) {
        self->packHeader = header;
    } else {
        return -1;
    }
    return 0;
}

/* @from 0x095de8
   Whether the pack's pre-load header is registered. */
int CStreamPreLoad_IsHeaderRegistered(CStreamPreLoad *self, int pack)
{
    if (pack < 0 || pack >= 1)
        return 0;
    return self->packHeader != 0;
}

/* @from 0x095e24
   Returns the pack's pre-load unit size, or -1. */
int CStreamPreLoad_GetUnitSize(CStreamPreLoad *self, int pack)
{
    if (pack < 0 || pack >= 1)
        return -1;
    if (!self->packHeader)
        return -1;
    return PreloadUnitSize(self->packHeader);
}

/* @from 0x095e70
   Returns the pack's number of pre-loaded streams, or -1. */
int CStreamPreLoad_GetStreamNum(CStreamPreLoad *self, int pack)
{
    if (pack < 0 || pack >= 1)
        return -1;
    if (!self->packHeader)
        return -1;
    return PreloadStreamCount(self->packHeader);
}

/* @from 0x095ebc
   Returns the pack's pre-load size, or -1. */
int CStreamPreLoad_GetPackSize(CStreamPreLoad *self, int pack)
{
    if (pack < 0 || pack >= 1)
        return -1;
    if (!self->packHeader)
        return -1;
    return PreloadSize(self->packHeader);
}

/* @from 0x095f08
   Returns where a stream sits in the pack's pre-load buffer, or 0.
   Returns int: the caller in StreamData.cpp takes it as int. */
void *CStreamPreLoad_SearchBuffAddr(CStreamPreLoad *self, int pack, int stream)
{
    if (pack < 0 || pack >= 1)
        return 0;
    if (!self->packHeader)
        return 0;
    if (!self->buffer)
        return 0;
    int off = PreloadStreamOffset(self->packHeader, stream);
    if (off < 0)
        return 0;
    return self->buffer + off;
}
