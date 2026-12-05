/* The car's drive step (retail 0x0fd6f8 to 0x0fe990, C++ with exceptions): the per frame
   update of one race car's physics. The car block holds the physics record at +5792 (its
   fields are read here by offset), the driving record at +7092, the tyre and drive sub-blocks
   at +7816 and +8064, and a pointer at +8048 to the car's spec. The steps run in order: the
   speed and the lateral offsets are integrated, the drive state is set, the wheel and ground
   forces are summed into the body, and the sub-blocks are updated from the drive bits. */

#define WR(p, o) (*(int *)((char *)(p) + (o)))
#define FR(p, o) (*(float *)((char *)(p) + (o)))
#define HR(p, o) (*(short *)((char *)(p) + (o)))

/* The drive bits at +7692 (read as bit fields by the step). */
struct DriveBits {
    unsigned b0 : 8;
    unsigned b8 : 3;
    unsigned b11 : 3;
    unsigned b14 : 1;
    unsigned b15 : 1;
    unsigned b16 : 1;
    unsigned rest : 15;
};

extern "C" {
float AngleDifference(float a, float b);
float f_0fe064(void *car, int k);
void f_0fe674(void *car);
void f_0fdee0(void *car, void *bits);
void f_0fe2a8(void *car, void *bits);
void f_0fe1b8(void *car, void *bits);
void f_0bbcb0(void *sub, int a, float x, float y);
void f_0bb840(void *sub, int a, int b, int c);
void f_0bc240(void *sub, int v);
void f_0fd6f8(void *car);
void f_0fd80c(void *car, void *bits);
float CourseAreas8f_0e26dc(void *obj, float x);
void CourseAreas8f_0e2d10(void *obj, float *a, float *b, float *c, float x, float y);
void Vec3ScaleSelf(void *v, float len);
void Vec3SubInl(void *out, void *v, void *phys);
void Vec3TransformBankE100(void *out, void *m, void *v);
void Vec3TransformM100(void *out, void *m, void *v);
float Atan2Poly(float x, float z);
}

extern char g_mapManager[];

/* @implements 0x0fe1b8 us f_0fe1b8
   WHAT IT DOES: Sets the sub-block's ratio (+32) from the 3 bit drive field (b8 / 7), then
   runs its two timers: when the field is non-zero the timer at +36 is raised toward the
   ratio, otherwise it is cleared or follows a rate; the level at +28 takes the timer and is
   squared at the end. */
extern "C" void f_0fe1b8(void *car, void *bp)
{
    DriveBits *bits = (DriveBits *)bp;
    char *s = (char *)car + 7816;
    float f = (float)bits->b8 / 7.0f;
    FR(s, 32) = f;
    if (bits->b8 != 0) {
        float t = FR(s, 36) + 0.0833333358f;
        FR(s, 36) = t;
        if (f < t)
            FR(s, 36) = f;
        FR(s, 28) = FR(s, 36);
        if (WR(s, 8) == 1)
            WR(s, 28) = 0;
    } else {
        if (WR(s, 8) == 2) {
            float t = FR(s, 28) + 0.0833333358f;
            FR(s, 28) = t;
            if (!(t < 1.0f))
                t = 1.0f;
            FR(s, 28) = t;
        } else {
            WR(s, 28) = 0;
            WR(s, 36) = 0;
        }
    }
    FR(s, 28) = FR(s, 28) * FR(s, 28);
}

/* @implements 0x0fddf8 us f_0fddf8
   WHAT IT DOES: Sets the car's per frame value at +916 from the result of the ground test
   (f_0fe064 with k 2) run through the angle helper AngleDifference, scaled by 0.15 when the flag at
   +1020 is set, and zero otherwise. */
extern "C" void f_0fddf8(void *car)
{
    char *ph = (char *)car + 5792;
    float r = AngleDifference(f_0fe064(car, 2), FR(ph, 964));
    if (WR(ph, 1020) != 0)
        FR(ph, 916) = r * 0.15000000596f;
    else
        WR(ph, 916) = 0;
}

/* @implements 0x0fde50 us f_0fde50
   WHAT IT DOES: Computes the car's steering-like value at +1088: the lateral term from the
   car's two gains and the input at +6040 over the speed at +8088, limited to a bound that is
   scaled from +1060 and the spec at +8048, with the sign of that term kept. */
extern "C" void f_0fde50(void *car)
{
    char *ph = (char *)car + 5792;
    char *q = *(char **)((char *)car + 8048);
    float n = -FR(car, 6040) * FR(ph, 1060) * FR(car, 8084) / FR(car, 8088);
    float bnd = FR(ph, 1060) * 0.5f * 9.8000001907f * FR(q, 20);
    float a = n;
    if (n < 0.0f)
        a = -n;
    float c = a < bnd ? a : bnd;
    float s = c;
    if (n < 0.0f)
        s = -c;
    FR(ph, 1088) = s / bnd;
}

/* @draft 0x0fd6f8 us f_0fd6f8
   WHAT IT DOES: Runs the car's per frame physics block: when the flag at +968 is set the
   speed term at +912 is advanced by the angle helper result (scaled by the spec's gain when
   the spec's value is above 1/60 s), the flag word at +10092 is cleared, the term at +916 is
   scaled by 1/60 and 10, and the drive record's two flags (+4 and +36) are updated from the
   spec's threshold (27.78) and the flag at +470. */
extern "C" void f_0fd6f8(void *car)
{
    char *ph = (char *)car + 5792;
    char *d = (char *)car + 7092;
    char *q = *(char **)((char *)car + 8048);
    if (HR(ph, 968) != 0) {
        float r = AngleDifference(FR(ph, 1108), FR(ph, 912));
        if (0.0166666675f < FR(q, 16))
            FR(ph, 912) = FR(ph, 912) + (r * 0.0166666675f) * FR(car, 9892);
        else
            FR(ph, 912) = FR(ph, 912) + r;
    }
    WR(car, 10092) = 0;
    FR(ph, 916) = FR(ph, 916) * 0.0166666675f * 10.0f;
    if (WR(ph, 1140) != 0) {
        if (WR(d, 36) == 0) {
            if (27.7800007f < FR(ph, 1096))
                WR(d, 4) = 1;
        }
    } else {
        WR(d, 36) = 0;
    }
    if (HR(ph, 470) != 0)
        WR(d, 36) = 1;
}

/* @draft 0x0fd80c us f_0fd80c
   WHAT IT DOES: The drive step of the second drive state. When the flag at +968 is set the
   angle at +912 is turned toward +1108 (by a rate that depends on whether +1136 and +1108 have
   opposite signs and on the spec's time step); in a high gear (+1020 above 1) it is also pulled
   back while the car is nearly straight. The angle is clamped to 3 degrees either way. The
   ground term at +916 and the sub-block's grip at +24 are set from the slope helper (f_0fe064
   and AngleDifference) and the car's lean, the drive state is dropped to 0 (grip 1.0) whenever the car
   is slow, straight or not steering, the slip ratio at +10092 is formed from the yaw against the
   spec's angle and scaled by the speed, and the boost at +10048 is raised with the speed curve
   at +7800..+7812 (up to 300).
   Remaining difference: control flow, frame and block order match; FP register allocation
   differs. In the pull-back block cse1 replaces the add's +912 load with the first load's
   pseudo, so a copy (mov.s) of the gcse reaching register survives where retail uses f3
   directly; the slope term and the yaw block schedule their constant loads earlier, which
   moves the values to other FP registers (80 words). */
extern "C" void f_0fd80c(void *car, void *bits)
{
    char *ph = (char *)car + 5792;
    char *d = (char *)car + 7092;
    char *s = (char *)car + 7816;
    char *s2 = (char *)car + 7996;
    char *q = *(char **)(s2 + 52);
    char *p = *(char **)(d + 48);
    if (HR(ph, 968) != 0) {
        if (FR(ph, 1136) < 0.0f ? 0.0f < FR(ph, 1108) : FR(ph, 1108) < 0.0f) {
            if (0.0166666675f < FR(q, 16))
                FR(ph, 912) = FR(ph, 912) + FR(ph, 1108) * 0.0166666675f * FR(car, 9892) * 0.1f;
            else
                FR(ph, 912) = FR(ph, 912) + FR(ph, 1108) * 0.1f;
        } else {
            FR(ph, 912) = FR(ph, 912) + FR(ph, 1108) * FR(p, 24) * 0.0166666675f * FR(car, 9892);
        }
    }
    float w;
    if (WR(ph, 1020) > 1) {
        w = FR(ph, 912) * 0.0166666675f * FR(p, 36) * FR(s, 36);
        float a = FR(ph, 1136);
        if (FR(ph, 1136) < 0.0f)
            a = -FR(ph, 1136);
        if (a < 0.785398185f) {
            if (FR(ph, 912) < 0.0f ? 0.0f < FR(ph, 1136) : FR(ph, 1136) < 0.0f)
                FR(ph, 912) = FR(ph, 912) + w;
        }
    }
    FR(ph, 912) = FR(ph, 912) < 0.0523598827f ? FR(ph, 912) : 0.0523598827f;
    FR(ph, 912) = -0.0523598827f < FR(ph, 912) ? FR(ph, 912) : -0.0523598827f;
    w = AngleDifference(f_0fe064(car, 2), FR(ph, 964));
    if (WR(ph, 1020) != 0) {
        if (0.0f < FR(p, 36)) {
            float a = FR(ph, 1136);
            if (a < 0.0f)
                a = -a;
            a = a < 0.785398185f ? a : 0.785398185f;
            float t = a / 1.57079637f;
            float k = (1.0f - FR(p, 20)) + t * FR(p, 20);
            FR(ph, 916) = w * 0.0166666675f * FR(p, 16) * k;
            FR(s, 24) = (0.5f - t) + 0.2f;
        } else {
            float t = (FR(ph, 1088) + 1.0f) * 0.5f;
            float k = (1.0f - FR(p, 20)) + t * FR(p, 20);
            FR(ph, 916) = w * 0.0166666675f * FR(p, 16) * k;
            FR(s, 24) = 1.0f;
        }
    } else {
        WR(ph, 916) = 0;
    }
    if (WR(ph, 1140) == 0) {
        float a = FR(ph, 912);
        if (a < 0.0f)
            a = -a;
        if (a < FR(s2, 24) * 0.1f) {
            if (1.38889003f < FR(ph, 1096)) {
                WR(d, 4) = 0;
                FR(s, 24) = 1.0f;
            }
        }
        float k = (float)*(signed char *)bits;
        if (k < 0.0f)
            k = -k;
        if (k <= 100.0f) {
            float b = FR(ph, 1136);
            if (b < 0.0f)
                b = -b;
            if (b < FR(s2, 24)) {
                WR(d, 4) = 0;
                FR(s, 24) = 1.0f;
            }
        }
        if (FR(ph, 1096) < 27.7800007f) {
            WR(d, 4) = 0;
            FR(s, 24) = 1.0f;
        }
    }
    if (FR(ph, 1096) < 2.77778006f) {
        WR(d, 4) = 0;
        FR(s, 24) = 1.0f;
    }
    float y = FR(ph, 1136);
    if (y < 0.0f)
        y = -y;
    if (1.57079637f <= y)
        y = 3.14159274f - y;
    float lim = FR(p, 8) * 3.14159274f / 180.0f;
    FR(car, 10092) = (y - lim) / lim + 0.4f;
    float m;
    if (27.7777996f < FR(ph, 1096))
        m = 1.0f;
    else if (FR(ph, 1096) < 13.8888998f)
        m = 0.0f;
    else
        m = FR(ph, 1096) * 0.8f * 0.0359999985f + 0.2f;
    FR(car, 10092) = FR(car, 10092) * m;
    FR(car, 10092) = 0.0f < FR(car, 10092) ? FR(car, 10092) : 0.0f;
    FR(car, 10092) = FR(car, 10092) < 1.0f ? FR(car, 10092) : 1.0f;
    int st = WR(car, 10044);
    if (st == 0 || st == 3) {
        float v = FR(ph, 1096);
        float g;
        if (v < FR(car, 7808)) {
            g = FR(car, 7812);
        } else if (FR(car, 7804) < v) {
            g = 1.0f;
        } else {
            float t = v - FR(car, 7808);
            if (!(0.0f < t))
                t = 0.0f;
            g = FR(car, 7812) + (1.0f - FR(car, 7812)) * (t * FR(car, 10080));
        }
        FR(car, 10048) = FR(car, 10048) + FR(car, 7800) * g;
        FR(car, 10048) = FR(car, 10048) < 300.0f ? FR(car, 10048) : 300.0f;
    }
}

/* @implements 0x0fe8a4 us f_0fe8a4
   WHAT IT DOES: The car's drive step: clears the drive bits when the timer at +9912 is
   negative, runs the sub-step f_0fe674, updates the tyre sub-block with the bits, runs the
   two drive helpers and the level helper, adds the level to the car's accumulator at +6648
   when the flag at +972 is set, then runs the two force steps f_0fde50 and f_0fdee0. */
extern "C" void f_0fe8a4(void *car)
{
    char *ph = (char *)car + 5792;
    char *s = (char *)car + 7816;
    DriveBits *bits = (DriveBits *)((char *)car + 7692);
    if (WR(car, 9912) < 0)
        WR(car, 7692) = 0;
    f_0fe674(car);
    f_0bbcb0(s, WR(ph, 972), FR(ph, 1136), FR(ph, 1096));
    f_0bb840(s, bits->b14, bits->b15, WR(ph, 1020));
    f_0fe1b8(car, bits);
    f_0fe2a8(car, bits);
    f_0bc240(s, bits->b8);
    if (WR(ph, 972) != 0)
        FR(car, 6648) = FR(car, 6648) + FR(s, 76);
    f_0fde50(car);
    f_0fdee0(car, bits);
}

/* @draft 0x0fdee0 us f_0fdee0
   WHAT IT DOES: Updates the car's two sub-block levels (+16, +20, from the scaled gains at
   +8 and +12 over 127) from the signed byte at the drive bits, then moves the car's value
   at +1108 (x0.2 when the byte is zero, else adds or clamps the level at +32/+36 against the
   level at +16/+20), clamps the ratio at +44 to 1.0, and finally runs the drive step f_0fd6f8
   or f_0fd80c according to the drive state at +4 and raises the output at +10048 when the
   flag at +10088 is set.
   Remaining difference (392 of 388 bytes): the layout now matches retail (written `!= 0` with the
   level update first, the 0.2 arm falls out of line; the 16 level is computed before the 20
   one). Left: retail reads the byte again (lb) above the two float stores and fills the first
   branch's slot with the second store (one word less), and keeps the byte-converted gain in f2
   with the 8/12 loads in f1/f0 (here f1 and f2/f0). */
extern "C" void f_0fdee0(void *car, void *bits)
{
    char *ph = (char *)car + 5792;
    char *d = (char *)car + 7092;
    char *s2 = (char *)car + 7996;
    float a = (float)*(signed char *)bits;
    if (a < 0.0f)
        a = -a;
    FR(s2, 16) = FR(s2, 8) * a / 127.0f;
    FR(s2, 20) = FR(s2, 12) * a / 127.0f;
    if (*(signed char *)bits != 0) {
        float v;
        if (*(signed char *)bits < 0) {
            v = FR(ph, 1108) + FR(s2, 32);
            FR(ph, 1108) = v;
            if (!(v < FR(s2, 16)))
                v = FR(s2, 16);
        } else {
            v = FR(ph, 1108) + FR(s2, 36);
            FR(ph, 1108) = v;
            if (!(FR(s2, 20) < v))
                v = FR(s2, 20);
        }
        FR(ph, 1108) = v;
    } else {
        FR(ph, 1108) = FR(ph, 1108) * 0.2f;
    }
    if (FR(s2, 16) == 0.0f) {
        FR(s2, 44) = 0.0f;
    } else {
        FR(s2, 44) = FR(ph, 1108) / FR(s2, 16);
        FR(s2, 44) = FR(s2, 44) < 0.0f ? -FR(s2, 44) : FR(s2, 44);
        FR(s2, 44) = FR(s2, 44) < 1.0f ? FR(s2, 44) : 1.0f;
    }
    if (WR(d, 4) == 0)
        f_0fd6f8(car);
    else if (WR(d, 4) == 1)
        f_0fd80c(car, bits);
    if (WR(car, 10088) == 1)
        FR(car, 10048) = 300.0f;
}

/* @draft 0x0fe064 us f_0fe064
   WHAT IT DOES: Returns a float: the car's value from the input k (negated when the halfword
   at +468 is set), offset by the float at +2144, passed through the helper CourseAreas8f_0e26dc into the
   global block at g_mapManager; the three outputs of CourseAreas8f_0e2d10 (y and z negated) form a vector
   that is normalised by Vec3ScaleSelf, transformed by Vec3SubInl and Vec3TransformM100 against the matrix at
   +576, and its x and z components are passed to Atan2Poly.
   Remaining difference (336 of 340 bytes): the stack frame, slots and the copies now match
   (v at 0, w at 16, tmp at 32 reused for the final copy, o at 48 held in s0); retail's
   first sum is built in f0 and copied to f12 in the call's delay slot where here combine
   merges the add into f12 (one word less), and every word after that is shifted. */
struct Vec4Out {
    float x, y, z, w;
};

extern "C" float f_0fe064(void *car, int k)
{
    char *ph = (char *)car + 5792;
    char *base = (char *)&g_mapManager;
    char *g = base + 12240;
    short h = HR(ph, 468);
    float t = (float)(h != 0 ? -k : k) + FR(car, 2144);
    float r = CourseAreas8f_0e26dc(g, t);
    Vec4Out v, w, tmp, o;
    Vec4Out *po = &o;
    CourseAreas8f_0e2d10(g, &v.x, &v.y, &v.z, FR(car, 2148), r);
    v.z = -v.z;
    v.y = -v.y;
    v.w = 1.0f;
    Vec3ScaleSelf(&v, 0.001f);
    w = v;
    Vec3SubInl(po, &w, ph);
    tmp = *po;
    Vec3TransformM100(po, ph + 576, &tmp);
    tmp = *po;
    return Atan2Poly(tmp.z, tmp.x);
}

/* @draft 0x0fe674 us f_0fe674
   WHAT IT DOES: The car's brake and slip step. When the mode word at +9916 is 2 and the
   word at +9912 is zero, the block first takes the slip from the wheel record at +144 of the
   sub-block (against 1000 and 2000) and the lateral limit, runs the transform Vec3TransformBankE100 on the
   physics block and copies its result into +192..+204, and records a state at +1804 (0, 1 or
   2) from the ratio. Then, for any mode, the decay at +104 is applied: while it is above zero
   it is reduced by 0.0166667 and the level at +24 is set from its ratio to +100, clamped to 0
   and 1.0 by the speed at +108.
   The clamp of the ratio to 1.0 is an if over a 1.0 default (from an earlier helper's draft):
   the conditional expression costs 4 bytes (564 vs 560). That draft also swapped the +1804
   state's 1 and 2, which retail does not (it stores 2 when 1.0 <= ratio).
   Remaining difference (28 of 140 words, was 61): from the second table lookup on, the 2000.0
   constant is f1 here and the difference is f2; retail has them the other way, and the later FP
   registers follow. The constant is a block-local pseudo (local-alloc, takes f1 first); the
   difference is global. Why retail's constant is not allocated before it is not found.
   Found: the ratio's min with 1.0 is `if (f20 < f2)` on the variable (no separate constant
   pseudo, so nothing is held in a call-saved FPR over the call); the first difference and the
   product are separate variables (a variable set twice is not tied to its source load, the
   subtraction then leaves its destination out of place). */
extern "C" void f_0fe674(void *car)
{
    char *ph = (char *)car + 5792;
    char *s = (char *)car + 7816;
    if (WR(car, 9916) == 2 && WR(car, 9912) == 0) {
        char *p = *(char **)s;
        float f3 = FR(s, 40);
        float d1 = FR(p, 144) - 1000.0f;
        if (d1 < f3) {
            float f1 = f3 - d1;
            if (!(f1 < 1000.0f))
                f1 = 1000.0f;
            float f0 = f1 * 0.0010000000475f;
            f0 = f0 * 3.0f;
            FR(s, 100) = f0;
            FR(s, 104) = f0;
        }
        char *q = *(char **)s;
        float f1;
        float f0 = FR(q, 144) - 2000.0f;
        float f20 = 0.0f;
        if (WR(s, 16) == 0) {
            f1 = f3 - f0;
            if (0.0f <= f1 && f1 <= 2000.0f) {
                f20 = f1 / 1000.0f;
                float f2 = 1.0f;
                if (f20 < f2)
                    f2 = f20;
                f2 = f2 * 0.5f;
                f20 = f2 + 0.5f;
                f1 = FR(s, 80) * 0.3199999928f * f20;
                FR(ph, 232) = f1;
                FR(ph, 1096) = f1;
                char tmp[16];
                Vec3TransformBankE100(tmp, ph + 768, ph + 224);
                WR(ph, 192) = WR(tmp, 0);
                WR(ph, 196) = WR(tmp, 4);
                WR(ph, 200) = WR(tmp, 8);
                WR(ph, 204) = WR(tmp, 12);
                f1 = 1.0f - f20;
                FR(s, 104) = FR(s, 104) * f1;
            }
        }
        if (f20 <= 0.0f) {
            WR(car, 1804) = 0;
        } else {
            WR(car, 1804) = (1.0f <= f20) ? 2 : 1;
        }
    }
    if (0.0f < FR(s, 104)) {
        float f2 = FR(s, 104);
        float f1 = f2 / FR(s, 100);
        float f0 = f2 - 0.0166666675f;
        FR(s, 104) = f0;
        FR(s, 24) = 1.0f - f1;
        if (f0 < 0.0f) {
            FR(s, 104) = 0.0f;
            FR(s, 24) = 1.0f;
        }
        if (0.0f < FR(s, 108)) {
            FR(s, 104) = 0.0f;
            FR(s, 24) = 1.0f;
        }
    }
}

/* @draft 0x0fe2a8 us f_0fe2a8
   WHAT IT DOES: The car's tyre and slip step over the 3 bit field b11 of the drive bits. The
   sub-block's ratio (+120) is set from b11 / 7 and its timer (+124) rises toward it (clamped
   to that ratio); the ratio is then divided into the timer to give the slip factor. When the
   flag at +1020 is set, the sub-block's force (+128) is formed from the wheel record at +176,
   the speed at +1096 (clamped to 0..1) and the timer, and the car's value at +856 is advanced.
   The length of the vector at +224 sets the lateral grip and the fade of the car's values at
   +10096, +1728, +1732 and +1736/+1740, which depend on the timer at +124 being zero.
   Remaining difference: transcribed from retail; up to the length the code matches. Retail
   keeps sqrt's result in f0 and copies it to f2 (here f1), so the speed curve's FP
   registers differ from there on (f2/f5 swapped), and the 12-byte shorter body places the
   clamp of the slip fade out of line differently. */
extern "C" float sqrtf(float);

extern "C" void f_0fe2a8(void *car, void *bp)
{
    DriveBits *bits = (DriveBits *)bp;
    char *ph = (char *)car + 5792;
    char *s = (char *)car + 7816;
    char *s2 = *(char **)s;
    float f2 = (float)bits->b11 / 7.0f;
    FR(s, 120) = f2;
    float f20;
    if (bits->b11 != 0) {
        float sum = FR(s, 124) + 0.0833333358f;
        FR(s, 124) = sum;
        float f1 = sum < f2 ? sum : f2;
        FR(s, 124) = f1;
        f20 = f1 / FR(s, 120);
    } else {
        WR(s, 124) = 0;
        f20 = FR(s, 124);
    }
    if (WR(ph, 1020) != 0) {
        float x = FR(ph, 1096);
        if (x < 0.0f)
            x = -x;
        float m = x < 1.0f ? x : 1.0f;
        float c = 0.0f < m ? m : 0.0f;
        float v = FR(s2, 176) * 9.8000001907f * c * FR(s, 124);
        FR(s, 128) = v;
        if (0.0f < FR(ph, 232))
            FR(s, 128) = -v;
        FR(ph, 856) = FR(ph, 856) + FR(s, 128);
    }
    float *w = (float *)(ph + 224);
    float len = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
    float g;
    if (len < 2.77778006f) {
        g = 0.0f;
    } else {
        g = len - 1.66666794f;
        if (55.5555992f < g)
            g = 1.0f;
        else
            g = g * 0.0240000002f;
    }
    float g2 = g * g;
    if (0.0f < f20)
        FR(car, 10096) = FR(car, 10096) + f20 * 5.0f * g;
    float x = FR(car, 10096);
    float h;
    if (x < 20.0f) {
        h = 0.0f;
    } else {
        h = x - 20.0f;
        if (80.0f < h)
            h = 1.0f;
        else
            h = h * 0.0125000002f;
    }
    float t = h * 2.0f + h * g + h * 1.5f * g2;
    if (30.0f < x)
        t = t + 0.2f;
    float d = x - t;
    FR(car, 10096) = d;
    float q = (d - 50.0f) * 0.02f;
    q = q < 0.0f ? 0.0f : q;
    q = 1.0f < q ? 1.0f : q;
    FR(car, 1728) = q * 0.8999999762f;
    FR(car, 1732) = q * 0.3499999940f;
    if (FR(s, 124) == 0.0f) {
        float a = FR(car, 1736);
        float b = a * 0.1299999952f + 0.0599999987f;
        FR(car, 1740) = 0.0f;
        a = a - b;
        FR(car, 1736) = a;
        FR(car, 1736) = 0.0f < a ? a : 0.0f;
    } else {
        float a = FR(car, 1736) + 0.2099999934f;
        FR(car, 1740) = 1.0f;
        FR(car, 1736) = a;
        FR(car, 1736) = a < 1.0f ? a : 1.0f;
    }
}
