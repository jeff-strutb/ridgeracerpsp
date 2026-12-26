/* The player's controls of a race: read from the controller each tick and recorded, or played back. What is
 * stored is the change of each input since the last tick, one coded channel an input, so a recorded run
 * drives exactly as it was driven. */
#include "race/PlayerInputProxy.h"

#include <string.h>

#include "race/NetSim.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_os.h"
#include "sequence/InfoBase.h"

enum { NO_DEVICE = 255 };       /* CCustomController_AssignmentKind: nothing is assigned */
/* The controller's actions, */
enum { ACTION_HANDLE = 0, ACTION_GAS = 2, ACTION_BRAKE = 3, ACTION_SHIFT = 4, ACTION_NITRO = 6 };
/* and the kinds of input they are assigned to: in the low four bits. */
enum { KIND_BUTTON = 0, KIND_BUTTONS = 1, KIND_PRESSURE = 2, KIND_STICK = 3 };
/* The channels. */
enum { CH_GAS, CH_BRAKE, CH_HANDLE_LOW, CH_HANDLE_HIGH, CH_RAW_GAS, CH_RAW_BRAKE, CH_RAW_HANDLE, CH_GEAR, CH_BUTTONS };

/* @from 0x037b78 0x037c34 */
void CPlayerInputProxy_Init(CPlayerInputProxy *self)
{
    CCodec_Init(&self->codec);
    CCodec_SetUp(&self->codec, self->work, 512);
}

/* @from 0x037cf0 0x037d0c */
void CPlayerInputProxy_Fini(CPlayerInputProxy *self)
{
    CCodec_Fini(&self->codec);
}

/* @from 0x037d28 */
void CPlayerInputProxy_SetController(CPlayerInputProxy *self, CCustomController *p)
{
    self->pad = p;
}

/* @from 0x037d30 */
void CPlayerInputProxy_SetControllerNumber(CPlayerInputProxy *self, int n, int a)
{
    (void)a;
    self->pad = &g_pad[n];
}

/* @from 0x037d50 */
void CPlayerInputProxy_FinishRecording(CPlayerInputProxy *self)
{
    CPlayerInputProxy_EndFrame(self);
}

/* @from 0x037d6c
   Starts a recording, or goes back to the start of the one it holds. */
void CPlayerInputProxy_Open(CPlayerInputProxy *self, int mode, int mirrored)
{
    int i;

    self->mirror = mirrored;
    self->mode = mode;
    switch (mode) {
    case INPUT_RECORD:
        CPlayerInputProxy_ResetChannels(self);
        for (i = 0; i < INPUT_CHANNELS; i++)
            CCodec_OpenChannel(&self->codec, i, 1);
        break;
    case INPUT_PLAY:
        for (i = 0; i < INPUT_CHANNELS; i++)
            CCodec_RewindChannel(&self->codec, i);
        break;
    default:
        return;
    }
    memset(&self->last, 0, sizeof self->last);
}

/* Reads the tick's inputs. An input that is assigned to nothing, or to a kind it does not know, is 0. */
static InputFrame ReadInputs(const CPlayerInputProxy *self)
{
    CCustomController *pad = self->pad;
    InputFrame s = { 0 };

    s.rawGas = (int32_t)CCustomController_AssignmentKindWord(pad, ACTION_GAS);
    if (s.rawGas != NO_DEVICE) {
        if ((s.rawGas & 15) == KIND_PRESSURE)
            s.gas = CCustomController_GasLevel(pad);
        else if ((s.rawGas & 15) == KIND_BUTTON)
            s.gas = CCustomController_ActionHeld(pad, ACTION_GAS) * 255;
    }
    s.rawBrake = (int32_t)CCustomController_AssignmentKindWord(pad, ACTION_BRAKE);
    if (s.rawBrake != NO_DEVICE) {
        if ((s.rawBrake & 15) == KIND_PRESSURE)
            s.brake = CCustomController_BrakeLevel(pad);
        else if ((s.rawBrake & 15) == KIND_BUTTON)
            s.brake = CCustomController_ActionHeld(pad, ACTION_BRAKE) * 255;
    }
    s.rawHandle = (int32_t)CCustomController_AssignmentKindWord(pad, ACTION_HANDLE);
    if (s.rawHandle != NO_DEVICE) {
        if ((s.rawHandle & 15) == KIND_BUTTONS) {
            s.handle = CCustomController_HeldHandle(pad);
            if (self->mirror)
                s.handle = -s.handle;
        } else if ((s.rawHandle & 15) == KIND_STICK) {
            s.handle = CCustomController_HandleAnalog(pad);
        }
    }
    if (CCustomController_AssignmentKind(pad, ACTION_SHIFT) == KIND_BUTTONS)
        s.shift = CCustomController_ActionDirectionPressed(pad, ACTION_SHIFT);
    if (CCustomController_AssignmentKind(pad, ACTION_NITRO) == KIND_BUTTON)
        s.sideBrake = CCustomController_ActionPressed(pad, ACTION_NITRO);

    s.gear = g_portTable[pad->base.port] != -1 ? pad->base.mode : 3;
    s.buttons = s.sideBrake << 2 | (s.shift >= 0 ? s.shift : 3);
    return s;
}

/* From the countdown until the player is over the line. */
int PlayerDrives(void)
{
    const RaceInfo *r = g_raceInfoOwner;

    return r && r->playerCar && !r->replay && !NetSim_HandsOff() && r->phase != RACE_FINISHED && r->phase != RACE_RESULT;
}

/* A touch screen shows its wheel and pedals meanwhile. */
static void SayDriving(void)
{
    const RaceInfo *r = g_raceInfoOwner;

    if (PlayerDrives()) {
        os_touch_driving(r->playerCar->engine.manual == TRANSMISSION_MANUAL);
        os_touch_nitrous(r->boostGauge);
    }
}

static void PutChange(CPlayerInputProxy *self, int ch, int32_t now, int32_t before)
{
    CCodec_PutByte(&self->codec, ch, (uint8_t)(now - before));
}

static int32_t GetChanged(CPlayerInputProxy *self, int ch, int32_t before)
{
    return (CCodec_GetByte(&self->codec, ch) + before) % 256;
}

/* @from 0x037f48
   A tick: reads the controller and records what changed, or works out the inputs from the changes recorded.
   Changes count modulo 256, the steering's modulo 65536. */
void CPlayerInputProxy_Do(CPlayerInputProxy *self)
{
    InputFrame *last = &self->last;

    if (self->mode == INPUT_RECORD) {
        InputFrame s = ReadInputs(self);
        int32_t turn = s.handle - last->handle;

        SayDriving();
        if (turn < 0)
            turn += 0x10000;
        PutChange(self, CH_GAS, s.gas, last->gas);
        PutChange(self, CH_BRAKE, s.brake, last->brake);
        CCodec_PutByte(&self->codec, CH_HANDLE_LOW, (uint8_t)turn);
        CCodec_PutByte(&self->codec, CH_HANDLE_HIGH, (uint8_t)(turn / 256));
        PutChange(self, CH_RAW_GAS, s.rawGas, last->rawGas);
        PutChange(self, CH_RAW_BRAKE, s.rawBrake, last->rawBrake);
        PutChange(self, CH_RAW_HANDLE, s.rawHandle, last->rawHandle);
        PutChange(self, CH_GEAR, s.gear, last->gear);
        PutChange(self, CH_BUTTONS, s.buttons, last->buttons);
        *last = s;
    } else if (self->mode == INPUT_PLAY) {
        int32_t turn, shift;

        last->gas = GetChanged(self, CH_GAS, last->gas);
        last->brake = GetChanged(self, CH_BRAKE, last->brake);
        turn = CCodec_GetByte(&self->codec, CH_HANDLE_LOW);
        turn += CCodec_GetByte(&self->codec, CH_HANDLE_HIGH) * 256;
        if (turn > 32767)
            turn -= 0x10000;
        last->handle += turn;
        last->rawGas = GetChanged(self, CH_RAW_GAS, last->rawGas);
        last->rawBrake = GetChanged(self, CH_RAW_BRAKE, last->rawBrake);
        last->rawHandle = GetChanged(self, CH_RAW_HANDLE, last->rawHandle);
        last->gear = GetChanged(self, CH_GEAR, last->gear);
        last->buttons = GetChanged(self, CH_BUTTONS, last->buttons);
        shift = last->buttons & 3;
        last->shift = shift == 3 ? -1 : shift;
        last->sideBrake = last->buttons >> 2 & 1;
    }
}

/* @from 0x038604
   Writes out what the channels still hold of a recording. */
void CPlayerInputProxy_EndFrame(CPlayerInputProxy *self)
{
    int i;

    if (self->mode != INPUT_RECORD)
        return;
    for (i = 0; i < INPUT_CHANNELS; i++)
        CCodec_EndFrame(&self->codec, i);
}

/* @from 0x0386a8 */
void CPlayerInputProxy_ResetChannels(CPlayerInputProxy *self)
{
    int i;

    for (i = 0; i < INPUT_CHANNELS; i++)
        CCodec_CloseChannel(&self->codec, i);
}

/* @from 0x038734 */
void CPlayerInputProxy_SetLastFrame(CPlayerInputProxy *self, const InputFrame *f)
{
    self->last = *f;
}
