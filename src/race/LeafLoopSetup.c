/* The looping leaf-blow sound's setup (retail 0x0ec254 to 0x0ec2cc). The object file holds
   the reset of a global's three words (the bss block at 0x27eca4), the one-line caller of
   that reset with the fixed arguments, the two empty start and stop hooks of the leaves, and the
   loop state's init that the event's first frame runs. The loop state is the 'snd' field of the
   shared object (EventJob.cpp, CEvent33). */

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

/* Three words in .bss at 0x27eca4. */
struct LeafReset {
    int m0;
    int m4;
    int m8;
};
extern struct LeafReset D_27eca4;

/* @implements 0x0ec254 us __static_initialization_and_destruction_0
   WHAT IT DOES: The static initialiser of this object file (the compiler's test: initialise when a is 1
   and the priority b is 0xffff): constructs the three word block at 0x27eca4 by clearing it
   (retail stores the third before the second). */
void __static_initialization_and_destruction_0(int a, int b)
{
    int ok = (b == 0xffff) & (a == 1);
    if (ok) {
        D_27eca4.m0 = 0;
        D_27eca4.m4 = 0;
        D_27eca4.m8 = 0;
    }
}

/* @implements 0x0ec288 us _GLOBAL__I_
   WHAT IT DOES: The startup entry of this object file: runs the static initialiser (1, 0xffff). */
void _GLOBAL__I_(void)
{
    __static_initialization_and_destruction_0(1, 0xffff);
}

/* @implements 0x0ec2a8 us StartLeaves
   WHAT IT DOES: Nothing (the leaves' start hook). */
void StartLeaves(struct LeafLoop *s)
{
}

/* @implements 0x0ec2b0 us StopLeaves
   WHAT IT DOES: Nothing (the leaves' stop hook). */
void StopLeaves(struct LeafLoop *s)
{
}

/* @implements 0x0ec2b8 us StartLeafLoop
   WHAT IT DOES: Starts the loop: clears its frame counter (+0), copies the byte at +4 into
   the threshold byte (+36) and clears the byte at +35. */
void StartLeafLoop(struct LeafLoop *s)
{
    unsigned char r = s->count;
    s->used = 0;
    s->limit = r;
    s->frame = 0;
}
