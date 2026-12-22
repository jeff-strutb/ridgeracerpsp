/* The controller object file (retail 0x041d34 to 0x0425b0, "Controller::CController").
   A controller reads the pad each frame and keeps, for every one of its 24 inputs, whether it is
   held, newly pressed or auto-repeating, plus an analog strength (0 to 255) per input; the
   analog stick's four directions are inputs 14 to 17. */

/* The pad state read by the system each frame. */
struct PadData {
    int buttons;
    int m4;
    int pressed;
    int m12[17];
    int stickX;
    int stickY;
};
extern PadData g_padReader;
extern signed char g_controllerOpenValue;

/* Whether a button was pressed this frame. */
inline bool Pressed(int m)
{
    return g_padReader.pressed & m;
}
extern char g_controllerOpenBytes[2];
extern signed char g_portTable[];

namespace Controller {
class CController {
public:
    virtual void Open(int port, unsigned char delay, unsigned char rate);
    virtual ~CController() {}
    virtual void Update();
    void ResetRepeatTimers();
    void ResetRepeatTimer(int i);
    void ReadPad();
    void UpdateDigitalInput(int mask, int i, short v);
    void UpdateAnalogInput(int mask, int i, int v, int dir, int boost);

    /* Counts an input's auto-repeat down; when it runs out the input repeats. */
    void Repeat(int mask, int i)
    {
        if (--timer[i] == 0) {
            timer[i] = rate;
            repeat |= mask;
        }
    }

    signed char port;
    signed char mode;
    int hold;
    int last;
    int trig;
    int repeat;
    short level[24];
    unsigned char timer[24];
    unsigned char delay;
    unsigned char rate;
    int setOnOpen100;
};
}

using namespace Controller;

/* @implements 0x041d34 us _ZN10Controller11CController4OpenEihh
   WHAT IT DOES: opens the controller on a port with an auto-repeat delay and rate: records the
   port in the port table, clears the input state and every input's level, and sets every
   input's repeat timer to the delay. */
void CController::Open(int p, unsigned char d, unsigned char r)
{
    port = p;
    g_portTable[port] = p;
    g_controllerOpenBytes[0] = 0;
    g_controllerOpenBytes[1] = 0;
    rate = r;
    hold = 0;
    last = 0;
    trig = 0;
    repeat = 0;
    delay = d;
    for (int i = 0; i < 24; i++) {
        level[i] = 0;
        timer[i] = delay;
    }
    mode = 3;
    g_controllerOpenValue = -1;
    setOnOpen100 = 1;
}

/* @implements 0x041dc4 us _ZN10Controller11CController17ResetRepeatTimersEv
   WHAT IT DOES: restarts every input's repeat timer at the delay. */
void CController::ResetRepeatTimers()
{
    for (int i = 0; i < 24; i++)
        timer[i] = delay;
}

/* @implements 0x041de8 us _ZN10Controller11CController16ResetRepeatTimerEi
   WHAT IT DOES: restarts one input's repeat timer at the delay. */
void CController::ResetRepeatTimer(int i)
{
    timer[i] = delay;
}

/* @implements 0x041df8 us _Z15GetPortReadModeaa
   WHAT IT DOES: the mode a port is to be read in; always 0 (the local pad). */
signed char GetPortReadMode(signed char port, signed char mode)
{
    return 0;
}

/* @implements 0x041e00 us _Z22StartOrTrianglePressedv
   WHAT IT DOES: whether the START (0x8) or TRIANGLE (0x1000) button of the pad was pressed this frame. */
bool StartOrTrianglePressed()
{
    return Pressed(8) || Pressed(0x1000);
}

/* @implements 0x041e2c us _Z12CrossPressedv
   WHAT IT DOES: whether the CROSS button (0x4000) of the pad was pressed this frame. */
int CrossPressed()
{
    if (g_padReader.pressed & 0x4000)
        return 1;
    return 0;
}

/* @implements 0x041e40 us ControllerReturnZero
   WHAT IT DOES: always 0. */
int ControllerReturnZero()
{
    return 0;
}

/* @implements 0x041e48 us _ZN10Controller11CController6UpdateEv
   WHAT IT DOES: the per frame update: picks the read mode for the port, clears the state when
   it changes, reads the pad in mode 0 and otherwise clears the inputs and their timers. */
void CController::Update()
{
    signed char old = mode;
    mode = GetPortReadMode(g_portTable[port], old);
    if (mode != old) {
        hold = 0;
        last = 0;
        trig = 0;
        repeat = 0;
        for (int i = 0; i < 24; i++)
            level[i] = 0;
    }
    if (mode == 0) {
        ReadPad();
    } else {
        hold = 0;
        last = 0;
        trig = 0;
        repeat = 0;
        for (int i = 0; i < 24; i++) {
            timer[i] = delay;
            level[i] = 0;
        }
    }
}

/* @implements 0x041f18 us _ZN10Controller11CController7ReadPadEv
   WHAT IT DOES: reads the pad: maps the held and the pressed buttons to the controller's input
   bits, then updates every input's level and repeat, the stick's four directions from its
   doubled axes, and adds the newly pressed inputs to the repeating ones. */
void CController::ReadPad()
{
    PadData *pad = &g_padReader;
    int axis[2];
    int b = pad->buttons;
    int p = pad->pressed;
    axis[0] = pad->stickX * 2;
    axis[1] = pad->stickY * 2;
    last = hold;
    hold = 0;
    trig = 0;
    repeat = 0;
    if (b & 0x10)
        hold |= 4;
    if (b & 0x40)
        hold |= 0x10;
    if (b & 0x80)
        hold |= 0x20;
    if (b & 0x20)
        hold |= 0x8;
    if (b & 0x8)
        hold |= 0x2;
    if (b & 0x1)
        hold |= 0x1;
    if (b & 0x4000)
        hold |= 0x1000;
    if (b & 0x2000)
        hold |= 0x800;
    if (b & 0x8000)
        hold |= 0x2000;
    if (b & 0x1000)
        hold |= 0x400;
    if (b & 0x100)
        hold |= 0x100;
    if (b & 0x200)
        hold |= 0x200;
    if (b & 0x10000)
        hold |= 0x400000;
    if (b & 0x20000)
        hold |= 0x800000;
    if (p & 0x10)
        trig |= 4;
    if (p & 0x40)
        trig |= 0x10;
    if (p & 0x80)
        trig |= 0x20;
    if (p & 0x20)
        trig |= 0x8;
    if (p & 0x8)
        trig |= 0x2;
    if (p & 0x1)
        trig |= 0x1;
    if (p & 0x4000)
        trig |= 0x1000;
    if (p & 0x2000)
        trig |= 0x800;
    if (p & 0x8000)
        trig |= 0x2000;
    if (p & 0x1000)
        trig |= 0x400;
    if (p & 0x100)
        trig |= 0x100;
    if (p & 0x200)
        trig |= 0x200;
    if (p & 0x10000)
        trig |= 0x400000;
    if (p & 0x20000)
        trig |= 0x800000;
    UpdateDigitalInput(1, 0, 0);
    UpdateDigitalInput(2, 1, 0);
    UpdateDigitalInput(4, 2, 0);
    UpdateDigitalInput(8, 3, 0);
    UpdateDigitalInput(0x10, 4, 0);
    UpdateDigitalInput(0x20, 5, 0);
    UpdateDigitalInput(0x40, 6, 0);
    UpdateDigitalInput(0x80, 7, 0);
    UpdateDigitalInput(0x100, 8, 0);
    UpdateDigitalInput(0x200, 9, 0);
    UpdateDigitalInput(0x400, 10, 0);
    UpdateDigitalInput(0x800, 11, 0);
    UpdateDigitalInput(0x1000, 12, 0);
    UpdateDigitalInput(0x2000, 13, 0);
    UpdateAnalogInput(0x4000, 14, axis[0], -1, 0);
    UpdateAnalogInput(0x8000, 15, axis[0], 1, 0);
    UpdateAnalogInput(0x10000, 16, axis[1], -1, 0);
    UpdateAnalogInput(0x20000, 17, axis[1], 1, 0);
    UpdateDigitalInput(0x40000, 18, 0);
    UpdateDigitalInput(0x80000, 19, 0);
    UpdateDigitalInput(0x100000, 20, 0);
    UpdateDigitalInput(0x200000, 21, 0);
    UpdateDigitalInput(0x400000, 22, 0);
    UpdateDigitalInput(0x800000, 23, 0);
    repeat |= trig;
}

/* @implements 0x042438 us ControllerReturnOne
   WHAT IT DOES: always 1. */
int ControllerReturnOne()
{
    return 1;
}

/* @implements 0x042440 us _ZN10Controller11CController18UpdateDigitalInputEiis
   WHAT IT DOES: updates a digital input: stores its level and, while it is held, counts its
   repeat down; when it is released its repeat timer restarts at the delay. */
void CController::UpdateDigitalInput(int mask, int i, short v)
{
    level[i] = v;
    if (hold & mask)
        Repeat(mask, i);
    else
        timer[i] = delay;
}

/* @draft 0x0424a4 us _ZN10Controller11CController17UpdateAnalogInputEiiiii
   WHAT IT DOES: updates an analog input from an axis value in the given direction: values the
   other way give level 0; past the dead zone (128) the value is boosted and clamped to 255,
   the input counts as held (and pressed if it was not held last frame) and repeats.
   Remaining difference: retail stores the level before the 128 test (the test result reuses
   the address register v0) and fills that branch's slot from the timer reset (bnezl); here
   the test is hoisted above the store into v1 and the store fills the slot. The `slti` in v0
   after `sh` is an anti dependence on the dying address register, so in retail the compare
   came after the store when local-alloc ran; here sched1 hoists it first (priority 2 vs 1),
   then it cannot share v0. What keeps sched1 from hoisting it in retail is open. Storing in both
   arms of the clamp to split the block is not it: the 255 arm is then sent past the test. */
void CController::UpdateAnalogInput(int mask, int i, int v, int dir, int boost)
{
    if (v >= 0) {
        if (dir < 0) {
            level[i] = 0;
            return;
        }
    } else {
        if (dir >= 0) {
            level[i] = 0;
            return;
        }
        v = -v;
    }
    if (boost != 0 && v > 128)
        v += boost;
    if (v >= 256)
        v = 255;
    level[i] = v;
    if (v > 128) {
        hold |= mask;
        if (!(last & mask))
            trig |= mask;
        Repeat(mask, i);
    } else
        timer[i] = delay;
}

/* @implements 0x042578 us _ZN10Controller11CControllerD1Ev
   WHAT IT DOES: the destructor (nothing to release). */

/* @implements 0x042588 us _ZN10Controller11CControllerD0Ev
   WHAT IT DOES: the deleting destructor. */
