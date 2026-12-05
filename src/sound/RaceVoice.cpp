/* The race voice object file (retail 0x092c74 to 0x0932c0). The race voice player
   (g_raceVoice) plays a voice for a race event on two voices of the race voice bank, skipping
   a repeat of the same event in the same frame; the voice set follows the console
   language. */

int GetLanguage();

/* The sound effect player (src/sound/SePlayer.cpp), called as plain functions with the player
   in the first argument. */
int GetSePlayer(void) __asm__("GetSePlayer");
int SePlayerPlayByName(int player, int bank, int sound, float vol) __asm__("_ZN9CSePlayer10PlayByNameEiif");
void SePlayerStopChannel(int player, int channel) __asm__("_ZN9CSePlayer11StopChannelEi");
int SePlayerStopAll(int player, int unused) __asm__("_ZN9CSePlayer7StopAllEv");
int SePlayerIsChannelFree(int player, int channel) __asm__("_ZN9CSePlayer13IsChannelFreeEi");

extern int g_raceVoiceSePlayer;

struct CSystemFlags {
    int pad0;
    int frame;
};
extern CSystemFlags *g_mainLoopJob;

class CRaceVoice {
public:
    CRaceVoice();
    ~CRaceVoice();
    static CRaceVoice *Get();
    void f_092d10();
    void Reset();
    void Shutdown();
    void PlayEvent(int ev);
    void StopVoices();
    void StopAllSounds(int h);
    void ForgetLastEvent();
    int PickSound(int ev);

    int set;
    long last;
    int voice[2];
    int frame;
};

/* @implements 0x092c74 us _ZN10CRaceVoiceC2Ev
   WHAT IT DOES: Builds the voice player with nothing playing. */
CRaceVoice::CRaceVoice()
{
    Reset();
}

/* @implements 0x092c90 us _ZN10CRaceVoiceC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x092cac us _ZN10CRaceVoiceD2Ev
   WHAT IT DOES: Takes the voice player down. */
CRaceVoice::~CRaceVoice()
{
    Shutdown();
}

/* @implements 0x092cc8 us _ZN10CRaceVoiceD1Ev
   WHAT IT DOES: The same, as the complete object. */

extern CRaceVoice g_raceVoice;

/* @implements 0x092ce4 us _ZN10CRaceVoice3GetEv
   WHAT IT DOES: Opens the race voice bank and returns the voice player. */
CRaceVoice *CRaceVoice::Get()
{
    g_raceVoiceSePlayer = GetSePlayer();
    return &g_raceVoice;
}

/* @implements 0x092d10 us f_092d10
   WHAT IT DOES: Nothing (compiled out). */
void CRaceVoice::f_092d10()
{
}

/* @implements 0x092d18 us _ZN10CRaceVoice5ResetEv
   WHAT IT DOES: Clears the state: no last event (81), no voices, no frame. */
void CRaceVoice::Reset()
{
    last = 81;
    voice[1] = voice[0] = -1;
    frame = -1000;
}

/* @implements 0x092d38 us _ZN10CRaceVoice8ShutdownEv
   WHAT IT DOES: Nothing (compiled out). */
void CRaceVoice::Shutdown()
{
}

/* @draft 0x092d40 us _ZN10CRaceVoice9PlayEventEi
   WHAT IT DOES: Plays the voice for a race event, unless the same event was already played
   this frame: stops what is playing, picks the voice and starts it on both voices.
   Draft: 3 words: the repeat test's second compare. Retail branches on equal to the epilogue and
   falls into `j body; nop`; here it branches on not-equal to the body and `j`s to the epilogue
   (the layout of the second test block, bbro fixup; branch probabilities 7100/2900 in 14.bp).
   `last` is a long: an int store would stop the system flags load being issued first (the int
   store/int load dependence gave priority 9 to the store); int and long are separate alias sets. */
void CRaceVoice::PlayEvent(int ev)
{
    if (last == ev && g_mainLoopJob->frame == frame)
        return;
    StopVoices();
    float vol = 1.0f;
    int v = PickSound(ev);
    voice[0] = SePlayerPlayByName(g_raceVoiceSePlayer, set, v, vol);
    voice[1] = SePlayerPlayByName(g_raceVoiceSePlayer, set, v, vol);
    last = ev;
    frame = g_mainLoopJob->frame;
}

/* @implements 0x092e18 us _ZN10CRaceVoice10StopVoicesEv
   WHAT IT DOES: Stops both voices where they are still playing, and forgets the last event. */
void CRaceVoice::StopVoices()
{
    for (int i = 0; i < 2; i++)
        if (!SePlayerIsChannelFree(g_raceVoiceSePlayer, voice[i]))
            SePlayerStopChannel(g_raceVoiceSePlayer, voice[i]);
    last = 81;
}

/* @implements 0x092e94 us _ZN10CRaceVoice13StopAllSoundsEi
   WHAT IT DOES: Stops every sound of the effect player (the handle is passed but unused). SePlayerStopAll returns int (retail's li v0,1),
   which keeps the bank load in the call's delay slot. */
void CRaceVoice::StopAllSounds(int h)
{
    SePlayerStopAll(g_raceVoiceSePlayer, h);
}

/* @implements 0x092eb4 us _ZN10CRaceVoice15ForgetLastEventEv
   WHAT IT DOES: Forgets the last event. */
void CRaceVoice::ForgetLastEvent()
{
    last = 81;
}

/* @implements 0x092ec0 us _ZN10CRaceVoice9PickSoundEi
   WHAT IT DOES: Picks the voice for a race event. Sets the voice set from the console
   language (633 English, 557 French, 630 Spanish, 583 German, 605 Italian; English for
   American English and anything else) and returns the event's voice number. Events 0 and 1
   choose at random from the frame count: event 0 one of voices 0 to 3, event 1 voice 0 or
   1 from the second voice set (634, 558, 631, 584, 606). Unlisted events give voice 4. */
int CRaceVoice::PickSound(int ev)
{
    int r = 0;
    int rnd = g_mainLoopJob->frame * 0x19660d + 0x3c6ef35f;

    set = 633;
    if (rnd < 0)
        rnd = -rnd;
    if (GetLanguage() == 1)
        set = 633;
    else if (GetLanguage() == 2)
        set = 557;
    else if (GetLanguage() == 3)
        set = 630;
    else if (GetLanguage() == 4)
        set = 583;
    else if (GetLanguage() == 5)
        set = 605;
    else if (GetLanguage() == 6)
        set = 633;
    else
        set = 633;

    switch (ev) {
    case 0:
        if (rnd % 4 == 0)
            r = 0;
        else if (rnd % 4 == 1)
            r = 1;
        else if (rnd % 4 == 2)
            r = 2;
        else if (rnd % 4 == 3)
            r = 3;
        break;
    case 1:
        if (GetLanguage() == 1)
            set = 634;
        else if (GetLanguage() == 2)
            set = 558;
        else if (GetLanguage() == 3)
            set = 631;
        else if (GetLanguage() == 4)
            set = 584;
        else if (GetLanguage() == 5)
            set = 606;
        else if (GetLanguage() == 6)
            set = 634;
        else
            set = 634;
        if (rnd % 2 == 0)
            r = 0;
        else if (rnd % 2 == 1)
            r = 1;
        break;
    case 3: r = 6; break;
    case 4: r = 5; break;
    case 5: r = 7; break;
    case 6: r = 8; break;
    case 7: r = 9; break;
    case 8: r = 10; break;
    case 9: case 10: r = 1; break;
    case 11: r = 11; break;
    case 12: r = 12; break;
    case 13: case 14: r = 1; break;
    case 15: r = 13; break;
    case 16: r = 14; break;
    case 17: case 18: case 19: r = 1; break;
    case 20: r = 15; break;
    case 21: r = 16; break;
    case 22: r = 17; break;
    case 23: r = 18; break;
    case 24: r = 19; break;
    default: r = 4; break;
    case 49: case 58: r = 28; break;
    case 50: case 59: r = 20; break;
    case 51: case 60: r = 26; break;
    case 52: case 61: r = 21; break;
    case 53: case 62: r = 24; break;
    case 54: case 63: r = 22; break;
    case 55: case 64: r = 23; break;
    case 56: case 65: r = 27; break;
    case 57: case 66: r = 25; break;
    case 67: r = 29; break;
    case 68: r = 30; break;
    case 69: r = 31; break;
    case 70: r = 32; break;
    case 71: r = 46; break;
    case 72: r = 47; break;
    case 73: r = 48; break;
    case 74: r = 49; break;
    case 75: r = 50; break;
    case 76: r = 51; break;
    case 77: r = 52; break;
    case 78: r = 53; break;
    case 79: r = 54; break;
    case 80: r = 17; break;
    }
    return r;
}

CRaceVoice g_raceVoice;

/* @implements 0x093204 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the voice player; at exit, destroys it. */

/* @implements 0x093280 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x0932a0 us _GLOBAL__D_
   WHAT IT DOES: The exit entry for this file's static data. */
