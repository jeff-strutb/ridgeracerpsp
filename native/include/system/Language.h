/* Language.h: the language of the game's texts. */
#ifndef SYSTEM_LANGUAGE_H
#define SYSTEM_LANGUAGE_H

#include "rr/rr_types.h"

enum { LANG_JAPANESE = 0, LANG_ENGLISH = 1, LANG_FRENCH = 2, LANG_SPANISH = 3, LANG_GERMAN = 4,
       LANG_ITALIAN = 5, LANG_AMERICAN = 6 };

extern int32_t g_language;              /* 1 at first */
extern char g_languageNameBuffer[256];

void SelectLanguage(int language);      /* from the system's language number */
int  GetLanguage(void);
char *AddLanguageSuffix(const char *name);      /* in a shared buffer */

#endif
