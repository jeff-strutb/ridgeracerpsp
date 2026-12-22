/* The music player of the menus. It plays the tunes of six discs (disc 6 is the DJ's: every tune of
   the others in an order of his) with shuffle and repeat, follows the pad (tune, disc, shuffle,
   repeat), and has the DJ say a line before a tune, in the player's language. A state machine leads
   from the DJ's line over a pause to the tune and its fade out. */
#include "sequence/MenuData.h"
#include "sound/AvPlayerManager.h"
#include "sound/Bgm.h"
#include "sound/SoundMath.h"
#include "system/CustomController.h"
#include "system/Language.h"
#include "system/Pad.h"

CAvPlayerManager g_avPlayer;

/* @from 0x09816c 0x0981b4
   Constructs the two voices and initialises the player. */
void CAvPlayerManager_Init(CAvPlayerManager *self)
{
    CVoice_Init(&self->djVoice);
    CVoice_Init(&self->djVoiceSecond);
    CAvPlayerManager_Reset(self);
}

/* @from 0x0981fc
   Starts the player on a disc (1 to 6): initialises it and selects the disc;
   the DJ disc (6) starts in the DJ list at no track with the list shuffled. Returns -1 for
   an invalid disc. */
int CAvPlayerManager_StartDisc(CAvPlayerManager *self, int disc)
{
    if (CAvPlayerManager_CheckDisc(self, disc) < 0)
        return -1;
    CAvPlayerManager_Reset(self);
    self->curDisc = disc;
    if (disc == 6) {
        self->djDisc = 1;
        self->curTrack = -1;
        CAvPlayerManager_ShuffleDjList(self);
    }
    return 0;
}

/* @from 0x098290
   Stops the music and both voices and initialises the player. */
void CAvPlayerManager_Stop(CAvPlayerManager *self)
{
    CAvPlayerManager_StopMusic(self);
    CAvPlayerManager_KeyOffVoices(self);
    CAvPlayerManager_Reset(self);
}

/* @from 0x0982c4
   The frame step: handles the pad, then runs the current state's step. */
void CAvPlayerManager_Step(CAvPlayerManager *self)
{
    CAvPlayerManager_HandlePad(self);
    switch (self->state) {
    case AV_IDLE: CAvPlayerManager_StateIdle(self); break;
    case AV_START_DJ: CAvPlayerManager_StateStartDj(self); break;
    case AV_WAIT_START_DJ: CAvPlayerManager_StateWaitStartDj(self); break;
    case AV_NEXT_DJ: CAvPlayerManager_StateNextDj(self); break;
    case AV_WAIT_NEXT_DJ: CAvPlayerManager_StateWaitNextDj(self); break;
    case AV_WAIT_NEXT_DJ_DELAY: CAvPlayerManager_StateWaitNextDjDelay(self); break;
    case AV_WAIT_FADE_IN: CAvPlayerManager_StateWaitFadeIn(self); break;
    case AV_WAIT_COMMAND: CAvPlayerManager_StateWaitCommand(self); break;
    case AV_START_TRACK: CAvPlayerManager_StateStartTrack(self); break;
    case AV_PLAYING: CAvPlayerManager_StatePlaying(self); break;
    case AV_WAIT_END: CAvPlayerManager_StateWaitEnd(self); break;
    }
}

/* @from 0x0983bc
   Requests the start and looks up the current track. */
void CAvPlayerManager_RequestStart(CAvPlayerManager *self)
{
    self->startRequested = 1;
    self->trackNumber = CAvPlayerManager_LookupTrack(self);
}

/* @from 0x0983ec
   On a start request, goes on to the DJ's line. */
void CAvPlayerManager_StateIdle(CAvPlayerManager *self)
{
    if (self->startRequested == 1) {
        self->state = AV_START_DJ;
        self->startRequested = 0;
    }
}

/* @from 0x09840c
   Keys the DJ start line on and waits for it. */
void CAvPlayerManager_StateStartDj(CAvPlayerManager *self)
{
    CAvPlayerManager_KeyOnStartDj(self);
    self->state = AV_WAIT_START_DJ;
}

/* @from 0x098438
   When the DJ line has finished, goes to the fade-in wait. */
void CAvPlayerManager_StateWaitStartDj(CAvPlayerManager *self)
{
    if (CVoice_IsFinished(&self->djVoice) == 1) {
        self->state = AV_WAIT_FADE_IN;
        self->stateWait = 0;
    }
}

/* @from 0x098478
   Keys the DJ next-track line on and waits for it. */
void CAvPlayerManager_StateNextDj(CAvPlayerManager *self)
{
    CAvPlayerManager_KeyOnNextDj(self);
    self->state = AV_WAIT_NEXT_DJ;
}

/* @from 0x0984a4
   When the DJ line has finished, goes to the fade-in wait. */
void CAvPlayerManager_StateWaitNextDj(CAvPlayerManager *self)
{
    if (CVoice_IsFinished(&self->djVoice) == 1) {
        self->state = AV_WAIT_FADE_IN;
        self->stateWait = 0;
    }
}

/* @from 0x0984e4
   Waits 500 milliseconds, then goes to the track start. */
void CAvPlayerManager_StateWaitFadeIn(CAvPlayerManager *self)
{
    if (self->stateWait >= 500) {
        self->state = AV_START_TRACK;
        self->stateWait = 0;
    } else {
        self->stateWait += 16;
    }
}

/* @from 0x09850c
   Waits 500 milliseconds, then goes to the DJ next-track line. */
void CAvPlayerManager_StateWaitNextDjDelay(CAvPlayerManager *self)
{
    if (self->stateWait >= 500) {
        self->state = AV_NEXT_DJ;
        self->stateWait = 0;
    } else {
        self->stateWait += 16;
    }
}

/* @from 0x098534
   After a pad command, waits at least 500 milliseconds and for the
   music to stop, then goes to the DJ next-track line after a track change or
   straight to the track start otherwise. */
void CAvPlayerManager_StateWaitCommand(CAvPlayerManager *self)
{
    if (self->commandWait >= 500 && CStreamBase_IsStopped(&g_bgm.base) == 1) {
        switch (self->command) {
        case AV_NEXT_TRACK:
        case AV_PREVIOUS_DISC:
        case AV_NEXT_DISC:
            self->state = AV_NEXT_DJ;
            break;
        default:
            self->state = AV_START_TRACK;
            break;
        }
        return;
    }
    self->commandWait += 16;
}

/* @from 0x0985bc
   Starts the current track and plays on. */
void CAvPlayerManager_StateStartTrack(CAvPlayerManager *self)
{
    self->playTime = 0;
    if (CAvPlayerManager_StartTrack(self) >= 0)
        self->state = AV_PLAYING;
}

/* @from 0x0985f0
   Counts the play time; while the track plays with at most 4000
   milliseconds left, fades it out and goes to the end wait. */
void CAvPlayerManager_StatePlaying(CAvPlayerManager *self)
{
    int left = CStreamBase_GetRemaining(&g_bgm.base);
    self->playTime += 16;
    if (CStreamBase_IsStopped(&g_bgm.base) == 0 && left > 0 && left <= 4000) {
        CAvPlayerManager_FadeOutMusic(self);
        self->state = AV_WAIT_END;
    }
}

/* @from 0x098674
   When the music has stopped, repeats the track or moves
   to the next track and its wait. */
void CAvPlayerManager_StateWaitEnd(CAvPlayerManager *self)
{
    if (CStreamBase_IsStopped(&g_bgm.base) == 1) {
        self->playTime = 0;
        self->stateWait = 0;
        if (self->repeat) {
            self->state = AV_START_TRACK;
        } else {
            CAvPlayerManager_NextTrack(self);
            self->state = AV_WAIT_NEXT_DJ_DELAY;
        }
    }
}

/* @from 0x0986d8
   Turns the pad's buttons and stick into commands: previous and next disc,
   previous and next track (in the first 2000 milliseconds a previous goes to the track
   before, later it restarts the track), shuffle and repeat. */
void CAvPlayerManager_HandlePad(CAvPlayerManager *self)
{
    uint32_t pad = g_padReader.pressed;
    int x = CCustomController_PressedHorizontal(&g_pad[0]);
    int y = CCustomController_PressedVertical(&g_pad[0]);
    if ((pad & PAD_LEFT) || x < 0)
        CAvPlayerManager_RunCommand(self, AV_PREVIOUS_DISC);
    if ((pad & PAD_RIGHT) || x > 0)
        CAvPlayerManager_RunCommand(self, AV_NEXT_DISC);
    if ((pad & PAD_DOWN) || y < 0)
        CAvPlayerManager_RunCommand(self, AV_NEXT_TRACK);
    if ((pad & PAD_UP) || y > 0) {
        if (self->playTime >= 2000)
            CAvPlayerManager_RunCommand(self, AV_RESTART_TRACK);
        else
            CAvPlayerManager_RunCommand(self, AV_PREVIOUS_TRACK);
    }
    if (pad & PAD_TRIANGLE)
        CAvPlayerManager_RunCommand(self, AV_SHUFFLE);
    if (pad & PAD_SQUARE)
        CAvPlayerManager_RunCommand(self, AV_REPEAT);
}

/* @from 0x098824
   Runs a pad command (0 to 6). A track or disc command also stops the music
   and voices, remembers the command and goes to the command wait. Returns -1 for
   an unknown command. */
int CAvPlayerManager_RunCommand(CAvPlayerManager *self, int cmd)
{
    switch (cmd) {
    case AV_PREVIOUS_TRACK: CAvPlayerManager_PreviousTrack(self); break;
    case AV_NEXT_TRACK: CAvPlayerManager_NextTrack(self); break;
    case AV_RESTART_TRACK: CAvPlayerManager_RestartTrack(self); break;
    case AV_PREVIOUS_DISC: CAvPlayerManager_PreviousDisc(self); break;
    case AV_NEXT_DISC: CAvPlayerManager_NextDisc(self); break;
    case AV_SHUFFLE: CAvPlayerManager_ToggleShuffle(self); break;
    case AV_REPEAT: CAvPlayerManager_ToggleRepeat(self); break;
    default: return -1;
    }
    if (cmd != AV_SHUFFLE && cmd != AV_REPEAT) {
        self->commandWait = 0;
        self->stateWait = 0;
        self->playTime = 0;
        CAvPlayerManager_StopMusic(self);
        CAvPlayerManager_KeyOffVoices(self);
        self->command = cmd;
        self->state = AV_WAIT_COMMAND;
    }
    return 0;
}

/* @from 0x098920
   Goes to the previous track (in the DJ list, the shuffled order or the
   disc), wrapping around, and looks it up. */
void CAvPlayerManager_PreviousTrack(CAvPlayerManager *self)
{
    if (self->djDisc == 1) {
        self->order--;
        if (self->order < 0)
            self->order = 29;
        self->curTrack = -1;
    } else if (self->shuffle == 1) {
        self->order--;
        if (self->order < 0)
            self->order = 5;
        self->curTrack = self->shuffleOrder[self->order];
    } else {
        if (self->curTrack == 0)
            self->curTrack = 5;
        else
            self->curTrack--;
    }
    self->trackNumber = CAvPlayerManager_LookupTrack(self);
}

/* @from 0x0989cc
   Goes to the next track (in the DJ list, the shuffled order or the disc),
   wrapping around, and looks it up. */
void CAvPlayerManager_NextTrack(CAvPlayerManager *self)
{
    if (self->djDisc == 1) {
        self->order++;
        if (self->order >= 30)
            self->order = 0;
        self->curTrack = -1;
    } else if (self->shuffle == 1) {
        self->order++;
        if (self->order >= 6)
            self->order = 0;
        self->curTrack = self->shuffleOrder[self->order];
    } else {
        if (self->curTrack == 5)
            self->curTrack = 0;
        else
            self->curTrack++;
    }
    self->trackNumber = CAvPlayerManager_LookupTrack(self);
}

/* @from 0x098a78
   Nothing: the tune stays the same. */
void CAvPlayerManager_RestartTrack(CAvPlayerManager *self)
{
}

/* @from 0x098a80
   Goes to the next disc (after 5 the DJ disc, after it disc 1) at its first
   track, reshuffles when shuffle is on, and looks the track up. */
void CAvPlayerManager_NextDisc(CAvPlayerManager *self)
{
    self->djDisc = 0;
    self->curTrack = 0;
    self->order = 0;
    if (self->curDisc == 6) {
        self->curDisc = 1;
    } else if (self->curDisc == 5) {
        self->curDisc = 6;
        self->djDisc = 1;
        self->curTrack = -1;
        CAvPlayerManager_ShuffleDjList(self);
    } else {
        self->curDisc++;
    }
    if (self->shuffle == 1 && self->djDisc == 0)
        CAvPlayerManager_ShuffleDisc(self);
    self->trackNumber = CAvPlayerManager_LookupTrack(self);
}

/* @from 0x098b2c
   Goes to the previous disc (before 1 the DJ disc, before it disc 5) at its
   first track, reshuffles when shuffle is on, and looks the track up. */
void CAvPlayerManager_PreviousDisc(CAvPlayerManager *self)
{
    self->djDisc = 0;
    self->curTrack = 0;
    self->order = 0;
    if (self->curDisc == 6) {
        self->curDisc = 5;
    } else if (self->curDisc == 1) {
        self->curDisc = 6;
        self->djDisc = 1;
        self->curTrack = -1;
        CAvPlayerManager_ShuffleDjList(self);
    } else {
        self->curDisc--;
    }
    if (self->shuffle == 1 && self->djDisc == 0)
        CAvPlayerManager_ShuffleDisc(self);
    self->trackNumber = CAvPlayerManager_LookupTrack(self);
}

/* @from 0x098bd4
   Toggles shuffle; turning it on shuffles the disc's tracks (not on the DJ
   disc). */
void CAvPlayerManager_ToggleShuffle(CAvPlayerManager *self)
{
    if (self->shuffle == 1) {
        self->shuffle = 0;
        self->order = 0;
    } else {
        self->shuffle = 1;
        if (self->djDisc == 0)
            CAvPlayerManager_ShuffleDisc(self);
    }
}

/* @from 0x098c1c
   Toggles repeat. */
void CAvPlayerManager_ToggleRepeat(CAvPlayerManager *self)
{
    if (self->repeat == 1)
        self->repeat = 0;
    else
        self->repeat = 1;
}

/* @from 0x098c3c
   Looks up the current track and starts it on the music player. */
int CAvPlayerManager_StartTrack(CAvPlayerManager *self)
{
    self->trackNumber = CAvPlayerManager_LookupTrack(self);
    return CBgm_StartAvPlayer(&g_bgm, self->trackNumber);
}

/* @from 0x098c74
   Clears the play time and stops the music. */
void CAvPlayerManager_StopMusic(CAvPlayerManager *self)
{
    self->playTime = 0;
    CStreamBase_Stop(&g_bgm.base);
}

/* @from 0x098c98
   Fades the music out over 4000 milliseconds. */
int CAvPlayerManager_FadeOutMusic(CAvPlayerManager *self)
{
    return CStreamBase_FadeOut(&g_bgm.base, 4000);
}

/* @from 0x098cbc
   Keys one of four random DJ start lines (tones 6, 5, 4, 3) of the
   language's bank on both voices; returns -1 for an invalid bank or tone. */
int CAvPlayerManager_KeyOnStartDj(CAvPlayerManager *self)
{
    int bank = CAvPlayerManager_GetDjBank(self);
    int tone = -1;
    int r = SoundRandom() % 4;
    switch (r) {
    case 0: tone = 6; break;
    case 1: tone = 5; break;
    case 2: tone = 4; break;
    case 3: tone = 3; break;
    }
    if (bank < 0)
        return -1;
    if (tone < 0)
        return -1;
    CVoice_KeyOnID(&self->djVoiceSecond, bank, tone);
    return CVoice_KeyOnID(&self->djVoice, bank, tone);
}

/* @from 0x098db0
   Keys one of four random DJ next-track lines (tones 2, 1, 0, 7) of the
   language's bank on both voices; returns -1 for an invalid bank or tone. */
int CAvPlayerManager_KeyOnNextDj(CAvPlayerManager *self)
{
    int bank = CAvPlayerManager_GetDjBank(self);
    int tone = -1;
    int r = SoundRandom() % 4;
    switch (r) {
    case 0: tone = 2; break;
    case 1: tone = 1; break;
    case 2: tone = 0; break;
    case 3: tone = 7; break;
    }
    if (bank < 0)
        return -1;
    if (tone < 0)
        return -1;
    CVoice_KeyOnID(&self->djVoiceSecond, bank, tone);
    return CVoice_KeyOnID(&self->djVoice, bank, tone);
}

/* @from 0x098ea4
   Stops both voices. */
int CAvPlayerManager_KeyOffVoices(CAvPlayerManager *self)
{
    CVoice_KeyOff(&self->djVoiceSecond);
    return CVoice_KeyOff(&self->djVoice);
}

/* @from 0x098ed8
   Returns the current track's number: the DJ list entry, or the disc's track
   (through the shuffled order when shuffle is on) looked up by disc and track. */
int CAvPlayerManager_LookupTrack(CAvPlayerManager *self)
{
    MusicText info = {0};
    if (self->djDisc == 1)
        return self->djOrder[self->order];
    if (self->shuffle == 1) {
        self->curTrack = self->shuffleOrder[self->order];
        return MusicTrackNumber(&info, self->curDisc, self->curTrack + 1);
    }
    return MusicTrackNumber(&info, self->curDisc, self->curTrack + 1);
}

/* @from 0x098f4c
   Shuffles the disc's six tracks into the shuffled order. */
int CAvPlayerManager_ShuffleDisc(CAvPlayerManager *self)
{
    int a[6];
    int i, n;
    int k;
    for (i = 0, k = 0; i < 6; i++, k++)
        a[i] = k;
    for (n = 6; n > 0;) {
        int r = SoundRandom() % n;
        n--;
        self->shuffleOrder[n] = a[r];
        a[r] = a[n];
        a[n] = -1;
    }
    return 0;
}

/* @from 0x098ff0
   Builds the DJ list: the six tracks of discs 1 to 5, shuffled. */
void CAvPlayerManager_ShuffleDjList(CAvPlayerManager *self)
{
    MusicText info = {0};
    int a[30];
    int disc, track, n;
    n = 0;
    for (disc = 1; disc < 6; disc++)
        for (track = 0; track < 6; track++) {
            a[n] = MusicTrackNumber(&info, disc, track + 1);
            n++;
        }
    for (n = 30; n > 0;) {
        int r = SoundRandom() % n;
        n--;
        self->djOrder[n] = a[r];
        a[r] = a[n];
        a[n] = -1;
    }
}

/* @from 0x0990c8
   Returns 0 for a valid disc (1 to 6), else -1. */
int CAvPlayerManager_CheckDisc(CAvPlayerManager *self, int disc)
{
    return (disc >= 1 && disc <= 6) - 1;
}

/* @from 0x0990d8
   Initialises the player: disc 1, no command, shuffle, repeat and DJ list
   off, every counter, order and list entry zero. */
void CAvPlayerManager_Reset(CAvPlayerManager *self)
{
    int i;
    self->curDisc = 1;
    self->command = -1;
    self->shuffle = 0;
    self->repeat = 0;
    self->djDisc = 0;
    self->curTrack = 0;
    self->trackNumber = 0;
    self->startRequested = 0;
    self->commandWait = 0;
    self->playTime = 0;
    self->stateWait = 0;
    self->order = 0;
    for (i = 0; i < 6; i++)
        self->shuffleOrder[i] = 0;
    for (i = 0; i < 30; i++)
        self->djOrder[i] = 0;
    self->state = AV_IDLE;
}

/* @from 0x099148
   Returns the DJ voice's sound bank for the current language (-1 for an
   unknown language). */
int CAvPlayerManager_GetDjBank(CAvPlayerManager *self)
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

