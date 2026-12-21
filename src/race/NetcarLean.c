/* The network car's lean (retail 0x0c2908 to 0x0c2a08, the object file after the network
   car): the lean value at the car's +5792 + 1108, driven by the steering byte of the car's
   input bits, and its ratio to the current limit. */

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* The car's input word; only the steering is read here. */
typedef struct InputBits {
    int steer : 8;          /* -127 to 127 */
    unsigned int rest : 24;
} InputBits;

/* The lean limits and steps (+7996 of the car). */
typedef struct LeanLimits {
    char p0[8];
    float low;              /* the full limits, one for each side */
    float high;
    float lowNow;           /* the limits scaled by the steering */
    float highNow;
    char p24[8];
    float lowStep;          /* the lean's step a frame toward each side */
    float highStep;
    char p40[4];
    float ratio;            /* the lean's size over the scaled limit */
} LeanLimits;

/* The car's physics record (+5792). */
typedef struct Phys {
    char p0[1108];
    float lean;
} Phys;

/* @draft 0x0c2908 us NetcarLeanStep
   WHAT IT DOES: Scales the car's two lean limits by the steering magnitude, then moves the
   lean toward the steered side by its step, limited by the scaled limit, or decays it when
   there is no steering; stores the lean's magnitude over the first scaled limit (0 when that
   limit is 0).
   HOW: the input word is volatile: retail reads the steering byte twice, and the second read
   is lifted over the two limit stores, which a read that may alias them could not be. */
void NetcarLeanStep(char *car, volatile InputBits *input)
{
    float size = (float)input->steer;
    LeanLimits *lim = (LeanLimits *)(car + 7996);
    Phys *ph = (Phys *)(car + 5792);
    int steer;

    if (size < 0.0f)
        size = -size;
    lim->lowNow = lim->low * size / 127.0f;
    lim->highNow = lim->high * size / 127.0f;
    steer = input->steer;
    if (steer != 0) {
        if (steer >= 0) {
            ph->lean += lim->highStep;
            ph->lean = MAX(ph->lean, lim->highNow);
        } else {
            ph->lean += lim->lowStep;
            ph->lean = MIN(ph->lean, lim->lowNow);
        }
    } else {
        ph->lean *= 0.2f;
    }
    if (lim->lowNow != 0.0f) {
        float r = ph->lean / lim->lowNow;

        lim->ratio = r;
        if (r < 0.0f)
            r = -r;
        lim->ratio = r;
    } else {
        lim->ratio = 0.0f;
    }
}
