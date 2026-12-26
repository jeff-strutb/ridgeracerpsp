/* PlayerInputProxy.h: CPlayerInputProxy, the player's controls of a race, read from the controller and
 * recorded, or played back from a recording: one frame of input a tick.
 */
#ifndef RACE_PLAYERINPUTPROXY_H
#define RACE_PLAYERINPUTPROXY_H

#include "rr/rr_types.h"
#include "system/CustomController.h"
#include "system/Huffman.h"             /* CCodec */

enum { INPUT_RECORD = 0, INPUT_PLAY = 1 };      /* CPlayerInputProxy.mode */
enum { INPUT_CHANNELS = 9 };                    /* one an input's changes; the steering has two */

typedef struct InputFrame {
    int32_t gas;
    int32_t brake;
    int32_t handle;
    int32_t shift;
    int32_t sideBrake;
    int32_t rawGas;             /* as the controller gave them */
    int32_t rawBrake;
    int32_t rawHandle;
    int32_t gear;
    int32_t buttons;
} InputFrame;
RR_SIZE32(InputFrame, 0x28);

typedef struct CPlayerInputProxy {
    int32_t mode;
    int32_t mirror;             /* the course is mirrored: so is the steering */
    CCustomController *pad;
    CCodec codec;
    uint8_t unk_c1c[8];         /* the codec's own in the original, never used */
    InputFrame last;            /* this tick's, once Do has run */
    uint8_t work[0x20000];      /* the codec's blocks */
} CPlayerInputProxy;
RR_SIZE32(CPlayerInputProxy, 0x20c4c);
RR_OFF32(CPlayerInputProxy, last, 0xc24);

void CPlayerInputProxy_Init(CPlayerInputProxy *self);
void CPlayerInputProxy_Fini(CPlayerInputProxy *self);
void CPlayerInputProxy_SetController(CPlayerInputProxy *self, CCustomController *p);
void CPlayerInputProxy_SetControllerNumber(CPlayerInputProxy *self, int n, int a);
void CPlayerInputProxy_Open(CPlayerInputProxy *self, int mode, int mirrored);
void CPlayerInputProxy_Do(CPlayerInputProxy *self);             /* a tick */
void CPlayerInputProxy_EndFrame(CPlayerInputProxy *self);       /* writes out what the channels hold */
void CPlayerInputProxy_FinishRecording(CPlayerInputProxy *self);
void CPlayerInputProxy_ResetChannels(CPlayerInputProxy *self);
void CPlayerInputProxy_SetLastFrame(CPlayerInputProxy *self, const InputFrame *f);
int  PlayerDrives(void);                /* a race is on and the player's own car is driven, not a replay's */

#endif
