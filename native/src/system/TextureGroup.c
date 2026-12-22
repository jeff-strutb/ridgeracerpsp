/* TextureGroup.c: the frame's draws sorted by texture. A table holds one group per texture group of a model, a
 * group a bucket per texture, and a bucket the draws queued for its texture this frame, in order. Also the
 * setting up of a loaded model. */
#include <stdio.h>
#include <stdlib.h>
#include "system/TextureGroup.h"
#include "system/TextureManager.h"

/* The pool of draw records: blocks that never move, filled one after the other. */
enum { BLOCK_RECORDS = 1024 };
typedef struct RecordBlock {
    struct RecordBlock *next;
    DrawRec rec[BLOCK_RECORDS];
} RecordBlock;

static RecordBlock *s_firstBlock, *s_block;     /* the first one, and the one being filled */
static int s_used;                              /* records taken from it */

static DrawRec *take_record(void)
{
    if (!s_block || s_used == BLOCK_RECORDS) {
        RecordBlock **next = s_block ? &s_block->next : &s_firstBlock;

        if (!*next) {
            *next = calloc(1, sizeof **next);
            if (!*next)
                abort();
        }
        s_block = *next;
        s_used = 0;
    }
    return &s_block->rec[s_used++];
}

static void *alloc_items(size_t n, size_t size)
{
    void *p = calloc(n ? n : 1, size);

    if (!p)
        abort();
    return p;
}

/* @from 0x0cb694 0x0cb6dc */
void CTexGroupTable_Init(CTexGroupTable *self, int n)
{
    self->cap = n;
    self->groups = alloc_items((size_t)n, sizeof *self->groups);
    self->n = n;
}

/* @from 0x0cb724 0x0cb7c0 */
void CTexGroupTable_Fini(CTexGroupTable *self)
{
    for (int i = 0; i < self->n; i++)
        free(self->groups[i].b);
    free(self->groups);
    self->groups = NULL;
    self->n = 0;
}

/* @from 0x0cb85c
   Counts a use of the group and returns its bucket for the texture, a new one when it has none yet. */
TexBucket *CTexGroupTable_Get(CTexGroupTable *self, TexGroup *g, CInfo *key)
{
    (void)self;
    g->uses++;
    for (int i = 0; i < g->n; i++)
        if (g->b[i].key == key)
            return &g->b[i];
    g->b[g->n].key = key;
    return &g->b[g->n++];
}

/* @from 0x0cb8e8
   Empties every bucket and takes all draw records back. */
void CTexGroupTable_Reset(CTexGroupTable *self)
{
    for (int i = 0; i < self->n; i++) {
        TexGroup *g = &self->groups[i];

        for (int j = 0; j < g->n; j++)
            g->b[j].head = g->b[j].tail = NULL;
    }
    s_block = s_firstBlock;
    s_used = 0;
}

/* @from 0x0cb940 */
void CTexGroupTable_Add(CTexGroupTable *self, CourseMesh *d, int mode, int reflect)
{
    TexBucket *b = d->bucket;
    DrawRec *r = take_record();

    (void)self;
    r->obj = d;
    r->mode = (int8_t)mode;
    r->reflect = (int8_t)reflect;
    r->next = NULL;
    if (!b->tail)
        b->head = r;
    else
        b->tail->next = r;
    b->tail = r;
}

/* @from 0x0cb990 */
void CTexGroupTable_Dump(CTexGroupTable *self)
{
    printf("TextureGroup : %d\n", self->n);
    for (int i = 0; i < self->n; i++)
        printf("\tTexture : %d / %d  Pri:%d\n", self->groups[i].n, self->groups[i].uses, self->groups[i].pri);
}

/* @from 0x0cba20
   Sets group idx up with room for count textures. */
TexGroup *CTexGroupTable_Open(CTexGroupTable *self, CourseMeshGroup *owner, int idx, int count)
{
    TexGroup *g = &self->groups[idx];

    g->owner = owner;
    g->b = alloc_items((size_t)count, sizeof *g->b);
    g->cap = count;
    g->n = 0;
    g->uses = 0;
    return g;
}

/* The next mesh group of a model that belongs to a texture group, NULL after the last one. */
typedef struct GroupWalk {
    CourseModel *model;
    uint32_t piece, group;
} GroupWalk;

static CourseMeshGroup *next_group(GroupWalk *w, int number)
{
    for (; w->piece < w->model->npieces; w->piece++, w->group = 0) {
        CoursePiece *p = w->model->piece[w->piece];

        while (w->group < p->ngroups) {
            CourseMeshGroup *g = p->group[w->group++];

            if (g->group == number)
                return g;
        }
    }
    return NULL;
}

/* @from 0x0cbaa0
   One texture group per number the mesh groups use. The original counts a group's different textures first, at
   most 256 of them; here a group gets room for as many as it has meshes, which is never too little. */
void BuildTexGroups(CourseModel *m)
{
    CourseMeshGroup *p;
    int max = 0;

    FreeTexGroups(m);
    for (uint32_t i = 0; i < m->npieces; i++)
        for (uint32_t j = 0; j < m->piece[i]->ngroups; j++)
            if (max < m->piece[i]->group[j]->group)
                max = m->piece[i]->group[j]->group;
    m->table = alloc_items(1, sizeof *m->table);
    CTexGroupTable_Init(m->table, max + 1);
    for (int k = 0; k <= max; k++) {
        TexGroup *g = NULL;
        uint32_t meshes = 0;

        for (GroupWalk w = { m, 0, 0 }; (p = next_group(&w, k)) != NULL;)
            meshes += p->nmeshes;
        for (GroupWalk w = { m, 0, 0 }; (p = next_group(&w, k)) != NULL;) {
            if (!g)
                g = CTexGroupTable_Open(m->table, p, k, (int)meshes);
            for (uint32_t d = 0; d < p->nmeshes; d++)
                p->mesh[d]->bucket = CTexGroupTable_Get(m->table, g, p->mesh[d]->texture);
        }
    }
}

/* @from 0x0cbd88 */
void FreeTexGroups(CourseModel *m)
{
    if (!m->table)
        return;
    CTexGroupTable_Fini(m->table);
    free(m->table);
    m->table = NULL;
}

/* @from 0x0cbdc0 */
void *TexFileData(void *p)
{
    return p;
}

/* @from 0x0cbdc8 */
void RelocTexFile(CoursePiece *f)
{
    for (uint32_t i = 0; i < f->ngroups; i++)
        RelocTexEntry(f->group[i]);
}

/* @from 0x0cbe30 */
void RelocTexEntry(CourseMeshGroup *e)
{
    if (e->anim)
        ScaleTexAnim(e->anim);
    for (uint32_t i = 0; i < e->nmeshes; i++)
        RelocTexRecord(e->mesh[i]);
}

/* @from 0x0cbec0
   The scroll speeds are per frame already. */
void ScaleTexAnim(CourseTexAnim *a)
{
    (void)a;
}

/* @from 0x0cbef8
   A mesh whose texture is not loaded is drawn without one. */
void RelocTexRecord(CourseMesh *r)
{
    r->texture = r->textureId ? FindTextureInfo(r->textureId) : NULL;
}

/* @from 0x0cbfb0 */
void TexInit0(void)
{
}

/* @from 0x0cbfb8 */
void TexInit1(void)
{
}

/* @from 0x0cbfc0 */
void TexInit2(void)
{
}

/* @from 0x0cbfc8 */
void TexSetup(void)
{
    gfx_enable(gfx_frame(), GFX_CLIP_PLANES);
}
