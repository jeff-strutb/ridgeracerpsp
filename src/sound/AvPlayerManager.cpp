/* The AV player manager object file (retail 0x09816c to 0x09923c): the music player of the
   AV player screen. It plays the tracks of six discs (disc 6 is the DJ disc, whose 30
   entries come from all other discs) with optional shuffle and repeat, follows the pad
   commands (previous and next track, previous and next disc, shuffle, repeat), and keys
   the DJ voice's start and next-track lines in the current language's sound bank on two
   voices. A state machine steps the DJ line, the track's fade in and out and the music
   playback of the music player at g_bgm. */

void SoundDebugPrint(const char *fmt, ...);

int GetLanguage();

extern "C" {
void ConstructVoice(void *voice) __asm__("_ZN6CVoiceC1Ev");
int SoundRandom(void);
int MusicTrackNumber(void *info, int disc, int track);
}

/* One sound voice (36 bytes); its methods are in the voice object file (Voice.cpp). */
struct CVoice {
    CVoice() { ConstructVoice(this); }
    ~CVoice() {}
    int KeyOnID(unsigned short bank, unsigned short tone);
    int KeyOff();
    int IsFinished();
    int state[9];
};

/* The music player (the BGM object): a stream (Stream::CStreamBase, retail 0x094xxx)
   that also plays the AV player's tracks (Stream::CBgm, 0x0964c4). */
namespace Stream {
struct CStreamBase {
    int FadeOut(int time);
    int Stop();
    int IsStopped();
    int GetRemaining();
};
struct CBgm : CStreamBase {
    int StartAvPlayer(int menu);
};
}
extern Stream::CBgm g_bgm;

/* The pad, as far as its analog stick is concerned. */
namespace Controller {
struct CCustomController {
    int PressedHorizontal();
    int PressedVertical();
};
}
extern Controller::CCustomController g_pad[1];
/* The buttons newly pressed this frame (CPad::pressed of g_padReader). */
extern int g_padPressed;

/* A track's information, filled by MusicTrackNumber. */
struct TrackInfo {
    int words[120];
};

class CAvPlayerManager {
public:
    CAvPlayerManager();
    int StartDisc(int disc);
    void Stop();
    void Step();
    void RequestStart();
    void StateIdle();
    void StateStartDj();
    void StateWaitStartDj();
    void StateNextDj();
    void StateWaitNextDj();
    void StateWaitFadeIn();
    void StateWaitNextDjDelay();
    void StateWaitCommand();
    void StateStartTrack();
    void StatePlaying();
    void StateWaitEnd();
    void HandlePad();
    int RunCommand(int cmd);
    void PreviousTrack();
    void NextTrack();
    void RestartTrack();
    void NextDisc();
    void PreviousDisc();
    void ToggleShuffle();
    void ToggleRepeat();
    int StartTrack();
    void StopMusic();
    int FadeOutMusic();
    int KeyOnStartDj();
    int KeyOnNextDj();
    int KeyOffVoices();
    int LookupTrack();
    int ShuffleDisc();
    void ShuffleDjList();
    int CheckDisc(int disc);
    void Reset();
    int GetDjBank();

    unsigned char shuffle;
    unsigned char repeat;
    unsigned char djDisc;
    int curDisc;
    int curTrack;
    int trackNumber;
    int startRequested;
    int command;
    int commandWait;
    int playTime;
    int stateWait;
    int order;
    int shuffleOrder[6];
    int djOrder[30];
    CVoice djVoice;
    CVoice djVoiceSecond;
    int state;
};

static CAvPlayerManager g_avPlayer;

/* @implements 0x09816c us _ZN16CAvPlayerManagerC2Ev
   WHAT IT DOES: Constructs the two voices and initialises the player (base object
   constructor). */
/* @implements 0x0981b4 us _ZN16CAvPlayerManagerC1Ev
   WHAT IT DOES: Same as the base object constructor (complete object constructor). */
CAvPlayerManager::CAvPlayerManager()
{
    Reset();
}

/* @implements 0x0981fc us _ZN16CAvPlayerManager9StartDiscEi
   WHAT IT DOES: Starts the player on a disc (1 to 6): initialises it and selects the disc;
   the DJ disc (6) starts in the DJ list at no track with the list shuffled. Returns -1 for
   an invalid disc. */
int CAvPlayerManager::StartDisc(int disc)
{
    if (CheckDisc(disc) < 0) {
        SoundDebugPrint("CAvPlayerManager: Init Failed! Invalid Disc[%d]\n", disc);
        return -1;
    }
    SoundDebugPrint("CAvPlayerManager: Init Disc[%d]\n", disc);
    Reset();
    curDisc = disc;
    if (disc == 6) {
        djDisc = 1;
        curTrack = -1;
        ShuffleDjList();
    }
    return 0;
}

/* @implements 0x098290 us _ZN16CAvPlayerManager4StopEv
   WHAT IT DOES: Stops the music and both voices and initialises the player. */
void CAvPlayerManager::Stop()
{
    StopMusic();
    KeyOffVoices();
    Reset();
}

/* @implements 0x0982c4 us _ZN16CAvPlayerManager4StepEv
   WHAT IT DOES: The frame step: handles the pad, then runs the current state's step. */
void CAvPlayerManager::Step()
{
    HandlePad();
    switch (state) {
    case 0: StateIdle(); break;
    case 1: StateStartDj(); break;
    case 2: StateWaitStartDj(); break;
    case 3: StateNextDj(); break;
    case 4: StateWaitNextDj(); break;
    case 5: StateWaitNextDjDelay(); break;
    case 6: StateWaitFadeIn(); break;
    case 7: StateWaitCommand(); break;
    case 8: StateStartTrack(); break;
    case 9: StatePlaying(); break;
    case 10: StateWaitEnd(); break;
    }
}

/* @implements 0x0983bc us _ZN16CAvPlayerManager12RequestStartEv
   WHAT IT DOES: Requests the start and looks up the current track. */
void CAvPlayerManager::RequestStart()
{
    startRequested = 1;
    trackNumber = LookupTrack();
}

/* @implements 0x0983ec us _ZN16CAvPlayerManager9StateIdleEv
   WHAT IT DOES: State 0: on a start request, goes to state 1 (DJ start line). */
void CAvPlayerManager::StateIdle()
{
    if (startRequested == 1) {
        state = 1;
        startRequested = 0;
    }
}

/* @implements 0x09840c us _ZN16CAvPlayerManager12StateStartDjEv
   WHAT IT DOES: State 1: keys the DJ start line on and waits for it (state 2). */
void CAvPlayerManager::StateStartDj()
{
    KeyOnStartDj();
    state = 2;
}

/* @implements 0x098438 us _ZN16CAvPlayerManager16StateWaitStartDjEv
   WHAT IT DOES: State 2: when the DJ line has finished, goes to the fade-in wait (state 6). */
void CAvPlayerManager::StateWaitStartDj()
{
    if (djVoice.IsFinished() == 1) {
        state = 6;
        stateWait = 0;
    }
}

/* @implements 0x098478 us _ZN16CAvPlayerManager11StateNextDjEv
   WHAT IT DOES: State 3: keys the DJ next-track line on and waits for it (state 4). */
void CAvPlayerManager::StateNextDj()
{
    KeyOnNextDj();
    state = 4;
}

/* @implements 0x0984a4 us _ZN16CAvPlayerManager15StateWaitNextDjEv
   WHAT IT DOES: State 4: when the DJ line has finished, goes to the fade-in wait (state 6). */
void CAvPlayerManager::StateWaitNextDj()
{
    if (djVoice.IsFinished() == 1) {
        state = 6;
        stateWait = 0;
    }
}

/* @implements 0x0984e4 us _ZN16CAvPlayerManager15StateWaitFadeInEv
   WHAT IT DOES: State 6: waits 500 time units, then goes to the track start (state 8). */
void CAvPlayerManager::StateWaitFadeIn()
{
    if (stateWait >= 500) {
        state = 8;
        stateWait = 0;
    } else {
        stateWait += 16;
    }
}

/* @implements 0x09850c us _ZN16CAvPlayerManager20StateWaitNextDjDelayEv
   WHAT IT DOES: State 5: waits 500 time units, then goes to the DJ next-track line
   (state 3). */
void CAvPlayerManager::StateWaitNextDjDelay()
{
    if (stateWait >= 500) {
        state = 3;
        stateWait = 0;
    } else {
        stateWait += 16;
    }
}

/* @implements 0x098534 us _ZN16CAvPlayerManager16StateWaitCommandEv
   WHAT IT DOES: State 7: after a pad command, waits at least 500 time units and for the
   music to stop, then goes to the DJ next-track line (state 3) after a track change or
   straight to the track start (state 8) otherwise. */
void CAvPlayerManager::StateWaitCommand()
{
    if (commandWait >= 500 && g_bgm.IsStopped() == 1) {
        switch (command) {
        case 1:
        case 3:
        case 4:
            state = 3;
            break;
        default:
            state = 8;
            break;
        }
        return;
    }
    commandWait += 16;
}

/* @implements 0x0985bc us _ZN16CAvPlayerManager15StateStartTrackEv
   WHAT IT DOES: State 8: starts the current track and goes to the playing state (9). */
void CAvPlayerManager::StateStartTrack()
{
    playTime = 0;
    if (StartTrack() >= 0)
        state = 9;
}

/* @implements 0x0985f0 us _ZN16CAvPlayerManager12StatePlayingEv
   WHAT IT DOES: State 9: counts the play time; while the track plays with at most 4000
   time units left, fades it out and goes to the end wait (state 10). */
void CAvPlayerManager::StatePlaying()
{
    int left = g_bgm.GetRemaining();
    playTime += 16;
    if (g_bgm.IsStopped() == 0 && left > 0 && left <= 4000) {
        FadeOutMusic();
        state = 10;
    }
}

/* @implements 0x098674 us _ZN16CAvPlayerManager12StateWaitEndEv
   WHAT IT DOES: State 10: when the music has stopped, repeats the track (state 8) or moves
   to the next track and its wait (state 5). */
void CAvPlayerManager::StateWaitEnd()
{
    if (g_bgm.IsStopped() == 1) {
        playTime = 0;
        stateWait = 0;
        if (repeat) {
            state = 8;
        } else {
            NextTrack();
            state = 5;
        }
    }
}

/* @implements 0x0986d8 us _ZN16CAvPlayerManager9HandlePadEv
   WHAT IT DOES: Turns the pad's buttons and stick into commands: previous and next disc,
   previous and next track (in the first 2000 time units a previous goes to the track
   before, later it restarts the track), shuffle and repeat. */
void CAvPlayerManager::HandlePad()
{
    int pad = g_padPressed;
    int x = g_pad[0].PressedHorizontal();
    int y = g_pad[0].PressedVertical();
    if ((pad & 0x80) || x < 0)
        RunCommand(3);
    if ((pad & 0x20) || x > 0)
        RunCommand(4);
    if ((pad & 0x40) || y < 0)
        RunCommand(1);
    if ((pad & 0x10) || y > 0) {
        if (playTime >= 2000)
            RunCommand(2);
        else
            RunCommand(0);
    }
    if (pad & 0x1000)
        RunCommand(5);
    if (pad & 0x8000)
        RunCommand(6);
}

/* @implements 0x098824 us _ZN16CAvPlayerManager10RunCommandEi
   WHAT IT DOES: Runs a pad command (0 to 6). A track or disc command also stops the music
   and voices, remembers the command and goes to the command wait (state 7). Returns -1 for
   an unknown command. */
int CAvPlayerManager::RunCommand(int cmd)
{
    switch (cmd) {
    case 0: PreviousTrack(); break;
    case 1: NextTrack(); break;
    case 2: RestartTrack(); break;
    case 3: PreviousDisc(); break;
    case 4: NextDisc(); break;
    case 5: ToggleShuffle(); break;
    case 6: ToggleRepeat(); break;
    default: return -1;
    }
    if (cmd != 5 && cmd != 6) {
        commandWait = 0;
        stateWait = 0;
        playTime = 0;
        StopMusic();
        KeyOffVoices();
        command = cmd;
        state = 7;
    }
    return 0;
}

/* @implements 0x098920 us _ZN16CAvPlayerManager13PreviousTrackEv
   WHAT IT DOES: Goes to the previous track (in the DJ list, the shuffled order or the
   disc), wrapping around, and looks it up. */
void CAvPlayerManager::PreviousTrack()
{
    if (djDisc == 1) {
        order--;
        if (order < 0)
            order = 29;
        curTrack = -1;
    } else if (shuffle == 1) {
        order--;
        if (order < 0)
            order = 5;
        curTrack = shuffleOrder[order];
    } else {
        if (curTrack == 0)
            curTrack = 5;
        else
            curTrack--;
    }
    trackNumber = LookupTrack();
}

/* @implements 0x0989cc us _ZN16CAvPlayerManager9NextTrackEv
   WHAT IT DOES: Goes to the next track (in the DJ list, the shuffled order or the disc),
   wrapping around, and looks it up. */
void CAvPlayerManager::NextTrack()
{
    if (djDisc == 1) {
        order++;
        if (order >= 30)
            order = 0;
        curTrack = -1;
    } else if (shuffle == 1) {
        order++;
        if (order >= 6)
            order = 0;
        curTrack = shuffleOrder[order];
    } else {
        if (curTrack == 5)
            curTrack = 0;
        else
            curTrack++;
    }
    trackNumber = LookupTrack();
}

/* @implements 0x098a78 us _ZN16CAvPlayerManager12RestartTrackEv
   WHAT IT DOES: Nothing (the restart command needs no change). */
void CAvPlayerManager::RestartTrack()
{
}

/* @implements 0x098a80 us _ZN16CAvPlayerManager8NextDiscEv
   WHAT IT DOES: Goes to the next disc (after 5 the DJ disc, after it disc 1) at its first
   track, reshuffles when shuffle is on, and looks the track up. */
void CAvPlayerManager::NextDisc()
{
    djDisc = 0;
    curTrack = 0;
    order = 0;
    if (curDisc == 6) {
        curDisc = 1;
    } else if (curDisc == 5) {
        curDisc = 6;
        djDisc = 1;
        curTrack = -1;
        ShuffleDjList();
    } else {
        curDisc++;
    }
    if (shuffle == 1 && djDisc == 0)
        ShuffleDisc();
    trackNumber = LookupTrack();
}

/* @implements 0x098b2c us _ZN16CAvPlayerManager12PreviousDiscEv
   WHAT IT DOES: Goes to the previous disc (before 1 the DJ disc, before it disc 5) at its
   first track, reshuffles when shuffle is on, and looks the track up. */
void CAvPlayerManager::PreviousDisc()
{
    djDisc = 0;
    curTrack = 0;
    order = 0;
    if (curDisc == 6) {
        curDisc = 5;
    } else if (curDisc == 1) {
        curDisc = 6;
        djDisc = 1;
        curTrack = -1;
        ShuffleDjList();
    } else {
        curDisc--;
    }
    if (shuffle == 1 && djDisc == 0)
        ShuffleDisc();
    trackNumber = LookupTrack();
}

/* @implements 0x098bd4 us _ZN16CAvPlayerManager13ToggleShuffleEv
   WHAT IT DOES: Toggles shuffle; turning it on shuffles the disc's tracks (not on the DJ
   disc). */
void CAvPlayerManager::ToggleShuffle()
{
    if (shuffle == 1) {
        shuffle = 0;
        order = 0;
    } else {
        shuffle = 1;
        if (djDisc == 0)
            ShuffleDisc();
    }
}

/* @implements 0x098c1c us _ZN16CAvPlayerManager12ToggleRepeatEv
   WHAT IT DOES: Toggles repeat. */
void CAvPlayerManager::ToggleRepeat()
{
    if (repeat == 1)
        repeat = 0;
    else
        repeat = 1;
}

/* @implements 0x098c3c us _ZN16CAvPlayerManager10StartTrackEv
   WHAT IT DOES: Looks up the current track and starts it on the music player. */
int CAvPlayerManager::StartTrack()
{
    trackNumber = LookupTrack();
    return g_bgm.StartAvPlayer(trackNumber);
}

/* @implements 0x098c74 us _ZN16CAvPlayerManager9StopMusicEv
   WHAT IT DOES: Clears the play time and stops the music. */
void CAvPlayerManager::StopMusic()
{
    playTime = 0;
    g_bgm.Stop();
}

/* @implements 0x098c98 us _ZN16CAvPlayerManager12FadeOutMusicEv
   WHAT IT DOES: Fades the music out over 4000 time units. */
int CAvPlayerManager::FadeOutMusic()
{
    return g_bgm.FadeOut(4000);
}

/* @implements 0x098cbc us _ZN16CAvPlayerManager12KeyOnStartDjEv
   WHAT IT DOES: Keys one of four random DJ start lines (tones 6, 5, 4, 3) of the
   language's bank on both voices; logs and returns -1 for an invalid bank or tone. */
int CAvPlayerManager::KeyOnStartDj()
{
    int bank = GetDjBank();
    int tone = -1;
    int r = SoundRandom() % 4;
    switch (r) {
    case 0: tone = 6; break;
    case 1: tone = 5; break;
    case 2: tone = 4; break;
    case 3: tone = 3; break;
    }
    if (bank < 0) {
        SoundDebugPrint("CAvPlayerManager: KeyOnStartDj Failed! Invalid BankId[%d]\n", bank);
        return -1;
    }
    if (tone < 0) {
        SoundDebugPrint("CAvPlayerManager: KeyOnStartDj Failed! Invalid ToneNo[%d]\n", tone);
        return -1;
    }
    djVoiceSecond.KeyOnID(bank, tone);
    return djVoice.KeyOnID(bank, tone);
}

/* @implements 0x098db0 us _ZN16CAvPlayerManager11KeyOnNextDjEv
   WHAT IT DOES: Keys one of four random DJ next-track lines (tones 2, 1, 0, 7) of the
   language's bank on both voices; logs and returns -1 for an invalid bank or tone. */
int CAvPlayerManager::KeyOnNextDj()
{
    int bank = GetDjBank();
    int tone = -1;
    int r = SoundRandom() % 4;
    switch (r) {
    case 0: tone = 2; break;
    case 1: tone = 1; break;
    case 2: tone = 0; break;
    case 3: tone = 7; break;
    }
    if (bank < 0) {
        SoundDebugPrint("CAvPlayerManager: KeyOnNextDj Failed! Invalid BankId[%d]\n", bank);
        return -1;
    }
    if (tone < 0) {
        SoundDebugPrint("CAvPlayerManager: KeyOnNextDj Failed! Invalid ToneNo[%d]\n", tone);
        return -1;
    }
    djVoiceSecond.KeyOnID(bank, tone);
    return djVoice.KeyOnID(bank, tone);
}

/* @implements 0x098ea4 us _ZN16CAvPlayerManager12KeyOffVoicesEv
   WHAT IT DOES: Stops both voices. */
int CAvPlayerManager::KeyOffVoices()
{
    djVoiceSecond.KeyOff();
    return djVoice.KeyOff();
}

/* @implements 0x098ed8 us _ZN16CAvPlayerManager11LookupTrackEv
   WHAT IT DOES: Returns the current track's number: the DJ list entry, or the disc's track
   (through the shuffled order when shuffle is on) looked up by disc and track. */
int CAvPlayerManager::LookupTrack()
{
    TrackInfo info;
    if (djDisc == 1)
        return djOrder[order];
    if (shuffle == 1) {
        curTrack = shuffleOrder[order];
        return MusicTrackNumber(&info, curDisc, curTrack + 1);
    }
    return MusicTrackNumber(&info, curDisc, curTrack + 1);
}

/* @implements 0x098f4c us _ZN16CAvPlayerManager11ShuffleDiscEv
   WHAT IT DOES: Shuffles the disc's six tracks into the shuffled order. */
int CAvPlayerManager::ShuffleDisc()
{
    int a[6];
    int i, n;
    int k;
    for (i = 0, k = 0; i < 6; i++, k++)
        a[i] = k;
    for (n = 6; n > 0;) {
        int r = SoundRandom() % n;
        n--;
        shuffleOrder[n] = a[r];
        a[r] = a[n];
        a[n] = -1;
    }
    return 0;
}

/* @draft 0x098ff0 us _ZN16CAvPlayerManager13ShuffleDjListEv
   WHAT IT DOES: Builds the DJ list: the six tracks of discs 1 to 5, shuffled.
   Remaining difference: retail keeps the track counter in s0 and the list pointer in s1;
   here they are swapped (the code is otherwise the same). Declaration orders, a do-while,
   a pre-increment argument and a pointer local do not change the allocation. */
void CAvPlayerManager::ShuffleDjList()
{
    TrackInfo info;
    int a[30];
    int disc, track, n;
    n = 0;
    for (disc = 1; disc < 6; disc++)
        for (track = 0; track < 6;) {
            track++;
            a[n] = MusicTrackNumber(&info, disc, track);
            n++;
        }
    for (n = 30; n > 0;) {
        int r = SoundRandom() % n;
        n--;
        djOrder[n] = a[r];
        a[r] = a[n];
        a[n] = -1;
    }
}

/* @implements 0x0990c8 us _ZN16CAvPlayerManager9CheckDiscEi
   WHAT IT DOES: Returns 0 for a valid disc (1 to 6), else -1. */
int CAvPlayerManager::CheckDisc(int disc)
{
    return (disc >= 1 && disc <= 6) - 1;
}

/* @implements 0x0990d8 us _ZN16CAvPlayerManager5ResetEv
   WHAT IT DOES: Initialises the player: disc 1, no command, shuffle, repeat and DJ list
   off, every counter, order and list entry zero, state 0. */
void CAvPlayerManager::Reset()
{
    int i;
    curDisc = 1;
    command = -1;
    shuffle = 0;
    repeat = 0;
    djDisc = 0;
    curTrack = 0;
    trackNumber = 0;
    startRequested = 0;
    commandWait = 0;
    playTime = 0;
    stateWait = 0;
    order = 0;
    for (i = 0; i < 6; i++)
        shuffleOrder[i] = 0;
    for (i = 0; i < 30; i++)
        djOrder[i] = 0;
    state = 0;
}

/* @implements 0x099148 us _ZN16CAvPlayerManager9GetDjBankEv
   WHAT IT DOES: Returns the DJ voice's sound bank for the current language (-1 for an
   unknown language). */
int CAvPlayerManager::GetDjBank()
{
    int bank;
    switch (GetLanguage()) {
    case 0:
    case 1:
    case 6:
        bank = 607;
        break;
    case 2: bank = 556; break;
    case 3: bank = 629; break;
    case 4: bank = 582; break;
    case 5: bank = 604; break;
    default: bank = -1; break;
    }
    return bank;
}

/* @implements 0x0991b8 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global AV player manager at startup. */
/* @implements 0x0991fc us _GLOBAL__I_
   WHAT IT DOES: Startup entry of the object file's static data. */
/* @implements 0x09921c us _GLOBAL__D_
   WHAT IT DOES: Shutdown entry of the object file's static data. */
