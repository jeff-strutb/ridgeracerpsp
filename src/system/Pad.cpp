/* The pad reader object file (retail 0x09936c to 0x0995e0): reads the pad's buttons and
   analog stick once a frame and derives the newly pressed buttons and their key repeat
   (a first delay, then a rate) for fourteen buttons. The object file also holds the debug
   text screen object at g_debugText, whose constructor is the only static initialisation. */

extern "C" {
typedef struct SceCtrlData {
    unsigned int TimeStamp;
    unsigned int Buttons;
    unsigned char Lx;
    unsigned char Ly;
    unsigned char Rsrv[6];
} SceCtrlData;
int sceCtrlReadBufferPositive(SceCtrlData *pad_data, int count);
}

struct CPad {
    void InitPad(int repeatDelay, int repeatRate);
    void StepRepeat(int i, unsigned int bit);
    void ReadPad();

    unsigned int buttons;
    unsigned int prev;
    unsigned int pressed;
    unsigned int repeat;
    int repeatDelay;
    int repeatRate;
    int count[14];
    int x;
    int y;
};

/* The debug text screen's settings (only the constructor's default is known here). */
struct CDebugColor {
    CDebugColor() : v(128) {}
    int v;
};
struct CDebugText {
    int m0;
    int m4;
    int m8;
    CDebugColor colour;
};

CDebugText g_debugText;
CPad g_padReader;
SceCtrlData g_padData;

/* @implements 0x09936c us _ZN4CPad7InitPadEii
   WHAT IT DOES: Clears the pad state and sets the key repeat's first delay and rate; every
   button's repeat count starts at the delay. */
void CPad::InitPad(int repeatDelay, int repeatRate)
{
    int i;
    this->repeatRate = repeatRate;
    buttons = 0;
    prev = 0;
    pressed = 0;
    repeat = 0;
    y = 0;
    x = 0;
    this->repeatDelay = repeatDelay;
    for (i = 0; i < 14; i++)
        count[i] = repeatDelay;
}

/* @implements 0x0993ac us _ZN4CPad10StepRepeatEij
   WHAT IT DOES: Key repeat of one button: while held, counts down and adds the button to
   the repeat set each time the count runs out (restarting at the rate); when released,
   restarts the count at the first delay. */
void CPad::StepRepeat(int i, unsigned int bit)
{
    if (buttons & bit) {
        if (--count[i] == 0) {
            count[i] = repeatRate;
            repeat |= bit;
        }
    } else {
        count[i] = repeatDelay;
    }
}

/* @implements 0x0993fc us _ZN4CPad7ReadPadEv
   WHAT IT DOES: Reads the pad: keeps the previous buttons, reads the new ones and the
   stick (centred; zero while a hold or system button is down), sets the newly pressed
   buttons and runs the key repeat of the fourteen buttons. */
void CPad::ReadPad()
{
    SceCtrlData *d = &g_padData;
    prev = buttons;
    sceCtrlReadBufferPositive(d, 1);
    buttons = d->Buttons;
    if (buttons & 0x30000) {
        y = 0;
        x = 0;
    } else {
        x = d->Lx - 128;
        y = d->Ly - 128;
    }
    repeat = pressed = buttons & ~prev;
    StepRepeat(0, 0x10);
    StepRepeat(1, 0x40);
    StepRepeat(2, 0x80);
    StepRepeat(3, 0x20);
    StepRepeat(4, 0x2000);
    StepRepeat(5, 0x4000);
    StepRepeat(6, 0x1000);
    StepRepeat(7, 0x8000);
    StepRepeat(8, 0x100);
    StepRepeat(9, 0x200);
    StepRepeat(10, 0x1);
    StepRepeat(11, 0x8);
    StepRepeat(12, 0x10000);
    StepRepeat(13, 0x20000);
}

/* @implements 0x099570 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the debug text screen object at startup. */
/* @implements 0x0995b4 us _GLOBAL__I_
   WHAT IT DOES: Startup entry of the object file's static data. */
/* @implements 0x0995d4 us _ZN10CDebugTextC1Ev
   WHAT IT DOES: The compiler-generated constructor of the debug text screen object: sets
   its colour default. */
