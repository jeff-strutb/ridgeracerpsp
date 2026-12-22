/* MatrixStack.c: the current transform and the four matrix stacks: 1 the projection, 2 the view, 3 the saved
 * transforms, 4 free. They lie end to end in one buffer, which the main loop hands over at the start. */
#include "rr/rr_math.h"

Matrix g_transform;
Matrix *g_matrixBuffer, *g_stack1Top, *g_stack2Top, *g_transformStackTop, *g_stack4Top;

/* @from 0x028bac
   Clears the buffer, lays the stacks out with the depths given and sets the transform to the
   identity. */
void InitMatrixStacks(Matrix *buf, int n0, int n1, int n2, int n3)
{
    g_matrixBuffer = buf;
    for (int i = 0; i < n0 + n1 + n2 + n3; i++)
        memset(&buf[i], 0, sizeof buf[i]);
    g_stack1Top = buf;
    g_stack2Top = &buf[n0];
    g_transformStackTop = &buf[n0 + n1];
    g_stack4Top = &buf[n0 + n1 + n2];
    SetIdentityTransform();
}

/* @from 0x028c70 */
void PushTransform(void)
{
    StoreTransform(g_transformStackTop);
    g_transformStackTop++;
}

/* @from 0x028ca8 */
void PopTransform(void)
{
    LoadTransform(--g_transformStackTop);
}

/* @from 0x028cd4
   The new top holds whatever was there until it is set. */
void PushStack2(void)
{
    g_stack2Top++;
}

/* @from 0x028ce8 */
void PopStack2(void)
{
    g_stack2Top--;
}

/* @from 0x028d14 */
void PushStack1(void)
{
    g_stack1Top++;
}

/* @from 0x028d28 */
void PopStack1(void)
{
    g_stack1Top--;
}

/* @from 0x028d54 */
void PushStack4(void)
{
    g_stack4Top++;
}

/* @from 0x028d68 */
void PopStack4(void)
{
    g_stack4Top--;
}

/* @from 0x028d94 */
void StoreTransform(Matrix *m)
{
    *m = g_transform;
}

/* @from 0x028dac */
void CopyStack2Top(Matrix *out)
{
    *out = *g_stack2Top;
}

/* @from 0x028df0 */
void CopyStack1Top(Matrix *out)
{
    *out = *g_stack1Top;
}

/* @from 0x028e34 */
void CopyStack4Top(Matrix *out)
{
    *out = *g_stack4Top;
}

/* @from 0x028e78 */
Matrix *Stack2Top(void)
{
    return g_stack2Top;
}

/* @from 0x028e84 */
Matrix *Stack1Top(void)
{
    return g_stack1Top;
}

/* @from 0x028e90 */
Matrix *Stack4Top(void)
{
    return g_stack4Top;
}

/* @from 0x028e9c */
void LoadTransform(const Matrix *m)
{
    g_transform = *m;
}

/* @from 0x028eb4 */
void SetStack2Top(const Matrix *m)
{
    *g_stack2Top = *m;
}

/* @from 0x028ef8 */
void SetStack1Top(const Matrix *m)
{
    *g_stack1Top = *m;
}

/* @from 0x028f3c */
void SetStack4Top(const Matrix *m)
{
    *g_stack4Top = *m;
}
