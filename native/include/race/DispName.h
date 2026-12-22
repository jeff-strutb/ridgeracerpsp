/* DispName.h: CDispName, a player's name that stands over his car in the wireless battle. */
#ifndef RACE_DISPNAME_H
#define RACE_DISPNAME_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CView CView;             /* system/CameraView.h */
typedef struct CInfo CInfo;             /* a loaded texture, system/TextureManager.h */

typedef struct CDispName {
    GfxVtx *buf[2];             /* two corners per letter; the two are used in turn */
    int32_t nv;                 /* vertices */
    int32_t n;                  /* letters, up to 16 */
    int32_t frame;
    float width;                /* of the row, in texels */
} CDispName;
RR_SIZE32(CDispName, 0x18);

extern uint32_t g_nameFontId;
extern CInfo *g_nameFontTexture;
extern int32_t g_dispNameReady;
extern const float g_nameHeight RR_DATA(0x1d553c);              /* over the point */
extern const float g_nameWidthScale RR_DATA(0x1d5540);
extern const float g_nameHeightScale RR_DATA(0x1d5544);
extern const float g_nameMinSize RR_DATA(0x1d5548);             /* its size is kept between these, */
extern const float g_nameMaxSize RR_DATA(0x1d554c);
extern const float g_nameDrawMin RR_DATA(0x1d5550);             /* and drawn only between these */
extern const float g_nameDrawMax RR_DATA(0x1d5554);
extern const int32_t g_nameRed RR_DATA(0x1d5558);
extern const int32_t g_nameGreen RR_DATA(0x1d555c);
extern const int32_t g_nameBlue RR_DATA(0x1d5560);

void LoadNameFont(void);
int32_t ReleaseNameFont(void);
void WriteNameState(GfxList *l);        /* the font and the state for sprites */
void EndNames(GfxList *l);              /* nothing */

void CDispName_Init(CDispName *self);
void CDispName_Fini(CDispName *self);
void CDispName_Regist(CDispName *self, const char *name);
void CDispName_FreeSprites(CDispName *self);
void CDispName_Render(CDispName *self, CView *view, Vec4 *pos, GfxList *l);     /* raises pos; placed in
                                                                    rr_view()'s area */

#endif
