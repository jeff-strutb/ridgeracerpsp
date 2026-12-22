/* The voice of the race events and the result screens, in the player's language. Each line plays on two
   channels at once, which makes it louder. */
#include "sound/RaceVoice.h"
#include "system/Language.h"
#include "system/MainLoopJob.h"

CRaceVoice g_raceVoice;
CSePlayer *g_raceVoiceSePlayer;

/* @from 0x092c74 0x092c90
   Makes the voice with nothing playing. */
void CRaceVoice_Init(CRaceVoice *self)
{
    CRaceVoice_Reset(self);
}

/* @from 0x092ce4
   Takes the effect player and returns the voice player. */
CRaceVoice *CRaceVoice_Get(void)
{
    g_raceVoiceSePlayer = GetSePlayer();
    return &g_raceVoice;
}

/* @from 0x092d18
   Clears the state: no last event (81), no voices, no frame. */
void CRaceVoice_Reset(CRaceVoice *self)
{
    self->last = 81;
    self->voice[1] = self->voice[0] = -1;
    self->frame = -1000;
}

/* @from 0x092d40
   Plays the voice for a race event, unless the same event was already played
   this frame: stops what is playing, picks the voice and starts it on both voices. */
void CRaceVoice_PlayEvent(CRaceVoice *self, int ev)
{
    if (self->last == ev && self->frame == g_mainLoopJob->frame)
        return;
    CRaceVoice_StopVoices(self);
    float vol = 1.0f;
    int v = CRaceVoice_PickSound(self, ev);
    self->voice[0] = CSePlayer_PlayByName(g_raceVoiceSePlayer, self->set, v, vol);
    self->voice[1] = CSePlayer_PlayByName(g_raceVoiceSePlayer, self->set, v, vol);
    self->last = ev;
    self->frame = g_mainLoopJob->frame;
}

/* @from 0x092e18
   Stops both voices where they are still playing, and forgets the last event. */
void CRaceVoice_StopVoices(CRaceVoice *self)
{
    for (int i = 0; i < 2; i++)
        if (!CSePlayer_IsChannelFree(g_raceVoiceSePlayer, self->voice[i]))
            CSePlayer_StopChannel(g_raceVoiceSePlayer, self->voice[i]);
    self->last = 81;
}

/* @from 0x092e94
   Stops every sound of the effect player. */
void CRaceVoice_StopAllSounds(CRaceVoice *self)
{
    CSePlayer_StopAll(g_raceVoiceSePlayer);
}

/* @from 0x092eb4
   Forgets the last event. */
void CRaceVoice_ForgetLastEvent(CRaceVoice *self)
{
    self->last = 81;
}

/* @from 0x092ec0
   Picks the voice for a race event. Sets the voice set from the console
   language (633 English, 557 French, 630 Spanish, 583 German, 605 Italian; English for
   American English and anything else) and returns the event's voice number. Events 0 and 1
   choose at random from the frame count: event 0 one of voices 0 to 3, event 1 voice 0 or
   1 from the second voice set (634, 558, 631, 584, 606). Unlisted events give voice 4. */
int CRaceVoice_PickSound(CRaceVoice *self, int ev)
{
    int r = 0;
    int rnd = (int)((uint32_t)g_mainLoopJob->frame * 0x19660d + 0x3c6ef35f);

    self->set = 633;
    if (rnd < 0)
        rnd = (int)(0u - (uint32_t)rnd);
    if (GetLanguage() == 1)
        self->set = 633;
    else if (GetLanguage() == 2)
        self->set = 557;
    else if (GetLanguage() == 3)
        self->set = 630;
    else if (GetLanguage() == 4)
        self->set = 583;
    else if (GetLanguage() == 5)
        self->set = 605;
    else if (GetLanguage() == 6)
        self->set = 633;
    else
        self->set = 633;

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
            self->set = 634;
        else if (GetLanguage() == 2)
            self->set = 558;
        else if (GetLanguage() == 3)
            self->set = 631;
        else if (GetLanguage() == 4)
            self->set = 584;
        else if (GetLanguage() == 5)
            self->set = 606;
        else if (GetLanguage() == 6)
            self->set = 634;
        else
            self->set = 634;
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
