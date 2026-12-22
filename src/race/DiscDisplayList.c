/* The disc display list commands (retail 0x0e7114 to 0x0e71f0): the scale word g_discScale that
   sizes the disc, the six-word block that sets the disc's viewport scale and its texture and
   vertex base commands, and the one-word command that follows it. The vertex table and the
   command buffer they point at are built by the next object file (DiscVertexTable.cpp). */

extern float g_discScale;          /* the disc scale, set by SetDiscScale */
extern char g_discCommands[];         /* the 72-word command buffer the disc is drawn from */

/* The bits of a float. */
static inline unsigned int FloatBits(float f)
{
    return *(unsigned int *)&f;
}

/* The base command (0x10) for the high address bits of a pointer, and the call command (0x0a)
   for the low ones. */
static inline unsigned int BaseCommand(const void *p)
{
    return 0x10000000 | (((int)p >> 24) & 0xf) << 16;
}

static inline unsigned int CallCommand(const void *p)
{
    return ((unsigned int)p & 0x00ffffff) | 0x0a000000;
}

/* @draft 0x0e7114 us WriteDiscMask
   WHAT IT DOES: Writes a six-word block for the disc when the scale is above 0.01: the
   viewport commands 0x3a000000 and 0x3a000004 with two 0x3b float commands (the scale times
   37 over 100, doubled, and that times 0.5667), then the base and texture address commands of
   the command buffer. Returns the next command slot, or the same slot when the disc is too
   small to draw.
   Open (15 of 48 words): the order of the entry block. The scale's compare has priority 8 in sched1
   against 7 for the shift of the address, so it issues first; retail's order needs 9 there. In retail
   the whole base command is made before the address of 0.01 is, both in v0, while the call command
   comes after. Both commands made ahead of the test are further off (18 words).
   Stepping p at each store (*p++) is further off: the steps stay in the code. */
unsigned int *WriteDiscMask(unsigned int *p)
{
    float w, h;

    if (g_discScale <= 0.01f)
        return p;
    w = g_discScale * 37.0f / 100.0f * 2.0f;
    h = w * 0.56666666f;
    p[0] = 0x3a000000;
    p[1] = 0x3b000000 | (FloatBits(h) >> 8);
    p[2] = 0x3a000004;
    p[3] = 0x3b000000 | (FloatBits(w) >> 8);
    p[4] = BaseCommand(g_discCommands);
    p[5] = CallCommand(g_discCommands);
    return p + 6;
}

/* @implements 0x0e71d4 us EndDiscMask
   WHAT IT DOES: Writes the command 0x24000000 at the slot and returns the slot after it. */
unsigned int *EndDiscMask(unsigned int *p)
{
    *p = 0x24000000;
    return p + 1;
}

/* @implements 0x0e71e4 us SetDiscScale
   WHAT IT DOES: Sets the disc scale g_discScale to the float argument. */
void SetDiscScale(float s)
{
    g_discScale = s;
}
