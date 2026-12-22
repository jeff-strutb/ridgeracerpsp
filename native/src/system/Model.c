/* Model.c: the car models: finding their textures, and drawing a part of one with its bones, colours and
 * lights. A mesh of kind MODEL_KIND_ENV is drawn a second time over itself with the environment picture;
 * one of kind MODEL_KIND_ENV_ONLY has nothing but such a picture. */
#include "system/GraphicsDraw.h"
#include "system/Model.h"

static const float kViewScale = 4096.0f;

/* The material as the parts' states leave it: each sets only some of its colours. */
static struct Material {
    GfxColor ambient, diffuse, specular;        /* rgb */
    uint32_t alpha;
} s_material = { 0xffffff, 0xffffff, 0xffffff, 255 };

static Mat44 s_cullView;        /* the view the bones are tested against, in the model's units */

/* @from 0x024fb4
   Finds the textures of all parts. The original does this once per load, as the file is fresh then; here
   the model stays in memory while its textures come and go, so it is done each time. */
int SetupModel(CModel *m)
{
    CModelHeader *h = GetModelFile(m->data);

    if (!h)
        return 0;
    for (int i = 0; i < MODEL_PARTS; i++)
        if (h->part[i])
            SetupPart(h->part[i]);
    h->done = 1;
    return 1;
}

/* @from 0x025068
   The two lights' kind, directional with a shine, goes out with their directions in RenderPart, and the
   fixed blend colours, black and white, with each mesh's blending. */
void WriteRenderState(GfxList *l)
{
    ForgetLastTexture();
    gfx_ambient(l, 0xff000000);
    gfx_enable(l, GFX_BLEND);
    gfx_light_separate_specular(l, 1);
    gfx_specular_power(l, 16.0f);
}

/* @from 0x025118 */
void DrawPart(CModel *m, int part, const void *instance, int pass)
{
    if (m->data->part[part])
        RenderPart(m, m->data->part[part], instance, pass);
}

/* @from 0x025154 */
void DrawPartFaded(CModel *m, int part, int fade, const void *instance, int pass)
{
    if (m->data->part[part])
        RenderPartFaded(m, m->data->part[part], fade, instance, pass);
}

/* @from 0x025190 */
void WriteStencilEnd(GfxList *l)
{
    gfx_tex_gen(l, GFX_TG_UV, GFX_TS_POSITION, 0, 0);
    gfx_depth_bias(l, 0);
}

/* @from 0x0251b4
   What is drawn from here on marks its pixels, and no pixel is drawn on twice. */
void WriteStencilBegin(GfxList *l)
{
    SetClearStencil(0);
    WriteClearCommands(GFX_CLEAR_STENCIL, l);
    gfx_enable(l, GFX_STENCIL_TEST);
    gfx_stencil_func(l, GFX_EQUAL, 0, 0xff);
    gfx_stencil_op(l, GFX_KEEP, GFX_KEEP, GFX_INVERT);
    gfx_ambient(l, 0xff000000);
    gfx_enable(l, GFX_BLEND);
}

/* @from 0x025264 */
void WriteStencilOff(GfxList *l)
{
    gfx_disable(l, GFX_STENCIL_TEST);
    gfx_tex_gen(l, GFX_TG_UV, GFX_TS_POSITION, 0, 0);
}

/* @from 0x025280 */
CModelHeader *GetModelFile(CModelHeader *h)
{
    return h;
}

/* @from 0x025288 */
void SetupPart(ModelPart *g)
{
    for (uint32_t i = 0; i < g->count; i++)
        SetupMesh(g->e[i].mesh);
}

/* @from 0x0252f0 */
void SetupMesh(ModelMesh *m)
{
    for (uint32_t i = 0; i < m->count; i++)
        SetupPrim(m->prim[i]);
}

/* @from 0x025364
   A texture that is not loaded leaves the primitive untextured. */
void SetupPrim(ModelPrim *p)
{
    for (int i = 0; i < 3; i++)
        p->texture[i] = p->textureId[i] ? FindTextureInfo(p->textureId[i]) : NULL;
}

/* The view matrix in the model's units: the axes scaled, the translation as it is. */
static Mat44 scaled_view(const CModel *m)
{
    Mat44 v = m->view;

    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            v.m[i][j] *= kViewScale;
    return v;
}

/* @from 0x025440
   Which way a bone's x axis points as seen from the eye: above 0 away from it. */
float BoneFacing(const float *bone)
{
    Vec3 axis = mat44_dir(&s_cullView, v3_make(bone[0], bone[1], bone[2]));
    Vec3 pos = mat44_point(&s_cullView, v3_make(bone[12], bone[13], bone[14]));

    return v3_dot(pos, axis);
}

/* @from 0x02546c
   The wheels and knuckles (bones 1 to 4 and 9 to 12); the wheels' bits stand for the bones 5 to 8 too. */
void CullBones(CModel *m)
{
    static const struct { uint8_t bone, right; uint16_t bits; } test[8] = {
        { 1, 0, 0x22 }, { 2, 1, 0x44 }, { 3, 0, 0x88 }, { 4, 1, 0x110 },
        { 9, 0, 0x200 }, { 10, 1, 0x400 }, { 11, 0, 0x800 }, { 12, 1, 0x1000 }
    };
    uint16_t culled = 0;

    s_cullView = scaled_view(m);
    for (int i = 0; i < 8; i++) {
        float f = BoneFacing(m->bone[test[i].bone].f);

        if (test[i].right ? 0.0f <= f : f <= 0.0f)
            culled |= test[i].bits;
    }
    m->culled = culled;
}

static void write_ambient(GfxList *l)
{
    gfx_color(l, s_material.ambient | s_material.alpha << 24);
}

static void write_material(GfxList *l)
{
    gfx_material(l, 0, s_material.ambient, s_material.diffuse, s_material.specular);
    write_ambient(l);
}

/* The two lights, turned into the model's space, and the camera. */
static void begin_part(GfxList *l, CModel *m)
{
    LoadTransform(&m->lightSpace);
    for (int i = 0; i < 2; i++) {
        if (m->lights >> i & 1) {
            Vec4 d;

            Vec3TransformDirection(&d, &m->lightDir[i]);
            gfx_light(l, i, GFX_LIGHT_DIRECTIONAL, GFX_LC_DIFFUSE_SPECULAR, &d.x);
            gfx_light_color(l, i, m->lightAmbient[i], m->lightDiffuse[i], m->lightSpecular[i]);
            gfx_enable(l, (GfxCap)(GFX_LIGHT0 + i));
        } else {
            gfx_disable(l, (GfxCap)(GFX_LIGHT0 + i));
        }
    }
    LoadTransform(&m->view);
    gfx_matrix(l, GFX_VIEW, m->view.f);
    CullBones(m);
}

/* A bone's world matrix, enlarged to the world's units. Bone 0 is the body, which lies where the model is. */
static void write_bone(GfxList *l, const CModel *m, unsigned bone)
{
    Mat44 w = bone ? m->bone[bone] : mat44_identity();

    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++)
            w.m[i][j] *= kViewScale;
    gfx_matrix(l, GFX_WORLD, w.f);
}

/* A bone's matrix for the environment picture, which takes the normal to a place in it. */
static void write_env_matrix(GfxList *l, const float t[6])
{
    const float m[16] = {
        t[0], t[1], 0.0f, 0.0f,
        t[2], t[3], 0.0f, 0.0f,
        t[4], t[5], 0.0f, 0.0f,
        0.5f, 0.5f, 1.0f, 1.0f
    };
    gfx_matrix(l, GFX_TEXMTX, m);
}

/* What the entries drawn so far have set. */
typedef struct PartState {
    unsigned lastBone, lastEnv;
} PartState;

static void write_env_mapping(GfxList *l, const CModel *m, const ModelPartEntry *e, PartState *s)
{
    gfx_tex_gen(l, GFX_TG_MATRIX, GFX_TS_NORMAL, 0, 0);
    if (e->bone != s->lastEnv) {
        s->lastEnv = e->bone;
        write_env_matrix(l, m->envMat[e->bone]);
    }
}

/* The environment picture over a mesh just drawn: added to it, unlit, in its own colour. */
static void render_env_pass(GfxList *l, const CModel *m, const ModelPartEntry *e, uint32_t level, PartState *s)
{
    uint32_t a = e->flags & MODEL_ENTRY_MATERIAL ? m->envAlpha : e->alpha;

    s_material.alpha = level * a / 255;
    s_material.ambient = m->envColour & 0xffffff;
    write_ambient(l);
    WriteTextureSelectCached(m->envTex, l);
    gfx_enable(l, GFX_TEXTURE);
    write_env_mapping(l, m, e, s);
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_ADD, GFX_F_2SRC_ALPHA, GFX_F_FIX, 0, 0xffffff);
    gfx_disable(l, GFX_LIGHTING);
    WritePrimListCallsUntextured(l, e->mesh);
}

/* One entry of a part. level is how opaque all of it is, 255 for fully. */
static void render_entry(GfxList *l, const CModel *m, const ModelPartEntry *e, uint32_t level, int env,
                         const void *instance, int pass, PartState *s)
{
    if ((e->flags & MODEL_ENTRY_CULLABLE) && (m->culled >> e->bone & 1))
        return;
    if (e->bone != s->lastBone) {
        s->lastBone = e->bone;
        gfx_object(l, instance, ModelObjectPart(pass, e->bone));
        write_bone(l, m, e->bone);
    }
    if (e->kind == 11) {
        s_material.alpha = level * (m->ownColour >> 24) / 255;
        s_material.ambient = m->ownColour & 0xffffff;
        write_ambient(l);
    } else {
        s_material.alpha = level * m->alpha[e->kind & 0xff] / 255;
        if (e->flags & MODEL_ENTRY_MATERIAL) {
            s_material.ambient = m->colour[0] & 0xffffff;
            s_material.diffuse = m->colour[1] & 0xffffff;
            s_material.specular = m->colour[3] & 0xffffff;
            write_material(l);
        } else {
            write_ambient(l);
        }
    }
    if (e->kind == MODEL_KIND_ENV_ONLY)
        write_env_mapping(l, m, e, s);
    else
        gfx_tex_gen(l, GFX_TG_UV, GFX_TS_POSITION, 0, 0);
    if (e->bone == 15 || e->bone == 16)
        gfx_depth_bias(l, rr_f2i(m->depthCentre - MODEL_DEPTH_CENTRE));
    WritePrimListCalls(l, e->mesh, m->texSet);
    if (env && e->kind == MODEL_KIND_ENV && m->envTex && m->envColour != 0)
        render_env_pass(l, m, e, level, s);
}

/* @from 0x025590 */
void RenderPart(CModel *m, ModelPart *part, const void *instance, int pass)
{
    GfxList *l = m->list;
    PartState s = { 0xffff, 0xffff };

    begin_part(l, m);
    for (uint32_t k = 0; k < part->count; k++)
        render_entry(l, m, &part->e[k], 255, 1, instance, pass, &s);
    gfx_object(l, NULL, 0);
}

/* @from 0x025eb8
   In two passes: the first draws the meshes at full strength without touching the colours, for the depth and
   the stencil; the second draws them with every alpha scaled by the fade, and the environment picture
   with them. */
void RenderPartFaded(CModel *m, ModelPart *part, int fade, const void *instance, int pass)
{
    GfxList *l = m->list;
    PartState s = { 0xffff, 0xffff };

    begin_part(l, m);
    for (int i = 0; i < 2; i++) {
        uint32_t level = i == 0 ? 255 : (uint32_t)fade;

        if (i == 0) {
            gfx_write_mask(l, 0xffffff);
            gfx_alpha_func(l, GFX_GEQUAL, 0xf8, 0xff);
        } else {
            gfx_write_mask(l, 0);
            gfx_alpha_func(l, GFX_GREATER, 0, 0xff);
        }
        for (uint32_t k = 0; k < part->count; k++)
            render_entry(l, m, &part->e[k], level, i, instance, pass, &s);
    }
    gfx_object(l, NULL, 0);
}

/* The state in a mesh's own list on the disc (part of 0x026898); what it does not set stays as it was. */
void WriteMeshState(GfxList *l, const ModelMesh *m)
{
    if (m->sets & MODEL_SETS_CULL)
        gfx_set(l, GFX_CULL, m->cull);
    if (m->sets & MODEL_SETS_BLEND)
        gfx_blend(l, GFX_OP_ADD, m->blendSrc, m->blendDst, 0, 0xffffff);
    if (m->sets & MODEL_SETS_LIGHTING)
        gfx_set(l, GFX_LIGHTING, m->lighting);
    if (m->sets & MODEL_SETS_DEPTHWRITE)
        gfx_depth_write(l, m->depthWrite);
    if (m->sets & MODEL_SETS_DEPTH)
        gfx_depth_bias(l, rr_f2i(m->depthCentre - MODEL_DEPTH_CENTRE));
    if (m->sets & MODEL_SETS_AMBIENT)
        s_material.ambient = m->ambient & 0xffffff;
    if (m->sets & MODEL_SETS_DIFFUSE)
        s_material.diffuse = m->diffuse & 0xffffff;
    if (m->sets & MODEL_SETS_SPECULAR)
        s_material.specular = m->specular & 0xffffff;
    if (m->sets & (MODEL_SETS_DIFFUSE | MODEL_SETS_SPECULAR))
        write_material(l);
    else if (m->sets & MODEL_SETS_AMBIENT)
        write_ambient(l);
}

/* @from 0x026898 */
void WritePrimListCalls(GfxList *l, const ModelMesh *m, int texSet)
{
    WriteMeshState(l, m);
    for (uint32_t i = 0; i < m->count; i++)
        WritePrimCall(l, m->prim[i], texSet);
}

/* @from 0x026948 */
void WritePrimCall(GfxList *l, const ModelPrim *prim, int texSet)
{
    if (prim->texture[texSet]) {
        WriteTextureSelectCached(prim->texture[texSet], l);
        gfx_enable(l, GFX_TEXTURE);
    } else {
        gfx_disable(l, GFX_TEXTURE);
    }
    WritePrimCommandCall(l, prim);
}

/* @from 0x0269e8
   All primitives with the texture selected before, without its alpha. */
void WritePrimListCallsUntextured(GfxList *l, const ModelMesh *m)
{
    gfx_tex_func(l, GFX_TF_MODULATE, 0);
    for (uint32_t i = 0; i < m->count; i++)
        WritePrimCommandCall(l, m->prim[i]);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
}

/* @from 0x026a6c
   A primitive's own list: how its texture is filtered and repeated, and its triangles. */
void WritePrimCommandCall(GfxList *l, const ModelPrim *prim)
{
    gfx_tex_filter(l, prim->filterMin, prim->filterMag);
    gfx_tex_wrap(l, prim->clampU, prim->clampV);
    for (int i = 0; i < prim->nstrips; i++)
        gfx_mesh(l, &prim->strip[i]);
}
