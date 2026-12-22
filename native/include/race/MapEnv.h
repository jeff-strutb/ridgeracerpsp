/* MapEnv.h: CMapEnv, a course's light, fog, sun and shadow settings from its two database tables
 * (MapEnvC and MapEnvD), and CExcelData, the reader of a table exported by columns (Motion). */
#ifndef RACE_MAPENV_H
#define RACE_MAPENV_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

/* ---- a table by columns ---- */
typedef struct ExcelFile {      /* read in place, DiscExcelFile */
    int32_t count;
    uint32_t data;
    int32_t names;
    int32_t unk_c;
    uint32_t column[];
} ExcelFile;
RR_SIZE32(ExcelFile, 0x10);

typedef struct CExcelData CExcelData;
typedef struct CExcelDataVtbl {
    void (*Fini)(CExcelData *self);
    void (*Delete)(CExcelData *self);
} CExcelDataVtbl;
struct CExcelData {
    const CExcelDataVtbl *vt;
    const ExcelFile *head;
    const uint8_t *data;
    const char *names;          /* a type letter and a name per column, zero-terminated */
};
RR_SIZE32(CExcelData, 0x10);
extern const CExcelDataVtbl CExcelData_vtbl;

void CExcelData_Ctor(CExcelData *self);
void CExcelData_Fini(CExcelData *self);
void CExcelData_Delete(CExcelData *self);
void CExcelData_Init(CExcelData *self);     /* nothing */
void CExcelData_Set(CExcelData *self, const ExcelFile *f);
const char *CExcelData_Name(CExcelData *self, int32_t i);
const uint8_t *CExcelData_Column(CExcelData *self, int32_t i);
int32_t CExcelData_Type(CExcelData *self, const char *name);    /* 0 integer, 1 float, -1 unknown */
int32_t CExcelData_Find(CExcelData *self, const char *name);
const uint8_t *CExcelData_Get(CExcelData *self, const char *name);
const uint8_t *CExcelData_At(CExcelData *self, int32_t i);

/* ---- the course's light ---- */
typedef struct Fog {
    float d0, d1;               /* two distances, */
    float l0, l1;               /* and how clear it is there, 0..255 */
    int32_t unk_10[2];
    GfxColor color;
    float start, end;           /* where the line through them reaches clear and full fog */
} Fog;
RR_SIZE32(Fog, 0x24);

/* Fog and light at a place on the course, blended between two keys. */
typedef struct LightKey {
    float key;                  /* road points */
    float fog[4];               /* near, far, max, min */
    uint8_t r, g, b, a;
    uint8_t ambient;            /* 255 when the table has none */
    uint8_t unk_19[3];
} LightKey;
RR_SIZE32(LightKey, 0x1c);
typedef struct FogKey {
    float key;
    float value;
} FogKey;
RR_SIZE32(FogKey, 0x8);

typedef struct CMapEnv CMapEnv;
typedef struct CMapEnvVtbl {
    void (*Fini)(CMapEnv *self);
    void (*Delete)(CMapEnv *self);
} CMapEnvVtbl;

/* m: for the course ("map"), c: for the cars. Colours are 0..1, already times their alpha. */
struct CMapEnv {
    const CMapEnvVtbl *vt;
    uint8_t unk_4[12];
    Vec4 mAmb, cAmb;            /* ambient */
    Vec4 diffDir;               /* the light's direction, */
    Vec4 shadowDir;             /* and the shadows' */
    Vec4 mDiff, cDiff;          /* diffuse */
    Vec4 mSpec, cSpec;          /* specular, */
    float mSpecP, cSpecP;       /* and its power */
    uint8_t unk_98[8];
    Vec4 dEnv;                  /* the reflection's colour */
    float fogColor[4];          /* the fog's colour now, */
    float bfogColor[4];         /* and the mirror's */
    Fog fog;
    Fog bfog;                   /* the mirror's fog */
    float cull;
    uint8_t unk_11c[4];
    float sdw[4];               /* the shadows' colour */
    float ambShade;
    GfxColor ambient;           /* the ambient colour at this place, for the water */
    int32_t smoke[3];           /* the tyre smoke's colour, 0..255 */
    uint8_t unk_144[12];
    Vec4 key;
    int32_t zeroAtLoad;
    float oneAtLoad;
    float sdwMin, sdwMax;       /* how the cars' light goes from shadow to sun */
    float specMin, specMax;
    int32_t dither;             /* which pair of dither patterns, SetDitherSecondPair */
    int32_t cls;
    float tireRot;              /* the car's wheels in the scene where it is won */
    float fovY;                 /* that scene's lens, degrees; see CamLens.fov, race/CamTable.h */
    uint8_t unk_188[8];
    Vec4 sun;                   /* the sun's direction */
    uint8_t sunType;            /* 0: the course has no sun to draw */
    uint8_t sunR, sunG, sunB, sunA;
    uint8_t unk_1a5[3];
    int32_t sunW, sunH;
    uint8_t glareLoop, glareMul, glareThr;
    uint8_t unk_1b3;
    LightKey *keys;
    int32_t nKeys;
    FogKey *fogKeys;
    int32_t nFogKeys;
    float last;                 /* the place it was last worked out for */
    uint8_t unk_1c8[8];
};
RR_SIZE32(CMapEnv, 0x1d0);
RR_OFF32(CMapEnv, mSpecP, 0x90);
RR_OFF32(CMapEnv, fog, 0xd0);
RR_OFF32(CMapEnv, bfog, 0xf4);
RR_OFF32(CMapEnv, ambient, 0x134);
RR_OFF32(CMapEnv, key, 0x150);
RR_OFF32(CMapEnv, sun, 0x190);
RR_OFF32(CMapEnv, keys, 0x1b4);

extern const CMapEnvVtbl CMapEnv_vtbl;

void CMapEnv_Init(CMapEnv *self);
void CMapEnv_Fini(CMapEnv *self);
void CMapEnv_Delete(CMapEnv *self);
void CMapEnv_SetModel(CMapEnv *self, int32_t dither);
void CMapEnv_Free(CMapEnv *self);
/* The two database files; flip: the course runs the other way, total: its length. */
void CMapEnv_Load(CMapEnv *self, const void *course, const void *lightDb, int32_t flip, int32_t total);
void CMapEnv_MakeFog(CMapEnv *self, Fog *f, const float *col);
void CMapEnv_Update(CMapEnv *self, float t, float wrap);    /* the light at a distance; wrap: a lap */
float CMapEnv_FogAt(CMapEnv *self, float t, float wrap);

#endif
