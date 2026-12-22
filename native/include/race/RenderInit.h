/* RenderInit.h: the drawing of the course from a CMapClip's list, and the setting up of models and
 * textures. */
#ifndef RACE_RENDERINIT_H
#define RACE_RENDERINIT_H

#include "race/CourseModel.h"
#include "race/MapClip.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

typedef struct CView CView;                 /* system/CameraView.h */
typedef struct TexFile TexFile;             /* system/TextureManager.h */

/* The state of the list being drawn. */
extern int32_t g_clipModelAmbientOn;        /* the object (water) takes the place's ambient colour */
extern GfxColor g_clipModelAmbient;
extern int32_t g_clipModelSparkState;       /* it is drawn as the fireworks are */
/* As the reflection's pair: the sky goes with the eye, the rest stands still. */
extern Mat43 g_clipEyeWorldMatrix RR_DATA(0x1d4c9c);
extern Mat43 g_clipFixedWorldMatrix RR_DATA(0x1d4ccc);

/* mirrored: the picture is mirrored; resume: cmd is the far part, whose near part was drawn before. */
void DrawClipList(CMapClip *self, const int16_t *cmd, GfxList *l, CView *v, int32_t mirrored,
                  int32_t resume);
void FinishClipList(CMapClip *self);        /* nothing, as the next two */
void RenderNothing1(void *self);
void RenderNothing2(void *self);
/* Finds the textures of a model and sorts its meshes into texture groups. */
void InitModel(CourseModel *model);
/* area -1: the texture memory that a course keeps to itself. */
void InitTexture(TexFile *file, int32_t unused, int32_t area);
void FreeModel(CourseModel *model);
void FreeTexture(TexFile *file);
/* Draws what is queued in a model's texture groups; the queue holds any number (system/TextureGroup.h). */
void DrawTextureGroups(CTexGroupTable *tg, CView *view, GfxList *l);
/* Draws a mesh, whole (race/PolygonClip.h). reflect: as water, with the reflection seen from the eye. */
void DrawQueuedObject(CourseMesh *obj, CView *view, int32_t reflect, GfxList *l);

#endif
