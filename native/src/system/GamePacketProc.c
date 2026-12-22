/* The race's packets from the other machines, sorted by their type into rings and read back by the
   game: eight channels of 28-byte packets, one ring of 17-byte ones and one of time answers. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "system/GamePacketProc.h"
#include "system/NetSession.h"

GamePacketProc g_gamePacketProc;

/* The four functions of one kind of ring. The newest record is given even from an empty ring, as it
   was left there. */
#define RING(T, Rec)                                                                              \
void T##_Create(T *self, int n)                                                                   \
{                                                                                                 \
    self->buf = calloc((size_t)n, sizeof(Rec));                                                   \
    self->size = n;                                                                               \
    self->tail = 0;                                                                               \
    self->head = 0;                                                                               \
}                                                                                                 \
int T##_Pop(T *self, Rec *out)                                                                    \
{                                                                                                 \
    if (self->tail == self->head)                                                                 \
        return -1;                                                                                \
    *out = self->buf[self->head];                                                                 \
    if (++self->head >= self->size)                                                               \
        self->head = 0;                                                                           \
    return 1;                                                                                     \
}                                                                                                 \
void T##_Push(T *self, const Rec *in)                                                             \
{                                                                                                 \
    self->buf[self->tail] = *in;                                                                  \
    if (++self->tail >= self->size)                                                               \
        self->tail = 0;                                                                           \
    if (self->tail == self->head) {                                                               \
        self->head = self->tail + 1;                                                              \
        if (self->head >= self->size)                                                             \
            self->head = 0;                                                                       \
    }                                                                                             \
}                                                                                                 \
int T##_Last(T *self, Rec *out)                                                                   \
{                                                                                                 \
    *out = self->buf[self->tail > 0 ? self->tail - 1 : self->size - 1];                           \
    return self->tail == self->head ? -1 : 1;                                                     \
}

/* @from 0x083948 0x0836bc 0x083990 0x083a18 */
RING(QueueRec32, Rec32)
/* @from 0x08353c 0x0835d4 0x083758 0x083868 */
RING(QueueRec24, Rec24)
/* @from 0x08358c 0x083654 0x0837ec 0x0838e4 */
RING(QueueRec16, Rec16)

/* @from 0x082e34 */
const char *PacketTypeName(int type)
{
    (void)type;
    return "";
}

/* @from 0x082e40 */
const char *PacketChannelName(int ch)
{
    (void)ch;
    return "";
}

/* @from 0x082e4c
   Does nothing. */
void DumpQueuedPackets(void)
{
}

/* @from 0x082e54
   Does nothing. */
void DumpPacket(void)
{
}

static void FreeRings(GamePacketProc *self)
{
    int i;

    for (i = 0; i < RR_COUNT(self->ch); i++) {
        free(self->ch[i].buf);
        self->ch[i].buf = NULL;
    }
    free(self->q24.buf);
    self->q24.buf = NULL;
    free(self->q16.buf);
    self->q16.buf = NULL;
}

/* @from 0x082e5c 0x082e78 0x082e94 0x083480 0x0834fc
   Makes the rings (four records for each channel, three and twenty for the others) in place of those
   there were, and sets the clock to 0. */
void GamePacketProc_Init(GamePacketProc *self)
{
    int i;

    FreeRings(self);
    for (i = 0; i < RR_COUNT(self->ch); i++)
        QueueRec32_Create(&self->ch[i], 4);
    QueueRec24_Create(&self->q24, 3);
    QueueRec16_Create(&self->q16, 20);
    self->time = 0;
}

/* @from 0x082f00 0x082f1c 0x08351c */
void GamePacketProc_Fini(GamePacketProc *self)
{
    GamePacketProc_Clear(self);
    FreeRings(self);
}

/* @from 0x082f38
   Throws every waiting record away. */
void GamePacketProc_Clear(GamePacketProc *self)
{
    Rec32 a;
    Rec24 b;
    Rec16 c;
    int i;

    for (i = 0; i < RR_COUNT(self->ch); i++)
        while (QueueRec32_Pop(&self->ch[i], &a) != -1)
            ;
    while (QueueRec24_Pop(&self->q24, &b) != -1)
        ;
    while (QueueRec16_Pop(&self->q16, &c) != -1)
        ;
}

/* @from 0x082fec
   Reads a packet's header: bits 8 to 15 are its type, which says how long it is, the low byte its
   channel. A type the game does not have gives -1, and no packet is long enough for it. */
void DecodePacketHeader(int header, PacketInfo *info)
{
    static const PacketInfo infos[4] = { { 0, 0, 28 }, { 1, 0, 17 }, { 2, 0, 4 }, { 3, 0, 12 } };
    static const PacketInfo unknown = { -1, 0, INT32_MAX };
    int type = (header & 0xff00) >> 8;

    *info = type < RR_COUNT(infos) ? infos[type] : unknown;
    info->ch = header & 0xff;
}

/* @from 0x083028
   Adds a packet's data and its sender's id to the ring of its type and channel. */
void GamePacketProc_Put(GamePacketProc *self, PacketInfo info, int id, const void *src)
{
    switch (info.type) {
    case 0: {
        Rec32 r = { .id = id };

        memcpy(r.data, src, (size_t)info.size);
        if ((uint32_t)info.ch < RR_COUNT(self->ch))
            QueueRec32_Push(&self->ch[info.ch], &r);
        break;
    }
    case 1: {
        Rec24 r = { .id = id };

        memcpy(r.data, src, (size_t)info.size);
        QueueRec24_Push(&self->q24, &r);
        break;
    }
    case 3: {
        Rec16 r = { .id = id };

        memcpy(r.data, src, (size_t)info.size);
        QueueRec16_Push(&self->q16, &r);
        break;
    }
    }
}

/* Takes a record out of its ring, or only reads the newest. */
static int Take(GamePacketProc *self, PacketInfo info, int *id, void *dst, bool last)
{
    int ret;

    switch (info.type) {
    case 0: {
        Rec32 r = { 0 };

        if ((uint32_t)info.ch >= RR_COUNT(self->ch))
            return -1;
        ret = last ? QueueRec32_Last(&self->ch[info.ch], &r) : QueueRec32_Pop(&self->ch[info.ch], &r);
        memcpy(dst, r.data, (size_t)info.size);
        *id = r.id;
        return ret;
    }
    case 1: {
        Rec24 r = { 0 };

        ret = last ? QueueRec24_Last(&self->q24, &r) : QueueRec24_Pop(&self->q24, &r);
        memcpy(dst, r.data, (size_t)info.size);
        *id = r.id;
        return ret;
    }
    case 3: {
        Rec16 r = { 0 };

        ret = last ? QueueRec16_Last(&self->q16, &r) : QueueRec16_Pop(&self->q16, &r);
        memcpy(dst, r.data, (size_t)info.size);
        *id = r.id;
        return ret;
    }
    }
    return -1;
}

/* @from 0x083110
   Takes the oldest record of a type and channel, its data into dst and its sender's id into *id;
   -1 when there is none. */
int GamePacketProc_Get(GamePacketProc *self, PacketInfo info, int *id, void *dst)
{
    return Take(self, info, id, dst, false);
}

/* @from 0x08321c
   The same with the newest, which stays. */
int GamePacketProc_GetLast(GamePacketProc *self, PacketInfo info, int *id, void *dst)
{
    return Take(self, info, id, dst, true);
}

/* @from 0x083328
   A packet from the machine with that address. One that is too short for its type is dropped. Type 2
   asks for the time and is answered at once with its own four bytes and this clock less 50 (not
   below 0); its answer, type 3, gets this clock written behind it; everything else waits in its
   ring. */
void GamePacketProc_Receive(GamePacketProc *self, const uint8_t *from, int header, char *data, int size)
{
    PacketInfo info, answer;

    DecodePacketHeader(header, &info);
    if (size < info.size) {
        fprintf(stderr, "GamePacketProc::ERROR: size=%d, ndh.DataType=%d(%s), DataSize=%d\n", size,
                info.type, PacketTypeName(info.type), info.size);
        return;
    }
    if (info.type == 2) {
        /* The answer is as long as its type says, longer than what it holds: the rest is 0. */
        struct { Reply r; char rest[4]; } reply = { 0 };

        DecodePacketHeader(0x300, &answer);
        memcpy(&reply.r.stamp, data, sizeof reply.r.stamp);
        reply.r.time = self->time - 50 > 0 ? self->time - 50 : 0;
        CNetSession_SendGamePacket(&g_netSession, from, 0x300, &reply, answer.size);
        return;
    }
    if (info.type == 3)
        memcpy(data + 8, &self->time, sizeof self->time);
    GamePacketProc_Put(self, info, 0, data);
}
