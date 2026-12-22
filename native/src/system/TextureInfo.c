/* TextureInfo.c: the store of loaded textures, found by their numbers.
 *
 * The game keeps pointers to entries (a course's meshes, the effects), some of them longer than the entry
 * lives. So entries never move, their memory is never given back, and one that was dropped waits at the end of
 * a queue before it is used again. The original has a pool of a fixed size and a table of trees for it. */
#include <stdlib.h>
#include "rr/rr_os.h"
#include "system/TextureManager.h"

enum { BUCKETS = 101, CHUNK = 256 };

typedef struct Node {
    CInfo info;                 /* first, so that an entry is its node */
    struct Node *next;          /* in its bucket, or in the queue of free ones */
} Node;

/* A palette of a dropped entry: the lists of the last ticks may still be drawn with it. */
typedef struct OldPalette {
    GfxPalette *pal;
    uint32_t tick;
    struct OldPalette *next;
} OldPalette;

static Node *s_bucket[BUCKETS];
static Node *s_free, **s_freeEnd = &s_free;
static OldPalette *s_old;

static void put_free(Node *n)
{
    n->next = NULL;
    *s_freeEnd = n;
    s_freeEnd = &n->next;
}

static int add_chunk(uint32_t n)
{
    Node *c = calloc(n, sizeof *c);

    if (!c)
        return 0;
    for (uint32_t i = 0; i < n; i++)
        put_free(&c[i]);
    return 1;
}

static void free_old_palettes(void)
{
    OldPalette **p = &s_old, *o;

    while ((o = *p) != NULL) {
        if (os_frame_count() - o->tick > 8) {
            *p = o->next;
            free(o->pal);
            free(o);
        } else {
            p = &o->next;
        }
    }
}

static void drop_node(Node *n)
{
    if (n->info.own) {
        OldPalette *o = malloc(sizeof *o);

        if (o) {
            *o = (OldPalette){ n->info.own, os_frame_count(), s_old };
            s_old = o;
        }
        if (n->info.pal == n->info.own)
            n->info.pal = NULL;
        n->info.own = NULL;
    }
    put_free(n);
}

/* @from 0x023340
   Makes room for n textures; more are added when they are needed. */
int TextureInfoAlloc(uint32_t n)
{
    TextureInfoClear();
    return n == 0 || add_chunk(n);
}

/* @from 0x0233dc */
void TextureInfoFree(void)
{
    TextureInfoClear();
}

/* @from 0x023444 */
void TextureInfoClear(void)
{
    for (int i = 0; i < BUCKETS; i++) {
        while (s_bucket[i]) {
            Node *n = s_bucket[i];

            s_bucket[i] = n->next;
            drop_node(n);
        }
    }
}

/* @from 0x02347c */
CInfo *TextureInfoFind(uint32_t id)
{
    for (Node *n = s_bucket[id % BUCKETS]; n; n = n->next)
        if (n->info.id == id)
            return &n->info;
    return NULL;
}

/* @from 0x0234a4 */
CInfo *TextureInfoAdd(uint32_t id)
{
    Node *n;

    if (TextureInfoFind(id))
        return NULL;
    free_old_palettes();
    if (!s_free && !add_chunk(CHUNK))
        abort();
    n = s_free;
    s_free = n->next;
    if (!s_free)
        s_freeEnd = &s_free;
    n->info = (CInfo){ .id = id };
    n->next = s_bucket[id % BUCKETS];
    s_bucket[id % BUCKETS] = n;
    return &n->info;
}

/* @from 0x023588
   Returns 1 if it was there. */
int TextureInfoRemove(uint32_t id)
{
    for (Node **p = &s_bucket[id % BUCKETS]; *p; p = &(*p)->next) {
        Node *n = *p;

        if (n->info.id == id) {
            *p = n->next;
            drop_node(n);
            return 1;
        }
    }
    return 0;
}

/* @from 0x0235ac */
void TextureInfoBuild(CInfo *info, GfxTexture *t)
{
    info->tex = t;
    info->target = NULL;
    info->w = t->w;
    info->h = t->h;
}

/* @from 0x023988
   Only a palette: selecting the entry changes the colours of the texture selected before it. */
void TextureInfoSetClut(CInfo *info, uint32_t fmt, uint32_t num, GfxPalette *pal)
{
    (void)fmt;
    (void)num;
    info->tex = NULL;
    info->target = NULL;
    info->pal = pal;
}

/* The smallest power of two that is at least n, as texture coordinates count. */
static int pow2(int n)
{
    int k = 1;

    while (k < n)
        k <<= 1;
    return k;
}

/* @from 0x023a20 */
void TextureInfoSetImage(CInfo *info, const GfxTarget *target, int w, int h)
{
    info->tex = NULL;
    info->target = target;
    info->w = (uint16_t)pow2(w);
    info->h = (uint16_t)pow2(h);
}
