/* The quaternion of the camera math library (retail 0x09c43c to 0x09c720). Components are an
   array (x, y, z, w), so stores through one quaternion are taken to reach any other. */

#include <math.h>

struct Quat {
    float v[4];
    Quat() {}
    Quat(float x, float y, float z, float w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
    Quat &Normalize();
    Quat &Invert();
    Quat Inverse() const;
    float Norm() const;
    Quat &SetProduct(const Quat &a, const Quat &b);
};

/* @draft 0x09c43c us _ZN4Quat9NormalizeEv
   WHAT IT DOES: Normalises the quaternion in place and returns it.
   Remaining: 20 words, registers: retail loads x, y, z, w into f6, f5, f4, f3 and scales w in
   place, here f6, f3, f5, f4. Retail copies this to v0 after the division: here the copy
   fills the wait for the load of 1.0, so in retail it was not free to go there, as if in a later block.
   A second read of w in that block would also give w its one register. An inline Set, scaling by
   1 / Norm(), operator /=, inv * v[i], the 1.0 in a local (same words) and the four values in locals
   (kept across the call, worse) tried. */
Quat &Quat::Normalize()
{
    float inv = 1.0f / sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
    v[3] *= inv;
    return *this;
}

/* @implements 0x09c4e8 us _ZN4Quat6InvertEv
   WHAT IT DOES: Inverts the quaternion in place (the conjugate over the squared norm) and
   returns it. */
Quat &Quat::Invert()
{
    float inv = 1.0f / (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
    v[0] *= -inv;
    v[1] *= -inv;
    v[2] *= -inv;
    v[3] *= inv;
    return *this;
}

/* @implements 0x09c54c us _ZNK4Quat7InverseEv
   WHAT IT DOES: Returns the inverse quaternion (the conjugate over the squared norm). */
Quat Quat::Inverse() const
{
    float inv = 1.0f / (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
    return Quat(-v[0] * inv, -v[1] * inv, -v[2] * inv, v[3] * inv);
}

/* @implements 0x09c5b8 us _ZNK4Quat4NormEv
   WHAT IT DOES: Returns the quaternion's norm. */
float Quat::Norm() const
{
    return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
}

/* @implements 0x09c618 us _ZN4Quat10SetProductERKS_S1_
   WHAT IT DOES: Sets the quaternion to the Hamilton product a * b and returns it. */
Quat &Quat::SetProduct(const Quat &a, const Quat &b)
{
    v[0] = a.v[3] * b.v[0] + b.v[3] * a.v[0] + a.v[1] * b.v[2] - a.v[2] * b.v[1];
    v[1] = a.v[3] * b.v[1] + b.v[3] * a.v[1] + a.v[2] * b.v[0] - a.v[0] * b.v[2];
    v[2] = a.v[3] * b.v[2] + b.v[3] * a.v[2] + a.v[0] * b.v[1] - a.v[1] * b.v[0];
    v[3] = a.v[3] * b.v[3] - a.v[0] * b.v[0] - a.v[1] * b.v[1] - a.v[2] * b.v[2];
    return *this;
}
