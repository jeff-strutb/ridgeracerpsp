/* PolygonClip.h: the pushing of the reflected scenery away from the camera.
 *
 * The original also cut the course's triangle strips at the sides of the view here, because its graphics
 * chip drops a triangle that reaches too far past the screen. The renderers have no such limit, and the
 * pictures between two ticks are seen from places where a cut made for either tick would show, so meshes
 * are always drawn whole. */
#ifndef RACE_POLYGONCLIP_H
#define RACE_POLYGONCLIP_H

#include "race/CourseModel.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

extern Vec4 g_pushOrigin;
extern Vec4 g_pushDirection;
extern float g_pushScale;

void SetPushOrigin(const Vec4 *v);
void SetPushDirection(const Vec4 *v);
void SetPushScale(float s);                 /* the reflection's is MapReflect.textureClipPush */

/* Draws a mesh with its own state and with every vertex pushed away from the camera: along the push
   direction by its distance times the scale. mode: 1 for a mesh that goes with the eye, whose camera is
   the origin. */
void PushStripsFromCamera(int32_t mode, const CourseMesh *mesh, GfxList *l);

#endif
