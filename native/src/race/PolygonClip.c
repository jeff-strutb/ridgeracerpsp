/* The pushing of the reflected scenery away from the camera, which bends it as a car's bodywork does.
 * (The original's cutting of strips at the sides of the view: see race/PolygonClip.h.) */
#include "race/PolygonClip.h"
#include "course_draw.h"

Vec4 g_pushOrigin;
Vec4 g_pushDirection;
float g_pushScale;

/* @from 0x02b7f0 */
void SetPushOrigin(const Vec4 *v)
{
    g_pushOrigin = *v;
}

/* @from 0x02b81c */
void SetPushDirection(const Vec4 *v)
{
    g_pushDirection = *v;
}

/* @from 0x02b848 */
void SetPushScale(float s)
{
    g_pushScale = s;
}

/* @from 0x02b854
   Draws a copy of the mesh whose vertices are moved along the push direction, each by its distance from
   the camera times the scale. */
void PushStripsFromCamera(int32_t mode, const CourseMesh *mesh, GfxList *l)
{
    const GfxMesh *m = &mesh->mesh;
    Vec3 cam = { 0.0f, 0.0f, 0.0f };
    GfxVtx *v;

    PutMeshState(mesh, l);
    if (m->nvtx == 0)
        return;
    if (!mode) {
        cam.x = g_pushOrigin.x;
        cam.y = g_pushOrigin.y;
        cam.z = g_pushOrigin.z;
    }
    v = gfx_vtx((int)m->nvtx);
    for (uint32_t i = 0; i < m->nvtx; i++) {
        const GfxVtx *s = &m->vtx[i];
        float dx = s->x - cam.x;
        float dy = s->y - cam.y;
        float dz = s->z - cam.z;
        float k = sqrtf(dx * dx + dy * dy + dz * dz) * g_pushScale;

        v[i] = *s;
        v[i].x += g_pushDirection.x * k;
        v[i].y += g_pushDirection.y * k;
        v[i].z += g_pushDirection.z * k;
    }
    PutMeshVertices(m, m->vflags, v, l);
}
