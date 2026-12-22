/* The render setup object file (retail 0x0d6280 to 0x0d7ee4): the course draw. It walks the
   map clipper's command list (the draw groups of a course part), writes the GE commands for
   them into a display list, hands the queued per texture draws on to the writer, which tests
   each against the view and writes (and where needed clips) its display list, and keeps the
   two scratch buffers it needs (the cylinder map display lists and the scissor vertices) in
   the clipper. The model and texture initialisers and the thin wrappers sit between. */

void PushTransform();
void PopTransform();

typedef unsigned int u32;

struct V4 {
    float x, y, z, w;
};

/* The camera as the course draw reads it (src/system/CameraView.cpp): position at 0, the second
   plane set at 208, the view matrix words at 288, a turn angle at 480, near and far at 488 and
   492. */
struct DView {
    V4 pos;
    char p16[192];
    V4 planeB[4];
    char p272[16];
    u32 vm[16];
    char p352[128];
    float f480;
    char p484[4];
    float zNear;
    float zFar;
};

/* One command of the shading setup's band table: a draw object and a distance. */
struct DrawKind {
    short kind;
};
struct DrawObj {
    int unread0;
    DrawKind *info;
};
struct Band {
    DrawObj *tag;
    float dist;
};
struct Shade {
    int p0[12];
    Band *bands;
};

/* The map clipper (src/race/MapClip.cpp) as far as the draw reads it. */
struct Clip {
    int sectionAndCell[2];
    Shade *shade;
    char p12[4028];
    char *scis;
    u32 *cyl;
};

/* A drawable inside a part: a sphere (centre and radius) and the next record is in the
   texture group's queue. */
struct Sphere {
    int p0[4];
    V4 c;
};
struct PartInfo {
    int w0;
};
struct Part {
    int list;
    PartInfo *info;
    int unread8;
    unsigned int count;
    Sphere *sub[1];
};
struct PartList {
    unsigned int n;
    Part *parts[1];
};
struct DrawGroups;
struct Holder {
    DrawGroups *group;
    int unread4;
    PartList *lists[1];
};

/* A model entry of the table at g_mapModels (64 bytes). */
struct Model {
    char *name;
    unsigned int flags;
    int fogOff;
    int type;
    Holder *holder;
    int nSpheres;
    V4 *spheres;
    char p28[36];
};
struct ModelTable {
    int header;
    Model *tab;

    Model *Get(int i)
    {
        return &tab[i];
    }
};

/* A matrix of floats, written to the graphics engine as the top bits of each. */
struct Mat12 {
    float f[12];
};

/* The map manager (src/race/MapManager.cpp) as far as the draw reads it. */
struct MapMgr {
    char p0[12820];
    int fog;            /* +12820 */
    char p12824[180];
    int frame;          /* +13004 */
};

typedef u32 *(*DrawFn)(DrawObj *, u32 *);

extern "C" {
extern signed char g_clipDrawMask;
extern int g_clipListDrawMask;
extern int g_clipModelAmbientOn;
extern int g_clipModelAmbient;
extern int g_clipModelSparkState;
extern char *g_clipModelName;
extern int g_courseDrawMirrored;
extern MapMgr g_mapManager;
extern ModelTable g_mapModels;
extern Mat12 g_clipEyeWorldMatrix;
extern Mat12 g_clipFixedWorldMatrix;
extern DrawFn g_eventRunHandlers[];
int puts(const char *fmt, ...);
void f_0cc8a0(void *view);
int CViewInSphere(void *view, void *c, float r);
int f_0cc9b8(void *view, void *c, float r);
void *f_021b38(unsigned int size);
u32 *WriteDither(u32 *p);
u32 *WriteDither2(u32 *p);
void SetClipPlanes(void *planes);
void f_02b714(void *planes, float d);
void f_0cb8e8(void *group);
void f_0cb940(void *group, void *obj, signed char a, signed char b);
void ResetLastMeshState(void);
int RelocatePackage(void *self);
void *EnterTextureFile(void *file, int id);
void *LoadTexturesIntoArea(int area, void *file, int id);
void FreeTexGroups(void *self);
void ReleaseTextureFile(void *self);
void DrawTextureGroups(DrawGroups *group, DView *view, u32 **dl, u32 **cyl, char **scis);
}

/* The third row of a projection matrix from the far and near planes. */
static inline float DepthOffset(const float zFar, const float zNear)
{
    return zFar * -2.0f * zNear / (zFar - zNear);
}
static inline float DepthScale(const float zFar, const float zNear)
{
    return -(zFar + zNear) / (zFar - zNear);
}

/* The command word at p. */
static inline int CommandWord(const unsigned short *p)
{
    return *p;
}

/* @draft 0x0d6280 us DrawClipList
   WHAT IT DOES: Draws one part of the course from the clipper's command list. It sets the
   culling and the unit's state commands (written to the display list), keeps the scratch
   buffers (allocating them on a first call), then walks the command words: 0x8004 selects a
   model entry (dither, culling and shading commands, and opens its texture group), 0x8006
   switches between the two list kinds, 0x8005 skips a word, and 0x8000/0x8001/0x8002 write the
   projection and world matrices for the near, the far and the sky draw; every other word is an
   index: in the first list kind it calls the draw function of the clipper's band object, in the
   other it tests each sub object of the model's part list against the view and queues the
   visible ones in the texture group. A group is drawn (0x0d71f8) when the list changes
   model or ends. Ends with the state commands that restore the unit, checks the two scratch
   buffers against their sizes and returns the new end of the display list.
   The projection words of the near and the far draw come from the same two inline functions. The
   far draw's far plane is the constant 3000000: retail's pool holds 3000000, -2, 0.1745 and then
   the folded -6000000, so the constant reaches the formula through a parameter and cse folds the
   product.
   The two end tests are kept apart because one range test would fold them.
   HOW: the model table is reached through one pointer set at the start; retail forms its address
   again at every use, which is that pointer without a register.
   DRAFT: 3756 bytes against 3724. Retail keeps the view in s8 and the draw mode at sp+72; here
   the mode has the register (s7) and the view is loaded from the stack at each use, which moves
   the stack places by one word and the scratch registers with them. The priorities are 75 for
   the view and 123 for the mode; one more use of the view in the innermost loop would turn them.
   Also open: in the near and the far draw retail works out the two projection words in
   another order. */
extern "C" u32 *DrawClipList(Clip *self, unsigned short *cmd, u32 *dl, DView *v, int cullA, int resume)
{
    char *scis;
    u32 *cyl;
    char *scis0;
    u32 *cyl0;
    DrawGroups *pend;
    int idx;
    int kind;
    int cull;
    int step;
    ModelTable *models = &g_mapModels;
    V4 p;

    g_clipListDrawMask = g_clipDrawMask;
    f_0cc8a0(v);
    scis = 0;
    cyl = 0;
    if (!(cullA | resume)) {
        scis = (char *)f_021b38(0x35000);
        cyl = (u32 *)f_021b38(8192);
    }
    if (resume) {
        scis = self->scis;
        cyl = self->cyl;
    }
    scis0 = scis;
    cyl0 = cyl;
    pend = 0;
    if (g_courseDrawMirrored) {
        if (!cullA)
            *dl++ = 0x9b000000;
        else
            *dl++ = 0x9b000001;
    } else {
        if (cullA)
            *dl++ = 0x9b000000;
        else
            *dl++ = 0x9b000001;
    }
    const u32 *vm = v->vm;
    *dl++ = 0xc9010100;
    *dl++ = 0xe0000000;
    *dl++ = 0xe1ffffff;
    *dl++ = 0x5d0000ff;
    *dl++ = 0x22000001;
    *dl++ = 0x40000000;
    *dl++ = (vm[0] >> 8) | 0x41000000;
    *dl++ = (vm[1] >> 8) | 0x41000000;
    *dl++ = 0x41000000;
    *dl++ = (vm[4] >> 8) | 0x41000000;
    *dl++ = (vm[5] >> 8) | 0x41000000;
    *dl++ = 0x41000000;
    *dl++ = (vm[7] >> 8) | 0x41000000;
    *dl++ = (vm[8] >> 8) | 0x41000000;
    *dl++ = 0x41000000;
    *dl++ = 0x413f0000;
    *dl++ = 0x413f0000;
    *dl++ = 0x413f8000;
    *dl++ = 0x53000001;
    *dl++ = 0x5cffffff;
    idx = -1;
    kind = -1;
    cull = 0;
    g_clipEyeWorldMatrix.f[10] = 0.0f;
    p = v->pos;
    g_clipEyeWorldMatrix.f[9] = p.x;
    p = v->pos;
    g_clipEyeWorldMatrix.f[11] = p.z;
    PushTransform();

    while (CommandWord(cmd) != 0x8007 && CommandWord(cmd) != 0x8008) {
        step = 1;
        if ((short)*cmd < 0) {
            if (pend) {
                DrawTextureGroups(pend, v, &dl, &cyl, &scis);
                pend = 0;
            }
        }
        if (*cmd == 0x8005) {
            step = 2;
        } else if (*cmd == 0x8004) {
            idx = cmd[1];
            dl = WriteDither(dl);
            step = 2;
            g_clipModelAmbientOn = 0;
            if (models->Get(idx)->type == 1) {
                *dl++ = 0xdcffff01;
                *dl++ = 0xdd020000;
                *dl++ = 0x24000001;
            } else if (models->Get(idx)->type == 5) {
                *dl++ = 0xdd000000;
                *dl++ = 0xdcff0003;
                *dl++ = 0x24000001;
                dl = WriteDither2(dl);
                g_clipModelAmbientOn = 1;
                MapMgr *mm = &g_mapManager;
                g_clipModelAmbient = mm->fog;
            } else if (!cull) {
                *dl++ = 0x24000000;
            } else {
                *dl++ = 0xdd020000;
                *dl++ = 0xdcffff01;
                *dl++ = 0x24000001;
            }
            g_clipModelSparkState = models->Get(idx)->flags & 2;
            if (models->Get(idx)->fogOff == 0)
                *dl++ = (models->Get(idx)->flags & 0x10) ? 0x1f000001 : 0x1f000000;
            else
                *dl++ = 0x1f000000;
            pend = models->Get(idx)->holder->group;
            f_0cb8e8(pend);
        } else if (*cmd == 0x8006) {
            step = 2;
            kind = cmd[1];
            if (kind == 1)
                *dl++ = 0x24000000;
            ResetLastMeshState();
        } else if ((short)*cmd < 0) {
            switch (*cmd & 0x7fff) {
            case 0:
                *dl++ = 0xe7000001;
                *dl++ = 0x23000000;
                *dl++ = 0x3a000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[0] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[1] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[2] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[3] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[4] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[5] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[6] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[7] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[8] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[9] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[10] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipEyeWorldMatrix.f[11] >> 8) & 0xffffff) | 0x3b000000;
                cull = 0;
                break;
            case 1:
                *dl++ = 0xe7000001;
                *dl++ = 0x23000000;
                *dl++ = 0x3a000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[0] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[1] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[2] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[3] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[4] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[5] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[6] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[7] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[8] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[9] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[10] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[11] >> 8) & 0xffffff) | 0x3b000000;
                {
                    float a = DepthOffset(3000000.0f, v->zNear);
                    float b = DepthScale(3000000.0f, v->zNear);
                    cull = 0;
                    *dl++ = 0x3e00000a;
                    *dl++ = ((*(u32 *)&b >> 8) & 0xffffff) | 0x3f000000;
                    *dl++ = 0x3e00000e;
                    *dl++ = ((*(u32 *)&a >> 8) & 0xffffff) | 0x3f000000;
                }
                break;
            case 2:
                *dl++ = 0xe7000000;
                *dl++ = 0x23000001;
                *dl++ = 0x3a000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[0] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[1] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[2] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[3] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[4] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[5] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[6] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[7] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[8] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[9] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[10] >> 8) & 0xffffff) | 0x3b000000;
                *dl++ = ((*(u32 *)&g_clipFixedWorldMatrix.f[11] >> 8) & 0xffffff) | 0x3b000000;
                {
                    float a = DepthOffset(v->zFar, v->zNear);
                    float b = DepthScale(v->zFar, v->zNear);
                    cull = cullA == 0;
                    *dl++ = 0x3e00000a;
                    *dl++ = ((*(u32 *)&b >> 8) & 0xffffff) | 0x3f000000;
                    *dl++ = 0x3e00000e;
                    *dl++ = ((*(u32 *)&a >> 8) & 0xffffff) | 0x3f000000;
                }
                break;
            }
        } else {
            if (kind == 1) {
                DrawObj *o = self->shade->bands[(short)*cmd].tag;
                DrawFn draw = g_eventRunHandlers[o->info->kind];
                cmd++;
                dl = draw(o, dl);
                continue;
            }
            int mode = 0;
            g_clipModelName = models->Get(idx)->name;
            Holder *holder = models->Get(idx)->holder;
            bool nearPlane = cull && !f_0cc9b8(v, &models->Get(idx)->spheres[*cmd],
                                               models->Get(idx)->spheres[*cmd].w);
            if (nearPlane) {
                if (models->Get(idx)->flags & 4)
                    mode = 1;
                else
                    mode = 0;
                if (models->Get(idx)->type == 1)
                    mode = 2;
            }
            if (v->f480 + v->f480 < 0.17453279f) {
                if (models->Get(idx)->type == 5) {
                    p = v->pos;
                    mode = 3;
                    f_02b714(&v->planeB[0], p.y);
                } else {
                    SetClipPlanes(&v->planeB[0]);
                }
            }
            {
                PartList *pl = holder->lists[*cmd];
                unsigned int i;
                for (i = 0; i < pl->n; i++) {
                    Part *pt = pl->parts[i];
                    unsigned int j;
                    for (j = 0; j < pt->count; j++) {
                        Sphere *s = pt->sub[j];
                        if (!CViewInSphere(v, &s->c, s->c.w))
                            continue;
                        int plain = 0;
                        if (pt->info) {
                            if ((pt->info->w0 == 2) & (cullA == 0))
                                plain = 1;
                        }
                        f_0cb940(pend, s, mode, plain);
                    }
                }
            }
        }
        cmd += step;
    }
    if (pend)
        DrawTextureGroups(pend, v, &dl, &cyl, &scis);
    *dl++ = 0xc9000100;
    *dl++ = 0x9b000001;
    *dl++ = 0x4a000000;
    *dl++ = 0x4b000000;
    *dl++ = 0x5cffffff;
    *dl++ = 0x5d0000ff;
    *dl++ = 0xe7000000;
    *dl++ = 0x24000000;
    *dl++ = 0x22000001;
    *dl++ = 0xdbff0107;
    PopTransform();
    self->scis = scis;
    self->cyl = cyl;
    if (scis - scis0 > 0x34fff) {
        puts("SCISSOR_BUFFER_SIZE overflow");
        __asm__ volatile("break");
    }
    if (!((char *)cyl - (char *)cyl0 < 8192)) {
        puts("CYLINDER_MAP_BUFFER_SIZE overflow");
        __asm__ volatile("break");
    }
    return dl;
}

/* @implements 0x0d710c us FinishClipList
   WHAT IT DOES: An empty function (a virtual stub with nothing to do). */
extern "C" void FinishClipList(void *self)
{
}

/* @implements 0x0d7114 us RenderNothing1
   WHAT IT DOES: An empty function (the same stub as 0x0d710c). */
extern "C" void RenderNothing1(void *self)
{
}

/* @implements 0x0d711c us InitModel
   WHAT IT DOES: Initialises the model through 0x0fe990; when that reports failure, logs
   "Model Init Failed" through 0x126f1c. */
extern "C" void InitModel(void *self)
{
    if (RelocatePackage(self) == 0)
        puts("Model Init Failed");
}

/* @implements 0x0d7154 us InitTexture
   WHAT IT DOES: Initialises a texture: an id of -1 goes through 0x022d00 with the object,
   any other id through 0x022de4 with the id and the object; when the result is null it logs
   "Texture Init Failed" through 0x126f1c. */
extern "C" void InitTexture(void *self, int unused, int id)
{
    void *r;
    if (id == -1) {
        r = EnterTextureFile(self, 0);
        if (r == 0)
            puts("Texture Init Failed");
        return;
    }
    r = LoadTexturesIntoArea(id, self, 0);
    if (r == 0)
        puts("Texture Init Failed");
}

/* @implements 0x0d71b8 us FreeModel
   WHAT IT DOES: Passes its argument on to 0x0cbd88. */
extern "C" void FreeModel(void *self)
{
    FreeTexGroups(self);
}

/* @implements 0x0d71d4 us FreeTexture
   WHAT IT DOES: Passes its argument on to 0x0231c8. */
extern "C" void FreeTexture(void *self)
{
    ReleaseTextureFile(self);
}

/* @implements 0x0d71f0 us RenderNothing2
   WHAT IT DOES: An empty function (the same stub as 0x0d710c). */
extern "C" void RenderNothing2(void *self)
{
}

struct SubObj;

/* A queued draw of a texture bucket: the sub object, its two state bytes and the next one. */
struct DrawRec {
    SubObj *obj;
    signed char reflect;
    signed char mode;
    DrawRec *next;
};

/* A texture bucket: the texture info (null for none), the first and last queued draw. */
struct DrawBucket {
    void *key;
    DrawRec *head;
    DrawRec *tail;
};

/* A texture group's placement record: a type and four floats. */
struct GroupPos {
    int type;
    float f4;
    float f8;
    float f12;
    float f16;
};

/* A texture group's owner: the palette word and the placement. */
struct GroupInfo {
    u32 w0;
    GroupPos *pos;
};

struct DrawGroup {
    GroupInfo *owner;
    int n;
    DrawBucket *b;
    int p12[3];
};

struct DrawGroups {
    DrawGroup *groups;
    int n;
    int cap;
};

extern "C" {
u32 *WriteTextureSelect(void *info, u32 *p);
void SetReflectionTurn(float angle);
float floorf(float x);
void DrawQueuedObject(SubObj *obj, DView *view, int b, int mode, u32 **dl, u32 **cyl,
              char **scis);
}

/* @draft 0x0d71f8 us DrawTextureGroups
   WHAT IT DOES: Draws the queued draws of a texture group table. For each group with
   queued draws it writes, before the first bucket that has any, the palette base and call
   commands of the group's owner and its placement commands (none, the texture shift wrapped
   into a unit square from the course length, the reflection turn, or one fixed command), then
   for each bucket the texture select (the texture info's own call list, then a 0x1e command)
   and hands every queued draw to 0x0d7568 with the view and the three output cursors. The
   cursors are copied in and written back at the end.
   DRAFT: 22 of 220 words: loop.c hoists the map manager's address out of the bucket loop, it gets no
   register and reload forms it again (a2); retail never hoists it (v0). The extra reload also
   turns the reload registers of the closing stores by one. The bucket loop has 177 insns when
   loop.c looks at it; with about 221 or more the address stays in the loop. Writing the
   commands through an inline function does not add any. */
extern "C" void DrawTextureGroups(DrawGroups *tg, DView *view, u32 **pdl, u32 **pcyl, char **pscis)
{
    u32 *dl = *pdl;
    u32 *cyl = *pcyl;
    char *scis = *pscis;
    int i;

    for (i = 0; i < tg->n; i++) {
        DrawGroup *g = &tg->groups[i];
        int started = 0;
        int j;
        for (j = 0; j < g->n; j++) {
            DrawBucket *bk = &g->b[j];
            if (bk->head) {
                DrawRec *r;
                if (!started) {
                    u32 w = g->owner->w0;
                    GroupPos *pos = g->owner->pos;
                    *dl++ = ((((int)w >> 24) & 0xf) << 16) | 0x10000000;
                    *dl++ = (w & 0xffffff) | 0x0a000000;
                    if (pos == 0) {
                        *dl++ = 0x4a000000;
                        *dl++ = 0x4b000000;
                        *dl++ = 0xc0000000;
                    } else {
                        switch ((unsigned)pos->type) {
                        case 1: {
                            int frame = g_mapManager.frame;
                            int across = frame / (int)pos->f12;
                            int along = frame / (int)pos->f16;
                            float u = pos->f4 * (float)across;
                            float v = pos->f8 * (float)along;
                            u = u - floorf(u);
                            v = v - floorf(v);
                            if (u < 0.0f)
                                u += 1.0f;
                            if (v < 0.0f)
                                v += 1.0f;
                            *dl++ = 0x4a000000 | (*(int *)&u >> 8);
                            *dl++ = 0x4b000000 | (*(int *)&v >> 8);
                            *dl++ = 0xc0000000;
                            break;
                        }
                        case 2:
                            SetReflectionTurn(pos->f4);
                            *dl++ = 0x4a000000;
                            *dl++ = 0x4b000000;
                            *dl++ = 0xc0000000;
                            break;
                        case 3:
                            *dl++ = 0xc0000301;
                            break;
                        }
                    }
                    started = 1;
                }
                if (bk->key) {
                    dl = WriteTextureSelect(bk->key, dl);
                    *dl++ = 0x1e000001;
                } else {
                    *dl++ = 0x1e000000;
                }
                r = bk->head;
                do {
                    DrawQueuedObject(r->obj, view, r->reflect, r->mode, &dl, &cyl, &scis);
                    r = r->next;
                } while (r);
            }
        }
    }
    *pdl = dl;
    *pscis = scis;
    *pcyl = cyl;
}

/* A queued sub object: the draw state at the start, its bounding sphere and box axes and,
   after its spheres, its GE command list (size sixteen byte spheres past +96). */
struct SubObj {
    int key;
    float f4;
    int unread8;
    unsigned short size;
    unsigned short flags;
    V4 c;
    V4 ax[4];
    V4 sph[1];
};

/* The map manager's wrap state: a switch word at 124 and the value it selects at 128. */
struct MapWrap {
    char p0[124];
    int on;
    float val;
};

/* The four vertex types as the strip copy moves them: textured and coloured (0x19f). */
struct Ri01TexVertex {
    long long w[3];
};
/* Coloured and lit (0x1dc). */
struct Ri01LitVertex {
    u32 w[6];
    Ri01LitVertex &operator=(const Ri01LitVertex &o)
    {
        w[0] = o.w[0];
        w[1] = o.w[1];
        w[2] = o.w[2];
        w[3] = o.w[3];
        w[4] = o.w[4];
        w[5] = o.w[5];
        return *this;
    }
};
/* Textured and lit (0x1c3). */
struct Ri01TexNormVertex {
    u32 w[7];
    Ri01TexNormVertex &operator=(const Ri01TexNormVertex &o)
    {
        w[0] = o.w[0];
        w[1] = o.w[1];
        w[2] = o.w[2];
        w[3] = o.w[3];
        w[4] = o.w[4];
        w[5] = o.w[5];
        w[6] = o.w[6];
        return *this;
    }
};
/* Textured, coloured and lit (0x1df). */
struct Ri01TexLitVertex {
    u32 w[8];
    Ri01TexLitVertex &operator=(const Ri01TexLitVertex &o)
    {
        w[0] = o.w[0];
        w[1] = o.w[1];
        w[2] = o.w[2];
        w[3] = o.w[3];
        w[4] = o.w[4];
        w[5] = o.w[5];
        w[6] = o.w[6];
        w[7] = o.w[7];
        return *this;
    }
};

extern "C" {
extern MapWrap g_mapReflect;
extern char g_effectMgr[];
int CViewOutsideFar(void *view, void *c, float r)
    __asm__("_ZN5CView10OutsideFarEPK4Vec4f");
float Vec3Dot(const void *a, const void *b);
u32 *WriteSparkRenderState(void *m, u32 *p);
int iprintf(const char *fmt, ...);
void WriteReflectedMesh(void *out, u32 *dl, u32 *src, char **outEnd, u32 **dlEnd);
void ClipTexturedNormalStrip(unsigned planes, char *out, char *in, u32 *dl, int n, char **outEnd, u32 **dlEnd)
    __asm__("_Z23ClipTexturedNormalStripjP13TexNormVertexPKS_PjiPS0_PS3_");
void ClipTexturedLitStrip(unsigned planes, char *out, char *in, u32 *dl, int n, char **outEnd, u32 **dlEnd)
    __asm__("_Z20ClipTexturedLitStripjP12TexLitVertexPKS_PjiPS0_PS3_");
void ClipLitStrip(unsigned planes, char *out, char *in, u32 *dl, int n, char **outEnd, u32 **dlEnd)
    __asm__("_Z12ClipLitStripjP9LitVertexPKS_PjiPS0_PS3_");
void ClipTexturedStrip(unsigned planes, char *out, char *in, u32 *dl, int n, char **outEnd, u32 **dlEnd,
              int strips)
    __asm__("_Z17ClipTexturedStripjP9TexVertexPKS_PjiPS0_PS3_i");
}

/* Rounds to the nearest integer (the unit's own conversion, as in src/system/MathFunc.cpp). */
static inline int Round(float f)
{
    int i;
    __asm__("cvt.w.s $f4, %1\n\tmfc1 %0, $f4" : "=r"(i) : "f"(f) : "$f4");
    return i;
}

/* @implements 0x0d7568 us DrawQueuedObject
   WHAT IT DOES: Writes the display list of one queued sub object. It starts with the colour
   scale command from the object's own fade value (or the map manager's when that is set), finds
   the object's command list after its spheres, and for a reflective object (flag set) first
   converts the list to sphere map coordinates (0x02c984) into the cylinder buffer. Then it adds
   the fog, blend and render state commands the globals ask for. A mode 0 object is drawn by a
   call of its list. Otherwise it is tested against the second plane set: if it lies wholly
   inside (or in the sky mode 3) and the globals allow it, the list is called as well; if not,
   the list is walked: its header and vertex type are copied, and for each strip the strip's
   sphere (from the object's sphere array) is tested against the view, and the vertices are
   copied to the scissor buffer with new base, vertex address and draw commands (when the
   strip lies inside) or clipped against the planes by the clipper that fits the vertex type
   (0x19f, 0x1c3, 0x1dc, 0x1df; any other is reported). A two sided object has its commands
   written a second time with the culling toggled. The three cursors are copied in and written
   back at the end.
   HOW: the end of a sound strip's copy with 0x19f vertices adds the count it has already run
   down to nothing, as the retail code does. */
extern "C" void DrawQueuedObject(SubObj *obj, DView *view, int reflect, int mode, u32 **pdl, u32 **pcyl,
                         char **pscis)
{
    u32 *dl = *pdl;
    u32 *cyl = *pcyl;
    char *scis = *pscis;
    float s;
    u32 *list;

    if (g_mapReflect.on)
        s = g_mapReflect.val;
    else
        s = obj->f4;
    *dl++ = 0xc8000000 | ((Round(s * 16.0f) & 0xff) << 16);
    list = (u32 *)((char *)obj + obj->size * 16 + 96);
    if (reflect) {
        u32 *conv = cyl;
        WriteReflectedMesh(scis, conv, list, &scis, &cyl);
        list = conv;
    }
    if (g_clipModelAmbientOn)
        *dl++ = g_clipModelAmbient | 0x5c000000;
    if (g_clipModelSparkState)
        dl = WriteSparkRenderState(g_effectMgr, dl);
    if (mode != 0) {
        int mask = CViewOutsideFar(view, &obj->c, obj->c.w);
        if (mask) {
            const V4 *planes = view->planeB;
            int keep = 0;
            int k;
            for (k = 0; k < 4; k++) {
                int bit = 1 << k;
                if ((bit & mask) == 0)
                    continue;
                const V4 *pl = &planes[k];
                float x = Vec3Dot(&obj->ax[0], pl);
                float z = Vec3Dot(&obj->ax[2], pl);
                float y = Vec3Dot(&obj->ax[1], pl);
                float sum;
                if (x < 0.0f)
                    x = -x;
                if (y < 0.0f)
                    sum = x - y;
                else
                    sum = x + y;
                if (z < 0.0f)
                    sum = sum - z;
                else
                    sum = sum + z;
                float half = sum * 0.5f;
                pl = &planes[k];
                if (half < Vec3Dot(&obj->ax[3], pl) + pl->w)
                    continue;
                keep = -1;
                break;
            }
            int hit = keep & mask;
            mask = hit;
        }
        if ((mask == 0) & (mode != 3)) {
            if (g_clipListDrawMask & 2) {
                dl[0] = ((((int)list >> 24) & 0xf) << 16) | 0x10000000;
                dl[1] = ((u32)list & 0xffffff) | 0x0a000000;
                dl += 2;
                if (obj->flags & 1) {
                    u32 *p = dl;
                    p[0] = 0xe7000001;
                    p[1] = 0xdbfffe05;
                    p[2] = ((u32)(list + 3) & 0xffffff) | 0x0a000000;
                    dl += 3;
                }
            }
        } else {
            u32 *start;
            u32 *c;
            int n;
            u32 vt;
            int sk = 0;

            dl[0] = list[0];
            dl[1] = list[1];
            dl[2] = list[2];
            vt = list[3];
            dl[3] = vt;
            start = &dl[3];
            c = list + 4;
            dl += 4;
            u32 low = 0xffffff;
            do {
                u32 a;
                int m;
                if ((*c & 0xff000000) == 0x12000000) {
                    vt = *c;
                    *dl++ = vt;
                    c++;
                }
                a = ((*c & 0xff0000) << 8) | (c[1] & low);
                n = (unsigned char)c[2];
                c += 3;
                m = -1;
                if (mode == 3 || CViewInSphere(view, &obj->sph[sk], obj->sph[sk].w)) {
                    if (mode != 3)
                        m = CViewOutsideFar(view, &obj->sph[sk], obj->sph[sk].w);
                    if (vt == 0x1200019f) {
                        if (m == 0) {
                            if (g_clipListDrawMask & 4) {
                                Ri01TexVertex *out = (Ri01TexVertex *)scis;
                                const Ri01TexVertex *in = (const Ri01TexVertex *)a;
                                dl[0] = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
                                dl[1] = ((u32)out & low) | 0x01000000;
                                dl[2] = n | 0x04040000;
                                dl += 3;
                                __asm__ volatile(".set push\n\t.set noreorder\n1:\t"
                                                 "lw $8, 0(%2)\n\tlw $9, 4(%2)\n\t"
                                                 "sw $8, 0(%1)\n\tsw $9, 4(%1)\n\t"
                                                 "lw $8, 8(%2)\n\tlw $9, 12(%2)\n\t"
                                                 "sw $8, 8(%1)\n\tsw $9, 12(%1)\n\t"
                                                 "lw $8, 16(%2)\n\tlw $9, 20(%2)\n\t"
                                                 "sw $8, 16(%1)\n\tsw $9, 20(%1)\n\t"
                                                 "addiu %0, %0, -1\n\taddiu %2, %2, 24\n\t"
                                                 "bnez %0, 1b\n\taddiu %1, %1, 24\n\t.set pop"
                                                 : "+r"(n) : "r"(out), "r"(in) : "$8", "$9", "memory");
                                scis = (char *)(out + n);
                            }
                        } else if (g_clipListDrawMask & 1) {
                            ClipTexturedStrip(m, scis, (char *)a, dl, n, &scis, &dl, mode != 2);
                        }
                    } else if (vt == 0x120001dc) {
                        const Ri01LitVertex *in = (const Ri01LitVertex *)a;
                        Ri01LitVertex *out = (Ri01LitVertex *)scis;
                        if (m == 0) {
                            if (g_clipListDrawMask & 4) {
                                int i;
                                dl[0] = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
                                dl[1] = ((u32)out & low) | 0x01000000;
                                dl[2] = n | 0x04040000;
                                dl += 3;
                                for (i = 0; i < n; i++, in++, out++)
                                    *out = *in;
                                scis = (char *)out;
                            }
                        } else if (g_clipListDrawMask & 1) {
                            ClipLitStrip(m, (char *)out, (char *)a, dl, n, &scis, &dl);
                        }
                    } else if (vt == 0x120001df) {
                        const Ri01TexLitVertex *in = (const Ri01TexLitVertex *)a;
                        Ri01TexLitVertex *out = (Ri01TexLitVertex *)scis;
                        if (m == 0) {
                            if (g_clipListDrawMask & 4) {
                                int i;
                                dl[0] = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
                                dl[1] = ((u32)out & low) | 0x01000000;
                                dl[2] = n | 0x04040000;
                                dl += 3;
                                for (i = 0; i < n; i++, in++, out++)
                                    *out = *in;
                                scis = (char *)out;
                            }
                        } else if (g_clipListDrawMask & 1) {
                            ClipTexturedLitStrip(m, (char *)out, (char *)a, dl, n, &scis, &dl);
                        }
                    } else if (vt == 0x120001c3) {
                        const Ri01TexNormVertex *in = (const Ri01TexNormVertex *)a;
                        Ri01TexNormVertex *out = (Ri01TexNormVertex *)scis;
                        if (m == 0) {
                            if (g_clipListDrawMask & 4) {
                                int i;
                                dl[0] = ((((int)out >> 24) & 0xf) << 16) | 0x10000000;
                                dl[1] = ((u32)out & low) | 0x01000000;
                                dl[2] = n | 0x04040000;
                                dl += 3;
                                for (i = 0; i < n; i++, in++, out++)
                                    *out = *in;
                                scis = (char *)out;
                            }
                        } else if (g_clipListDrawMask & 1) {
                            ClipTexturedNormalStrip(m, (char *)out, (char *)a, dl, n, &scis, &dl);
                        }
                    } else {
                        iprintf("Scissor : Not Support VType : %x %s\n", vt, g_clipModelName);
                    }
                }
                sk++;
            } while ((*c >> 24) != 11);
            if (obj->flags & 1) {
                int words = dl - start;
                int i;
                dl[0] = 0xe7000001;
                dl[1] = 0xdbfffe05;
                dl += 2;
                for (i = 0; i < words; i++)
                    *dl++ = *start++;
            }
        }
    } else {
        if (g_clipListDrawMask & 2) {
            u32 *p = dl;
            p[0] = ((((int)list >> 24) & 0xf) << 16) | 0x10000000;
            p[1] = ((u32)list & 0xffffff) | 0x0a000000;
            dl = p + 2;
            if (obj->flags & 1) {
                p[2] = 0xe7000001;
                p[3] = 0xdbfffe05;
                p[4] = ((u32)(list + 3) & 0xffffff) | 0x0a000000;
                dl = p + 5;
            }
        }
    }
    *pdl = dl;
    *pscis = scis;
    *pcyl = cyl;
}
