/* NetRacePacket.h: the messages of a wireless race, and CarState, a car's state as it is sent. The bytes
 * sent are little-endian and packed bit by bit: they are no struct.
 */
#ifndef RACE_NETRACEPACKET_H
#define RACE_NETRACEPACKET_H

#include "race/RidgeCarBase.h"
#include "race/StartingGrid.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

enum { CARSTATE_PACKED = 28 };          /* bytes */

typedef struct CarState {
    /* How the shown state follows the one received (race/CarStateFollow.h). */
    float speed;
    float rate;
    float maxSpeed;
    float minSpeed;
    int32_t clearedAtRestart10;
    int32_t clearedAtRestart14;
    uint8_t unk_18[8];
    int32_t frames;             /* since the state was received */
    bool boosting;
    bool rearBottomed;
    bool skidding;
    bool gas;
    bool brake;
    bool shifting;
    bool catchUpFast;           /* the received place is over 100000 away */
    uint8_t unk_2b[5];
    Vec4 pos;
    Vec4 vel;
    Quat rot;
} CarState;
RR_SIZE32(CarState, 0x60);
RR_OFF32(CarState, frames, 0x20);
RR_OFF32(CarState, catchUpFast, 0x2a);
RR_OFF32(CarState, pos, 0x30);
RR_OFF32(CarState, rot, 0x50);

/* A packet: the header has the type in bits 8 to 15 and the channel in the low byte
   (system/GamePacketProc.h). */
typedef struct RacePacket {
    int32_t header;
    char data[CARSTATE_PACKED];
} RacePacket;
RR_SIZE32(RacePacket, 0x20);

/* It keeps nothing. */
typedef struct CNetRacePacket {
    uint8_t unk_0;
} CNetRacePacket;

extern CNetRacePacket g_netRacePacket;
extern char g_netRacePacketReady;
extern uint8_t g_noMemberAddress[6];    /* used when a member is not found */

void CarState_FromCar(CarState *self, const CRidgeCar *car);
void CarState_ApplyToCar(const CarState *self, CRidgeCar *car);
void CarState_Extrapolate(CarState *self, int n);       /* n frames ahead; frames becomes 0 */
void CarState_StepPosition(CarState *self);

void CNetRacePacket_SendTimingRequest(CNetRacePacket *self, int t);
/* The Take and Receive functions return -1 when nothing came. */
int CNetRacePacket_TakeTimingReply(CNetRacePacket *self, int *a, int *b, int *c);
void CNetRacePacket_SendCarState(CNetRacePacket *self, unsigned int ch, const CarState *car, const char id[4]);
int CNetRacePacket_ReceiveCarState(CNetRacePacket *self, unsigned int ch, CarState *car, char id[4]);
void CNetRacePacket_SendStartingGrid(CNetRacePacket *self, const CStartingGridManager *g);
int CNetRacePacket_TakeStartingGrid(CNetRacePacket *self, CStartingGridManager *g);
void CNetRacePacket_PackCarState(CNetRacePacket *self, const CarState *st, const char id[4],
                                 char out[CARSTATE_PACKED]);
/* 0 when the sum agrees. */
int CNetRacePacket_UnpackCarState(CNetRacePacket *self, const char in[CARSTATE_PACKED], CarState *car, char id[4]);
void CNetRacePacket_WriteStartingGrid(CNetRacePacket *self, const CStartingGridManager *g, char *out);
void CNetRacePacket_ReadStartingGrid(CNetRacePacket *self, const char *in, CStartingGridManager *g);

const char *NetRacePacketEmptyName1(void);      /* "", all three */
const char *NetRacePacketEmptyName2(void);
const char *NetRacePacketEmptyName3(void);

#endif
