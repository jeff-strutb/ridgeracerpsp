/* CourseModel.h: the models of a course, one per object of its map (CourseEvents.objects), and how
 * they are drawn.
 *
 * On the disc a model is a package of ready-made GE command lists (DiscCourseModel in
 * race/CourseFiles.h). Here the lists' content is spelled out: a group's state, a mesh's state and
 * the triangles.
 */
#ifndef RACE_COURSEMODEL_H
#define RACE_COURSEMODEL_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CInfo CInfo;             /* a loaded texture, system/TextureManager.h */
typedef struct CTexGroupTable CTexGroupTable;   /* system/TextureGroup.h */
typedef struct TexBucket TexBucket;

typedef enum CourseTexAnimKind {
    COURSE_TEX_SCROLL = 1,      /* moves with the course's frame counter */
    COURSE_TEX_TURN = 2,        /* a turn (u, radians) for the reflection; the texture itself stays */
    COURSE_TEX_ENV = 3          /* environment mapped */
} CourseTexAnimKind;

/* How a group's texture is placed. */
typedef struct CourseTexAnim {
    uint32_t kind;
    float u, v;                 /* the shift per frame */
    float periodU, periodV;     /* the frames between two steps of the shift */
} CourseTexAnim;
RR_SIZE32(CourseTexAnim, 0x14);

/* The state a group's meshes share. */
typedef struct CourseGroupState {
    uint8_t cull;               /* back faces are not drawn */
    uint8_t blend;
    uint8_t blendSrc, blendDst; /* GFX_F_*; the fixed colours are the drawing code's */
    uint8_t depthWrite;
    uint8_t light[3];           /* which of the three lights shine on it */
    float depthCentre;          /* the viewport's depth centre, 32767 for most: small steps put road
                                   marks and signs in front of what they lie on */
    uint8_t vertexColour;       /* GFX_CM_*: the material colours taken from the vertices */
    uint8_t hasSpecular;
    GfxColor ambient;           /* the ambient light (gfx_ambient): white, or black for lit groups */
    GfxColor specular;
    float specularPower;
} CourseGroupState;

/* A strip of a mesh: what is culled or clipped on its own. */
typedef struct CourseStrip {
    Vec4 sphere;                /* its centre and radius */
    GfxMesh mesh;
} CourseStrip;

enum { COURSE_MESH_SOFT_EDGE = 1 };     /* drawn a second time, without depth writes and with the
                                           alpha test let through, for the soft edges of cut-outs */

typedef struct CourseMesh {
    uint32_t textureId;         /* the texture's number, 0 for none */
    CInfo *texture;             /* found by InitModel */
    float lodBias;
    TexBucket *bucket;          /* where its draws are queued; set by InitModel */
    uint16_t nstrips;
    uint16_t flags;
    uint8_t filterMin, filterMag;           /* GFX_NEAREST ... */
    uint8_t clampU, clampV;
    uint8_t alphaFunc, alphaRef, alphaMask; /* the alpha test; for blended meshes too */
    Vec4 sphere;                /* centre and radius */
    Vec4 axis[3];               /* its box: three edges, */
    Vec4 centre;                /* and the middle */
    CourseStrip *strip;
    GfxMesh mesh;               /* all strips together */
} CourseMesh;

typedef struct CourseMeshGroup {
    CourseGroupState state;
    CourseTexAnim *anim;        /* NULL: the texture lies still */
    int32_t group;              /* the texture group it is drawn in */
    uint32_t nmeshes;
    CourseMesh **mesh;
} CourseMeshGroup;

/* A piece: what is drawn or left out as one, by the sphere of the same number in the object. */
typedef struct CoursePiece {
    uint32_t ngroups;
    CourseMeshGroup **group;
} CoursePiece;

typedef struct CourseModel {
    CTexGroupTable *table;      /* the draws of the frame, sorted by texture; made by InitModel */
    uint32_t npieces;
    CoursePiece **piece;
} CourseModel;

/* The Model file: a model per object of the course map, in the same order. */
typedef struct CourseModelPack {
    int32_t count;
    CourseModel **model;
    const char **name;          /* NULL: the file has no names */
} CourseModelPack;

#endif
