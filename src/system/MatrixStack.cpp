/* The matrix stack object files (retail 0x028b30 to 0x028f80). The game keeps its 4x4 matrices
   in VFPU matrix registers while it draws; M700 holds the current transform. One buffer of
   64 byte matrices, handed over by the main loop job at start up, is cut into four stacks laid
   end to end, each with its own top pointer. One stack saves and restores M700 itself; the
   other three hold their current matrix in memory, which can be read, written, pushed and
   popped. Also here: saving and restoring the VFPU matrices M500 to M730 around code that
   uses them. */

extern "C" {
void SetIdentityTransform(void);
}

struct Matrix {
    int m[16];
};

extern char g_vfpuSaveArea[];
extern Matrix *g_stack1Top;
extern Matrix *g_stack2Top;
extern Matrix *g_transformStackTop;
extern Matrix *g_stack4Top;
extern Matrix *g_matrixBuffer;

/* @implements 0x028b30 us _Z15GetVfpuSaveAreav
   WHAT IT DOES: Returns the save area used for the VFPU matrices.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void *GetVfpuSaveArea(void)
{
    return g_vfpuSaveArea;
}

/* @implements 0x028b3c us _Z16SaveVfpuMatricesPv
   WHAT IT DOES: Saves the twelve VFPU columns of M500, M600 and M700 to the given 192 byte area.
   VFPU code, written as inline assembly.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void *save; exit: none */
void SaveVfpuMatrices(void *save)
{
    __asm__ volatile(
        ".set push\n\t.set noreorder\n\t"
        "sv.q C500, 0($4)\n\tsv.q C510, 16($4)\n\tsv.q C520, 32($4)\n\tsv.q C530, 48($4)\n\t"
        "sv.q C600, 64($4)\n\tsv.q C610, 80($4)\n\tsv.q C620, 96($4)\n\tsv.q C630, 112($4)\n\t"
        "sv.q C700, 128($4)\n\tsv.q C710, 144($4)\n\tsv.q C720, 160($4)\n\tsv.q C730, 176($4)\n\t"
        ".set pop"
        : : "r"(save) : "memory");
}

/* @implements 0x028b74 us _Z19RestoreVfpuMatricesPKv
   WHAT IT DOES: Restores M500, M600 and M700 from an area written by SaveVfpuMatrices.
   VFPU code, written as inline assembly.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: const void *save; exit: none */
void RestoreVfpuMatrices(const void *save)
{
    __asm__ volatile(
        "lv.q C500, 0($4)\n\tlv.q C510, 16($4)\n\tlv.q C520, 32($4)\n\tlv.q C530, 48($4)\n\t"
        "lv.q C600, 64($4)\n\tlv.q C610, 80($4)\n\tlv.q C620, 96($4)\n\tlv.q C630, 112($4)\n\t"
        "lv.q C700, 128($4)\n\tlv.q C710, 144($4)\n\tlv.q C720, 160($4)\n\tlv.q C730, 176($4)"
        : : "r"(save) : "memory");
}

/* @implements 0x028bac us _Z16InitMatrixStacksP6Matrixiiii
   WHAT IT DOES: Sets up the four matrix stacks in one buffer: clears every matrix, places the
   stacks one after another with the given depths, and loads the identity into M700.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: Matrix *buf, int n0, int n1, int n2, int n3; exit: none */
void InitMatrixStacks(Matrix *buf, int n0, int n1, int n2, int n3)
{
    int i;
    Matrix *base;

    g_matrixBuffer = buf;
    for (i = 0; i < n0 + n1 + n2 + n3; i++) {
        buf->m[0] = 0; buf->m[1] = 0; buf->m[2] = 0; buf->m[3] = 0;
        buf->m[4] = 0; buf->m[5] = 0; buf->m[6] = 0; buf->m[7] = 0;
        buf->m[8] = 0; buf->m[9] = 0; buf->m[10] = 0; buf->m[11] = 0;
        buf->m[12] = 0; buf->m[13] = 0; buf->m[14] = 0; buf->m[15] = 0;
        buf++;
    }
    base = g_matrixBuffer;
    g_stack2Top = &base[n0];
    g_transformStackTop = &base[n0 + n1];
    g_stack4Top = &base[n0 + n1 + n2];
    g_stack1Top = base;
    SetIdentityTransform();
}

void StoreTransform(Matrix *m);
void LoadTransform(const Matrix *m);
void SetStack2Top(const Matrix *m);
void SetStack1Top(const Matrix *m);
void SetStack4Top(const Matrix *m);

/* @implements 0x028c70 us _Z13PushTransformv
   WHAT IT DOES: Pushes the current transform: saves M700 on its stack.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PushTransform(void)
{
    StoreTransform(g_transformStackTop);
    g_transformStackTop++;
}

/* @implements 0x028ca8 us _Z12PopTransformv
   WHAT IT DOES: Pops the current transform back into M700.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PopTransform(void)
{
    LoadTransform(--g_transformStackTop);
}

/* @implements 0x028cd4 us _Z10PushStack2v
   WHAT IT DOES: Pushes the second stack (its new top starts as garbage until written).
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PushStack2(void)
{
    g_stack2Top++;
}

/* @implements 0x028ce8 us _Z9PopStack2v
   WHAT IT DOES: Pops the second stack; the new top is written back onto itself.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PopStack2(void)
{
    SetStack2Top(--g_stack2Top);
}

/* @implements 0x028d14 us _Z10PushStack1v
   WHAT IT DOES: Pushes the first stack.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PushStack1(void)
{
    g_stack1Top++;
}

/* @implements 0x028d28 us _Z9PopStack1v
   WHAT IT DOES: Pops the first stack; the new top is written back onto itself.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PopStack1(void)
{
    SetStack1Top(--g_stack1Top);
}

/* @implements 0x028d54 us _Z10PushStack4v
   WHAT IT DOES: Pushes the fourth stack.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PushStack4(void)
{
    g_stack4Top++;
}

/* @implements 0x028d68 us _Z9PopStack4v
   WHAT IT DOES: Pops the fourth stack; the new top is written back onto itself.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: none */
void PopStack4(void)
{
    SetStack4Top(--g_stack4Top);
}

/* @implements 0x028d94 us _Z14StoreTransformP6Matrix
   WHAT IT DOES: Stores M700 to memory. VFPU code, written as inline assembly.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: Matrix *m; exit: none */
void StoreTransform(Matrix *m)
{
    __asm__ volatile(".set push\n\t.set noreorder\n\t"
                     "sv.q C700, 0($4)\n\tsv.q C710, 16($4)\n\tsv.q C720, 32($4)\n\tsv.q C730, 48($4)\n\t"
                     ".set pop"
                     : : "r"(m) : "memory");
}

/* @implements 0x028dac us _Z13CopyStack2TopP6Matrix
   WHAT IT DOES: Copies the top of the second stack out.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: Matrix *out; exit: none */
void CopyStack2Top(Matrix *out)
{
    *out = *g_stack2Top;
}

/* @implements 0x028df0 us _Z13CopyStack1TopP6Matrix
   WHAT IT DOES: Copies the top of the first stack out.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: Matrix *out; exit: none */
void CopyStack1Top(Matrix *out)
{
    *out = *g_stack1Top;
}

/* @implements 0x028e34 us _Z13CopyStack4TopP6Matrix
   WHAT IT DOES: Copies the top of the fourth stack out.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: Matrix *out; exit: none */
void CopyStack4Top(Matrix *out)
{
    *out = *g_stack4Top;
}

/* @implements 0x028e78 us _Z9Stack2Topv
   WHAT IT DOES: Returns the top of the second stack.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: returns Matrix */
Matrix *Stack2Top(void)
{
    return g_stack2Top;
}

/* @implements 0x028e84 us _Z9Stack1Topv
   WHAT IT DOES: Returns the top of the first stack.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: returns Matrix */
Matrix *Stack1Top(void)
{
    return g_stack1Top;
}

/* @implements 0x028e90 us _Z9Stack4Topv
   WHAT IT DOES: Returns the top of the fourth stack.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: void; exit: returns Matrix */
Matrix *Stack4Top(void)
{
    return g_stack4Top;
}

/* @implements 0x028e9c us _Z13LoadTransformPK6Matrix
   WHAT IT DOES: Loads M700 from memory. VFPU code, written as inline assembly.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: const Matrix *m; exit: none */
void LoadTransform(const Matrix *m)
{
    __asm__ volatile("lv.q C700, 0($4)\n\tlv.q C710, 16($4)\n\tlv.q C720, 32($4)\n\tlv.q C730, 48($4)"
                     : : "r"(m) : "memory");
}

/* @implements 0x028eb4 us _Z12SetStack2TopPK6Matrix
   WHAT IT DOES: Sets the top of the second stack to the given matrix.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: const Matrix *m; exit: none */
void SetStack2Top(const Matrix *m)
{
    *g_stack2Top = *m;
}

/* @implements 0x028ef8 us _Z12SetStack1TopPK6Matrix
   WHAT IT DOES: Sets the top of the first stack to the given matrix.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: const Matrix *m; exit: none */
void SetStack1Top(const Matrix *m)
{
    *g_stack1Top = *m;
}

/* @implements 0x028f3c us _Z12SetStack4TopPK6Matrix
   WHAT IT DOES: Sets the top of the fourth stack to the given matrix.
   HOW: pointer arithmetic on the stack's top pointer by one 64 byte matrix; vector unit loads and stores for M700 and the VFPU save
   WAITS: no
   entry: const Matrix *m; exit: none */
void SetStack4Top(const Matrix *m)
{
    *g_stack4Top = *m;
}
