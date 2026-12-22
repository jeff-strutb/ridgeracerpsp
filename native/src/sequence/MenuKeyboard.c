/* MenuKeyboard.c: the entry of a player's name, and the choice of the menus' music, which is made in the same
 * step. */
#include <string.h>

#include "MenuInt.h"
#include "rr/rr_os.h"
#include "sequence/MenuMain.h"
#include "sound/MenuBgm.h"
#include "system/Language.h"

enum { NAME_LENGTH = 7 };

static uint16_t s_title[64];
static uint16_t s_initial[NAME_LENGTH + 1];
static uint16_t s_typed[NAME_LENGTH + 1];
static OsTextRequest s_request;

/* @from 0x073840 */
int OpenNameKeyboard(CMainMenu *unused, const uint16_t *title, const char *name)
{
    memset(s_title, 0, sizeof s_title);
    for (int i = 0; i < RR_COUNT(s_title) - 1 && title[i]; i++)
        s_title[i] = title[i];
    memset(s_typed, 0, sizeof s_typed);
    memset(s_initial, 0, sizeof s_initial);
    for (int i = 0; i < NAME_LENGTH; i++)
        s_initial[i] = (uint16_t)(int8_t)name[i];
    int language = GetLanguage();
    if (language != LANG_JAPANESE && language != LANG_FRENCH && language != LANG_SPANISH && language != LANG_GERMAN)
        language = LANG_ENGLISH;
    s_request = (OsTextRequest){ .language = language, .allowed = 13, .title = s_title, .initial = s_initial,
                                 .out = s_typed, .limit = NAME_LENGTH };
    os_text_begin(&s_request);
    return 0;
}

/* What was typed becomes the name; nothing typed leaves the old one. */
static void take_name(CMainMenu *self)
{
    char *name = self->newPlayer == 1 ? self->newOptions.playerName : self->options.playerName;
    int n = 0;
    for (; n < NAME_LENGTH && s_typed[n]; n++)
        name[n] = (char)s_typed[n];
    if (n)
        memset(name + n, 0, (size_t)(NAME_LENGTH + 1 - n));
}

/* @from 0x073c88 */
int MainMenuStepKeyboard(CMainMenu *self)
{
    if (self->keyboardOpen) {
        switch (os_text_status()) {
        case 2:
            os_text_update();
            break;
        case 0:
            self->keyboardOpen = false;
            if (s_request.result == 0 || s_request.result == 1)
                self->keyboardResult = 2;
            else if (s_request.result == 2) {
                self->keyboardResult = 1;
                take_name(self);
            }
            break;
        case 3:
            os_text_shutdown();
            break;
        }
        return 1;
    }
    int tune = self->base.vt->TakeResult(&self->base, MENU_TAKE_GROUP);
    CMenuBgm_StepReserved(&g_menuBgm);
    if (tune == 2)
        self->musicPart = 1;
    if (self->musicMode != tune) {
        if (self->musicMode != -1)
            CMenuBgm_Change(&g_menuBgm, tune, self->musicPart);
        self->musicMode = tune;
        g_wirelessMenuTuneOn = tune == 6;
    }
    if (self->musicPart != self->playingPart) {
        CMenuBgm_Change(&g_menuBgm, self->musicMode, self->musicPart);
        self->playingPart = self->musicPart;
    }
    return 0;
}
