/* A place on the course where leaves are blown up: every 61 frames one more, as long as fewer than its
 * limit are in the air. */
#include "race/LeafLoop.h"

#include "race/RaceEffects.h"

/* @from 0x0ec2a8 */
void StartLeaves(LeafLoop *s)
{
    (void)s;
}

/* @from 0x0ec2b0 */
void StopLeaves(LeafLoop *s)
{
    (void)s;
}

/* @from 0x0ec2b8 */
void StartLeafLoop(LeafLoop *s)
{
    s->used = 0;
    s->limit = s->count;
    s->frame = 0;
}

/* @from 0x0ec35c */
void LeafLoopStop(LeafLoop *s)
{
    (void)s;
}

/* @from 0x0ec2cc
   Counts the frames; at 61 throws a leaf in the place's colour, unless enough are in the air. The leaf
   counts itself out of `used` when it is gone. */
void StepLeafLoop(LeafLoop *s)
{
    if (s->frame >= 61) {
        if (s->used < s->limit) {
            Vec4 pos = v4_from3(s->pos, 1.0f);
            Vec4 vel = v4_from3(s->rot, 0.0f);
            Leaf *leaf = CRaceEffects_BlowLeaves(&g_raceEffects, &s->used, &pos, &vel);
            leaf->color = GFX_RGBA(s->colour[0], s->colour[1], s->colour[2], 0);
        }
        s->frame = 0;
    }
    s->frame++;
}
