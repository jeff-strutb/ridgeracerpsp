/* LeafLoop.h: a place on the course where leaves are blown up again and again (LeafLoopSetup.c,
 * LeafLoopStop.c, LeafLoopTick.cpp). */
#ifndef RACE_LEAFLOOP_H
#define RACE_LEAFLOOP_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct LeafLoop {
    int32_t frame;
    uint8_t count;              /* leaves in the air at most */
    uint8_t unk_5[3];
    Vec3 pos;
    Vec3 rot;                   /* the way they are blown */
    uint8_t colour[3];
    uint8_t used;               /* leaves of this loop in the air */
    uint8_t limit;
    uint8_t unk_25[3];
} LeafLoop;
RR_SIZE32(LeafLoop, 0x28);
RR_OFF32(LeafLoop, used, 0x23);

void StartLeaves(LeafLoop *s);          /* nothing */
void StopLeaves(LeafLoop *s);           /* nothing */
void StartLeafLoop(LeafLoop *s);
void LeafLoopStop(LeafLoop *s);         /* nothing */
void StepLeafLoop(LeafLoop *s);         /* a leaf every 61 frames, up to the limit in the air */

#endif
