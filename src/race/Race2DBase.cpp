/* The race 2D overlay base object file (retail 0x089438 to 0x0897ec). Fj::CRace2DBase is the
   common part of the race's 2D screens (the normal race overlay and the movie player one): it
   owns the screen fade mask (Fj::CFadeMask) and starts its fades. The file also holds the
   three static objects (the movie player overlay, the normal overlay and the fade mask) and
   the pointer to the overlay in use. */

void BeginCallList();
void EndCallList();

extern "C" {
}

struct Pos16 {
    unsigned short x, y, z;
};
extern "C" void _Z10DrawRect2DPK5Pos16j(const Pos16 *v, unsigned int color);
extern "C" void _ZN2Fj7C2DList13ShowPieceKindEih(void *list, int id, unsigned char on);

namespace Fj {

/* A full screen colour mask that fades in or out. */
class CFadeMask {
public:
    CFadeMask()
    {
        on = 0;
        hold = 0;
        color = 0xff000000;
        frames = 0;
        rate = 0;
        frame = 0;
        alpha = 0xff000000;
    }
    virtual ~CFadeMask() {}
    int Step();
    void Draw();

    bool on;
    int hold;
    unsigned int color;
    unsigned int alpha;
    float frames;
    float rate;
    float frame;
};

class CRace2DBase {
public:
    CRace2DBase()
    {
        mode = 0;
        m24 = 0;
        m28 = 0;
        m40 = 0;
        m1580 = 0;
        m1584 = 0;
        fade = 0;
    }
    virtual ~CRace2DBase() {}
    virtual int Begin(int a, int b);
    virtual void v3() = 0;
    virtual void v4() = 0;
    virtual void v5() = 0;
    void ShowPieceKind(int a, int b);
    void SetFadeVisible(bool on);
    void FadeFromBlack(int frames);
    void FadeToBlack(int frames);

    int mode;
    int m8[4];
    int m24;
    int m28;
    int m32[2];
    int m40;
    int m44[3][128];
    int m1580;
    int m1584;
    CFadeMask *fade;
    void *pieceList;
};

class CRace2DNormal : public CRace2DBase {
public:
    CRace2DNormal() {}
    virtual ~CRace2DNormal() {}
    virtual int Begin(int a, int b);
    virtual void v3();
    virtual void v4();
    virtual void v5();
};

class CRace2DAvPlayer : public CRace2DBase {
public:
    CRace2DAvPlayer() {}
    virtual ~CRace2DAvPlayer() {}
    virtual int Begin(int a, int b);
    virtual void v3();
    virtual void v4();
    virtual void v5();
    int m1596;
};

}

using namespace Fj;

CRace2DAvPlayer g_race2DAvPlayer;
CRace2DNormal g_race2DNormal;
CFadeMask g_fadeMask;
extern CRace2DBase *g_currentOverlay;

/* @implements 0x089438 us _Z13SelectOverlayi
   WHAT IT DOES: Picks the overlay in use (the movie player one when mode is set, else the
   normal one) and gives it the mode. */
extern "C" void _Z13SelectOverlayi(int mode)
{
    if (!mode)
        g_currentOverlay = &g_race2DNormal;
    else
        g_currentOverlay = &g_race2DAvPlayer;
    g_currentOverlay->mode = mode;
}

/* @implements 0x089464 us _ZN2Fj11CRace2DBase5BeginEii
   WHAT IT DOES: The common start: attaches the fade mask. */
int CRace2DBase::Begin(int a, int b)
{
    fade = &g_fadeMask;
    return 1;
}

/* @implements 0x089478 us _ZN2Fj11CRace2DBase13ShowPieceKindEii
   WHAT IT DOES: Shows or hides every piece of a kind in the overlay's piece list (C2DList::ShowPieceKind). */
void CRace2DBase::ShowPieceKind(int a, int b)
{
    _ZN2Fj7C2DList13ShowPieceKindEih(pieceList, a, b);
}

/* @implements 0x089498 us _ZN2Fj11CRace2DBase14SetFadeVisibleEb
   WHAT IT DOES: Shows or hides the fade mask, black and with no fade alpha. */
void CRace2DBase::SetFadeVisible(bool on)
{
    CFadeMask *f = fade;
    f->on = on;
    f->color = 0xff000000;
    f->alpha = 0;
}

/* @implements 0x0894b0 us _ZN2Fj11CRace2DBase13FadeFromBlackEi
   WHAT IT DOES: Starts a fade from black over the given number of frames (the mask hides when
   it is done). */
void CRace2DBase::FadeFromBlack(int frames)
{
    float n = (float)frames;
    CFadeMask *f = fade;
    f->on = 1;
    f->color = 0xff000000;
    f->hold = 0;
    f->frames = n;
    f->frame = 0;
    f->alpha = 0;
    f->rate = -(1.0f / n) * 255.0f;
}

/* @implements 0x089500 us _ZN2Fj11CRace2DBase11FadeToBlackEi
   WHAT IT DOES: Starts a fade to black over the given number of frames (the mask stays). */
void CRace2DBase::FadeToBlack(int frames)
{
    float n = (float)frames;
    CFadeMask *f = fade;
    int one = 1;
    f->hold = one;
    f->on = one;
    f->frames = n;
    f->frame = 0;
    f->color = 0;
    f->alpha = 0;
    f->rate = (1.0f / n) * 255.0f;
}

/* @implements 0x089548 us _ZN2Fj9CFadeMask4StepEv
   WHAT IT DOES: Steps a running fade by one frame and sets the mask's alpha from it; at the
   end stops the fade and, unless the mask is to stay, hides it. */
int CFadeMask::Step()
{
    if (frames != 0.0f) {
        if (frame < frames) {
            float t = frame + 50.0f;
            int a = (int)(rate * t);
            frame = t;
            if (a > 255)
                a = 255;
            alpha = a << 24;
        } else {
            frames = 0.0f;
            if (!hold) {
                color = 0xff000000;
                alpha = 0;
                on = 0;
            }
        }
    }
    return 1;
}

/* @implements 0x0895cc us _ZN2Fj9CFadeMask4DrawEv
   WHAT IT DOES: Draws the mask over the whole screen while it is shown. */
void CFadeMask::Draw()
{
    if (on) {
        Pos16 r[2];
        BeginCallList();
        r[0].x = 0;
        r[0].y = 0;
        r[0].z = 0xffff;
        r[1].x = 480;
        r[1].y = 272;
        r[1].z = 0xffff;
        _Z10DrawRect2DPK5Pos16j(r, color + alpha);
        EndCallList();
    }
}

/* @draft 0x089644 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs (or destroys) the two overlays and the fade mask.
   Remaining difference: only the order of the constructors' zero stores. Retail interleaves
   them: the two overlays' +4..+40 words, then the movie player overlay's +1580/+1584, the
   vtables, the normal overlay's +1588, the mask's +28, then the rest; here each object's
   stores stay together. The order is set by sched1's interblock region pass (-fsched-verbose:
   all 24 zero stores ready at t=0 with equal priority, taken in LUID order), not by sched2. */

/* @implements 0x08973c us _GLOBAL__I_
   WHAT IT DOES: Static construction of the file's objects. */

/* @implements 0x08975c us _GLOBAL__D_
   WHAT IT DOES: Static destruction of the file's objects. */

/* @implements 0x08977c us _ZN2Fj11CRace2DBaseD1Ev
   WHAT IT DOES: The overlay base destructor (resets the vtable). */

/* @implements 0x08978c us _ZN2Fj11CRace2DBaseD0Ev
   WHAT IT DOES: The overlay base deleting destructor. */

/* @implements 0x0897b4 us _ZN2Fj9CFadeMaskD1Ev
   WHAT IT DOES: The fade mask destructor (resets the vtable). */

/* @implements 0x0897c4 us _ZN2Fj9CFadeMaskD0Ev
   WHAT IT DOES: The fade mask deleting destructor. */
