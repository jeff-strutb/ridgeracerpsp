/* The looping leaf-blow sound's per-frame tick (retail 0x0ec2cc to 0x0ec35c). Every 61 frames
   the loop checks the byte at +35 against the threshold at +36, and when it is below, blows a
   leaf burst (CRaceEffects::BlowLeaves) at the loop's position and stores the burst's colour (three
   bytes at +32..+34, packed) on the burst. The frame counter (+0) then restarts at 1. */

struct LeafLoop {
    int frame;              /* frames since the last burst */
    unsigned char count;    /* the leaf count of the event */
    char m5[3];
    char position[12];      /* where the leaves blow */
    char rotation[12];
    unsigned char colourR;
    unsigned char colourG;
    unsigned char colourB;
    unsigned char used;     /* bursts blown, below the limit */
    unsigned char limit;    /* copied from the count when the loop starts */
};

struct LeafBurst {
    char m0[76];
    unsigned int colour;
};

extern char g_raceEffects[];
extern "C" LeafBurst *BlowLeaves(void *fx, unsigned char *a, void *pos, void *b) __asm__("_ZN12CRaceEffects10BlowLeavesEiPK4Vec4i");

/* @implements 0x0ec2cc us StepLeafLoop
   WHAT IT DOES: Advances the loop's frame counter. Once it reaches 61 and the byte at +35 is
   below the one at +36, blows a leaf burst at the loop's position with the packed colour of its
   three colour bytes. The counter then restarts at 1. */
extern "C" void StepLeafLoop(LeafLoop *p)
{
    unsigned char *t = &p->used;
    int n = p->frame;
    if (n >= 61) {
        if (*t < t[1]) {
            LeafBurst *r = BlowLeaves(g_raceEffects, t, p->position, p->rotation);
            r->colour = (p->colourB << 16) | (p->colourG << 8) | p->colourR;
        }
        p->frame = 0;
        n = 0;
    }
    p->frame = n + 1;
}
