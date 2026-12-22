/* CarMatrix.h: the car's matrix helpers. The ones that end in Wrap call the function of the same name in
 * rr/rr_math.h.
 */
#ifndef RACE_CARMATRIX_H
#define RACE_CARMATRIX_H

#include "rr/rr_math.h"

Mat34 *Mat3RotateX(Mat34 *m, Angle a);
Mat34 *Mat3RotateY(Mat34 *m, Angle a);
Mat34 *Mat3RotateZ(Mat34 *m, Angle a);
/* Products of a and b; they differ in which of the two is taken transposed (see CarMatrix.c). */
Mat34 *Mat3Mul(Mat34 *d, const Mat34 *a, const Mat34 *b);
Mat34 *Mat3MulReloadLast(Mat34 *d, const Mat34 *a, const Mat34 *b);
Mat34 *Mat3MulBankE100(Mat34 *d, const Mat34 *a, const Mat34 *b);
Mat34 *Mat3MulBankE000(Mat34 *d, const Mat34 *a, const Mat34 *b);
Mat34 *Mat3MulBanks(Mat34 *d, const Mat34 *a, const Mat34 *b);
/* The rows of a car's matrix are its axes: BankE100 is v * m, from the car to the world; M100 is each row
   dot v, from the world to the car. */
Vec4 *Vec3TransformBankE100(Vec4 *d, const Mat34 *m, const Vec4 *v);
Vec4 *Vec3TransformM100(Vec4 *d, const Mat34 *m, const Vec4 *v);
Mat44 *Mat4Identity(Mat44 *m);

void Mat43pInvertRigidWrap(Mat43p *m);
Mat44 *Mat44MulAffineInPlaceWrap(Mat44 *d, const Mat44 *src);
Mat43p *Mat43pInverseRigidWrap(Mat43p *d, const Mat43p *s);
Mat44 *Mat44MulAffineWrap(Mat44 *d, const Mat44 *a, const Mat44 *b);
Vec3 *Vec3SetTransformedPointMat43pWrap(Vec3 *d, const Mat43p *m, const Vec3 *v);
void Mat44SetIdentityWrap(Mat44 *m);
Mat44 *Mat44SetProductInPlaceWrap(Mat44 *d, const Mat44 *src);
Mat44 *Mat44SetProductWrap(Mat44 *d, const Mat44 *a, const Mat44 *b);
Vec4 *Vec4SetTransposedProductWrap(Vec4 *d, const Mat44 *m, const Vec4 *v);
void QuatNormalizeWrap(Quat *q);
void QuatInvertWrap(Quat *q);
Quat *QuatSetProductInPlaceWrap(Quat *d, const Quat *src);
Quat *QuatInverseWrap(Quat *d, const Quat *q);
float QuatNormWrap(const Quat *q);
Quat *QuatSetProductWrap(Quat *d, const Quat *a, const Quat *b);
Vec3 *QuatRotateVectorWrap(Vec3 *d, const Quat *q, const Vec3 *v);

#endif
