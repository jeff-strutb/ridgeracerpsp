/* The replay camera shake (retail 0x082970 to 0x082e34): a speed dependent rumble read from
   a noise table, a damped spring kicked by hits on the car and a second spring kicked by
   landings. */

extern "C" float sqrtf(float);

/* The parts of a car the shake reads. */
struct ShakeCar {
    char p0[6024];
    float speed;
    char p6028[4076];
    float landing;
    char p10108[4];
    union {
        float f;
        int i;
    } hit;
};

/* Signed noise samples. */
extern const signed char g_shakeNoise[256] = {
    -4, -82, 85, 91, 107, -35, 61, 120, -53, 124, 94, 88, 97, 125, 1, 117, 78, 23, 40, -124,
    62, 118, 82, 92, -1, -118, 105, 50, 84, 48, 106, 104, -113, 38, 111, -122, 14, 37, 72,
    -47, -86, -123, -79, 47, 7, 87, 76, -105, -37, -85, -114, 11, 41, 24, 59, 103, -68, -18,
    -116, 115, 74, 45, 56, -115, -77, -39, -66, 17, -106, 35, -89, -80, -127, 52, -125,
    -101, 121, 66, -107, -69, -103, 81, 73, -111, -74, -128, 77, 109, -26, -46, -96, 28,
    -72, 126, -83, -60, 79, 93, -71, 70, 100, 98, 36, 0, 42, 53, -30, -76, 65, 86, -70, -29,
    8, 10, 119, -62, -67, 26, -34, -73, 5, 27, -11, -75, 16, -100, 58, -44, 69, -21, -97,
    -120, 99, -24, -41, 43, 71, 80, -20, 114, 127, -121, -13, 68, 39, 30, -38, 116, 75, 20,
    -8, 21, 44, -3, -12, 4, 15, -56, -19, -92, -15, 31, -10, -95, -42, -31, -5, -36, 89,
    -126, -6, 67, -65, -59, 29, -33, 57, -112, 46, 83, 22, -45, 6, -87, -117, -57, 108,
    -109, -91, -84, -88, -78, -40, 33, 96, -102, -51, 51, 19, 123, -98, 2, -119, 64, -94,
    102, 55, -50, -28, 25, -14, -55, 60, 34, 90, -2, -90, -9, 12, -52, 49, 112, 32, -58, -7,
    -22, 9, -93, 101, -16, 54, 3, 110, 122, -27, 95, -63, 113, 13, 63, -25, -43, -104, -32,
    -108, -99, -64, 18, -17, -23, -49, -54, -48, -61, -81, -110
};

/* A place in the noise table; it wraps at 256. */
struct NoisePlace {
    unsigned char at;
};

class CCamShake {
public:
    void Reset1();
    void Update1();
    void Clear3();
    void Reset3();
    void Update3();
    void Clear2();
    void Reset2();
    void Update2();
    void Init(ShakeCar *c);
    void Reset();
    void Update();

    NoisePlace noise;
    float rumble;
    float rumbleX;
    float rumbleY;
    float hitTime;
    float hitPos;
    float hitVel;
    float landKick;
    float landTime;
    float landPos;
    float landVel;
    ShakeCar *car;
};

/* @implements 0x082970 us _ZN9CCamShake6Reset1Ev
   WHAT IT DOES: Stops the rumble. */
void CCamShake::Reset1()
{
    noise.at = 0;
    rumble = 0;
    rumbleX = 0;
    rumbleY = 0;
}

/* @implements 0x082984 us _ZN9CCamShake7Update1Ev
   WHAT IT DOES: The rumble: zero at low speed, rising to full strength 38.9 units of speed
   later, times the next two noise samples.
   HOW: the place in the table is stepped in a copy of its own type (inferred from the code) and put
   back last; a plain unsigned char copy keeps an extra move, one passed by reference a stack slot.
   The table is defined in this file: the compiler then knows that the stores of the rumble cannot
   touch it, which decides the order of the two samples and the stores. */
void CCamShake::Update1()
{
    float t = -27.7777996f - car->speed;
    if (t < 0)
        t = 0;
    else {
        t = t / 38.8889198f;
        if (1.0f < t)
            t = 1.0f;
    }
    NoisePlace n = noise;
    int i = n.at++;
    int j = n.at++;
    float a = g_shakeNoise[i] * 0.0608999953f;
    float b = g_shakeNoise[j] * 0.0548099987f;
    rumble = t;
    rumbleX = a * t;
    rumbleY = b * t;
    noise = n;
}

/* @implements 0x082a48 us _ZN9CCamShake6Clear3Ev
   WHAT IT DOES: Stops the landing spring. */
void CCamShake::Clear3()
{
    landKick = 0;
    landTime = 0;
    landVel = 0;
}

/* @implements 0x082a58 us _ZN9CCamShake6Reset3Ev
   WHAT IT DOES: Resets the landing spring. */
void CCamShake::Reset3()
{
    Clear3();
}

/* @implements 0x082a74 us _ZN9CCamShake7Update3Ev
   WHAT IT DOES: The landing spring: a landing starts 0.4 seconds of bounce with a kick
   scaled by its strength; while it runs the spring is integrated with a damping that grows
   with the square root of large velocities. */
void CCamShake::Update3()
{
    if (car->landing != 0 && landTime <= 0) {
        landPos = 0;
        landTime = 0.4f;
        landVel = (car->landing * 0.8f + 0.2f) * 50.0f;
    }
    if (0 < landTime) {
        float x;
        landTime = landTime - 1.0f / 60;
        if (landTime < 0)
            landTime = 0;
        landPos = landPos + landVel;
        landVel = landVel - landPos * 0.3f;
        x = landVel * 0.05f;
        if (x < 0)
            x = -x;
        if (1.0f < x)
            x = sqrtf(x);
        landVel = landVel - landVel * 0.22f * x;
    } else
        landPos = 0;
}

/* @implements 0x082bd4 us _ZN9CCamShake6Clear2Ev
   WHAT IT DOES: Stops the hit spring. */
void CCamShake::Clear2()
{
    hitTime = 0;
    hitVel = 0;
}

/* @implements 0x082be0 us _ZN9CCamShake6Reset2Ev
   WHAT IT DOES: Resets the hit spring. */
void CCamShake::Reset2()
{
    Clear2();
}

/* @implements 0x082bfc us _ZN9CCamShake7Update2Ev
   WHAT IT DOES: The hit spring: a hit harder than 1.11 starts half a second of shake kicked
   sideways in proportion to its strength (the car's hit is cleared once read); while it runs
   the spring is integrated as for landings.
   HOW: x is the kick's fraction and then the damping; the kick is written in both arms, so the
   compiler joins their tails and keeps the 0.5 for the test that follows. The hit is read again
   as a float after it is cleared as an int, so the kick sees zero.
   x starts as the least hit, which it is first tested against. */
void CCamShake::Update2()
{
    ShakeCar *c = car;
    float v = c->hit.f;
    c->hit.i = 0;
    float x = 1.111112f;
    if (x < v || v < -1.111112f) {
        float w = c->hit.f;
        if (hitTime <= w) {
            float a;
            hitPos = w;
            hitTime = 0.5f;
            a = v;
            if (v < w)
                a = -v;
            x = a - x;
            x = x / 5.55556011f;
            if (1.0f < x)
                x = 1.0f;
            x = x * 0.4f + 0.6f;
            if (w < v)
                hitVel = x * 50.0f;
            else
                hitVel = x * -50.0f;
        }
    }
    if (0 < hitTime) {
        hitTime = hitTime - 1.0f / 60;
        if (hitTime < 0)
            hitTime = 0;
        hitPos = hitPos + hitVel;
        hitVel = hitVel - hitPos * 0.3f;
        x = hitVel / 20.0f;
        if (x < 0)
            x = -x;
        if (1.0f < x)
            x = sqrtf(x);
        hitVel = hitVel - hitVel * 0.2f * x;
    } else
        hitPos = 0;
}

/* @implements 0x082dc0 us _ZN9CCamShake4InitEP8ShakeCar
   WHAT IT DOES: Attaches the shake to a car and resets all three parts. */
void CCamShake::Init(ShakeCar *c)
{
    car = c;
    Reset1();
    Reset2();
    Reset3();
}

/* @implements 0x082df8 us _ZN9CCamShake5ResetEv
   WHAT IT DOES: Nothing (the replay's reset calls it with its cameras' Reset). */
void CCamShake::Reset()
{
}

/* @implements 0x082e00 us _ZN9CCamShake6UpdateEv
   WHAT IT DOES: Steps the rumble, the hit spring and the landing spring. */
void CCamShake::Update()
{
    Update1();
    Update2();
    Update3();
}
