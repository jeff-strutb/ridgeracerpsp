/* The voice of the menus: one line for each thing that may happen there, in the player's language. */
#include "sound/MenuVoice.h"
#include "system/Language.h"

CMenuVoice g_menuVoice;
CSePlayer *g_menuVoiceSePlayer;

/* @from 0x092970
   Takes the effect player and returns the voice player. */
CMenuVoice *CMenuVoice_Get(void)
{
    g_menuVoiceSePlayer = GetSePlayer();
    return &g_menuVoice;
}

/* @from 0x0929b4
   Plays the voice for a menu event at full volume from voice set 632 (the
   language announcement picks its own set); returns the voice handle, or -1 when the event
   has no voice (18). */
int CMenuVoice_PlayEvent(CMenuVoice *self, int ev)
{
    self->set = 632;
    self->clearedOnPlay = 0;
    int r = -1;
    if (CMenuVoice_PickSound(self, ev) != 18) {
        int v = CMenuVoice_PickSound(self, ev);
        r = CSePlayer_PlayByName(g_menuVoiceSePlayer, self->set, v, 1.0f);
    }
    return r;
}

/* @from 0x092a38
   Meant to stop the voice, whose channel nobody keeps: the original stops whichever number
   its caller left behind, and has no caller. Here it stops the channel used last. */
void CMenuVoice_StopVoices(CMenuVoice *self)
{
    CSePlayer_StopChannel(g_menuVoiceSePlayer, g_menuVoiceSePlayer->last);
}

/* @from 0x092a58
   Maps a menu event (0 to 34) to its voice; 8 by default. Event 34, the
   language announcement, also selects the voice set of the console language. */
int CMenuVoice_PickSound(CMenuVoice *self, int ev)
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
        self->set = 634;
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
        v = 2;
        break;
    }
    return v;
}
