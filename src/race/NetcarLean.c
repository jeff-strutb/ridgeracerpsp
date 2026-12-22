/* The network car's lean (retail 0x0c2908 to 0x0c2a08, the object file after the network
   car): the lean value at the car's +5792 + 1108, driven by the steering byte of the car's
   input bits, and its ratio to the current limit. */

#define FLD(p, off) (*(float *)((char *)(p) + (off)))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern const float kNetcarFullSteer;    /* 127.0, the steering byte's full scale */
extern const float kNetcarLeanDecay;    /* the decay of the lean with no steering */

/* The car's input bits, as far as this file reads them. */
struct LeanBits {
    int steer : 8;
};

/* @implements 0x0c2908 us NetcarLeanStep
   WHAT IT DOES: Scales the car's two lean limits (+7996 + 8 and + 12) by the steering
   magnitude, then moves the lean toward the steered side by its step (+32 when steering one
   way, +36 the other), limited by the scaled limit, or decays it when there is no steering;
   stores the lean's magnitude over the first limit (0 when that limit is 0).
   The byte is read again for its sign as a bit field, ahead of the stores of the limits. */
void NetcarLeanStep(char *car, const struct LeanBits *bits)
{
    float a = (float)bits->steer;
    char *p = car + 5792;
    char *c = car + 7996;

    if (a < 0.0f)
        a = -a;
    FLD(c, 16) = FLD(c, 8) * a / kNetcarFullSteer;
    FLD(c, 20) = FLD(c, 12) * a / kNetcarFullSteer;
    if (bits->steer != 0) {
        if (bits->steer >= 0) {
            FLD(p, 1108) += FLD(c, 36);
            FLD(p, 1108) = MAX(FLD(p, 1108), FLD(c, 20));
        } else {
            FLD(p, 1108) += FLD(c, 32);
            FLD(p, 1108) = MIN(FLD(p, 1108), FLD(c, 16));
        }
    } else {
        FLD(p, 1108) *= kNetcarLeanDecay;
    }
    if (FLD(c, 16) != 0.0f) {
        float r = FLD(p, 1108) / FLD(c, 16);

        FLD(c, 44) = r;
        FLD(c, 44) = r < 0.0f ? -r : r;
    } else {
        FLD(c, 44) = 0.0f;
    }
}
