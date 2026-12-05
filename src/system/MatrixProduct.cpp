/* Matrix products of the camera math library between its matrix shapes: 3x3, 3x3 with rows
   padded to four floats, 4x3 (a 3x3 with a translation row) and 4x4 (retail 0x09eb40 to
   0x09f524). Each sets its result row by row or column by column and returns it.
   Written as a down-counting loop over a pointer into a biased to its last element (+8, or +24
   for a column), as retail strength-reduces it. */

struct Mat33 {
    float m[3][3];
};

struct Mat34 {
    float m[3][4];
};

struct Mat43 {
    float m[4][3];
};

struct Mat44 {
    float m[4][4];
};

Mat33 &MulMat33Mat33Mat33RowRow(Mat33 &d, const Mat33 &a, const Mat33 &b);
Mat34 &MulMat34Mat33Mat34ColRow(Mat34 &d, const Mat33 &a, const Mat34 &b);
Mat34 &MulMat34Mat33Mat34RowRow(Mat34 &d, const Mat33 &a, const Mat34 &b);
Mat43 &MulMat43Mat33Mat43RowRow(Mat43 &d, const Mat33 &a, const Mat43 &b);
Mat44 &MulMat44Mat33Mat44ColRow(Mat44 &d, const Mat33 &a, const Mat44 &b);
Mat44 &MulMat44Mat33Mat44RowRow(Mat44 &d, const Mat33 &a, const Mat44 &b);

/* @implements 0x09ece8 us _Z24MulMat33Mat33Mat33RowRowR5Mat33RKS_S2_
   WHAT IT DOES: Sets d[k][i] to the dot product of a's row i with b's row k. */
Mat33 &MulMat33Mat33Mat33RowRow(Mat33 &d, const Mat33 &a, const Mat33 &b)
{
    const float *p = (const float *)&a + 2;
    float *q = (float *)&d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * b.m[0][0] + p[-1] * b.m[0][1] + p[0] * b.m[0][2];
        q[3] = p[-2] * b.m[1][0] + p[-1] * b.m[1][1] + p[0] * b.m[1][2];
        q[6] = p[-2] * b.m[2][0] + p[-1] * b.m[2][1] + p[0] * b.m[2][2];
        p += 3;
        q++;
    }
    return d;
}

/* @implements 0x09ee68 us _Z24MulMat34Mat33Mat34ColRowR5Mat34RK5Mat33RKS_
   WHAT IT DOES: Sets d[k][i] to the dot product of a's column i with b's row k. */
Mat34 &MulMat34Mat33Mat34ColRow(Mat34 &d, const Mat33 &a, const Mat34 &b)
{
    const float *p = (const float *)&a + 6;
    float *q = (float *)&d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-6] * b.m[0][0] + p[-3] * b.m[0][1] + p[0] * b.m[0][2];
        q[4] = p[-6] * b.m[1][0] + p[-3] * b.m[1][1] + p[0] * b.m[1][2];
        q[8] = p[-6] * b.m[2][0] + p[-3] * b.m[2][1] + p[0] * b.m[2][2];
        p += 1;
        q++;
    }
    return d;
}

/* @implements 0x09efd8 us _Z24MulMat34Mat33Mat34RowRowR5Mat34RK5Mat33RKS_
   WHAT IT DOES: Sets d[k][i] to the dot product of a's row i with b's row k. */
Mat34 &MulMat34Mat33Mat34RowRow(Mat34 &d, const Mat33 &a, const Mat34 &b)
{
    const float *p = (const float *)&a + 2;
    float *q = (float *)&d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * b.m[0][0] + p[-1] * b.m[0][1] + p[0] * b.m[0][2];
        q[4] = p[-2] * b.m[1][0] + p[-1] * b.m[1][1] + p[0] * b.m[1][2];
        q[8] = p[-2] * b.m[2][0] + p[-1] * b.m[2][1] + p[0] * b.m[2][2];
        p += 3;
        q++;
    }
    return d;
}

/* @implements 0x09f25c us _Z24MulMat43Mat33Mat43RowRowR5Mat43RK5Mat33RKS_
   WHAT IT DOES: Sets d[k][i] to the dot product of a's row i with b's row k, for b's four
   rows. */
Mat43 &MulMat43Mat33Mat43RowRow(Mat43 &d, const Mat33 &a, const Mat43 &b)
{
    const float *p = (const float *)&a + 2;
    float *q = (float *)&d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * b.m[0][0] + p[-1] * b.m[0][1] + p[0] * b.m[0][2];
        q[3] = p[-2] * b.m[1][0] + p[-1] * b.m[1][1] + p[0] * b.m[1][2];
        q[6] = p[-2] * b.m[2][0] + p[-1] * b.m[2][1] + p[0] * b.m[2][2];
        q[9] = p[-2] * b.m[3][0] + p[-1] * b.m[3][1] + p[0] * b.m[3][2];
        p += 3;
        q++;
    }
    return d;
}

/* @implements 0x09f354 us _Z24MulMat44Mat33Mat44ColRowR5Mat44RK5Mat33RKS_
   WHAT IT DOES: Sets d[k][i] to the dot product of a's column i with b's row k, for b's four
   rows (the first three columns). */
Mat44 &MulMat44Mat33Mat44ColRow(Mat44 &d, const Mat33 &a, const Mat44 &b)
{
    const float *p = (const float *)&a + 6;
    float *q = (float *)&d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-6] * b.m[0][0] + p[-3] * b.m[0][1] + p[0] * b.m[0][2];
        q[4] = p[-6] * b.m[1][0] + p[-3] * b.m[1][1] + p[0] * b.m[1][2];
        q[8] = p[-6] * b.m[2][0] + p[-3] * b.m[2][1] + p[0] * b.m[2][2];
        q[12] = p[-6] * b.m[3][0] + p[-3] * b.m[3][1] + p[0] * b.m[3][2];
        p += 1;
        q++;
    }
    return d;
}

/* @implements 0x09f43c us _Z24MulMat44Mat33Mat44RowRowR5Mat44RK5Mat33RKS_
   WHAT IT DOES: Sets d[k][i] to the dot product of a's row i with b's row k, for b's four
   rows (the first three columns). */
Mat44 &MulMat44Mat33Mat44RowRow(Mat44 &d, const Mat33 &a, const Mat44 &b)
{
    const float *p = (const float *)&a + 2;
    float *q = (float *)&d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * b.m[0][0] + p[-1] * b.m[0][1] + p[0] * b.m[0][2];
        q[4] = p[-2] * b.m[1][0] + p[-1] * b.m[1][1] + p[0] * b.m[1][2];
        q[8] = p[-2] * b.m[2][0] + p[-1] * b.m[2][1] + p[0] * b.m[2][2];
        q[12] = p[-2] * b.m[3][0] + p[-1] * b.m[3][1] + p[0] * b.m[3][2];
        p += 3;
        q++;
    }
    return d;
}
