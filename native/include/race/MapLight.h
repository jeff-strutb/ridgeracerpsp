/* MapLight.h: MapLight, the light on the cars: the coloured light and shadow polygons on the course,
 * and the sun. Also the mapping of the scenery's reflection. */
#ifndef RACE_MAPLIGHT_H
#define RACE_MAPLIGHT_H

#include "race/CourseModel.h"
#include "race/PolyTree.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

/* A light polygon: a parallelogram seen from above, a colour at three of its corners. */
typedef struct ShadowPoly {
    uint32_t flags;
    float x, y, z;
    float e1x, e1z;             /* its edges */
    float e2x, e2z;
    uint8_t col[3][4];
} ShadowPoly;
RR_SIZE32(ShadowPoly, 0x2c);

typedef struct MapLight {
    PolyTree shadowSet;         /* the shadow polygons (LightPoint; no course has any) */
    PolyTree lightSet;          /* the light polygons (ShadePoly) */
    int8_t hasShadow;
    int8_t hasLight;
    GfxColor colours[6];        /* what the car's lights are set to */
    GfxColor shadowColour;
    Vec4 diffDir;
    Vec4 up;
    Vec4 shadowDir;
    int32_t activeLights;
} MapLight;

extern MapLight g_mapLight;
extern Vec4 g_reflectEye;                   /* the camera the reflection is worked out for */
extern float g_reflectTurn;                 /* its turn, in full turns */
extern const Vec4 kReflectMapConstants RR_DATA(0x1d1a80);       /* 0, 0.5, 1, 2 */

void SetReflectionTurn(float angle);
void SetReflectionEye(const Vec4 *eye);
/* A mesh's vertices for this frame, with texture coordinates that show the reflection seen from the eye;
   as many as the mesh has, for its own indices. */
GfxVtx *WriteReflectedMesh(const GfxMesh *src);

void LoadLightPolygons(MapLight *l, const PolyTreeFile *light, const PolyTreeFile *shadow);
Vec4 *LightAtPoint(MapLight *l, Vec4 *out, const Vec4 *pos, int32_t root);  /* root: which tree, PolyTreeGather */
GfxColor PackColour3(const Vec4 *c);        /* 0..1 to bytes */
GfxColor PackColour4(const Vec4 *c);
/* Works out colours, directions and lights in use for a car at a place; dir: the distance along the
   course. */
void LightCar(MapLight *l, const Vec4 *pos, int32_t root, float dir);

#endif
