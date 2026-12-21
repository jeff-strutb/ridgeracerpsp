/* A screen fade sequence object file (retail 0x0ff778 to 0x0ffb1c), with one static object
   (g_fadeSequence). Its step drives the screen fade colours of ScreenFade.cpp by state: a timed
   fade in from black, a fixed tint, a tint scaled by a level, or (state 0) a slow fade of
   the picture through two other passes. */

extern "C" {
void _Z9ResetFadev(void);
int _Z12WriteFadeFanPj(int b);
int PictureFadeStart(int a);
void PictureFadeStop(void);
int WritePictureFadeAt(int b);
int WritePictureFade(int b);
void PictureFadeUpdate(void);
void SunFlareStart(void);
void SunFlareStep(void);
int SunFlareDraw(int a, int b);
void SunFlareEnd(void);
void StopFade(void);
void UpdateFade(void);
}

extern int g_sunFlareOn;            /* use the second pass */
extern unsigned char g_pictureFadeOn[]; /* the picture fade is on */
extern int g_fadeInset;            /* fade colours (ScreenFade.cpp) */
extern int g_fadeLevel;
extern int g_fadeCentreAlpha;
extern int g_fadeGrey;

class CFadeSequence {
public:
    CFadeSequence();
    ~CFadeSequence();
    void Start();
    void Stop();
    int Draw(int a, int b);
    void Update();

    int frames;             /* frames in the state */
    int state;             /* state */
    int lastState;             /* state of the last step */
    float pictureLevel;          /* picture fade level */
    float tintLevel;          /* tint level */
    signed char fadedIn;    /* the fade in has finished */
};

/* @implements 0x0ff778 us _ZN13CFadeSequenceC2Ev
   WHAT IT DOES: Nothing (base object constructor). */
/* @implements 0x0ff780 us _ZN13CFadeSequenceC1Ev
   WHAT IT DOES: Nothing (complete object constructor). */
CFadeSequence::CFadeSequence()
{
}

/* @implements 0x0ff788 us _ZN13CFadeSequenceD2Ev
   WHAT IT DOES: Nothing (base object destructor). */
/* @implements 0x0ff790 us _ZN13CFadeSequenceD1Ev
   WHAT IT DOES: Nothing (complete object destructor). */
CFadeSequence::~CFadeSequence()
{
}

/* @implements 0x0ff798 us _ZN13CFadeSequence5StartEv
   WHAT IT DOES: Sets up the passes and clears the sequence (picture fade level 1). */
void CFadeSequence::Start()
{
    PictureFadeStart(1);
    SunFlareStart();
    _Z9ResetFadev();
    state = 0;
    lastState = 0;
    pictureLevel = 1.0f;
    tintLevel = 0;
    fadedIn = 0;
    frames = 0;
}

/* @implements 0x0ff7f0 us _ZN13CFadeSequence4StopEv
   WHAT IT DOES: Releases the passes. */
void CFadeSequence::Stop()
{
    StopFade();
    PictureFadeStop();
    SunFlareStep();
}

/* The tint once the fade in has ended. */
static inline void HoldTint()
{
    g_fadeLevel = 150;
    g_fadeInset = 7;
    g_fadeGrey = 37;
    g_fadeCentreAlpha = 0;
}

/* @draft 0x0ff81c us _ZN13CFadeSequence4DrawEii
   WHAT IT DOES: The per frame step: sets the fade colours for the state (state 1 fades in
   from black over 30 frames, state 2 holds the tint, state 3 scales it by the tint level)
   and runs the fade pass; state 0 instead runs the picture fade passes while that fade is
   on. Returns what the passes hand back.
   DRAFT: 11 of 138 words differ, all in the state 3 block: retail multiplies by 0, 7 and 150 in
   that order, here by 0, 150 and 7. The last statement's product, where tintLevel dies, issues
   ahead of the second one's, so the inset's statement is the last in retail's source. */
int CFadeSequence::Draw(int a, int b)
{
    if (g_sunFlareOn)
        b = SunFlareDraw(a, b);
    int st = state;
    if (st != lastState) {
        if (st == 1) {
            pictureLevel = 0;
            fadedIn = 0;
            frames = 0;
        }
    }
    if (st != 0) {
        if (st == 1) {
            if (!fadedIn) {
                if (frames >= 30)
                    fadedIn = 1;
                float t = (float)frames / 30.0f;
                g_fadeInset = 7;
                g_fadeGrey = 37;
                g_fadeLevel = (int)((1.0f - t) * 145.0f + t * 150.0f);
                g_fadeCentreAlpha = (int)((1.0f - t) * 110.0f + t * 0.0f);
            } else {
                HoldTint();
            }
        } else if (st == 2) {
            HoldTint();
        } else if (st == 3) {
            g_fadeCentreAlpha = (int)(tintLevel * 0.0f);
            g_fadeInset = (int)(tintLevel * 7.0f);
            g_fadeLevel = (int)(tintLevel * 150.0f);
            g_fadeGrey = 37;
        }
        b = _Z12WriteFadeFanPj(b);
        frames++;
    } else if (g_pictureFadeOn[0]) {
        if (pictureLevel < 1.0f) {
            b = WritePictureFadeAt(b);
            pictureLevel += 0.0033333334f;
        } else {
            b = WritePictureFade(b);
        }
    }
    return b;
}

/* @implements 0x0ffa44 us _ZN13CFadeSequence6UpdateEv
   WHAT IT DOES: Runs the three passes' per frame updates. */
void CFadeSequence::Update()
{
    PictureFadeUpdate();
    SunFlareEnd();
    UpdateFade();
}

CFadeSequence g_fadeSequence;

/* @implements 0x0ffa70 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the sequence object at startup and destructs it at shutdown. */

/* @implements 0x0ffadc us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x0ffafc us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */
