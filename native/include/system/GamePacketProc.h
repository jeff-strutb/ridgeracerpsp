/* GamePacketProc.h: the race's network packets, sorted by type into queues. */
#ifndef SYSTEM_GAMEPACKETPROC_H
#define SYSTEM_GAMEPACKETPROC_H

#include "rr/rr_types.h"

/* The records: who sent it, and the packet. */
typedef struct Rec32 { int32_t id; char data[28]; } Rec32;
typedef struct Rec24 { int32_t id; char data[20]; } Rec24;
typedef struct Rec16 { int32_t id; char data[12]; } Rec16;
RR_SIZE32(Rec32, 0x20);
RR_SIZE32(Rec24, 0x18);
RR_SIZE32(Rec16, 0x10);

/* Rings of records; a full one drops its oldest. */
typedef struct QueueRec32 { int32_t head, tail, size; Rec32 *buf; } QueueRec32;
typedef struct QueueRec24 { int32_t head, tail, size; Rec24 *buf; } QueueRec24;
typedef struct QueueRec16 { int32_t head, tail, size; Rec16 *buf; } QueueRec16;
RR_SIZE32(QueueRec32, 0x10);
/* Pop and Last (the newest, which stays) return -1 when the queue is empty, 1 otherwise. */
void QueueRec32_Create(QueueRec32 *self, int n);
int  QueueRec32_Pop(QueueRec32 *self, Rec32 *out);
void QueueRec32_Push(QueueRec32 *self, const Rec32 *in);
int  QueueRec32_Last(QueueRec32 *self, Rec32 *out);
void QueueRec24_Create(QueueRec24 *self, int n);
int  QueueRec24_Pop(QueueRec24 *self, Rec24 *out);
void QueueRec24_Push(QueueRec24 *self, const Rec24 *in);
int  QueueRec24_Last(QueueRec24 *self, Rec24 *out);
void QueueRec16_Create(QueueRec16 *self, int n);
int  QueueRec16_Pop(QueueRec16 *self, Rec16 *out);
void QueueRec16_Push(QueueRec16 *self, const Rec16 *in);
int  QueueRec16_Last(QueueRec16 *self, Rec16 *out);

/* A packet's type (bits 8..15 of its header), channel (the low byte) and size. */
typedef struct PacketInfo {
    int32_t type;
    int32_t ch;
    int32_t size;
} PacketInfo;
RR_SIZE32(PacketInfo, 0xc);

typedef struct Stamp { char c[4]; } Stamp;
/* The answer to a packet of type 2. */
typedef struct Reply {
    Stamp stamp;
    int32_t time;
} Reply;
RR_SIZE32(Reply, 0x8);

typedef struct GamePacketProc {
    int32_t time;
    QueueRec32 ch[8];
    QueueRec24 q24;
    QueueRec16 q16;
} GamePacketProc;
RR_SIZE32(GamePacketProc, 0xa4);
extern GamePacketProc g_gamePacketProc;

void GamePacketProc_Init(GamePacketProc *self);         /* the constructor calls it too */
void GamePacketProc_Fini(GamePacketProc *self);
void GamePacketProc_Clear(GamePacketProc *self);
void GamePacketProc_Put(GamePacketProc *self, PacketInfo info, int id, const void *src);
int  GamePacketProc_Get(GamePacketProc *self, PacketInfo info, int *id, void *dst);     /* -1: none */
int  GamePacketProc_GetLast(GamePacketProc *self, PacketInfo info, int *id, void *dst);
/* from: the 6-byte id of the machine it came from. */
void GamePacketProc_Receive(GamePacketProc *self, const uint8_t *from, int header, char *data, int size);
void DecodePacketHeader(int header, PacketInfo *info);
const char *PacketTypeName(int type);                   /* "" */
const char *PacketChannelName(int ch);                  /* "" */
void DumpQueuedPackets(void);                           /* these two are empty */
void DumpPacket(void);

#endif
