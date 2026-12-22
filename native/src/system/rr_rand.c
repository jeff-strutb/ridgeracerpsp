/* rr_rand.c: the game's random numbers: the C library's two generators, as the console's library has them. */
#include "rr/rr_math.h"

static uint64_t s_rand = 1;
static uint64_t s_rand48 = 0x1234abcd330eull;

/* the C library at 0x127818 */
void rr_srand(uint32_t seed) { s_rand = seed; }

/* the C library at 0x127830 */
int rr_rand(void)
{
    s_rand = s_rand * 6364136223846793005ull + 1;
    return (int)(s_rand >> 32 & 0x7fffffff);
}

/* the C library at 0x1259b0 0x1259cc 0x1259ec */
double rr_drand48(void)
{
    s_rand48 = (s_rand48 * 0x5deece66dull + 0xb) & 0xffffffffffffull;
    return (double)s_rand48 / 281474976710656.0;
}
