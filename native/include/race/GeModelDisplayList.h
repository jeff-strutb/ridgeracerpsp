/* GeModelDisplayList.h: the drawing of the course objects that events place (race/EventJob.h). */
#ifndef RACE_GEMODELDISPLAYLIST_H
#define RACE_GEMODELDISPLAYLIST_H

#include "race/CourseModel.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

/* The texture and the group drawn last, so that they are not set again (race/GeStateReset.h). */
extern CInfo *g_lastMeshTexture;
extern CourseMeshGroup *g_lastMaterialGroup;
#define MESH_TEXTURE_UNKNOWN ((CInfo *)(intptr_t)-1)    /* none set yet: no mesh has this one */
extern Mat44 g_scaledWorldMatrix;

/* Sets an object's world matrix; flags are the object's (COURSE_OBJ_FOG, COURSE_OBJ_SCALED). */
void WriteWorldMatrix(const Mat44 *m, GfxList *l, uint32_t flags);
void WritePartListEnd(GfxList *l);          /* ambient light white and opaque, dither on */
/* Draws course object idx at a matrix. color: the ambient light, which tints it, and in the top byte
   how opaque it is. */
void WriteModelListAtMatrix(int32_t idx, const Mat44 *mat, GfxList *l, GfxColor color);
/* The same with a texture shift of the caller's in place of the groups' own. */
void WriteModelListAtScreenPoint(int32_t idx, const Mat44 *mat, GfxList *l, GfxColor color, float u,
                                 float v);
/* The same with the fourth light on and white materials. */
void WriteModelListFromMatrixFloats(int32_t idx, const Mat44 *mat, GfxList *l, GfxColor color);

#endif
