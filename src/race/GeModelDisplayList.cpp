/* The GE display list writers of object file 337 (retail 0x0fea50 to 0x0ff778). WriteWorldMatrix
   writes a world matrix as packed GE commands. The three model list writers draw one object of
   the course's event data: its world matrix, then for every material group of its model the
   group's palette list and texture placement, and for every mesh of the group a texture select
   and a call of the mesh's own command list. WritePartListEnd writes the three commands that end
   a model's list. */

/* A 4x4 block of 32 bit words: rows of four words, the fourth word of each row is not written
   to the list (the matrix is 4x3). Used for the world matrix. */
struct Mat43 {
    unsigned int w[16];
};

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* The matrix temporary that the scaled path writes its three transformed rows into. */
extern "C" Mat43 g_scaledWorldMatrix;

extern "C" Vec4 *Vec4Mul(Vec4 *d, const Vec4 *a, const Vec4 *b);

/* Packs one word of a matrix row as a GE command data word: the bits shifted down a byte and
   the 0x3b command in the top byte. */
static __inline__ unsigned int PackWord(unsigned int w)
{
    return (w >> 8) | 0x3b000000;
}

/* @implements 0x0fea50 us WriteWorldMatrix
   WHAT IT DOES: Writes a model's world matrix as GE commands: a 0x3a command, then the
   twelve matrix words of the 4x3 block (each row's first three words, packed), then a 0x1f
   command whose low bit is the flag bit 0x10. When flag bit 0x20 is set, the first three rows
   are first multiplied component by component by a fixed scale vector (into a temporary) and
   that copy is written instead; the last row is always written as stored and no 0x1f word
   follows. Returns the pointer past the last written word.
   HOW: every store advances the list pointer in its own statement, as in WritePartListEnd.
   WAITS: no
   entry: m = matrix, p = list, flags = the object's flags; exit: the list's new end. */
extern "C" unsigned int *WriteWorldMatrix(const Mat43 *m, unsigned int *p, unsigned int flags)
{
    if (flags & 0x20) {
        Vec4 scale = {50000.0f, 50000.0f, 50000.0f, 1.0f};

        Vec4Mul((Vec4 *)&g_scaledWorldMatrix.w[0], (const Vec4 *)&m->w[0], &scale);
        Vec4Mul((Vec4 *)&g_scaledWorldMatrix.w[4], (const Vec4 *)&m->w[4], &scale);
        Vec4Mul((Vec4 *)&g_scaledWorldMatrix.w[8], (const Vec4 *)&m->w[8], &scale);
        *p = 0x3a000000;
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[0]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[1]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[2]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[4]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[5]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[6]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[8]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[9]);
        p++;
        *p = PackWord(g_scaledWorldMatrix.w[10]);
        p++;
        *p = PackWord(m->w[12]);
        p++;
        *p = PackWord(m->w[13]);
        p++;
        *p = PackWord(m->w[14]);
        p++;
        return p;
    }
    *p = 0x3a000000;
    p++;
    *p = PackWord(m->w[0]);
    p++;
    *p = PackWord(m->w[1]);
    p++;
    *p = PackWord(m->w[2]);
    p++;
    *p = PackWord(m->w[4]);
    p++;
    *p = PackWord(m->w[5]);
    p++;
    *p = PackWord(m->w[6]);
    p++;
    *p = PackWord(m->w[8]);
    p++;
    *p = PackWord(m->w[9]);
    p++;
    *p = PackWord(m->w[10]);
    p++;
    *p = PackWord(m->w[12]);
    p++;
    *p = PackWord(m->w[13]);
    p++;
    *p = PackWord(m->w[14]);
    p++;
    if (flags & 0x10) {
        *p = 0x1f000001;
        p++;
    } else {
        *p = 0x1f000000;
        p++;
    }
    return p;
}

/* @implements 0x0fed1c us WritePartListEnd
   WHAT IT DOES: Writes three GE commands at the list pointer: a clip region command (0x5c)
   with 0xffffff, a 0x5d command with 0xff, and a 0x20 command with 1; returns the pointer past
   them. */
extern "C" unsigned int *WritePartListEnd(unsigned int *p)
{
    *p = 0x5cffffff;
    p++;
    *p = 0x5d0000ff;
    p++;
    *p = 0x20000001;
    p++;
    return p;
}

struct CInfo;

/* A mesh of a material group: its texture (null for none) and the size of its vertex data in 16
   byte units; its command list follows the 96 byte header and the data. */
struct GroupMesh {
    CInfo *texture;
    int unread4;
    int unread8;
    unsigned short size;
};

/* A material group's texture placement: a type (1: shifted with the course frame, 2: none,
   3: environment mapped), the shift per frame and the frames of a full turn on each axis. */
struct GroupPlacement {
    unsigned int type;
    float shiftU;
    float shiftV;
    float periodU;
    float periodV;
};

/* A material group: the address of its own command list, its texture placement and its meshes. */
struct MaterialGroup {
    int list;
    GroupPlacement *placement;
    int unread8;
    unsigned int count;
    GroupMesh *mesh[1];
};

struct MaterialGroups {
    unsigned int count;
    MaterialGroup *group[1];
};

/* An object's pack data. */
struct PackData {
    int p0[2];
    MaterialGroups *groups;
};

/* A course object of the event data (64 bytes; src/race/EventJob.cpp). */
struct EvObject {
    char *name;
    unsigned int flags;
    int fogOffAndType[2];
    PackData *data;
    int p20[11];
};

struct EvData {
    void *header;
    EvObject *objs;
};

/* The map manager (src/race/MapManager.cpp), holding the event data at +12144. */
struct MapMgr {
    EvData *Events() { return &eventData; }
    char p0[12144];
    EvData eventData;
    char p12152[852];
    int frame;          /* +13004 */
};
extern MapMgr g_mapManager;

extern "C" {
extern CInfo *g_lastMeshTexture;             /* the texture selected last */
extern MaterialGroup *g_lastMaterialGroup;     /* the material group written last */
unsigned int *WriteTextureSelect(CInfo *info, unsigned int *p);
float floorf(float x);
}

/* The bits of a float. */
static inline int Bits(float f)
{
    union {
        float f;
        int i;
    } u;
    u.f = f;
    return u.i;
}

/* @draft 0x0fed54 us WriteModelListAtMatrix
   WHAT IT DOES: Writes one course object's display list: the world matrix (with the object's
   flags), then for each material group, when it is not the group written last, the call of its
   command list and its texture placement (none, a shift that turns with the course frame and is
   wrapped into the unit square, or environment mapping), the fog or clip words of clip (0x5c with
   its low 24 bits, 0x5d with its high byte), and for each mesh the texture select, when the texture
   changes, and the call of the mesh's command list. Ends with WritePartListEnd.
   HOW: the last texture and the last group written are remembered in two globals.
   WAITS: no
   entry: idx = object number, mat = world matrix, p = list, clip; exit: the list's new end.
   Remaining difference: 956 vs 920 bytes, 29 of 239 words: retail sends both a missing placement and
   type 2 to one block that writes 0x4a, 0x4b and 0xc0; here that block is emitted twice, so
   the source has one shared case for the two. */
extern "C" unsigned int *WriteModelListAtMatrix(int idx, const Mat43 *mat, unsigned int *p, unsigned int clip)
{
    EvData *data = g_mapManager.Events();
    MaterialGroups *groups;
    unsigned int i, j;

    p = WriteWorldMatrix(mat, p, data->objs[idx].flags);
    groups = data->objs[idx].data->groups;
    for (i = 0; i < groups->count; i++) {
        MaterialGroup *g = groups->group[i];

        if (g_lastMaterialGroup != g) {
            int list = g->list;
            GroupPlacement *pl = g->placement;

            *p = ((list >> 24) & 0xf) << 16 | 0x10000000;
            p++;
            *p = (list & 0xffffff) | 0x0a000000;
            p++;
            g_lastMaterialGroup = g;
            if (pl == 0) {
                *p = 0x4a000000;
                p++;
                *p = 0x4b000000;
                p++;
                *p = 0xc0000000;
                p++;
            } else {
                switch (pl->type) {
                case 1: {
                    int frame = g_mapManager.frame;
                    float u = pl->shiftU * (float)(frame / (int)pl->periodU);
                    float v = pl->shiftV * (float)(frame / (int)pl->periodV);
                    u = u - floorf(u);
                    v = v - floorf(v);
                    if (u < 0.0f)
                        u += 1.0f;
                    if (v < 0.0f)
                        v += 1.0f;
                    *p = (Bits(u) >> 8) | 0x4a000000;
                    p++;
                    *p = (Bits(v) >> 8) | 0x4b000000;
                    p++;
                    *p = 0xc0000000;
                    p++;
                    break;
                }
                case 2:
                    *p = 0x4a000000;
                    p++;
                    *p = 0x4b000000;
                    p++;
                    *p = 0xc0000000;
                    p++;
                    break;
                case 3:
                    *p = 0xc0000301;
                    p++;
                    break;
                }
            }
        }
        *p = (clip & 0xffffff) | 0x5c000000;
        p++;
        *p = (clip >> 24) | 0x5d000000;
        p++;
        for (j = 0; j < g->count; j++) {
            GroupMesh *mesh = g->mesh[j];
            int list;

            if (mesh->texture) {
                if (mesh->texture != g_lastMeshTexture) {
                    p = WriteTextureSelect(mesh->texture, p);
                    *p = 0x1e000001;
                    p++;
                    g_lastMeshTexture = mesh->texture;
                }
            } else {
                *p = 0x1e000000;
                p++;
            }
            list = (int)((char *)mesh + mesh->size * 16 + 96);
            *p = ((list >> 24) & 0xf) << 16 | 0x10000000;
            p++;
            *p = (list & 0xffffff) | 0x0a000000;
            p++;
        }
    }
    return WritePartListEnd(p);
}

/* @draft 0x0ff0ec us WriteModelListAtScreenPoint
   WHAT IT DOES: Like WriteModelListAtMatrix, but the texture shift (0x4a and 0x4b) of every group
   is the pair of floats given, not the group's own placement.
   HOW: as WriteModelListAtMatrix.
   WAITS: no
   entry: idx = object number, mat = world matrix, p = list, clip, u, v = the texture shift; exit:
   the list's new end.
   Remaining difference: 652 vs 668 bytes, 145 of 167 words: retail makes the 0x4a and 0x4b words
   from the two floats once, before the loop, and keeps them on the stack; here they are made in
   the loop. */
extern "C" unsigned int *WriteModelListAtScreenPoint(int idx, const Mat43 *mat, unsigned int *p, unsigned int clip, float u,
                                                     float v)
{
    EvData *data = g_mapManager.Events();
    MaterialGroups *groups;
    unsigned int i, j;

    p = WriteWorldMatrix(mat, p, data->objs[idx].flags);
    groups = data->objs[idx].data->groups;
    for (i = 0; i < groups->count; i++) {
        MaterialGroup *g = groups->group[i];

        if (g_lastMaterialGroup != g) {
            int list = g->list;

            *p = ((list >> 24) & 0xf) << 16 | 0x10000000;
            p++;
            *p = (list & 0xffffff) | 0x0a000000;
            p++;
            g_lastMaterialGroup = g;
        }
        *p = (Bits(u) >> 8) | 0x4a000000;
        p++;
        *p = (Bits(v) >> 8) | 0x4b000000;
        p++;
        *p = (clip & 0xffffff) | 0x5c000000;
        p++;
        *p = (clip >> 24) | 0x5d000000;
        p++;
        for (j = 0; j < g->count; j++) {
            GroupMesh *mesh = g->mesh[j];
            int list;

            if (mesh->texture) {
                if (mesh->texture != g_lastMeshTexture) {
                    p = WriteTextureSelect(mesh->texture, p);
                    *p = 0x1e000001;
                    p++;
                    g_lastMeshTexture = mesh->texture;
                }
            } else {
                *p = 0x1e000000;
                p++;
            }
            list = (int)((char *)mesh + mesh->size * 16 + 96);
            *p = ((list >> 24) & 0xf) << 16 | 0x10000000;
            p++;
            *p = (list & 0xffffff) | 0x0a000000;
            p++;
        }
    }
    return WritePartListEnd(p);
}

/* @draft 0x0ff388 us WriteModelListFromMatrixFloats
   WHAT IT DOES: Like WriteModelListAtMatrix, with the 0x1b command set to 1 around the groups'
   lists and to 0 at the end, and the three colour commands 0x57, 0x55 and 0x56 written white for
   every group.
   HOW: as WriteModelListAtMatrix.
   WAITS: no
   entry: idx = object number, mat = world matrix, p = list, clip; exit: the list's new end.
   Remaining difference: 1052 vs 1008 bytes, 197 of 263 words: retail sends both a missing placement and
   type 2 to one block that writes 0x4a, 0x4b and 0xc0; here that block is emitted twice.
   Retail also only compares the last-group global and never stores it; here it is stored. */
extern "C" unsigned int *WriteModelListFromMatrixFloats(int idx, const Mat43 *mat, unsigned int *p, unsigned int clip)
{
    EvData *data = g_mapManager.Events();
    MaterialGroups *groups;
    unsigned int i, j;

    p = WriteWorldMatrix(mat, p, data->objs[idx].flags);
    groups = data->objs[idx].data->groups;
    for (i = 0; i < groups->count; i++) {
        MaterialGroup *g = groups->group[i];

        if (g_lastMaterialGroup != g) {
            int list = g->list;
            GroupPlacement *pl = g->placement;

            *p = 0x1b000001;
            p++;
            *p = ((list >> 24) & 0xf) << 16 | 0x10000000;
            p++;
            *p = (list & 0xffffff) | 0x0a000000;
            p++;
            g_lastMaterialGroup = g;
            if (pl == 0) {
                *p = 0x4a000000;
                p++;
                *p = 0x4b000000;
                p++;
                *p = 0xc0000000;
                p++;
            } else {
                switch (pl->type) {
                case 1: {
                    int frame = g_mapManager.frame;
                    float u = pl->shiftU * (float)(frame / (int)pl->periodU);
                    float v = pl->shiftV * (float)(frame / (int)pl->periodV);
                    u = u - floorf(u);
                    v = v - floorf(v);
                    if (u < 0.0f)
                        u += 1.0f;
                    if (v < 0.0f)
                        v += 1.0f;
                    *p = (Bits(u) >> 8) | 0x4a000000;
                    p++;
                    *p = (Bits(v) >> 8) | 0x4b000000;
                    p++;
                    *p = 0xc0000000;
                    p++;
                    break;
                }
                case 2:
                    *p = 0x4a000000;
                    p++;
                    *p = 0x4b000000;
                    p++;
                    *p = 0xc0000000;
                    p++;
                    break;
                case 3:
                    *p = 0xc0000301;
                    p++;
                    break;
                }
            }
        }
        *p = (clip & 0xffffff) | 0x5c000000;
        p++;
        *p = (clip >> 24) | 0x5d000000;
        p++;
        *p = 0x1b000001;
        p++;
        *p = 0x57ffffff;
        p++;
        *p = 0x55ffffff;
        p++;
        *p = 0x56ffffff;
        p++;
        for (j = 0; j < g->count; j++) {
            GroupMesh *mesh = g->mesh[j];
            int list;

            if (mesh->texture) {
                if (mesh->texture != g_lastMeshTexture) {
                    p = WriteTextureSelect(mesh->texture, p);
                    *p = 0x1e000001;
                    p++;
                    g_lastMeshTexture = mesh->texture;
                }
            } else {
                *p = 0x1e000000;
                p++;
            }
            list = (int)((char *)mesh + mesh->size * 16 + 96);
            *p = ((list >> 24) & 0xf) << 16 | 0x10000000;
            p++;
            *p = (list & 0xffffff) | 0x0a000000;
            p++;
        }
    }
    *p = 0x1b000000;
    p++;
    return WritePartListEnd(p);
}
