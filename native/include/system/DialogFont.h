/* DialogFont.h: the menu font for the system's dialogs (save, load, names), which on the PSP had the console's. */
#ifndef SYSTEM_DIALOGFONT_H
#define SYSTEM_DIALOGFONT_H

#include "system/DiscFiles.h"
#include "system/TextureManager.h"

/* The dialogs use font 0 of a language's messages from now on; text NULL: the built-in one again. */
void SetDialogFont(const DiscMessageFile *text, const TexPack *textures);

/* The title's PRESS START BUTTON is a picture. With fingers on the screen the words for them stand in its place. */
void SetStartPicture(const TexFile *picture);           /* NULL: there is none */
/* The picture's corner is at x0, y0 and its pixels are kx by ky. 0: another picture, or no fingers; nothing is drawn. */
int  DrawStartWords(GfxList *l, const void *picture, float x0, float y0, float kx, float ky, GfxColor color);

/* The mode for several players is the network battle now, and the disc has its old name, WIRELESS BATTLE, as pictures:
   an entry of the main menu, and a page's title. The new name is written in their place. */
const char *NetworkBattleName(void);                    /* in the player's language, UTF-8 */
void SetNetworkPictures(const TexFile *entry, const TexFile *title);    /* NULL: there is none */
int  DrawNetworkWords(GfxList *l, const void *picture, float x0, float y0, float kx, float ky, GfxColor color);

#endif
