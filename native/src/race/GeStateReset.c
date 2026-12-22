/* Forgets which texture and material group the course objects of events set last
 * (GeModelDisplayList.c), so that the next one sets its own. */
#include "race/GeModelDisplayList.h"
#include "race/GeStateReset.h"

/* A texture no mesh has: "none set yet" is not the same as "set to no texture". */
CInfo *g_lastMeshTexture = MESH_TEXTURE_UNKNOWN;
CourseMeshGroup *g_lastMaterialGroup;

/* @from 0x0fea38 */
void ResetLastMeshState(void)
{
    g_lastMeshTexture = MESH_TEXTURE_UNKNOWN;
    g_lastMaterialGroup = NULL;
}
