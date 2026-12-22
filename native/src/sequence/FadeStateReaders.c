/* Whether the mirror is in use. */
#include "sequence/FadeStateReaders.h"

int32_t g_secondViewInUse;
int32_t g_fadeUnusedState;

/* @from 0x0ea894 */
void PictureFadeUpdate(void)
{
}

/* @from 0x0ea89c */
int GetFadeUnusedState(void)
{
    return g_fadeUnusedState;
}

/* @from 0x0ea8a8 */
int SecondViewInUse(void)
{
    return g_secondViewInUse;
}
