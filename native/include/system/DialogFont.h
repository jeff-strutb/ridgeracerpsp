/* DialogFont.h: the menu font for the system's dialogs (save, load, names), which on the PSP had the console's. */
#ifndef SYSTEM_DIALOGFONT_H
#define SYSTEM_DIALOGFONT_H

#include "system/DiscFiles.h"
#include "system/TextureManager.h"

/* The dialogs use font 0 of a language's messages from now on; text NULL: the built-in one again. */
void SetDialogFont(const DiscMessageFile *text, const TexPack *textures);

#endif
