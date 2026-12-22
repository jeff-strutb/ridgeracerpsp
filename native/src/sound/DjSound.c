/* The title and speech banks of the menus: their samples come from a package of the player's
   language, which is asked for by the name of its "free" scene. */
#include <stdio.h>

#include "sequence/SequenceManager.h"
#include "sound/DjDetect.h"
#include "sound/DjSound.h"
#include "sound/Sound.h"
#include "system/Language.h"

CDjSound g_menuDj;

/* The language as the packages' names have it. */
static const char *Suffix(void)
{
    switch (GetLanguage()) {
    case 2: return "Fr";
    case 3: return "Sp";
    case 4: return "Ge";
    case 5: return "It";
    default: return "En";
    }
}

/* @from 0x09232c
   Raises the event of the wrong way. */
void CDjDetect_RequestEvent78(CDjDetect *self)
{
    CDjDetect_RaiseEvent(self, 78);
}

/* @from 0x092348 0x092368
   Makes the object with no banks open. */
void CDjSound_Init(CDjSound *self)
{
    int i;

    for (i = 0; i < 3; i++)
        self->slot[i] = -1;
}

/* @from 0x092398
   Asks for the package with the banks' samples in the player's language. */
void CDjSound_ReleaseLanguageData(CDjSound *self)
{
    char name[32];

    snprintf(name, sizeof name, "MenuDj_%s_Free", Suffix());
    CSequence_RequestScene(&g_sequence, name);
}

/* @from 0x092488
   Loads the three banks. */
void CDjSound_Load(CDjSound *self)
{
    CDjSound_OpenBanks(self);
}

/* @from 0x0924a4
   Frees them. */
void CDjSound_Free(CDjSound *self)
{
    CDjSound_CloseBanks(self);
}

/* @from 0x0924c0
   Opens the title's, the voice's and the music's bank: their headers from the common package, their
   samples from the language's. */
void CDjSound_OpenBanks(CDjSound *self)
{
    static const char *const bank[3] = {"TITLE", "S_VOICE", "S_BGM"};
    char hd[32], bd[32];
    int i;

    snprintf(hd, sizeof hd, "SoundCommonHD_%s", Suffix());
    snprintf(bd, sizeof bd, "MenuDj_%s_Free", Suffix());
    for (i = 0; i < 3; i++) {
        BankHeader *h = CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, hd), bank[i]);
        const BankData *d = CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, bd), bank[i]);
        uint16_t slot = (uint16_t)self->slot[i];

        CSound_PushBank(&g_sound, h, d, 0, &slot);
        self->slot[i] = (int16_t)slot;
    }
}

/* @from 0x0927f0
   Closes the three banks. */
void CDjSound_CloseBanks(CDjSound *self)
{
    int i;

    for (i = 0; i < 3; i++) {
        CSound_PopBank(&g_sound);
        self->slot[i] = -1;
    }
}
