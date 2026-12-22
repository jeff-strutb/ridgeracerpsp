/* The messages of a wireless race: a car's state packed into 28 bytes, the starting grid, the timing
 * question and its answer; and a car's state taken from the car and given back to it. */
#include "race/NetRacePacket.h"

#include <string.h>

#include "system/GamePacketProc.h"
#include "system/NetSession.h"

#define ANGLE_TO_SHORT 10430.378f
#define SHORT_TO_ANGLE 9.58738019e-05f

enum { PACKET_GRID = 0x100, PACKET_TIMING_REQUEST = 0x200, PACKET_TIMING_REPLY = 0x300, CAR_CHANNELS = 8 };

CNetRacePacket g_netRacePacket;
char g_netRacePacketReady;
uint8_t g_noMemberAddress[6];

/* @from 0x083edc
   Sends the time t to this console itself, which answers it when it reads its packets. */
void CNetRacePacket_SendTimingRequest(CNetRacePacket *self, int t)
{
    PacketInfo info;
    int32_t data = t;

    (void)self;
    DecodePacketHeader(PACKET_TIMING_REQUEST, &info);
    CNetSession_SendGamePacket(&g_netSession, g_netSession.self.mac, PACKET_TIMING_REQUEST, &data, info.size);
}

/* @from 0x083f1c
   Takes the oldest answer: its three words. */
int CNetRacePacket_TakeTimingReply(CNetRacePacket *self, int *a, int *b, int *c)
{
    PacketInfo info;
    int id;
    int32_t data[3] = { 0 };
    int r;

    (void)self;
    DecodePacketHeader(PACKET_TIMING_REPLY, &info);
    r = GamePacketProc_Get(&g_gamePacketProc, info, &id, data);
    if (r == -1)
        return -1;
    *a = data[0];
    *b = data[1];
    *c = data[2];
    return r;
}

/* @from 0x083fa8
   Sends a car's state to everybody on channel ch. */
void CNetRacePacket_SendCarState(CNetRacePacket *self, unsigned int ch, const CarState *car, const char id[4])
{
    RacePacket packet;

    if (ch >= CAR_CHANNELS)
        return;
    packet.header = (int32_t)(ch & 0xff);
    CNetRacePacket_PackCarState(self, car, id, packet.data);
    CNetSession_SendGamePacket(&g_netSession, g_broadcastMac, packet.header, packet.data, sizeof packet.data);
}

/* @from 0x084048
   Reads the newest state that came on channel ch. */
int CNetRacePacket_ReceiveCarState(CNetRacePacket *self, unsigned int ch, CarState *car, char id[4])
{
    PacketInfo info;
    int from;
    char data[CARSTATE_PACKED];

    if (ch >= CAR_CHANNELS)
        return -1;
    DecodePacketHeader((int)(ch & 0xff), &info);
    if (GamePacketProc_GetLast(&g_gamePacketProc, info, &from, data) == -1)
        return -1;
    return CNetRacePacket_UnpackCarState(self, data, car, id);
}

/* @from 0x0840f4
   Sends the starting grid to everybody. */
void CNetRacePacket_SendStartingGrid(CNetRacePacket *self, const CStartingGridManager *g)
{
    RacePacket packet = { 0 };
    PacketInfo info;

    packet.header = PACKET_GRID;
    CNetRacePacket_WriteStartingGrid(self, g, packet.data);
    DecodePacketHeader(packet.header, &info);
    CNetSession_SendGamePacket(&g_netSession, g_broadcastMac, packet.header, packet.data, info.size);
}

/* @from 0x084150
   Takes the oldest starting grid received. */
int CNetRacePacket_TakeStartingGrid(CNetRacePacket *self, CStartingGridManager *g)
{
    PacketInfo info;
    int from, r;
    char data[CARSTATE_PACKED] = { 0 };

    DecodePacketHeader(PACKET_GRID, &info);
    r = GamePacketProc_Get(&g_gamePacketProc, info, &from, data);
    if (r == -1)
        return -1;
    CNetRacePacket_ReadStartingGrid(self, data, g);
    return r;
}

/* The sum of the state's first 24 bytes, as words. */
static uint32_t SumWords(const char *data)
{
    uint32_t sum = 0;
    uint32_t word;
    int i;

    for (i = 0; i < 24; i += 4) {
        memcpy(&word, data + i, 4);
        sum += word;
    }
    return sum;
}

/* @from 0x0841e0
   Packs a car's state: the sender's id; 22 bits each of x and z, 18 of y in steps of two, and two flags; the
   velocity in sixteenths, 16 bits each of x and z, 12 of y, and four flags; the three angles, 16 bits each;
   and the sum of it all. */
void CNetRacePacket_PackCarState(CNetRacePacket *self, const CarState *st, const char id[4],
                                 char out[CARSTATE_PACKED])
{
    uint8_t *p = (uint8_t *)out + 4;
    uint32_t placeFlags = (uint32_t)st->boosting << 1 | st->rearBottomed;
    uint32_t driveFlags = (uint32_t)st->skidding << 3 | (uint32_t)st->gas << 2 | (uint32_t)st->brake << 1
                          | st->shifting;
    uint32_t x = (uint32_t)rr_f2i(st->pos.x + 2097152.0f);
    uint32_t z = (uint32_t)rr_f2i(st->pos.z + 2097152.0f);
    uint32_t y = (uint32_t)rr_f2i((st->pos.y + 120000.0f) * 0.5f);
    uint32_t sum;
    Euler e;
    int i;

    (void)self;
    memcpy(out, id, 4);
    p[0] = (uint8_t)x;
    p[1] = (uint8_t)(x >> 8);
    p[2] = (uint8_t)((x >> 16 & 0x3f) | (z & 3) << 6);
    p[3] = (uint8_t)(z >> 2);
    p[4] = (uint8_t)(z >> 10);
    p[5] = (uint8_t)((z >> 18 & 0xf) | (y & 0xf) << 4);
    p[6] = (uint8_t)(y >> 4);
    p[7] = (uint8_t)((y >> 12 & 0x3f) | (placeFlags & 3) << 6);

    p = (uint8_t *)out + 12;
    x = (uint32_t)rr_f2i(st->vel.x * 16.0f + 32768.0f);
    z = (uint32_t)rr_f2i(st->vel.z * 16.0f + 32768.0f);
    y = (uint32_t)rr_f2i(st->vel.y * 16.0f + 2048.0f);
    p[0] = (uint8_t)x;
    p[1] = (uint8_t)(x >> 8);
    p[2] = (uint8_t)z;
    p[3] = (uint8_t)(z >> 8);
    p[4] = (uint8_t)y;
    p[5] = (uint8_t)((y & 0xf00) >> 8 | (driveFlags & 0xf) << 4);

    p = (uint8_t *)out + 18;
    QuatToEulerDup(&e, &st->rot, 4);
    for (i = 0; i < 3; i++) {
        uint32_t a = (uint32_t)rr_f2i(e.a[i] * ANGLE_TO_SHORT);

        p[2 * i] = (uint8_t)a;
        p[2 * i + 1] = (uint8_t)(a >> 8);
    }

    sum = SumWords(out);
    memcpy(out + 24, &sum, 4);
}

static inline float UnpackSpeed(uint32_t v, float zero)
{
    return ((float)v - zero) * 0.0625f;
}

/* @from 0x084580
   Unpacks what PackCarState packed. The state is filled whatever the sum says. */
int CNetRacePacket_UnpackCarState(CNetRacePacket *self, const char in[CARSTATE_PACKED], CarState *car, char id[4])
{
    const uint8_t *p = (const uint8_t *)in + 4;
    int32_t x, y, z;
    uint32_t vx, vy, vz, flags, sum;
    Euler e = { .order = 4 };
    int i;

    (void)self;
    memcpy(id, in, 4);
    x = (p[0] | p[1] << 8 | (p[2] & 0x3f) << 16) - 0x200000;
    z = ((p[2] & 0xc0) >> 6 | p[3] << 2 | p[4] << 10 | (p[5] & 0xf) << 18) - 0x200000;
    y = (p[5] & 0xf0) >> 4 | p[6] << 4 | (p[7] & 0x3f) << 12;
    flags = p[7] >> 6;
    car->boosting = flags >> 1;
    car->rearBottomed = flags & 1;
    car->pos.x = (float)x;
    car->pos.z = (float)z;
    car->pos.y = (float)y * 2.0f - 120000.0f;

    p = (const uint8_t *)in + 12;
    vx = p[0] | (uint32_t)p[1] << 8;
    vz = p[2] | (uint32_t)p[3] << 8;
    vy = p[4] | (uint32_t)(p[5] & 0xf) << 8;
    flags = p[5] >> 4;
    car->skidding = flags >> 3;
    car->gas = (flags & 4) != 0;
    car->brake = (flags & 2) != 0;
    car->shifting = flags & 1;
    car->vel.x = UnpackSpeed(vx, 32768.0f);
    car->vel.z = UnpackSpeed(vz, 32768.0f);
    car->vel.y = UnpackSpeed(vy, 2048.0f);

    p = (const uint8_t *)in + 18;
    for (i = 0; i < 3; i++) {
        Angle a = { (float)(int16_t)(p[2 * i] | p[2 * i + 1] << 8) * SHORT_TO_ANGLE };

        WrapAngleSplitTurn(&a);
        e.a[i] = a.a;
    }
    EulerToQuatDup(&car->rot, &e);

    memcpy(&sum, in + 24, 4);
    return SumWords(in) == sum ? 0 : -1;
}

/* @from 0x084968 */
void CNetRacePacket_WriteStartingGrid(CNetRacePacket *self, const CStartingGridManager *g, char *out)
{
    (void)self;
    CStartingGridManager_WriteMessage(g, (GridMsg *)out);
}

/* @from 0x084988 */
void CNetRacePacket_ReadStartingGrid(CNetRacePacket *self, const char *in, CStartingGridManager *g)
{
    (void)self;
    CStartingGridManager_ReadMessage(g, (const GridMsg *)in);
}

/* ---- a car's state ---- */

/* @from 0x0849a4
   Takes a car's place, velocity and angles, and whether each of six things is on. */
void CarState_FromCar(CarState *self, const CRidgeCar *car)
{
    const CCarBufferPSP *b = &car->base;

    self->pos = b->pos;
    self->rot = b->rot;
    self->vel = b->vel;
    self->boosting = b->boostState == 1;
    self->rearBottomed = !(b->rearBottomed < 0.01f);
    self->skidding = b->skidState != 0;
    self->gas = !(b->gas < 0.01f);
    self->brake = !(b->brake < 0.01f);
    self->shifting = b->shiftState != 0;
}

/* @from 0x084ad0
   Gives a car the state received. */
void CarState_ApplyToCar(const CarState *self, CRidgeCar *car)
{
    CCarBufferPSP *b = &car->base;

    b->pos = self->pos;
    b->rot = self->rot;
    b->vel = self->vel;
    b->boostGauge[0] = self->boosting ? 100.0f : 0.0f;
    b->rearBottomed = self->rearBottomed ? 1.0f : 0.0f;
    b->skidState = self->skidding;
    b->gas = self->gas ? 1.0f : 0.0f;
    b->brake = self->brake ? 1.0f : 0.0f;
    b->shiftState = self->shifting;
}

/* @from 0x084bd8
   Moves the place on by n fiftieths of the velocity, which is per sixteen. */
void CarState_Extrapolate(CarState *self, int n)
{
    float t;

    if (n < 0)
        n = 0;
    t = (float)n / 50.0f;
    self->frames = 0;
    self->pos = v4_make(self->pos.x + t * self->vel.x / 16.0f, self->pos.y + t * self->vel.y / 16.0f,
                        self->pos.z + t * self->vel.z / 16.0f, 1.0f);
}

/* @from 0x084c88 */
void CarState_StepPosition(CarState *self)
{
    self->pos = v4_make(self->pos.x + self->vel.x, self->pos.y + self->vel.y, self->pos.z + self->vel.z, 1.0f);
}

/* @from 0x085320 */
const char *NetRacePacketEmptyName1(void) { return ""; }

/* @from 0x08532c */
const char *NetRacePacketEmptyName2(void) { return ""; }

/* @from 0x085338 */
const char *NetRacePacketEmptyName3(void) { return ""; }
