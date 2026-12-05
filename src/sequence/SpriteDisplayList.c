/* The 2D sprite display list writers (retail 0x0e79b0 to 0x0e7a54). The list cursor is the
   global g_spriteListCursor: a pointer to the next free display list word. The writers append a
   colour command (with the colour kept in g_spriteColour), a texture-enable command and the sprite
   sizes (kept in g_spriteWidth and g_spriteHeight) that the sprite emitters of 0x0e7a54 and 0x0e7bc8 use.
   Used by the Rally-X mini game's score, lives and fuel drawing. */

extern unsigned int *g_spriteListCursor;  /* the display list cursor */
extern unsigned int g_spriteColour;   /* the last colour written */
extern int g_spriteWidth;            /* sprite width */
extern int g_spriteHeight;            /* sprite height */

/* @implements 0x0e79b0 us SetSpriteListCursor
   WHAT IT DOES: Sets the display list cursor to the given list position. */
void SetSpriteListCursor(unsigned int *list)
{
    g_spriteListCursor = list;
}

/* @implements 0x0e79bc us GetSpriteListCursor
   WHAT IT DOES: Returns the display list cursor. */
unsigned int *GetSpriteListCursor(void)
{
    return g_spriteListCursor;
}

/* @implements 0x0e79c8 us AppendSpriteColour
   WHAT IT DOES: Appends the colour command for an RGBA colour: its low 24 bits with the
   colour command tag, then the alpha byte with the following command tag. The colour is
   kept in g_spriteColour and the cursor advances by two words. */
void AppendSpriteColour(unsigned int color)
{
    unsigned int *q = g_spriteListCursor;

    g_spriteColour = color;
    q[0] = (color & 0xffffff) | 0x55000000;
    q++;
    g_spriteListCursor = q + 1;
    *q = (color >> 24) | 0x58000000;
}

/* @implements 0x0e7a10 us AppendTextureEnable
   WHAT IT DOES: Appends one word of the texture-enable command: the flag (1 when on, 0
   when off) is or-ed into the command tag 0x1e000000. The cursor advances by one word.
   Each arm stores through and advances the global itself (block-local pseudos), which puts
   the cursor in v0 and the tag in v1 as in retail; a shared cursor local allocated them
   the other way round. */
void AppendTextureEnable(int on)
{
    if (on) {
        *g_spriteListCursor++ = 0x1e000001;
    } else {
        *g_spriteListCursor++ = 0x1e000000;
    }
}

/* @implements 0x0e7a40 us SetSpriteSize
   WHAT IT DOES: Stores the sprite width and height that the sprite emitters use. */
void SetSpriteSize(int w, int h)
{
    g_spriteWidth = w;
    g_spriteHeight = h;
}
