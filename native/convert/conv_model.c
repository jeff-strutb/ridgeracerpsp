/* conv_model.c: the models. The course's (Model, a pack of .RMO files: race/CourseFiles.h) become the
   records of race/CourseModel.h, the cars' (Mdl, .RCO files) those of system/Model.h: their command
   lists turn into states and meshes. */
#include "conv.h"
#include "race/CourseFiles.h"
#include "race/CourseModel.h"
#include "system/Model.h"

#include <stddef.h>

/* An array of n offsets at offset in the file. */
static uint32_t offset_at(RrConv *c, const RrcFile *in, uint32_t offset, uint32_t i)
{
    return rrc_u32(conv_at(c, in, offset + (uint64_t)i * 4, 4));
}

/* The state all of a group's meshes share. */
static void group_state(RrConv *c, const RrcFile *in, uint32_t offset, CourseGroupState *out)
{
    enum { ALWAYS = GE_SET_LIGHTING | GE_SET_CLIP_PLANES | GE_SET_CULL | GE_SET_BLEND | GE_SET_DEPTH_WRITE
                  | GE_SET_DEPTH_CENTER | GE_SET_COLOR_MATERIAL | GE_SET_SCENE_AMBIENT | GE_SET_LIGHTS,
           SOMETIMES = GE_SET_BLEND_FUNC | GE_SET_SPECULAR | GE_SET_SPECULAR_POWER };
    GeList g;
    GeState *s = &g.state;

    ge_read(c, in, offset, offset, &g);
    if (g.nprims || (s->set & ALWAYS) != ALWAYS || (s->set & ~(uint32_t)(ALWAYS | SOMETIMES)))
        rrc_fail(c, "a group sets the state 0x%x", s->set);
    if (!s->lighting || !s->clip_planes || s->lights_set != 7)
        rrc_fail(c, "a group without light or clipping");
    if (s->blend && !(s->set & GE_SET_BLEND_FUNC))
        rrc_fail(c, "a group blends without saying how");
    if ((s->set & GE_SET_BLEND_FUNC) && s->blend_op != GFX_OP_ADD)
        rrc_fail(c, "a group blends with operation %d", s->blend_op);
    out->cull = s->cull;
    out->blend = s->blend;
    out->blendSrc = s->set & GE_SET_BLEND_FUNC ? s->blend_src : GFX_F_SRC_ALPHA;
    out->blendDst = s->set & GE_SET_BLEND_FUNC ? s->blend_dst : GFX_F_ONE_MINUS_SRC_ALPHA;
    out->depthWrite = s->depth_write;
    for (int i = 0; i < 3; i++)
        out->light[i] = s->lights >> i & 1;
    out->depthCentre = s->depth_center;
    out->vertexColour = s->color_material;
    out->hasSpecular = (s->set & GE_SET_SPECULAR) != 0;
    out->ambient = s->scene_ambient | 0xff000000u;
    out->specular = s->specular | 0xff000000u;
    out->specularPower = s->specular_power;
    ge_free(&g);
}

/* The strips of a mesh one by one. Each draws a part of the whole mesh's vertices; all take their
   indices from one table, the triangles of a strip that starts at vertex 0. */
static CourseStrip *strips(RrConv *c, const uint8_t *spheres, const GeList *g, const GfxMesh *whole,
                           const uint16_t *table)
{
    CourseStrip *out = RRC_ARRAY(c, CourseStrip, g->nprims);
    for (uint32_t i = 0; i < g->nprims; i++) {
        const GePrim *p = &g->prims[i];
        GfxMesh *m = &out[i].mesh;
        memcpy(&out[i].sphere, spheres + i * 16, 16);
        m->prim = GFX_TRIANGLES;
        m->vflags = whole->vflags;
        m->nvtx = p->count;
        m->nidx = p->count > 2 ? (p->count - 2) * 3 : 0;
        for (int k = 0; k < 3; k++) {
            m->bbmin[k] = p->count ? (&g->vtx[p->first].x)[k] : 0.0f;
            m->bbmax[k] = m->bbmin[k];
        }
        for (uint32_t v = p->first; v < p->first + p->count; v++)
            for (int k = 0; k < 3; k++) {
                float f = (&g->vtx[v].x)[k];
                if (f < m->bbmin[k])
                    m->bbmin[k] = f;
                if (f > m->bbmax[k])
                    m->bbmax[k] = f;
            }
        if (p->count)
            RRC_SET(c, m->vtx, whole->vtx + p->first);
        if (m->nidx)
            RRC_SET(c, m->idx, table);
    }
    return out;
}

enum { STRIP_MAX = 1024 };      /* the disc's longest strip has 76 vertices */

static CourseMesh *course_mesh(RrConv *c, const RrcFile *in, uint32_t offset, const uint16_t *table)
{
    enum { STATE = GE_SET_FILTER | GE_SET_WRAP | GE_SET_ALPHA_FUNC };
    CourseMesh *m = RRC_NEW(c, CourseMesh);
    DiscCourseMesh d;
    const uint8_t *spheres;
    GeList g;

    memcpy(&d, conv_at(c, in, offset, sizeof d), sizeof d);
    spheres = conv_at(c, in, (uint64_t)offset + sizeof d, (uint64_t)d.nstrips * 16);
    ge_read(c, in, offset + (uint32_t)sizeof d + d.nstrips * 16u, offset, &g);
    if (g.nprims != d.nstrips || g.state.set != STATE)
        rrc_fail(c, "a mesh of %d strips has %u, state 0x%x", d.nstrips, g.nprims, g.state.set);
    for (uint32_t i = 0; i < g.nprims; i++)
        if (g.prims[i].prim != GFX_TRIANGLE_STRIP || g.nidx || g.prims[i].count > STRIP_MAX)
            rrc_fail(c, "a mesh that is not made of strips");
    m->textureId = d.texture;
    m->lodBias = d.lodBias;
    m->nstrips = d.nstrips;
    m->flags = d.flags;
    m->filterMin = g.state.min_filter;
    m->filterMag = g.state.mag_filter;
    m->clampU = g.state.clamp_u;
    m->clampV = g.state.clamp_v;
    m->alphaFunc = g.state.alpha_func;
    m->alphaRef = g.state.alpha_ref;
    m->alphaMask = g.state.alpha_mask;
    memcpy(&m->sphere, d.sphere, 16);
    memcpy(m->axis, d.box, 48);
    memcpy(&m->centre, d.box[3], 16);
    ge_mesh(c, &g, &m->mesh);
    RRC_SET(c, m->strip, strips(c, spheres, &g, &m->mesh, table));
    ge_free(&g);
    return m;
}

static CourseMeshGroup *mesh_group(RrConv *c, const RrcFile *in, uint32_t offset, const uint16_t *table)
{
    CourseMeshGroup *g = RRC_NEW(c, CourseMeshGroup);
    DiscCourseGroupMesh d;

    memcpy(&d, conv_at(c, in, offset, sizeof d), sizeof d);
    group_state(c, in, offset + d.state, &g->state);
    if (d.anim) {
        CourseTexAnim *a = RRC_NEW(c, CourseTexAnim);
        DiscCourseTexAnim t;
        memcpy(&t, conv_at(c, in, (uint64_t)offset + d.anim, sizeof t), sizeof t);
        if (t.type < COURSE_TEX_SCROLL || t.type > COURSE_TEX_ENV)
            rrc_fail(c, "a texture is placed in way %u", t.type);
        a->kind = t.type;
        a->u = t.u;
        a->v = t.v;
        a->periodU = t.periodU;
        a->periodV = t.periodV;
        if (t.type == COURSE_TEX_SCROLL) {      /* the game's ScaleTexAnim */
            a->u /= 60.0f;
            a->v /= 60.0f;
        }
        RRC_SET(c, g->anim, a);
    }
    g->group = d.group;
    g->nmeshes = d.nmeshes;
    conv_at(c, in, (uint64_t)offset + sizeof d, (uint64_t)d.nmeshes * 4);
    RRC_SET(c, g->mesh, RRC_ARRAY(c, CourseMesh *, d.nmeshes));
    for (uint32_t i = 0; i < d.nmeshes; i++)
        RRC_SET(c, g->mesh[i],
                course_mesh(c, in, offset + offset_at(c, in, offset + (uint32_t)sizeof d, i), table));
    return g;
}

static CourseModel *course_model(RrConv *c, const RrcFile *in, const uint16_t *table)
{
    CourseModel *m = RRC_NEW(c, CourseModel);
    DiscCourseModel d;

    memcpy(&d, conv_at(c, in, 0, sizeof d), sizeof d);
    m->npieces = d.npieces;
    RRC_SET(c, m->piece, RRC_ARRAY(c, CoursePiece *, d.npieces));
    for (uint32_t i = 0; i < d.npieces; i++) {
        uint32_t at = offset_at(c, in, sizeof d, i), n = rrc_u32(conv_at(c, in, at, 4));
        CoursePiece *p = RRC_NEW(c, CoursePiece);
        RRC_SET(c, m->piece[i], p);
        p->ngroups = n;
        conv_at(c, in, (uint64_t)at + 4, (uint64_t)n * 4);
        RRC_SET(c, p->group, RRC_ARRAY(c, CourseMeshGroup *, n));
        for (uint32_t k = 0; k < n; k++)
            RRC_SET(c, p->group[k], mesh_group(c, in, at + offset_at(c, in, at + 4, k), table));
    }
    return m;
}

void *rrc_conv_course_model(RrConv *c, const RrcFile *in)
{
    CourseModelPack *f = RRC_NEW(c, CourseModelPack);
    int n = conv_pack_count(c, in);
    uint16_t *table = RRC_ARRAY(c, uint16_t, (STRIP_MAX - 2) * 3);

    for (uint32_t i = 0; i < STRIP_MAX - 2; i++) {
        table[i * 3] = (uint16_t)(i + (i & 1));
        table[i * 3 + 1] = (uint16_t)(i + 1 - (i & 1));
        table[i * 3 + 2] = (uint16_t)(i + 2);
    }
    f->count = n;
    RRC_SET(c, f->model, RRC_ARRAY(c, CourseModel *, n));
    if (n && conv_pack_name(c, in, 0)[0])
        RRC_SET(c, f->name, RRC_ARRAY(c, const char *, n));
    for (int i = 0; i < n; i++) {
        RrcFile e = conv_pack_entry(c, in, i);
        if (e.size)
            RRC_SET(c, f->model[i], course_model(c, &e, table));
        if (f->name)
            RRC_SET(c, f->name[i], rrc_strdup(c, conv_pack_name(c, in, i)));
    }
    return f;
}

/* ---- cars ---- */

_Static_assert(offsetof(CModelHeader, flags) - offsetof(CModelHeader, wheelbase)
               == offsetof(DiscModel, flags) - offsetof(DiscModel, wheelbase),
               "the numbers of the car model are the disc's");

static ModelPrim *car_prim(RrConv *c, const RrcFile *in, uint32_t offset)
{
    ModelPrim *p = RRC_NEW(c, ModelPrim);
    DiscModelPrim d;
    GeList g;

    memcpy(&d, conv_at(c, in, offset, sizeof d), sizeof d);
    memcpy(p->textureId, d.texture, sizeof p->textureId);
    ge_read(c, in, offset + (uint32_t)sizeof d, offset, &g);
    if (g.state.set != (GE_SET_FILTER | GE_SET_WRAP))
        rrc_fail(c, "a car's strips set the state 0x%x", g.state.set);
    p->filterMin = g.state.min_filter;
    p->filterMag = g.state.mag_filter;
    p->clampU = g.state.clamp_u;
    p->clampV = g.state.clamp_v;
    if (g.nprims) {
        p->nstrips = 1;
        RRC_SET(c, p->strip, RRC_NEW(c, GfxMesh));
        ge_mesh(c, &g, p->strip);
    }
    ge_free(&g);
    return p;
}

static ModelMesh *car_mesh(RrConv *c, const RrcFile *in, uint32_t offset)
{
    static const struct { uint32_t ge; uint8_t sets; } known[] = {
        { GE_SET_CULL, MODEL_SETS_CULL }, { GE_SET_BLEND_FUNC, MODEL_SETS_BLEND },
        { GE_SET_LIGHTING, MODEL_SETS_LIGHTING }, { GE_SET_DEPTH_WRITE, MODEL_SETS_DEPTHWRITE },
        { GE_SET_AMBIENT, MODEL_SETS_AMBIENT }, { GE_SET_DIFFUSE, MODEL_SETS_DIFFUSE },
        { GE_SET_SPECULAR, MODEL_SETS_SPECULAR }, { GE_SET_DEPTH_CENTER, MODEL_SETS_DEPTH },
    };
    ModelMesh *m = RRC_NEW(c, ModelMesh);
    DiscModelMesh d;
    uint32_t left;
    GeList g;
    GeState *s = &g.state;

    memcpy(&d, conv_at(c, in, offset, sizeof d), sizeof d);
    ge_read(c, in, offset + d.stateCmd, offset, &g);
    left = s->set;
    for (size_t i = 0; i < RR_COUNT(known); i++)
        if (left & known[i].ge) {
            m->sets |= known[i].sets;
            left &= ~known[i].ge;
        }
    if (left || g.nprims || ((s->set & GE_SET_BLEND_FUNC) && s->blend_op != GFX_OP_ADD))
        rrc_fail(c, "a car's mesh sets the state 0x%x", s->set);
    m->cull = s->cull;
    m->lighting = s->lighting;
    m->depthWrite = s->depth_write;
    m->blendSrc = s->blend_src;
    m->blendDst = s->blend_dst;
    m->ambient = s->ambient;
    m->diffuse = s->diffuse;
    m->specular = s->specular;
    m->depthCentre = s->set & GE_SET_DEPTH_CENTER ? s->depth_center : 32767.0f;
    ge_free(&g);

    m->count = d.count;
    conv_at(c, in, (uint64_t)offset + sizeof d, (uint64_t)m->count * 4);
    RRC_SET(c, m->prim, RRC_ARRAY(c, ModelPrim *, m->count));
    for (uint32_t i = 0; i < m->count; i++)
        RRC_SET(c, m->prim[i], car_prim(c, in, offset + offset_at(c, in, offset + (uint32_t)sizeof d, i)));
    return m;
}

static ModelPart *car_part(RrConv *c, const RrcFile *in, uint32_t offset)
{
    ModelPart *p = RRC_NEW(c, ModelPart);

    p->count = rrc_u32(conv_at(c, in, offset, 4));
    conv_at(c, in, (uint64_t)offset + 4, (uint64_t)p->count * sizeof(DiscModelEntry));
    RRC_SET(c, p->e, RRC_ARRAY(c, ModelPartEntry, p->count));
    for (uint32_t i = 0; i < p->count; i++) {
        ModelPartEntry *e = &p->e[i];
        DiscModelEntry d;
        memcpy(&d, in->data + offset + 4 + i * sizeof d, sizeof d);
        e->bone = d.bone;
        e->kind = d.kind;
        e->flags = d.flags;
        e->alpha = d.alpha;
        e->unk_a = d.unk_a;
        if (d.bone >= MODEL_BONES)
            rrc_fail(c, "a mesh hangs from bone %d", d.bone);
        RRC_SET(c, e->mesh, car_mesh(c, in, offset + d.mesh));
    }
    return p;
}

void *rrc_conv_model(RrConv *c, const RrcFile *in)
{
    CModelHeader *h = RRC_NEW(c, CModelHeader);
    DiscModel d;

    memcpy(&d, conv_at(c, in, 0, sizeof d), sizeof d);
    h->angle = d.angle;
    memcpy(&h->wheelbase, &d.wheelbase, sizeof d - offsetof(DiscModel, wheelbase));
    for (int i = 0; i < MODEL_PARTS; i++)
        if (d.part[i])
            RRC_SET(c, h->part[i], car_part(c, in, d.part[i]));
    if (d.lamps) {
        uint64_t n = rrc_u32(conv_at(c, in, d.lamps, 4));
        const uint8_t *p = conv_at(c, in, d.lamps, 4 + n * sizeof(LampDesc));
        RRC_SET(c, h->lamps, rrc_memdup(c, p, (size_t)(4 + n * sizeof(LampDesc)), 16));
    }
    return h;
}
