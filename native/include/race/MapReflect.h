/* MapReflect.h: MapReflect, the reflection of the scenery on the cars: its settings, the ring that fades
 * it out at the edge, and its drawing into a texture; also the settings of the back mirror. */
#ifndef RACE_MAPREFLECT_H
#define RACE_MAPREFLECT_H

#include "race/MapClip.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "system/DataBase.h"

typedef struct MapReflect {
    DbRow scenery;              /* the course whose scenery is reflected: a row of the database */
    int32_t drawMirrored;       /* the course is drawn mirrored, so faces turn the other way */
    int32_t w, h;               /* the back mirror's picture: its shape does not follow the window, */
    int32_t y;                  /* its place, */
    float pitch;                /* and its view */
    float nearDistance, farDistance;
    float fov;
    float lift;                 /* how far its eye is raised, metres */
    float aspect;
    int32_t depth;
    int32_t setAtStart52, setAtStart56;
    int32_t maskMode;
    float textureFov;           /* the reflection's view: into a square texture, so never opened by rr_view */
    float textureNear, textureFar;
    float textureClipPush;
    float textureScale;
    int32_t ringAlpha;
    float ringInnerRadius;
    int32_t drawRing;
    float setAtStart96;
    float viewDistance;         /* thousands; 0: the lens's own */
    int32_t clearedAtStart104;
    float setAtStart108, setAtStart112;
    void *clearedAtStart116;
    int32_t unk_78;
    int32_t texBiasOn;          /* texBias stands in for every mesh's own */
    float texBias;
    int32_t unk_84;
    int32_t setAtStart136, clearedAtStart140, setAtStart144, clearedAtStart148;
    int32_t setAtStart152, clearedAtStart156, setAtStart160, clearedAtStart164;
} MapReflect;
RR_SIZE32(MapReflect, 0xa8);
RR_OFF32(MapReflect, textureFov, 0x40);
RR_OFF32(MapReflect, viewDistance, 0x64);
RR_OFF32(MapReflect, texBias, 0x80);

extern MapReflect g_mapReflect;
#define g_courseDrawMirrored    (g_mapReflect.drawMirrored)
#define g_courseViewDistance    (g_mapReflect.viewDistance)

extern GfxList *g_reflectionRingList;       /* the ring, recorded once per course */
/* World matrices of the reflected scenery: with the camera (rows 0..2 fixed, the translation follows
   the eye), and fixed. */
extern Mat43 g_reflectEyeWorldMatrix RR_DATA(0x1d1a1c);
extern Mat43 g_reflectFixedWorldMatrix RR_DATA(0x1d1a4c);

void MapReflect_Init(MapReflect *self);
void BuildReflectionRing(void);
void DrawReflectedCourse(CMapClip *part, RaceView *view, GfxList *l);
void SelectReflectionScenery(void);         /* the course Mountain_N */

#endif
