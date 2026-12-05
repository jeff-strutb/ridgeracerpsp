/* The menu voice object file (retail 0x092900 to 0x092c74). The menu voice player (g_menuVoice)
   maps a menu event to a voice in the menu voice bank and plays it; the language
   announcement takes its bank by the console language. */

int GetLanguage();

/* The sound effect player (src/sound/SePlayer.cpp), called as plain functions with the player
   in the first argument. */
int GetSePlayer(void) __asm__("GetSePlayer");
int SePlayerPlayByName(int player, int bank, int sound, float vol) __asm__("_ZN9CSePlayer10PlayByNameEiif");
int SePlayerStopChannel(int player) __asm__("_ZN9CSePlayer11StopChannelEi");

extern int g_menuVoiceSePlayer;

class CMenuVoice {
public:
    CMenuVoice();
    ~CMenuVoice();
    static CMenuVoice *Get();
    void f_09299c();
    void Init();
    void Shutdown();
    int PlayEvent(int ev);
    void StopVoices();
    int PickSound(int ev);

    int m0;
    int set;
};

/* @implements 0x092900 us _ZN10CMenuVoiceC2Ev
   WHAT IT DOES: Builds the voice player. */
CMenuVoice::CMenuVoice()
{
    Init();
}

/* @implements 0x09291c us _ZN10CMenuVoiceC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x092938 us _ZN10CMenuVoiceD2Ev
   WHAT IT DOES: Takes the voice player down. */
CMenuVoice::~CMenuVoice()
{
    Shutdown();
}

/* @implements 0x092954 us _ZN10CMenuVoiceD1Ev
   WHAT IT DOES: The same, as the complete object. */

extern CMenuVoice g_menuVoice;

/* @implements 0x092970 us _ZN10CMenuVoice3GetEv
   WHAT IT DOES: Opens the menu voice bank and returns the voice player. */
CMenuVoice *CMenuVoice::Get()
{
    g_menuVoiceSePlayer = GetSePlayer();
    return &g_menuVoice;
}

/* @implements 0x09299c us f_09299c
   WHAT IT DOES: Nothing (compiled out). */
void CMenuVoice::f_09299c()
{
}

/* @implements 0x0929a4 us _ZN10CMenuVoice4InitEv
   WHAT IT DOES: Nothing (compiled out). */
void CMenuVoice::Init()
{
}

/* @implements 0x0929ac us _ZN10CMenuVoice8ShutdownEv
   WHAT IT DOES: Nothing (compiled out). */
void CMenuVoice::Shutdown()
{
}

/* @draft 0x0929b4 us _ZN10CMenuVoice9PlayEventEi
   WHAT IT DOES: Plays the voice for a menu event at full volume from voice set 632 (the
   language announcement picks its own set); returns the voice handle, or -1 when the event
   has no voice (18).
   Draft: retail loads the bank handle before the voice set for the play call (a load order
   tie). 2026-11-16: retail's SePlayerPlayByName is CSePlayer::SePlayerPlayByName(set, snd, vol) and g_menuVoiceSePlayer a
   CSePlayer *; calling it as a method on that pointer compiles identically (no change). */
int CMenuVoice::PlayEvent(int ev)
{
    set = 632;
    m0 = 0;
    int r = -1;
    if (PickSound(ev) != 18)
        r = SePlayerPlayByName(g_menuVoiceSePlayer, set, PickSound(ev), 1.0f);
    return r;
}

/* @implements 0x092a38 us _ZN10CMenuVoice10StopVoicesEv
   WHAT IT DOES: Stops the menu voices. SePlayerStopChannel returns int (retail's li v0,1), which keeps
   the bank handle load in the call's delay slot. */
void CMenuVoice::StopVoices()
{
    SePlayerStopChannel(g_menuVoiceSePlayer);
}

/* @implements 0x092a58 us _ZN10CMenuVoice9PickSoundEi
   WHAT IT DOES: Maps a menu event (0 to 34) to its voice; 8 by default. Event 34, the
   language announcement, also selects the voice set of the console language. */
int CMenuVoice::PickSound(int ev)
{
    int v = 8;
    switch (ev) {
    case 2: v = 1; break;
    case 3: v = 2; break;
    case 4: v = 3; break;
    case 5: v = 4; break;
    case 6: v = 13; break;
    case 9: v = 15; break;
    case 11: v = 12; break;
    case 13:
    case 14:
    case 16: v = 18; break;
    case 21: v = 7; break;
    case 22: v = 9; break;
    case 23: v = 10; break;
    case 1:
    case 12:
    case 17:
    case 18:
    case 19:
    case 20:
    case 24:
    case 25: v = 8; break;
    case 7:
    case 15:
    case 26: v = 5; break;
    case 27: v = 16; break;
    case 29: v = 17; break;
    case 0:
    case 8:
    case 30:
    case 31: v = 6; break;
    case 10:
    case 32: v = 11; break;
    case 28:
    case 33: v = 14; break;
    case 34:
        set = 634;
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
        v = 2;
        break;
    }
    return v;
}

CMenuVoice g_menuVoice;

/* @implements 0x092bb8 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the voice player; at exit, destroys it. */

/* @implements 0x092c34 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x092c54 us _GLOBAL__D_
   WHAT IT DOES: The exit entry for this file's static data. */
