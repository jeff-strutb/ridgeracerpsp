/* The game's language setting (retail 0x01c1e4 to 0x01c2cc): which of the seven text languages
   is in use, chosen from the console's system language at start up, and the file names that
   carry the matching language suffix. */

#include <stdio.h>

extern "C" int GetRegion(void);

/* The current text language. */
int g_language = 1;
extern char g_languageNameBuffer[];

/* @implements 0x01c1e4 us _Z14SelectLanguagei
   WHAT IT DOES: Picks the game's text language from the console's language setting. French,
   Spanish, German, Italian and Dutch (system languages 2 to 6) map straight across; Japanese,
   English and anything unknown use English, or language 6 when the region query says so. */
void SelectLanguage(int language)
{
    int l;

    switch (language) {
    default:
        l = 1;
        if (GetRegion() == 1)
            l = 6;
        break;
    case 6:
        l = 6;
        break;
    case 2:
        l = 2;
        break;
    case 3:
        l = 3;
        break;
    case 4:
        l = 4;
        break;
    case 5:
        l = 5;
        break;
    }
    g_language = l;
}

/* @implements 0x01c260 us _Z11GetLanguagev
   WHAT IT DOES: Returns the game's current text language. */
int GetLanguage(void)
{
    return g_language;
}

/* @implements 0x01c26c us _Z17AddLanguageSuffixPKc
   WHAT IT DOES: Builds the name of a language specific file: the given name followed by the
   current language's suffix, in a shared buffer it returns. */
char *AddLanguageSuffix(const char *name)
{
    /* Each language's file name suffix (6 is American English). */
    static const char *suffix[] = { "JP", "EN", "FR", "SP", "GE", "IT", "AM" };
    char *buf = g_languageNameBuffer;
    sprintf(buf, "%s%s", name, suffix[GetLanguage()]);
    return buf;
}
