/* The game's language: which of the seven text languages is in use, chosen from the system's
   language at start up, and the file names that carry the matching language suffix. */
#include <stdio.h>
#include "sound/NuSound.h"
#include "system/Language.h"

int32_t g_language = LANG_ENGLISH;
char g_languageNameBuffer[256];

/* @from 0x01c1e4
   Picks the text language from the system's language number. French, Spanish, German, Italian and
   Dutch (2 to 6) map straight across; Japanese, English and anything unknown use English, or
   American English when the disc is the American one. */
void SelectLanguage(int language)
{
    int l;

    switch (language) {
    default:
        l = LANG_ENGLISH;
        if (GetRegion() == 1)
            l = LANG_AMERICAN;
        break;
    case 6: l = LANG_AMERICAN; break;
    case 2: l = LANG_FRENCH; break;
    case 3: l = LANG_SPANISH; break;
    case 4: l = LANG_GERMAN; break;
    case 5: l = LANG_ITALIAN; break;
    }
    g_language = l;
}

/* @from 0x01c260
   The current text language. */
int GetLanguage(void)
{
    return g_language;
}

/* @from 0x01c26c
   The name of a file that exists once per language: the name and the language's suffix, in a
   shared buffer. */
char *AddLanguageSuffix(const char *name)
{
    static const char *const suffix[7] = { "JP", "EN", "FR", "SP", "GE", "IT", "AM" };

    snprintf(g_languageNameBuffer, sizeof g_languageNameBuffer, "%s%s", name, suffix[GetLanguage()]);
    return g_languageNameBuffer;
}
