/* SunFlare.h: the sun and its glare, drawn as strongly as much of the sun is seen. */
#ifndef RACE_SUNFLARE_H
#define RACE_SUNFLARE_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"
#include "system/GraphicsDraw.h"        /* ViewPos */

typedef struct CView CView;             /* system/CameraView.h */
typedef struct CInfo CInfo;             /* a loaded texture, system/TextureManager.h */

extern GfxColor g_sunColor RR_DATA(0x1d5e10);           /* red, green, blue; set from the course */
extern uint8_t g_sunAlpha RR_DATA(0x1d5e14);
extern uint16_t g_sunWidth RR_DATA(0x1d5e16);
extern uint16_t g_sunHeight RR_DATA(0x1d5e18);
extern CInfo *g_sunTextureInfo;
extern Vec4 g_sunPosition;                              /* about the camera's place on the ground */
extern float g_sunVisible;                              /* the share of it that is seen, 0..1 */

void SunFlareStart(void);
void SunFlareStep(void);                /* nothing */
void SunFlareDraw(CView *cam, GfxList *l);      /* on the screen: inside rr_view()'s edges */
void SunFlareEnd(void);
/* Asks how much of a square about a point of the screen no scenery covers: gfx_visibility puts the
   answer in g_sunVisible a frame or two later. mode 0: 4 x 4 pixels, 1: 8 x 8, 2: 16 x 16. */
void WriteSunVisibilityTest(const ViewPos *pos, int32_t mode, GfxList *l);

#endif
