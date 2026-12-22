/* Model.h: the car model: its file, an instance of it with its bones, colours and lights, and how
 * its parts are drawn.
 *
 * On the disc the file ("Mdl") holds ready-made command lists (DiscModel in system/DiscFiles.h).
 * The converter spells them out: each mesh's state, and its primitives as triangle strips.
 *
 * Pictures between two ticks: a model moves smoothly when the drawing layer knows it again
 * (gfx_object). Whoever draws it says which one it is, and RenderPart names each bone of it. */
#ifndef SYSTEM_MODEL_H
#define SYSTEM_MODEL_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"
#include "system/TextureManager.h"      /* CInfo */

enum { MODEL_PARTS = 8, MODEL_BONES = 17 };

/* ---- the file (root of RR_KIND_MODEL) ---- */

/* The strips of a mesh that share a texture: one texture per texture set. */
typedef struct ModelPrim {
    uint32_t textureId[3];              /* 0 none */
    CInfo *texture[3];                  /* found by SetupPrim, NULL: drawn untextured */
    uint8_t filterMin, filterMag;       /* GFX_NEAREST ... */
    uint8_t clampU, clampV;
    int32_t nstrips;                    /* the converter joins them: 1, or 0 for an empty one */
    GfxMesh *strip;                     /* indexed triangles, in the model's order */
} ModelPrim;

/* Which of the state below a mesh sets; what it does not set stays as it was. */
enum {
    MODEL_SETS_CULL = 1, MODEL_SETS_BLEND = 2, MODEL_SETS_LIGHTING = 4, MODEL_SETS_DEPTHWRITE = 8,
    MODEL_SETS_AMBIENT = 16, MODEL_SETS_DIFFUSE = 32, MODEL_SETS_SPECULAR = 64, MODEL_SETS_DEPTH = 128
};
typedef struct ModelMesh {
    uint8_t sets;                       /* MODEL_SETS_* */
    uint8_t cull;
    uint8_t lighting;
    uint8_t depthWrite;
    uint8_t blendSrc, blendDst;         /* GFX_F_*; GFX_F_FIX with the colours of WriteRenderState */
    GfxColor ambient, diffuse, specular;        /* the material's; rgb only */
    float depthCentre;                  /* the viewport's depth centre, 32767 for most: small steps put
                                           glass and signs in front of what they lie on */
    uint32_t count;
    ModelPrim **prim;
} ModelMesh;

/* What a part's entry is drawn as. Below 256 it is the index of its alpha in CModel.alpha; 11 has a
   colour of its own (CModel.trail). */
enum { MODEL_KIND_ENV = 256,            /* then drawn once more with the environment picture */
       MODEL_KIND_ENV_ONLY = 512 };
enum { MODEL_ENTRY_MATERIAL = 1,        /* takes the model's colours */
       MODEL_ENTRY_CULLABLE = 2 };      /* left out when its bone faces away */
typedef struct ModelPartEntry {
    uint16_t bone;
    uint16_t kind;
    ModelMesh *mesh;
    uint8_t flags;                      /* MODEL_ENTRY_* */
    uint8_t alpha;                      /* of the environment picture, without MODEL_ENTRY_MATERIAL */
    int16_t unk_a;
} ModelPartEntry;
typedef struct ModelPart {
    uint32_t count;
    ModelPartEntry *e;
} ModelPart;

/* The two ends of a lamp of the light trails (race/CarLights). The disc's bytes. */
typedef struct LampDesc {
    int32_t lamp;
    float a[3];
    GfxColor colourA;
    float b[3];
    GfxColor colourB;
} LampDesc;
RR_SIZE32(LampDesc, 0x24);
typedef struct LampSet {
    uint32_t count;
    LampDesc lamp[];
} LampSet;

/* The file. Lengths are in model units; race/CarModel scales them. */
typedef struct CModelHeader {
    uint8_t done;                       /* set up */
    int16_t angle;                      /* how far the pop-up lights open, degrees */
    ModelPart *part[MODEL_PARTS];       /* NULL: it has none */
    const LampSet *lamps;               /* NULL: none */
    float wheelbase;
    float frontTrack, frontRadius, unread56;
    float rearTrack, rearRadius, unread68;
    float axle[3], knuckle[3];
    Vec4 pipe[2];                       /* the exhaust pipes; w: half the flame's width, half its height */
    float light[3];
    float flareWidth;
    uint8_t flareColour[3];
    uint8_t npipes;
    uint8_t colour[3][4];               /* the body colour of each colour set */
    uint32_t colour2[3];
    uint8_t envAlpha[3];
    int8_t flags;
} CModelHeader;

/* ---- an instance ---- */
/* Its layout is the original's: CCarModel (race/CarModel) begins with one. */
typedef struct CModel {
    CModelHeader *data;
    GfxList *list;                      /* where it is drawn: set before DrawPart */
    int32_t texSet;                     /* 0..2: the colour set */
    CInfo *envTex;                      /* the environment picture, NULL: none */
    Mat44 view;
    Mat44 lightSpace;                   /* the world matrix's inverse */
    Mat44 bone[MODEL_BONES];
    float envMat[15][6];                /* per bone, for the environment picture: 2 x 3 */
    uint8_t alpha[12];                  /* per kind of entry */
    GfxColor colour[4];                 /* the paint's ambient, diffuse, specular, and the specular as
                                           SetModelTint (race/ModelTint.h) leaves it */
    uint8_t envAlpha;
    GfxColor ownColour;                 /* of the entries of kind 11, alpha included */
    float depthCentre;                  /* for the bones 15 and 16: MODEL_DEPTH_CENTRE at first */
    GfxColor envColour;                 /* 0: no environment picture */
    int32_t unk_664[3];
    Vec4 lightDir[2];
    GfxColor lightAmbient[2], lightDiffuse[2], lightSpecular[2];
    uint16_t culled;                    /* a bit per bone facing away */
    int8_t lights;                      /* how many are on */
} CModel;
RR_SIZE32(CModel, 0x6b0);
RR_OFF32(CModel, view, 0x10);
RR_OFF32(CModel, bone, 0x90);
RR_OFF32(CModel, alpha, 0x638);
RR_OFF32(CModel, lightDir, 0x670);
RR_OFF32(CModel, culled, 0x6a8);

#define MODEL_DEPTH_CENTRE  32767.0f    /* the screen's own */

int  SetupModel(CModel *m);             /* the first time finds the textures; 0: it has no file */
void WriteRenderState(GfxList *l);      /* the state all parts share */
/* A model is in metres / 4096. The original makes that up in the view matrix; here the bones' world matrices
   take the 4096, so that the camera stays the same for everything it looks at. After a part the view is
   the model's own (CModel.view), unscaled, and the world matrix is the last bone's. */
/* Draw one part. instance tells this model from all others and is the same every tick: the car's record,
   not a CModel that is made anew or copied. pass tells its drawings in one tick apart, 0..255: the
   player's view, the mirror, a reflection, a shadow. When the car jumps (put back on the course, a
   new race), its owner calls gfx_object_cut(instance). */
void DrawPart(CModel *m, int part, const void *instance, int pass);
void DrawPartFaded(CModel *m, int part, int fade, const void *instance, int pass);     /* fade 0..255 */
/* The part for gfx_object: the bone. Not the model's part: the parts are also its levels of detail,
   and a change of detail must not break the motion. All that hangs on a bone has its matrix. */
static inline int ModelObjectPart(int pass, int bone) { return pass << 8 | bone; }
enum { MODEL_PASS_VIEW = 0, MODEL_PASS_MIRROR = 1, MODEL_PASS_REFLECTION = 2, MODEL_PASS_SHADOW = 3 };
/* The stencil keeps the car's own shadows and flares off the car. */
void WriteStencilEnd(GfxList *l);
void WriteStencilBegin(GfxList *l);
void WriteStencilOff(GfxList *l);

CModelHeader *GetModelFile(CModelHeader *h);
void SetupPart(ModelPart *g);
void SetupMesh(ModelMesh *m);
void SetupPrim(ModelPrim *p);
float BoneFacing(const float *bone);
/* Marks the bones that face away from the eye, from their matrices in view space (BoneFacing). That test
   does not depend on the lens. Whether the car is in the picture at all is its owner's test, and is made
   with the opened view (CView_InSphere). */
void CullBones(CModel *m);
void RenderPart(CModel *m, ModelPart *part, const void *instance, int pass);
void RenderPartFaded(CModel *m, ModelPart *part, int fade, const void *instance, int pass);
void WriteMeshState(GfxList *l, const ModelMesh *m);    /* the state in the mesh's own list */
void WritePrimListCalls(GfxList *l, const ModelMesh *m, int texSet);
void WritePrimCall(GfxList *l, const ModelPrim *prim, int texSet);
void WritePrimListCallsUntextured(GfxList *l, const ModelMesh *m);
void WritePrimCommandCall(GfxList *l, const ModelPrim *prim);

#endif
