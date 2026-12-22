/* The course's light: a table exported by columns (CExcelData), and CMapEnv, the course's lighting and
 * fog by the distance along it, loaded from two database tables and blended every frame. */
#include <stdlib.h>

#include "race/MapEnv.h"
#include "system/DataBase.h"
#include "system/Dither.h"

/* ---- the table ---- */

const CExcelDataVtbl CExcelData_vtbl = { CExcelData_Fini, CExcelData_Delete };

/* @from 0x0d7ee4 0x0d7ef4 */
void CExcelData_Ctor(CExcelData *self)
{
    self->vt = &CExcelData_vtbl;
}

/* @from 0x0d7f04 0x0d7f14
   Nothing to free. */
void CExcelData_Fini(CExcelData *self)
{
    self->vt = &CExcelData_vtbl;
}

/* @from 0x0d7f24 */
void CExcelData_Delete(CExcelData *self)
{
    CExcelData_Fini(self);
    free(self);
}

/* @from 0x0d7f4c
   Takes an exported file: the data and the names are at the offsets its header gives. */
void CExcelData_Set(CExcelData *self, const ExcelFile *f)
{
    self->head = f;
    self->data = f ? (const uint8_t *)f + f->data : NULL;
    self->names = f && f->names >= 0 ? (const char *)f + f->names : NULL;
    CExcelData_Init(self);
}

/* @from 0x0d7f84
   The i-th of the names, with its type letter; NULL when there are fewer. */
const char *CExcelData_Name(CExcelData *self, int32_t i)
{
    const char *p = self->names;

    if (!p)
        return NULL;
    for (int32_t k = 0; k < self->head->count; k++) {
        if (k == i)
            return p;
        p += strlen(p) + 1;
    }
    return NULL;
}

/* @from 0x0d7fdc
   The data of column i. */
const uint8_t *CExcelData_Column(CExcelData *self, int32_t i)
{
    return self->data + self->head->column[i];
}

/* @from 0x0d7ff8
   A column's type from its type letter: 0 integer, 1 float, -1 unknown. */
int32_t CExcelData_Type(CExcelData *self, const char *name)
{
    (void)self;
    return name[0] == 'i' ? 0 : name[0] == 'f' ? 1 : -1;
}

/* @from 0x0d8020
   The index of the column with a name (after its type letter), or -1. */
int32_t CExcelData_Find(CExcelData *self, const char *name)
{
    const char *p = self->names;

    if (!p)
        return -1;
    for (int32_t i = 0; i < self->head->count; i++) {
        const char *q = p + 1;
        if (strcmp(name, q) == 0)
            return i;
        p = *p ? q + strlen(q) + 1 : q;
    }
    return -1;
}

/* @from 0x0d80d0
   The data of the column with a name, or NULL. */
const uint8_t *CExcelData_Get(CExcelData *self, const char *name)
{
    int32_t i = CExcelData_Find(self, name);

    return i < 0 ? NULL : CExcelData_Column(self, i);
}

/* @from 0x0d8114 */
const uint8_t *CExcelData_At(CExcelData *self, int32_t i)
{
    return CExcelData_Column(self, i);
}

/* @from 0x0d8130 */
void CExcelData_Init(CExcelData *self)
{
    (void)self;
}

/* ---- the light ---- */

const CMapEnvVtbl CMapEnv_vtbl = { CMapEnv_Fini, CMapEnv_Delete };

/* @from 0x0d8138 0x0d8150
   No tables yet. */
void CMapEnv_Init(CMapEnv *self)
{
    self->vt = &CMapEnv_vtbl;
    self->keys = NULL;
    self->fogKeys = NULL;
}

/* @from 0x0d8168 0x0d8190 */
void CMapEnv_Fini(CMapEnv *self)
{
    self->vt = &CMapEnv_vtbl;
    CMapEnv_Free(self);
}

/* @from 0x0d81b8 */
void CMapEnv_Delete(CMapEnv *self)
{
    CMapEnv_Fini(self);
    free(self);
}

/* @from 0x0d81f0
   Keeps the course's pair of dither patterns and passes it on. */
void CMapEnv_SetModel(CMapEnv *self, int32_t dither)
{
    self->dither = dither;
    SetDitherSecondPair(dither);
}

/* @from 0x0d8210
   Frees the light and fog keys. */
void CMapEnv_Free(CMapEnv *self)
{
    free(self->keys);
    self->keys = NULL;
    free(self->fogKeys);
    self->fogKeys = NULL;
}

/* The cells of the course's row. */
static uint8_t Byte(CDataBase *t, const char *col)
{
    return *(const uint8_t *)CDataBase_Get(t, col, "Course", 0, 0);
}
static float Float(CDataBase *t, const char *col)
{
    return DbFloat(CDataBase_Get(t, col, "Course", 0, 0));
}
/* A colour byte, as 0 to 1. */
static float Level(CDataBase *t, const char *col)
{
    return (float)Byte(t, col) / 255.9f;
}
static int Has(CDataBase *t, const char *col)
{
    return CDataBase_Find(t, col, t->colName, t->cols) != -1;
}
/* A colour of four bytes, times its alpha: columns <name>R, G, B and A. */
static void Colour(CDataBase *t, const char *name, float out[3])
{
    char col[16];
    size_t n = strlen(name);
    float a;

    memcpy(col, name, n);
    col[n + 1] = 0;
    col[n] = 'A';
    a = Level(t, col);
    for (int i = 0; i < 3; i++) {
        col[n] = "RGB"[i];
        out[i] = Level(t, col) * a;
    }
}
static void Direction(CDataBase *t, const char *x, const char *y, const char *z, Vec4 *out)
{
    out->x = Float(t, x);
    out->y = Float(t, y);
    out->z = Float(t, z);
    Vec3Normalize(out, out);
}

/* The cells of a row by its number. */
static float RowFloat(CDataBase *t, const char *col, int row)
{
    return DbFloat(CDataBase_Get(t, col, NULL, 0, row));
}
static uint8_t RowByte(CDataBase *t, const char *col, int row)
{
    return *(const uint8_t *)CDataBase_Get(t, col, NULL, 0, row);
}

/* @from 0x0d8270
   Loads the course's light. The light table has a row per key, column RZP its distance along the course; a
   negative one ends a section: first the light keys, then the fog keys. Both are read turned round when
   the course runs the other way (the distance becomes total - distance - 1). All the rest is in the row
   "Course" of the other table; what older courses do not have there gets its usual value. */
void CMapEnv_Load(CMapEnv *self, const void *course, const void *lightDb, int32_t flip, int32_t total)
{
    CDataBase db1, db2;
    int i, rows;

    CDataBase_Init(&db1);
    CDataBase_Init(&db2);
    CDataBase_Set(&db1, (void *)course);
    CDataBase_Set(&db2, (void *)lightDb);
    rows = (int)db2.rows;
    self->nKeys = 0;
    self->nFogKeys = 0;
    for (i = 0; i < rows && !(RowFloat(&db2, "RZP", i) < 0.0f); i++)
        self->nKeys++;
    i++;
    for (; i < rows && !(RowFloat(&db2, "RZP", i) < 0.0f); i++)
        self->nFogKeys++;
    self->keys = calloc((size_t)self->nKeys + 1, sizeof *self->keys);
    self->fogKeys = calloc((size_t)self->nFogKeys + 1, sizeof *self->fogKeys);
    for (i = 0; i < self->nKeys; i++) {
        LightKey *k = &self->keys[flip ? self->nKeys - i - 1 : i];

        k->key = RowFloat(&db2, "RZP", i);
        if (flip)
            k->key = ((float)total - k->key) - 1.0f;
        k->fog[0] = RowFloat(&db2, "Near", i) * 1000.0f;
        k->fog[1] = RowFloat(&db2, "Far", i) * 1000.0f;
        k->fog[2] = RowFloat(&db2, "Max", i);
        k->fog[3] = RowFloat(&db2, "Min", i);
        k->r = RowByte(&db2, "FogR", i);
        k->g = RowByte(&db2, "FogG", i);
        k->b = RowByte(&db2, "FogB", i);
        k->a = RowByte(&db2, "FogA", i);
        k->ambient = Has(&db2, "RoadRef") ? RowByte(&db2, "RoadRef", i) : 255;
    }
    for (i = 0; i < self->nFogKeys; i++) {
        FogKey *k = &self->fogKeys[flip ? self->nFogKeys - i - 1 : i];
        int row = i + self->nKeys + 1;

        k->key = RowFloat(&db2, "RZP", row);
        if (flip)
            k->key = ((float)total - k->key) - 1.0f;
        k->value = RowFloat(&db2, "Near", row);
    }

    if (!Has(&db1, "BFogNear")) {
        self->bfog.d0 = 200000.0f;
        self->bfog.d1 = 1000000.0f;
        self->bfog.l0 = 0.0f;
        self->bfog.l1 = 255.0f;
        self->bfogColor[0] = 0.5f;
        self->bfogColor[1] = 0.5f;
        self->bfogColor[2] = 0.5f;
    } else {
        self->bfog.d0 = Float(&db1, "BFogNear") * 1000.0f;
        self->bfog.d1 = Float(&db1, "BFogFar") * 1000.0f;
        self->bfog.l1 = Float(&db1, "BFogMax");
        self->bfog.l0 = Float(&db1, "BFogMin");
        Colour(&db1, "BFog", self->bfogColor);
    }
    CMapEnv_MakeFog(self, &self->bfog, self->bfogColor);
    Colour(&db1, "MAmb", v4_f(&self->mAmb));
    Colour(&db1, "CAmb", v4_f(&self->cAmb));
    Colour(&db1, "MDiff", v4_f(&self->mDiff));
    Colour(&db1, "CDiff", v4_f(&self->cDiff));
    Colour(&db1, "MSpe", v4_f(&self->mSpec));
    Colour(&db1, "CSpe", v4_f(&self->cSpec));
    self->mSpecP = Float(&db1, "MSpeP");
    self->cSpecP = Float(&db1, "CSpeP");
    Colour(&db1, "DEnv", v4_f(&self->dEnv));
    Direction(&db1, "DiffX", "DiffY", "DiffZ", &self->diffDir);
    self->cull = Float(&db1, "CullRange") * 1000.0f;
    Direction(&db1, "SdwX", "SdwY", "SdwZ", &self->shadowDir);
    self->sdw[0] = Level(&db1, "SdwR");
    self->sdw[1] = Level(&db1, "SdwG");
    self->sdw[2] = Level(&db1, "SdwB");
    self->sdw[3] = Level(&db1, "SdwA");
    {
        float a = Level(&db1, "SmokeA");
        self->smoke[0] = rr_f2i((float)Byte(&db1, "SmokeR") * a);
        self->smoke[1] = rr_f2i((float)Byte(&db1, "SmokeG") * a);
        self->smoke[2] = rr_f2i((float)Byte(&db1, "SmokeB") * a);
    }
    self->zeroAtLoad = 0;
    self->oneAtLoad = 1.0f;
    if (!Has(&db1, "KeyR")) {
        self->key.x = 0.0f;
        self->key.y = 0.0f;
        self->key.z = 1.0f;
        self->sdwMin = 0.3f;
        self->sdwMax = 0.5f;
        self->specMin = -0.2f;
        self->specMax = 0.7f;
    } else {
        self->key.x = Float(&db1, "KeyR");
        self->key.y = Float(&db1, "KeyG");
        self->key.z = Float(&db1, "KeyB");
        self->sdwMin = Float(&db1, "SdwMin");
        self->sdwMax = Float(&db1, "SdwMax");
        self->specMin = Float(&db1, "SpecMin");
        self->specMax = Float(&db1, "SpecMax");
    }
    CMapEnv_SetModel(self, Has(&db1, "Dither") ? Byte(&db1, "Dither") : 0);
    self->cls = Has(&db1, "Class") ? Byte(&db1, "Class") : -1;
    self->sunType = Byte(&db1, "SunS_Type");
    Direction(&db1, "SunS_X", "SunS_Y", "SunS_Z", &self->sun);
    self->sunR = Byte(&db1, "SunS_R");
    self->sunG = Byte(&db1, "SunS_G");
    self->sunB = Byte(&db1, "SunS_B");
    self->sunA = Byte(&db1, "SunS_A");
    self->sunW = DbInt(CDataBase_Get(&db1, "SunS_W", "Course", 0, 0));
    self->sunH = DbInt(CDataBase_Get(&db1, "SunS_H", "Course", 0, 0));
    self->glareLoop = Byte(&db1, "Glare_Loop");
    self->glareMul = Byte(&db1, "Glare_Baisuu");
    self->glareThr = Byte(&db1, "Glare_Shikiichi");
    self->ambShade = Level(&db1, "AmbShade");
    if (!Has(&db1, "CarGetFovY")) {
        self->tireRot = 0.0f;
        self->fovY = 30.0f;
    } else {
        self->tireRot = Float(&db1, "CarGetTireRot");
        self->fovY = Float(&db1, "CarGetFovY");
    }
    self->last = -1.0f;
    CMapEnv_Update(self, 0.0f, 10000.0f);
    CDataBase_Fini(&db1);
    CDataBase_Fini(&db2);
}

/* @from 0x0d9f8c
   The line through a fog's two (distance, level) pairs gives the distances where the level is 0, all
   clear, and 255, all fog. */
void CMapEnv_MakeFog(CMapEnv *self, Fog *f, const float *col)
{
    float d0 = f->d0;
    float l0 = f->l0;
    float d = f->d1 - d0;
    float k, b;

    (void)self;
    if (d == 0.0f)
        d = 1e-06f;
    k = (f->l1 - l0) / d;
    if (k == 0.0f)
        k = 1e-06f;
    b = l0 - k * d0;
    f->end = (255.0f - b) / k;
    f->start = (0.0f - b) / k;
    f->color = (uint32_t)(rr_f2i(col[0] * 255.0f) | rr_f2i(col[1] * 255.0f) << 8
                          | rr_f2i(col[2] * 255.0f) << 16);
}

/* How far t lies between two keys' distances, 0 to 1; the second key may lie in the next lap. */
static float KeyShare(float t, float a, float b, float wrap)
{
    float d;

    if (b < a) {
        b += wrap;
        if (t < a)
            t += wrap;
    }
    d = b - a;
    return t < a || d == 0.0f ? 0.0f : (t - a) / d;
}

/* @from 0x0da098
   The fog and the ambient colour at a distance along the course (wrap: a lap), blended between the keys
   on either side. Nothing when the distance is what it was. */
void CMapEnv_Update(CMapEnv *self, float t, float wrap)
{
    int n = self->nKeys;
    const LightKey *cur = self->keys;
    const LightKey *next;
    float r, s, k;
    int v;

    if (t == self->last || n == 0)
        return;
    self->last = t;
    next = &self->keys[1 % n];
    for (int i = 0; i < n; i++) {
        if (t < self->keys[i].key)
            break;
        cur = &self->keys[i];
        next = &self->keys[(i + 1) % n];
    }
    r = KeyShare(t, cur->key, next->key, wrap);
    s = 1.0f - r;
    self->fog.d0 = s * cur->fog[0] + r * next->fog[0];
    self->fog.d1 = s * cur->fog[1] + r * next->fog[1];
    self->fog.l1 = s * cur->fog[2] + r * next->fog[2];
    self->fog.l0 = s * cur->fog[3] + r * next->fog[3];
    k = (s * (float)cur->a + r * (float)next->a) / 255.9f / 255.9f;
    self->fogColor[0] = (s * (float)cur->r + r * (float)next->r) * k;
    self->fogColor[1] = (s * (float)cur->g + r * (float)next->g) * k;
    self->fogColor[2] = (s * (float)cur->b + r * (float)next->b) * k;
    v = rr_f2i(s * (float)cur->ambient + r * (float)next->ambient);
    self->ambient = (GfxColor)(v | v << 8 | v << 16);
    CMapEnv_MakeFog(self, &self->fog, self->fogColor);
}

/* @from 0x0da324
   The fog keys' value at a distance along the course; 0 without keys. */
float CMapEnv_FogAt(CMapEnv *self, float t, float wrap)
{
    int n = self->nFogKeys;
    const FogKey *cur = self->fogKeys;
    const FogKey *next;
    float r;

    if (n == 0)
        return 0.0f;
    next = &self->fogKeys[1 % n];
    for (int i = 0; i < n; i++) {
        if (t < self->fogKeys[i].key)
            break;
        cur = &self->fogKeys[i];
        next = &self->fogKeys[(i + 1) % n];
    }
    r = KeyShare(t, cur->key, next->key, wrap);
    return (1.0f - r) * cur->value + r * next->value;
}
