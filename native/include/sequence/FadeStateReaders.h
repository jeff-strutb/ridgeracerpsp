/* FadeStateReaders.h: whether the mirror is in use. */
#ifndef SEQUENCE_FADESTATEREADERS_H
#define SEQUENCE_FADESTATEREADERS_H

#include "rr/rr_types.h"

extern int32_t g_secondViewInUse;       /* the mirror is drawn */
extern int32_t g_fadeUnusedState;       /* always 0 */

void PictureFadeUpdate(void);           /* nothing */
int  GetFadeUnusedState(void);
int  SecondViewInUse(void);

#endif
