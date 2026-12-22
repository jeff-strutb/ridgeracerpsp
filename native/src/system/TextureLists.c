/* TextureLists.c: which textures are loaded in each of the three areas, a texture file's textures, and
 * selecting a texture. */
#include <stdlib.h>
#include "system/TextureManager.h"

typedef struct Slot {
    uint32_t area;
    int32_t id;
} Slot;
/* An area's part of the slots, which are kept in the order of the areas. */
typedef struct Area {
    uint32_t start, num;
} Area;

static Slot *g_areaTextures;
static uint32_t g_areaTextureCount, g_areaTextureMax;
static Area g_textureAreas[TEX_AREAS];

/* @from 0x024474 */
int AllocTextureIds(int n)
{
    free(g_areaTextures);
    g_areaTextures = calloc(n > 0 ? (size_t)n : 1, sizeof *g_areaTextures);
    if (!g_areaTextures)
        return 0;
    g_areaTextureMax = (uint32_t)n;
    ClearAllAreas();
    return 1;
}

/* @from 0x0244e4 */
void FreeTextureIds(void)
{
    free(g_areaTextures);
    g_areaTextures = NULL;
    g_areaTextureCount = 0;
}

/* @from 0x02452c
   0: there is no such area, or no room. */
int AddAreaTexture(uint32_t area, int id)
{
    Area *g;
    uint32_t pos;

    if (!g_areaTextures || area >= TEX_AREAS || g_areaTextureCount == g_areaTextureMax)
        return 0;
    g = &g_textureAreas[area];
    pos = g->start + g->num;
    memmove(&g_areaTextures[pos + 1], &g_areaTextures[pos], (g_areaTextureCount - pos) * sizeof(Slot));
    g_areaTextures[pos] = (Slot){ area, id };
    g_areaTextureCount++;
    g->num++;
    while (++area < TEX_AREAS)
        g_textureAreas[area].start++;
    return 1;
}

/* @from 0x02463c */
void RemoveAreaTexture(uint32_t area, int id)
{
    Area *g;
    uint32_t i, end;

    if (!g_areaTextures || area >= TEX_AREAS)
        return;
    g = &g_textureAreas[area];
    end = g->start + g->num;
    for (i = g->start; i < end && g_areaTextures[i].id != id; i++)
        ;
    if (i == end)
        return;
    memmove(&g_areaTextures[i], &g_areaTextures[i + 1], (g_areaTextureCount - (i + 1)) * sizeof(Slot));
    g->num--;
    g_areaTextureCount--;
    while (++area < TEX_AREAS)
        g_textureAreas[area].start--;
}

/* @from 0x024754 */
void ClearAreaTextures(uint32_t area)
{
    Area *g;
    uint32_t end, n;

    if (!g_areaTextures || area >= TEX_AREAS)
        return;
    g = &g_textureAreas[area];
    n = g->num;
    end = g->start + n;
    memmove(&g_areaTextures[g->start], &g_areaTextures[end], (g_areaTextureCount - end) * sizeof(Slot));
    g_areaTextureCount -= n;
    g->num = 0;
    while (++area < TEX_AREAS)
        g_textureAreas[area].start -= n;
}

/* @from 0x02482c */
void ClearAllAreas(void)
{
    if (!g_areaTextures)
        return;
    g_areaTextureCount = 0;
    memset(g_textureAreas, 0, sizeof g_textureAreas);
}

/* @from 0x02486c
   The number of an area's texture i; -1: there is none. */
int GetAreaTexture(uint32_t area, uint32_t i)
{
    if (!g_areaTextures || area >= TEX_AREAS || i >= g_textureAreas[area].num)
        return -1;
    return g_areaTextures[g_textureAreas[area].start + i].id;
}

/* @from 0x0248d0 */
int AreaTextureCount(uint32_t area)
{
    if (!g_areaTextures || area >= TEX_AREAS)
        return 0;
    return (int)g_textureAreas[area].num;
}

/* @from 0x024918 */
TexFile *TextureFileHeader(TexFile *file)
{
    return file;
}

/* @from 0x024920 */
GfxTexture *TextureFileEntry(TexFile *file, int i)
{
    return &file->tex[i];
}

/* What was selected through these functions last. A palette is looked up when the texture is selected, not when it
   is drawn: the cars share their body's textures, and each points them at its own paint before it is
   drawn. */
typedef struct Selected {
    const GfxTexture *tex;
    const GfxTarget *target;
    const GfxPalette *pal;
} Selected;
static Selected s_selected;     /* what is drawn with */
static Selected s_cached;       /* what WriteTextureSelectCached selected last */

static Selected resolve(const CInfo *info)
{
    if (info->target)
        return (Selected){ .target = info->target };
    if (info->tex)
        return (Selected){ .tex = info->tex, .pal = info->pal ? info->pal : info->tex->pal };
    return (Selected){ .tex = s_selected.tex, .target = s_selected.target,
                       .pal = info->pal ? info->pal : s_selected.pal };
}

static void select_texture(Selected s, GfxList *l)
{
    if (s.target)
        gfx_texture_target(l, s.target);
    else if (s.tex && s.pal)
        gfx_texture_pal(l, s.tex, s.pal);
    else if (s.tex)
        gfx_texture(l, s.tex);
    s_selected = s;
}

/* @from 0x0249a0 */
void WriteTextureSelect(const CInfo *info, GfxList *l)
{
    select_texture(resolve(info), l);
}

/* @from 0x024a28 */
void ForgetLastTexture(void)
{
    s_cached = (Selected){ 0 };
}

/* @from 0x024a3c */
void WriteTextureSelectCached(const CInfo *info, GfxList *l)
{
    Selected s = resolve(info);

    if (s.tex == s_cached.tex && s.target == s_cached.target && s.pal == s_cached.pal)
        return;
    select_texture(s, l);
    s_cached = s;
}
