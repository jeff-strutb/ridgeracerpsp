/* The pause menu name object file (retail 0x093680 to 0x093814): picks the pause menu's
   resource name for the current language, using the wireless battle variant when the game
   runs in wireless mode (mode 3). */

int GetLanguage();


struct CGameMode {
    int m0;
    int m4;
    int m8;
    int m12;
    int mode;
};

extern CGameMode *g_raceInfo;

/* @implements 0x093680 us _Z16GetPauseMenuNamev
   WHAT IT DOES: Returns the pause menu resource name for the current language (1 English,
   2 French, 3 Spanish, 4 German, 5 Italian, 6 American English; English otherwise), the
   wireless variant in wireless mode. */
const char *GetPauseMenuName(void)
{
    const char *name;
    if (GetLanguage() == 1)
        name = g_raceInfo->mode == 3 ? "WirelessPauseMenuEN" : "PauseMenuEN";
    else if (GetLanguage() == 2)
        name = g_raceInfo->mode == 3 ? "WirelessPauseMenuFR" : "PauseMenuFR";
    else if (GetLanguage() == 3)
        name = g_raceInfo->mode == 3 ? "WirelessPauseMenuSP" : "PauseMenuSP";
    else if (GetLanguage() == 4)
        name = g_raceInfo->mode == 3 ? "WirelessPauseMenuGE" : "PauseMenuGE";
    else if (GetLanguage() == 5)
        name = g_raceInfo->mode == 3 ? "WirelessPauseMenuIT" : "PauseMenuIT";
    else if (GetLanguage() == 6)
        name = g_raceInfo->mode == 3 ? "WirelessPauseMenuAM" : "PauseMenuAM";
    else
        name = g_raceInfo->mode == 3 ? "WirelessPauseMenuEN" : "PauseMenuEN";
    return name;
}

/* @implements 0x0937f0 us _Z17IsAmericanEnglishv
   WHAT IT DOES: Tells whether the language is American English (6). */
int IsAmericanEnglish(void)
{
    return GetLanguage() == 6;
}
