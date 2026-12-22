/* TextureUpload.c: selecting a texture in the frame's list. (There is no video memory to copy it to.) */
#include "system/TextureManager.h"

/* @from 0x024aec */
void CallTextureLists(const CInfo *info)
{
    WriteTextureSelect(info, gfx_frame());
}

/* @from 0x024b34
   Straight from a texture file, loaded or not. */
void SendFileTexture(GfxTexture *t)
{
    CInfo info = { .id = t->id, .tex = t, .w = t->w, .h = t->h };

    WriteTextureSelect(&info, gfx_frame());
}
