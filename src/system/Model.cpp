/* Models (retail 0x024fb4 to 0x026ab0): a model file holds up to eight parts, each a set of
   meshes whose primitives carry ready made GE command lists. Setting a model up turns the
   file's offsets into addresses, looks up the primitives' textures and points their vertex
   and index commands at their data. Drawing a part culls it against the view, loads its
   bones into the vector unit and calls the command lists of its primitives. Also here: the
   short GE command lists that set the render state for model drawing, and the call lists of
   a part's primitives. */

struct Matrix;
struct Matrix;
void StoreTransform(Matrix *);
void LoadTransform(const Matrix *);

#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

/* A texture record of the texture info store. */
struct CInfo;

/* One primitive: up to three textures, then its GE command list. Vertex and index address
   commands follow a placeholder word that becomes their BASE command. */
struct ModelPrim {
    CInfo *tex[3];
    int m12[3];
    unsigned int list[1];
};

/* A mesh: the offset of its data, and its primitives. */
struct ModelMesh {
    int data;
    unsigned int count;
    ModelPrim *prim[1];
};

/* A part: its meshes, twelve bytes each: the bone it hangs from, its kind (an alpha index;
   11 takes the model's own alpha command, 256 adds an environment mapped pass, 512 is
   environment mapped only), its primitives and its flags (1: material colours, 2: may be
   culled). */
struct ModelPartEntry {
    unsigned short bone;
    unsigned short kind;
    ModelMesh *mesh;
    unsigned char flags;
    unsigned char alpha;
    short m10;
};
struct ModelPart {
    unsigned int count;
    ModelPartEntry e[1];
};

/* The model file header. */
struct ModelHeader {
    int m0;
    char m4;
    signed char done;
    short m6;
    ModelPart *part[8];
    int extraTable;
};

/* A 4x4 matrix. */
struct Mat {
    float m[16];
};

/* A model instance as the renderer keeps it (1712 bytes): its file, the end of its GE list,
   its texture set, an environment map texture, the view matrix, the light space matrix, the
   bone matrices, the bones' environment map matrices (2x3), the material alpha of each kind
   of primitive, the material colours, two lights and the culling and light flags. */
struct CModel {
    ModelHeader *data;
    unsigned int *list;
    int texSet;
    CInfo *envTex;
    Mat view;
    Mat lightSpace;
    Mat bone[17];
    float envMat[15][6];
    unsigned char alpha[12];
    unsigned int colour[4];
    unsigned char envAlpha;
    unsigned int alphaCmd;
    unsigned int boneCmd;
    unsigned int envColour;
    int m1636[3];
    float lightDir[2][4];
    unsigned int lightAmbient[2];
    unsigned int lightDiffuse[2];
    unsigned int lightSpecular[2];
    unsigned short culled;
    signed char lights;
};

/* A call list of primitive lists: its own command list, then the primitives. */
struct PrimList {
    int list;
    unsigned int count;
    char *prim[1];
};

static const float kCullViewScale = 4096.0f;
static const float kRenderViewScale = 4096.0f;
static const float kFadeViewScale = 4096.0f;

extern "C" {
void sceKernelDcacheWritebackAll(void);
void SetClearStencilCall(int stencil) __asm__("_Z15SetClearStencili");
unsigned int *WriteClearCommandsCall(int flags, unsigned int *p) __asm__("_Z18WriteClearCommandsiPj");
CInfo *FindTextureInfo(unsigned int id);
void ForgetLastTexture(void);
unsigned int *WriteTextureSelectCached(CInfo *info, unsigned int *p);
ModelHeader *GetModelFile(ModelHeader *h);
void SetupPart(ModelPart *g);
void SetupMesh(ModelMesh *m);
void SetupPrim(ModelPrim *p);
void RenderPart(CModel *m, ModelPart *part);
float *Vec3TransformDirection(float *d, const float *a);
void CullBones(CModel *m);
unsigned int *WritePrimListCalls(unsigned int *p, PrimList *l, int idx);
unsigned int *WritePrimListCallsUntextured(unsigned int *p, PrimList *l);
void RenderPartFaded(CModel *m, ModelPart *part, int arg);
unsigned int *WritePrimCall(unsigned int *p, char *prim, int idx);
unsigned int *WritePrimCommandCall(unsigned int *p, int addr);

/* @implements 0x024fb4 us SetupModel
   WHAT IT DOES: Sets a model up from its file the first time it is used: turns the offsets of
   its parts (and of the extra table at +40) into addresses, sets each part up, writes the
   data cache back so the GE sees the changes, and marks the file as set up. Returns the file,
   or 0 if there is none. */
int SetupModel(CModel *m)
{
    ModelHeader *h = GetModelFile(m->data);
    int i;

    if (h == 0)
        return 0;
    if (h->done < 0)
        return (int)m->data;
    for (i = 0; i < 8; i++) {
        if (h->part[i]) {
            h->part[i] = (ModelPart *)((char *)h->part[i] + (int)h);
            SetupPart(h->part[i]);
        }
    }
    if (h->extraTable)
        h->extraTable += (int)h;
    sceKernelDcacheWritebackAll();
    h->done |= 0x80;
    return (int)m->data;
}

/* @implements 0x025068 us WriteRenderState
   WHAT IT DOES: Forgets the last texture and palette selected, then writes the render state
   for drawing models without a stencil (alpha test, blending and depth function settings)
   to a GE list. Returns the end of the list. */
unsigned int *WriteRenderState(unsigned int *p)
{
    ForgetLastTexture();
    *p = 0xe0000000;
    p++;
    *p = 0xe1ffffff;
    p++;
    *p = 0x5c000000;
    p++;
    *p = 0x5d0000ff;
    p++;
    *p = 0x21000001;
    p++;
    *p = 0x5e000001;
    p++;
    *p = 0x5b418000;
    p++;
    *p = 0x5f000001;
    p++;
    *p = 0x60000001;
    p++;
    return p;
}

/* @implements 0x025118 us DrawPart
   WHAT IT DOES: Draws one part of a model, if the model has that part. */
void DrawPart(CModel *m, int part)
{
    if (m->data->part[part])
        RenderPart(m, m->data->part[part]);
}

/* @implements 0x025154 us DrawPartFaded
   WHAT IT DOES: Draws one part of a model the second way (RenderPartFaded), if the model has that
   part. */
void DrawPartFaded(CModel *m, int part, int arg)
{
    if (m->data->part[part])
        RenderPartFaded(m, m->data->part[part], arg);
}

/* @implements 0x025190 us WriteStencilEnd
   WHAT IT DOES: Writes two GE commands that end the stencil pass of model drawing. Returns the
   end of the list. */
unsigned int *WriteStencilEnd(unsigned int *p)
{
    *p = 0xc0000000;
    p++;
    *p = 0x4746fffe;
    p++;
    return p;
}

/* @implements 0x0251b4 us WriteStencilBegin
   WHAT IT DOES: Clears the stencil buffer to 0 and writes the render state for the stencil
   pass of model drawing. Returns the end of the list. */
unsigned int *WriteStencilBegin(unsigned int *p)
{
    SetClearStencilCall(0);
    p = WriteClearCommandsCall(2, p);
    *p = 0x24000001;
    p++;
    *p = 0xdcff0002;
    p++;
    *p = 0xdd030000;
    p++;
    *p = 0xe0000000;
    p++;
    *p = 0xe1ffffff;
    p++;
    *p = 0x5c000000;
    p++;
    *p = 0x5d0000ff;
    p++;
    *p = 0x21000001;
    p++;
    return p;
}

/* @implements 0x025264 us WriteStencilOff
   WHAT IT DOES: Writes two GE commands that switch the stencil test off again. Returns the end
   of the list. */
unsigned int *WriteStencilOff(unsigned int *p)
{
    *p = 0x24000000;
    p++;
    *p = 0xc0000000;
    p++;
    return p;
}

/* @implements 0x025280 us GetModelFile
   WHAT IT DOES: Returns the model file it is given. */
ModelHeader *GetModelFile(ModelHeader *h)
{
    return h;
}

/* @implements 0x025288 us SetupPart
   WHAT IT DOES: Sets a model part up: turns the offset of each of its meshes into an address
   and sets the mesh up. */
void SetupPart(ModelPart *g)
{
    unsigned int i;

    for (i = 0; i < g->count; i++) {
        g->e[i].mesh = (ModelMesh *)((char *)g->e[i].mesh + (int)g);
        SetupMesh(g->e[i].mesh);
    }
}

/* @implements 0x0252f0 us SetupMesh
   WHAT IT DOES: Sets a mesh up: turns the offset of its data and of each primitive into
   addresses and sets each primitive up. */
void SetupMesh(ModelMesh *m)
{
    unsigned int i;

    m->data += (int)m;
    for (i = 0; i < m->count; i++) {
        m->prim[i] = (ModelPrim *)((char *)m->prim[i] + (int)m);
        SetupPrim(m->prim[i]);
    }
}

/* Points an address command at its data, which lies at the given offset from the primitive,
   and turns the word before it into the BASE command for the address's upper bits. */
static inline void Relocate(unsigned int *base, unsigned int *c, ModelPrim *p, unsigned int op)
{
    unsigned int a = *c + (unsigned int)p;
    *c = a;
    *base = ((a >> 24) & 0xf) << 16 | 0x10000000;
    ((unsigned char *)c)[3] = op;
}

/* @implements 0x025364 us SetupPrim
   WHAT IT DOES: Sets a primitive up: replaces each of its three texture ids by the texture's
   record (0 if it is not loaded), then walks its GE command list up to the RET command and
   points every vertex and index address command at its data, writing the BASE command for
   the address's upper bits into the word before it. */
void SetupPrim(ModelPrim *p)
{
    unsigned int *c;
    int i;

    for (i = 0; i < 3; i++) {
        if (p->tex[i]) {
            CInfo *t = FindTextureInfo((unsigned int)p->tex[i]);
            if (t)
                p->tex[i] = t;
            else
                p->tex[i] = 0;
        }
    }
    c = p->list;
    while (((unsigned char *)c)[3] != 11) {
        unsigned int *base = c;
        unsigned int op = ((unsigned char *)c)[3];
        if (op == 1) {
            c++;
        } else if (op == 2) {
            c++;
        } else {
            c++;
            continue;
        }
        Relocate(base, c, p, op);
        c++;
    }
}

/* @implements 0x025440 us BoneFacing
   WHAT IT DOES: Takes a bone matrix's x axis (row 0) and position (row 3) through the view
   matrix in M400 and returns their dot product: which way the bone faces the viewer. */
float BoneFacing(const float *b)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.q C300, 0(%1)\n\tlv.q C330, 48(%1)\n\tvtfm3.t C310, E400, C300\n\t"
                     "vtfm3.t C320, E400, C330\n\tvadd.t C320, C430, C320\n\tvdot.t S313, C320, C310\n\t"
                     "sv.s S313, %0" VFPU_END
                     : "=m"(r) : "r"(b) : "memory");
    return r;
}

/* @implements 0x02546c us CullBones
   WHAT IT DOES: Loads the model's view matrix (rotation scaled by 4096) into M400 and tests
   which way eight bones (1 to 4 and 9 to 12) face the viewer, keeping the bones that can be
   culled as bits of the halfword at +1704. */
void CullBones(CModel *mm)
{
    char *m = (char *)mm;
    unsigned short bits;
    float zero;

    __asm__ volatile(VFPU_BEGIN "lv.q C400, 0(%0)\n\tlv.q C410, 16(%0)\n\tlv.q C420, 32(%0)\n\tlv.q C430, 48(%0)\n\t"
                     "lv.s S300, %1\n\tvscl.t C400, C400, S300\n\tvscl.t C410, C410, S300\n\tvscl.t C420, C420, S300" VFPU_END
                     : : "r"(m + 16), "m"(kCullViewScale) : "memory");
    zero = 0.0f;
    bits = 0;
    if (BoneFacing((float *)(m + 208)) <= zero)
        bits = 0x22;
    if (zero <= BoneFacing((float *)(m + 272)))
        bits |= 0x44;
    if (BoneFacing((float *)(m + 336)) <= zero)
        bits |= 0x88;
    if (zero <= BoneFacing((float *)(m + 400)))
        bits |= 0x110;
    if (BoneFacing((float *)(m + 720)) <= zero)
        bits |= 0x200;
    if (zero <= BoneFacing((float *)(m + 784)))
        bits |= 0x400;
    if (BoneFacing((float *)(m + 848)) <= zero)
        bits |= 0x800;
    if (zero <= BoneFacing((float *)(m + 912)))
        bits |= 0x1000;
    *(unsigned short *)(m + 1704) = bits;
}

/* The bits of a float as the GE takes them: the top 24. Read as volatile, so that the word is really
   fetched where it is written: most of these floats have just been stored by the vector unit. */
#define F24(f) (*(const volatile unsigned int *)&(f) >> 8)

/* Writes one command. */
static inline void PutCommand(unsigned int *p, unsigned int c)
{
    *p = c;
}

/* Uploads a bone's environment map matrix (2x3) as the texture matrix. */
#define PUT_TEX_MATRIX(p, t)                  \
    *p = 0x40000000;                          \
    p++;                                      \
    *p = (F24(t[0]) & 0xffffff) | 0x41000000; \
    p++;                                      \
    *p = (F24(t[1]) & 0xffffff) | 0x41000000; \
    p++;                                      \
    *p = 0x41000000;                          \
    p++;                                      \
    *p = (F24(t[2]) & 0xffffff) | 0x41000000; \
    p++;                                      \
    *p = (F24(t[3]) & 0xffffff) | 0x41000000; \
    p++;                                      \
    *p = 0x41000000;                          \
    p++;                                      \
    *p = (F24(t[4]) & 0xffffff) | 0x41000000; \
    p++;                                      \
    *p = (F24(t[5]) & 0xffffff) | 0x41000000; \
    p++;                                      \
    *p = 0x41000000;                          \
    p++;                                      \
    *p = 0x413f0000;                          \
    p++;                                      \
    *p = 0x413f0000;                          \
    p++;                                      \
    *p = 0x413f8000;                          \
    p++;

/* @implements 0x025590 us RenderPart
   WHAT IT DOES: Draws one part of a model into the model's GE list: sets up the two lights
   (direction through the light space matrix, colours, on or off), uploads the view matrix
   (scaled from model units), culls the bones against the view, then for every mesh that is
   not culled uploads its bone's world matrix when the bone changes, sets the material alpha
   and colours, and calls its primitives' lists with the model's texture set; meshes of kind
   512 are drawn environment mapped through their bone's texture matrix, and meshes of kind
   256 get a second, blended environment mapped pass with the model's environment texture. */
void RenderPart(CModel *m, ModelPart *part)
{
    unsigned int *p = m->list;
    unsigned int lastBone, lastEnv;
    float d[4] __attribute__((aligned(16)));
    Mat v;
    unsigned int k;
    int i;

    LoadTransform((const Matrix *)&m->lightSpace);
    lastBone = 0xffff;
    lastEnv = 0xffff;
    for (i = 0; i < 2; i++) {
        if ((m->lights >> i) & 1) {
            Vec3TransformDirection(d, m->lightDir[i]);
            *p = ((0x63 + i * 3) << 24) | F24(d[0]);
            p++;
            *p = ((0x64 + i * 3) << 24) | F24(d[1]);
            p++;
            *p = ((0x65 + i * 3) << 24) | F24(d[2]);
            p++;
            PutCommand(p++, ((0x8f + i * 3) << 24) | m->lightAmbient[i]);
            PutCommand(p++, ((0x90 + i * 3) << 24) | m->lightDiffuse[i]);
            PutCommand(p++, ((0x91 + i * 3) << 24) | m->lightSpecular[i]);
            *p = ((0x18 + i) << 24) | 1;
        } else {
            *p = (0x18 + i) << 24;
        }
        p++;
    }
    LoadTransform((const Matrix *)&m->view);
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvscl.t C700, C700, S400\n\tvscl.t C710, C710, S400\n\t"
                     "vscl.t C720, C720, S400" VFPU_END
                     : : "m"(kRenderViewScale) : "memory");
    StoreTransform((Matrix *)&v);
    *p = 0x3c000000;
    p++;
    *p = 0x3d000000 | F24(v.m[0]);
    p++;
    *p = 0x3d000000 | F24(v.m[1]);
    p++;
    *p = 0x3d000000 | F24(v.m[2]);
    p++;
    *p = 0x3d000000 | F24(v.m[4]);
    p++;
    *p = 0x3d000000 | F24(v.m[5]);
    p++;
    *p = 0x3d000000 | F24(v.m[6]);
    p++;
    *p = 0x3d000000 | F24(v.m[8]);
    p++;
    *p = 0x3d000000 | F24(v.m[9]);
    p++;
    *p = 0x3d000000 | F24(v.m[10]);
    p++;
    *p = 0x3d000000 | F24(v.m[12]);
    p++;
    *p = 0x3d000000 | F24(v.m[13]);
    p++;
    *p = 0x3d000000 | F24(v.m[14]);
    p++;
    CullBones(m);
    for (k = 0; k < part->count; k++) {
        ModelPartEntry *e = &part->e[k];
        int texSet;

        if ((e->flags & 2) && ((m->culled >> e->bone) & 1))
            continue;
        if (e->bone != lastBone) {
            lastBone = e->bone;
            if (lastBone == 0) {
                *p = 0x3a000000;
                p++;
                *p = 0x3b3f8000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b3f8000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b3f8000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b000000;
                p++;
                *p = 0x3b000000;
                p++;
            } else {
                const float *b = m->bone[lastBone].m;

                *p = 0x3a000000;
                p++;
                *p = (F24(b[0]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[1]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[2]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[4]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[5]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[6]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[8]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[9]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[10]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[12]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[13]) & 0xffffff) | 0x3b000000;
                p++;
                *p = (F24(b[14]) & 0xffffff) | 0x3b000000;
                p++;
            }
        }
        if (e->kind == 11) {
            unsigned int c = m->alphaCmd;

            *p = (c >> 24) | 0x58000000;
            p++;
            *p = (c & 0xffffff) | 0x55000000;
            p++;
        } else {
            PutCommand(p++, m->alpha[e->kind & 0xff] | 0x58000000);
            if (e->flags & 1) {
                PutCommand(p++, m->colour[0] | 0x55000000);
                PutCommand(p++, m->colour[1] | 0x56000000);
                PutCommand(p++, m->colour[3] | 0x57000000);
            }
        }
        if (e->kind == 512) {
            *p = 0xc0000301;
            p++;
            if (e->bone != lastEnv) {
                const float *t;

                lastEnv = e->bone;
                t = m->envMat[lastEnv];
                PUT_TEX_MATRIX(p, t)
            }
        } else {
            *p = 0xc0000000;
            p++;
        }
        if (lastBone - 15 < 2) {
            PutCommand(p++, m->boneCmd);
        }
        texSet = m->texSet;
        p = WritePrimListCalls(p, (PrimList *)e->mesh, texSet);
        if (e->kind == 256) {
            CInfo *tex = m->envTex;

            if (tex != 0 && m->envColour != 0) {
                if (e->flags & 1)
                    PutCommand(p++, m->envAlpha | 0x58000000);
                else {
                    *p = e->alpha | 0x58000000;
                    p++;
                }
                PutCommand(p++, m->envColour | 0x55000000);
                p = WriteTextureSelectCached(tex, p);
                *p = 0x1e000001;
                p++;
                *p = 0xc0000301;
                p++;
                if (e->bone != lastEnv) {
                    const float *t;

                    lastEnv = e->bone;
                    t = m->envMat[lastEnv];
                    PUT_TEX_MATRIX(p, t)
                }
                *p = 0x21000001;
                p++;
                *p = 0xdf0000a6;
                p++;
                *p = 0x17000000;
                p++;
                p = WritePrimListCallsUntextured(p, (PrimList *)e->mesh);
            }
        }
    }
    m->list = p;
}

/* @implements 0x025eb8 us RenderPartFaded
   WHAT IT DOES: Draws one part of a model faded: like RenderPart, but in two passes. The first
   writes the meshes at full alpha into the stencil only (colour writes masked); the second
   draws them with every material alpha scaled by the fade level (0 to 255) where the stencil
   was set, and only this pass adds the environment mapped layer of kind 256 meshes. */
void RenderPartFaded(CModel *m, ModelPart *part, int fade)
{
    unsigned int *p = m->list;
    unsigned int lastBone, lastEnv;
    float d[4] __attribute__((aligned(16)));
    Mat v;
    unsigned int k;
    int i, pass, level;

    LoadTransform((const Matrix *)&m->lightSpace);
    lastBone = 0xffff;
    lastEnv = 0xffff;
    for (i = 0; i < 2; i++) {
        if ((m->lights >> i) & 1) {
            Vec3TransformDirection(d, m->lightDir[i]);
            *p = ((0x63 + i * 3) << 24) | F24(d[0]);
            p++;
            *p = ((0x64 + i * 3) << 24) | F24(d[1]);
            p++;
            *p = ((0x65 + i * 3) << 24) | F24(d[2]);
            p++;
            PutCommand(p++, ((0x8f + i * 3) << 24) | m->lightAmbient[i]);
            PutCommand(p++, ((0x90 + i * 3) << 24) | m->lightDiffuse[i]);
            PutCommand(p++, ((0x91 + i * 3) << 24) | m->lightSpecular[i]);
            *p = ((0x18 + i) << 24) | 1;
        } else {
            *p = (0x18 + i) << 24;
        }
        p++;
    }
    LoadTransform((const Matrix *)&m->view);
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvscl.t C700, C700, S400\n\tvscl.t C710, C710, S400\n\t"
                     "vscl.t C720, C720, S400" VFPU_END
                     : : "m"(kFadeViewScale) : "memory");
    StoreTransform((Matrix *)&v);
    *p = 0x3c000000;
    p++;
    *p = 0x3d000000 | F24(v.m[0]);
    p++;
    *p = 0x3d000000 | F24(v.m[1]);
    p++;
    *p = 0x3d000000 | F24(v.m[2]);
    p++;
    *p = 0x3d000000 | F24(v.m[4]);
    p++;
    *p = 0x3d000000 | F24(v.m[5]);
    p++;
    *p = 0x3d000000 | F24(v.m[6]);
    p++;
    *p = 0x3d000000 | F24(v.m[8]);
    p++;
    *p = 0x3d000000 | F24(v.m[9]);
    p++;
    *p = 0x3d000000 | F24(v.m[10]);
    p++;
    *p = 0x3d000000 | F24(v.m[12]);
    p++;
    *p = 0x3d000000 | F24(v.m[13]);
    p++;
    *p = 0x3d000000 | F24(v.m[14]);
    p++;
    CullBones(m);
    for (pass = 0; pass < 2; pass++) {
        if (pass == 0) {
            *p = 0xe8ffffff;
            p++;
            *p = 0xdbfff807;
            p++;
            level = 255;
        } else {
            *p = 0xe8000000;
            p++;
            *p = 0xdbff0006;
            p++;
            level = fade;
        }
        for (k = 0; k < part->count; k++) {
            ModelPartEntry *e = &part->e[k];
            unsigned int a;
            int texSet;

            if ((e->flags & 2) && ((m->culled >> e->bone) & 1))
                continue;
            if (e->bone != lastBone) {
                lastBone = e->bone;
                if (lastBone == 0) {
                    *p = 0x3a000000;
                    p++;
                    *p = 0x3b3f8000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b3f8000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b3f8000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                    *p = 0x3b000000;
                    p++;
                } else {
                    const float *b = m->bone[lastBone].m;

                    *p = 0x3a000000;
                    p++;
                    *p = (F24(b[0]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[1]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[2]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[4]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[5]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[6]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[8]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[9]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[10]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[12]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[13]) & 0xffffff) | 0x3b000000;
                    p++;
                    *p = (F24(b[14]) & 0xffffff) | 0x3b000000;
                    p++;
                }
            }
            if (e->kind == 11) {
                unsigned int c = m->alphaCmd;

                a = (unsigned int)(level * (c >> 24)) / 255;
                *p = a | 0x58000000;
                p++;
                *p = (c & 0xffffff) | 0x55000000;
                p++;
            } else {
                a = (unsigned int)(level * m->alpha[e->kind & 0xff]) / 255;
                *p = a | 0x58000000;
                p++;
                if (e->flags & 1) {
                    PutCommand(p++, m->colour[0] | 0x55000000);
                    PutCommand(p++, m->colour[1] | 0x56000000);
                    PutCommand(p++, m->colour[3] | 0x57000000);
                }
            }
            if (e->kind == 512) {
                *p = 0xc0000301;
                p++;
                if (e->bone != lastEnv) {
                    const float *t;

                    lastEnv = e->bone;
                    t = m->envMat[lastEnv];
                    PUT_TEX_MATRIX(p, t)
                }
            } else {
                *p = 0xc0000000;
                p++;
            }
            if (lastBone - 15 < 2) {
                PutCommand(p++, m->boneCmd);
            }
            texSet = m->texSet;
            p = WritePrimListCalls(p, (PrimList *)e->mesh, texSet);
            if (pass != 0 && e->kind == 256) {
                CInfo *tex = m->envTex;

                if (tex != 0 && m->envColour != 0) {
                    a = (unsigned int)(level * ((e->flags & 1) ? m->envAlpha : e->alpha)) / 255;
                    *p = a | 0x58000000;
                    p++;
                    PutCommand(p++, m->envColour | 0x55000000);
                    p = WriteTextureSelectCached(tex, p);
                    *p = 0x1e000001;
                    p++;
                    *p = 0xc0000301;
                    p++;
                    if (e->bone != lastEnv) {
                        const float *t;

                        lastEnv = e->bone;
                        t = m->envMat[lastEnv];
                        PUT_TEX_MATRIX(p, t)
                    }
                    *p = 0x21000001;
                    p++;
                    *p = 0xdf0000a6;
                    p++;
                    *p = 0x17000000;
                    p++;
                    p = WritePrimListCallsUntextured(p, (PrimList *)e->mesh);
                }
            }
        }
    }
    m->list = p;
}

/* @implements 0x026898 us WritePrimListCalls
   WHAT IT DOES: Writes the GE calls that draw a primitive list: a call to the list's own
   commands, then each primitive's texture selection and command list. Returns the end of the
   list. */
unsigned int *WritePrimListCalls(unsigned int *p, PrimList *l, int idx)
{
    unsigned int i;
    int a = l->list;

    *p = ((a >> 24) & 0xf) << 16 | 0x10000000;
    p++;
    *p = (a & 0xffffff) | 0x0a000000;
    p++;
    for (i = 0; i < l->count; i++)
        p = WritePrimCall(p, l->prim[i], idx);
    return p;
}

/* @implements 0x026948 us WritePrimCall
   WHAT IT DOES: Writes the GE commands that draw one primitive with its texture number idx:
   texture mapping on with that texture selected (only if it changed), or off when it has none,
   then a call to the primitive's command list. Returns the end of the list. */
unsigned int *WritePrimCall(unsigned int *p, char *prim, int idx)
{
    int a;

    if (((CInfo **)prim)[idx]) {
        p = WriteTextureSelectCached(((CInfo **)prim)[idx], p);
        *p = 0x1e000001;
    } else {
        *p = 0x1e000000;
    }
    p++;
    a = (int)(prim + 16);
    *p = ((a >> 24) & 0xf) << 16 | 0x10000000;
    p++;
    *p = (a & 0xffffff) | 0x0a000000;
    p++;
    return p;
}

/* @implements 0x0269e8 us WritePrimListCallsUntextured
   WHAT IT DOES: Writes the GE calls of every primitive of a list without textures, between two
   render state commands. Returns the end of the list. */
unsigned int *WritePrimListCallsUntextured(unsigned int *p, PrimList *l)
{
    unsigned int i;

    *p = 0xc9000000;
    p++;
    for (i = 0; i < l->count; i++)
        p = WritePrimCommandCall(p, (int)l->prim[i]);
    *p = 0xc9000100;
    p++;
    return p;
}

/* @implements 0x026a6c us WritePrimCommandCall
   WHAT IT DOES: Writes a GE call to a primitive's command list (16 bytes into it). Returns the
   end of the list. */
unsigned int *WritePrimCommandCall(unsigned int *p, int prim)
{
    int a = prim + 16;

    *p = ((a >> 24) & 0xf) << 16 | 0x10000000;
    p++;
    *p = (a & 0xffffff) | 0x0a000000;
    p++;
    return p;
}

}
