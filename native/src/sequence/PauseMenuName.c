/* PauseMenuName.c: the pause menu's movie in the console's language. */
#include "sequence/InfoBase.h"
#include "sequence/PauseMenuName.h"
#include "system/Language.h"

/* @from 0x093680
   A wireless race (kind 3) has a pause menu of its own. */
const char *GetPauseMenuName(void)
{
    bool wireless = g_raceInfo->sequenceNumber == 3;

    switch (GetLanguage()) {
    case LANG_FRENCH:
        return wireless ? "WirelessPauseMenuFR" : "PauseMenuFR";
    case LANG_SPANISH:
        return wireless ? "WirelessPauseMenuSP" : "PauseMenuSP";
    case LANG_GERMAN:
        return wireless ? "WirelessPauseMenuGE" : "PauseMenuGE";
    case LANG_ITALIAN:
        return wireless ? "WirelessPauseMenuIT" : "PauseMenuIT";
    case LANG_AMERICAN:
        return wireless ? "WirelessPauseMenuAM" : "PauseMenuAM";
    case LANG_ENGLISH:
    default:
        return wireless ? "WirelessPauseMenuEN" : "PauseMenuEN";
    }
}

/* @from 0x0937f0 */
int IsAmericanEnglish(void)
{
    return GetLanguage() == LANG_AMERICAN;
}
