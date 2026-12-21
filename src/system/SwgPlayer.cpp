/* The SWG player (retail 0x0451b4 to 0x06b7b4): a Flash-style movie and ActionScript runtime
   (ASContextImpl, its number, string and property handler classes, movie clip properties such
   as _x, _alpha and _currentframe, key names and the Math object), with the std::basic_string
   and std::vector instantiations it uses. Each part below was written separately in its own
   namespace; the functions keep C linkage under their retail addresses. */

/* A colour channel 0..1 to its byte value: 255.0f is a literal (each function's pool holds 255.0f
   followed by the 2^31 of the unsigned conversion, 0x1a2af8/0x1a2afc for 0x0459d0), so its load
   is hoisted out of the loops below. */
static inline unsigned ChannelToByte(float f) { return (unsigned)(f * 255.0f); }

/* ---- swgA ---- */
/* TU 117 fragment by worker swgA: retail 0x0451b4..0x04d19c (the Flash/ActionScript
   player range, C++ with exceptions). This fragment transcribes the functions up to
   64 bytes in that range: small getters and setters, vtable stores, empty and
   forwarding destructors, and thin wrappers around the movie-clip and property
   handlers. Callees outside this fragment are declared extern "C" with their retail
   addresses. */

namespace swgA {

extern "C" {

extern int D_241000;
extern char AnCSwgSubVtable[];

void f_04d8a4(void);
void f_118738(int, int);
void GuEnable(int);
void ClearScreen(int);
void SendTextureToGe(void *, int);
void f_04670c(void *);
void f_0467ec(void *);
void f_07d76c(void *);
void f_07d89c(void *);
void f_07d948(void *);
void f_07da28(void *);
int f_07dacc(void *, int, int, int);
void f_0454d4(void *);
void f_15ba88(void *);
void f_15bd20(void *, float);
void f_15bee8(void *, int);
void f_15bbac(void *, void *);
void f_15c07c(void *, int, int);
void f_15c870(void *, int, int);
void f_15ca34(void *, int, int);
void f_15d2e4(void *, int, int, int);
void f_15d0ac(void *, int, int, int);
void f_15d124(void *, int, int, int);
void f_15cef8(void *, int, int);
void f_15ced4(void *, int, int);
void f_046878(char *);
void f_046c78(char *);
void f_04a610(void *);
void SwgMovieInit(void *);
void _ZdlPv(void *);

/* @implements 0x0453d0 us f_0453d0
   WHAT IT DOES: if the global at D_241000 is set, calls f_04d8a4. */
void f_0453d0(void) {
    if (D_241000) f_04d8a4();
}

/* @implements 0x04559c us f_04559c
   WHAT IT DOES: calls f_118738(7, 1), then GuEnable(1) and GuEnable(6). */
void f_04559c(void) {
    f_118738(7, 1);
    GuEnable(1);
    GuEnable(6);
}

/* @implements 0x0455cc us f_0455cc
   WHAT IT DOES: calls ClearScreen(4). */
void f_0455cc(void) {
    ClearScreen(4);
}

/* @implements 0x04637c us f_04637c
   WHAT IT DOES: passes its second argument to SendTextureToGe with a zero second argument. */
void f_04637c(void *self, void *x) {
    (void)self;
    SendTextureToGe(x, 0);
}

/* @implements 0x04639c us f_04639c
   WHAT IT DOES: returns immediately. */
void f_04639c(void *self) {
    (void)self;
}

/* @implements 0x046684 us f_046684
   WHAT IT DOES: zeroes the words at offsets 24, 0 and 4 of the object, then calls f_04670c on it. */
void f_046684(int *s) {
    s[0] = 0;
    s[1] = 0;
    s[6] = 0;
    f_04670c(s);
}

/* @implements 0x0466ac us f_0466ac
   WHAT IT DOES: zeroes the words at offsets 24, 0 and 4 of the object, then calls f_04670c on it. */
void f_0466ac(int *s) {
    s[0] = 0;
    s[1] = 0;
    s[6] = 0;
    f_04670c(s);
}

/* @implements 0x0466d4 us f_0466d4
   WHAT IT DOES: calls f_0467ec on the object. */
void f_0466d4(void *s) {
    f_0467ec(s);
}

/* @implements 0x0466f0 us f_0466f0
   WHAT IT DOES: calls f_0467ec on the object. */
void f_0466f0(void *s) {
    f_0467ec(s);
}

/* @implements 0x04686c us f_04686c
   WHAT IT DOES: stores the value into the word at offset 408 of the object the first word points to. */
void f_04686c(char **self, int v) {
    *(int *)(*self + 408) = v;
}

/* @implements 0x046878 us f_046878
   WHAT IT DOES: calls f_07d76c with the object pointer loaded from the first word of the object. */
void f_046878(char *s) {
    f_07d76c(*(void **)s);
}

/* @implements 0x0468e8 us SwgSetText
   WHAT IT DOES: sets the byte flag at offset 908 and calls f_07d89c on the object held in the first word. */
void SwgSetText(char *s) {
    void *o = *(void **)s;
    s[908] = 1;
    f_07d89c(o);
}

/* @implements 0x046910 us f_046910
   WHAT IT DOES: sets the byte flag at offset 908 and calls f_07d948 on the object held in the first word. */
void f_046910(char *s) {
    void *o = *(void **)s;
    s[908] = 1;
    f_07d948(o);
}

/* @implements 0x046938 us f_046938
   WHAT IT DOES: sets the byte flag at offset 908 and calls f_07da28 on the object held in the first word. */
void f_046938(char *s) {
    void *o = *(void **)s;
    s[908] = 1;
    f_07da28(o);
}

/* @implements 0x046960 us f_046960
   WHAT IT DOES: calls f_07dacc on the object with the arguments rotated, and stores its result through the pointer argument a2. */
void f_046960(char *s, int a1, int *a2, int a3, int t0) {
    *a2 = f_07dacc(*(void **)s, a3, a1, t0);
}

/* @implements 0x046c78 us f_046c78
   WHAT IT DOES: clears the byte flag at offset 908 and the word at offset 20. */
void f_046c78(char *s) {
    *(int *)(s + 20) = 0;
    s[908] = 0;
}

/* @implements 0x046c84 us f_046c84
   WHAT IT DOES: returns the word at offset 20 of the object. */
int f_046c84(char *s) {
    return *(int *)(s + 20);
}

/* @implements 0x049b38 us f_049b38
   WHAT IT DOES: sets the word at offset 8 to -1, calls f_046c78 on the object at offset 24, then calls f_0454d4 on the sub-object at offset 12. */
void f_049b38(char *s) {
    *(int *)(s + 8) = -1;
    f_046c78(*(char **)(s + 24));
    f_0454d4(s + 12);
}

/* @implements 0x049b74 us f_049b74
   WHAT IT DOES: calls GuEnable(1). */
void f_049b74(void) {
    GuEnable(1);
}

/* @implements 0x04a500 us f_04a500
   WHAT IT DOES: calls the function pointer in the word at offset 8 with the second argument and returns its result; returns the (null) pointer value itself, zero, when there is none. */
int f_04a500(char *s, void *a1) {
    int r = *(int *)(s + 8);
    if (r)
        r = ((int (*)(void *))r)(a1);
    return r;
}

/* @implements 0x04a530 us f_04a530
   WHAT IT DOES: calls the function pointer in the word at offset 12 with the second argument and returns its result; returns the (null) pointer value itself, zero, when there is none. */
int f_04a530(char *s, void *a1) {
    int r = *(int *)(s + 12);
    if (r)
        r = ((int (*)(void *))r)(a1);
    return r;
}

/* @implements 0x04a560 us f_04a560
   WHAT IT DOES: stores the vtable address AnCSwgSubVtable into the first word of the object. */
void f_04a560(void **self) {
    *self = AnCSwgSubVtable;
}

/* @implements 0x04a570 us f_04a570
   WHAT IT DOES: stores the vtable address AnCSwgSubVtable into the first word of the object. */
void f_04a570(void **self) {
    *self = AnCSwgSubVtable;
}

/* @implements 0x04a580 us f_04a580
   WHAT IT DOES: stores the vtable address AnCSwgSubVtable into the first word of the object. */
void f_04a580(void **self) {
    *self = AnCSwgSubVtable;
}

/* @implements 0x04a590 us _ZN2An7CSwgSubD1Ev
   WHAT IT DOES: stores the vtable address AnCSwgSubVtable into the first word of the object. */
void AnCSwgSub_dtor(void **self) __asm__("_ZN2An7CSwgSubD1Ev");
void AnCSwgSub_dtor(void **self) {
    *self = AnCSwgSubVtable;
}

/* @implements 0x04a5a0 us _ZN2An7CSwgSubD0Ev
   WHAT IT DOES: deleting destructor: stores the vtable address AnCSwgSubVtable into the object and calls operator delete on it. */
void AnCSwgSub_deleting_dtor(void **self) __asm__("_ZN2An7CSwgSubD0Ev");
void AnCSwgSub_deleting_dtor(void **self) {
    *self = AnCSwgSubVtable;
    _ZdlPv(self);
}

/* @implements 0x04a5c8 us f_04a5c8
   WHAT IT DOES: returns immediately. */
void f_04a5c8(void *self) {
    (void)self;
}

/* @implements 0x04a5d0 us f_04a5d0
   WHAT IT DOES: returns immediately. */
void f_04a5d0(void *self) {
    (void)self;
}

/* @implements 0x04a5d8 us f_04a5d8
   WHAT IT DOES: calls SwgMovieInit on the object. */
void f_04a5d8(void *s) {
    SwgMovieInit(s);
}

/* @implements 0x04a5f4 us SwgMovieConstruct
   WHAT IT DOES: calls SwgMovieInit on the object. */
void SwgMovieConstruct(void *s) {
    SwgMovieInit(s);
}

/* @implements 0x04a610 us f_04a610
   WHAT IT DOES: returns immediately. */
void f_04a610(void *self) {
    (void)self;
}

/* @implements 0x04a618 us SwgMovieDestruct
   WHAT IT DOES: returns immediately. */
void SwgMovieDestruct(void *self) {
    (void)self;
}

/* @implements 0x04a620 us SwgMovieInit
   WHAT IT DOES: sets the byte flag at offset 24 and clears the words at offsets 0 to 20 and 28 of the object. */
void SwgMovieInit(void *obj) {
    char *s = (char *)obj;
    int *p = (int *)obj;
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[4] = 0;
    p[5] = 0;
    p[7] = 0;
    s[24] = 1;
}

/* @implements 0x04ad30 us SwgMovieRestart
   WHAT IT DOES: clears the word at offset 16 and calls f_15ba88 on the object held in the first word. */
void SwgMovieRestart(char *s) {
    void *o = *(void **)s;
    *(int *)(s + 16) = 0;
    f_15ba88(o);
}

/* @implements 0x04b234 us f_04b234
   WHAT IT DOES: returns immediately. */
void f_04b234(void *self) {
    (void)self;
}

/* @implements 0x04b23c us SwgMovieSetTextureTable
   WHAT IT DOES: stores the argument into the word at offset 20 of the record at offset 224 of the object the first word points to. */
void SwgMovieSetTextureTable(char *s, int a1) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    *(int *)(q + 20) = a1;
}

/* @implements 0x04b24c us f_04b24c
   WHAT IT DOES: returns the word at offset 20 of the record at offset 224 of the object the first word points to. */
int f_04b24c(char *s) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    return *(int *)(q + 20);
}

/* @implements 0x04b25c us SwgMovieAttachMessageText
   WHAT IT DOES: calls f_046878 on the object pointer at offset 24 of the record at offset 224 of the object the first word points to. */
void SwgMovieAttachMessageText(char *s) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    f_046878(*(char **)(q + 24));
}

/* @implements 0x04b280 us SwgMovieGetTextDrawer
   WHAT IT DOES: returns the word at offset 24 of the record at offset 224 of the object the first word points to. */
int SwgMovieGetTextDrawer(char *s) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    return *(int *)(q + 24);
}

/* @implements 0x04b290 us f_04b290
   WHAT IT DOES: calls f_15bd20 on the object with the constant 1.0f. */
void f_04b290(char *s) {
    f_15bd20(*(void **)s, 1.0f);
}

/* @implements 0x04b2b4 us f_04b2b4
   WHAT IT DOES: calls f_15bee8 on the object with a zero second argument. */
void f_04b2b4(char *s) {
    f_15bee8(*(void **)s, 0);
}

/* @implements 0x04b2d4 us f_04b2d4
   WHAT IT DOES: when the argument is non-zero, sets the byte at offset 1 of the object held in the first word to 1; otherwise clears the byte at offset 1 of the object itself. */
void f_04b2d4(char *s, int a1) {
    char *p = *(char **)s;
    if (a1) {
        p[1] = 1;
    } else {
        p[1] = 0;
    }
}

struct L04b2f0 {
    int a;
    float b;
    float c;
    bool d;
};

/* @implements 0x04b2f0 us f_04b2f0
   WHAT IT DOES: builds a local record {1, x, y, false} from its two float arguments and passes it to f_15bbac with the object. */

void f_04b2f0(char *s, float x, float y) {
    L04b2f0 l;
    l.a = 1;
    l.b = x;
    l.c = y;
    l.d = false;
    f_15bbac(*(void **)s, &l);
}

/* @implements 0x04b324 us f_04b324
   WHAT IT DOES: calls f_15c07c on the object with the constant 3 and the argument. */
void f_04b324(char *s, int a1) {
    f_15c07c(*(void **)s, 3, a1);
}

/* @implements 0x04b348 us f_04b348
   WHAT IT DOES: calls f_15c870 on the object with the argument and a zero third argument. */
void f_04b348(char *s, int a1) {
    f_15c870(*(void **)s, a1, 0);
}

/* @implements 0x04b444 us f_04b444
   WHAT IT DOES: calls f_15ca34 on the object with the argument and a zero third argument. */
void f_04b444(char *s, int a1) {
    f_15ca34(*(void **)s, a1, 0);
}

/* @implements 0x04b4b4 us f_04b4b4
   WHAT IT DOES: calls f_15d2e4 on the object with the argument, the second argument truncated to a byte, and a zero fourth argument. */
void f_04b4b4(char *s, int a1, int a2) {
    f_15d2e4(*(void **)s, a1, (unsigned char)a2, 0);
}

/* @implements 0x04b528 us f_04b528
   WHAT IT DOES: calls f_15d0ac on the object with the three arguments, the last one as a boolean. */
void f_04b528(char *s, int a1, int a2, int a3) {
    f_15d0ac(*(void **)s, a1, a2, a3 != 0);
}

/* @implements 0x04b5a8 us f_04b5a8
   WHAT IT DOES: calls f_15d124 on the object with the three arguments, the last one as a boolean. */
void f_04b5a8(char *s, int a1, int a2, int a3) {
    f_15d124(*(void **)s, a1, a2, a3 != 0);
}

/* @implements 0x04b644 us f_04b644
   WHAT IT DOES: calls f_15cef8 on the object with the argument and the second argument as a boolean. */
void f_04b644(char *s, int a1, int a2) {
    f_15cef8(*(void **)s, a1, a2 != 0);
}

/* @implements 0x04b6b4 us f_04b6b4
   WHAT IT DOES: calls f_15ced4 on the object with the argument and the second argument as a boolean. */
void f_04b6b4(char *s, int a1, int a2) {
    f_15ced4(*(void **)s, a1, a2 != 0);
}

/* @implements 0x04b8a0 us SwgMovieSetCallback
   WHAT IT DOES: when the record at offset 228 of the object the first word points to is present and the word at offset 8 of the object is set, stores the two arguments into that record at offsets 12 and 8. */
void SwgMovieSetCallback(char *s, int a1, int a2) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 228);
    if (!q) return;
    if (!*(void **)(s + 8)) return;
    *(int *)(q + 8) = a1;
    *(int *)(q + 12) = a2;
}

/* @implements 0x04b95c us f_04b95c
   WHAT IT DOES: calls f_04a610 on the object. */
void f_04b95c(void *s) {
    f_04a610(s);
}

/* @implements 0x04b978 us MovieDestruct
   WHAT IT DOES: calls f_04a610 on the object. */
void MovieDestruct(void *s) {
    f_04a610(s);
}

/* @implements 0x04b994 us MovieInit
   WHAT IT DOES: calls SwgMovieInit on the object, then clears the words at offsets 48, 36 and 40. */
void MovieInit(char *s) {
    SwgMovieInit(s);
    *(int *)(s + 36) = 0;
    *(int *)(s + 40) = 0;
    *(int *)(s + 48) = 0;
}

/* @implements 0x04c07c us f_04c07c
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the second argument at offset 168 of the element of the 172-byte array at offset 36. */
void f_04c07c(char *s, int a1, int a2) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(int *)(e + 168) = a2;
    }
}

/* @implements 0x04c104 us f_04c104
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the second argument at offset 132 of the element of the 172-byte array at offset 36. */
void f_04c104(char *s, int a1, int a2) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(int *)(e + 132) = a2;
    }
}

/* @implements 0x04c130 us SpriteGroupSetBarCells
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the third and second arguments at offsets 160 and 156 of the element of the 172-byte array at offset 36. */
void SpriteGroupSetBarCells(char *s, int a1, int a2, int a3) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(int *)(e + 156) = a2;
        *(int *)(e + 160) = a3;
    }
}

/* @implements 0x04c248 us SpriteGroupShow
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the second argument as a byte at offset 136 of the element of the 172-byte array at offset 36. */
void SpriteGroupShow(char *s, int a1, int a2) {
    unsigned char b = (unsigned char)a2;
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(unsigned char *)(e + 136) = b;
    }
}

/* @implements 0x04c388 us f_04c388
   WHAT IT DOES: when the count at offset 32 is at least the index, reads the floats at offsets 8 and 12 of the element of the 172-byte array at offset 36 and stores them through the two pointer arguments when those are non-null. */
void f_04c388(char *s, int a1, float *a2, float *a3) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        float f0 = *(float *)(e + 8);
        float f1 = *(float *)(e + 12);
        if (a2) *a2 = f0;
        if (a3) *a3 = f1;
    }
}

/* @implements 0x04d110 us f_04d110
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the second argument at offset 124 of the element of the 172-byte array at offset 36. */
void f_04d110(char *s, int a1, int a2) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(int *)(e + 124) = a2;
    }
}

/* @implements 0x04d13c us f_04d13c
   WHAT IT DOES: returns the word at offset 124 of the element of the 172-byte array at offset 36, or -1 when the index is past the count at offset 32. */
int f_04d13c(char *s, int a1) {
    int r = -1;
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        r = *(int *)(e + 124);
    }
    return r;
}

/* @implements 0x04d16c us f_04d16c
   WHAT IT DOES: when the count at offset 32 is at least the index, sets the byte flag at offset 164 of the element of the 172-byte array at offset 36 to 1. */
void f_04d16c(char *s, int a1) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(unsigned char *)(e + 164) = 1;
    }
}

}  // extern "C"

}  // namespace swgA

/* ---- swgB ---- */
/* TU 117 fragment swgB: retail 0x04d19c..0x04ffc4 (Flash/ActionScript player, ASContext and
   property-handler classes). Small accessors, vtable stores, empty destructors and thunks first,
   then the larger bodies. */

#define FLD(T, p, o) (*(T *)((char *)(p) + (o)))

namespace swgB {

struct GuardE { ~GuardE() {} };

extern "C" {

extern char SwgMemoryBaseVtable[];
extern char SwgVariableBaseVtable[];
extern char SwgRendererVtable[];
extern char SwgSoundControllerVtable[];
extern char SwgCallbackVtable[];
extern char AnCASContextVtable[];

void GuEnable(int);
void EndCallList(void);
void f_04d68c(int, int);
void *SwgHeapAlloc(void *);
void SwgHeapFree(void *);
void f_05d6dc(void *);
void f_05e2c4(void *);
void _ZdlPv(void *);
void BeginCallList(void);
void GuDisable(int);
void GuBlendFunc(int, int, int, int, int);
void f_0466ac(void *);
void f_0466f0(void *);
void f_05e1b4(void *);
void f_04e930(void *, char *);
void SwgHandleReset(char *);
void f_04e6d0(char *);
void f_04ee08(char *, char *);
void f_04ee68(char *, char *);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern int D_291424;
extern char D_291400[];
extern char D_24100c[];
extern char ASSObjectVtable[];
extern char ASNullVtable[];

/* @implements 0x04d19c us f_04d19c
   WHAT IT DOES: when the index a1 is not below the count at +32, sets the byte at +164 of the
   172-byte entry a1 in the array at +36 to 2. */
void f_04d19c(void *self, int a1) {
    if (!(FLD(int, self, 32) < a1)) {
        unsigned char *b = (unsigned char *)FLD(char *, self, 36) + a1 * 172;
        b[164] = 2;
    }
}

/* @implements 0x04d3b4 us MovieDrawState
   WHAT IT DOES: calls GuEnable(1) and then EndCallList(). */
void MovieDrawState(void) {
    GuEnable(1);
    EndCallList();
}

/* @implements 0x04d708 us f_04d708
   WHAT IT DOES: calls f_04d68c(1, 0xffff). */
void f_04d708(void) {
    f_04d68c(1, 0xffff);
}

/* @implements 0x04d728 us f_04d728
   WHAT IT DOES: calls f_04d68c(0, 0xffff). */
void f_04d728(void) {
    f_04d68c(0, 0xffff);
}

/* @implements 0x04d748 us _ZN3swg10MemoryBaseD1Ev
   WHAT IT DOES: stores the vtable address SwgMemoryBaseVtable into the object (constructor body with no
   base or members). */
void SwgMemoryBase_dtor(void *self) __asm__("_ZN3swg10MemoryBaseD1Ev");
void SwgMemoryBase_dtor(void *self) {
    *(void **)self = SwgMemoryBaseVtable;
}

/* @implements 0x04d758 us _ZN3swg10MemoryBaseD0Ev
   WHAT IT DOES: stores the vtable address SwgMemoryBaseVtable into the object, then frees the object
   with operator delete (deleting destructor). */
void SwgMemoryBase_deleting_dtor(void *self) __asm__("_ZN3swg10MemoryBaseD0Ev");
void SwgMemoryBase_deleting_dtor(void *self) {
    *(void **)self = SwgMemoryBaseVtable;
    _ZdlPv(self);
}

/* @implements 0x04d780 us f_04d780
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void f_04d780(void *self, int v) {
    FLD(int, self, 4) = v;
}

/* @implements 0x04d788 us f_04d788
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void f_04d788(void *self, int v) {
    FLD(int, self, 4) = v;
}

/* @implements 0x04d790 us f_04d790
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void f_04d790(void *self, int v) {
    FLD(int, self, 4) = v;
}

/* @implements 0x04d798 us _ZN3swg12VariableBaseD1Ev
   WHAT IT DOES: stores the vtable address SwgVariableBaseVtable into the object. */
void SwgVariableBase_dtor(void *self) __asm__("_ZN3swg12VariableBaseD1Ev");
void SwgVariableBase_dtor(void *self) {
    *(void **)self = SwgVariableBaseVtable;
}

/* @implements 0x04d7a8 us _ZN3swg12VariableBaseD0Ev
   WHAT IT DOES: stores the vtable address SwgVariableBaseVtable into the object, then frees the object
   with operator delete (deleting destructor). */
void SwgVariableBase_deleting_dtor(void *self) __asm__("_ZN3swg12VariableBaseD0Ev");
void SwgVariableBase_deleting_dtor(void *self) {
    *(void **)self = SwgVariableBaseVtable;
    _ZdlPv(self);
}

/* @implements 0x04d7d0 us f_04d7d0
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04d7d0(void *self) {
    (void)self;
}

/* @implements 0x04d7d8 us f_04d7d8
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04d7d8(void *self) {
    (void)self;
}

/* @implements 0x04d7e0 us f_04d7e0
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04d7e0(void *self) {
    (void)self;
}

/* @implements 0x04d7e8 us f_04d7e8
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04d7e8(void *self) {
    (void)self;
}

/* @implements 0x04d7f0 us f_04d7f0
   WHAT IT DOES: returns 0. */
int f_04d7f0(void) {
    return 0;
}

/* @implements 0x04d7f8 us f_04d7f8
   WHAT IT DOES: returns 0. */
int f_04d7f8(void) {
    return 0;
}

/* @implements 0x04d800 us f_04d800
   WHAT IT DOES: returns the float constant 0.0. */
float f_04d800(void) {
    return 0.0f;
}

/* @implements 0x04d80c us f_04d80c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04d80c(void *self) {
    (void)self;
}

/* @implements 0x04d814 us f_04d814
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04d814(void *self) {
    (void)self;
}

/* @implements 0x04d81c us f_04d81c
   WHAT IT DOES: returns 1. */
int f_04d81c(void) {
    return 1;
}

/* @implements 0x04d824 us f_04d824
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04d824(void *self) {
    (void)self;
}

/* @implements 0x04db8c us _ZN2An12CSwgRendererD1Ev
   WHAT IT DOES: stores the vtable address SwgRendererVtable into the object. */
void AnCSwgRenderer_dtor(void *self) __asm__("_ZN2An12CSwgRendererD1Ev");
void AnCSwgRenderer_dtor(void *self) {
    *(void **)self = SwgRendererVtable;
}

/* @implements 0x04db9c us _ZN2An12CSwgRendererD0Ev
   WHAT IT DOES: stores the vtable address SwgRendererVtable into the object, then frees it with
   operator delete (deleting destructor). */
void AnCSwgRenderer_deleting_dtor(void *self) __asm__("_ZN2An12CSwgRendererD0Ev");
void AnCSwgRenderer_deleting_dtor(void *self) {
    *(void **)self = SwgRendererVtable;
    _ZdlPv(self);
}

/* @implements 0x04dbc4 us f_04dbc4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dbc4(void *self) {
    (void)self;
}

/* @implements 0x04dbcc us f_04dbcc
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dbcc(void *self) {
    (void)self;
}

/* @implements 0x04dbd4 us f_04dbd4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dbd4(void *self) {
    (void)self;
}

/* @implements 0x04dbdc us f_04dbdc
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dbdc(void *self) {
    (void)self;
}

/* @implements 0x04dbe4 us f_04dbe4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dbe4(void *self) {
    (void)self;
}

/* @implements 0x04dbec us _ZN2An13CSwgRenderer2D1Ev
   WHAT IT DOES: stores the vtable address SwgRendererVtable into the object. */
void AnCSwgRenderer2_dtor(void *self) __asm__("_ZN2An13CSwgRenderer2D1Ev");
void AnCSwgRenderer2_dtor(void *self) {
    *(void **)self = SwgRendererVtable;
}

/* @implements 0x04dbfc us _ZN2An13CSwgRenderer2D0Ev
   WHAT IT DOES: stores the vtable address SwgRendererVtable into the object, then frees it with
   operator delete (deleting destructor). */
void AnCSwgRenderer2_deleting_dtor(void *self) __asm__("_ZN2An13CSwgRenderer2D0Ev");
void AnCSwgRenderer2_deleting_dtor(void *self) {
    *(void **)self = SwgRendererVtable;
    _ZdlPv(self);
}

/* @implements 0x04dc24 us f_04dc24
   WHAT IT DOES: sets the word at offset 32 of the object to 0. */
void f_04dc24(void *self) {
    FLD(int, self, 32) = 0;
}

/* @implements 0x04dc2c us f_04dc2c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dc2c(void *self) {
    (void)self;
}

/* @implements 0x04dc34 us f_04dc34
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dc34(void *self) {
    (void)self;
}

/* @implements 0x04dc3c us f_04dc3c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dc3c(void *self) {
    (void)self;
}

/* @implements 0x04dc44 us f_04dc44
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dc44(void *self) {
    (void)self;
}

/* @implements 0x04dc4c us f_04dc4c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dc4c(void *self) {
    (void)self;
}

/* @implements 0x04dc54 us f_04dc54
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dc54(void *self) {
    (void)self;
}

/* @implements 0x04dc5c us f_04dc5c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dc5c(void *self) {
    (void)self;
}

/* @implements 0x04dc64 us _ZN2An19CSwgSoundControllerD0Ev
   WHAT IT DOES: stores the vtable address SwgSoundControllerVtable into the object, then frees it with
   operator delete (deleting destructor). */
void AnCSwgSoundController_deleting_dtor(void *self) __asm__("_ZN2An19CSwgSoundControllerD0Ev");
void AnCSwgSoundController_deleting_dtor(void *self) {
    *(void **)self = SwgSoundControllerVtable;
    _ZdlPv(self);
}

/* @implements 0x04dc8c us _ZN2An19CSwgSoundControllerD1Ev
   WHAT IT DOES: stores the vtable address SwgSoundControllerVtable into the object. */
void AnCSwgSoundController_dtor(void *self) __asm__("_ZN2An19CSwgSoundControllerD1Ev");
void AnCSwgSoundController_dtor(void *self) {
    *(void **)self = SwgSoundControllerVtable;
}

/* @implements 0x04dc9c us f_04dc9c
   WHAT IT DOES: returns 0. */
int f_04dc9c(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04dca4 us f_04dca4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dca4(void *self) {
    (void)self;
}

/* @implements 0x04dcac us f_04dcac
   WHAT IT DOES: returns 0. */
int f_04dcac(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04dcb4 us f_04dcb4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dcb4(void *self) {
    (void)self;
}

/* @implements 0x04dcbc us _ZN2An12CSwgCallBackD1Ev
   WHAT IT DOES: stores the vtable address SwgCallbackVtable into the object. */
void AnCSwgCallBack_dtor(void *self) __asm__("_ZN2An12CSwgCallBackD1Ev");
void AnCSwgCallBack_dtor(void *self) {
    *(void **)self = SwgCallbackVtable;
}

/* @implements 0x04dccc us _ZN2An12CSwgCallBackD0Ev
   WHAT IT DOES: stores the vtable address SwgCallbackVtable into the object, then frees it with
   operator delete (deleting destructor). */
void AnCSwgCallBack_deleting_dtor(void *self) __asm__("_ZN2An12CSwgCallBackD0Ev");
void AnCSwgCallBack_deleting_dtor(void *self) {
    *(void **)self = SwgCallbackVtable;
    _ZdlPv(self);
}

/* @implements 0x04dcf4 us f_04dcf4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dcf4(void *self) {
    (void)self;
}

/* @implements 0x04dcfc us f_04dcfc
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dcfc(void *self) {
    (void)self;
}

/* @implements 0x04dd04 us f_04dd04
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dd04(void *self) {
    (void)self;
}

/* @implements 0x04dd0c us f_04dd0c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04dd0c(void *self) {
    (void)self;
}

/* @implements 0x04de00 us f_04de00
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04de00(void *self) {
    (void)self;
}

/* @implements 0x04de08 us f_04de08
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04de08(void *self) {
    (void)self;
}

/* @implements 0x04df90 us f_04df90
   WHAT IT DOES: returns 0. */
int f_04df90(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04df98 us f_04df98
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04df98(void *self) {
    (void)self;
}

/* @implements 0x04e638 us f_04e638
   WHAT IT DOES: if the second argument is non-null, passes it to SwgHeapFree. */
void f_04e638(void *self, void *a1) {
    (void)self;
    if (a1) {
        SwgHeapFree(a1);
    }
}

/* @implements 0x04e65c us f_04e65c
   WHAT IT DOES: destroys a range [first,last) of 56-byte elements: for each, runs the (trivial)
   element destructor loop over its inner vector of 36-byte records (words +12..+16).
   HOW: nested loops; the inner one has an empty body but the compiler keeps it.
   WAITS: no
   entry: a0 = first, a1 = last; exit: none. */
void f_04e65c(char *a0, char *a1) {
    for (; a0 != a1; a0 += 56) {
        char *e = FLD(char *, a0, 16);
        char *p = FLD(char *, a0, 12);
        for (; p != e; p += 36) {
        }
    }
}

/* @implements 0x04e694 us f_04e694
   WHAT IT DOES: allocates a 12-byte node, stores it in the object at +4, and makes it a
   self-linked node (its words at 0 and +4 point at itself).
   Remaining difference: 4/15 words differ, first at +0x24; size 52 vs 60. */
struct GuardC694 {
    int a;
    void *b;
    GuardE m;
    GuardC694() {
        void *p = SwgHeapAlloc((void *)12);
        b = p;
        *(void **)p = p;
        FLD(void *, p, 4) = p;
    }
};
inline void *operator new(unsigned, void *p) { return p; }
void f_04e694(void *self) {
    new (self) GuardC694;
}

/* @implements 0x04e8c0 us _ZN3swg12VariableBaseD2Ev
   WHAT IT DOES: stores the vtable address SwgVariableBaseVtable into the object.
   */
void SwgVariableBase_base_dtor(void *self) __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgVariableBase_base_dtor(void *self) {
    GuardE g;
    *(void **)self = SwgVariableBaseVtable;
}

/* @implements 0x04ebf4 us f_04ebf4
   WHAT IT DOES: allocates a node for the pointer a1+4, stores that pointer in the node and
   returns the node address plus 4.
   Remaining difference: 10/15 words differ, first at +0x0; size 52 vs 60. */
char *f_04ebf4(void *a0, char *a1) {
    (void)a0;
    GuardE g;
    char *s0 = a1 + 4;
    char *v0 = (char *)SwgHeapAlloc(s0);
    *(char **)v0 = s0;
    return v0 + 4;
}

/* @implements 0x04eec0 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEED1Ev
   WHAT IT DOES: stores the vtable address AnCASContextVtable into the object, then calls the base
   destructor f_05d6dc (declared throw() so the guard needs no landing pad). */
extern "C" void f_05d6dc_nt(void *) throw() __asm__("f_05d6dc");
void AnCASContext_dtor(void *self) __asm__("_ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEED1Ev");
void AnCASContext_dtor(void *self) {
    GuardE g;
    *(void **)self = AnCASContextVtable;
    f_05d6dc_nt(self);
}

/* @implements 0x04eee8 us SwgHeapFreeNoThrow
   WHAT IT DOES: calls SwgHeapFree on the object; a throw() function, so the exception path is
   __cxa_call_unexpected.
   */
void SwgHeapFreeNoThrow(void *self) throw() {
    GuardE g;
    SwgHeapFree(self);
}

/* @implements 0x04f1cc us f_04f1cc
   WHAT IT DOES: returns 13. */
int f_04f1cc(void *self) {
    (void)self;
    return 13;
}

/* @implements 0x04f1d4 us f_04f1d4
   WHAT IT DOES: returns the string "propertyhandler".
   Remaining difference: the code matches, but in the whole object file the literal is followed by
   another part's "sound..." string where retail has a zero word; the literals between 0x04ffc4
   and 0x05c698 are not written yet. */
const char *f_04f1d4(void *self) {
    (void)self;
    return "propertyhandler";
}

/* @implements 0x04f228 us f_04f228
   WHAT IT DOES: returns 0. */
int f_04f228(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04f230 us f_04f230
   WHAT IT DOES: returns the word at offset 40 of the object. */
int f_04f230(void *self) {
    return FLD(int, self, 40);
}

/* @implements 0x04f238 us f_04f238
   WHAT IT DOES: returns the word at offset 4 of the object. */
int f_04f238(void *self) {
    return FLD(int, self, 4);
}

/* @implements 0x04f240 us f_04f240
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void f_04f240(void *self, int v) {
    FLD(int, self, 4) = v;
}

/* @implements 0x04f858 us f_04f858
   WHAT IT DOES: calls f_05e2c4 on the object's sub-object at offset 8. */
void f_04f858(char *self) {
    f_05e2c4(self + 8);
}

/* @implements 0x04ff50 us f_04ff50
   WHAT IT DOES: returns 0. */
int f_04ff50(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04ff58 us f_04ff58
   WHAT IT DOES: returns 0. */
int f_04ff58(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04ff60 us f_04ff60
   WHAT IT DOES: calls the virtual function in vtable slot 23 of the object and returns its
   int result converted to double. */
double f_04ff60(void *self) {
    void **vt = *(void ***)self;
    int r = ((int (*)(void *))vt[23])(self);
    return (double)r;
}

/* @implements 0x04ff8c us f_04ff8c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04ff8c(void *self) {
    (void)self;
}

/* @implements 0x04ff94 us f_04ff94
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04ff94(void *self) {
    (void)self;
}

/* @implements 0x04ff9c us f_04ff9c
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04ff9c(void *self) {
    (void)self;
}

/* @implements 0x04ffa4 us f_04ffa4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04ffa4(void *self) {
    (void)self;
}

/* @implements 0x04ffac us f_04ffac
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04ffac(void *self) {
    (void)self;
}

/* @implements 0x04ffb4 us f_04ffb4
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04ffb4(void *self) {
    (void)self;
}

/* @implements 0x04ffbc us f_04ffbc
   WHAT IT DOES: empty body (an empty virtual function). */
void f_04ffbc(void *self) {
    (void)self;
}

/* @implements 0x04d1cc us f_04d1cc
   WHAT IT DOES: for entry a1 of the 172-byte entry array at +36 (when a1 does not exceed the count
   at +32), writes the difference of two float pairs into a2 and a3 when those pointers are
   non-null.
   HOW: the object pointer is reused as the entry pointer. The function is declared to return
   an int it never sets (it falls off the end), so the compiler keeps v0 live and leaves the
   branch delay slots unfilled, as retail does.
   WAITS: no
   entry: a0 = object, a1 = entry index, a2/a3 = optional float outputs; exit: v0 undefined. */
int f_04d1cc(char *p, int a1, float *a2, float *a3) {
    if (FLD(int, p, 32) >= a1) {
        p = FLD(char *, p, 36);
        p += a1 * 172;
        if (a2) {
            *a2 = FLD(float, p, 96) - FLD(float, p, 92);
        }
        if (a3) {
            *a3 = FLD(float, p, 116) - FLD(float, p, 108);
        }
    }
}

/* @implements 0x04d350 us MovieDrawBegin
   WHAT IT DOES: calls BeginCallList, then GuDisable with the values 5, 7, 9, 10 and 1, then GuBlendFunc
   with (0, 2, 3, 0, 0), and finally GuEnable(4). */
void MovieDrawBegin(void) {
    BeginCallList();
    GuDisable(5);
    GuDisable(7);
    GuDisable(9);
    GuDisable(10);
    GuDisable(1);
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
}

/* @implements 0x04d648 us MovieFreeBlock
   WHAT IT DOES: clears the word at +48; if the block handle at +36 is non-zero, frees it
   (SwgHeapFree); then clears the handle.
   HOW: the handle is tested as an int, so the compiler predicts the test false and puts the call
   out of line (a pointer test would predict it true and keep the call inline).
   WAITS: no
   entry: a0 = object; exit: none. */
void MovieFreeBlock(char *self) {
    int v = FLD(int, self, 36);
    FLD(int, self, 48) = 0;
    if (v) {
        SwgHeapFree((void *)v);
    }
    FLD(int, self, 36) = 0;
}

/* @implements 0x04d68c us f_04d68c
   WHAT IT DOES: calls f_0466ac on the global D_24100c when a0 is 1 and a1 is 0xffff; calls f_0466f0
   on it when a0 is 0 and a1 is 0xffff.
   Remaining difference: 2/31 words differ, first at +0x1c; size 124 vs 124. */
void f_04d68c(int a0, int a1) {
    if ((a1 == 0xffff) & (a0 == 1)) {
        f_0466ac(D_24100c);
    }
    if ((a1 == 0xffff) & (a0 == 0)) {
        f_0466f0(D_24100c);
    }
}

/* @draft 0x04d82c us SwgHeapSizeClass
   WHAT IT DOES: returns the bit index of the most significant set bit of the argument minus the bins' base (dlmalloc 2.7's bin index: n and m are the shift counts, x & ~(x >> 1) picks the last two bits), compared against the limit at D_291424; returns 0 for 0 and -1 at or above the limit.
   Remaining difference (7 of 30 words, 116 vs 120 bytes): written in the library's n/m/x form the allocation matches up to the tail; retail keeps the clamped index in a1 and copies it to v0 (`move v0,a1` after a branch-likely `li a1,-1`), here the index is computed straight into v0 (a separate result variable is merged by copy propagation). */
int SwgHeapSizeClass(unsigned x) {
    unsigned n, m;
    int r = 0;
    n = ((x - 0x100) >> 16) & 8;
    if (x != 0) {
        x <<= n;
        m = ((x - 0x1000) >> 16) & 4;
        n += m;
        x <<= m;
        m = ((x - 0x4000) >> 16) & 2;
        n += m;
        x = (x << m) >> 14;
        int k = 13 - n + (x & ~(x >> 1));
        if (k >= D_291424) {
            k = -1;
        }
        r = k;
    }
    return r;
}

/* @implements 0x04e6d0 us f_04e6d0
   WHAT IT DOES: destroys a red-black tree: when the count at +8 is non-zero, erases the nodes below the header (f_04e930) and resets the header to the empty state; then frees the header node (SwgHeapFree).
   HOW: the base class (the header owner) has an empty-destructor base, which gives retail's second landing pad (a bare jump to the resume call); the header is freed through an inline function so the argument is a pseudo and sched1 hoists its load above the exception-pointer copy in the pad.
   WAITS: no
   entry: a0 = tree; exit: none */
struct Em04e6d0 { ~Em04e6d0() {} };
static inline void Free04e6d0(void *p) { SwgHeapFree(p); }
struct TreeNode04e6d0 { int color; TreeNode04e6d0 *parent; TreeNode04e6d0 *left; TreeNode04e6d0 *right; };
struct TreeBase04e6d0 : Em04e6d0 {
    int pad;
    TreeNode04e6d0 *header;
    ~TreeBase04e6d0() { Free04e6d0(header); }
};
struct Tree04e6d0 : TreeBase04e6d0 {
    int count;
    ~Tree04e6d0() {
        if (count != 0) {
            f_04e930(this, (char *)header->parent);
            header->left = header;
            header->parent = 0;
            header->right = header;
            count = 0;
        }
    }
};
void f_04e6d0(char *s) {
    ((Tree04e6d0 *)s)->~Tree04e6d0();
}

/* @implements 0x04e8d8 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev
   WHAT IT DOES: sets the vtable address ASSObjectVtable into the object, runs f_04e6d0 on the sub-object at
   +8 and then the base destructor SwgVariableBase_base_dtor on the object. */
struct Base8c0 {
    int vt, x;
    ~Base8c0() { SwgVariableBase_base_dtor(this); }
};
struct Mem6d0 {
    ~Mem6d0() { f_04e6d0((char *)this); }
};
struct Der8d8 : Base8c0 {
    Mem6d0 m;
    ~Der8d8() { *(void **)this = ASSObjectVtable; }
};
void ASSObject_base_dtor(char *a0) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void ASSObject_base_dtor(char *a0) {
    GuardE g;
    ((Der8d8 *)a0)->~Der8d8();
}

/* @implements 0x04e930 us f_04e930
   WHAT IT DOES: walks a singly linked list of nodes starting at a1 (link at +8, child at +12): for each
   node recurses on its child, runs SwgHandleReset on the node's +32 sub-object and frees the node with
   SwgHeapFree. */
void f_04e930(void *s2, char *s1) {
    if (s1) {
        do {
            f_04e930(s2, FLD(char *, s1, 12));
            char *s0 = FLD(char *, s1, 8);
            SwgHandleReset(s1 + 32);
            SwgHeapFree(s1);
            s1 = s0;
        } while (s1);
    }
}

/* @implements 0x04e990 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD1Ev
   WHAT IT DOES: sets the vtable address ASSObjectVtable into the object, runs f_04e6d0 on the sub-object at +8
   and then the base destructor SwgVariableBase_base_dtor on the object. */
void ASSObject_dtor(char *a0) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD1Ev");
void ASSObject_dtor(char *a0) {
    GuardE g;
    ((Der8d8 *)a0)->~Der8d8();
}

/* @implements 0x04e9e8 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD0Ev
   WHAT IT DOES: sets the vtable address ASSObjectVtable, runs f_04e6d0 on the sub-object at +8, the base
   destructor SwgVariableBase_base_dtor on the object and then frees the object at -4 with SwgHeapFree.
   The free call may throw and only an empty-dtor local is live around it: its landing pad is
   the _Unwind_Resume call itself (retail's LSDA), which leaves that call's delay slot a nop. */
extern "C" void f_04e4b4_nt(void *) throw() __asm__("SwgHeapFree");
void ASSObject_deleting_dtor(char *a0) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD0Ev");
void ASSObject_deleting_dtor(char *a0) {
    ((Der8d8 *)a0)->~Der8d8();
    { GuardE g; SwgHeapFree(a0 - 4); }
}

/* @implements 0x04ea4c us f_04ea4c
   WHAT IT DOES: constructs an empty red-black tree header in place: allocates the 36-byte header
   node (stored at +4), sets the node count at +8 to 0 and makes the node empty (color 0, no
   parent, left and right pointing at itself).
   HOW: base class (empty-destructor guard base, allocates the node) plus derived constructor
   body; the guard base gives retail's _Unwind_Resume landing pad around the allocation.
   WAITS: no
   entry: a0 = storage for the tree; exit: none. */
struct TreeNode04ea4c { int color; TreeNode04ea4c *parent; TreeNode04ea4c *left; TreeNode04ea4c *right; };
struct TreeBase04ea4c : GuardE {
    int pad;
    TreeNode04ea4c *header;
    TreeBase04ea4c() : header(0) {
        header = (TreeNode04ea4c *)SwgHeapAlloc((void *)36);
    }
};
struct TreeHdr04ea4c : TreeBase04ea4c {
    int count;
    TreeHdr04ea4c() : count(0) {
        header->color = 0;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
void f_04ea4c(char *a0) {
    new (a0) TreeHdr04ea4c;
}

/* @implements 0x04ec30 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEED0Ev
   WHAT IT DOES: sets the vtable address AnCASContextVtable into the object, calls f_05d6dc on the object, then
   frees the object at -4 with SwgHeapFree.
   The free may throw with only an empty-dtor local live; its landing pad is the _Unwind_Resume
   call (retail's LSDA). */
extern "C" void f_04e4b4_nt(void *) throw() __asm__("SwgHeapFree");
void AnCASContext_deleting_dtor(char *a0) __asm__("_ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEED0Ev");
void AnCASContext_deleting_dtor(char *a0) {
    *(void **)a0 = AnCASContextVtable;
    f_05d6dc(a0);
    { GuardE g; SwgHeapFree(a0 - 4); }
}

/* @implements 0x04ed28 us SwgHandleReset
   WHAT IT DOES: releases the counted handle (object at +0, count block at +4): decrements the count;
   when it reaches zero frees the count block with SwgHeapFree and calls virtual slot 1 of the
   object; then clears the +4 and +0 links.
   HOW: an empty-destructor local gives the 32-byte frame and the _Unwind_Resume landing pad.
   WAITS: no
   entry: a0 = handle; exit: none. */
struct ResetGuard { ~ResetGuard() {} };
void SwgHandleReset(char *s) {
    ResetGuard g;
    char *p = FLD(char *, s, 4);
    if (p) {
        int v = FLD(int, p, 0) - 1;
        FLD(int, p, 0) = v;
        if (v == 0) {
            SwgHeapFree(p);
            void *a = FLD(void *, s, 0);
            if (a) {
                void **vt = *(void ***)a;
                ((void (*)(void *))vt[1])(a);
            }
        }
        FLD(void *, s, 4) = 0;
        FLD(void *, s, 0) = 0;
    }
}

/* @implements 0x04eda0 us f_04eda0
   WHAT IT DOES: clears a circular list whose header node is at +4 of the argument: for each node
   runs SwgHandleReset on its +8 sub-object and frees the node with SwgHeapFree; then makes the header
   self-linked.
   HOW: list clear(); the link type (base of the node) differs from the header field's type, so
   the stores into the header do not force a reload of the header pointer.
   WAITS: no
   entry: a0 = list; exit: none. */
struct ListLinks04eda0 { ListLinks04eda0 *next; ListLinks04eda0 *prev; };
struct ListNode04eda0 : ListLinks04eda0 { char data[1]; };
struct List04eda0 { int pad; ListNode04eda0 *node; };
void f_04eda0(List04eda0 *l) {
    ListLinks04eda0 *cur = l->node->next;
    while (cur != l->node) {
        ListLinks04eda0 *tmp = cur;
        cur = cur->next;
        SwgHandleReset((char *)tmp + 8);
        SwgHeapFree(tmp);
    }
    l->node->next = l->node;
    l->node->prev = l->node;
}

/* @implements 0x04ee08 us f_04ee08
   WHAT IT DOES: recursively destroys a tree of nodes (child at +12, link at +8): for each node in the
   chain it recurses on the child, runs SwgHandleReset on the node's +36 sub-object and frees the node. */
void f_04ee08(char *s2, char *s1) {
    if (s1) {
        do {
            f_04ee08(s2, FLD(char *, s1, 12));
            char *s0 = FLD(char *, s1, 8);
            SwgHandleReset(s1 + 36);
            SwgHeapFree(s1);
            s1 = s0;
        } while (s1);
    }
}

/* @implements 0x04ee68 us f_04ee68
   WHAT IT DOES: recursively destroys a chain of nodes (child at +12, link at +8): recurses on the child,
   then frees the node with SwgHeapFree. */
void f_04ee68(char *s2, char *s1) {
    if (s1) {
        do {
            f_04ee68(s2, FLD(char *, s1, 12));
            char *s0 = FLD(char *, s1, 8);
            SwgHeapFree(s1);
            s1 = s0;
        } while (s1);
    }
}

/* @implements 0x04f1e0 us f_04f1e0
   WHAT IT DOES: allocates a 12-byte block whose first word is its size (12), builds an object in
   the rest (vtable address ASNullVtable, then a zero word) and returns the object.
   HOW: `new` of a class whose operator new keeps the size header; the empty-destructor local
   gives the _Unwind_Resume landing pad.
   WAITS: no
   entry: none; exit: v0 = the new object (block + 4). */
struct Obj04f1e0 {
    void *vt;
    int x;
    Obj04f1e0() { vt = ASNullVtable; x = 0; }
    static void *operator new(unsigned n) {
        unsigned *p = (unsigned *)SwgHeapAlloc((void *)(n + 4));
        *p = n + 4;
        return p + 1;
    }
};
void *f_04f1e0(void) {
    GuardE g;
    return new Obj04f1e0;
}

/* @draft 0x04f7ec us f_04f7ec
   WHAT IT DOES: loads a reference-counted pair through f_05e1b4 into a local, stores the pair in the
   object (incrementing the count of the second when present), releases the local with SwgHandleReset and
   returns the object; a null first word clears both fields.
   HOW: the pair local has a destructor (SwgHandleReset) and an empty-destructor guard is declared after
   it: the guard's slot gives retail's 48-byte frame with the pair at sp+0. Both callees cannot throw
   (retail has no landing pad). Reading t.b before the test lets dbr fill the branch slot as retail does.
   Remaining difference: retail's dtor call is reached by the else arm after its own `move a0,sp` (only the jal is
   shared, 108 vs 100 bytes); ours merges move+jal and fills the slot with the move. Cause not found. */
extern "C" void f_05e1b4_nt(void *) throw() __asm__("f_05e1b4");
extern "C" void SwgHandleReset_nt(char *) throw() __asm__("SwgHandleReset");
struct SwgPair04f7ec { void *a; char *b; ~SwgPair04f7ec() { SwgHandleReset_nt((char *)this); } };
char *f_04f7ec(char *self) {
    SwgPair04f7ec t;
    GuardE g;
    f_05e1b4_nt(&t);
    void *a = t.a;
    char *b = t.b;
    if (a) {
        FLD(void *, self, 0) = a;
        FLD(void *, self, 4) = b;
        if (b) {
            FLD(int, b, 0) += 1;
        }
    } else {
        FLD(void *, self, 0) = 0;
        FLD(void *, self, 4) = 0;
    }
    return self;
}

/* @draft 0x04fd68 us f_04fd68
   WHAT IT DOES: suspends interrupts, increments the counter at +8 of the global D_291400, resumes
   interrupts, stores the address of the global's +12 sub-object into the pointer argument and returns
   that argument.
   Remaining difference: 24/29 words; declared throw() it now has retail's unexpected-exception landing pad (112 vs 116 bytes). Retail keeps a 32-byte frame and loads the counter twice (lw v1 unused, lw a1); a volatile counter with a post-increment still gives one load here. */
void *f_04fd68(void *a0) throw() {
    char *s0 = (char *)D_291400;
    int st = sceKernelCpuSuspendIntr();
    FLD(int, s0, 8) += 1;
    sceKernelCpuResumeIntr(st);
    *(void **)a0 = s0 + 12;
    return a0;
}

}  // extern "C"

}  // namespace swgB

#undef FLD

/* ---- swgC ---- */
/* TU 117 fragment, retail 0x04ffc4 to 0x05c698 (swgC worker): Flash/ActionScript player
   functions in the SWG object model. Most are trivial: empty hooks, zero or constant
   getters, field getters at fixed offsets, and wrappers that pass a .rodata name string
   to a shared callee. The larger ones build small stack temporaries and call the
   list, string and property helpers. Only the functions of 128 bytes or less are transcribed so far (44 of 123 in the range). */

namespace swgC {

extern "C" {

extern const char D_1a2e88[];
extern const char D_1a2f6c[];
extern const char D_1a2f74[];
extern const char D_1a2f7c[];
extern const char D_1a2f84[];
extern const char D_1a2f8c[];
extern const char D_1a2f94[];
extern const char D_1a2f9c[];
extern const char D_1a2fa4[];
extern const char D_1a2fac[];
extern const char D_1a2fb4[];
extern const char D_1a2fbc[];
extern const char D_1a2fdc[];
extern const char D_1a2fe4[];

void f_05fce4(void *self, const char *name);
void f_0602c0(void *self, const char *name);
void f_060b14(void *self, void *arg, int flag);
void SwgHeapFree(void *p);
void *SwgHeapAlloc(void *p);
void f_061458(void *obj, void *pair);
void f_0613e8(void *out, void *obj, int *a, void *b);
void f_050018(void);
void HandleListErase(void *out, void *obj, int *a);
void HandleListInsert(void *out, void *obj, int *a, void *b);
void f_060c80(void *out, void *a, void *obj);
void f_05da50(void *obj);
void *f_061620(char *s, char *end, int len, int z);
unsigned int strlen(const char *s);

/* @implements 0x04ffc4 us f_04ffc4
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void f_04ffc4(void *p)
{
    (void)p;
}

/* @implements 0x04ffcc us f_04ffcc
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void f_04ffcc(void *p)
{
    (void)p;
}

/* @implements 0x04ffd4 us f_04ffd4
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void f_04ffd4(void *p)
{
    (void)p;
}

/* @implements 0x04ffdc us f_04ffdc
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void f_04ffdc(void *p)
{
    (void)p;
}

/* @implements 0x04ffe4 us f_04ffe4
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void f_04ffe4(void *p)
{
    (void)p;
}

/* @implements 0x04ffec us f_04ffec
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void f_04ffec(void *p)
{
    (void)p;
}

/* @implements 0x04fff4 us f_04fff4
   WHAT IT DOES: Returns 1 when the two words are equal, else 0. */
int f_04fff4(int a, int b)
{
    return a == b;
}

/* @implements 0x050000 us f_050000
   WHAT IT DOES: Returns zero; the object is not used. */
int f_050000(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x050008 us f_050008
   WHAT IT DOES: Returns zero; the object is not used. */
int f_050008(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x050010 us f_050010
   WHAT IT DOES: Returns the word at +56 of the object (a field read). */
int f_050010(int *p)
{
    return *(int *)((char *)p + 56);
}

/* @implements 0x050718 us f_050718
   WHAT IT DOES: Returns zero; the object is not used. */
int f_050718(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x050738 us f_050738
   WHAT IT DOES: Returns the constant 8; the object is not used. */
int f_050738(void *p)
{
    (void)p;
    return 8;
}

/* @implements 0x05074c us f_05074c
   WHAT IT DOES: Returns zero; the object is not used. */
int f_05074c(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x050740 us f_050740
   WHAT IT DOES: Returns the .rodata name "object" (the ActionScript type name). */
const char *f_050740(void *p)
{
    (void)p;
    return D_1a2e88;
}

/* @implements 0x05a3e0 us f_05a3e0
   WHAT IT DOES: Returns the address of the sub-object at offset 52 of the object. */
char *f_05a3e0(char *p)
{
    return p + 52;
}

/* Empty-bodied local whose destructor is inline: it makes the calls below sit in an
   EH region (the landing pad only resumes unwinding), as in retail. */
struct Guard4 {
    int w[4];
    ~Guard4() {}
};

/* @implements 0x050720 us f_050720
   WHAT IT DOES: Zeroes the two words of the object through a temporary and returns the object. */
struct Pair2 {
    int a, b;
};

void *f_050720(Pair2 *p)
{
    Pair2 t = {0, 0};
    *p = t;
    return p;
}

/* @implements 0x05a360 us f_05a360
   WHAT IT DOES: Returns the element at index i of the array held at +32 of the object
   (elements are 56 bytes). */
char *f_05a360(char *p, int i)
{
    return *(char **)(p + 32) + i * 56;
}

/* @implements 0x0502a0 us f_0502a0
   WHAT IT DOES: Calls f_050018 with no arguments. */
void f_0502a0(void)
{
    f_050018();
}

/* @implements 0x059188 us f_059188
   WHAT IT DOES: Calls f_060b14 with the object and argument, flag 1. */
void f_059188(void *p, void *arg)
{
    f_060b14(p, arg, 1);
}

/* @implements 0x0591a4 us f_0591a4
   WHAT IT DOES: Calls f_060b14 with the object and argument, flag 0. */
void f_0591a4(void *p, void *arg)
{
    f_060b14(p, arg, 0);
}

/* @implements 0x0541f8 us f_0541f8
   WHAT IT DOES: Passes the name string D_1a2f6c to f_05fce4 for this object. */
void f_0541f8(void *p)
{
    f_05fce4(p, D_1a2f6c);
}

/* @implements 0x054218 us f_054218
   WHAT IT DOES: Passes the name string D_1a2f74 to f_05fce4 for this object. */
void f_054218(void *p)
{
    f_05fce4(p, D_1a2f74);
}

/* @implements 0x054238 us f_054238
   WHAT IT DOES: Passes the name string D_1a2f7c to f_05fce4 for this object. */
void f_054238(void *p)
{
    f_05fce4(p, D_1a2f7c);
}

/* @implements 0x054258 us f_054258
   WHAT IT DOES: Passes the name string D_1a2f84 to f_05fce4 for this object. */
void f_054258(void *p)
{
    f_05fce4(p, D_1a2f84);
}

/* @implements 0x054278 us f_054278
   WHAT IT DOES: Passes the name string D_1a2f8c to f_05fce4 for this object. */
void f_054278(void *p)
{
    f_05fce4(p, D_1a2f8c);
}

/* @implements 0x054298 us f_054298
   WHAT IT DOES: Passes the name string D_1a2f94 to f_05fce4 for this object. */
void f_054298(void *p)
{
    f_05fce4(p, D_1a2f94);
}

/* @implements 0x0542b8 us f_0542b8
   WHAT IT DOES: Passes the name string D_1a2f9c to f_05fce4 for this object. */
void f_0542b8(void *p)
{
    f_05fce4(p, D_1a2f9c);
}

/* @implements 0x0542d8 us f_0542d8
   WHAT IT DOES: Passes the name string D_1a2fa4 to f_05fce4 for this object. */
void f_0542d8(void *p)
{
    f_05fce4(p, D_1a2fa4);
}

/* @implements 0x0542f8 us f_0542f8
   WHAT IT DOES: Passes the name string D_1a2fac to f_05fce4 for this object. */
void f_0542f8(void *p)
{
    f_05fce4(p, D_1a2fac);
}

/* @implements 0x054318 us f_054318
   WHAT IT DOES: Passes the name string D_1a2fb4 to f_05fce4 for this object. */
void f_054318(void *p)
{
    f_05fce4(p, D_1a2fb4);
}

/* @implements 0x054338 us f_054338
   WHAT IT DOES: Passes the name string D_1a2fbc to f_05fce4 for this object. */
void f_054338(void *p)
{
    f_05fce4(p, D_1a2fbc);
}

/* @implements 0x05504c us f_05504c
   WHAT IT DOES: Passes the name string D_1a2fdc to f_0602c0 for this object. */
void f_05504c(void *p)
{
    f_0602c0(p, D_1a2fdc);
}

/* @implements 0x05506c us f_05506c
   WHAT IT DOES: Passes the name string D_1a2fe4 to f_0602c0 for this object. */
void f_05506c(void *p)
{
    f_0602c0(p, D_1a2fe4);
}

/* @implements 0x059cb0 us f_059cb0
   WHAT IT DOES: Calls SwgHeapFree with the pointer 4 bytes below the argument. */
void f_059cb0(void *p, char *q)
{
    Guard4 g;
    (void)p;
    SwgHeapFree(q - 4);
}

/* @implements 0x05a3b0 us f_05a3b0
   WHAT IT DOES: Packs the object and its argument into a two-word temporary and passes
   the temporary to f_061458 with the sub-object at +44. */
void f_05a3b0(void *p, void *q)
{
    void *tmp[2];
    tmp[0] = p;
    tmp[1] = q;
    f_061458((char *)p + 44, tmp);
}

/* @implements 0x052f4c us f_052f4c
   WHAT IT DOES: Passes the sub-object at +328 and the value chain +328 -> +4 -> +4 to
   HandleListErase, with the output buffer at sp+16.
   */
void f_052f4c(char *p)
{
    char *q = p + 328;
    int buf[4];
    int out[4];
    int b;
    int v = *(int *)(q + 4);
    buf[0] = v;
    int w = *(int *)(v + 4);
    buf[0] = w;
    b = w;
    HandleListErase(out, q, &b);
}

/* @implements 0x05a378 us f_05a378
   WHAT IT DOES: Passes the sub-object at +44, its word at +4 and the argument (by
   address) to f_0613e8 with a 16-byte output buffer.
   The argument is a pointer: as an int its spill to sp+32 shares the int buffer's alias
   set and sched2 orders it after the addiu of a3. */
void f_05a378(char *p, char *arg)
{
    char *q = p + 44;
    int out[4];
    int v[4];
    v[0] = *(int *)(q + 4);
    f_0613e8(out, q, v, &arg);
}

/* @implements 0x059c74 us f_059c74
   WHAT IT DOES: Calls SwgHeapAlloc to allocate a block, stores the pointer 4 bytes past the
   argument at its start, and returns the block advanced by 4. */
void *f_059c74(void *p, char *q)
{
    Guard4 g;
    char *s = q + 4;
    char **r = (char **)SwgHeapAlloc(s);
    *r = s;
    (void)p;
    return (char *)r + 4;
}

/* @implements 0x052b14 us f_052b14
   WHAT IT DOES: Passes the output buffer, obj+328, the word at obj+328+4 and the
   sub-object at obj+296+index*8 to HandleListInsert.    Remaining difference: argument setup order: retail sets a2 (sp+16) before a0 (sp); ours the reverse (2 of 16 words differ, first at +0x24).
   */
void f_052b14(char *p, int idx)
{
    char *q = p + 328;
    int L1[4];
    int L2[4];
    L2[0] = *(int *)(q + 4);
    HandleListInsert(L1, q, L2, p + 296 + idx * 8);
}

/* @implements 0x052dbc us f_052dbc
   WHAT IT DOES: Passes the chain obj+328 -> +4 -> +4 value and its advanced pointer to
   HandleListInsert.    Remaining difference: store/load order: retail loads the inner word before storing the outer one to sp+16; ours stores first (2 of 16 words differ, first at +0x20).
   */
void f_052dbc(char *p)
{
    char *q = p + 328;
    int L1[4];
    int L2[4];
    int x = *(int *)(q + 4);
    L1[0] = x;
    int v = *(int *)(x + 4);
    L2[0] = x;
    L1[0] = v;
    HandleListInsert(L1, q, L2, (char *)v + 8);
}

/* @implements 0x059848 us f_059848
   WHAT IT DOES: reads the iterator at +4 of the sub-object at +44 and the value it points at, passes
   the value block and the iterator to f_060c80 together with the object, then calls f_05da50 on
   the sub-object at +44.
   HOW: the iterator is address-taken (stack slot at sp+16), the value block at sp+0.
   WAITS: no
   entry: a0 = object; exit: none. */
void f_059848(char *p)
{
    char *s0 = p + 44;
    int out[4];
    int *it;
    it = *(int **)(s0 + 4);
    out[0] = *it;
    f_060c80(out, &it, p);
    f_05da50(s0);
}

/* @implements 0x05a30c us f_05a30c
   WHAT IT DOES: returns the element at index idx (44-byte records) of the vector at +12 of the object, or null when idx is negative or not below the element count.
   HOW: bounds test through the vector's inline size() (pointer difference of 44-byte records: the multiply by the inverse of 11); the address of the vector is taken after the null result is set, so the interblock scheduler's hoisted addiu lands behind the zero move; the element address reads the first pointer through the object.
   WAITS: no
   entry: a0 = object, a1 = index; exit: v0 = element or 0 */
struct SwgE44 { char b[44]; };
struct SwgVec44 {
    int m0;
    SwgE44 *first;
    SwgE44 *last;
    int size() { return last - first; }
};
struct SwgHold44 {
    int m0, m4, m8;
    SwgVec44 v;
};
extern "C" SwgE44 *f_05a30c(SwgHold44 *p, int idx)
{
    SwgE44 *r = 0;
    SwgVec44 *v = &p->v;
    if (idx >= 0 && idx < v->size()) {
        r = p->v.first + idx;
    }
    return r;
}

/* @implements 0x05a3e8 us f_05a3e8
   WHAT IT DOES: Calls f_061620 with the string and its end (strlen, or -1 for a null
   string), the length argument and 0, and stores the result in the first word of out. */
void f_05a3e8(void *out, char *s, int len)
{
    char *end = (char *)-1;
    if (s)
        end = s + strlen(s);
    *(void **)out = f_061620(s, end, len, 0);
}

}
}

/* ---- swgD ---- */
/* TU 117 fragment, retail 0x05c698 to 0x0624e4 (swgD worker): small Flash/ActionScript
   player functions in the SWG object model: vtable-pointer stores, getters and setters of
   object fields, deleting destructors that store a class vtable and call operator delete,
   and a few list and table helpers. Functions are in retail address order. */

void operator delete(void *);

namespace swgD {

extern "C" {

extern char SwgMovieMemoryBaseVtable[];
extern char SwgControllerVtable[];
extern char SwgCallbackVtable[];
extern char SwgRendererVtable[];
extern char SwgSoundControllerVtable[];
extern char SwgASContextBaseVtable[];
extern char SwgButtonControllerVtable[];
extern char D_1a3278[];

void SwgHandleReset(void *);
void SwgHeapFree(void *);
extern "C" void *memset(void *, int, unsigned int);
void *SwgHeapAlloc(unsigned);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgStringRelease(void *);
void f_060920(void *);

/* @implements 0x05fad4 us f_05fad4
   WHAT IT DOES: Returns the word at +24 of the object (a field read). */
int f_05fad4(int *p)
{
    return p[6];
}

/* @implements 0x0602b8 us f_0602b8
   WHAT IT DOES: Returns zero; the object is not used. */
int f_0602b8(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x0604d4 us f_0604d4
   WHAT IT DOES: Empty function. */
void f_0604d4(void *p)
{
    (void)p;
}

/* @implements 0x0622a8 us f_0622a8
   WHAT IT DOES: Returns the constant 11. */
int f_0622a8(void *p)
{
    (void)p;
    return 11;
}

/* Named by its retail address: the file's own string pool does not hold retail's neighbours. */
extern char D_1a3278[]; /* "sound" */

/* @implements 0x0622b0 us f_0622b0
   WHAT IT DOES: Returns the name string "sound". */
const char *f_0622b0(void *p)
{
    (void)p;
    return D_1a3278;
}

/* @implements 0x05ca08 us _ZN3swg15MovieMemoryBaseD1Ev
   WHAT IT DOES: Stores the vtable pointer of one class of the Flash object family into the
   object's first word. */
void SwgMovieMemoryBase_dtor(void **p) __asm__("_ZN3swg15MovieMemoryBaseD1Ev");
void SwgMovieMemoryBase_dtor(void **p)
{
    *(char **)p = SwgMovieMemoryBaseVtable;
}

/* @implements 0x05ca40 us _ZN3swg10ControllerD1Ev
   WHAT IT DOES: Stores the vtable pointer of another class of the family into the first word. */
void SwgController_dtor(void **p) __asm__("_ZN3swg10ControllerD1Ev");
void SwgController_dtor(void **p)
{
    *(char **)p = SwgControllerVtable;
}

/* @implements 0x05caf4 us _ZN3swg8CallbackD1Ev
   WHAT IT DOES: Stores the vtable pointer of another class of the family into the first word. */
void SwgCallback_dtor(void **p) __asm__("_ZN3swg8CallbackD1Ev");
void SwgCallback_dtor(void **p)
{
    *(char **)p = SwgCallbackVtable;
}

/* @implements 0x05cb2c us _ZN3swg8RendererD1Ev
   WHAT IT DOES: Stores the vtable pointer of another class of the family into the first word. */
void SwgRenderer_dtor(void **p) __asm__("_ZN3swg8RendererD1Ev");
void SwgRenderer_dtor(void **p)
{
    *(char **)p = SwgRendererVtable;
}

/* @implements 0x05cb64 us _ZN3swg15SoundControllerD1Ev
   WHAT IT DOES: Stores the vtable pointer of another class of the family into the first word. */
void SwgSoundController_dtor(void **p) __asm__("_ZN3swg15SoundControllerD1Ev");
void SwgSoundController_dtor(void **p)
{
    *(char **)p = SwgSoundControllerVtable;
}

/* @implements 0x05cb9c us _ZN3swg13ASContextBaseD1Ev
   WHAT IT DOES: Stores the vtable pointer of another class of the family into the first word. */
void SwgASContextBase_dtor(void **p) __asm__("_ZN3swg13ASContextBaseD1Ev");
void SwgASContextBase_dtor(void **p)
{
    *(char **)p = SwgASContextBaseVtable;
}

/* @implements 0x062408 us f_062408
   WHAT IT DOES: Reads element i of the int array held at +20 of the object. */
int f_062408(int *p, int i)
{
    int *a = (int *)p[5];
    return a[i];
}

/* @implements 0x06241c us f_06241c
   WHAT IT DOES: Reads element i of the int array held at +24 of the object. */
int f_06241c(int *p, int i)
{
    int *a = (int *)p[6];
    return a[i];
}

/* @implements 0x062430 us f_062430
   WHAT IT DOES: Writes v into element i of the int array held at +20 of the object. */
void f_062430(int *p, int i, int v)
{
    int *a = (int *)p[5];
    a[i] = v;
}

/* @implements 0x05daec us f_05daec
   WHAT IT DOES: Calls SwgHandleReset on the object. */
void f_05daec(void *p)
{
    SwgHandleReset(p);
}

/* @implements 0x05db68 us f_05db68
   WHAT IT DOES: Calls SwgHandleReset on the sub-object at +16 of the object. */
void f_05db68(char *p)
{
    SwgHandleReset(p + 16);
}

/* @implements 0x05ca18 us _ZN3swg15MovieMemoryBaseD0Ev
   WHAT IT DOES: Deleting destructor of a class of the family: stores its vtable pointer and
   frees the object with operator delete. */
void SwgMovieMemoryBase_deleting_dtor(void **p) __asm__("_ZN3swg15MovieMemoryBaseD0Ev");
void SwgMovieMemoryBase_deleting_dtor(void **p)
{
    *(char **)p = SwgMovieMemoryBaseVtable;
    operator delete(p);
}

/* @implements 0x05ca50 us _ZN3swg10ControllerD0Ev
   WHAT IT DOES: Deleting destructor of another class of the family: stores its vtable and
   frees the object. */
void SwgController_deleting_dtor(void **p) __asm__("_ZN3swg10ControllerD0Ev");
void SwgController_deleting_dtor(void **p)
{
    *(char **)p = SwgControllerVtable;
    operator delete(p);
}

/* @implements 0x05cb04 us _ZN3swg8CallbackD0Ev
   WHAT IT DOES: Deleting destructor of another class of the family: stores its vtable and
   frees the object. */
void SwgCallback_deleting_dtor(void **p) __asm__("_ZN3swg8CallbackD0Ev");
void SwgCallback_deleting_dtor(void **p)
{
    *(char **)p = SwgCallbackVtable;
    operator delete(p);
}

/* @implements 0x05cb3c us _ZN3swg8RendererD0Ev
   WHAT IT DOES: Deleting destructor of another class of the family: stores its vtable and
   frees the object. */
void SwgRenderer_deleting_dtor(void **p) __asm__("_ZN3swg8RendererD0Ev");
void SwgRenderer_deleting_dtor(void **p)
{
    *(char **)p = SwgRendererVtable;
    operator delete(p);
}

/* @implements 0x05cb74 us _ZN3swg15SoundControllerD0Ev
   WHAT IT DOES: Deleting destructor of another class of the family: stores its vtable and
   frees the object. */
void SwgSoundController_deleting_dtor(void **p) __asm__("_ZN3swg15SoundControllerD0Ev");
void SwgSoundController_deleting_dtor(void **p)
{
    *(char **)p = SwgSoundControllerVtable;
    operator delete(p);
}

/* @implements 0x05cbac us _ZN3swg13ASContextBaseD0Ev
   WHAT IT DOES: Deleting destructor of another class of the family: stores its vtable and
   frees the object. */
void SwgASContextBase_deleting_dtor(void **p) __asm__("_ZN3swg13ASContextBaseD0Ev");
void SwgASContextBase_deleting_dtor(void **p)
{
    *(char **)p = SwgASContextBaseVtable;
    operator delete(p);
}

/* @implements 0x05dc90 us f_05dc90
   WHAT IT DOES: Copies the two-word link of a list node and, when the node is not empty,
   bumps the count word of the node it now points at. */
void f_05dc90(int *p, int *q)
{
    int v2 = q[0];
    int v3 = q[1];
    p[1] = v3;
    p[0] = v2;
    if (v3)
        ((int *)v3)[0]++;
}

/* @implements 0x062444 us f_062444
   WHAT IT DOES: Calls virtual slot 5 (+20) of the object held in the sub-object at +4. */
void f_062444(int *p, int a1, int a2, int a3, int a4, unsigned char a5)
{
    int *s = (int *)p[1];
    void (*fn)(int *, int, int, int, int, unsigned char) =
        (void (*)(int *, int, int, int, int, unsigned char))((int **)s)[0][5];
    fn(s, a1, a2, a3, a4, a5);
}

/* @implements 0x05f4a0 us f_05f4a0
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgDM { ~SwgDM() {} };
struct SwgD5f4a0 {
    int a;
    void *b;
    SwgDM m;
    ~SwgD5f4a0() { if (!b) return; SwgHeapFree(b); }
};
void f_05f4a0(int *p)
{
    ((SwgD5f4a0 *)p)->~SwgD5f4a0();
}

/* @implements 0x0604dc us f_0604dc
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgD0604dc {
    int a;
    void *b;
    SwgDM m;
    ~SwgD0604dc() { if (!b) return; SwgHeapFree(b); }
};
void f_0604dc(int *p)
{
    ((SwgD0604dc *)p)->~SwgD0604dc();
}

/* @implements 0x06050c us f_06050c
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgD06050c {
    int a;
    void *b;
    SwgDM m;
    ~SwgD06050c() { if (!b) return; SwgHeapFree(b); }
};
void f_06050c(int *p)
{
    ((SwgD06050c *)p)->~SwgD06050c();
}

/* @implements 0x060670 us f_060670
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgD060670 {
    int a;
    void *b;
    SwgDM m;
    ~SwgD060670() { if (!b) return; SwgHeapFree(b); }
};
void f_060670(int *p)
{
    ((SwgD060670 *)p)->~SwgD060670();
}

/* @implements 0x05ca78 us _ZN3swg16ButtonControllerD1Ev
   WHAT IT DOES: Sets the vtable pointer, walks the 8-byte-stride node chain from the field at +16
   up to the end at +20, then sets the vtable pointer of a related class. */
void SwgButtonController_dtor(int *p) __asm__("_ZN3swg16ButtonControllerD1Ev");
void SwgButtonController_dtor(int *p)
{
    int *end = (int *)p[5];
    int *cur = (int *)p[4];
    p[0] = (int)SwgButtonControllerVtable;
    if (cur != end) {
        do {
            cur += 2;
        } while (cur != end);
    }
    p[0] = (int)SwgControllerVtable;
}

/* @implements 0x0623d0 us f_0623d0
   WHAT IT DOES: Swaps the buffer pointers at +20 and +24 of the object and zeroes the buffer
   at +24 (word count at +8, four bytes each). */
void *f_0623d0(int *p)
{
    int *buf = (int *)p[6];
    int old = p[5];
    p[5] = (int)buf;
    p[6] = old;
    return memset(buf, 0, p[2] << 2);
}

/* @implements 0x0618ec us f_0618ec
   WHAT IT DOES: Copies n words from the source to the destination and returns the end of the
   destination. */
int *f_0618ec(int *d, int n, int *s)
{
    if (n != 0) {
        do {
            *d = *s;
            n--;
            d++;
        } while (n != 0);
    }
    return d;
}

/* @implements 0x0606a0 us f_0606a0
   WHAT IT DOES: Calls SwgHandleReset on each 8-byte element from first up to last. */
void f_0606a0(char *first, char *last)
{
    char *p = first;
    if (p != last) {
        do {
            SwgHandleReset(p);
            p += 8;
        } while (p != last);
    }
}

struct LbNode { int color; LbNode *parent; LbNode *left; LbNode *right; unsigned key; };
struct LbMap { int pad; LbNode *header; };
struct LbIter { LbNode *p; LbIter(LbNode *n) : p(n) {} LbIter(const LbIter &o) : p(o.p) {} };
struct LbLess { bool operator()(const unsigned &a, const unsigned &b) const { return a < b; } };

/* @implements 0x05f1f4 us f_05f1f4
   WHAT IT DOES: map lower_bound: finds the first tree node whose unsigned key at +16 is not
   less than the given key, starting from the root under the header (header = word +4 of the
   map, root = header's +4); stores the node (the header when none) into the result iterator
   and returns it.
   HOW: the library loop; the comparison is a bool-returning functor kept in a local, then
   tested negated, which gives retail's arm layout (the "not less" arm falls through).
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
LbIter f_05f1f4(LbMap *map, const unsigned *key) {
    LbNode *y = map->header;
    LbNode *x = y->parent;
    while (x != 0) {
        bool lt = LbLess()(x->key, *key);
        if (!lt) {
            y = x;
            x = x->left;
        } else {
            x = x->right;
        }
    }
    return LbIter(y);
}

/* @implements 0x05f954 us f_05f954
   WHAT IT DOES: map lower_bound: finds the first tree node whose unsigned key at +16 is not
   less than the given key, starting from the root under the header (header = word +4 of the
   map, root = header's +4); stores the node (the header when none) into the result iterator
   and returns it. Identical bytes to f_05f1f4 (a second instantiation).
   HOW: the library loop; the comparison is a bool-returning functor kept in a local, then
   tested negated, which gives retail's arm layout (the "not less" arm falls through).
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
LbIter f_05f954(LbMap *map, const unsigned *key) {
    LbNode *y = map->header;
    LbNode *x = y->parent;
    while (x != 0) {
        bool lt = LbLess()(x->key, *key);
        if (!lt) {
            y = x;
            x = x->left;
        } else {
            x = x->right;
        }
    }
    return LbIter(y);
}

/* @implements 0x05caac us _ZN3swg16ButtonControllerD0Ev
   WHAT IT DOES: Deleting destructor of a class of the family: sets the vtable pointer, walks
   the node chain from +16 up to +20 in 8-byte steps, sets the final vtable pointer and frees
   the object. */
void SwgButtonController_deleting_dtor(int *p) __asm__("_ZN3swg16ButtonControllerD0Ev");
void SwgButtonController_deleting_dtor(int *p)
{
    int *end = (int *)p[5];
    int *cur = (int *)p[4];
    p[0] = (int)SwgButtonControllerVtable;
    if (cur != end) {
        do {
            cur += 2;
        } while (cur != end);
    }
    p[0] = (int)SwgControllerVtable;
    operator delete(p);
}

/* @implements 0x05daa4 us SwgHandleInit
   WHAT IT DOES: Constructor of a small holder object: stores the first argument in word 0, zeroes
   word 1, and when the argument is non-zero allocates a 4-byte cell holding 1 and points word 1
   at it. The empty-dtor guard gives retail's landing pad and 32-byte frame; the pointer-typed
   argument makes GCC predict the allocation path as the fall-through. */
void SwgHandleInit(int *p, void *a1)
{
    swgB::GuardE g;
    p[0] = (int)a1;
    p[1] = 0;
    if (a1) {
        int *q = (int *)SwgHeapAlloc(4);
        *q = 1;
        p[1] = (int)q;
    }
}

/* @implements 0x05f524 us f_05f524
   WHAT IT DOES: Copies a six-word record from the source into the destination, taking the fifth and sixth words from the second argument, and bumps the count word of that last pointer when it is non-null.
   HOW: named fields (not arrays) with pointer-typed last two fields, so the loads are not ordered behind the stores and all six load first; the source's last use is the w3 load and the second argument's last use is the count load, so sched1 issues those first among their groups (REG_DEAD weight).
   WAITS: no
   entry: a0 = destination, a1 = source record, a2 = second record; exit: none */
struct Rec05f524 { int w0, w1, w2, w3; void *w4; int *cnt; };
struct Tail05f524 { void *w0; int *cnt; };
void f_05f524(Rec05f524 *d, Rec05f524 *s, Tail05f524 *t)
{
    d->w1 = s->w1;
    d->w0 = s->w0;
    d->w2 = s->w2;
    d->w3 = s->w3;
    d->w4 = t->w0;
    int *u = t->cnt;
    d->cnt = u;
    if (u)
        u[0]++;
}

/* @implements 0x05c790 us f_05c790
   WHAT IT DOES: Links the node found at the pointer in the third argument into the list whose
   head is the node's first word, stores the result in the return slot and calls SwgHeapFree on
   that node. */
int *f_05c790(int *p, int a1, int **a2)
{
    int *x = a2[0];
    int *n = (int *)x[0];
    int *v = (int *)x[1];
    (void)a1;
    n[1] = (int)v;
    v[0] = (int)n;
    SwgHeapFree(x);
    p[0] = (int)n;
    return p;
}

/* @implements 0x061c38 us f_061c38
   WHAT IT DOES: Copies the nodes of a range into a destination array, bumping the count of
   each copied node's shared pointer, and returns the end of the destination.
   The shared pointer is read as an int* (its own alias set), so sched1 may hoist that load
   above the int store of the first word, while the stores keep their order. */
int *f_061c38(int *f, int *l, int *d)
{
    if (f != l) {
        do {
            if (d) {
                d[0] = f[0];
                int *q = ((int **)f)[1];
                d[1] = (int)q;
                if (q)
                    q[0]++;
            }
            f += 2;
            d += 2;
        } while (f != l);
    }
    return d;
}

/* @implements 0x06246c us f_06246c
   WHAT IT DOES: Calls virtual slot 6 of the object held in the sub-object at +4. */
void f_06246c(int *p)
{
    int *s = (int *)p[1];
    void (*fn)(int *) = (void (*)(int *))((int **)s)[0][6];
    fn(s);
}

/* @implements 0x062494 us f_062494
   WHAT IT DOES: Calls virtual slot 7 of the object held in the sub-object at +4. */
void f_062494(int *p)
{
    int *s = (int *)p[1];
    void (*fn)(int *) = (void (*)(int *))((int **)s)[0][7];
    fn(s);
}

/* @implements 0x0624bc us f_0624bc
   WHAT IT DOES: Calls virtual slot 12 of the object held in the sub-object at +4. */
void f_0624bc(int *p)
{
    int *s = (int *)p[1];
    void (*fn)(int *) = (void (*)(int *))((int **)s)[0][12];
    fn(s);
}

} /* extern "C" */

} /* namespace swgD */

/* ---- swgE ---- */
/* TU 117 fragment swgE: retail 0x0624e4 to 0x065008. ActionScript value objects (SWG):
   the Undefined, Boolean, Integer, Float, Null, String and StackPosValue classes, their
   vtables at 0x1a3f00..0x1a4480, the type-name getters, the value setters and the
   copy-and-new helpers. Each object word at 0 is the vptr; the value fields sit at +8. */

namespace swgE {

#define W(o, off) (*(int *)((char *)(o) + (off)))
#define B(o, off) (*(unsigned char *)((char *)(o) + (off)))

typedef int (*vfn_t)(void *);
typedef double (*dfn_t)(void *);

/* Link node of the sibling list (the m0 word is the list head at *a1). */
struct Lnk {
    Lnk *m0;
    Lnk *m4;
    Lnk *m8;
    Lnk *m12;
};

struct Tmp16 {
    int w[4];
    ~Tmp16() {}
};

#define DBL(o, off) (*(double *)((char *)(o) + (off)))

extern "C" {

extern char D_1a3280[];
extern char D_1a3288[];
extern char D_1a3294[];
extern char D_1a32a0[];
extern char D_1a32ac[];
extern char D_1a32c4[];
extern char D_1a32d0[];
extern char D_1a3360[];
extern char D_1a3368[];
extern char ASStackPosValueVtable[];
extern char ASBooleanVtable[];
extern char ASUndefinedVtable[];
extern char ASFloatVtable[];
extern char ASIntegerVtable[];
extern char ASNullVtable[];

void SwgVariableBase_base_dtor(void *self) __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgObjectDelete(void *self);
void *SwgObjectNew(unsigned int size);
void __fixdfsi(long long v);
int __nedf2(long long a, long long b);

/* @implements 0x062504 us f_062504
   WHAT IT DOES: Returns the word at +32 of the object (the element count of its array). */
int f_062504(void *o)
{
    return W(o, 32);
}

/* @implements 0x062520 us f_062520
   WHAT IT DOES: Clears the word at +32. */
void f_062520(void *o)
{
    W(o, 32) = 0;
}

/* @implements 0x062638 us f_062638
   WHAT IT DOES: Virtual type tag returning 9. */
int f_062638(void *o)
{
    return 9;
}

/* @implements 0x062fd0 us f_062fd0
   WHAT IT DOES: Virtual type tag returning 1. */
int f_062fd0(void *o)
{
    return 1;
}

/* @implements 0x063024 us f_063024
   WHAT IT DOES: Empty virtual function. */
void f_063024(void *o)
{
}

/* @implements 0x063120 us f_063120
   WHAT IT DOES: Virtual type tag returning 12. */
int f_063120(void *o)
{
    return 12;
}

/* @implements 0x063194 us f_063194
   WHAT IT DOES: Virtual type tag returning 4. */
int f_063194(void *o)
{
    return 4;
}

/* @implements 0x063238 us f_063238
   WHAT IT DOES: Returns the byte flag at +8. */
int f_063238(void *o)
{
    return B(o, 8);
}

/* @implements 0x063240 us f_063240
   WHAT IT DOES: Returns the byte flag at +8 (the same as its neighbour). */
int f_063240(void *o)
{
    return B(o, 8);
}

/* @implements 0x0634a0 us f_0634a0
   WHAT IT DOES: Virtual type tag returning 3. */
int f_0634a0(void *o)
{
    return 3;
}

/* @implements 0x06351c us f_06351c
   WHAT IT DOES: Virtual function returning 0. */
int f_06351c(void *o)
{
    return 0;
}

/* @implements 0x0638e4 us f_0638e4
   WHAT IT DOES: Virtual type tag returning 10. */
int f_0638e4(void *o)
{
    return 10;
}

/* @implements 0x063958 us f_063958
   WHAT IT DOES: Virtual type tag returning 6. */
int f_063958(void *o)
{
    return 6;
}

/* @implements 0x063e14 us f_063e14
   WHAT IT DOES: Virtual type tag returning 5. */
int f_063e14(void *o)
{
    return 5;
}

/* @implements 0x063ec4 us f_063ec4
   WHAT IT DOES: Returns the word at +8 (the integer value). */
int f_063ec4(void *o)
{
    return W(o, 8);
}

/* @implements 0x0642ac us f_0642ac
   WHAT IT DOES: Virtual type tag returning 7. */
int f_0642ac(void *o)
{
    return 7;
}

/* @implements 0x064b90 us f_064b90
   WHAT IT DOES: Virtual type tag returning 2. */
int f_064b90(void *o)
{
    return 2;
}

/* @implements 0x064c0c us f_064c0c
   WHAT IT DOES: Virtual function returning 0. */
int f_064c0c(void *o)
{
    return 0;
}

/* @implements 0x062640 us f_062640
   WHAT IT DOES: Returns the type-name string "array". */
const char *f_062640(void *o)
{
    return D_1a3280;
}

/* @implements 0x062fd8 us f_062fd8
   WHAT IT DOES: Returns the type-name string "stackpos". */
const char *f_062fd8(void *o)
{
    return D_1a3288;
}

/* @implements 0x063128 us f_063128
   WHAT IT DOES: Returns the type-name string "function". */
const char *f_063128(void *o)
{
    return D_1a32a0;
}

/* @implements 0x06319c us f_06319c
   WHAT IT DOES: Returns the type-name string "boolean". */
const char *f_06319c(void *o)
{
    return D_1a32ac;
}

/* @implements 0x0634a8 us f_0634a8
   WHAT IT DOES: Returns the type-name string "undefined". */
const char *f_0634a8(void *o)
{
    return D_1a3294;
}

/* @implements 0x0638ec us f_0638ec
   WHAT IT DOES: Returns the type-name string "movieclip". */
const char *f_0638ec(void *o)
{
    return D_1a32c4;
}

/* @implements 0x063960 us f_063960
   WHAT IT DOES: Returns the type-name string "number". */
const char *f_063960(void *o)
{
    return D_1a32d0;
}

/* @implements 0x063e1c us f_063e1c
   WHAT IT DOES: Returns the type-name string "number" (the same as f_063960). */
const char *f_063e1c(void *o)
{
    return D_1a32d0;
}

/* @implements 0x0642b4 us f_0642b4
   WHAT IT DOES: Returns the type-name string "string". */
const char *f_0642b4(void *o)
{
    return D_1a3360;
}

/* @implements 0x064b98 us f_064b98
   WHAT IT DOES: Returns the type-name string "null". */
const char *f_064b98(void *o)
{
    return D_1a3368;
}

/* @implements 0x063a68 us f_063a68
   WHAT IT DOES: Returns the 64-bit value stored at +8 (two words, +8 and +12). */
long long f_063a68(void *o)
{
    return *(long long *)((char *)o + 8);
}

/* @implements 0x063eb8 us f_063eb8
   WHAT IT DOES: Returns whether the integer at +8 is nonzero. */
int f_063eb8(void *o)
{
    return W(o, 8) != 0;
}

/* @implements 0x063ecc us f_063ecc
   WHAT IT DOES: Increments the integer at +8. */
void f_063ecc(void *o)
{
    W(o, 8)++;
}

/* @implements 0x063edc us f_063edc
   WHAT IT DOES: Decrements the integer at +8. */
void f_063edc(void *o)
{
    W(o, 8)--;
}

/* @implements 0x06250c us f_06250c
   WHAT IT DOES: Returns element i of the pointer array at +28. */
int f_06250c(void *o, int i)
{
    return ((int *)W(o, 28))[i];
}

/* @implements 0x0624e4 us f_0624e4
   WHAT IT DOES: Appends a word to the pointer array at +28 and bumps the count at +32. */
void f_0624e4(void *o, void *v)
{
    int n = W(o, 32);
    ((void **)W(o, 28))[n] = v;
    W(o, 32) = n + 1;
}

/* @implements 0x063a48 us f_063a48
   WHAT IT DOES: Passes the 64-bit value at +8 to __fixdfsi. */
void f_063a48(void *o)
{
    __fixdfsi(*(long long *)((char *)o + 8));
}

/* @implements 0x062f70 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE13StackPosValueD1Ev
   WHAT IT DOES: Destructor of the StackPosValue class: sets its vtable and runs the base destructor. */
void ASStackPosValue_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE13StackPosValueD1Ev");
void ASStackPosValue_dtor(void *o)
{
    *(void **)o = ASStackPosValueVtable;
    SwgVariableBase_base_dtor(o);
}

/* @implements 0x062f98 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE13StackPosValueD0Ev
   WHAT IT DOES: Deleting destructor of the StackPosValue class: runs the base destructor and frees the object. */
void ASStackPosValue_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE13StackPosValueD0Ev");
void ASStackPosValue_deleting_dtor(void *o)
{
    *(void **)o = ASStackPosValueVtable;
    SwgVariableBase_base_dtor(o);
    SwgObjectDelete(o);
}

/* @implements 0x063134 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7BooleanD1Ev
   WHAT IT DOES: Destructor of the Boolean class: sets its vtable and runs the base destructor. */
void ASBoolean_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7BooleanD1Ev");
void ASBoolean_dtor(void *o)
{
    *(void **)o = ASBooleanVtable;
    SwgVariableBase_base_dtor(o);
}

/* @implements 0x06315c us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7BooleanD0Ev
   WHAT IT DOES: Deleting destructor of the Boolean class. */
void ASBoolean_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7BooleanD0Ev");
void ASBoolean_deleting_dtor(void *o)
{
    *(void **)o = ASBooleanVtable;
    SwgVariableBase_base_dtor(o);
    SwgObjectDelete(o);
}

/* @implements 0x063440 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9UndefinedD1Ev
   WHAT IT DOES: Destructor of the Undefined class: sets its vtable and runs the base destructor. */
void ASUndefined_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9UndefinedD1Ev");
void ASUndefined_dtor(void *o)
{
    *(void **)o = ASUndefinedVtable;
    SwgVariableBase_base_dtor(o);
}

/* @implements 0x063468 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9UndefinedD0Ev
   WHAT IT DOES: Deleting destructor of the Undefined class. */
void ASUndefined_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9UndefinedD0Ev");
void ASUndefined_deleting_dtor(void *o)
{
    *(void **)o = ASUndefinedVtable;
    SwgVariableBase_base_dtor(o);
    SwgObjectDelete(o);
}

/* @implements 0x0638f8 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5FloatD1Ev
   WHAT IT DOES: Destructor of the Float class: sets its vtable and runs the base destructor. */
void ASFloat_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5FloatD1Ev");
void ASFloat_dtor(void *o)
{
    *(void **)o = ASFloatVtable;
    SwgVariableBase_base_dtor(o);
}

/* @implements 0x063920 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5FloatD0Ev
   WHAT IT DOES: Deleting destructor of the Float class. */
void ASFloat_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5FloatD0Ev");
void ASFloat_deleting_dtor(void *o)
{
    *(void **)o = ASFloatVtable;
    SwgVariableBase_base_dtor(o);
    SwgObjectDelete(o);
}

/* @implements 0x063db4 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7IntegerD1Ev
   WHAT IT DOES: Destructor of the Integer class: sets its vtable and runs the base destructor. */
void ASInteger_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7IntegerD1Ev");
void ASInteger_dtor(void *o)
{
    *(void **)o = ASIntegerVtable;
    SwgVariableBase_base_dtor(o);
}

/* @implements 0x063ddc us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7IntegerD0Ev
   WHAT IT DOES: Deleting destructor of the Integer class. */
void ASInteger_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7IntegerD0Ev");
void ASInteger_deleting_dtor(void *o)
{
    *(void **)o = ASIntegerVtable;
    SwgVariableBase_base_dtor(o);
    SwgObjectDelete(o);
}

/* @implements 0x064b30 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE4NullD1Ev
   WHAT IT DOES: Destructor of the Null class: sets its vtable and runs the base destructor. */
void ASNull_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE4NullD1Ev");
void ASNull_dtor(void *o)
{
    *(void **)o = ASNullVtable;
    SwgVariableBase_base_dtor(o);
}

/* @implements 0x064b58 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE4NullD0Ev
   WHAT IT DOES: Deleting destructor of the Null class. */
void ASNull_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE4NullD0Ev");
void ASNull_deleting_dtor(void *o)
{
    *(void **)o = ASNullVtable;
    SwgVariableBase_base_dtor(o);
    SwgObjectDelete(o);
}

/* @implements 0x0634b4 us f_0634b4
   WHAT IT DOES: Allocates an 8-byte Undefined object, sets its vtable and clears its second word. */
void *f_0634b4(void)
{
    void *p = SwgObjectNew(8);
    *(void **)p = ASUndefinedVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x064ba4 us f_064ba4
   WHAT IT DOES: Allocates an 8-byte Null object, sets its vtable and clears its second word. */
void *f_064ba4(void)
{
    void *p = SwgObjectNew(8);
    *(void **)p = ASNullVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x062fe4 us f_062fe4
   WHAT IT DOES: Allocates a 12-byte StackPosValue, copies the word at +8 of the source and clears +4. */
extern "C" void *f_05db08_nt(unsigned) throw() __asm__("SwgObjectNew");
struct G62fe4 { ~G62fe4() {} };
void *f_062fe4(void *o)
{
    G62fe4 g;
    void *p = f_05db08_nt(12);
    W(p, 8) = W(o, 8);
    *(void **)p = ASStackPosValueVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x0631a8 us f_0631a8
   WHAT IT DOES: Allocates a 12-byte Boolean, copies the flag byte at +8 of the source and clears +4. */
void *f_0631a8(void *o)
{
    void *p = SwgObjectNew(12);
    B(p, 8) = B(o, 8);
    *(void **)p = ASBooleanVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x063320 us f_063320
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the nonzero test of its XOR with the result. */
void f_063320(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (B(o, 8) ^ r) != 0;
}

/* @implements 0x063360 us f_063360
   WHAT IT DOES: Virtual call on the argument (slot 22); returns whether the flag at +8 equals its result. */
int f_063360(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[22](a);
    return B(o, 8) == r;
}

/* @implements 0x063a08 us f_063a08
   WHAT IT DOES: Passes the 64-bit value at +8 and zero to __nedf2 and returns whether it is nonzero. */
int f_063a08(void *o)
{
    int res = 0;
    if (__nedf2(*(long long *)((char *)o + 8), 0))
        res = 1;
    return res;
}

/* @implements 0x063e28 us f_063e28
   WHAT IT DOES: Allocates a 12-byte Integer, copies the word at +8 of the source and clears +4. */
void *f_063e28(void *o)
{
    void *p = SwgObjectNew(12);
    W(p, 8) = W(o, 8);
    *(void **)p = ASIntegerVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x063f64 us f_063f64
   WHAT IT DOES: Virtual call on the argument (slot 23); multiplies the integer at +8 by the result. */
void f_063f64(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) * r;
}

/* @implements 0x0641f8 us f_0641f8
   WHAT IT DOES: Virtual call on the argument (slot 23); returns whether the integer at +8 equals its result. */
int f_0641f8(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    return W(o, 8) == r;
}

/* @implements 0x064274 us f_064274
   WHAT IT DOES: Virtual call on the argument (slot 23); returns whether its result is less than the integer at +8. */
int f_064274(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    return r < W(o, 8);
}

/* @implements 0x063eec us f_063eec
   WHAT IT DOES: Virtual call on the argument (slot 23); adds its result to the integer at +8. */
void f_063eec(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) + r;
}

/* @implements 0x063f28 us f_063f28
   WHAT IT DOES: Virtual call on the argument (slot 23); subtracts its result from the integer at +8. */
void f_063f28(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) - r;
}

/* @implements 0x06405c us f_06405c
   WHAT IT DOES: Virtual call on the argument (slot 23); ANDs the integer at +8 with its result. */
void f_06405c(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) & r;
}

/* @implements 0x064098 us f_064098
   WHAT IT DOES: Virtual call on the argument (slot 23); ORs the integer at +8 with its result. */
void f_064098(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) | r;
}

/* @implements 0x0640d4 us f_0640d4
   WHAT IT DOES: Virtual call on the argument (slot 23); XORs the integer at +8 with its result. */
void f_0640d4(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) ^ r;
}

/* @implements 0x064110 us f_064110
   WHAT IT DOES: Virtual call on the argument (slot 23); shifts the integer at +8 left by its result. */
void f_064110(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) << r;
}

/* @implements 0x06414c us f_06414c
   WHAT IT DOES: Virtual call on the argument (slot 23); shifts the integer at +8 right (arithmetic) by its result. */
void f_06414c(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) >> r;
}

/* @implements 0x064238 us f_064238
   WHAT IT DOES: Virtual call on the argument (slot 23); returns whether the integer at +8 is less than its result. */
int f_064238(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    return W(o, 8) < r;
}


#define DBL(o, off) (*(double *)((char *)(o) + (off)))

typedef int (*vfn_t)(void *);
typedef double (*dfn_t)(void *);

extern char D_1a32b4[];
extern char D_1a32bc[];
extern char D_1a331c[];
extern char D_1a32d8[];
extern char D_1a3320[];
extern double D_1a4d18;
extern double D_1a4d20;
extern char ASFloatVtable[];
extern char ASStackPosValueVtable[];

void f_05a3e8(void *self, const char *s, void *tmp);
int f_15e1f0(void *a, void *b);
int f_161d88(void *a, void *b);
int __eqdf2(double a, double b);
int __gtdf2(double a, double b);
int f_164c48(double a, double b);
int f_15fb50(void *a, int b);
int sprintf(char *buf, const char *fmt, ...);
int iprintf(const char *fmt, ...);
double __adddf3(double a, double b);
double __subdf3(double a, double b);
double __muldf3(double a, double b);
void f_0604dc(void *self);
void ASSObject_base_dtor(void *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void *SwgObjectNew(unsigned int size);

/* @implements 0x063a74 us f_063a74
   WHAT IT DOES: Adds the constant double at D_1a4d18 to the double value at +8. */
void f_063a74(void *o)
{
    DBL(o, 8) = __adddf3(DBL(o, 8), D_1a4d18);
}

/* @implements 0x063ab8 us f_063ab8
   WHAT IT DOES: Subtracts the constant double at D_1a4d20 from the double value at +8. */
void f_063ab8(void *o)
{
    DBL(o, 8) = __subdf3(DBL(o, 8), D_1a4d20);
}

/* @implements 0x063248 us f_063248
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the OR of its old value and the result, as a bool. */
void f_063248(void *o, void *a)
{
    unsigned char b = B(o, 8);
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (b | r) != 0;
}

/* @implements 0x063290 us f_063290
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the AND of its old value and the result, as a bool. */
void f_063290(void *o, void *a)
{
    unsigned char b = B(o, 8);
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (b & r) != 0;
}

/* @implements 0x0632d8 us f_0632d8
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the OR of its old value and the result, as a bool (the same as f_063248). */
void f_0632d8(void *o, void *a)
{
    unsigned char b = B(o, 8);
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (b | r) != 0;
}

/* @draft 0x06396c us f_06396c
   WHAT IT DOES: Allocates a 16-byte Float, copies the two value words at +8 and +12 of the source and clears +4.
   Remaining difference: instruction order after the allocation; retail loads the source words and the vptr in a different interleaving. Retail issues the vtable lui first (v1), then a (a0) and b (a1), with the addiu after the restores; the same vtable-lui-first shape as f_06a534, so one cause likely covers both (not found). */
void *f_06396c(void *o)
{
    void *p = SwgObjectNew(16);
    int b = W(o, 12);
    int a = W(o, 8);
    *(void **)p = ASFloatVtable;
    W(p, 8) = a;
    W(p, 12) = b;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x064014 us f_064014
   WHAT IT DOES: Virtual call on the argument (slot 23); the integer at +8 becomes its remainder modulo the result. */
void f_064014(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) % r;
}

/* @implements 0x064cfc us RbTreeRotateLeft
   WHAT IT DOES: Moves the sibling node at +12 of this node into the position of this node in the list whose head is at *a1, and relinks its child. */
void RbTreeRotateLeft(Lnk *self, Lnk **head)
{
    Lnk *n = self->m12;
    Lnk *c = n->m8;
    self->m12 = c;
    if (c)
        c->m4 = self;
    n->m4 = self->m4;
    if (self == *head) {
        *head = n;
    } else {
        Lnk *p = self->m4;
        if (self == p->m8)
            p->m8 = n;
        else
            p->m12 = n;
    }
    n->m8 = self;
    self->m4 = n;
}

/* @implements 0x064d44 us RbTreeRotateRight
   WHAT IT DOES: Mirror of RbTreeRotateLeft: moves the node at +8 of this node into its position in the list whose head is at *a1. */
void RbTreeRotateRight(Lnk *self, Lnk **head)
{
    Lnk *n = self->m8;
    Lnk *c = n->m12;
    self->m8 = c;
    if (c)
        c->m4 = self;
    n->m4 = self->m4;
    if (self == *head) {
        *head = n;
    } else {
        Lnk *p = self->m4;
        if (self == p->m12)
            p->m12 = n;
        else
            p->m8 = n;
    }
    n->m12 = self;
    self->m4 = n;
}

/* @implements 0x0633a0 us f_0633a0
   WHAT IT DOES: If the flag at +8 is clear, asks the argument (slot 22) and returns 1 when it is nonzero; otherwise returns 0. */
int f_0633a0(void *o, void *a)
{
    int res = 0;
    if (B(o, 8) == 0) {
        if (((vfn_t *)*(void **)a)[22](a))
            res = 1;
    }
    return res;
}

/* @implements 0x0633f0 us f_0633f0
   WHAT IT DOES: If the flag at +8 is set, asks the argument (slot 22) and returns 1 when it returns zero; otherwise returns 0. */
int f_0633f0(void *o, void *a)
{
    int res = 0;
    if (B(o, 8) != 0) {
        if (!((vfn_t *)*(void **)a)[22](a))
            res = 1;
    }
    return res;
}

/* @implements 0x063afc us f_063afc
   WHAT IT DOES: Adds the double returned by the argument (slot 24) to the double value at +8. */
void f_063afc(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    DBL(o, 8) = __adddf3(DBL(o, 8), r);
}

/* @implements 0x063b4c us f_063b4c
   WHAT IT DOES: Subtracts the double returned by the argument (slot 24) from the double value at +8. */
void f_063b4c(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    DBL(o, 8) = __subdf3(DBL(o, 8), r);
}

/* @implements 0x063b9c us f_063b9c
   WHAT IT DOES: Multiplies the double value at +8 by the double returned by the argument (slot 24). */
void f_063b9c(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    DBL(o, 8) = __muldf3(DBL(o, 8), r);
}

/* @implements 0x063ca0 us f_063ca0
   WHAT IT DOES: Returns 1 when the double at +8 equals the double returned by the argument (slot 24). */
int f_063ca0(void *o, void *a)
{
    int res = 0;
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (__eqdf2(DBL(o, 8), r) == 0)
        res = 1;
    return res;
}

/* @implements 0x063cfc us f_063cfc
   WHAT IT DOES: Returns 1 when the double at +8 is less than the double returned by the argument (slot 24). */
int f_063cfc(void *o, void *a)
{
    int res = 0;
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (f_164c48(DBL(o, 8), r) < 0)
        res = 1;
    return res;
}

/* @implements 0x063d58 us f_063d58
   WHAT IT DOES: Returns 1 when the double at +8 is greater than the double returned by the argument (slot 24). */
int f_063d58(void *o, void *a)
{
    int res = 0;
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (__gtdf2(DBL(o, 8), r) > 0)
        res = 1;
    return res;
}

/* @implements 0x063524 us f_063524
   WHAT IT DOES: Returns whether the argument and this object give the same value for the slot-6 query. */
int f_063524(void *o, void *a)
{
    int ra = ((vfn_t *)*(void **)a)[6](a);
    int rt = ((vfn_t *)*(void **)o)[6](o);
    return ra == rt;
}

/* @implements 0x064c14 us f_064c14
   WHAT IT DOES: Same as f_063524: returns whether the argument and this object give the same slot-6 result. */
int f_064c14(void *o, void *a)
{
    int ra = ((vfn_t *)*(void **)a)[6](a);
    int rt = ((vfn_t *)*(void **)o)[6](o);
    return ra == rt;
}

/* @implements 0x0639b4 us f_0639b4
   WHAT IT DOES: Formats the double value at +8 of the argument with "%g" and sets this object from the string. */
void *f_0639b4(void *o, void *a)
{
    char buf[32];
    Tmp16 t;
    sprintf(buf, D_1a32d8, DBL(a, 8));
    f_05a3e8(o, buf, &t);
    return o;
}

/* @implements 0x063e68 us f_063e68
   WHAT IT DOES: Formats the integer at +8 of the argument with "%d" and sets this object from the string. */
void *f_063e68(void *o, void *a)
{
    char buf[32];
    Tmp16 t;
    sprintf(buf, D_1a331c, W(a, 8));
    f_05a3e8(o, buf, &t);
    return o;
}

/* @implements 0x063fa4 us f_063fa4
   WHAT IT DOES: Integer division of the value at +8 by the argument (slot 23); a zero divisor prints a warning and sets 0x7fffffff. */
void f_063fa4(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    if (r == 0) {
        iprintf(D_1a3320, W(o, 8));
        W(o, 8) = 0x7fffffff;
    } else {
        W(o, 8) = W(o, 8) / r;
    }
}





/* @implements 0x06302c us f_06302c
   WHAT IT DOES: Sets this object from the string "undefined" through f_05a3e8, with a temporary whose destructor is empty, and returns the object. */
void *f_06302c(void *o)
{
    Tmp16 t;
    f_05a3e8(o, D_1a3294, &t);
    return o;
}

/* @implements 0x0634e0 us f_0634e0
   WHAT IT DOES: Sets this object from the string "undefined" through f_05a3e8 (the same as f_06302c) and returns the object. */
void *f_0634e0(void *o)
{
    Tmp16 t;
    f_05a3e8(o, D_1a3294, &t);
    return o;
}

/* @implements 0x064bd0 us f_064bd0
   WHAT IT DOES: Sets this object from the string "null" through f_05a3e8 and returns the object. */
void *f_064bd0(void *o)
{
    Tmp16 t;
    f_05a3e8(o, D_1a3368, &t);
    return o;
}

}  /* extern "C" */

}  /* namespace swgE */

/* ---- swgF ---- */
/* TU 117 fragment swgF: retail 0x065008..0x06b6fc (Flash/ActionScript player, SWG).
   Covers the small helpers and wrappers in that range: fill and copy loops, the
   reference-counted node link helpers, the AS object constructor wrappers that
   forward a constant tag, and the node allocators. */

namespace swgF {

extern "C" {
void *f_15f754(void *);
void *f_15f6f8(void *);
void *f_15f798(void *);
void *f_15f6dc(void *);
void *f_15fb50(void *, unsigned);
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleAssign(void *, void *);
extern char ASIntegerVtable;
extern char ASFloatVtable;
extern unsigned D_1a4d38;
extern unsigned D_1a4d3c;
extern unsigned D_1a4d40;
extern unsigned D_1a4d44;
extern unsigned D_1a4d58;
extern unsigned D_1a4d5c;
extern unsigned D_1a4d60;
extern unsigned D_1a4d64;
extern unsigned D_1a4d70;
extern unsigned D_1a4d74;
extern unsigned D_1a4d78;
extern unsigned D_1a4d7c;
extern unsigned D_1a4d48;
extern unsigned D_1a4d4c;
extern unsigned D_1a4d50;
extern unsigned D_1a4d54;



void f_05e4a8(void *, void *);
void *SwgHeapAlloc(unsigned n);
void f_0698e4(void *self, void *a1, void *a2, unsigned tag);
void *SwgObjectNew(unsigned n);
void SwgHandleInit(void *self, void *a1);
void f_069ea0(void *a0, void *a1);
void *f_061620(void *a0, void *a1, void *a2, void *a3);
void SwgHeapFree(void *self);
void _Unwind_Resume(void *e);
}

/* @implements 0x06547c us f_06547c
   WHAT IT DOES: fills n consecutive words at dst with the word at src and returns the advanced destination pointer. */
extern "C" unsigned *f_06547c(unsigned *dst, unsigned n, const unsigned *src) {
    while (n != 0) {
        *dst = *src;
        dst++;
        n--;
    }
    return dst;
}

/* A vector iterator that is a class: passed by value and advanced through its member
   operators, so the inlined operators take its address and the cursor lives in a stack slot. */
struct WordIter {
    unsigned *p;
    unsigned &operator*() const { return *p; }
    WordIter &operator++() { ++p; return *this; }
    bool operator!=(const WordIter &o) const { return p != o.p; }
};

/* @implements 0x06544c us f_06544c
   WHAT IT DOES: std::fill over [first, last) of words with the value at a2.
   HOW: the library loop on a class iterator; the cursor is kept in a stack slot (stored
   at entry and after the loop).
   WAITS: no
   entry: a0 = first, a1 = last, a2 = pointer to the value; exit: none. */
extern "C" void f_06544c(WordIter first, WordIter last, const unsigned *x) {
    for (; first != last; ++first) *first = *x;
}

/* @implements 0x0698b8 us f_0698b8
   WHAT IT DOES: forwards to the shared constructor helper with tag 0 and returns the object pointer. */
extern "C" void *f_0698b8(void *self, void *a1, void *a2) {
    f_0698e4(self, a1, a2, 0);
    return self;
}

/* @implements 0x069a20 us f_069a20
   WHAT IT DOES: forwards to the shared constructor helper with tag 1 and returns the object pointer. */
extern "C" void *f_069a20(void *self, void *a1, void *a2) {
    f_0698e4(self, a1, a2, 1);
    return self;
}

/* @implements 0x069a4c us f_069a4c
   WHAT IT DOES: forwards to the shared constructor helper with tag 2 and returns the object pointer. */
extern "C" void *f_069a4c(void *self, void *a1, void *a2) {
    f_0698e4(self, a1, a2, 2);
    return self;
}

/* @implements 0x069a78 us f_069a78
   WHAT IT DOES: forwards to the shared constructor helper with tag 3 and returns the object pointer. */
extern "C" void *f_069a78(void *self, void *a1, void *a2) {
    f_0698e4(self, a1, a2, 3);
    return self;
}

/* @implements 0x069aa4 us f_069aa4
   WHAT IT DOES: forwards to the shared constructor helper with tag 4 and returns the object pointer. */
extern "C" void *f_069aa4(void *self, void *a1, void *a2) {
    f_0698e4(self, a1, a2, 4);
    return self;
}

/* @implements 0x0655a4 us f_0655a4
   WHAT IT DOES: allocates a 12-byte node and, when the address of its third word is non-null, constructs the first word of the source there. Returns the node.
   HOW: placement new through a throw() operator keeps the null test on node + 8; returning the node gives the node pseudo enough references to keep v0 (the temporary address goes to v1).
   WAITS: no
   entry: a1 = source word pointer; exit: v0 = node */
struct Word0655a4 {
    unsigned v;
    static void *operator new(unsigned, void *q) throw() { return q; }
    Word0655a4(unsigned x) : v(x) {}
};
extern "C" void *f_0655a4(void *unused, unsigned *src) {
    char *node = (char *)SwgHeapAlloc(12);
    new (node + 8) Word0655a4(*src);
    return node;
}

/* @implements 0x065634 us f_065634
   WHAT IT DOES: calls f_061620 with the arguments rotated one slot and a zero fourth argument, then stores the result word at offset 0 of the object. */
extern "C" void f_065634(void **self, void *a1, void *a2, void *a3) {
    *self = f_061620(a1, a2, a3, 0);
}

/* A reference-counted handle: object pointer and a shared count; copying bumps the count.
   Its placement new is declared throw(), so constructing in place tests the address for null. */
struct CountedHandle {
    void *obj;
    int *count;
    static void *operator new(unsigned, void *q) throw() { return q; }
    CountedHandle(const CountedHandle &o) {
        obj = o.obj;
        count = o.count;
        if (count) ++*count;
    }
};

/* @implements 0x065a5c us f_065a5c
   WHAT IT DOES: constructs n copies of a counted handle in place from the source handle,
   skipping null slots, and returns the end of the filled range (std::uninitialized_fill_n).
   HOW: the library loop under a try/catch(...) that only rethrows (its cleanup loop over the
   trivial destructors folds to nothing).
   WAITS: no
   entry: a0 = first slot, a1 = n, a2 = source handle; exit: v0 = first + n. */
extern "C" CountedHandle *f_065a5c(CountedHandle *first, unsigned n, const CountedHandle *x) {
    CountedHandle *cur = first;
    try {
        for (; n > 0; --n, ++cur) new (cur) CountedHandle(*x);
        return cur;
    } catch (...) {
        throw;
    }
}

/* @implements 0x065aec us f_065aec
   WHAT IT DOES: same as f_065a5c (identical bytes, a second instantiation): constructs n copies
   of a counted handle in place and returns the end of the range.
   HOW: as f_065a5c.
   WAITS: no
   entry: a0 = first slot, a1 = n, a2 = source handle; exit: v0 = first + n. */
extern "C" CountedHandle *f_065aec(CountedHandle *first, unsigned n, const CountedHandle *x) {
    CountedHandle *cur = first;
    try {
        for (; n > 0; --n, ++cur) new (cur) CountedHandle(*x);
        return cur;
    } catch (...) {
        throw;
    }
}

/* A 16-byte list node holding a counted handle at +8. */
struct HandleNode {
    HandleNode *next;
    HandleNode *prev;
    CountedHandle value;
};

/* @implements 0x065008 us HandleListNewNode
   WHAT IT DOES: allocates a 16-byte list node and copy-constructs the counted handle at its
   +8 from the source handle (bumping its count when set); returns the node.
   HOW: allocate, then placement-new the handle (null-checked address) from the source.
   WAITS: no
   entry: a1 = source handle; exit: v0 = node. */
extern "C" HandleNode *HandleListNewNode(void *unused, const CountedHandle *src) {
    (void)unused;
    HandleNode *node = (HandleNode *)SwgHeapAlloc(sizeof(HandleNode));
    new (&node->value) CountedHandle(*src);
    return node;
}

/* @draft 0x066fe0 us f_066fe0
   WHAT IT DOES: allocates a 24-byte node and, when the address of its pair slot at offset 16 is non-null, copy-constructs the two-word source pair there. Returns the node. */
struct Pair066fe0 {
    unsigned a, b;
    static void *operator new(unsigned, void *q) throw() { return q; }
};
extern "C" void *f_066fe0(void *unused, Pair066fe0 *src) {
    char *node = (char *)SwgHeapAlloc(24);
    new (node + 16) Pair066fe0(*src);
    return node;
}

/* @implements 0x069e5c us f_069e5c
   WHAT IT DOES: calls f_069ea0 with the two sub-object fields of the source object (the field at +40 offset by 364, and the field at +52) and then clears the reference-count link of this object through SwgHandleInit. Returns this. */
extern "C" void *f_069e5c(void *self, unsigned *obj) {
    f_069ea0((void *)(obj[10] + 364), (void *)obj[13]);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x0687b8 us f_0687b8
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to f_15f754, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_0687b8(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    f_15f754(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x068898 us f_068898
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to f_15f6f8, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_068898(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    f_15f6f8(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x0688e8 us f_0688e8
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to f_15f798, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_0688e8(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    f_15f798(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x068ab8 us f_068ab8
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to f_15f6dc, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_068ab8(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    f_15f6dc(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x068938 us f_068938
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to f_15fb50 with a flag of 1, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_068938(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    f_15fb50(r, 1);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x067e14 us f_067e14
   Remaining difference: the retail landing pad (jal _Unwind_Resume after the body) is not emitted.
   Remaining difference: the retail landing pad (jal _Unwind_Resume after the body) is not emitted.
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable, zeroes its two words after the vtable and hands it to SwgHandleInit together with this. Returns this. */
struct SwgFM { ~SwgFM() {} };
struct SwgFC {
    SwgFM m;
    SwgFC() {
        unsigned *n = (unsigned *)SwgObjectNew(12);
        n[0] = (unsigned)&ASIntegerVtable;
        n[1] = 0;
        n[2] = 0;
        SwgHandleInit(this, n);
    }
};
inline void *operator new(unsigned, void *p) { return p; }

extern "C" void *f_067e14(void *self) {
    new (self) SwgFC;
    return self;
}

/* @implements 0x067e68 us f_067e68
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable, zeroes its two words after the vtable and hands it to SwgHandleInit together with this. Returns this. */
struct SwgFC067e68 {
    SwgFM m;
    SwgFC067e68() {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)&ASIntegerVtable;
    n[1] = 0;
    n[2] = 0;
    SwgHandleInit(this, n);
    
    }
};
extern "C" void *f_067e68(void *self) {
    new (self) SwgFC067e68;
    return self;
}

/* @implements 0x069ad0 us f_069ad0
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable and tag 38 in its third word, hands it to SwgHandleInit together with this, and returns this. */
struct SwgFC069ad0 {
    SwgFM m;
    SwgFC069ad0() {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)&ASIntegerVtable;
    n[2] = 38;
    n[1] = 0;
    SwgHandleInit(this, n);
    
    }
};
extern "C" void *f_069ad0(void *self) {
    new (self) SwgFC069ad0;
    return self;
}

/* @implements 0x069b28 us f_069b28
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable and tag 40 in its third word, hands it to SwgHandleInit together with this, and returns this. */
struct SwgFC069b28 {
    SwgFM m;
    SwgFC069b28() {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)&ASIntegerVtable;
    n[2] = 40;
    n[1] = 0;
    SwgHandleInit(this, n);
    
    }
};
extern "C" void *f_069b28(void *self) {
    new (self) SwgFC069b28;
    return self;
}

/* @implements 0x069b80 us f_069b80
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable and tag 39 in its third word, hands it to SwgHandleInit together with this, and returns this. */
struct SwgFC069b80 {
    SwgFM m;
    SwgFC069b80() {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)&ASIntegerVtable;
    n[2] = 39;
    n[1] = 0;
    SwgHandleInit(this, n);
    
    }
};
extern "C" void *f_069b80(void *self) {
    new (self) SwgFC069b80;
    return self;
}

/* @implements 0x069bd8 us f_069bd8
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable and tag 37 in its third word, hands it to SwgHandleInit together with this, and returns this. */
struct SwgFC069bd8 {
    SwgFM m;
    SwgFC069bd8() {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)&ASIntegerVtable;
    n[2] = 37;
    n[1] = 0;
    SwgHandleInit(this, n);
    
    }
};
extern "C" void *f_069bd8(void *self) {
    new (self) SwgFC069bd8;
    return self;
}

/* @implements 0x069c30 us f_069c30
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable and tag 32 in its third word, hands it to SwgHandleInit together with this, and returns this. */
struct SwgFC069c30 {
    SwgFM m;
    SwgFC069c30() {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)&ASIntegerVtable;
    n[2] = 32;
    n[1] = 0;
    SwgHandleInit(this, n);
    
    }
};
extern "C" void *f_069c30(void *self) {
    new (self) SwgFC069c30;
    return self;
}

/* @implements 0x069c88 us f_069c88
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable and tag 8 in its third word, hands it to SwgHandleInit together with this, and returns this. */
struct SwgFC069c88 {
    SwgFM m;
    SwgFC069c88() {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)&ASIntegerVtable;
    n[2] = 8;
    n[1] = 0;
    SwgHandleInit(this, n);
    
    }
};
extern "C" void *f_069c88(void *self) {
    new (self) SwgFC069c88;
    return self;
}

/* @implements 0x069ce0 us f_069ce0
   WHAT IT DOES: allocates a 12-byte object with the rodata vtable at ASIntegerVtable, takes the byte at offset 328 of the object held at +56 of the source as its tag word, hands it to SwgHandleInit together with this, and returns this. */
struct SwgFC069ce0 {
    SwgFM m;
    SwgFC069ce0(unsigned *n, unsigned *obj) {
        unsigned char *src = (unsigned char *)obj[14];
        unsigned tag = (unsigned)(int)(signed char)src[328];
        n[0] = (unsigned)&ASIntegerVtable;
        n[2] = tag;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_069ce0(void *self, unsigned *obj) {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    new (self) SwgFC069ce0(n, obj);
    return self;
}

/* @implements 0x069e08 us f_069e08
   WHAT IT DOES: calls HandleListInsert with two stack temporaries, the first receiving the sub-object at +40 offset by 364 and the second holding that sub-object's second word, and the object's field at +52, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_069e08(void *self, unsigned *obj) {
    unsigned L1[4];
    unsigned L2[4];
    unsigned *sub = (unsigned *)(obj[10] + 364);
    L2[0] = sub[1];
    HandleListInsert(L1, sub, L2, (void *)obj[13]);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x06a534 us f_06a534
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant Math.E (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06a534 {
    SwgFM m;
    SwgFC06a534(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 2.718281828459045;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06a534(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a534(n);
    return self;
}

/* @implements 0x06a7b8 us f_06a7b8
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant LOG2E (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06a7b8 {
    SwgFM m;
    SwgFC06a7b8(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 1.4426950408889634;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06a7b8(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a7b8(n);
    return self;
}

/* @implements 0x06a8f0 us f_06a8f0
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant LN10 (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06a8f0 {
    SwgFM m;
    SwgFC06a8f0(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 2.302585092994046;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06a8f0(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a8f0(n);
    return self;
}

/* @implements 0x06aa50 us f_06aa50
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant PI (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06aa50 {
    SwgFM m;
    SwgFC06aa50(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 3.141592653589793;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06aa50(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06aa50(n);
    return self;
}

/* @implements 0x06aecc us f_06aecc
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant SQRT1_2 (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06aecc {
    SwgFM m;
    SwgFC06aecc(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 0.7071067811865476;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06aecc(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06aecc(n);
    return self;
}

/* @implements 0x06af34 us f_06af34
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant SQRT2 (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06af34 {
    SwgFM m;
    SwgFC06af34(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 1.4142135623730951;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06af34(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06af34(n);
    return self;
}

/* @implements 0x066e94 us f_066e94
   WHAT IT DOES: allocates a 20-byte list node and constructs its element (at +16) from the
   source with f_05e4a8; if the construction throws, the node is freed (SwgHeapFree) and the
   exception rethrown. Returns the node.
   HOW: allocate; try { null-checked construct } catch (...) { free node; throw; }.
   WAITS: no
   entry: a1 = source element; exit: v0 = node. */
extern "C" void *f_066e94(void *unused, void *a1) {
    (void)unused;
    char *n = (char *)SwgHeapAlloc(20);
    try {
        char *p = n + 16;
        if (p) f_05e4a8(p, a1);
    } catch (...) {
        SwgHeapFree(n);
        throw;
    }
    return n;
}

/* @draft 0x066e1c us f_066e1c
   WHAT IT DOES: allocates a 40-byte node and, when the address of its sub-object at offset 16 is non-null, copy-constructs the source's five words and the counted pointer there (bumping the count when the pointer is non-null). Returns the node.
   Remaining difference (15/30 words): which base each store uses. Retail writes w1 through the
   tested node+16 register (t1) and every other word through the node (a3: 16, 24 .. 36);
   ours writes w0 through the node and the rest through node+16 (the constructor's this), with
   the two registers swapped (node+16 a3, node t1). The same base choice as f_066f5c; the pair
   case f_066fe0 (w0 via the node, w1 via this) matches retail. */
struct Six066e1c {
    int w0, w1, w2, w3, w4; int *cnt;
    static void *operator new(unsigned, void *q) throw() { return q; }
    Six066e1c(const Six066e1c &o) : w0(o.w0), w1(o.w1), w2(o.w2), w3(o.w3), w4(o.w4), cnt(o.cnt) { if (cnt) ++*cnt; }
};
extern "C" void *f_066e1c(void *unused, Six066e1c *src) {
    char *node = (char *)SwgHeapAlloc(40);
    new (node + 16) Six066e1c(*src);
    return node;
}

/* @implements 0x0672b0 us f_0672b0
   WHAT IT DOES: when the object at +228 of the source's child is non-null, calls its virtual slot 23 on the object at +52 and passes that result to its virtual slot 6, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_0672b0(void *self, unsigned *obj) {
    unsigned *s = (unsigned *)((unsigned *)obj[14])[57];
    if (s != 0) {
        void *o = (void *)((unsigned *)obj[13])[0];
        void *r = ((void *(*)(void *))((void **)*(void **)o)[23])(o);
        ((void (*)(void *, void *))((void **)*(void **)s)[6])(s, r);
    }
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x067320 us f_067320
   WHAT IT DOES: when the object at +228 of the source's child is non-null, calls its virtual slot 23 on the object at +52 and passes that result to its virtual slot 8, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *f_067320(void *self, unsigned *obj) {
    unsigned *s = (unsigned *)((unsigned *)obj[14])[57];
    if (s != 0) {
        void *o = (void *)((unsigned *)obj[13])[0];
        void *r = ((void *(*)(void *))((void **)*(void **)o)[23])(o);
        ((void (*)(void *, void *))((void **)*(void **)s)[8])(s, r);
    }
    SwgHandleInit(self, 0);
    return self;
}
/* @draft 0x065aa0 us f_065aa0
   Remaining difference (14 of 19 words): retail keeps a second register for the source element (a3, set from a0 before the loop and from the incremented value at its end: a copy of the cursor that loop.c turned into a giv) and loads the count before the object; here the loads go straight through the cursor. A post-increment `*first++` does make a separate copy but moves the increment into the null-guarded arm (retail increments on both paths), so it is not the shape.
   WHAT IT DOES: copies the counted handles of [first, last) into dst in place (std::uninitialized_copy), skipping null slots; returns the end of the filled range. */
static inline void SwgConstructHandle(CountedHandle *p, const CountedHandle &v) { new (p) CountedHandle(v); }
extern "C" CountedHandle *f_065aa0(CountedHandle *first, CountedHandle *last, CountedHandle *dst) {
    CountedHandle *cur = dst;
    try {
        for (; first != last; ++first, ++cur) SwgConstructHandle(cur, *first);
        return cur;
    } catch (...) {
        throw;
    }
}

/* @implements 0x0655dc us f_0655dc
   WHAT IT DOES: walks a singly linked list of nodes (next at +8, child at +12), recursing into each child and then releasing the node through SwgHeapFree. */
extern "C" void f_0655dc(void *self, unsigned *node) {
    while (node != 0) {
        f_0655dc(self, (unsigned *)node[3]);
        unsigned *next = (unsigned *)node[2];
        SwgHeapFree(node);
        node = next;
    }
}

/* @draft 0x066f04 us f_066f04
   WHAT IT DOES: allocates a 36-byte record and, when the address of its inner five-word group at offset 16 is not null, copy-constructs the five words from the source there.
   Remaining difference (12/22, w78): retail loads all five words (16, 0, 4, 8, 12) then stores them through two bases (16(t1), 28(v0), 16(v0), 4(t1), 24(v0)); the implicit copy constructor gives load/store pairs (12/22 too), so it is not a plain trivial copy. */
struct Five066f04 {
    int w0, w1, w2, w3; void *w4;
    static void *operator new(unsigned, void *q) throw() { return q; }
    Five066f04(const Five066f04 &o) : w0(o.w0), w1(o.w1), w2(o.w2), w3(o.w3), w4(o.w4) {}
};
extern "C" void *f_066f04(void *unused, Five066f04 *src) {
    char *node = (char *)SwgHeapAlloc(36);
    new (node + 16) Five066f04(*src);
    return node;
}
struct HandleElem8 { int a, b; };
struct HandleIter8 {
    HandleElem8 *p;
    HandleElem8 &operator*() const { return *p; }
    HandleIter8 &operator++() { ++p; return *this; }
    bool operator!=(const HandleIter8 &o) const { return p != o.p; }
};
/* @draft 0x0659fc us f_0659fc
   Remaining difference (18 of 25 words, 100 vs 96 bytes): the address-taken class iterator is as retail's (slot sp+0, store at entry, increment through memory after the call), but ours returns the cursor by loading the slot at the join of the two exits, where retail has the return value in v0 on both paths (v0 = a0 at entry, v0 = v1 in the back-branch's delay slot) and loops on a register copy; a do-while with the entry test written out changes the frame (23 of 24 words).
   WHAT IT DOES: calls SwgHandleAssign on every 8-byte element from first up to last, passing the arg each time, and returns the final cursor (last). */
extern "C" HandleIter8 f_0659fc(HandleIter8 first, HandleIter8 last, void *arg) {
    for (; first != last; ++first) SwgHandleAssign(&*first, arg);
    return first;
}

/* @implements 0x06a820 us f_06a820
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant LOG10E (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06a820 {
    SwgFM m;
    SwgFC06a820(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 0.4342944819032518;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06a820(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a820(n);
    return self;
}

/* @implements 0x06a888 us f_06a888
   WHAT IT DOES: allocates a 16-byte object holding the rodata vtable at ASFloatVtable, a zero word and the double constant LN2 (the Math object's constant) in its last two words, hands it to SwgHandleInit together with this, and returns this.
   HOW: the allocation is made by the caller, outside the constructor's cleanup region (the empty-destructor member), so the call does not end a basic block in sched2 and the memory unit left busy by the prologue stores delays the constant load, which puts the vtable lui first; the constant is a double literal (a literal pool load).
   WAITS: no
   entry: a0 = this; exit: v0 = this */
struct SwgFC06a888 {
    SwgFM m;
    SwgFC06a888(unsigned *n) {
        n[0] = (unsigned)&ASFloatVtable;
        *(double *)(n + 2) = 0.6931471805599453;
        n[1] = 0;
        SwgHandleInit(this, n);
    }
};
extern "C" void *f_06a888(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a888(n);
    return self;
}
struct SwgPmRet { int a, b, c; };
struct SwgPmObj { };
typedef SwgPmRet (SwgPmObj::*SwgPmFn)(int);
/* @draft 0x065d94 us f_065d94
   Remaining difference: the by-value result is built through the hidden pointer as retail does, but the flag chain (lbu/xori/andi) is allocated v1 and the function pointer v0; retail has them the other way (three words).
   WHAT IT DOES: calls the pointer-to-member of table D_1d2ec8 selected by desc[3] on obj with x, returning the callee's by-value result through the hidden pointer (the pointer is the return value). */
extern SwgPmFn D_1d2ec8[];
extern "C" SwgPmRet f_065d94(SwgPmObj *obj, int x, int *desc) {
    SwgPmFn pm = D_1d2ec8[desc[3]];
    return (obj->*pm)(x);
}

/* @draft 0x0663f0 us f_0663f0
   Remaining difference: the by-value result is built through the hidden pointer as retail does, but the flag chain (lbu/xori/andi) is allocated v1 and the function pointer v0; retail has them the other way (three words).
   WHAT IT DOES: calls the pointer-to-member of table D_1d2f00 selected by desc[3] on obj with x, returning the callee's by-value result through the hidden pointer (the pointer is the return value). */
extern SwgPmFn D_1d2f00[];
extern "C" SwgPmRet f_0663f0(SwgPmObj *obj, int x, int *desc) {
    SwgPmFn pm = D_1d2f00[desc[3]];
    return (obj->*pm)(x);
}

/* @draft 0x066728 us f_066728
   Remaining difference: the by-value result is built through the hidden pointer as retail does, but the flag chain (lbu/xori/andi) is allocated v1 and the function pointer v0; retail has them the other way (three words).
   WHAT IT DOES: calls the pointer-to-member of table D_1d3018 selected by desc[3] on obj with x, returning the callee's by-value result through the hidden pointer (the pointer is the return value). */
extern SwgPmFn D_1d3018[];
extern "C" SwgPmRet f_066728(SwgPmObj *obj, int x, int *desc) {
    SwgPmFn pm = D_1d3018[desc[3]];
    return (obj->*pm)(x);
}

} /* namespace swgF */

/* ---- swg2b ---- */
/* TU 117 fragment by worker swg2b: retail 0x05c8d0..0x05dc90 range (C++ with exceptions).
   Partial: only the functions analysed so far are transcribed, all as drafts. */

namespace swg2b {

extern "C" {

void SwgHeapFree(void *p);
void *SwgHeapAlloc(void *n);
void SwgHandleReset(void *s);
void SwgHeapFreeNoThrow(void *s, void *tag);
void SwgHandleInit(void *s, int z);
void f_05c7dc(void *a, void *b);
void f_05c7dcn(void *, unsigned) __asm__("f_05c7dc");
void f_05c950(void *a, char *e1, char *e2, char *b, char *e3);
void SwgHandleInit(void *s, int z);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);

}

struct G2 {
    int w[4];
    ~G2() {}
};

struct Pr {
    void *a;
    void *b;
    Pr() {}
    Pr(const Pr &o) {
        a = o.a;
        b = o.b;
        if (b) ++*(int *)b;
    }
    ~Pr() { SwgHandleReset(this); }
};

extern "C" {

/* @implements 0x05db44 us SwgObjectDelete
   WHAT IT DOES: calls SwgHeapFree on the pointer minus 4.
   Remaining difference: not yet compared. */
void SwgObjectDelete(char *a0) {
    G2 g;
    SwgHeapFree(a0 - 4);
}

/* @implements 0x05db08 us SwgObjectNew
   WHAT IT DOES: allocates a node through SwgHeapAlloc for the pointer at +4, stores that pointer in it
   and returns the node address plus 4.
   Remaining difference: not yet compared. */
void *SwgObjectNew(char *a0) {
    G2 g;
    char *s0 = a0 + 4;
    char **v0 = (char **)SwgHeapAlloc(s0);
    *v0 = s0;
    return (char *)v0 + 4;
}

/* @implements 0x05da50 us f_05da50
   WHAT IT DOES: frees each node of the circular list headed at +4 with SwgHeapFree, then makes the
   head self-linked. */
void f_05da50(char *a0) {
    char *head = *(char **)(a0 + 4);
    char *s0 = *(char **)head;
    if (s0 != head) {
        do {
            char *t = s0;
            s0 = *(char **)s0;
            SwgHeapFree(t);
            head = *(char **)(a0 + 4);
        } while (s0 != head);
    }
    *(char **)head = head;
    *(char **)(head + 4) = head;
}

/* @implements 0x05dcb8 us TaggedIteratorLess
   WHAT IT DOES: less-than of two tagged iterator values: when both tags at +4 are valid (not -1) the signed tags compare; a valid tag orders before an empty one; when both are empty the words at +12 compare unsigned.
   HOW: the same separate-step tag tests as f_05df80 (the second tag is re-read after the first test); the last compare goes through an inline bool helper, which gives the andi 0xff and keeps the result in a0.
   WAITS: no
   entry: a0, a1 = the two values; exit: v0 = 1 when a0 orders before a1. */
struct TagVal05dcb8 { int pad; int tag; int pad2; unsigned x; };
static inline bool LessWord05dcb8(unsigned a, unsigned b) { return a < b; }
bool TaggedIteratorLess(TagVal05dcb8 *self, TagVal05dcb8 *o) {
    if (self->tag != -1 && o->tag != -1) return self->tag < o->tag;
    if (self->tag != -1) {
        if (o->tag == -1) return true;
    }
    if (self->tag == -1) {
        if (o->tag != self->tag) return false;
    }
    return LessWord05dcb8(self->x, o->x);
}

/* @draft 0x05db84 us SwgStringRelease
   WHAT IT DOES: reads the object at the first word of *a0, decrements its counter at -4 inside an
   interrupt-disabled section, and calls SwgHeapFreeNoThrow when the old counter was zero or less.
   Remaining difference (9 of 28 words): with the volatile counter form of the other string releases the body is retail's; only the delay slot of the final `blez s1` differs: retail fills it from the branch target (`move a0,s2`, the call argument) and keeps `lw ra` behind the call arm, ours fills it with the epilogue's `lw ra` (reorg takes the fall-through thread because the call arm is predicted unlikely; the same cause as f_058a44 and f_0552c4). */
void SwgStringRelease(char **a0) {
    G2 g;
    char *s0 = *a0;
    char *s2 = s0 - 12;
    int intr = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int s1 = *c;
    *c += -1;
    sceKernelCpuResumeIntr(intr);
    if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
}

/* @draft 0x05c8d0 us f_05c8d0
   WHAT IT DOES: appends the string at *a1 to the string at *a0 (rep layout: length at -12,
   capacity at -8), growing through f_05c7dc when the capacity is too small.
   Remaining difference (27 of 32 words): the reserve call takes the needed length (size + other size) as in retail, size now 124 bytes as retail; the string pointers sit in a2/t1 in retail and the source pointer is copied to a3 only for the call, while here the allocation puts the second string in a3/t0 from the first load (register numbering of the two reloaded pseudos, not analysed further). */
void f_05c8d0(char **a0, char **a1) {
    char *A = *a0;
    char *B = *a1;
    unsigned n = *(int *)(B - 12) + *(int *)(A - 12);
    if (*(unsigned *)(A - 8) < n) {
        f_05c7dcn(a0, n);
        B = *a1;
        A = *a0;
    }
    char *endA = A + *(int *)(A - 12);
    char *endB = B + *(int *)(B - 12);
    f_05c950(a0, endA, endA, B, endB);
}

/* @implements 0x052788 us SwgLoadTopHandle
   WHAT IT DOES: copies the counted handle held by the top node of the tree at +328 (header at
   +332, top node = header->parent) into the handle slot this + index*8 + 296: resets the slot,
   copies the object and count pointers and bumps the count when set; nothing when the slot is
   the node's own handle.
   HOW: the top-node iterator is a 16-byte local whose node word is written twice (header, then
   top node) and never read, as in 0x0552c4 and 0x052720; it and the node link are int, so the
   load of the link may read the first store and flow keeps both. The count pointer is stored
   before its test (handle copy).
   WAITS: no
   entry: a0 = object, a1 = slot index */
struct Handle052788 { char *object; int *count; };
void SwgLoadTopHandle(char *a0, unsigned index) {
    Handle052788 *slot = (Handle052788 *)(a0 + (index << 3) + 296);
    int it[4];
    it[0] = *(int *)(a0 + 332);
    int top = *(int *)(it[0] + 4);
    it[0] = top;
    Handle052788 *src = (Handle052788 *)(top + 8);
    if (slot == src) return;
    SwgHandleReset(slot);
    slot->object = src->object;
    slot->count = src->count;
    if (slot->count) ++*slot->count;
}

/* @implements 0x05cbd4 us RbTreeIteratorIncrement
   WHAT IT DOES: red-black tree iterator increment: moves the node pointer in *it to its in-order successor (leftmost node of the right subtree, else the first ancestor of which the node is in the left subtree).
   HOW: the library _Rb_tree_increment written directly in the function with the node field read and written through memory (the iterator is the argument), as the decrement RbTreeIteratorDecrement.
   WAITS: no
   entry: a0 = iterator (node pointer); exit: *a0 updated */
struct RbBase05cbd4 { int color; RbBase05cbd4 *parent; RbBase05cbd4 *left; RbBase05cbd4 *right; };
struct RbIter05cbd4 { RbBase05cbd4 *node; };
void RbTreeIteratorIncrement(char **it) {
    RbIter05cbd4 *self = (RbIter05cbd4 *)it;
    if (self->node->right != 0) {
        self->node = self->node->right;
        while (self->node->left != 0) self->node = self->node->left;
    } else {
        RbBase05cbd4 *y = self->node->parent;
        while (self->node == y->right) {
            self->node = y;
            y = y->parent;
        }
        if (self->node->right != y) self->node = y;
    }
}

/* @implements 0x05de94 us f_05de94
   WHAT IT DOES: when the object at +4 of a0 is non-null, copies the pair at a2 into a local
   (taking a reference), calls its virtual slot 45 with a0 as this, and releases the local.
   HOW: the local's scope ends before the result is tested, so the raw result lives across its
   destructor (s0) and 1 / 0 come from branches; the false return is one block shared with the
   null-object exit (its two predecessors keep if-conversion from making an sltu).
   WAITS: no
   entry: a0 = object, a1 = key, a2 = counted pair; exit: v0 = 1 if the call returned nonzero */
int f_05de94(char *a0, void *a1, Pr *a2) {
    char *obj = *(char **)(a0 + 4);
    if (obj) {
        typedef int (*vf)(void *, void *, void *, void *);
        int r;
        {
            Pr tmp(*a2);
            r = ((vf)(*(void ***)obj)[45])(obj, a0, a1, &tmp);
        }
        if (r) return 1;
    }
    return 0;
}

/* @implements 0x05dbf4 us f_05dbf4
   WHAT IT DOES: when the object at +4 of a1 is non-null, asks its virtual slot 44 for a pair,
   stores that pair in the object at a0 (with a reference) or clears a0 through SwgHandleInit.
   HOW: the pair local has no destructor (retail has no landing pad); it is reset explicitly on
   both paths, and the null-object exit shares the SwgHandleInit tail with the null-pair path.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = key; exit: v0 = a0 */
struct Pair05dbf4 { void *object; int *count; };
void *f_05dbf4(char *s0, char *a1, void *a2) {
    char *obj = *(char **)(a1 + 4);
    if (obj) {
        Pair05dbf4 tmp;
        typedef void (*vf)(void *, void *, void *, void *);
        ((vf)(*(void ***)obj)[44])(&tmp, obj, a1, a2);
        if (tmp.object) {
            Pair05dbf4 *dst = (Pair05dbf4 *)s0;
            dst->object = tmp.object;
            dst->count = tmp.count;
            if (dst->count) ++*dst->count;
            SwgHandleReset(&tmp);
            return s0;
        }
        SwgHandleReset(&tmp);
    }
    SwgHandleInit(s0, 0);
    return s0;
}

}

}

/* ---- swg2c ---- */
/* TU 117 fragment swg2c: retail 0x05df24..0x061cc8 (the Flash/ActionScript player range,
   C++ with exceptions). Shared-pointer style copy and release helpers, list and vector
   helpers, and the ASContextImpl property hook trace and insert wrappers. Callees outside
   this fragment are declared extern "C" with their retail addresses. */

namespace swg2c {

extern "C" {

extern char ASStringVtable[];
extern char D_1a3134[];
extern char D_1a30d0[];

void *SwgHeapAlloc(void *);
void SwgHeapFree(void *);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgHandleReset(char *);
void SwgStringRelease(void *);
char *f_05f708(char *, char *, char *, int);
void f_05f774(char *, char *, int, int);
void f_060920(void *, unsigned, unsigned, unsigned);
void *memmove(void *, const void *, unsigned);
int iprintf(const char *, ...);
void _Unwind_Resume(void *);
void *HandleListNewNode(void *, void *);
void *f_0655a4(void *, void *);
unsigned char TaggedIteratorLess(char *, void *);
void SwgObjectDelete(void *);

/* @draft 0x061c7c us f_061c7c
   WHAT IT DOES: copies the counted handles in [first, last) into the uninitialized array d,
   bumping each copied count, and returns the end of the copies (uninitialized_copy).
   HOW: the library loop `for (; first != last; ++first, ++d) construct(d, *first)` with a
   placement operator new declared throw(), whose null check is retail's test of d; the inline
   construct's reference to *first is retail's second pointer (v1).
   Remaining difference (16/19 words, 68 vs 76 bytes): retail keeps three registers, first (a0),
   a copy of it used for the loads (v1, set from first at entry and from first+8 in the bne delay
   slot) and first+8 (v0); ours does the loads from a0 and dbr makes the d test a beqzl. Same
   bytes as the earlier explicit loop; where retail's extra copy comes from is not found. */
struct Handle061c7c {
    char *object;
    int *count;
    static void *operator new(unsigned, void *q) throw() { return q; }
    Handle061c7c(const Handle061c7c &o) : object(o.object), count(o.count) { if (count) ++*count; }
};
static inline void Construct061c7c(Handle061c7c *p, const Handle061c7c &v) { new (p) Handle061c7c(v); }
Handle061c7c *f_061c7c(Handle061c7c *first, Handle061c7c *last, Handle061c7c *d) {
    for (; first != last; ++first, ++d) Construct061c7c(d, *first);
    return d;
}

/* @draft 0x060ac4 us f_060ac4
   WHAT IT DOES: if the count stored at -4 of the buffer is positive, calls f_060920 on the
   object with zero arguments; then stores -1 at -4 of the buffer (string _M_leak_hard: mutate
   when shared, then mark leaked).
   Remaining difference (11/20 words): block order only. Retail places the call arm after the
   epilogue (bgtz to it, j back), so bb-reorder saw the call arm below 50%; ours keeps it inline
   because the branch estimate (bp dump) is 61.7% for the call arm, the Dempster-Shafer
   combination of the opcode "values are positive" heuristic (21% for the <= 0 jump) and the call
   heuristic (70%). Retail's test must have escaped the opcode heuristic (which fires on a signed
   compare with 0, 1 or -1); spelling not found. */
void f_060ac4(char **s) {
    char *v = *s;
    if (*(int *)(v - 4) > 0) {
        f_060920(s, 0, 0, 0);
        v = *s;
    }
    *(int *)(v - 4) = -1;
}

/* @implements 0x05f4d0 us f_05f4d0
   WHAT IT DOES: constructs an empty red-black tree header (the map's) in place: allocates the
   24-byte header node (stored at +4), sets the node count at +8 to 0 and makes the node empty
   (color 0, no parent, left and right pointing at itself). Same as f_04ea4c with a bigger node.
   HOW: base class (empty-destructor guard base, allocates the node) plus derived constructor
   body; the guard base gives the _Unwind_Resume landing pad around the allocation.
   WAITS: no
   entry: a0 = storage for the tree; exit: none. */
struct TreeGuard05f4d0 { ~TreeGuard05f4d0() {} };
struct TreeNode05f4d0 { int color; TreeNode05f4d0 *parent; TreeNode05f4d0 *left; TreeNode05f4d0 *right; };
struct TreeBase05f4d0 : TreeGuard05f4d0 {
    int pad;
    TreeNode05f4d0 *header;
    TreeBase05f4d0() : header(0) {
        header = (TreeNode05f4d0 *)SwgHeapAlloc((void *)24);
    }
};
struct TreeHdr05f4d0 : TreeBase05f4d0 {
    int count;
    TreeHdr05f4d0() : count(0) {
        header->color = 0;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
inline void *operator new(unsigned, void *p) { return p; }
void f_05f4d0(char *self) {
    new (self) TreeHdr05f4d0;
}

/* @implements 0x061b28 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE6StringD1Ev
   WHAT IT DOES: stores the vtable address ASStringVtable into the object, destroys the sub-object at +28 with SwgStringRelease, then runs the base destructor SwgVariableBase_base_dtor on the object.
   HOW: derived destructor that sets the vtable, a member whose destructor calls SwgStringRelease, and a base whose destructor calls SwgVariableBase_base_dtor (the base destruction gives the landing pad around the member destructor); same pattern as ASSObject_base_dtor.
   WAITS: no
   entry: a0 = object; exit: none */
struct Base061b28 {
    void *vt; int pad[6];
    ~Base061b28() { SwgVariableBase_base_dtor(this); }
};
struct Mem061b28 {
    int p;
    ~Mem061b28() { SwgStringRelease(this); }
};
struct Der061b28 : Base061b28 {
    Mem061b28 m;
    ~Der061b28() { vt = ASStringVtable; }
};
void ASString_dtor(char *s) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE6StringD1Ev");
void ASString_dtor(char *s) {
    ((Der061b28 *)s)->~Der061b28();
}

/* @draft 0x061be0 us f_061be0
   WHAT IT DOES: allocates n four-byte elements and copies the bytes from the first pointer up to
   the second into them with memmove; returns the new block.
   Remaining difference (21/22 words, 84 vs 88 bytes): retail copies `last` into s0 and subtracts
   in place (move s0,a3; subu s0,s0,s1) with first in s1 and the block in s2; ours combines the
   argument copy into the subtract (subu s0,a3,a2 in the call's delay slot), first in s2, block
   in s1. Not analysed further. */
void *f_061be0(void *self, unsigned n, char *first, char *last) {
    (void)self;
    unsigned count = (unsigned)(last - first);
    void *d = SwgHeapAlloc((void *)(n << 2));
    memmove(d, first, count);
    return d;
}

/* @implements 0x05f64c us HandleListErase
   WHAT IT DOES: list erase(iterator): unlinks the node the iterator points at (its previous and
   next neighbours are joined), resets the node's element (a counted handle at +8, via
   SwgHandleReset), frees the node (SwgHeapFree) and returns an iterator to the next node.
   HOW: the iterator class has a copy constructor, so it is passed by reference (a2) and the
   result goes through a hidden pointer (a0); the node pointer is copied out of it first.
   WAITS: no
   entry: a0 = result iterator, a2 = pointer to the iterator to erase; exit: v0 = a0. */
struct EraseLinks { EraseLinks *next; EraseLinks *prev; };
struct EraseNode : EraseLinks { char data[1]; };
struct EraseIter {
    EraseNode *p;
    EraseIter(EraseNode *n) : p(n) {}
    EraseIter(const EraseIter &o) : p(o.p) {}
};
EraseIter HandleListErase(void *self, EraseIter pos) {
    EraseNode *n = pos.p;
    EraseLinks *next = n->next;
    EraseLinks *prev = n->prev;
    prev->next = next;
    next->prev = prev;
    SwgHandleReset((char *)n + 8);
    SwgHeapFree(n);
    return EraseIter((EraseNode *)next);
}

/* @implements 0x05e264 us f_05e264
   WHAT IT DOES: property hook trace: reports the value at +8 of the object through iprintf,
   choosing the format from the sign of that value and whether it matches the argument. */
void f_05e264(char *self, int a1) {
    char **t = (char **)self;
    int v1 = *(int *)(self + 8);
    int lim = -v1 - 1;
    int v0 = a1 < lim;
    if (v1 < 0) {
        if (v0) iprintf(D_1a3134, *t, -v1, a1);
    } else {
        if (v1 != a1) iprintf(D_1a30d0, *t, v1, a1);
    }
}

/* @draft 0x05f6a8 us f_05f6a8
   WHAT IT DOES: inserts the value (third argument) at index i of the vector held at the object:
   with i below the element count it calls f_05f708 at the element pointer, otherwise f_05f774
   with the end pointer and the excess count.
   Remaining difference (24 of 24 words, size 104 vs 96): loads and sra now as retail (end read first, element count an int); ours passes x to the two calls through two copies (a3 and a second register) where retail has one `move a3,a2` before the branch shared by both calls; cause of the second copy not found. */
void f_05f6a8(char *self, unsigned i, int x) {
    int *end = *(int **)(self + 8);
    int *begin = *(int **)(self + 4);
    int count = end - begin;
    int *pos = begin + i;
    if (i < count) {
        f_05f708(self, (char *)pos, (char *)end, x);
    } else {
        f_05f774(self, (char *)end, (int)(i - count), x);
    }
}

/* @implements 0x05df24 us SwgHandleAssign
   WHAT IT DOES: copy assignment of a reference-counted pointer pair: when the source is a
   different object, releases this object with SwgHandleReset, copies the two words from the source
   and bumps the count of the second word's target. */
void *SwgHandleAssign(char *self, char *o) {
    if (self != o) {
        SwgHandleReset(self);
        char *v0 = *(char **)o;
        char *v1 = *(char **)(o + 4);
        *(char **)(self + 4) = v1;
        *(char **)self = v0;
        if (v1) (*(int *)v1)++;
    }
    return self;
}

/* @implements 0x061b80 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE6StringD0Ev
   WHAT IT DOES: stores the vtable address ASStringVtable into the object, destroys the sub-object at +28 with SwgStringRelease and runs the base destructor SwgVariableBase_base_dtor, then calls SwgObjectDelete on the object (the deleting destructor).
   HOW: the destructor of ASString_dtor followed by the free call.
   WAITS: no
   entry: a0 = object; exit: none */
void ASString_deleting_dtor(char *s) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE6StringD0Ev");
void ASString_deleting_dtor(char *s) {
    ((Der061b28 *)s)->~Der061b28();
    SwgObjectDelete(s);
}

/* @implements 0x05f708 us f_05f708
   WHAT IT DOES: erases the range from the second pointer up to the third from the vector (the
   first argument): moves the tail down with memmove, then lowers the end pointer at +8 by the
   erased byte count rounded to whole words; returns the first pointer. */
char *f_05f708(char *self, char *pos, char *end, int x) {
    (void)x;
    char *v = *(char **)(self + 8);
    memmove(pos, end, (unsigned)(v - end));
    int n = (((int)(end - pos)) >> 2) << 2;
    *(char **)(self + 8) = *(char **)(self + 8) - n;
    return pos;
}

/* @implements 0x05df80 us f_05df80
   WHAT IT DOES: equality of two tagged iterator values: when both tags at +4 are valid (not -1)
   they are equal if the tags are equal; when exactly one is -1 they differ; when both are -1 the
   words at +12 are compared.
   HOW: the tag test is spelled as separate steps, so the second tag is re-read after the first
   test, as retail does.
   WAITS: no
   entry: a0, a1 = the two values; exit: v0 = 1 when equal. */
struct TagVal05df80 { int pad; int tag; int pad2; int x; };
bool f_05df80(TagVal05df80 *self, TagVal05df80 *o) {
    if (self->tag != -1 && o->tag != -1) return self->tag == o->tag;
    if (self->tag != -1) {
        if (o->tag == -1) return false;
    }
    if (self->tag == -1) {
        if (o->tag != self->tag) return false;
    }
    return self->x == o->x;
}

/* @implements 0x05e394 us HandleListInsert
   WHAT IT DOES: allocates a node from the two arguments with HandleListNewNode and links it into the
   list before the node the third argument points to, then stores the node into the first
   argument and returns that.
   Remaining difference: draft from the listing, not yet compared. */
char *HandleListInsert(char *self, void *a1, char **pp, void *a3) {
    char *n = (char *)HandleListNewNode(a1, a3);
    *(char **)n = *pp;
    *(char **)(n + 4) = *(char **)(*pp + 4);
    *(char **)(*(char **)(*pp + 4)) = n;
    *(char **)(*pp + 4) = n;
    *(char **)self = n;
    return self;
}

struct FindNode { int color; FindNode *parent; FindNode *left; FindNode *right; unsigned key; };
struct FindMap { int pad; FindNode *header; };
struct FindIter {
    FindNode *p;
    FindIter(FindNode *n) : p(n) {}
    FindIter(const FindIter &o) : p(o.p) {}
    bool operator==(const FindIter &o) const { return p == o.p; }
};
struct FindLess { bool operator()(const unsigned &a, const unsigned &b) const { return a < b; } };

/* @implements 0x05f56c us f_05f56c
   WHAT IT DOES: map find-position: lower-bound search on the tree under the header (word +4 of
   the map) for the key at a2; stores the found node into the result iterator, or the header
   (end) when the key is absent or less than the node's key, and returns the iterator.
   HOW: library loop (bool functor in a local, tested negated), then the iterator temporaries
   j and end (address-taken, so both live in the stack frame) and the j == end || key < key(j)
   test.
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
FindIter f_05f56c(FindMap *map, const unsigned *key) {
    FindNode *y = map->header;
    FindNode *x = y->parent;
    while (x != 0) {
        bool lt = FindLess()(x->key, *key);
        if (!lt) {
            y = x;
            x = x->left;
        } else {
            x = x->right;
        }
    }
    FindIter j(y);
    FindIter e(map->header);
    if (j == e || FindLess()(*key, j.p->key)) return e;
    return j;
}

/* @implements 0x05f5dc us f_05f5dc
   WHAT IT DOES: map find-position: lower-bound search on the tree under the header (word +4 of
   the map) for the key at a2; stores the found node into the result iterator, or the header
   (end) when the key is absent or less than the node's key, and returns the iterator. Identical bytes to f_05f56c (a second instantiation).
   HOW: library loop (bool functor in a local, tested negated), then the iterator temporaries
   j and end (address-taken, so both live in the stack frame) and the j == end || key < key(j)
   test.
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
FindIter f_05f5dc(FindMap *map, const unsigned *key) {
    FindNode *y = map->header;
    FindNode *x = y->parent;
    while (x != 0) {
        bool lt = FindLess()(x->key, *key);
        if (!lt) {
            y = x;
            x = x->left;
        } else {
            x = x->right;
        }
    }
    FindIter j(y);
    FindIter e(map->header);
    if (j == e || FindLess()(*key, j.p->key)) return e;
    return j;
}


/* @implements 0x0613e8 us f_0613e8
   WHAT IT DOES: same node insertion as HandleListInsert, allocating through f_0655a4 instead of
   HandleListNewNode: builds a node from the two arguments, links it before the node the third argument
   points to, stores it into the first argument and returns that. */
char *f_0613e8(char *self, void *a1, char **pp, void *a3) {
    char *n = (char *)f_0655a4(a1, a3);
    *(char **)n = *pp;
    *(char **)(n + 4) = *(char **)(*pp + 4);
    *(char **)(*(char **)(*pp + 4)) = n;
    *(char **)(*pp + 4) = n;
    *(char **)self = n;
    return self;
}

/* @implements 0x05dff0 us f_05dff0
   WHAT IT DOES: map lower_bound over a tree whose node test is the out-of-line key comparison TaggedIteratorLess: walks from the root of the second argument's header (+4); when the test is false it keeps the node and goes left, when true it goes right; stores the last kept node (the header when none) into the first argument and returns that.
   HOW: the library loop of rule 9 (`lt` kept in a local, the negated test first); the test result is a byte (`unsigned char lt`) taken from the int-returning call, which gives retail's `andi 0xff`.
   WAITS: no
   entry: a0 = result slot, a1 = the tree owner, a2 = key; exit: v0 = a0, *a0 = the node. */
int f_05dcb8b(char *, void *) __asm__("TaggedIteratorLess");
char *f_05dff0(char *self, char *a1, void *a2) {
    char *s1 = *(char **)(a1 + 4);
    char *s0 = *(char **)(s1 + 4);
    if (s0) {
        do {
            unsigned char lt = f_05dcb8b(s0 + 16, a2);
            if (!lt) {
                s1 = s0;
                s0 = *(char **)(s0 + 8);
            } else {
                s0 = *(char **)(s0 + 12);
            }
        } while (s0);
    }
    *(char **)self = s1;
    return self;
}

}  // extern "C"

}  // namespace swg2c

/* ---- swg3e ---- */
/* TU 117 fragment swg3e: untagged functions of the SWG Flash/ActionScript player (list_04). */

namespace swg3e {


extern "C" {
void *SwgHeapAlloc(unsigned n);
void *SwgObjectNew(unsigned n);
void SwgHandleInit(void *self, void *a1);
void SwgObjectDelete(void *);
double drand48(void);
int f_06b624(void *, void *, void *);
void f_15f714(void *, void *);
void f_15f6f8(void *);
extern char ASIntegerVtable[];
extern char ASFloatVtable[];
extern char ASBooleanVtable[];
int f_15e0f4(void *);
void f_15f190(void *, float *, float *);
void f_15f1bc(void *, float *, float *);
double f_11c6d8(double, double);
double f_11cd44(double, double);
void f_068bc0(void *, void *, int);
void f_068e6c(void *, void *, int);
int f_15c278(void *, int);
}

struct Ref { int a, b; Ref(void *p); ~Ref() {} };
inline Ref::Ref(void *p) { SwgHandleInit(this, p); }
struct NumD {
    void *vt; int z; double d;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    NumD(double x) { vt = (void *)ASFloatVtable; d = x; z = 0; }
};
struct NumI {
    void *vt; int z; int v;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    NumI(int x) { vt = (void *)ASIntegerVtable; v = x; z = 0; }
};
extern "C" {
double f_11c448(double);
double f_11c590(double);
double f_11b514(double);
double f_11bafc(double);
double f_11bce8(double);
double f_11c848(double);
double f_11be14(double);
double f_11cba8(double);
double f_11c018(double);
double f_11d280(double);
double f_11c12c(double);
}

inline double vc(char *obj) {
    void *a = **(void ***)(obj + 52);
    return ((double (*)(void *))((void **)*(void **)a)[24])(a);
}

extern "C" {
int f_15e128(void *);
}

inline double vc2(char *obj) {
    void *a = ((void **)*(void **)(obj + 52))[2];
    return ((double (*)(void *))((void **)*(void **)a)[24])(a);
}

inline void *vc9(char *obj) {
    void *v = *(void **)(obj + 44);
    return ((void *(*)(void *))((void **)*(void **)v)[9])(v);
}

struct NumB {
    void *vt; int z; unsigned char b;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    NumB(unsigned char x) { vt = (void *)ASBooleanVtable; b = x; z = 0; }
};
struct Ref0 { int a, b; ~Ref0() {} };
struct H { int a; int *rc; H(const H &o) { a = o.a; rc = o.rc; if (rc) ++*rc; } };
struct V { int w0, w1, w2, w3, w4, w5; int *rc; V(const V &o) { int *r = o.rc; w0 = o.w0; w1 = o.w1; w2 = o.w2; w3 = o.w3; w4 = o.w4; w5 = o.w5; rc = r; if (rc) ++*rc; } };
struct N { int l, r, p, q; V v; };
inline void *operator new(unsigned, void *p) throw() { return p; }
struct Num {
    void *vt; int z; double d;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    Num() { double t = drand48(); vt = (void *)ASFloatVtable; d = t; z = 0; }
};

extern "C" {

double f_11c448(double);
double f_11c590(double);
double f_11b514(double);
double f_11bafc(double);
double f_11bce8(double);
double f_11c848(double);
double f_11be14(double);
double f_11cba8(double);
double f_11c018(double);
double f_11d280(double);
double f_11c12c(double);

/* @implements 0x0671b0 us f_0671b0
   WHAT IT DOES: builds a 12-byte integer value object (vtable ASIntegerVtable) holding the result of a virtual call on the object at +228 of the one at +56 (0 when absent) and stores it into the returned reference through SwgHandleInit. */
Ref0 f_0671b0(char *obj) {
    void *p = *(void **)(*(char **)(obj + 56) + 228);
    int v = 0;
    if (p) v = ((int (*)(void *))((void **)*(void **)p)[5])(p);
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)ASIntegerVtable;
    n[2] = v;
    n[1] = 0;
    Ref0 r;
    SwgHandleInit(&r, n);
    return r;
}

/* @implements 0x067230 us f_067230
   WHAT IT DOES: builds a 12-byte integer value object (vtable ASIntegerVtable) holding the result of a virtual call on the object at +228 of the one at +56 (0 when absent) and stores it into the returned reference through SwgHandleInit. */
Ref0 f_067230(char *obj) {
    void *p = *(void **)(*(char **)(obj + 56) + 228);
    int v = 0;
    if (p) v = ((int (*)(void *))((void **)*(void **)p)[7])(p);
    unsigned *n = (unsigned *)SwgObjectNew(12);
    n[0] = (unsigned)ASIntegerVtable;
    n[2] = v;
    n[1] = 0;
    Ref0 r;
    SwgHandleInit(&r, n);
    return r;
}

/* @implements 0x0694bc us f_0694bc
   WHAT IT DOES: builds a 16-byte double value object (vtable ASFloatVtable) from a float field of the object at +56 and stores it into the returned reference through SwgHandleInit. */
Ref0 f_0694bc(char *obj) {
    float f = *(float *)(*(char **)(obj + 56) + 288);
    unsigned *n = (unsigned *)SwgObjectNew(16);
    double d = f;
    n[0] = (unsigned)ASFloatVtable;
    ((double *)n)[1] = d;
    n[1] = 0;
    Ref0 r;
    SwgHandleInit(&r, n);
    return r;
}

/* @implements 0x069738 us f_069738
   WHAT IT DOES: builds a 16-byte double value object (vtable ASFloatVtable) from a float field of the object at +56 and stores it into the returned reference through SwgHandleInit. */
Ref0 f_069738(char *obj) {
    float f = *(float *)(*(char **)(obj + 56) + 292);
    unsigned *n = (unsigned *)SwgObjectNew(16);
    double d = f;
    n[0] = (unsigned)ASFloatVtable;
    ((double *)n)[1] = d;
    n[1] = 0;
    Ref0 r;
    SwgHandleInit(&r, n);
    return r;
}

/* @implements 0x0681cc us f_0681cc
   WHAT IT DOES: calls virtual slot 9 on the object at +44, converts through f_06b624 and f_15f714 (and f_15f6f8 in the second form), then clears the returned reference through SwgHandleInit; returns the result slot. */
void *f_0681cc(void *self, char *obj) {
    void *v = *(void **)(obj + 44);
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    int t = f_06b624(*(void **)(obj + 40), r, *(void **)(obj + 52));
    f_15f714(r, &t);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x06a958 us f_06a958
   WHAT IT DOES: asks a virtual predicate on the object at +52 and returns a reference-counted handle copy of either its first or its second handle (offset 0 or 8), incrementing the refcount. */
H f_06a958(char *obj) {
    char *p = *(char **)(obj + 52);
    void *a = *(void **)p;
    int r = ((int (*)(void *, int))((void **)*(void **)a)[40])(a, *(int *)(p + 8));
    const H &s = r ? *(H *)*(char **)(obj + 52) : *(H *)(*(char **)(obj + 52) + 8);
    return s;
}

/* @implements 0x06a9d4 us f_06a9d4
   WHAT IT DOES: asks a virtual predicate on the object at +52 and returns a reference-counted handle copy of either its first or its second handle (offset 0 or 8), incrementing the refcount. */
H f_06a9d4(char *obj) {
    char *p = *(char **)(obj + 52);
    void *a = *(void **)p;
    int r = ((int (*)(void *, int))((void **)*(void **)a)[39])(a, *(int *)(p + 8));
    const H &s = r ? *(H *)*(char **)(obj + 52) : *(H *)(*(char **)(obj + 52) + 8);
    return s;
}

/* @implements 0x06aba4 us f_06aba4
   WHAT IT DOES: allocates a 16-byte double value object whose value comes from drand48 and stores it into the returned reference, with a delete cleanup if the constructor throws. */
Ref f_06aba4(void) {
    Ref r(new Num);
    return r;
}

/* @draft 0x066f5c us f_066f5c
   WHAT IT DOES: allocates a 44-byte tree node and copy-constructs the 28-byte value (six words plus a refcounted pointer) at node+16 from the source, incrementing the refcount.
   Remaining difference (21/33 words, 128 vs 132 bytes): retail tests node+16 in a register that
   dies at the test (v0) and writes every word off the node pointer (16(t0) .. 40(t0)); ours
   writes through the constructor's this, the register of the tested value (cse's canonical
   register of the node+16 equivalence: 00.rtl this = reg 190 <- 185 <- 188), so the stores are
   4(t0) .. 24(t0) off node+16. Retail's this was not that register; spelling not found. */
N *f_066f5c(int unused, V *src) {
    N *n = (N *)SwgHeapAlloc(44);
    new (&n->v) V(*src);
    return n;
}

/* @implements 0x068148 us f_068148
   WHAT IT DOES: calls virtual slot 9 on the object at +44, converts through f_06b624 and f_15f714 (and f_15f6f8 in the second form), then clears the returned reference through SwgHandleInit; returns the result slot. */
void *f_068148(void *self, char *obj) {
    void *v = *(void **)(obj + 44);
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    int t = f_06b624(*(void **)(obj + 40), r, *(void **)(obj + 52));
    f_15f714(r, &t);
    f_15f6f8(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x06a0c4 us f_06a0c4
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a0c4(char *obj) {
    Ref r(new NumD(f_11c448(vc(obj))));
    return r;
}

/* @implements 0x06a178 us f_06a178
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a178(char *obj) {
    Ref r(new NumD(f_11c590(vc(obj))));
    return r;
}

/* @implements 0x06a22c us f_06a22c
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a22c(char *obj) {
    Ref r(new NumD(f_11b514(vc(obj))));
    return r;
}

/* @implements 0x06a3cc us f_06a3cc
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a3cc(char *obj) {
    Ref r(new NumD(f_11bafc(vc(obj))));
    return r;
}

/* @implements 0x06a480 us f_06a480
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a480(char *obj) {
    Ref r(new NumD(f_11bce8(vc(obj))));
    return r;
}

/* @implements 0x06a59c us f_06a59c
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a59c(char *obj) {
    Ref r(new NumD(f_11c848(vc(obj))));
    return r;
}

/* @implements 0x06a650 us f_06a650
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a650(char *obj) {
    Ref r(new NumD(f_11be14(vc(obj))));
    return r;
}

/* @implements 0x06a704 us f_06a704
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06a704(char *obj) {
    Ref r(new NumD(f_11cba8(vc(obj))));
    return r;
}

/* @implements 0x06ad64 us f_06ad64
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06ad64(char *obj) {
    Ref r(new NumD(f_11c018(vc(obj))));
    return r;
}

/* @implements 0x06ae18 us f_06ae18
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06ae18(char *obj) {
    Ref r(new NumD(f_11d280(vc(obj))));
    return r;
}

/* @implements 0x06af9c us f_06af9c
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref f_06af9c(char *obj) {
    Ref r(new NumD(f_11c12c(vc(obj))));
    return r;
}

/* @implements 0x067d60 us f_067d60
   WHAT IT DOES: calls virtual slot 9 on the object at +44, passes it to f_15e128 and returns the integer in a new 12-byte value object stored in the returned reference. */
Ref f_067d60(char *obj) {
    void *x = vc9(obj);
    Ref r(new NumI(f_15e128(x)));
    return r;
}

/* @implements 0x069248 us f_069248
   WHAT IT DOES: calls virtual slot 9 on the object at +44, passes it to f_15e128 and returns the integer in a new 12-byte value object stored in the returned reference. */
Ref f_069248(char *obj) {
    void *x = vc9(obj);
    Ref r(new NumI(f_15e128(x)));
    return r;
}

/* @implements 0x0676d0 us f_0676d0
   WHAT IT DOES: calls virtual slot 9 on the object at +44, passes it to f_15e0f4, adds 1 and returns the integer in a new 12-byte value object stored in the returned reference. */
Ref f_0676d0(char *obj) {
    void *x = vc9(obj);
    Ref r(new NumI(f_15e0f4(x) + 1));
    return r;
}
/* @implements 0x069d48 us f_069d48
   WHAT IT DOES: builds a 12-byte byte-value object (vtable ASBooleanVtable) from f_15c278 applied to the field at +56 and the byte result of virtual slot 22 of the object at +52. */
Ref f_069d48(char *obj) {
    Ref r(new NumB(f_15c278(*(void **)(obj + 56), (char)((int (*)(void *))((void **)*(void **)**(void ***)(obj + 52))[23])(**(void ***)(obj + 52)))));
    return r;
}

/* @implements 0x068b08 us f_068b08
   WHAT IT DOES: dispatches on a virtual result of the object at +52: calls f_068bc0 when nonzero, otherwise f_068e6c with another virtual result, then clears the returned reference. */
void *f_068b08(void *self, char *obj) {
    void *x = vc9(obj);
    void *a = **(void ***)(obj + 52);
    int r = ((int (*)(void *))((void **)*(void **)a)[9])(a);
    if (r) {
        f_068bc0(*(void **)(obj + 40), x, r);
    } else {
        void *b = **(void ***)(obj + 52);
        f_068e6c(*(void **)(obj + 40), x, ((int (*)(void *))((void **)*(void **)b)[23])(b));
    }
    SwgHandleInit(self, 0);
    return self;
}
/* @implements 0x06a2e0 us f_06a2e0
   WHAT IT DOES: binary Math function wrapper (atan2 or pow): applies it to the doubles from virtual slot 24 of the two objects at +52 and returns a new double value object in the returned reference. */
Ref f_06a2e0(char *obj) {
    Ref r(new NumD(f_11c6d8(vc(obj), vc2(obj))));
    return r;
}

/* @implements 0x06aab8 us f_06aab8
   WHAT IT DOES: binary Math function wrapper (atan2 or pow): applies it to the doubles from virtual slot 24 of the two objects at +52 and returns a new double value object in the returned reference. */
Ref f_06aab8(char *obj) {
    Ref r(new NumD(f_11cd44(vc(obj), vc2(obj))));
    return r;
}

/* @draft 0x0692fc us f_0692fc
   WHAT IT DOES: byte property accessor: when the flag is clear returns the byte at +171 of the object at +44 wrapped in a new value object, otherwise sets that byte from a virtual call and clears the reference.
   The byte is unsigned char (retail lbu) and NumB takes unsigned char: with a char parameter
   the promoted argument is sign-extended and combine makes the load lb (f_069d48 is EXACT with
   either).
   Remaining difference (32/49 words, 192 vs 196 bytes): the hidden return pointer is s3 and the
   object s2 (retail s2 and s3), and retail fills the first SwgHandleInit call's delay slot with
   the constructor's `sw zero,4(v0)` where ours leaves a nop; the same unfilled-slot case as
   f_0693c0 (two calls with different EH regions). */
Ref0 f_0692fc(char *obj, int a2) {
    unsigned char *x = (unsigned char *)vc9(obj);
    Ref0 r;
    if (!a2) {
        NumB *n = new NumB(x[171]);
        SwgHandleInit(&r, n);
        return r;
    }
    void *a = **(void ***)(obj + 52);
    x[171] = ((int (*)(void *))((void **)*(void **)a)[22])(a);
    SwgHandleInit(&r, 0);
    return r;
}
/* @draft 0x0693c0 us f_0693c0
   Remaining difference (31 of 63 words, size 248 vs 252): ours cross-jumps the two arms' `jal SwgHandleInit; move v0,s3` into one call; retail keeps two calls (the first with `sw zero,4(s0)` in its delay slot), so the two calls carry different EH regions or different preceding insns in retail. Separate returns of per-arm Ref0 objects (copies) and `return Ref(n)` / `Ref(0)` constructions were tried against the dump and do not give it (268 and 244 bytes).
   WHAT IT DOES: float property accessor: fetches two floats via f_15f190 and returns one as a double value object when the flag is clear, otherwise sets it from a virtual double result via f_15f1bc. */
Ref0 f_0693c0(char *obj, int a2) {
    float a, b, c;
    void *x = vc9(obj);
    f_15f190(x, &a, &b);
    Ref0 r;
    if (!a2) {
        unsigned *n = (unsigned *)SwgObjectNew(16);
        double d = a;
        n[0] = (unsigned)ASFloatVtable;
        ((double *)n)[1] = d;
        n[1] = 0;
        SwgHandleInit(&r, n);
    } else {
    c = (float)vc(obj);
    f_15f1bc(x, &c, &b);
    SwgHandleInit(&r, 0);
    }
    return r;
}
/* @draft 0x06963c us f_06963c
   Remaining difference (31 of 63 words, size 248 vs 252): ours cross-jumps the two arms' `jal SwgHandleInit; move v0,s3` into one call; retail keeps two calls (the first with `sw zero,4(s0)` in its delay slot), so the two calls carry different EH regions or different preceding insns in retail. Separate returns of per-arm Ref0 objects (copies) and `return Ref(n)` / `Ref(0)` constructions were tried against the dump and do not give it (268 and 244 bytes).
   WHAT IT DOES: float property accessor: fetches two floats via f_15f190 and returns one as a double value object when the flag is clear, otherwise sets it from a virtual double result via f_15f1bc. */
Ref0 f_06963c(char *obj, int a2) {
    float a, b, c;
    void *x = vc9(obj);
    f_15f190(x, &a, &b);
    Ref0 r;
    if (!a2) {
        unsigned *n = (unsigned *)SwgObjectNew(16);
        double d = b;
        n[0] = (unsigned)ASFloatVtable;
        ((double *)n)[1] = d;
        n[1] = 0;
        SwgHandleInit(&r, n);
    } else {
    c = (float)vc(obj);
    f_15f1bc(x, &a, &c);
    SwgHandleInit(&r, 0);
    }
    return r;
}
} }

/* ---- swg3c ---- */
/* TU 117 wave 3, worker swg3c */
namespace swg3c {
extern "C" {

struct Str;
int TaggedIteratorLess(char *, void *);
void SwgHeapFreeNoThrow(void *s, void *tag);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
void f_05e4a8(Str *, Str *) throw();
void f_05c8d0(Str *, Str *);
struct G2 { int w[4]; ~G2() {} };
/* COW string handle: the data pointer; the inline destructor drops the rep's reference. */
struct Str {
    char *p;
    Str() {}
    Str(Str &a) { f_05e4a8(this, &a); }
    Str(const Str &a) { f_05e4a8(this, (Str *)&a); }
    ~Str() {
        G2 g;
        char *s0 = p;
        char *s2 = s0 - 12;
        int intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    }
};

/* @implements 0x05e7bc us f_05e7bc
   WHAT IT DOES: descends the tree from the root comparing keys with TaggedIteratorLess, going left when the node is not less than the key, and stores the lowest node not less than the key in *out (lower bound). */
char *f_05e7bc(char **out, char *tree, void *key) {
    char *r = *(char **)(tree + 4);
    char *n = *(char **)(r + 4);
    while (n) {
        if (!(TaggedIteratorLess(n + 16, key) & 0xff)) { r = n; n = *(char **)(n + 8); }
        else n = *(char **)(n + 12);
    }
    *out = r;
    return (char *)out;
}

void *SwgObjectNew(int);
void SwgHandleInit(void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleReset(void *);
extern char ASNullVtable[];
struct Holder { int a, b; ~Holder() { SwgHandleReset(this); } };

/* @implements 0x05fbdc us f_05fbdc
   WHAT IT DOES: allocates an 8-byte object via SwgObjectNew holding the ASNullVtable vtable and a zero, wraps it in a Holder via SwgHandleInit, and inserts the keyed entry into the tree with HandleListInsert.
   HOW: a constructor of a class with an empty-destructor member (its cleanup region is the second, empty landing pad); the allocation is made by the caller, before the region, so the first call stays in the prologue's block; the Holder local gives the destructor pad.
   WAITS: no
   entry: a0 = this (unused), a1 = the tree owner; exit: none */
struct Guard05fbdc { ~Guard05fbdc() {} };
struct Ctor05fbdc {
    Guard05fbdc g;
    Ctor05fbdc(char *s, int *p) {
        p[0] = (int)ASNullVtable;
        p[1] = 0;
        Holder h;
        SwgHandleInit(&h, p);
        int out[4];
        int v = *(int *)(s + 4);
        HandleListInsert(out, s, &v, &h);
    }
};
inline void *operator new(unsigned, void *p) { return p; }
void f_05fbdc(void *self, char *s) {
    int *p = (int *)SwgObjectNew(8);
    new (self) Ctor05fbdc(s, p);
}

/* @implements 0x05fc60 us f_05fc60
   WHAT IT DOES: allocates an 8-byte object via SwgObjectNew holding the ASNullVtable vtable and a zero, wraps it in a Holder via SwgHandleInit, and inserts the keyed entry into the tree with HandleListInsert.
   HOW: a constructor of a class with an empty-destructor member (its cleanup region is the second, empty landing pad); the allocation is made by the caller, before the region, so the first call stays in the prologue's block; the Holder local gives the destructor pad.
   WAITS: no
   entry: a0 = this (unused), a1 = the tree owner; exit: none */
struct Guard05fc60 { ~Guard05fc60() {} };
struct Ctor05fc60 {
    Guard05fc60 g;
    Ctor05fc60(char *s, int *p) {
        p[0] = (int)ASNullVtable;
        p[1] = 0;
        Holder h;
        SwgHandleInit(&h, p);
        int out[4];
        int v = *(int *)(s + 4);
        HandleListInsert(out, s, &v, &h);
    }
};
void f_05fc60(void *self, char *s) {
    int *p = (int *)SwgObjectNew(8);
    new (self) Ctor05fc60(s, p);
}

void *memcpy(void *, const void *, unsigned);
char *f_065060(unsigned);
char *f_05e404(unsigned *, void *, unsigned);


/* @draft 0x05e404 us f_05e404
   WHAT IT DOES: creates a string rep with room for the current length plus extra (doubling capacity for large reps), copies the old characters and length in and terminates it, returning the data pointer.
   Remaining difference: string rep create/grow; register allocation and the capacity branch layout differ */
char *f_05e404(unsigned *s, void *unused, unsigned extra) {
    extra += s[0];
    unsigned n = extra;
    unsigned c = s[1];
    int big = (n < 4068) ^ 1;
    if (big & (c < n)) {
        c <<= 1;
        if (c < n) c = n;
    } else c = n;
    char *r = f_065060(c);
    char *d = r + 12;
    if (s[0]) memcpy(d, (char *)s + 12, s[0]);
    *(unsigned *)r = s[0];
    d[s[0]] = 0;
    return d;
}

/* @implements 0x05a578 us f_05a578
   WHAT IT DOES: copies the first string into the result and appends the second with f_05c8d0, returning the result (string concatenation). */
Str f_05a578(Str &a, Str &b) {
    Str r(a);
    f_05c8d0(&r, &b);
    return r;
}

/* @draft 0x05e4a8 us f_05e4a8
   WHAT IT DOES: copies a string handle: when the rep is marked unshareable it clones via f_05e404, otherwise it bumps the rep reference count under interrupt suspend and shares it.
   Remaining difference: string copy: share the rep or clone it via f_05e404; landing-pad order differs, 7/38 words */
void f_05e4a8(Str *out, Str *a) throw() {
    char *s0 = a->p;
    char *rep = s0 - 12;
    char *r;
    if (*(int *)(rep + 8) < 0) {
        G2 g; G2 g0; G2 g1;
        r = f_05e404((unsigned *)rep, &g, 0);
    } else {
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        r = s0;
    }
    out->p = r;
}

extern char D_1a3084[];
void f_131378(const char *);
char *f_061cc8(char *, char *, void *, int);

/* @draft 0x05bf40 us f_05bf40
   WHAT IT DOES: constructs a substring from pos and count, calling the out_of_range throw helper when pos exceeds the length, clamping the count to the remainder and building the new rep via f_061cc8.
   Remaining difference: string substr constructor with the out_of_range check; min select and frame differ */
void f_05bf40(char **out, char **src, unsigned pos, unsigned n) {
    G2 g; G2 g0;
    if (pos > *(unsigned *)(*src - 12)) f_131378(D_1a3084);
    char *d = *src;
    unsigned c = n;
    unsigned rest = *(unsigned *)(d - 12) - pos;
    if (!(n < rest)) c = rest;
    char *b = d + pos;
    *out = f_061cc8(b, b + c, &g, 0);
}


typedef Holder (*VF1e1b4)(char *self, char *obj, int a2, int cnt, int beg);
/* @implements 0x05e1b4 us f_05e1b4
   WHAT IT DOES: asks the object's owner (virtual call at +184) to look up a reference-counted pair for the given range; if found, stores it in the output with its count incremented, otherwise initialises the output as empty with SwgHandleInit. */
int *f_05e1b4(int *out, char *obj, int k, char *r) {
    char *t = *(char **)(obj + 4);
    if (t) {
        Holder h = (*(VF1e1b4 *)(*(char **)t + 184))(t, obj, k, (*(int *)(r + 8) - *(int *)(r + 4)) >> 3, *(int *)(r + 4));
        if (h.a) {
            out[0] = h.a;
            out[1] = h.b;
            if (h.b) ++*(int *)h.b;
            return out;
        }
    }
    SwgHandleInit(out, 0);
    return out;
}

void *memcpy(void *, const void *, unsigned);
extern char D_1a30b4[];
void f_1312d4(const char *);
void f_060920(char **, int, int, unsigned);
/* @implements 0x05c950 us f_05c950
   WHAT IT DOES: replaces the character range [b,e) of a string with the source range [sb,se): throws via f_1312d4 when the new length is too large, resizes the gap with f_060920 and copies the source in with memcpy.
   The limit is a local (libstdc++'s `__dmax = max_size(); if (__dmax <= __dnew)`): fold cannot
   canonicalise it to `0x3ffffffb < n`, and cse's constant gives sltu with 0x3ffffffc + beqz. */
char **f_05c950(char **s, char *b, char *e, char *sb, char *se) {
    unsigned n = se - sb;
    unsigned olen = e - b;
    unsigned dmax = 0x3ffffffc;
    if (dmax <= n) f_1312d4(D_1a30b4);
    int off = b - *s;
    f_060920(s, off, olen, n);
    if (n) memcpy(*s + off, sb, n);
    return s;
}

struct FindNode { int color; FindNode *parent; FindNode *left; FindNode *right; unsigned key; };
struct FindMap { int pad; FindNode *header; };
struct FindIter {
    FindNode *p;
    FindIter(FindNode *n) : p(n) {}
    FindIter(const FindIter &o) : p(o.p) {}
    bool operator==(const FindIter &o) const { return p == o.p; }
};
/* @implements 0x05dd24 us f_05dd24
   WHAT IT DOES: tree find: takes the lower bound of the key with TaggedIteratorLess, and returns the header (end) if no node matches or the key is less than the found node, else the found node.
   HOW: the library loop of f_05f56c with the out-of-line key compare (byte result), then iterator temporaries j and end in the frame; the end iterator of the result is built again from the re-read header (a fresh FindIter), not copied from the temporary.
   WAITS: no
   entry: a0 = result iterator, a1 = tree owner, a2 = key; exit: v0 = a0 */
int f_05dcb8c(void *, void *) __asm__("TaggedIteratorLess");
FindIter f_05dd24(FindMap *tree, void *key) {
    FindNode *y = tree->header;
    FindNode *x = y->parent;
    while (x != 0) {
        unsigned char lt = f_05dcb8c(&x->key, key);
        if (!lt) {
            y = x;
            x = x->left;
        } else {
            x = x->right;
        }
    }
    FindIter j(y);
    FindIter e(tree->header);
    if (j == e || (unsigned char)f_05dcb8c(key, &j.p->key)) return FindIter(tree->header);
    return j;
}

/* @implements 0x05dddc us f_05dddc
   WHAT IT DOES: tree find: takes the lower bound of the key with TaggedIteratorLess, and returns the header (end) if no node matches or the key is less than the found node, else the found node.
   HOW: the library loop of f_05f56c with the out-of-line key compare (byte result), then iterator temporaries j and end in the frame; the end iterator of the result is built again from the re-read header (a fresh FindIter), not copied from the temporary.
   WAITS: no
   entry: a0 = result iterator, a1 = tree owner, a2 = key; exit: v0 = a0 */
FindIter f_05dddc(FindMap *tree, void *key) {
    FindNode *y = tree->header;
    FindNode *x = y->parent;
    while (x != 0) {
        unsigned char lt = f_05dcb8c(&x->key, key);
        if (!lt) {
            y = x;
            x = x->left;
        } else {
            x = x->right;
        }
    }
    FindIter j(y);
    FindIter e(tree->header);
    if (j == e || (unsigned char)f_05dcb8c(key, &j.p->key)) return FindIter(tree->header);
    return j;
}

extern char D_1a2e9c[];
extern char D_1a4d14[];
typedef Str (*VFs)(char *);
/* @draft 0x05977c us f_05977c
   WHAT IT DOES: returns D_1a2e9c when the list at +332 is empty; otherwise asks the last element for its name string (virtual call at +84), writes the D_1a4d14 terminator byte after its length and returns the data pointer, releasing the temporary string.
   Remaining difference: last element's name string via vtable +84, terminator written; the retail frame also keeps the list iterator in memory at sp+16, not reproduced */
char *f_05977c(char *obj) {
    char *head = *(char **)(obj + 332);
    if (*(char **)head == head) return D_1a2e9c;
    char *it = *(char **)(head + 4);
    char *v = *(char **)(it + 8);
    Str s = (*(VFs *)(*(char **)v + 84))(v);
    s.p[*(int *)(s.p - 12)] = D_1a4d14[0];
    return s.p;
}
}
}

/* ---- swg3b ---- */
/* TU 117 fragment by worker swg3b (list_01). */
namespace swg3b {

extern "C" {

int strcmp(const char*, const char*);
#define W(o, off) (*(int *)((char *)(o) + (off)))
static inline void dflt(char *s, int i) {
    void *o = (void *)W(s, 16);
    if (o) {
        void **vt = *(void ***)o;
        ((void (*)(void *, char *))vt[10])(o, ((char **)W(s, 12))[i]);
    }
}
/* The command names live in the object file's string pool between literals of functions not
   yet written; named by their retail addresses so this file's own pool keeps retail's order. */
extern char D_1a2d04[]; /* "_SWGKEYREPEATON" */
extern char D_1a2d14[]; /* "_SWGKEYREPEATOFF" */
extern char D_1a2d28[]; /* "_SWGEND" */

/* @implements 0x04dd14 us f_04dd14
   WHAT IT DOES: handles the _SWGKEYREPEATON/_SWGKEYREPEATOFF/_SWGEND command names by setting the matching flag, else forwards the name to the default handler through the vtable. */
void f_04dd14(char *s, int i) {
    char **names = (char **)W(s, 12);
    if (strcmp(names[i], D_1a2d04) == 0) {
        int p = W(s, 24);
        if (p) *(char*)p = 1; else dflt(s, i);
    } else if (strcmp(((char **)W(s, 12))[i], D_1a2d14) == 0) {
        int p = W(s, 24);
        if (p) *(char*)p = 0; else dflt(s, i);
    } else if (strcmp(((char **)W(s, 12))[i], D_1a2d28) == 0) {
        int p = W(s, 20);
        if (p) *(int*)p = 1; else dflt(s, i);
    } else dflt(s, i);
}



int iprintf(const char *, ...);
extern unsigned D_291680, D_291420, D_291410, D_291424, D_291744, D_291748, D_29166c, D_29174c;
extern unsigned *D_291690;
extern char D_1a2db0[], D_1a2e14[], D_1a2ddc[];
extern unsigned D_291668;
extern char D_1a2d30[], D_1a2d60[], D_1a2d94[];
int puts(const char *);
int SwgHeapSizeClass(unsigned);
/* @draft 0x04dfa0 us SwgHeapAlloc
   WHAT IT DOES: the movie player's pool allocator: takes a block of n bytes from the size class's free list, else from the heap top, else by splitting (or taking whole) a block of the large free list at D_29174c, links it into the used list at D_291410 and returns the address after its 16-byte header (word 2 holds the class index, or the byte count for a large block). Prints a diagnostic and returns 0 for n == 0, a list head outside the heap, or no large block that fits.
   HOW: the lightweight allocator of its free twin SwgHeapFree (0x04e4b4).
   WAITS: no
   entry: a0 = byte count; exit: v0 = block address or 0
   Remaining differences (retail 512 bytes, ours 488): (1) after the shared iprintf call retail keeps `nop; move v0,zero`, ours moves the zero into the call's delay slot; the cause (why reorg can fill the call from its fall-through here and not in retail) is not named; (2) at the join before the size computation retail issues `li v0,-16` before `addiu v1,s0,15` (and `and` before `li -1`), ours the reverse: sched1 ties on priority 2 and takes the lower luid, so retail's chain order had the constant first; the cause of that chain order is not named. */
void *SwgHeapAlloc(unsigned n) {
    if (n == 0) {
        puts(D_1a2d94);
        return 0;
    }
    int cls = SwgHeapSizeClass((n - 1) >> D_291744);
    unsigned *b;
    if (cls != -1) {
        unsigned *slot = D_291690 + cls;
        b = (unsigned *)*slot;
        if (b) {
            unsigned lo = D_291680;
            if ((unsigned)b < lo || !((unsigned)b < lo + D_291420)) {
                iprintf(D_1a2d30, b);
                return 0;
            }
            *slot = b[0];
            goto have;
        }
    }
    {
        unsigned size = (n + 15) & ~15u;
        b = (unsigned *)D_291748;
        if (cls != -1) size = 1u << (D_291744 + cls + 1);
        unsigned total = size + 16;
        if (D_29166c >= total) {
            unsigned left = D_29166c - total;
            D_291748 += total;
            D_29166c = left;
            if (left < D_291668) D_291668 = left;
        } else {
            unsigned *f = (unsigned *)D_29174c;
            for (;;) {
                if (!f) {
                    iprintf(D_1a2d60, n);
                    return 0;
                }
                unsigned d = ((f[2] + 15) & ~15u) + 16 - total;
                if (d == 0) {
                    unsigned *pv = (unsigned *)f[1];
                    if (pv) pv[0] = f[0];
                    unsigned *nx = (unsigned *)f[0];
                    if (nx) nx[1] = (unsigned)pv;
                    if (D_29174c == (unsigned)f) D_29174c = (unsigned)nx;
                    b = f;
                    break;
                }
                if (d >= 17) {
                    f[2] = f[2] - total;
                    b = (unsigned *)((unsigned)f + d);
                    break;
                }
                f = (unsigned *)f[0];
            }
        }
    }
have:
    if (cls == -1) b[2] = n;
    else b[2] = cls;
    unsigned *h = (unsigned *)D_291410;
    b[1] = 0;
    if (h) h[1] = (unsigned)b;
    b[0] = (unsigned)h;
    D_291410 = (unsigned)b;
    b[3] = 0;
    return b + 4;
}

/* @draft 0x04e4b4 us SwgHeapFree
   WHAT IT DOES: frees a block in the lightweight allocator, validating alignment and range, unlinking it and returning it to a free list or the heap top.
   lwalloc free. Both size tests are written `sz >= D_291424` with the large case first (retail leaves the small-size arms out of line behind `bnez`; 50 -> 17 words).
   Remaining difference (17 words): the block size is held in a0 where retail uses a1 and the total in a1 where retail has a0 (global-alloc priority order of those two pseudos), and the table index is formed in place (`sll a0,a0,2`) where retail shifts into a fresh register after loading the table base. */
void SwgHeapFree(void *pp) {
    unsigned p = (unsigned)pp;
    if (p == 0) return;
    unsigned *b = (unsigned *)(p - 16);
    if ((unsigned)b & 15) { iprintf(D_1a2db0, p); return; }
    if (b[3]) { iprintf(D_1a2e14, b[3], 0); return; }
    unsigned lo = D_291680;
    unsigned hi = lo + D_291420;
    if (p < lo || !(p < hi)) { iprintf(D_1a2ddc, lo, p, hi); return; }
    unsigned *pv = (unsigned *)b[1];
    if (pv) pv[0] = b[0];
    unsigned *nx = (unsigned *)b[0];
    if (nx) nx[1] = (unsigned)pv;
    if (D_291410 == (unsigned)b) D_291410 = (unsigned)nx;
    unsigned sz = b[2];
    unsigned tot = (sz >= D_291424 ? (sz + 15) & ~15u : 1u << (sz + D_291744 + 1)) + 16;
    if (D_291748 == (unsigned)b + tot) { D_291748 = (unsigned)b; D_29166c += tot; return; }
    if (sz >= D_291424) {
        unsigned *h = (unsigned *)D_29174c;
        if (h) h[1] = (unsigned)b;
        b[1] = 0;
        b[0] = D_29174c;
        D_29174c = (unsigned)b;
        return;
    }
    unsigned *t = &D_291690[sz]; b[0] = *t; *t = (unsigned)b;
}

/* @implements 0x04eaa0 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE15PropertyHandlerD1Ev
   WHAT IT DOES: destructor of a container object: stores its vtable, clears the list member, frees it and runs the base destructor. */

extern char ASPropertyHandlerVtable[];
void f_04ee68(void*,void*);
void ASSObject_base_dtor(void*) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void SwgHeapFree(void *);
struct Base { int a; ~Base() { ASSObject_base_dtor(this);} };
struct Node { Node*l; Node*p; Node*r; Node*q; };
struct Lst { int pad; Node *head; int size;
 void clear(){
  if (size) {
    f_04ee68(this, head->p);
    size=0;
    head->r = head;
    head->p = 0;
    head->q = head;
  } }
 ~Lst(){ Node *h = head; SwgHeapFree(h);} };
struct Outer : Base { int b[5]; Lst m; ~Outer() { m.clear(); } };
struct G4eaa0 { ~G4eaa0() {} };
void ASPropertyHandler_dtor(Outer *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE15PropertyHandlerD1Ev");
void ASPropertyHandler_dtor(Outer *o){
  {
    G4eaa0 g;
    *(void**)o = ASPropertyHandlerVtable;
  }
  o->~Outer();
}

/* @implements 0x04eb44 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE15PropertyHandlerD0Ev
   WHAT IT DOES: deleting twin of the container destructor, also freeing the block header at -4.
   Deleting twin of ASPropertyHandler_dtor (frees the block header at -4 afterwards). The free may throw with
   only an empty-dtor local live: its landing pad is the _Unwind_Resume call (nop in its slot). */
extern "C" void f_04e4b4_nt3b(void *) throw() __asm__("SwgHeapFree");
void ASPropertyHandler_deleting_dtor(Outer *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE15PropertyHandlerD0Ev");
void ASPropertyHandler_deleting_dtor(Outer *o){
  {
    G4eaa0 g;
    *(void**)o = ASPropertyHandlerVtable;
  }
  o->~Outer();
  { G4eaa0 g; SwgHeapFree((char*)o - 4); }
}



extern char ASNullVtable[];
void *SwgHeapAlloc(unsigned); void SwgHandleReset(void*); void HandleListInsert(void*,void*,void*,void*);
struct Em { ~Em(){} };
struct Ob {
  void *vt; int x;
  static void *operator new(unsigned n){ unsigned *p=(unsigned*)SwgHeapAlloc(n+4); *p=n+4; return p+1; }
  static void operator delete(void*) {}
  Ob(){ Em e; vt = ASNullVtable; x = 0; }
};
struct Pair { Ob *p; int *cnt; Pair(Ob *o){ p=o; cnt=0; if(o){ Em e; cnt=(int*)SwgHeapAlloc(4); *cnt=1; } } ~Pair(){ SwgHandleReset(this);} };

/* @draft 0x04ec74 us f_04ec74
   WHAT IT DOES: releases a tree of nodes: recurses on the child, decrements the refcount of each node's payload under interrupt suspend, and frees the node.
   Tree release. Remaining difference: blezl -> blez fixed by calling SwgHeapFree through its throw() alias (dbr liveness, handbook row 59); left: register assignment (retail a in s4, c in s2, blk in s3) and the two -4(s0) loads in the other order (retail loads c first). */
unsigned sceKernelCpuSuspendIntr(void); void sceKernelCpuResumeIntr(unsigned);
void SwgHeapFreeNoThrow(void*, void*);
void f_04ec74(void *a, int *n) {
  Em e;
  while (n) {
    f_04ec74(a, (int*)n[3]);
    int *k = (int*)n[4];
    int nx = n[2];
    void *blk = k-3;
    unsigned i = sceKernelCpuSuspendIntr();
    int c = ((volatile int*)k)[-1];
    k[-1] = k[-1] - 1;
    sceKernelCpuResumeIntr(i);
    if (c <= 0) { SwgHeapFreeNoThrow(blk, &e); }
    f_04e4b4_nt3b(n);
    n = (int*)nx;
  }
}

extern char ASUndefinedVtable[];
struct Ob2 {
  void *vt; int x;
  static void *operator new(unsigned n){ unsigned *p=(unsigned*)SwgHeapAlloc(n+4); *p=n+4; return p+1; }
  static void operator delete(void*) {}
  Ob2(){ Em e; vt = ASUndefinedVtable; x = 0; }
};
struct Pair2 { Ob2 *p; int *cnt; Pair2(Ob2 *o){ p=o; cnt=0; if(o){ Em e; cnt=(int*)SwgHeapAlloc(4); *cnt=1; } } ~Pair2(){ SwgHandleReset(this);} };

void f_05dd24(void*, void*, int); void f_05e264(void*, int);
struct R5 { int a, b, c, d; };
struct It5 { int n, p[3]; };
/* @draft 0x050650 us f_050650
   WHAT IT DOES: looks up an entry in the map at +24; if its payload state is 1, stores the three arguments into the player, notifies the payload, makes a virtual call and returns 1, else returns 0.
   Remaining difference: register allocation and scheduling (31 of 50 words). */
int f_050650(char *s, int x, int y, int z) {
  It5 it; char *m = s + 24;
  f_05dd24(&it, m, y);
  int r = 0;
  It5 end; end.n = W(m, 4);
  if (it.n != end.n) {
    char *nd = (char *)W(it.n, 32);
    if (W(nd, 4) == 1) {
      W(s, 48) = 1; W(s, 44) = x; W(s, 52) = z;
      f_05e264(nd, 1);
      void **vt = *(void ***)W(s, 0);
      R5 t = ((R5 (*)(void *, int, int))vt[43])(s, 1, W(it.n, 32));
      SwgHandleReset(&t);
      return 1;
    }
  }
  return r;
}

}
}

/* ---- swg3a ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment by worker swg3a. */
namespace swg3a {

struct Rec16 { int a, b, c, d; };
inline void *operator new(unsigned, void *p) { return p; }

extern "C" {
void f_04a5d8(void *);
void f_04a610(void *);
void MovieInit(void *);
int f_15c07c(void *, int, int);
void f_15d2e4(void *, int, int, int);
void f_15cef8(void *, int, int);
void f_15ced4(void *, int, int);
void f_07d880a(void *) asm("f_07d880");
void f_15c870d(void *, int, int, float, float) asm("f_15c870");
void f_15ca34f(void *, int, float, int) asm("f_15ca34");
void f_15d0ac(void *, int, int, int);
void f_15d124(void *, int, int, int);
void GuBlendFunc(int, int, int, int, int);
void GuEnable(int);
void MovieFreeBlock(void *);
void f_04b290(void *);
void f_04b2b4(void *);
void *SwgHeapAlloc(int);
void *f_15bfe4(void *, int);
void f_15f190(void *, float *, float *);
void f_07d764(void *);
void _ZdlPv(void *);
void BeginCallList(void);
void EndCallList(void);
void f_045400a(void *) asm("f_045400");
void f_04559ca(void *) asm("f_04559c");
void f_045e58(void *, void *);
int f_07dacc(void *, int, int, int);
void GuDisable(int);
void f_118738(int, int);
void f_1187d8(int, int);
void f_1187fc(int, float);
extern void *D_241000;
extern void *D_241004;
void _ZdaPv(void *);
void f_07d754(void *);
void DrawColorStrip(void *, void *, void *, void *, void *, void *, void *, void *, int);
void *memset(void *, int, unsigned);
extern int D_291424, D_291680, D_291690, D_291420, D_291668, D_29166c, D_291748, D_29174c, D_291410;
void DrawColorLines(void *, void *, void *, void *, void *, void *, void *, void *, int);
}
void operator delete[](void *) throw();
extern "C" {
}

struct B { B() { f_04a5d8(this); } ~B() { f_04a610(this); } };
struct D : B { D() { MovieInit(this); } };

extern "C" {

/* @implements 0x04b8cc us f_04b8cc
   WHAT IT DOES: placement-constructs a derived player object in the storage passed in (base ctor helper f_04a5d8, then MovieInit). */
void f_04b8cc(void *s) {
    new (s) D;
}

/* @implements 0x04b914 us MovieConstruct
   WHAT IT DOES: twin of f_04b8cc: placement-constructs the derived object in the passed storage. */
void MovieConstruct(void *s) {
    new (s) D;
}

/* @implements 0x04b4d8 us SwgMovieSetVisible
   WHAT IT DOES: resolves the movie-clip id for a1 via f_15c07c and passes it with the byte a2 to f_15d2e4 on the player's object. */
void SwgMovieSetVisible(char *s, int a1, unsigned char a2) {
    void *o = *(void **)s;
    f_15d2e4(o, f_15c07c(o, 3, a1), a2, 0);
}

/* @implements 0x04b664 us SwgMoviePlay
   WHAT IT DOES: resolves the clip id for a1 and calls f_15cef8 with the boolean a2 != 0. */
void SwgMoviePlay(char *s, int a1, int a2) {
    void *o = *(void **)s;
    f_15cef8(o, f_15c07c(o, 3, a1), a2 != 0);
}

/* @implements 0x04b6d4 us f_04b6d4
   WHAT IT DOES: resolves the clip id for a1 and calls f_15ced4 with the boolean a2 != 0. */
void f_04b6d4(char *s, int a1, int a2) {
    void *o = *(void **)s;
    f_15ced4(o, f_15c07c(o, 3, a1), a2 != 0);
}


/* @draft 0x046894 us SwgSetTextRef
   WHAT IT DOES: stores a2 into the 20-int-wide table at s+108 indexed by a1 and the row at s+20, sets the dirty byte at s+908 if it changed, then calls f_07d880 on the player's object. */
void SwgSetTextRef(char *s, int a1, int a2) {
    int *p = (int *)(s + 108) + (a1 * 20 + *(int *)(s + 20));
    if (*p != a2) {
        *p = a2;
        *(char *)(s + 908) = 1;
    }
    f_07d880a(*(void **)s);
}

/* @implements 0x045378 us f_045378
   WHAT IT DOES: if the global D_241000 is set, frees the array D_241004 (if any) and clears both globals. */
void f_045378(void) {
    if (D_241000) {
        if (D_241004) _ZdaPv(D_241004);
        D_241004 = 0;
        D_241000 = 0;
    }
}

/* @implements 0x04b464 us f_04b464
   WHAT IT DOES: resolves the clip id for a1 and calls f_15ca34 with the float x and a zero flag.
   HOW: the player's movie object is read once into a saved register; x stays in a saved float register across the id lookup.
   WAITS: no
   entry: a0 = player, a1 = clip name, f12 = x; exit: none */
void f_04b464(char *s, int a1, float x) {
    void *o = *(void **)s;
    f_15ca34f(o, f_15c07c(o, 3, a1), x, 0);
}

/* @implements 0x04b368 us f_04b368
   WHAT IT DOES: resolves the clip id for a1 and calls f_15c870 with 0 and the floats x, y. */
void f_04b368(char *s, int a1, float x, float y) {
    void *o = *(void **)s;
    f_15c870d(o, f_15c07c(o, 3, a1), 0, x, y);
}

/* @implements 0x04b548 us f_04b548
   WHAT IT DOES: resolves the clip id for a1 and calls f_15d0ac with a2 and the boolean a3 != 0. */
void f_04b548(char *s, int a1, int a2, int a3) {
    void *o = *(void **)s;
    f_15d0ac(o, f_15c07c(o, 3, a1), a2, a3 != 0);
}

/* @implements 0x04b5c8 us SwgMovieGotoLabel
   WHAT IT DOES: resolves clip ids for a1 and a2 and calls f_15d124 with both and the boolean a3 != 0. */
void SwgMovieGotoLabel(char *s, int a1, int a2, int a3) {
    void *o = *(void **)s;
    int x = f_15c07c(o, 3, a1);
    int y = f_15c07c(o, 0, a2);
    f_15d124(o, x, y, a3 != 0);
}

/* @implements 0x04b3c8 us f_04b3c8
   WHAT IT DOES: looks up the object for clip a1; if found, fetches its two floats with f_15f190 and stores them through a2 and a3. */
void f_04b3c8(char *s, int a1, float *a2, float *a3) {
    void *o = *(void **)s;
    void *r = f_15bfe4(o, f_15c07c(o, 3, a1));
    float x, y;
    if (r) {
        f_15f190(r, &x, &y);
        *a2 = x;
        *a3 = y;
    }
}

/* @implements 0x046620 us f_046620
   WHAT IT DOES: selects a blend mode by m (1, 2 or default), sets it with GuBlendFunc, then calls GuEnable(4). */
void f_046620(void *s, int m) {
    switch (m) {
    case 1: GuBlendFunc(0, 2, 10, 0, 255); break;
    case 2: GuBlendFunc(2, 2, 10, 0, 255); break;
    default: GuBlendFunc(0, 2, 3, 0, 0); break;
    }
    GuEnable(4);
}

/* @implements 0x04c160 us f_04c160
   WHAT IT DOES: if index a1 is within the entry count at s+32, copies a 16-byte record (selected by a2) into the entry's halfword fields at four positions. */
void f_04c160(char *s, int a1, int a2) {
    if (*(int *)(s + 32) >= a1) {
        Rec16 *r = (Rec16 *)(*(char **)(s + 40) + a2 * 16);
        unsigned short *e = (unsigned short *)(*(char **)(s + 36) + a1 * 172);
        e[0] = r->a; e[10] = r->c; e[1] = r->b; e[20] = r->a; e[30] = r->c; e[11] = r->b; e[21] = r->d;
        e[31] = r->d;
    }
}

/* @implements 0x04bef8 us f_04bef8
   WHAT IT DOES: initialises the player's entry table: runs setup helpers, counts entries, allocates count*172 bytes, stores the block in the player and its owner, and recounts. */
void f_04bef8(char *s) {
    MovieFreeBlock(s);
    char *q = *(char **)(*(char **)s + 224);
    f_04b290(s);
    *(int *)(q + 32) = 0;
    f_04b2b4(s);
    int n = *(int *)(q + 32);
    *(int *)(s + 32) = n;
    void *p = SwgHeapAlloc(n * 172);
    *(void **)(s + 36) = p;
    *(void **)(q + 28) = p;
    *(int *)(q + 32) = 0;
    f_04b2b4(s);
}

/* @implements 0x04c0a8 us f_04c0a8
   WHAT IT DOES: if index a1 is valid, either clears the entry's flag byte (a4 or a5 not positive) or stores a2..a5 into the entry and sets the flag byte.
   HOW: the entry pointer is read from the array at +36 and then advanced by a1 * 172 in its own
   statement (so retail's lw a0,36(t2) loads straight into the entry's register).
   WAITS: no.
   entry: s (count at +32, 172-byte entries at +36), a1 index, a2..a5 four ints; exit: entry +137 flag, +140..+152. */
void f_04c0a8(char *s, int a1, int a2, int a3, int a4, int a5) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36);
        e += a1 * 172;
        if (a4 <= 0 || a5 <= 0) {
            *(char *)(e + 137) = 0;
        } else {
            *(char *)(e + 137) = 1;
            *(int *)(e + 140) = a2;
            *(int *)(e + 144) = a3;
            *(int *)(e + 148) = a4;
            *(int *)(e + 152) = a5;
        }
    }
}


/* @implements 0x0467ec us f_0467ec
   WHAT IT DOES: destroys the player's objects: runs f_07d764 and deletes the first, deletes the second, delete[]s the third, clearing each pointer. */
void f_0467ec(char *s) {
    void *a = *(void **)s;
    void *b = *(void **)(s + 4);
    if (a) {
        f_07d764(a);
        _ZdlPv(a);
        *(void **)s = 0;
    }
    if (b) {
        _ZdlPv(b);
        *(void **)(s + 4) = 0;
    }
    b = *(void **)(s + 24);
    if (b) {
        _ZdaPv(b);
        *(void **)(s + 24) = 0;
    }
}


/* @implements 0x04c1c8 us SpriteGroupSetRect
   WHAT IT DOES: same as f_04c160 but takes the 16-byte record by value. */
void SpriteGroupSetRect(char *s, int a1, Rec16 r) {
    if (*(int *)(s + 32) >= a1) {
        unsigned short *e = (unsigned short *)(*(char **)(s + 36) + a1 * 172);
        e[0] = r.a; e[10] = r.c; e[1] = r.b; e[20] = r.a; e[30] = r.c; e[11] = r.b; e[21] = r.d;
        e[31] = r.d;
    }
}

/* @implements 0x046d50 us f_046d50
   WHAT IT DOES: caches a lookup: if the key pair (a1, a2) differs from the cached one, calls f_07dacc, stores the result (returns 0 on -1) and the key; returns the first int of the buffer. */
int f_046d50(char *s, int a1, int a2) {
    int *p = *(int **)(s + 4);
    void *o = *(void **)s;
    if (a1 != *(int *)(s + 12) || *(int *)(s + 16) != a2) {
        int r = f_07dacc(o, a1, (int)p, a2);
        *(int *)(s + 8) = r;
        if (r == -1) return 0;
        *(int *)(s + 12) = a1;
        *(int *)(s + 16) = a2;
    }
    return *p;
}

/* @implements 0x04d2c0 us f_04d2c0
   WHAT IT DOES: draws all entries: starts a batch (BeginCallList), initialises a context, calls f_045e58 for every entry whose flag byte at +136 is set, closes the context and ends the batch (EndCallList).
   HOW: the entry pointer is read once before the loop and advanced by 172; the count at +32 is
   re-read after every call.
   WAITS: no
   entry: a0 = object (count at +32, 172-byte entries at +36); exit: none. */
void f_04d2c0(char *s) {
    int i = 0;
    int o[4];
    BeginCallList();
    f_045400a(o);
    char *e = *(char **)(s + 36);
    for (; i < *(int *)(s + 32); i++, e += 172) {
        if (*(unsigned char *)(e + 136)) f_045e58(o, e);
    }
    f_04559ca(o);
    EndCallList();
}


/* @implements 0x045400 us f_045400
   WHAT IT DOES: initialises a draw-state struct: sets its first two words to -1, sets the blend mode via GuBlendFunc and calls GuEnable(4). */
void f_045400(int *p) {
    p[0] = -1;
    p[1] = -1;
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
    GuEnable(5);
    GuDisable(7);
    GuDisable(9);
    f_118738(7, 1);
    f_1187d8(1, 1);
    f_1187fc(0, 0.0f);
    GuDisable(10);
    GuDisable(5);
    GuDisable(7);
    GuEnable(9);
    GuDisable(10);
    GuDisable(1);
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
    GuDisable(6);
}

/* @implements 0x0454d4 us f_0454d4
   WHAT IT DOES: sets p[0] to -1 and issues a fixed sequence of GPU state calls (GuBlendFunc, GuEnable, GuDisable, f_118738, f_1187d8, f_1187fc) ending in the default blend mode. */
void f_0454d4(int *p) {
    p[0] = -1;
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
    GuEnable(5);
    GuDisable(7);
    GuDisable(9);
    f_118738(7, 1);
    f_1187d8(1, 1);
    f_1187fc(0, 0.0f);
    GuDisable(10);
    GuDisable(5);
    GuDisable(7);
    GuEnable(9);
    GuDisable(10);
    GuDisable(1);
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
}

/* @implements 0x04d224 us SpriteGroupAlloc
   WHAT IT DOES: counts the entries whose id at +128 equals the clip id for a1 (44-word records of 172 bytes), stores the count through out if given, and returns the index of the first match or -1.
   HOW: the index and the count are initialised by one chained assignment (i = cnt = 0), so the index starts as a copy of the count's register (retail's move v1,a2) rather than a second constant.
   WAITS: no
   entry: a0 = object, a1 = clip name, a2 = out count or 0; exit: v0 = first index or -1 */
int SpriteGroupAlloc(char *s, int a1, int *out) {
    int cnt, found = -1, i;
    void *o = *(void **)s;
    i = cnt = 0;
    char *e = *(char **)(s + 36);
    int id = f_15c07c(o, 3, a1);
    int n = *(int *)(s + 32);
    for (i = 0; i < n; i++, e += 172) {
        if (id == *(int *)(e + 128)) {
            if (found == -1) found = i;
            cnt++;
        }
    }
    if (out) *out = cnt;
    return found;
}

/* @implements 0x04d4c4 us f_04d4c4
   WHAT IT DOES: packs twelve float arguments into seven 16-byte vectors on the stack (one of them zero) and calls DrawColorLines with an output buffer and them. */
void f_04d4c4(float x1, float x2, float x4, float x5, float x6, float x7,
              float y1, float y2, float y4, float y5, float y6, float y7) {
    float o[4], v1[4], v2[4], v3[4], v4[4], v5[4], v6[4], v7[4];
    v1[0] = x1; v1[1] = y1;
    v2[0] = x2; v2[1] = y2;
    v3[0] = 0; v3[1] = 0;
    v4[0] = x4; v4[1] = y4;
    v5[0] = x5; v5[1] = y5;
    v6[0] = x6; v6[1] = y6;
    v7[0] = x7; v7[1] = y7;
    DrawColorLines(o, v1, v2, v3, v4, v5, v6, v7, 0);
}

/* @implements 0x0452cc us SwgHeapReset
   WHAT IT DOES: if D_241000 is set, clears the D_291680 buffer, derives the 16-byte-aligned end, and resets the allocation pointers and counters. */
void SwgHeapReset(void) {
    if (D_241000) {
        int n = D_291424 << 2;
        D_291690 = D_291680;
        memset((void *)D_291680, 0, n);
        int base = D_291680;
        int e = (base + n + 15) & -16;
        int a = D_291420 - (e - base);
        D_29166c = a;
        D_29174c = 0;
        D_291410 = 0;
        D_291668 = a;
        D_291748 = e;
    }
}

/* @draft 0x046c8c us SwgMeasureText
   WHAT IT DOES: looks up the clip data with f_07dacc, caches the key (a1, a2); if the result is a type-1 list, returns the sum of (end - start) halfword spans over its 16-byte records, else 0. */
int SwgMeasureText(char *s, int a1, int a2) {
    int *p = *(int **)(s + 4);
    int r = f_07dacc(*(void **)s, a1, (int)p, a2);
    *(int *)(s + 8) = r;
    if (r == -1) return 0;
    *(int *)(s + 12) = a1;
    *(int *)(s + 16) = a2;
    if (*p != 1) return 0;
    int sum = 0, i;
    volatile int sp_[2];
    short *q = (short *)(p + 1);
    for (i = 0; i < p[1]; i++, q += 8) {
        int x = q[4], y = q[6];
        sp_[0] = x;
        sp_[1] = y;
        sum += y - x;
    }
    return sum;
}

}

extern "C" void *f_1534a4(unsigned) __asm__("_Znwj");
extern "C" void *f_153558(unsigned) __asm__("_Znaj");
struct Obj924 {
    char pad[924];
    Obj924() { f_07d754(this); }
    static void *operator new(unsigned n) { return f_1534a4(n); }
    static void operator delete(void *p) { _ZdlPv(p); }
};

extern "C" {
/* @implements 0x04670c us f_04670c
   WHAT IT DOES: resets the cache keys at s+12/s+16 to -1; if neither object pointer (s+0, s+4) exists yet, allocates and constructs the 924-byte object, a 0xaf20-byte buffer and a 0xdae80-byte array, fills the 10x20 int table at s+28 with -1 and clears the byte at s+908 and the word at s+20. */
void f_04670c(int *s) {
    s[3] = -1;
    s[4] = -1;
    if (s[0] == 0 && s[1] == 0) {
        Obj924 *o = new Obj924;
        s[1] = (int)f_1534a4(0xaf20);
        s[0] = (int)o;
        s[6] = (int)f_153558(0xdae80);
        int i;
        for (i = 0; i < 20; i++) {
            s[7 + i] = -1;
            s[27 + i] = -1;
            s[47 + i] = -1;
            s[67 + i] = -1;
            s[87 + i] = -1;
            s[107 + i] = -1;
            s[127 + i] = -1;
            s[147 + i] = -1;
            s[167 + i] = -1;
            s[187 + i] = -1;
        }
        s[5] = 0;
        *(char *)((char *)s + 908) = 0;
    }
}

/* @implements 0x04d3d8 us f_04d3d8
   WHAT IT DOES: packs twenty-eight float arguments into seven 4-float vectors on the stack (the third all zero) and calls DrawColorStrip with an output buffer and them. */
void f_04d3d8(float x1, float x2, float x4, float x5, float x6, float x7,
              float y1, float y2, float y4, float y5, float y6, float y7,
              float z1, float z2, float z4, float z5, float z6, float z7,
              float w1, float w2, float w4, float w5, float w6, float w7) {
    float o[4], v1[4], v2[4], v3[4], v4[4], v5[4], v6[4], v7[4];
    v1[0] = x1; v1[1] = y1; v1[2] = z1; v1[3] = w1;
    v2[0] = x2; v2[1] = y2; v2[2] = z2; v2[3] = w2;
    v3[0] = 0; v3[1] = 0; v3[2] = 0; v3[3] = 0;
    v4[0] = x4; v4[1] = y4; v4[2] = z4; v4[3] = w4;
    v5[0] = x5; v5[1] = y5; v5[2] = z5; v5[3] = w5;
    v6[0] = x6; v6[1] = y6; v6[2] = z6; v6[3] = w6;
    v7[0] = x7; v7[1] = y7; v7[2] = z7; v7[3] = w7;
    DrawColorStrip(o, v1, v2, v3, v4, v5, v6, v7, 0);
}

/* @draft 0x04c910 us f_04c910
   WHAT IT DOES: if index a1 is valid, interpolates two coordinates of the entry between its stored endpoints by fx and fy, stores them in the entry, then computes the integer min cell (min/64) and max cell ((max+63)/64) of the interpolated x against the entry's bounds into +80 and +84. */
void f_04c910(char *s, int a1, float fx, float fy) {
    if (*(int *)(s + 32) < a1) return;
    {
        char *e = *(char **)(s + 36) + a1 * 172;
        float t0 = *(float *)(e + 92), t1 = *(float *)(e + 96);
        float u0 = *(float *)(e + 108), u1 = *(float *)(e + 116);
        float x = t0 + (t1 - t0) * fx;
        float y = u0 + (u1 - u0) * fy;
        float lo = *(float *)(e + 8);
        float m = lo, c = lo;
        *(float *)(e + 28) = x;
        *(float *)(e + 72) = y;
        *(float *)(e + 68) = x;
        *(float *)(e + 52) = y;
        if (x < m) m = x;
        float hi = *(float *)(e + 48);
        if (hi < m) m = hi;
        if (x < m) m = x;
        *(int *)(e + 80) = (int)(m / 64.0f);
        if (c < x) c = x;
        if (c < hi) c = hi;
        if (c < x) c = x;
        *(int *)(e + 84) = (int)((c + 63.0f) / 64.0f);
    }
}

}
}

/* ---- swg3d ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment by worker swg3d (list_03). */
namespace swg3d {

#define W(o, off) (*(int *)((char *)(o) + (off)))
#define B(o, off) (*(unsigned char *)((char *)(o) + (off)))
typedef int (*vfn_t)(void *);
typedef double (*dfn_t)(void *);
#define DBL(o, off) (*(double *)((char *)(o) + (off)))

struct Tmp16 {
    int w[4];
    ~Tmp16() {}
};
struct NodeIt { void *n; int pad[3]; };
struct InsRes { void *it; unsigned char ok; };
struct Empty { ~Empty() {} };
struct It2 {
    void **p;
    void *&operator*() { return *p; }
    It2 &operator++() { ++p; return *this; }
    bool operator!=(const It2 &o) const { return p != o.p; }
};

extern "C" {

extern char D_1a32b4[];
extern char D_1a32bc[];
extern char ASFunctionVtable[];
extern char ASSoundObjectVtable[];
extern char ASStringVtable[];
extern char D_1a4d14[];
extern char D_1a30b4[];
extern char SwgButtonControllerVtable[];
extern char D_1a32dc[];
extern double D_1a4d28;
extern char ASPropertyHandlerVtable[];
extern char D_1a3370[];

void f_05a3e8(void *self, const char *s, void *tmp);
void f_0604dc(void *self);
void ASSObject_base_dtor(void *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void SwgObjectDelete(void *self);
int f_15fb50(void *a, int b);
int f_161d88(void *a, void *b);
int f_15e1f0(void *a, void *b);
char *f_15c098(void *a, int b, int c);
int TaggedIteratorLess(void *a, void *b);
void SwgStringRelease(void *o);
void SwgVariableBase_base_dtor(void *o) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void f_06523c(void *out, void *t, void *x, void *y, void *key);
void f_064d8c(void *out, void *t, void *x, void *y, void *key);
void f_060920(void *s, int pos, int n1, int n2);
void *memcpy(void *d, const void *s, unsigned n);
int f_15ea7c(void *a, void *b);
int __eqdf2(double a, double b);
int iprintf(const char *fmt, ...);
int strtod(void *a, int b);
int strtol(void *a, int b, int c);
void f_04ee68(void *a, int b);
void SwgHeapFree(void *p);
void RbTreeIteratorDecrement(char **it);
void *SwgHeapAlloc(unsigned n);
void f_1312d4(const char *s);

/* @implements 0x0631e8 us f_0631e8
   WHAT IT DOES: calls f_05a3e8(self, string, tmp) with D_1a32b4 if byte 8 of the argument is set, else D_1a32bc, and returns self. */
void *f_0631e8(void *o, void *a)
{
    Tmp16 t;
    f_05a3e8(o, B(a, 8) ? D_1a32b4 : D_1a32bc, &t);
    return o;
}

struct B04e8d8 {
    ~B04e8d8() { ASSObject_base_dtor(this); }
};
struct D0630c0 : B04e8d8 {
    ~D0630c0() { f_0604dc((char *)this + 32); }
};

/* @implements 0x0630c0 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD0Ev
   WHAT IT DOES: destructor: stores the vtable ASFunctionVtable, destroys the member at +32 (f_0604dc) and the base (ASSObject_base_dtor), then calls SwgObjectDelete(self). */
void ASFunction_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD0Ev");
void ASFunction_deleting_dtor(void *o)
{
    *(void **)o = ASFunctionVtable;
    ((D0630c0 *)o)->~D0630c0();
    SwgObjectDelete(o);
}

/* @implements 0x063880 us f_063880
   WHAT IT DOES: walks the pointer vector at +36..+40 and calls f_15fb50(item, 0) on every non-null element. */
void f_063880(void *o)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it)
            f_15fb50(*it, 0);
    }
}

/* @implements 0x0637a4 us f_0637a4
   WHAT IT DOES: walks the pointer vector at +36..+40 and calls f_161d88(owner at +24, item) on every non-null element. */
void f_0637a4(void *o)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it)
            f_161d88((void *)W(o, 24), *it);
    }
}

/* @implements 0x063810 us f_063810
   WHAT IT DOES: walks the pointer vector at +36..+40 and calls f_15e1f0(item, arg) on every non-null element. */
void f_063810(void *o, void *a)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it)
            f_15e1f0(*it, a);
    }
}

/* @implements 0x064188 us f_064188
   WHAT IT DOES: asks the argument object (virtual slot 23) for a level n; if n > 0 divides the int at +8 by 2^n. */
void f_064188(void *o, void *a)
{
    int n = ((vfn_t *)*(void **)a)[23](a);
    if (n > 0) {
        int d = 2;
        for (int i = 1; i < n; i++)
            d *= 2;
        W(o, 8) = W(o, 8) / d;
    }
}

/* @implements 0x0644d0 us f_0644d0
   WHAT IT DOES: returns whether a stream-like object is good: from the buffer at +28 if byte 8 is set, else reads the next character through f_15c098 (or the cached one) and returns whether it is non-zero. */
int f_0644d0(void *o)
{
    if (B(o, 8))
        return W(W(o, 28), -12) != 0;
    char *r;
    int c = W(o, 16);
    if (c == -1) {
        char **p = (char **)W(o, 24);
        *(*p + W(*p, -12)) = D_1a4d14[0];
        r = *p;
    } else {
        r = f_15c098((void *)W(W(o, 12), 4), 7, c);
    }
    return *r != 0;
}

/* @implements 0x064e98 us f_064e98
   WHAT IT DOES: tree lower-bound search: descends from the root of tree t comparing key with TaggedIteratorLess and stores the best node into *out, returning out. */
void *f_064e98(void **out, void *t, void *key)
{
    char *best = (char *)W(t, 4);
    char *n = (char *)W(best, 4);
    while (n) {
        if (TaggedIteratorLess(key, n + 16) & 0xff) {
            best = n;
            n = (char *)W(n, 8);
        } else {
            n = (char *)W(n, 12);
        }
    }
    *out = best;
    return out;
}

struct B1_21a0 { int w[6]; ~B1_21a0() { ASSObject_base_dtor(this); } };
struct B2_21a0 { void *vt; int w[6]; ~B2_21a0() { SwgVariableBase_base_dtor(this); } };
struct M_21a0 { int w[1]; ~M_21a0() { SwgStringRelease(this); } };
struct D_21a0 : B1_21a0, B2_21a0 {
    M_21a0 m;
    ~D_21a0() {}
};

/* @implements 0x0621a0 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectD1Ev
   WHAT IT DOES: destructor body: stores vtables ASSoundObjectVtable and ASStringVtable, then destroys the member (SwgStringRelease) and the two bases (SwgVariableBase_base_dtor, ASSObject_base_dtor). */
void ASSoundObject_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectD1Ev");
void ASSoundObject_dtor(void *o)
{
    D_21a0 *d = (D_21a0 *)o;
    *(void **)o = ASSoundObjectVtable;
    ((B2_21a0 *)d)->vt = ASStringVtable;
    d->~D_21a0();
}

/* @implements 0x064548 us f_064548
   WHAT IT DOES: returns strtod(stream, 0) on the buffer at +28 if byte 8 is set, else fetches the next character via f_15c098 or the cached one and returns strtod on it. */
int f_064548(void *o)
{
    if (B(o, 8)) {
        char *q = (char *)W(o, 28);
        *(q + W(q, -12)) = D_1a4d14[0];
        return strtod((void *)W(o, 28), 0);
    }
    void *r;
    int c = W(o, 16);
    if (c == -1) {
        char **p = (char **)W(o, 24);
        *(*p + W(*p, -12)) = D_1a4d14[0];
        r = *p;
    } else {
        r = f_15c098((void *)W(W(o, 12), 4), 7, c);
    }
    return strtod(r, 0);
}

/* @implements 0x06264c us f_06264c
   WHAT IT DOES: returns strtol(stream, 0, 0) on the buffer at +28 if byte 8 is set, else fetches the next character via f_15c098 or the cached one and returns strtol on it. */
int f_06264c(void *o)
{
    if (B(o, 8)) {
        char *q = (char *)W(o, 28);
        *(q + W(q, -12)) = D_1a4d14[0];
        return strtol((void *)W(o, 28), 0, 0);
    }
    void *r;
    int c = W(o, 16);
    if (c == -1) {
        char **p = (char **)W(o, 24);
        *(*p + W(*p, -12)) = D_1a4d14[0];
        r = *p;
    } else {
        r = f_15c098((void *)W(W(o, 12), 4), 7, c);
    }
    return strtol(r, 0, 0);
}

/* @implements 0x065060 us f_065060
   WHAT IT DOES: allocates a string buffer for a capacity (rounded to the allocator size classes, calling f_1312d4 on overflow) and returns it.
   The empty-destructor guard gives retail's 32-byte frame and _Unwind_Resume pad; the header is written capacity, refcount, length (sched2 swaps the last two). */
void *f_065060(unsigned cap)
{
    swgB::GuardE g;
    if (cap > 0x3ffffffc)
        f_1312d4(D_1a3370);
    unsigned adj = cap + 29;
    if (adj > 4096) {
        cap += (-(adj & 0xfff)) & 0xfff;
    } else if (cap + 13 > 128) {
        cap += (-(adj & 0x7f)) & 0x7f;
    }
    int *p = (int *)SwgHeapAlloc(cap + 13);
    p[1] = cap;
    p[2] = 0;
    p[0] = 0;
    return p;
}

struct Hdr65b30 {
    int w0;
    void *hdr;
    int cnt;
    ~Hdr65b30() { void *h = hdr; SwgHeapFree(h); }
};
struct Base65b30 {
    void *vt;
    int w[5];
    ~Base65b30() { ASSObject_base_dtor(this); }
};
struct Tr65b30 : Base65b30 {
    Hdr65b30 m;
    ~Tr65b30() {
        vt = ASPropertyHandlerVtable;
        Hdr65b30 *mp = &m;
        if (mp->cnt) {
            f_04ee68(mp, W(mp->hdr, 4));
            mp->cnt = 0;
            *(void **)((char *)mp->hdr + 8) = mp->hdr;
            *(void **)((char *)mp->hdr + 4) = 0;
            *(void **)((char *)mp->hdr + 12) = mp->hdr;
        }
    }
};

/* @implements 0x065b30 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE18SoundObjectHandlerD1Ev
   WHAT IT DOES: destructor of the tree container: empties the tree and frees its header node. */
void ASSoundObjectHandler_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE18SoundObjectHandlerD1Ev");
void ASSoundObjectHandler_dtor(void *o)
{
    ((Tr65b30 *)o)->~Tr65b30();
}

/* @implements 0x065e10 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE16MovieClipHandlerD1Ev
   WHAT IT DOES: destructor of the tree container (twin of ASSoundObjectHandler_dtor): empties the tree and frees its header node. */
void ASMovieClipHandler_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE16MovieClipHandlerD1Ev");
void ASMovieClipHandler_dtor(void *o)
{
    ((Tr65b30 *)o)->~Tr65b30();
}

/* @implements 0x065bd4 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE18SoundObjectHandlerD0Ev
   WHAT IT DOES: deleting destructor of the tree container: runs the destructor, then calls SwgObjectDelete(self). */
void ASSoundObjectHandler_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE18SoundObjectHandlerD0Ev");
void ASSoundObjectHandler_deleting_dtor(void *o)
{
    ((Tr65b30 *)o)->~Tr65b30();
    SwgObjectDelete(o);
}

/* @implements 0x065eb4 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE16MovieClipHandlerD0Ev
   WHAT IT DOES: deleting destructor of the tree container (twin of ASSoundObjectHandler_deleting_dtor): runs the destructor, then calls SwgObjectDelete(self). */
void ASMovieClipHandler_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE16MovieClipHandlerD0Ev");
void ASMovieClipHandler_deleting_dtor(void *o)
{
    ((Tr65b30 *)o)->~Tr65b30();
    SwgObjectDelete(o);
}

struct T44 {
    void *vt;
    int w[10];
};


struct T56 {
    int w[14];
};

/* @draft 0x061e30 us f_061e30
   WHAT IT DOES: assignment copy of a range of 56-byte records from [first, last) to res, returning the end of res. */
T56 *f_061e30(T56 *first, T56 *last, T56 *res)
{
    for (; first != last; ++first, ++res) {
        if (res)
            *res = *first;
    }
    return res;
}

/* @implements 0x0636fc us f_0636fc
   WHAT IT DOES: walks the pointer vector at +36..+40; for each non-null item either calls f_15fb50(item, 0) or f_15ea7c(owner at +24, item) depending on byte 340 of the item, then calls f_15fb50 again if that byte is set. */
void f_0636fc(void *o)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it) {
            if (B(*it, 340))
                f_15fb50(*it, 0);
            else
                f_15ea7c((void *)W(o, 24), *it);
            if (B(*it, 340))
                f_15fb50(*it, 0);
        }
    }
}

/* @implements 0x063bec us f_063bec
   WHAT IT DOES: asks the argument (virtual slot 24) for a double r; if __eqdf2(r, 0.0) is non-zero divides the double at +8 by r, else prints it with iprintf and sets it to D_1a4d28. */
void f_063bec(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (__eqdf2(r, 0.0) != 0) {
        DBL(o, 8) = DBL(o, 8) / r;
    } else {
        iprintf(D_1a32dc, DBL(o, 8));
        DBL(o, 8) = D_1a4d28;
    }
}

/* @implements 0x062050 us f_062050
   WHAT IT DOES: string replace: checks the new length against the limit (f_1312d4 on overflow), calls f_060920 to open a gap at the iterator position, memcpy's the new characters in and returns self.
   The limit is held in a local (`__dmax <= __dnew`), as in f_05c950. */
void *f_062050(char **self, char *i1, char *i2, char *k1, char *k2)
{
    unsigned n2 = k2 - k1;
    unsigned n1 = i2 - i1;
    unsigned dmax = 0x3ffffffc;
    if (dmax <= n2)
        f_1312d4(D_1a30b4);
    int pos = i1 - *self;
    f_060920(self, pos, n1, n2);
    if (n2)
        memcpy(*self + pos, k1, n2);
    return self;
}

/* @implements 0x0616fc us f_0616fc
   WHAT IT DOES: ordered-tree unique insert: walks down comparing the key through TaggedIteratorLess, checks the predecessor for an equal key and either inserts a new node through f_06523c (writing the node and 1) or writes the existing node and 0 to the result pair.
   HOW: the libstdc++ insert_unique shape with the node insert written at both of its call sites (cross-jumping merges them after allocation), the compare through the out-of-line TaggedIteratorLess masked to a byte (as RbTreeInsertUnique).
   WAITS: no
   entry: a0 = result pair, a1 = tree, a2 = key; exit: v0 = a0 */
InsRes *f_0616fc(InsRes *out, char *t, void *key)
{
    char *x;
    char *y = (char *)W(t, 4);
    x = (char *)W(y, 4);
    int comp = 1;
    while (x) {
        y = x;
        comp = TaggedIteratorLess(key, x + 16) & 0xff;
        x = (char *)(comp ? W(x, 8) : W(x, 12));
    }
    NodeIt j;
    NodeIt lm;
    NodeIt r;
    j.n = y;
    if (comp) {
        lm.n = (void *)W(W(t, 4), 8);
        if (j.n == lm.n) {
            f_06523c(&r, t, x, y, key);
            out->ok = 1;
            out->it = r.n;
            return out;
        }
        RbTreeIteratorDecrement((char **)&j);
    }
    if (TaggedIteratorLess((char *)j.n + 16, key) & 0xff) {
        f_06523c(&r, t, x, y, key);
        out->ok = 1;
        out->it = r.n;
        return out;
    }
    out->ok = 0;
    out->it = j.n;
    return out;
}

/* @implements 0x061528 us f_061528
   WHAT IT DOES: ordered-tree unique insert: walks down comparing the key through TaggedIteratorLess, checks the predecessor for an equal key and either inserts a new node through f_064d8c (writing the node and 1) or writes the existing node and 0 to the result pair.
   HOW: the libstdc++ insert_unique shape with the node insert written at both of its call sites (cross-jumping merges them after allocation), the compare through the out-of-line TaggedIteratorLess masked to a byte (as RbTreeInsertUnique).
   WAITS: no
   entry: a0 = result pair, a1 = tree, a2 = key; exit: v0 = a0 */
InsRes *f_061528(InsRes *out, char *t, void *key)
{
    char *x;
    char *y = (char *)W(t, 4);
    x = (char *)W(y, 4);
    int comp = 1;
    while (x) {
        y = x;
        comp = TaggedIteratorLess(key, x + 16) & 0xff;
        x = (char *)(comp ? W(x, 8) : W(x, 12));
    }
    NodeIt j;
    NodeIt lm;
    NodeIt r;
    j.n = y;
    if (comp) {
        lm.n = (void *)W(W(t, 4), 8);
        if (j.n == lm.n) {
            f_064d8c(&r, t, x, y, key);
            out->ok = 1;
            out->it = r.n;
            return out;
        }
        RbTreeIteratorDecrement((char **)&j);
    }
    if (TaggedIteratorLess((char *)j.n + 16, key) & 0xff) {
        f_064d8c(&r, t, x, y, key);
        out->ok = 1;
        out->it = r.n;
        return out;
    }
    out->ok = 0;
    out->it = j.n;
    return out;
}

extern char SwgMovieMemoryVtable[];
extern char SwgMovieMemoryBaseVtable[];
extern char ASArrayVtable[];
void f_0606a0(void *a, void *b, int c);
void f_060670(void *p);

struct VB4888 { ~VB4888() { *(void **)this = SwgMovieMemoryBaseVtable; } };
struct D0622bc : VB4888 {
    ~D0622bc() {
        Tmp16 tt;
        *(void **)this = SwgMovieMemoryVtable;
        void *c = (void *)W(this, 4);
        ((int (*)(void *, int))((void **)*(void **)c)[3])(c, W(this, 28));
        c = (void *)W(this, 4);
        ((int (*)(void *, int))((void **)*(void **)c)[3])(c, W(this, 12));
        c = (void *)W(this, 4);
        ((int (*)(void *, int))((void **)*(void **)c)[3])(c, W(this, 16));
    }
};

/* @implements 0x0622bc us _ZN3swg11MovieMemoryIN3stx11lwallocatorIcLi0EEEED1Ev
   WHAT IT DOES: destructor: stores vtable SwgMovieMemoryVtable, releases three entries (+28, +12, +16) through virtual slot 3 of the object at +4, then stores vtable SwgMovieMemoryBaseVtable. */
void SwgMovieMemory_dtor(void *o) __asm__("_ZN3swg11MovieMemoryIN3stx11lwallocatorIcLi0EEEED1Ev");
void SwgMovieMemory_dtor(void *o)
{
    ((D0622bc *)o)->~D0622bc();
}

struct M060670 { int w[6]; ~M060670() { f_060670(this); } };
struct D062528 : B04e8d8 {
    int w[6];
    M060670 m;
    ~D062528() {
        M060670 *p = &m;
        void *a = (void *)W(p, 4); void *b = (void *)W(p, 8);
        *(void **)this = ASArrayVtable;
        f_0606a0(a, b, 0);
    }
};

/* @implements 0x062528 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5ArrayD1Ev
   WHAT IT DOES: destructor: stores vtable ASArrayVtable, calls f_0606a0 on the member at +24, destroys it (f_060670), then destroys the base (ASSObject_base_dtor). */
void ASArray_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5ArrayD1Ev");
void ASArray_dtor(void *o)
{
    ((D062528 *)o)->~D062528();
}

/* @implements 0x062220 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectD0Ev
   WHAT IT DOES: deleting destructor: same as ASSoundObject_dtor, then calls SwgObjectDelete(self). */
void ASSoundObject_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectD0Ev");
void ASSoundObject_deleting_dtor(void *o)
{
    D_21a0 *d = (D_21a0 *)o;
    *(void **)o = ASSoundObjectVtable;
    ((B2_21a0 *)d)->vt = ASStringVtable;
    d->~D_21a0();
    SwgObjectDelete(o);
}

struct Sub44 { int a, b, c; };
struct E44 {
    int vt; int w1, w2, w3, w4; int b, c; int d1, d2, d3, d4;
};
/* @draft 0x061da4 us f_061da4
   WHAT IT DOES: uninitialized copy: copy-constructs 44-byte records (vtable SwgButtonControllerVtable plus fields) from [first, last) into dest and returns the end of dest.
   Remaining difference (30/35 words, but every load and store is now in retail's order: c, b, w1..w4, d1..d4 loaded; c, w1..w4, b, d1..d4, vt stored; the vt field is an int so its store stays behind the loads): the cursor and temporary registers are numbered differently (retail first = t6, dest = t5, last = t7, vtable = t8; here first = t5, dest = t4) because retail's two sub-object pointers share v0 while ours leaves v0 as a load temporary. */
void *f_061da4(char *first, char *last, char *dest)
{
    for (; first != last; first += 44, dest += 44) {
        if (dest) {
            E44 *s = (E44 *)first, *d = (E44 *)dest;
            Sub44 *ss = (Sub44 *)&s->w4;
            int c = ss->c, b = ss->b;
            int w1 = s->w1, w2 = s->w2, w3 = s->w3, w4 = s->w4;
            int d1 = s->d1, d2 = s->d2, d3 = s->d3, d4 = s->d4;
            Sub44 *ds = (Sub44 *)&d->w4;
            ds->c = c;
            d->w1 = w1; d->w2 = w2; d->w3 = w3; d->w4 = w4;
            ds->b = b;
            d->d1 = d1; d->d2 = d2; d->d3 = d3; d->d4 = d4;
            d->vt = (int)SwgButtonControllerVtable;
        }
    }
    return dest;
}

/* @implements 0x0625ac us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5ArrayD0Ev
   WHAT IT DOES: deleting destructor: same as ASArray_dtor, then calls SwgObjectDelete(self). */
void ASArray_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5ArrayD0Ev");
void ASArray_deleting_dtor(void *o)
{
    ((D062528 *)o)->~D062528();
    SwgObjectDelete(o);
}

/* the SwgMovieMemory_dtor destructor body without its scratch local; the deleting twin keeps that
   local (Tmp16) around the free call instead */
struct D062340 : VB4888 {
    ~D062340() {
        *(void **)this = SwgMovieMemoryVtable;
        void *c = (void *)W(this, 4);
        ((int (*)(void *, int))((void **)*(void **)c)[3])(c, W(this, 28));
        c = (void *)W(this, 4);
        ((int (*)(void *, int))((void **)*(void **)c)[3])(c, W(this, 12));
        c = (void *)W(this, 4);
        ((int (*)(void *, int))((void **)*(void **)c)[3])(c, W(this, 16));
    }
};
/* @implements 0x062340 us _ZN3swg11MovieMemoryIN3stx11lwallocatorIcLi0EEEED0Ev
   WHAT IT DOES: deleting destructor: same as SwgMovieMemory_dtor, then calls SwgHeapFree(self).
   The empty-dtor local lives only around the free call: its landing pad is the _Unwind_Resume
   call itself (retail's LSDA), leaving a nop in that call's delay slot. */
void SwgMovieMemory_deleting_dtor(void *o) __asm__("_ZN3swg11MovieMemoryIN3stx11lwallocatorIcLi0EEEED0Ev");
void SwgMovieMemory_deleting_dtor(void *o)
{
    ((D062340 *)o)->~D062340();
    { Tmp16 g; SwgHeapFree(o); }
}

/* @implements 0x064c6c us RbTreeIteratorDecrement
   WHAT IT DOES: red-black tree iterator decrement: moves the node pointer in *it to its in-order predecessor (the header's right child when the node is the header).
   HOW: the library _Rb_tree_decrement, with the iterator's node field read and written through memory (the iterator is the argument), written directly in the function (a member with loops stays out of line).
   WAITS: no
   entry: a0 = iterator (node pointer); exit: *a0 updated */
struct RbBase064c6c { int color; RbBase064c6c *parent; RbBase064c6c *left; RbBase064c6c *right; };
struct RbIter064c6c { RbBase064c6c *node; };
void RbTreeIteratorDecrement(char **it)
{
    RbIter064c6c *self = (RbIter064c6c *)it;
    if (self->node->color == 0 && self->node->parent->parent == self->node) {
        self->node = self->node->right;
    } else if (self->node->left != 0) {
        RbBase064c6c *y = self->node->left;
        while (y->right != 0) y = y->right;
        self->node = y;
    } else {
        RbBase064c6c *y = self->node->parent;
        while (self->node == y->left) {
            self->node = y;
            y = y->parent;
        }
        self->node = y;
    }
}

/* @draft 0x060c80 us f_060c80
   WHAT IT DOES: walks a list from *it to *end, calling virtual slot 0 on each element's payload (at +8) and virtual slot 3 of dst with it; returns dst. */
void *f_060c80(int **it, int **end, void *dst)
{
    while (*it != *end) {
        void *e = (void *)(*it)[2];
        ((vfn_t *)*(void **)e)[0](e);
        ((int (*)(void *, void *))((void **)*(void **)dst)[3])(dst, e);
        *it = (int *)**it;
    }
    return dst;
}

int f_05c950(void *a, void *b, void *c, int d, int e);
struct L062108 { int w[4]; ~L062108() { SwgStringRelease(this); } };
struct Tmp16;
void f_065634(void *o, void *a, void *b, void *c);
struct Tmp16b : Tmp16 { Tmp16b() {} };
L062108 f_065634r(void *a, void *b, const Tmp16 &c) __asm__("f_065634");
struct L062108b : L062108 {
    L062108b(void *a, void *b, const Tmp16 &c) { f_065634(this, a, b, (void *)&c); }
};

/* @implements 0x062108 us f_062108
   WHAT IT DOES: builds a temporary via f_065634, then calls f_05c950(a, b, c, t, t + t[-12]) with its first word and returns the result, destroying the temporary (SwgStringRelease).
   HOW: the object is constructed by a ctor that takes a 16-byte empty-destructor temporary (so the object's dtor is registered only after f_065634 returns, the object sits at sp+0 and the temporary at sp+16, as retail).
   Remaining difference: retail has a second landing pad (a bare _Unwind_Resume stub for the f_065634 call, 8 bytes, which the other pad jumps to); the temporary's empty cleanup leaves no pad here, while a named empty-dtor local declared after the object gives the pad but puts the slots the wrong way round. */
int f_062108(void *a, void *b, void *c, void *d, void *e)
{
    L062108 l = f_065634r(d, e, Tmp16b());
    int t = l.w[0];
    return f_05c950(a, b, c, t, t + W(t, -12));
}

extern char ASMovieClipVtable[];
void f_0655dc(void *t, int n);
void f_05f4a0(void *p);
struct EmA063 { ~EmA063() {} };
static inline void FreeA063(void *p) { SwgHeapFree(p); }
struct HdrA : EmA063 { int a; int hdr; ~HdrA() { FreeA063((void *)hdr); } };
struct Tree063 : HdrA {
    int cnt;
    ~Tree063() {
        if (cnt) {
            f_0655dc(this, W(hdr, 4));
            cnt = 0;
            W(hdr, 8) = hdr;
            W(hdr, 4) = 0;
            W(hdr, 12) = hdr;
        }
    }
};
struct M05f4a0 { int w[4]; ~M05f4a0() { f_05f4a0(this); } };
struct D06357c : B04e8d8 {
    int w[8];
    M05f4a0 m;
    Tree063 t;
    ~D06357c() { *(void **)this = ASMovieClipVtable; }
};

/* @implements 0x06357c us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipD1Ev
   WHAT IT DOES: destructor: stores vtable ASMovieClipVtable, empties the tree member at +48 (f_0655dc, reset header), frees its header (SwgHeapFree), destroys the member at +32 (f_05f4a0) and the base (ASSObject_base_dtor).
   HOW: the tree header owner has an empty-destructor base (retail's bare second landing pad) and frees through an inline function (the argument stays a pseudo, so sched1 hoists its load above the exception-pointer copy), as f_04e6d0.
   WAITS: no
   entry: a0 = object; exit: none */
void ASMovieClip_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipD1Ev");
void ASMovieClip_dtor(void *o)
{
    ((D06357c *)o)->~D06357c();
}

struct E56 {
    int w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11, w12, w13;
};
/* @draft 0x061f88 us f_061f88
   WHAT IT DOES: uninitialized copy: copies 56-byte records from [first, last) into dest and returns the end of dest. */
void *f_061f88(char *first, char *last, char *dest)
{
    for (; first != last; first += 56, dest += 56) {
        if (dest) {
            E56 *s = (E56 *)first, *d = (E56 *)dest;
            Sub44 *ss = (Sub44 *)&s->w3, *ds = (Sub44 *)&d->w3;
            ds->c = ss->c;
            d->w0 = s->w0; d->w1 = s->w1; d->w2 = s->w2; d->w3 = s->w3;
            ds->b = ss->b;
            d->w6 = s->w6; d->w7 = s->w7; d->w8 = s->w8; d->w9 = s->w9;
            d->w10 = s->w10; d->w11 = s->w11; d->w12 = s->w12; d->w13 = s->w13;
        }
    }
    return dest;
}

void SwgHandleAssign(void *d, void *s);
void SwgHandleReset(void *p);
struct Rng8 { char *b; char *c; };
/* @draft 0x065670 us f_065670
   WHAT IT DOES: vector erase of [first, last) with 8-byte elements: assigns the tail down with SwgHandleAssign, destroys the vacated elements with SwgHandleReset, shrinks the end pointer at +8 and returns first. */
char *f_065670(void *v, char *first, char *last)
{
    char *s = last;
    char *d = first;
    int n = (W(v, 8) - (int)last) >> 3;
    for (; n > 0; --n) {
        SwgHandleAssign(d, s);
        s += 8; d += 8;
    }
    char *end = (char *)W(v, 8);
    Rng8 r; r.b = d; r.c = d;
    char *c = r.c;
    while (c != end) {
        SwgHandleReset(c);
        r.c += 8;
        c = r.c;
    }
    W(v, 8) = W(v, 8) - (((last - first) >> 3) << 3);
    return first;
}

void f_05e4a8(void *s, int a);
void f_05fadc(void *a, void *b);
void f_05c8d0(void *a, void *b);
/* @draft 0x0645e0 us f_0645e0
   WHAT IT DOES: on first call (flag byte 8) builds a string from the cached character or f_15c098/f_05e4a8 and stores it at +28 via f_05fadc; then builds a string through virtual slot 21 of the argument and stores it at +28 via f_05c8d0. */
void f_0645e0(void *o, void *a)
{
    char *p = (char *)o + 28;
    if (!B(o, 8)) {
        char *q = p;
        int c = W(o, 16);
        B(o, 8) = 1;
        L062108 s;
        if (c == -1) {
            f_05e4a8(&s, W(o, 24));
        } else {
            Tmp16 t;
            f_05a3e8(&s, (char *)f_15c098((void *)W(W(o, 12), 4), 7, c), &t);
        }
        f_05fadc(q, &s);
    }
    L062108 s2;
    ((void (*)(void *, void *))((void **)*(void **)a)[21])(&s2, a);
    f_05c8d0(p, &s2);
}

}
}

/* ---- swg4e ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg4e: untagged functions of the SWG player (rest_e). */

namespace swg4e {


extern "C" {
void *SwgHeapAlloc(unsigned n);
void *SwgObjectNew(unsigned n);
void SwgHandleInit(void *self, void *a1);
void SwgObjectDelete(void *);
double drand48(void);
int f_06b624(void *, void *, void *);
void f_15f714(void *, void *);
void f_15f6f8(void *);
extern char ASIntegerVtable[];
extern char ASFloatVtable[];
extern char ASBooleanVtable[];
int f_15e0f4(void *);
void f_15f190(void *, float *, float *);
void f_15f1bc(void *, float *, float *);
double f_11c6d8(double, double);
double f_11cd44(double, double);
void f_068bc0(void *, void *, int);
void f_068e6c(void *, void *, int);
int f_15c278(void *, int);
}

struct Ref { int a, b; Ref(void *p); ~Ref() {} };
inline Ref::Ref(void *p) { SwgHandleInit(this, p); }
struct NumD {
    void *vt; int z; double d;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    NumD(double x) { vt = (void *)ASFloatVtable; d = x; z = 0; }
};
struct NumI {
    void *vt; int z; int v;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    NumI(int x) { vt = (void *)ASIntegerVtable; v = x; z = 0; }
};
extern "C" {
double f_11c448(double);
double f_11c590(double);
double f_11b514(double);
double f_11bafc(double);
double f_11bce8(double);
double f_11c848(double);
double f_11be14(double);
double f_11cba8(double);
double f_11c018(double);
double f_11d280(double);
double f_11c12c(double);
}

inline double vc(char *obj) {
    void *a = **(void ***)(obj + 52);
    return ((double (*)(void *))((void **)*(void **)a)[24])(a);
}

extern "C" {
int f_15e128(void *);
}

inline double vc2(char *obj) {
    void *a = ((void **)*(void **)(obj + 52))[2];
    return ((double (*)(void *))((void **)*(void **)a)[24])(a);
}

inline void *vc9(char *obj) {
    void *v = *(void **)(obj + 44);
    return ((void *(*)(void *))((void **)*(void **)v)[9])(v);
}

struct NumB {
    void *vt; int z; char b;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    NumB(char x) { vt = (void *)ASBooleanVtable; b = x; z = 0; }
};
struct Ref0 { int a, b; ~Ref0() {} };
struct H { int a; int *rc; H(const H &o) { a = o.a; rc = o.rc; if (rc) ++*rc; } };
struct V { int w0, w1, w2, w3, w4, w5; int *rc; V(const V &o) { int *r = o.rc; w0 = o.w0; w1 = o.w1; w2 = o.w2; w3 = o.w3; w4 = o.w4; w5 = o.w5; rc = r; if (rc) ++*rc; } };
struct N { int l, r, p, q; V v; };
inline void *operator new(unsigned, void *p) throw() { return p; }
struct Num {
    void *vt; int z; double d;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    Num() { double t = drand48(); vt = (void *)ASFloatVtable; d = t; z = 0; }
};

extern "C" {

double f_11c448(double);
double f_11c590(double);
double f_11b514(double);
double f_11bafc(double);
double f_11bce8(double);
double f_11c848(double);
double f_11be14(double);
double f_11cba8(double);
double f_11c018(double);
double f_11d280(double);
double f_11c12c(double);

struct Sx3 { int a, b, c; };
struct Pa { };
typedef Sx3 (Pa::*PMf)(void *);
extern PMf D_1d3068[];
struct Xi { int p[3]; int idx; };
/* @draft 0x066c60 us f_066c60
   WHAT IT DOES: looks up a pointer-to-member-function in the table D_1d3068 indexed by the field at +12 of the third argument and calls it on the second argument (adjusted by the stored delta, virtual dispatch when the delta's low bit is set) with the first argument passed through; returns the struct result. Remaining difference: callee pointer lives in v0 instead of v1 (7 of 31 words). */
Sx3 f_066c60(Pa *a, void *u, Xi *x) {
    PMf m = D_1d3068[x->idx];
    return (a->*m)(u);
}

struct It4 { int *p; It4() {} It4(const It4 &o) { p = o.p; } void inc() { p = (int *)*p; } It4 &operator=(const It4 &o) { p = o.p; return *this; } };
void HandleListErase(void *, void *, void *);
/* @draft 0x069ea0 us f_069ea0
   WHAT IT DOES: walks the circular list headed at the sentinel in field +4 and erases (HandleListErase) every node whose value at +8 equals the key pointed to by the second argument. Remaining difference: iterator temporaries stack layout (22 of 34 words). */
void f_069ea0(int *l, int **k) {
    It4 first; It4 end; It4 tmp[4]; It4 arg;
    end.p = (int *)l[1];
    first.p = (int *)*end.p;
    while (first.p != end.p) {
        It4 nx(first);
        nx.inc();
        if (*k == (int *)first.p[2]) { arg = first; HandleListErase(tmp, l, &arg); }
        first = nx;
    }
}

char *f_05f0b8(void *, void *) __attribute__((pure)); /* retail defines the (read-only) find earlier in this TU, so the compiler saw it as pure and gave its call arm no unlikely-call penalty */
/* @implements 0x068808 us f_068808
   WHAT IT DOES: returns a reference-counted handle copied from the entry the player's object at +40 holds for the key (virtual slot 9 of the +44 object, field +20): looked up through f_05f0b8 when the key is non-zero, otherwise the default handle at +280; the count is incremented.
   HOW: one `return` per arm (per-arm loads, cross-jumped stores); the lookup is declared pure so its arm stays in line.
   WAITS: no
   entry: a0 = result slot, a1 = the object (retail has no self argument); exit: the handle copy. */
H f_068808(char *o) {
    void *v = *(void **)(o + 44);
    char *w = ((char *(*)(void *))((void **)*(void **)v)[9])(v);
    int k = *(int *)(w + 20);
    if (k) return *(H *)(f_05f0b8(*(char **)(o + 40) + 348, &k) + 16);
    else return *(H *)(*(char **)(o + 40) + 280);
}

void f_05f5dc(void *, void *, void *);
void *f_05cc58(void *, void *, void *, void *);
void SwgHeapFree(void *);
/* @implements 0x06b050 us f_06b050
   WHAT IT DOES: finds the node for the key in the tree at +48 (f_05f5dc); if found, clears the slot of the table at +36 indexed by the node's field +20 when it still holds the key, unlinks the node (f_05cc58), frees it (SwgHeapFree) and decrements the tree's count at +8. */
void f_06b050(char *self, int k) {
    It4 out; It4 end; It4 c1; It4 c2;
    char *t = self + 48;
    f_05f5dc(&out, t, &k);
    int *hdr = *(int **)(t + 4); int *n = out.p;
    end.p = hdr;
    if (n != hdr) {
        int **slot = (int **)(*(char **)(self + 36) + n[5] * 4);
        if ((int)*slot == k) *slot = 0;
        c1.p = n;
        c2.p = n;
        SwgHeapFree(f_05cc58(n, hdr + 1, hdr + 2, hdr + 3));
        --*(int *)(t + 8);
    }
}

struct Sx { int w[4]; Sx(const Sx &o) { w[0] = o.w[0]; } };
struct Q2 {
 virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
 virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
 virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
 virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
 virtual Sx s20(void *); virtual void s21(); virtual void s22(); virtual int s23();
};
void f_06b0f0(void *, int, void *, int);
/* @implements 0x067cbc us f_067cbc
   WHAT IT DOES: calls virtual slot 20 of the object at +52 (with the object at +40, result into a local), virtual slot 23 of its second element, and passes the slot-9 result of the +44 object, the local and that value with the +40 object to f_06b0f0; returns an empty reference through SwgHandleInit. */
Ref f_067cbc(char *o) {
    void *v = *(void **)(o + 44);
    int s1 = ((int (*)(void *))((void **)*(void **)v)[9])(v);
    Q2 *a = **(Q2 ***)(o + 52);
    Sx sp = a->s20(*(void **)(o + 40));
    Q2 *d = ((Q2 **)*(void **)(o + 52))[2];
    int x = d->s23();
    f_06b0f0(*(void **)(o + 40), s1, &sp, x);
    return Ref(0);
}

void SwgStringRelease(void *);
void f_15fb94(int, int);
extern char D_1a4d14[];
struct Sd { int w[4]; ~Sd() { SwgStringRelease(this); } };
struct Q {
 virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
 virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
 virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
 virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
 virtual void s20(); virtual Sd s21();
};
/* @implements 0x068248 us f_068248
   WHAT IT DOES: obtains the output stream object from virtual slot 21 of the object at +52, stores the character at D_1a4d14 into its virtual base, passes the slot-9 result of the +44 object and the stream to f_15fb94, destroys the stream (SwgStringRelease) and returns an empty reference. */
Ref f_068248(char *o) {
    void *v = *(void **)(o + 44);
    int s1 = ((int (*)(void *))((void **)*(void **)v)[9])(v);
    Q *a = **(Q ***)(o + 52);
    {
        Sd sp = a->s21();
        int *vt = (int *)sp.w[0];
        *((char *)vt + vt[-3]) = D_1a4d14[0];
        f_15fb94(s1, sp.w[0]);
    }
    return Ref(0);
}

struct Pv { virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4(const void *); };
extern char D_1a2e9c[];
inline const void *sdstr(const Sd &s) {
    int *vt = (int *)s.w[0];
    *((char *)vt + vt[-3]) = D_1a4d14[0];
    return (const void *)s.w[0];
}
/* @implements 0x0674e8 us f_0674e8
   WHAT IT DOES: if the object at +228 of the one at +56 exists, calls its virtual slot 4 with a string: when the count at +48 is positive, the text of a stream obtained from virtual slot 21 of the +52 object (a character stored into its virtual base), otherwise the constant string D_1a2e9c; the temporary stream is destroyed afterwards; returns an empty reference. */
Ref f_0674e8(char *o) {
    Pv *p = *(Pv **)(*(char **)(o + 56) + 228);
    if (p) {
        p->s4(*(int *)(o + 48) > 0 ? sdstr((**(Q ***)(o + 52))->s21()) : (const void *)D_1a2e9c);
    }
    return Ref(0);
}

extern double D_1a4d30;
/* @implements 0x0675cc us f_0675cc
   WHAT IT DOES: with the slot-9 result of the +44 object: when the flag is zero returns a reference to a new double object holding the float at +140 times 100; otherwise stores the slot-24 value of the +52 object divided by 100 into the float at +140 and returns an empty reference. */
Ref f_0675cc(char *o, int flag) {
    char *s = (char *)vc9(o);
    if (flag == 0) {
        return Ref(new NumD(*(float *)(s + 140) * 100.0f));
    }
    *(float *)(s + 140) = (float)(vc(o) / D_1a4d30);
    return Ref(0);
}

struct T64 { float x; float pad[4]; float y; };
/* @implements 0x069538 us f_069538
   WHAT IT DOES: reads the two floats at +64 and +84 of the slot-9 object of the +44 object; with a zero flag returns a reference to a new double object holding the first, otherwise stores the slot-24 value of the +52 object as the first float, writes the second back and returns an empty reference. */
Ref f_069538(char *o, int flag) {
    char *s = (char *)vc9(o);
    T64 *t = (T64 *)(s + 64);
    float x = t->x;
    float y = t->y;
    if (flag == 0) return Ref(new NumD(x));
    t->x = (float)vc(o);
    t->y = y;
    return Ref(0);
}
/* @implements 0x0697b4 us f_0697b4
   WHAT IT DOES: as f_069538 with the roles of the two floats swapped: the second float (+84) is read or replaced by the slot-24 value and the first (+64) is written back unchanged. */
Ref f_0697b4(char *o, int flag) {
    char *s = (char *)vc9(o);
    T64 *t = (T64 *)(s + 64);
    float x = t->x;
    float y = t->y;
    if (flag == 0) return Ref(new NumD(y));
    t->y = (float)vc(o);
    t->x = x;
    return Ref(0);
}

float cosf(float);
float sinf(float);
/* @implements 0x06898c us f_06898c
   WHAT IT DOES: with a zero flag returns a reference to a new double object holding the angle float at +160 of the slot-9 object; otherwise stores the slot-24 value of the +52 object there, converts degrees to radians and writes the 2x2 rotation (cos, sin, -sin, cos) into the matrix floats at +64. */
Ref f_06898c(char *o, int flag) {
    char *s = (char *)vc9(o);
    if (flag == 0) return Ref(new NumD(*(float *)(s + 160)));
    float *m = (float *)(s + 64);
    float a = (float)vc(o);
    m[24] = a;
    float r = a * 3.1415927f / 180.0f;
    float c = cosf(r);
    float sn = sinf(r);
    m[5] = c;
    m[0] = c;
    m[1] = sn;
    m[4] = -sn;
    return Ref(0);
}

void SwgHandleReset(void *);
void f_0678b0(void *, void *, void *, void *, int, void *);
struct Hd {
    int a; int *rc;
    Hd(void *p) { SwgHandleInit(this, p); }
    Hd(const Hd &o) { a = o.a; rc = o.rc; if (rc) ++*rc; }
    ~Hd() { SwgHandleReset(this); }
};
/* @implements 0x067788 us f_067788
   WHAT IT DOES: builds two stream-like results from virtual slot 20 of the first and third elements of the +52 table (with the +40 object), takes the slot-23 value of its fifth element, makes a handle (a copy of the one at +24 of the table when the mode at +48 is 4, otherwise empty) and passes everything with the +40 and +44 objects to f_0678b0; destroys the handle and returns an empty reference. */
Ref f_067788(char *o) {
    void **tb = *(void ***)(o + 52);
    Q2 *a = (Q2 *)tb[0];
    Sx sp0 = a->s20(*(void **)(o + 40));
    Q2 *b = (Q2 *)((void **)*(void **)(o + 52))[2];
    Sx sp16 = b->s20(*(void **)(o + 40));
    Q2 *d = (Q2 *)((void **)*(void **)(o + 52))[4];
    int x = d->s23();
    {
        Hd h = (*(int *)(o + 48) == 4) ? Hd(*(Hd *)((char *)*(void **)(o + 52) + 24)) : Hd(0);
        f_0678b0(*(void **)(o + 40), *(void **)(o + 44), &sp0, &sp16, x, &h);
    }
    return Ref(0);
}

extern double D_1a4d68;
int __fixdfsi(double);
/* @implements 0x06ac38 us f_06ac38
   WHAT IT DOES: takes the slot-24 value of the +52 object, rounds it to an integer (floor, plus one when the fractional part is at least D_1a4d68) and returns a reference to a new integer object holding it. */
Ref f_06ac38(char *o) {
    double d = vc(o);
    double fl = f_11be14(d);
    int i = __fixdfsi(fl);
    if (!(d - fl < D_1a4d68)) return Ref(new NumI(i + 1));
    return Ref(new NumI(i));
}

void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void f_15f10c(void *, void *, int);
int f_15f11c(void *, void *);
void f_06b4a4(void *, void *, int, int, int);
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE");
extern char ASFunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE");
struct Ob48 {
    char b[48];
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    Ob48(char *o, int c, int d, int e) { f_06b4a4(this, *(void **)(o + 40), c, d, e); }
};
/* @draft 0x0698e4 us f_0698e4
   WHAT IT DOES: with a non-zero flag, runs a dynamic cast of the first element of the +52 table and passes the slot-9 object, the argument and the cast result's field +28 (or -1) to f_15f10c, returning an empty reference; with a zero flag, returns a reference to a new 48-byte object built by f_06b4a4 from the +40 object and the f_15f11c conversion of the argument. */
Ref f_0698e4(char *o, int flag, void *arg) {
    void *s = vc9(o);
    if (flag) {
        void *t = **(void ***)(o + 52);
        char *r;
        if (t && (r = (char *)__dynamic_cast(t, ASVariableTypeInfo, ASFunctionTypeInfo, 0))) f_15f10c(s, arg, *(int *)(r + 28));
        else f_15f10c(s, arg, -1);
        return Ref(0);
    }
    return Ref(new Ob48(o, f_15f11c(s, arg), 0, 0));
}

struct Rn { int color; Rn *parent; Rn *left; Rn *right; };
void RbTreeRotateLeft(Rn *, Rn **);
void RbTreeRotateRight(Rn *, Rn **);
/* @implements 0x066cdc us RbTreeRebalance
   WHAT IT DOES: red-black tree rebalance after an insert: colours the new node red, then repeatedly recolours or rotates (RbTreeRotateLeft left, RbTreeRotateRight right) while its parent is red, and finally colours the root black. */
void RbTreeRebalance(Rn *x, Rn **root) {
    x->color = 0;
    while (x != *root && x->parent->color == 0) {
        if (x->parent == x->parent->parent->left) {
            Rn *y = x->parent->parent->right;
            if (y && y->color == 0) {
                x->parent->color = 1;
                y->color = 1;
                x->parent->parent->color = 0;
                x = x->parent->parent;
            } else {
                if (x == x->parent->right) {
                    x = x->parent;
                    RbTreeRotateLeft(x, root);
                }
                x->parent->color = 1;
                x->parent->parent->color = 0;
                RbTreeRotateRight(x->parent->parent, root);
            }
        } else {
            Rn *y = x->parent->parent->left;
            if (y && y->color == 0) {
                x->parent->color = 1;
                y->color = 1;
                x->parent->parent->color = 0;
                x = x->parent->parent;
            } else {
                if (x == x->parent->left) {
                    x = x->parent;
                    RbTreeRotateRight(x, root);
                }
                x->parent->color = 1;
                x->parent->parent->color = 0;
                RbTreeRotateLeft(x->parent->parent, root);
            }
        }
    }
    (*root)->color = 1;
}

extern char ASSoundObjectTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectE");
inline int vc2i(char *obj) {
    void *a = ((void **)*(void **)(obj + 52))[2];
    return ((int (*)(void *))((void **)*(void **)a)[23])(a);
}
struct Pw {
    virtual void s0(); virtual void s1(); virtual void s2();
    virtual void s3(const void *, int, float);
};
/* @implements 0x067390 us f_067390
   WHAT IT DOES: when the object at +228 of the +56 object and the +44 object both exist and the +44 object dynamic-casts to the target class, obtains the text of a stream from its virtual slot 21 (a character stored into the stream's virtual base), reads an optional float (the slot-24 value when the count at +48 is positive) and an integer (1, or the slot-23 value when the count is at least 2), and passes text, integer and float to virtual slot 3 of the +228 object; destroys the stream and returns an empty reference. */
Ref f_067390(char *o) {
    Pw *p = *(Pw **)(*(char **)(o + 56) + 228);
    if (p && *(void **)(o + 44)) {
        char *r = (char *)__dynamic_cast(*(void **)(o + 44), ASVariableTypeInfo, ASSoundObjectTypeInfo, 0);
        if (r) {
            Sd sp = ((Q *)(r + 24))->s21();
            int *vt = (int *)sp.w[0];
            *((char *)vt + vt[-3]) = D_1a4d14[0];
            const void *str = (const void *)sp.w[0];
            float f = 0.0f;
            if (*(int *)(o + 48) > 0) f = (float)vc(o);
            int a = *(int *)(o + 48) < 2 ? 1 : vc2i(o);
            p->s3(str, a, f);
        }
    }
    return Ref(0);
}

inline int vc2323(char *obj) {
    void *a = **(void ***)(obj + 52);
    return ((int (*)(void *))((void **)*(void **)a)[23])(a);
}
inline int iabs(int v) { return v < 0 ? -v : v; }
/* @implements 0x069f28 us f_069f28
   WHAT IT DOES: absolute value of the number held by the +52 object: when its type code (virtual slot 6) is 6 returns a reference to a new double object holding the absolute value of the slot-24 value, otherwise to a new integer object holding the absolute value of the slot-23 value. */
Ref f_069f28(char *o) {
    void *a = **(void ***)(o + 52);
    if (((int (*)(void *))((void **)*(void **)a)[6])(a) == 6) {
        double d = vc(o);
        if (!(d < 0.0)) return Ref(new NumD(d));
        return Ref(new NumD(-d));
    }
    return Ref(new NumI(iabs(vc2323(o))));
}
}}

/* ---- swg4a ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment by worker swg4a. */
namespace swg4a {

extern "C" {
extern int D_241000, D_241008;
extern void *D_241004;
extern unsigned D_291680, D_291420, D_291410, D_291424, D_291744, D_291748, D_29166c, D_29174c, D_291668;
extern unsigned *D_291690;
void *f_153558(unsigned) __asm__("_Znaj");
int SwgHeapSizeClass(int);
void *memset(void *, int, unsigned);
int SwgMeasureText(void *, int);
void f_046de0a(void *, int, int, int, int, int, float, float, float, float) __asm__("SwgDrawTextCentred");
void f_0477b0a(void *, int, int, int, int, int, float, float, float, float) __asm__("SwgDrawText");
void SwgHeapFree(void *);
void f_15b670(void *);
#define VC(o, k) ((*(void (***)(void *))(o))[k](o))
void f_024aec(int);
void *AllocFrameData(unsigned) __asm__("_Z14AllocFrameDataj");
void f_118d04(int, int, int, int);
void GuDrawArray(int, int, int, int, void *);
void *memcpy(void *, const void *, unsigned);
void BeginCallList(void) throw();
void EndCallList(void) throw();
void f_045400(void *) throw();
void f_04559c(void *) throw();
int f_0216d8(void) throw();
void f_0216e8(int) throw();
int f_0e71d4(int, void *) throw();
int f_0e7114(int, void *) throw();
int f_045f8c(void *, void *, int, int) throw();


/* @draft 0x04c3c8 us SpriteGroupMove
   WHAT IT DOES: offsets the four corner points of entry a1 by (x,y) and stores the scaled min x and max x. 
   Remaining difference (38 -> 22 words, w78, from reading the entry pointer then advancing it): the min/max tail shared with 0x04c278, 0x04c3c8, 0x04ca04, 0x04c910: (1) combine applies the distributive law to (hi + 1.0f) * (1/64) because it sees the 1.0 operand as a constant, giving hi*c + c; retail keeps the add with 1.0 loaded from its pool, so in retail combine did not see a constant there (cause not found; `/ 64.0f` gives the same bytes); (2) retail keeps the loaded f[2] as lo (f2) and a copy for hi (f0); ours copies for lo. Starting hi as a copy of lo (`hi = lo`) matches the first part but gives lo f0 / hi f2 (22 -> 29), reverted. */
void SpriteGroupMove(char *s, int a1, float x, float y) {
    if (*(int *)(s + 32) < a1) return;
    char *e = *(char **)(s + 36);
    e += a1 * 172;
    float *f = (float *)e;
    for (int i = 0; i < 4; i++) {
        f[2 + 5 * i] = f[23 + i] + x;
        f[3 + 5 * i] = f[27 + i] + y;
    }
    float lo = f[2];
    if (f[7] < lo) lo = f[7];
    if (f[12] < lo) lo = f[12];
    if (f[17] < lo) lo = f[17];
    *(int *)(e + 80) = (int)(lo / 64.0f);
    float hi = f[2];
    if (hi < f[7]) hi = f[7];
    if (hi < f[12]) hi = f[12];
    if (hi < f[17]) hi = f[17];
    *(int *)(e + 84) = (int)((hi + 1.0f) / 64.0f);
}

/* @implements 0x04d548 us MovieDrawEntries
   WHAT IT DOES: runs the f_0216d8 bracketed pass over the entries of the 172-byte array, dispatching each by its flags to f_045f8c, f_0e7114 or f_0e71d4, then closes with f_0216e8. */
void MovieDrawEntries(char *s) {
    int loc[4];
    int v, i;
    unsigned char *e;
    BeginCallList();
    f_045400(loc);
    EndCallList();
    e = *(unsigned char **)(s + 36);
    v = f_0216d8();
    for (i = 0; i < *(int *)(s + 32); i++, e += 172) {
        if (e[136]) {
            v = f_045f8c(loc, e, *(int *)(s + 52), v);
        } else if (e[164] == 1) {
            v = f_0e7114(v, e);
        } else if (e[164] == 2) {
            v = f_0e71d4(v, e);
        }
    }
    f_0216e8(v);
    BeginCallList();
    f_04559c(loc);
    EndCallList();
}

/* @draft 0x04c278 us f_04c278
   WHAT IT DOES: shifts the four corner points of entry a1 so the first lands at (x,y), then stores the scaled min x at +80 and the scaled max x plus one at +84. 
   Remaining difference (40 -> 22 words, w78, from reading the entry pointer then advancing it): the min/max tail shared with 0x04c278, 0x04c3c8, 0x04ca04, 0x04c910: (1) combine applies the distributive law to (hi + 1.0f) * (1/64) because it sees the 1.0 operand as a constant, giving hi*c + c; retail keeps the add with 1.0 loaded from its pool, so in retail combine did not see a constant there (cause not found; `/ 64.0f` gives the same bytes); (2) retail keeps the loaded f[2] as lo (f2) and a copy for hi (f0); ours copies for lo. Starting hi as a copy of lo (`hi = lo`) matches the first part but gives lo f0 / hi f2 (22 -> 29), reverted. */
void f_04c278(char *s, int a1, float x, float y) {
    if (*(int *)(s + 32) >= a1) {
    char *e = *(char **)(s + 36);
    e += a1 * 172;
    float *f = (float *)e;
    x -= f[23]; y -= f[27];
    for (int i = 0; i < 4; i++) {
        f[2 + 5 * i] = f[23 + i] + x;
        f[3 + 5 * i] = f[27 + i] + y;
    }
    float lo = f[2];
    if (f[7] < lo) lo = f[7];
    if (f[12] < lo) lo = f[12];
    if (f[17] < lo) lo = f[17];
    *(int *)(e + 80) = (int)(lo / 64.0f);
    float hi = f[2];
    if (hi < f[7]) hi = f[7];
    if (hi < f[12]) hi = f[12];
    if (hi < f[17]) hi = f[17];
    *(int *)(e + 84) = (int)((hi + 1.0f) / 64.0f);
    }
}
/* @draft 0x04bf6c us SpriteGroupSetCorners
   WHAT IT DOES: loads the four corner points of entry a1 from the 16-byte records at a2 (floats plus truncated shorts), then stores the scaled min x at +80 and max x plus one at +84. 
   Remaining difference (56 -> 50 words, w78, from reading the entry pointer then advancing it): the min/max tail shared with 0x04c278, 0x04c3c8, 0x04ca04, 0x04c910: (1) combine applies the distributive law to (hi + 1.0f) * (1/64) because it sees the 1.0 operand as a constant, giving hi*c + c; retail keeps the add with 1.0 loaded from its pool, so in retail combine did not see a constant there (cause not found; `/ 64.0f` gives the same bytes); (2) retail keeps the loaded f[2] as lo (f2) and a copy for hi (f0); ours copies for lo. Starting hi as a copy of lo (`hi = lo`) matches the first part but gives lo f0 / hi f2 (22 -> 29), reverted. */
void SpriteGroupSetCorners(char *s, int a1, float *p) {
    if (*(int *)(s + 32) >= a1) {
    char *e = *(char **)(s + 36);
    e += a1 * 172;
    float *f = (float *)e;
    for (int i = 0; i < 4; i++) {
        ((short *)f)[10 * i] = (int)p[2];
        f[2 + 5 * i] = p[0];
        ((short *)f)[10 * i + 1] = (int)p[3];
        f[3 + 5 * i] = p[1];
        p += 4;
    }
    float lo = f[2];
    if (f[7] < lo) lo = f[7];
    if (f[12] < lo) lo = f[12];
    if (f[17] < lo) lo = f[17];
    *(int *)(e + 80) = (int)(lo * 1.0f);
    float hi = f[2];
    if (hi < f[7]) hi = f[7];
    if (hi < f[12]) hi = f[12];
    if (hi < f[17]) hi = f[17];
    *(int *)(e + 84) = (int)((hi + 1.0f) * 1.0f);
    }
}

/* @implements 0x045e58 us f_045e58
   WHAT IT DOES: when the cached value at offset 0 differs from the one at 124 of the descriptor a1, calls f_024aec and updates it; copies the 80-byte descriptor into a block from f_021b38 and, for each index from a1[80] up to a1[84], calls f_118d04 and GuDrawArray; returns 0. */
int f_045e58(int *s, char *a1) {
    if (*s != *(int *)(a1 + 124)) {
        f_024aec(*(int *)(a1 + 124));
        *s = *(int *)(a1 + 124);
    }
    void *t = AllocFrameData(80);
    __builtin_memcpy(t, a1, 80);
    int i = *(int *)(a1 + 80);
    if (i < *(int *)(a1 + 84)) {
        do {
            f_118d04(i << 6, 0, 64, 272);
            GuDrawArray(4, 0x80019e, 4, 0, t);
            i++;
        } while (i < *(int *)(a1 + 84));
    }
    return 0;
}

/* @draft 0x04c7b8 us f_04c7b8
   WHAT IT DOES: for the 172-byte entry a1, packs four float channels (scaled by 255 and converted to unsigned bytes) from the four arrays a2,a3,t0,t1 into one word per corner at offset 4 + 20*i.
   Remaining difference (11/86, w78): the colour as one expression gives retail's or chain (t2, t2, v1, v0); left is a rotation of three registers: retail i in t3, i*4 in a1, colour in t2; ours i in a1, i*4 in t2, colour in t3. global-alloc takes i*4 (pseudo 198, priority 2631) before i (194, 674) and gives it t2 although a1 is free in the loop; why a1 is passed over is not found. */
void f_04c7b8(char *s, int a1, float *r, float *g, float *b, float *a) {
    if (*(int *)(s + 32) >= a1) {
        unsigned *w = (unsigned *)(*(char **)(s + 36) + a1 * 172 + 4);
        for (int i = 0; i < 4; i++) {
            *w = (ChannelToByte(r[i]) & 0xff) | (ChannelToByte(g[i]) & 0xff) << 8 |
                 (ChannelToByte(b[i]) & 0xff) << 16 | ChannelToByte(a[i]) << 24;
            w += 5;
        }
    }
}

/* @draft 0x04b724 us f_04b724
   WHAT IT DOES: tears down the sub-objects owned by the object at s[0]: frees the entry at +236 (clearing its two fields, virtual destructor, SwgHeapFree) when s[12] is set, likewise the ones at +228 and +224 under s[8] and s[4], then destroys and frees the object itself, calls virtual slot 1 on the members at +232 and +220 and clears s[0]. */
void f_04b724(char *s) {
    char *p = *(char **)s;
    if (p) {
        char *a = *(char **)(p + 236);
        char *e = *(char **)(p + 220);
        char *c = *(char **)(p + 224);
        char *b = *(char **)(p + 228);
        if (a && *(int *)(s + 12)) {
            if (*(void **)(a + 8)) SwgHeapFree(*(void **)(a + 8));
            *(int *)(a + 8) = 0;
            if (*(void **)(a + 12)) SwgHeapFree(*(void **)(a + 12));
            *(int *)(a + 12) = 0;
            VC(a, 0);
            SwgHeapFree(a);
        }
        if (b && *(int *)(s + 8)) {
            VC(b, 0);
            SwgHeapFree(b);
        }
        if (c && *(int *)(s + 4)) {
            VC(c, 0);
            SwgHeapFree(c);
        }
        if (p) {
            f_15b670(p);
            SwgHeapFree(p);
        }
        void *d = *(void **)(p + 232);
        if (d) VC(d, 1);
        if (e) VC(e, 1);
        *(int *)s = 0;
    }
}

/* @draft 0x049e0c us f_049e0c
   WHAT IT DOES: positions and draws a text/glyph record: truncates the object's x and y at +48/+52, shifts x by the record's width (full for type 20, half for type 40) via SwgMeasureText, then draws through SwgDrawText (types 0/20/40) or SwgDrawTextCentred with the object's four colour floats at +64..+76 scaled by the record's four bytes over 255.
   Remaining difference (83/112, w78): retail keeps the truncated y in callee-saved $f20 across the SwgMeasureText call (mfc1 a2,$f20 at each draw call; frame 48), ours copies it to a GPR at once. regclass: y (pseudo 187) costs GR 4000, FP 4464 here, set by the frequencies of its two call-site uses. Written as a switch, y goes to $f20 and the frame is 48 as in retail, but the switch is lowered to a slti tree, while retail tests ==0, ==20, ==40 in a line (an if-chain); so the if-chain's branch probabilities differ from retail's by something not yet found. */
void f_049e0c(char *s, unsigned char *r, int a2, char *o) {
    int x = (int)*(float *)(o + 48);
    int y = (int)*(float *)(o + 52);
    unsigned t = *(unsigned short *)(r + 6);
    if (t == 0) {
        goto A;
    } else if (t == 20) {
        x -= SwgMeasureText(*(void **)(s + 24), *(int *)r);
        goto A;
    } else if (t == 40) {
        x -= SwgMeasureText(*(void **)(s + 24), *(int *)r) / 2;
        goto A;
    }
    f_046de0a(*(void **)(s + 24), x, y, *(int *)r, 480, *(int *)(s + 20),
              *(float *)(o + 64) * ((float)r[20] / 255.0f), *(float *)(o + 68) * ((float)r[21] / 255.0f),
              *(float *)(o + 72) * ((float)r[22] / 255.0f), *(float *)(o + 76) * ((float)r[23] / 255.0f));
    return;
A:
    f_0477b0a(*(void **)(s + 24), x, y, *(int *)r, 480, *(int *)(s + 20),
              *(float *)(o + 64) * ((float)r[20] / 255.0f), *(float *)(o + 68) * ((float)r[21] / 255.0f),
              *(float *)(o + 72) * ((float)r[22] / 255.0f), *(float *)(o + 76) * ((float)r[23] / 255.0f));
}

/* @draft 0x0451b4 us SwgHeapInit
   WHAT IT DOES: one-time init of the SWG player's heap: returns 1 when D_241000 is already set; otherwise allocates the a0-byte arena (f_153558), sets up the 10-bucket free-list table (memset), computes the aligned remaining size and publishes the arena globals, sets D_241000 and returns 0. */
int SwgHeapInit(unsigned a0) {
    if (D_241000) return 1;
    void *p = f_153558(a0);
    D_241004 = p;
    D_291680 = (unsigned)p;
    D_291424 = 10;
    D_291420 = a0;
    D_291744 = SwgHeapSizeClass(16) - 1;
    unsigned n = D_291424 << 2;
    D_291690 = (unsigned *)D_291680;
    memset((void *)D_291680, 0, n);
    unsigned e = (D_291680 + n + 15) & ~15u;
    unsigned r = D_291420 - (e - D_291680);
    D_291668 = r;
    D_241008 = a0;
    D_241000 = 1;
    D_29166c = r;
    D_291748 = e;
    D_29174c = 0;
    D_291410 = 0;
    return 0;
}

}
}

/* ---- swg4d ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 3 worker swg4d (rest_d2) */
namespace swg4d {
extern "C" {
struct Tmp16 { int w[4]; ~Tmp16() {} };
struct It2 {
    void **p;
    void *&operator*() { return *p; }
    It2 &operator++() { ++p; return *this; }
    bool operator!=(const It2 &o) const { return p != o.p; }
};
void *SwgObjectNew(unsigned n);
void SwgObjectDelete(void *);
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void ASSObject_base_dtor(void *) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void SwgHeapFree(void *);
void f_04ee68(void *, void *);
void f_05e4a8(void *, void *);
extern char ASStringVtable[];
extern char ASPropertyHandlerVtable[];
extern char ASMovieClipVtable[];
}
struct Base0 { void *vt; int z; unsigned char b; int w0, w1, w2, w3; ~Base0() { SwgVariableBase_base_dtor(this); } };
struct Obj0 : Base0 {
    int s;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    Obj0(Obj0 *o) {
        z = 0;
        vt = ASStringVtable;
        b = ((Base0*)o)->b; w0 = o->w0; w1 = o->w1; w2 = o->w2; w3 = o->w3;
        f_05e4a8(&s, &o->s);
    }
};
extern "C" {
/* @implements 0x0642c0 us f_0642c0
   WHAT IT DOES: clones an object: allocates 32 bytes, copies the byte and four words and the string member.
   HOW: the four words are named fields (not an array), so the loads from the source are not ordered behind the stores into the clone and all five load first, as retail does.
   WAITS: no
   entry: a0 = source; exit: v0 = the clone */
void *f_0642c0(Obj0 *o) { return new Obj0(o); }
}

struct Node1 { Node1*l; Node1*p; Node1*r; Node1*q; };
struct Lst1 { int pad; Node1 *head; int size;
 void clear(){
  if (size) {
    f_04ee68(this, head->p);
    size=0;
    head->r = head;
    head->p = 0;
    head->q = head;
  } }
 ~Lst1(){ Node1 *h = head; SwgHeapFree(h);} };
struct BaseT { void *vt; int w[5]; ~BaseT() { ASSObject_base_dtor(this); } };
struct Tr1 : BaseT { Lst1 m; ~Tr1() { vt = ASPropertyHandlerVtable; m.clear(); } };
void f_05f4a0(void *);
void f_0655dc(void *, void *);
struct Lst2 { int pad; Node1 *head; int size;
 void clear(){
  if (size) {
    f_0655dc(this, head->p);
    size=0;
    head->r = head;
    head->p = 0;
    head->q = head;
  } }
 ~Lst2(){ Node1 *h = head; SwgHeapFree(h);} };
struct M32 { int w[4]; ~M32() { f_05f4a0(this); } };
struct Tr2 : BaseT { int pad2[2]; M32 m32; Lst2 m; ~Tr2() { vt = ASMovieClipVtable; m.clear(); } };
extern "C" {
/* @implements 0x06646c us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE10KeyHandlerD1Ev
   WHAT IT DOES: destructor of a tree container: empties the tree and frees its header node. */
void ASKeyHandler_dtor(Tr1 *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE10KeyHandlerD1Ev");
void ASKeyHandler_dtor(Tr1 *o) { o->~Tr1(); }
/* @implements 0x0667a4 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11MathHandlerD1Ev
   WHAT IT DOES: destructor of a tree container (twin of ASKeyHandler_dtor): empties the tree and frees its header node. */
void ASMathHandler_dtor(Tr1 *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11MathHandlerD1Ev");
void ASMathHandler_dtor(Tr1 *o) { o->~Tr1(); }
/* @implements 0x066510 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE10KeyHandlerD0Ev
   WHAT IT DOES: deleting destructor of the tree container: runs the destructor, then frees the object with SwgObjectDelete. */
void ASKeyHandler_deleting_dtor(Tr1 *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE10KeyHandlerD0Ev");
void ASKeyHandler_deleting_dtor(Tr1 *o) { o->~Tr1(); SwgObjectDelete(o); }
/* @implements 0x066848 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11MathHandlerD0Ev
   WHAT IT DOES: deleting destructor of the tree container (twin of ASKeyHandler_deleting_dtor). */
void ASMathHandler_deleting_dtor(Tr1 *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11MathHandlerD0Ev");
void ASMathHandler_deleting_dtor(Tr1 *o) { o->~Tr1(); SwgObjectDelete(o); }
/* @implements 0x063638 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipD0Ev
   WHAT IT DOES: deleting destructor of a tree container with an extra member at +32: empties the tree at +48, frees its header, destroys the member and base, then frees the object with SwgObjectDelete. */
void ASMovieClip_deleting_dtor(Tr2 *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipD0Ev");
void ASMovieClip_deleting_dtor(Tr2 *o) { o->~Tr2(); SwgObjectDelete(o); }
inline bool lt4d(unsigned a, unsigned b) { return a < b; }
char *f_066f5c(void *, void *);
void RbTreeRebalance(void *, void *);
/* @implements 0x065348 us RbTreeInsertNode
   WHAT IT DOES: tree insert helper: creates a node for the key with f_066f5c, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *RbTreeInsertNode(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || lt4d(*(unsigned *)key, *(unsigned *)(y + 16))) {
        z = f_066f5c(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = f_066f5c(t, key);
        *(char **)(y + 12) = z;
        if (y == *(char **)(*(char **)(t + 4) + 12))
            *(char **)(*(char **)(t + 4) + 12) = z;
    }
    *(char **)(z + 4) = y;
    *(char **)(z + 8) = 0;
    *(char **)(z + 12) = 0;
    RbTreeRebalance(z, *(char **)(t + 4) + 4);
    *(int *)(t + 8) += 1;
    *(char **)out = z;
    return out;
}
char *f_066fe0(void *, void *);
char *f_066f04(void *, void *);
char *f_066e1c(void *, void *);
int TaggedIteratorLess(void *, void *);
/* @implements 0x0654a0 us f_0654a0
   WHAT IT DOES: tree insert helper (twin of RbTreeInsertNode): creates a node for the key with f_066fe0, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *f_0654a0(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || lt4d(*(unsigned *)key, *(unsigned *)(y + 16))) {
        z = f_066fe0(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = f_066fe0(t, key);
        *(char **)(y + 12) = z;
        if (y == *(char **)(*(char **)(t + 4) + 12))
            *(char **)(*(char **)(t + 4) + 12) = z;
    }
    *(char **)(z + 4) = y;
    *(char **)(z + 8) = 0;
    *(char **)(z + 12) = 0;
    RbTreeRebalance(z, *(char **)(t + 4) + 4);
    *(int *)(t + 8) += 1;
    *(char **)out = z;
    return out;
}
/* @implements 0x06523c us f_06523c
   WHAT IT DOES: tree insert helper (twin of RbTreeInsertNode): creates a node for the key with f_066f04, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *f_06523c(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || (TaggedIteratorLess(key, y + 16) & 0xff)) {
        z = f_066f04(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = f_066f04(t, key);
        *(char **)(y + 12) = z;
        if (y == *(char **)(*(char **)(t + 4) + 12))
            *(char **)(*(char **)(t + 4) + 12) = z;
    }
    *(char **)(z + 4) = y;
    *(char **)(z + 8) = 0;
    *(char **)(z + 12) = 0;
    RbTreeRebalance(z, *(char **)(t + 4) + 4);
    *(int *)(t + 8) += 1;
    *(char **)out = z;
    return out;
}
/* @implements 0x064d8c us f_064d8c
   WHAT IT DOES: tree insert helper (twin of RbTreeInsertNode): creates a node for the key with f_066e1c, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *f_064d8c(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || (TaggedIteratorLess(key, y + 16) & 0xff)) {
        z = f_066e1c(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = f_066e1c(t, key);
        *(char **)(y + 12) = z;
        if (y == *(char **)(*(char **)(t + 4) + 12))
            *(char **)(*(char **)(t + 4) + 12) = z;
    }
    *(char **)(z + 4) = y;
    *(char **)(z + 8) = 0;
    *(char **)(z + 12) = 0;
    RbTreeRebalance(z, *(char **)(t + 4) + 4);
    *(int *)(t + 8) += 1;
    *(char **)out = z;
    return out;
}
int memcmp(const void *, const void *, unsigned);
char *f_066e94(void *, void *);
inline const unsigned &min4d(const unsigned &a, const unsigned &b) { return b < a ? b : a; }
struct Sp4d { char *p; };
inline int cmp4d(Sp4d &ka, Sp4d &kb) {
    char *ap = ka.p;
    unsigned a = *(unsigned *)(ap - 12);
    unsigned b = *(unsigned *)(kb.p - 12);
    int r = memcmp(ap, kb.p, min4d(a, b));
    if (!r) r = a - b;
    return r;
}
/* @draft 0x0650fc us f_0650fc
   WHAT IT DOES: tree insert helper (twin of RbTreeInsertNode): creates a node for the key with f_066e94, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *f_0650fc(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || (cmp4d(*(Sp4d *)key, *(Sp4d *)(y + 16)) < 0)) {
        z = f_066e94(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = f_066e94(t, key);
        *(char **)(y + 12) = z;
        if (y == *(char **)(*(char **)(t + 4) + 12))
            *(char **)(*(char **)(t + 4) + 12) = z;
    }
    *(char **)(z + 4) = y;
    *(char **)(z + 8) = 0;
    *(char **)(z + 12) = 0;
    RbTreeRebalance(z, *(char **)(t + 4) + 4);
    *(int *)(t + 8) += 1;
    *(char **)out = z;
    return out;
}
void RbTreeIteratorDecrement(void *);
struct NodeIt4 { char *n; int pad[3]; };

/* @implements 0x0617f4 us RbTreeInsertUnique
   WHAT IT DOES: unique insert into the tree: walks down comparing the key, finds the insertion parent, checks the predecessor for an equal key and either inserts through RbTreeInsertNode (returning the node and 1) or returns the existing node and 0.
   HOW: the libstdc++ insert_unique shape with the node insert written at both of its call sites (cross-jumped later), which changes the register counts the allocator sees: x then y get s0 and s1, out s2, key s3.
   WAITS: no
   entry: a0 = result pair, a1 = tree owner, a2 = key; exit: v0 = a0 */
struct InsRes4 { char *it; unsigned char ok; };
InsRes4 *RbTreeInsertUnique(InsRes4 *out, char *t, unsigned *key) {
    char *x;
    char *y = *(char **)(t + 4);
    x = *(char **)(y + 4);
    int comp = 1;
    while (x) {
        y = x;
        comp = lt4d(*key, *(unsigned *)(x + 16));
        x = comp ? *(char **)(x + 8) : *(char **)(x + 12);
    }
    NodeIt4 j;
    NodeIt4 lm;
    NodeIt4 r;
    j.n = y;
    if (comp) {
        lm.n = *(char **)(*(char **)(t + 4) + 8);
        if (j.n == lm.n) {
            RbTreeInsertNode((int *)&r, t, x, y, key);
            out->ok = 1;
            out->it = r.n;
            return out;
        }
        RbTreeIteratorDecrement(&j);
    }
    if (lt4d(*(unsigned *)(j.n + 16), *key)) {
        RbTreeInsertNode((int *)&r, t, x, y, key);
        out->ok = 1;
        out->it = r.n;
        return out;
    }
    out->ok = 0;
    out->it = j.n;
    return out;
}
/* @implements 0x061910 us f_061910
   WHAT IT DOES: unique insert into the tree (twin of RbTreeInsertUnique, inserting through f_0654a0): finds the insertion parent, checks the predecessor for an equal key and either inserts (returning the node and 1) or returns the existing node and 0.
   HOW: the libstdc++ insert_unique shape with the node insert written at both of its call sites (cross-jumped later), which changes the register counts the allocator sees: x then y get s0 and s1, out s2, key s3.
   WAITS: no
   entry: a0 = result pair, a1 = tree owner, a2 = key; exit: v0 = a0 */
InsRes4 *f_061910(InsRes4 *out, char *t, unsigned *key) {
    char *x;
    char *y = *(char **)(t + 4);
    x = *(char **)(y + 4);
    int comp = 1;
    while (x) {
        y = x;
        comp = lt4d(*key, *(unsigned *)(x + 16));
        x = comp ? *(char **)(x + 8) : *(char **)(x + 12);
    }
    NodeIt4 j;
    NodeIt4 lm;
    NodeIt4 r;
    j.n = y;
    if (comp) {
        lm.n = *(char **)(*(char **)(t + 4) + 8);
        if (j.n == lm.n) {
            f_0654a0((int *)&r, t, x, y, key);
            out->ok = 1;
            out->it = r.n;
            return out;
        }
        RbTreeIteratorDecrement(&j);
    }
    if (lt4d(*(unsigned *)(j.n + 16), *key)) {
        f_0654a0((int *)&r, t, x, y, key);
        out->ok = 1;
        out->it = r.n;
        return out;
    }
    out->ok = 0;
    out->it = j.n;
    return out;
}
struct E44 { void **vt; int w1, w2, w3, w4, w5, w6, w7, w8, w9, w10; };
struct P44 { E44 *p; };
/* @draft 0x060d18 us f_060d18
   WHAT IT DOES: vector erase of the range [first,last) of 44-byte elements: moves the tail down over it field by field, runs the virtual destructor (slot 0) of the vacated tail elements and shrinks the end pointer; returns first. */
E44 *f_060d18(char *v, E44 *first, E44 *last) {
    int n = *(E44 **)(v + 8) - last;
    E44 *d = first;
    E44 *s = last;
    for (; n > 0; --n) {
        d->w1 = s->w1; d->w2 = s->w2; d->w3 = s->w3; d->w4 = s->w4;
        d->w7 = s->w7; d->w8 = s->w8; d->w9 = s->w9; d->w10 = s->w10;
        d->w6 = s->w6; d->w5 = s->w5;
        ++d; ++s;
    }
    P44 b, e;
    b.p = d;
    e.p = d;
    E44 *end = *(E44 **)(v + 8);
    if (b.p != end) {
        do {
            void *o = e.p;
            (*(void (**)(void *))*e.p->vt)(o);
            ++e.p;
        } while (e.p != end);
    }
    *(E44 **)(v + 8) = end - (last - first);
    return first;
}
}
}

/* ---- swg4c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 3, worker swg4c */
namespace swg4c {
extern "C" {

void f_15f12c(void *, int);
void SwgHeapFree(void *);
struct Tmp16 { int w[4]; ~Tmp16() {} };

struct Lsn { virtual void a0(); virtual void a1(); virtual void a2(); virtual void a3(); virtual void a4(); virtual void a5(); virtual void a6(void *); };
struct Own { virtual void v0(); virtual void v1(); };
struct Cfg { char pad[40]; unsigned fl; };
struct Cf0 { int p0, p1, p2; Cfg *cfg; char pad[216]; Lsn *lsn; };
struct Par { int p0; Cf0 *c; };
struct Obj { virtual void v0(); int p[3]; Own *own; char pad[312]; int x; };

/* @draft 0x05a258 us f_05a258
   WHAT IT DOES: calls f_15f12c(obj,1), invokes the object's first virtual slot, then if a flag in the owner's config is set and the object has a field at 332 notifies the owner's listener through virtual slot 6, releases the object kept at +16 through its slot 1 and finishes with SwgHeapFree. */
void f_05a258(Par *self, Obj *o) {
    Tmp16 t;
    f_15f12c(o, 1);
    Own *k = o->own;
    o->v0();
    if ((self->c->cfg->fl & 1) && o->x) self->c->lsn->a6(o);
    if (k) k->v1();
    SwgHeapFree(o);
}

void *SwgHeapAlloc(unsigned);
void *memmove(void *, const void *, unsigned);
void f_1312d4(const char *);
extern char D_1a3074[];

/* @draft 0x05b780 us f_05b780
   WHAT IT DOES: vector reserve: throws when n exceeds the maximum size; when the capacity is below n allocates a new block, memmoves the old elements, frees the old block and sets begin, end and capacity. 
   Remaining difference (55 of 56 words, 224 vs 216 bytes): typed as int* with the old block read into a local (inline free call, arithmetic shift) it is two words from retail's size; ours hoists the throw call's argument (lui/addiu of D_1a3074) and the n*4 shift into the entry block (interblock motion out of the unlikely arm) and loads the begin pointer before the capacity, where retail keeps both out of the entry block and loads the capacity first. Not found why retail's arm is not speculated. */
void f_05b780(char *v, unsigned n) {
    if (n > 0x3fffffff) f_1312d4(D_1a3074);
    int *b = *(int **)(v + 4);
    int *cap = *(int **)(v + 12);
    if ((unsigned)(cap - b) < n) {
        int *e = *(int **)(v + 8);
        int *nb = (int *)SwgHeapAlloc(n * 4);
        int cnt = (char *)e - (char *)b;
        memmove(nb, b, cnt);
        int *old = *(int **)(v + 4);
        if (old) SwgHeapFree(old);
        *(int **)(v + 12) = nb + n;
        *(int **)(v + 8) = nb + (cnt >> 2);
        *(int **)(v + 4) = nb;
    }
}

int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
void SwgHeapFreeNoThrow(void *s, void *tag);
char *f_05e404(unsigned *, void *, unsigned);
extern char D_1a309c[];
struct G2 { int w[4]; ~G2() {} };

/* @implements 0x05c7dc us f_05c7dc
   WHAT IT DOES: string reserve: returns when the rep already has enough capacity and is unshared; otherwise throws on a size above the maximum, clones the rep to the larger capacity with f_05e404, drops the old rep's reference under interrupt suspend (freeing it when it hits zero) and installs the new data pointer. */
void f_05c7dc(char **self, unsigned n) {
    unsigned *rep = (unsigned *)(*self - 12);
    if (!(rep[1] < n) && (int)rep[2] <= 0) return;
    if (n > 0x3ffffffc) f_1312d4(D_1a309c);
    unsigned *r0 = (unsigned *)(*self - 12);
    unsigned len = r0[0];
    if (n < len) n = len;
    G2 g;
    char *nd = f_05e404(r0, &g, n - len);
    char *s0 = *self;
    char *s2 = s0 - 12;
    int intr = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int s1 = *c;
    *c += -1;
    sceKernelCpuResumeIntr(intr);
    if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    *self = nd;
}

/* The rep's reference-count bump (libstdc++'s _M_refcopy), a throw() function inlined into the
   assignment: its two interrupt calls sit in an exception-spec region, whose __cxa_call_unexpected
   call is itself covered by the caller's allocator cleanup (retail's second landing pad). */
static inline char *f_05fadc_refcopy(char *s0) throw() {
    int st = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int o = *c; (void)o;
    *c += 1;
    sceKernelCpuResumeIntr(st);
    return s0;
}

/* @implements 0x05fadc us f_05fadc
   WHAT IT DOES: string assignment: when the two handles differ, takes a copy of the source (sharing its rep by bumping the count under interrupt suspend, or cloning an unshareable one with f_05e404), drops the old rep's reference (freeing it at zero) and installs the new data pointer; returns the destination. */
char **f_05fadc(char **self, char **a) {
    char *s0 = *a;
    char *rp = s0 - 12;
    if (*self - 12 != rp) {
        char *r;
        G2 g; G2 g1;
        if (*(int *)(rp + 8) < 0) {
            r = f_05e404((unsigned *)rp, &g, 0);
        } else {
            r = f_05fadc_refcopy(s0);
        }
        char *d0 = *self;
        char *d2 = d0 - 12;
        int intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(d0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(d2, &g);
        *self = r;
    }
    return self;
}

char *f_061be0(unsigned, char *, char *);

struct Vec { int pad; int *b, *e, *c; };

/* @draft 0x05b858 us f_05b858
   WHAT IT DOES: vector assignment: when the source differs, either allocates a new block of the source's size via f_061be0 and frees the old one, or memmoves the source elements over the existing storage (the head over the used part and the tail past the end); sets the end pointer and returns this. */
Vec *f_05b858(Vec *self, Vec *x) {
    if (x != self) {
        unsigned n = x->e - x->b;
        if ((unsigned)(self->c - self->b) < n) {
            int *nb = (int *)f_061be0(n, (char *)x->b, (char *)x->e);
            if (self->b) SwgHeapFree(self->b);
            self->b = nb;
            self->c = nb + n;
        } else {
            unsigned sz = self->e - self->b;
            if (sz < n) {
                memmove(self->b, x->b, sz * 4);
                memmove(self->e, x->b + (self->e - self->b), (x->e - x->b - (self->e - self->b)) * 4);
            } else {
                memmove(self->b, x->b, (x->e - x->b) * 4);
            }
        }
        self->e = self->b + n;
    }
    return self;
}

struct Str {
    char *p;
    Str() {}
    ~Str() {
        G2 g;
        char *s0 = p;
        char *s2 = s0 - 12;
        int intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    }
};
unsigned strlen(const char *);
extern char D_291400[];
void f_061a08(Str *, unsigned, unsigned, const char *, unsigned);
void f_05c8d0(Str *, Str *);

/* @draft 0x05a44c us f_05a44c
   WHAT IT DOES: string concatenation of a C string and a string: starts the result as a shared empty rep (bumping its count under interrupt suspend), reserves the combined length, copies the C string in with f_061a08 and appends the second string with f_05c8d0. */
Str f_05a44c(const char *s, Str &b) throw() {
    unsigned n = strlen(s);
    Str r;
    {
        char *e = D_291400;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(e + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        r.p = e + 12;
    }
    f_05c7dc(&r.p, n + *(unsigned *)(b.p - 12));
    f_061a08(&r, *(unsigned *)(r.p - 12), 0, s, n);
    f_05c8d0(&r, &b);
    return r;
}

int TaggedIteratorLess(void *, void *);
void RbTreeIteratorDecrement(char **);
void f_064d8c(int *, char *, char *, char *, void *);
struct InsRes { int a, b; };
InsRes *f_061528(InsRes *, char *, void *);

/* @draft 0x05e068 us f_05e068
   WHAT IT DOES: ordered-tree unique insert with a position hint: when the hint is the leftmost node or the end, or the key falls between the hint's predecessor and the hint, inserts there with f_064d8c; otherwise falls back to the plain unique insert f_061528 and stores its iterator in *out. */
struct Slot16c05e068 { char *p; int pad[3]; };
struct Res16c05e068 : InsRes { int pad[2]; };
int *f_05e068(int *out, char *t, char **pos, void *key) {
    Res16c05e068 r;
    Slot16c05e068 before;
    char *hd = *(char **)(t + 4);
    if (*pos == *(char **)(hd + 8)) {
        if (*(int *)(t + 8) != 0 && TaggedIteratorLess(key, *pos + 16) & 0xff) {
            f_064d8c(out, t, *pos, *pos, key);
            return out;
        }
    } else if (*pos == hd) {
        if (TaggedIteratorLess(*(char **)(*pos + 12) + 16, key) & 0xff) {
            f_064d8c(out, t, 0, *(char **)(*(char **)(t + 4) + 12), key);
            return out;
        }
    } else {
        before.p = *pos;
        RbTreeIteratorDecrement(&before.p);
        if ((TaggedIteratorLess(before.p + 16, key) & 0xff) && (TaggedIteratorLess(key, *pos + 16) & 0xff)) {
            if (*(int *)(before.p + 12) == 0) f_064d8c(out, t, 0, before.p, key);
            else f_064d8c(out, t, *pos, *pos, key);
            return out;
        }
    }
    f_061528(&r, t, key);
    *out = r.a;
    return out;
}

void f_06523c(int *, char *, char *, char *, void *);
InsRes *f_0616fc(InsRes *, char *, void *);

/* @draft 0x05e834 us f_05e834
   WHAT IT DOES: ordered-tree unique insert with a position hint: when the hint is the leftmost node or the end, or the key falls between the hint's predecessor and the hint, inserts there with f_06523c; otherwise falls back to the plain unique insert f_0616fc and stores its iterator in *out. */
int *f_05e834(int *out, char *t, char **pos, void *key) {
    char *hd = *(char **)(t + 4);
    if (*pos == *(char **)(hd + 8)) {
        if (*(int *)(t + 8) != 0 && TaggedIteratorLess(key, *pos + 16) & 0xff) {
            f_06523c(out, t, *pos, *pos, key);
            return out;
        }
    } else if (*pos == hd) {
        if (TaggedIteratorLess(*(char **)(*pos + 12) + 16, key) & 0xff) {
            f_06523c(out, t, 0, *(char **)(*(char **)(t + 4) + 12), key);
            return out;
        }
    } else {
        char *before = *pos;
        RbTreeIteratorDecrement(&before);
        if ((TaggedIteratorLess(before + 16, key) & 0xff) && (TaggedIteratorLess(key, *pos + 16) & 0xff)) {
            if (*(int *)(before + 12) == 0) f_06523c(out, t, 0, before, key);
            else f_06523c(out, t, *pos, *pos, key);
            return out;
        }
    }
    InsRes r;
    f_0616fc(&r, t, key);
    *out = r.a;
    return out;
}
}
}

/* ---- swg5a ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment by worker swg5a. */
namespace swg5a {

struct Cn { int a, b; float x, y; int c; };
struct Gp { unsigned a, b, c, d; };
struct Msg { int t; char c; };
extern "C" {
extern Gp g_padReader;
extern char g_pad;
void f_04325c(void *);
void f_04316c(void *);
int f_04311c(void *);
void f_04afc8(int *);
int f_04320c(void *);
void f_15bbac(void *, void *);
void *AllocFrameData(unsigned) __asm__("_Z14AllocFrameDataj");
void GuDrawArray(int, int, int, int, void *);
void f_046620(void *, int);
void f_0455e8(void *, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, float, float, float, float);
void f_0455cc(void *);
void GuEnable(int);
void f_11839c(int);
void GuDisable(int);
void f_0454d4(void *);
void f_1181c0(unsigned);
/* A PSP GU vertex of type 0x80019c (GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D). The
   frame-data block is byte aligned, so every word goes out as four byte stores. */
struct ColorVertex { unsigned color; unsigned x, y, z; } __attribute__((packed));

/* @draft 0x04ca04 us f_04ca04
   WHAT IT DOES: builds the four corner points of entry a1 from its source rectangle interpolated by (sx,sy), offsets them by (dx,dy), and stores the scaled min x at +80 and max x plus one at +84. */
void f_04ca04(char *s, int a1, float sx, float sy, float dx, float dy) {
    if (*(int *)(s + 32) >= a1) {
    char *e = *(char **)(s + 36) + a1 * 172;
    float *f = (float *)e;
    Cn *c = (Cn *)e;
    float x0 = f[23];
    f[12] = f[25];
    f[8] = f[28];
    float y0 = f[27];
    float x1 = x0 + (f[24] - x0) * sx;
    float y1 = y0 + (f[29] - y0) * sy;
    c[0].x = x0;
    c[3].x = x1;
    c[3].y = y1;
    c[1].x = x1;
    c[0].y = y0;
    c[2].y = y1;
    for (int i = 0; i < 4; i++) {
        c[i].x += dx;
        c[i].y += dy;
    }
    float lo = f[2];
    if (f[7] < lo) lo = f[7];
    if (f[12] < lo) lo = f[12];
    if (f[17] < lo) lo = f[17];
    *(int *)(e + 80) = (int)(lo / 64.0f);
    float hi = f[2];
    if (hi < f[7]) hi = f[7];
    if (hi < f[12]) hi = f[12];
    if (hi < f[17]) hi = f[17];
    *(int *)(e + 84) = (int)((hi + 1.0f) / 64.0f);
    }
}

/* @implements 0x04c668 us f_04c668
   WHAT IT DOES: converts the four floats (r,g,b,a) times 255 to unsigned bytes, packs them into one 32-bit color and stores it into the five vertex color slots of entry a1.
   HOW: the entry pointer is read then advanced in two statements (retail's lw a0,36(a0)); the five
   stores are written 88, 64, 44, 24, 4: sched1 issues the source-last store (the one that kills
   the value) first, giving retail's 4, 88, 64, 44, 24 (handbook rule 48).
   WAITS: no.
   entry: s (count at +32, entries at +36), a1 index, r, g, b, a; exit: entry +4, +24, +44, +64, +88. */
void f_04c668(char *s, int a1, float r, float g, float b, float a) {
    if (*(int *)(s + 32) >= a1) {
    char *e = *(char **)(s + 36);
    e += a1 * 172;
    unsigned c = ChannelToByte(r) & 0xff;
    c |= (ChannelToByte(g) & 0xff) << 8;
    c |= (ChannelToByte(b) & 0xff) << 16;
    unsigned v = c | ChannelToByte(a) << 24;
    *(unsigned *)(e + 88) = v;
    *(unsigned *)(e + 64) = v;
    *(unsigned *)(e + 44) = v;
    *(unsigned *)(e + 24) = v;
    *(unsigned *)(e + 4) = v;
    }
}

/* @implements 0x0459d0 us DrawColorStrip
   WHAT IT DOES: draws a 2D quad as a four-vertex triangle strip with a colour per vertex.
   HOW: takes a four-vertex block from the frame data, copies each vertex's x, y, z words and packs
   its colour from four 0..1 float channels (r, g, b, a times 255, one byte each), then submits it
   with GuDrawArray (triangle strip, colour 8888, float positions, 2D).
   WAITS: no.
   entry: a0 unused; x, y, z: four position words each; r, g, b, a: four channel floats each; ret.
   exit: returns ret. Called by 0x04d3d8, which packs its float arguments into the arrays. */
int DrawColorStrip(int a0, unsigned *x, unsigned *y, unsigned *z, float *r, float *g, float *b, float *a, int ret) {
    ColorVertex *verts = (ColorVertex *)AllocFrameData(4 * sizeof(ColorVertex));
    for (int i = 0; i < 4; i++) {
        verts[i].x = x[i];
        verts[i].y = y[i];
        verts[i].z = z[i];
        verts[i].color = (ChannelToByte(r[i]) & 0xff) | (ChannelToByte(g[i]) & 0xff) << 8 |
                         (ChannelToByte(b[i]) & 0xff) << 16 | ChannelToByte(a[i]) << 24;
    }
    GuDrawArray(4, 0x80019c, 4, 0, verts);
    return ret;
}

/* @implements 0x045c14 us DrawColorLines
   WHAT IT DOES: draws a 2D line between two vertices with a colour per vertex.
   HOW: as DrawColorStrip with two vertices, submitted as GU lines (primitive 1).
   WAITS: no.
   entry: a0 unused; x, y, z: two position words each; r, g, b, a: two channel floats each; ret.
   exit: returns ret. Called by 0x04d4c4. */
int DrawColorLines(int a0, unsigned *x, unsigned *y, unsigned *z, float *r, float *g, float *b, float *a, int ret) {
    ColorVertex *verts = (ColorVertex *)AllocFrameData(2 * sizeof(ColorVertex));
    for (int i = 0; i < 2; i++) {
        verts[i].x = x[i];
        verts[i].y = y[i];
        verts[i].z = z[i];
        verts[i].color = (ChannelToByte(r[i]) & 0xff) | (ChannelToByte(g[i]) & 0xff) << 8 |
                         (ChannelToByte(b[i]) & 0xff) << 16 | ChannelToByte(a[i]) << 24;
    }
    GuDrawArray(1, 0x80019c, 2, 0, verts);
    return ret;
}

/* @draft 0x04afc8 us f_04afc8
   WHAT IT DOES: reads the pad state words and the stick axis, then sends one direction/command key code (w, x, a, d, e, c, s, f) through f_15bbac to the target held in a0 according to the held direction bits, followed by q, z, r and v for the button bits 0x1, 0x8, 0x100 and 0x200. */
void f_04afc8(int *p) {
    Msg m;
    unsigned s1 = g_padReader.d;
    unsigned s5 = g_padReader.a;
    unsigned s3 = g_padReader.c;
    void *s4 = (void *)*p;
    f_04325c(&g_pad);
    int s2 = f_04320c(&g_pad);
    int v1 = s2;
#define SEND(ch) { m.t = 5; m.c = (ch); f_15bbac(s4, &m); }
    if (s1 & 0x10) goto W;
    if (s1 & 0x40) goto X;
    if (s2 > 0) goto W;
    if (s2 < 0) goto X;
    if (s1 & 0x80) { SEND(97) goto T; }
    if (s1 & 0x20) { SEND(100) goto T; }
    if (v1 < 0) { SEND(97) goto T; }
    if (v1 > 0) { SEND(100) goto T; }
    if ((s3 & 0x1000) && !(s5 & 0xe000)) SEND(101)
    else if ((s3 & 0x4000) && !(s5 & 0xb000)) SEND(99)
    else if ((s3 & 0x8000) && !(s5 & 0x7000)) SEND(115)
    else if ((s3 & 0x2000) && !(s5 & 0xd000)) SEND(102)
    goto T;
W:  SEND(119) goto T;
X:  SEND(120)
T:
    if (s3 & 0x1) SEND(113)
    if (s3 & 0x8) SEND(122)
    if (s3 & 0x100) SEND(114)
    if (s3 & 0x200) SEND(118)
#undef SEND
}

/* @draft 0x04ad54 us f_04ad54
   WHAT IT DOES: if the byte at +24 is set defers to f_04afc8; otherwise reads the pad state word and the stick axis and sends one direction/command key code (w, x, a, d, e, c, s, f) through f_15bbac to the target held in a0 according to the held direction bits, followed by q, z, r and v for the button bits 0x1, 0x8, 0x100 and 0x200. */
void f_04ad54(char *p) {
    if (p[24]) { f_04afc8((int *)p); return; }
    Msg m;
        unsigned s5 = g_padReader.a;
    unsigned s3 = g_padReader.c;
    void *s4 = (void *)*(int *)p;
    f_04316c(&g_pad);
    int s2 = f_04311c(&g_pad);
    int v1 = s2;
#define SEND(ch) { m.t = 5; m.c = (ch); f_15bbac(s4, &m); }
    if (s3 & 0x10) goto W;
    if (s3 & 0x40) goto X;
    if (s2 > 0) goto W;
    if (s2 < 0) goto X;
    if (s3 & 0x80) { SEND(97) goto T; }
    if (s3 & 0x20) { SEND(100) goto T; }
    if (v1 < 0) { SEND(97) goto T; }
    if (v1 > 0) { SEND(100) goto T; }
    if ((s3 & 0x1000) && !(s5 & 0xe000)) SEND(101)
    else if ((s3 & 0x4000) && !(s5 & 0xb000)) SEND(99)
    else if ((s3 & 0x8000) && !(s5 & 0x7000)) SEND(115)
    else if ((s3 & 0x2000) && !(s5 & 0xd000)) SEND(102)
    goto T;
W:  SEND(119) goto T;
X:  SEND(120)
T:
    if (s3 & 0x1) SEND(113)
    if (s3 & 0x8) SEND(122)
    if (s3 & 0x100) SEND(114)
    if (s3 & 0x200) SEND(118)
#undef SEND
}

/* @implements 0x049b90 us f_049b90
   WHAT IT DOES: looks up the sprite record of the index at a1+12, scales its width and height by the 2x2 matrix and translation in a2 to get four corner points (with texture coordinates 0..w, 0..h), re-selects the record's palette byte when it changed, and submits the quad through f_0455e8 (its four color floats are its last parameters: they go to $f12..$f15 either way, but argument order sets the load order, and retail loads the integer arguments before $f12..$f14) unless mode (a2+96) is 2; in mode 1 with the +80 field equal to 1 it instead runs the f_0455cc bracket and the virtual call at slot 7 of the object at +28. */
void f_049b90(char *s2, char *s3, char *s1) {
    char *a1 = *(char **)(s2 + 4);
    char *rec = *(char **)(a1 + 40) + *(int *)(s3 + 12) * 12;
    float m0 = *(float *)(s1 + 0), m1 = *(float *)(s1 + 4);
    float m4 = *(float *)(s1 + 16), m5 = *(float *)(s1 + 20);
    float tx = *(float *)(s1 + 48), ty = *(float *)(s1 + 52);
    int w = *(short *)(rec + 4), h = *(short *)(rec + 6);
    float fw = (float)w, fh = (float)h;
    int X[4], Y[4], U[4], V[4];
    X[0] = (int)tx;
    Y[0] = (int)ty;
    X[1] = (int)(fw * m0 + tx);
    Y[1] = (int)(fw * m1 + ty);
    X[2] = (int)(fw * m0 + fh * m4 + tx);
    Y[2] = (int)(fw * m1 + fh * m5 + ty);
    X[3] = (int)(fh * m4 + tx);
    Y[3] = (int)(fh * m5 + ty);
    U[0] = 0; V[0] = 0; U[1] = w; V[1] = 0; U[2] = w; V[2] = h; U[3] = 0; V[3] = h;
    int pal = ((signed char *)rec)[8];
    int *tab = *(int **)(a1 + 240);
    if (*(int *)(s2 + 8) != pal) {
        *(int *)(s2 + 8) = pal;
        f_046620(s2 + 12, pal);
    }
    int mode = *(int *)(s1 + 96);
    if (mode == 2) return;
    if (mode == 1 && (int)*(float *)(s1 + 80) == 1) {
        if (*(int *)(s2 + 28)) {
            void *o = s2 + 12;
            f_0455cc(o);
            GuEnable(10);
            GuEnable(1);
            f_11839c(0);
            void **obj = *(void ***)(s2 + 28);
            ((void (*)(void *, int))((void **)*obj)[7])(obj, (int)*(float *)(s1 + 84));
            GuDisable(10);
            GuDisable(1);
            f_0454d4(o);
        }
        return;
    }
    f_0455e8(s2 + 12,
             X[0], Y[0], -1, U[0], V[0],
             X[1], Y[1], -1, U[1], V[1],
             X[2], Y[2], -1, U[2], V[2],
             X[3], Y[3], -1, U[3], V[3],
             tab[*(int *)(s3 + 12)],
             *(float *)(s1 + 64), *(float *)(s1 + 68), *(float *)(s1 + 72), *(float *)(s1 + 76));
}

}
}

/* ---- swg4b ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg4b: untagged functions of the SWG player (rest_b2). */
namespace swg4b {
extern "C" {
void *__dynamic_cast(void*,void*,void*,int) __asm__("__dynamic_cast"); void RbTreeIteratorIncrement(void*); extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASSObjectTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectE");
void f_05dd24(void*,void*,void*); void f_05e264(void*,int);
void *SwgHeapAlloc(unsigned); void SwgHandleReset(void*); void HandleListInsert(void*,void*,void*,void*);
void HandleListErase(void*,void*,void*); void f_05dd24(void*,void*,void*); void f_05e264(void*,int); void f_05dbf4(void*,void*,void*); void f_05dddc(void*,void*,void*);
extern char ASBooleanVtable[]; extern char ASIntegerVtable[];
struct Em { ~Em(){} };
struct H { int *o; int *cnt; ~H(){ SwgHandleReset(this);} };
struct PP { void *p; ~PP(){} };
struct Pair { PP p; int *cnt; Pair(void *o){ p.p=o; cnt=0; if(o){ cnt=(int*)SwgHeapAlloc(4); *cnt=1; } } ~Pair(){ SwgHandleReset(this);} };
struct ObB {
  void *vt; int x; char c;
  static void *operator new(unsigned n){ unsigned *p=(unsigned*)SwgHeapAlloc(n+4); *p=n+4; return p+1; }
  static void operator delete(void*) {}
  ObB(int v){ Em e; vt = ASBooleanVtable; x = 0; c = v; }
};
struct ObI {
  void *vt; int x; int c;
  static void *operator new(unsigned n){ unsigned *p=(unsigned*)SwgHeapAlloc(n+4); *p=n+4; return p+1; }
  static void operator delete(void*) {}
  ObI(int v){ Em e; vt = ASIntegerVtable; x = 0; c = v; }
};
extern char ASFloatVtable[];
struct ObD {
  void *vt; int x; double c;
  static void *operator new(unsigned n){ unsigned *p=(unsigned*)SwgHeapAlloc(n+4); *p=n+4; return p+1; }
  static void operator delete(void*) {}
  ObD(double v){ Em e; vt = ASFloatVtable; x = 0; c = v; }
};
struct R { int *a; int *c; ~R(){ SwgHandleReset(this);} };
struct It { int *p; It(){} It(const It&o){p=o.p;} };

/* @implements 0x055220 us f_055220
   WHAT IT DOES: copies the counted handle found two links down the chain at +328 (bumping its refcount), calls HandleListErase with that chain, then calls virtual slot 22 on the handle's object and returns the result.
   The last scratch-slot store is a plain (non-volatile) store written before b, so sched2 puts it last and dbr can move it into the call's delay slot. */
int f_055220(char *p) {
  H h; volatile int t[4]; int out[4]; int b;
  char *q = p + 328;
  int a = *(int*)(q+4);
  t[0]=a; __asm__ volatile("":::"memory");
  int *v = *(int**)(a+4);
  int *c=(int*)v[3]; h.o=(int*)v[2]; h.cnt=c; t[0]=(int)v; if(c) ++*c;
  t[0]=a;
  int w=*(int*)(a+4);
  *(int*)&t[0]=w; b=w;
  HandleListErase(out,q,&b);
  void **vt=*(void***)h.o;
  return ((int(*)(void*))vt[22])(h.o);
}

static inline bool is2(int x){ return x == 2; }

struct Em2 { ~Em2(){} };
extern int D_1a2be8[5]; extern const char *D_1a2c08[5];
unsigned slen(const char*) __asm__("strlen");
struct E { int a, b, c, d; };
struct A5 { int v[5]; };
struct B5 { const char *v[5]; };
/* @draft 0x04f35c us f_04f35c
   WHAT IT DOES: looks up a key in the map: returns a copy (refcount bumped) of the found handle, or a null handle when absent.
   Remaining difference: stack slot of the end iterator and prologue order (18 of 51 words). Retail has no landing pad; declaring f_05dbf4/f_05dddc throw() removes ours (and the sp+48 store) but then sched1 does interblock motion (sched-rgn treats only functions with EH handlers as non-regular) and hoists the f_05dddc arg setup and t+8 above the first branch: 40/51, 184 vs 204, reverted. Retail neither has a pad nor hoisted: the cause is elsewhere. */
R *f_04f35c(R *out, char *t, void *k) {
  R r;
  f_05dbf4(&r, t, k);
  if (r.a) { out->a = r.a; out->c = r.c; if (r.c) ++*r.c; return out; }
  char *s = t + 8;
  It b;
  f_05dddc(&b, s, k);
  It e0; e0.p = *(int**)(s+4); It e(e0);
  if (b.p == e0.p) { out->a = 0; out->c = 0; return out; }
  out->c = (int*)b.p[9]; out->a = (int*)b.p[8];
  if (out->c) ++*out->c;
  return out;
}

/* @draft 0x04f874 us f_04f874
   WHAT IT DOES: looks up the list for a class tag in the argument object through __dynamic_cast and calls virtual slot 14 of this object for each element, passing the element key and a copy (refcount bumped) of its handle, destroying the copy afterwards.
   Remaining difference: retail rebuilds the iterator address each pass and has a trailing landing pad (47 of 53 words). */
void f_04f874(char *self, void *obj) {
  if (!obj) return;
  char *r = (char*)__dynamic_cast(obj, ASVariableTypeInfo, ASSObjectTypeInfo, 0);
  if (!r) return;
  int *s0 = *(int**)(r+12);
  It it; it.p = (int*)s0[2];
  while (it.p != s0) {
    int *n = it.p;
    R h; h.a = (int*)n[8]; h.c = (int*)n[9]; if (h.c) ++*h.c;
    void **vt = *(void***)self;
    ((void(*)(void*,void*,R*))vt[14])(self, n+4, &h);
    RbTreeIteratorIncrement(&it);
  }
}

/* @draft 0x04e74c us f_04e74c
   WHAT IT DOES: copies two five-entry tables from rodata (values and name strings), stores the argument at +60, allocates a 100-byte block (size header 100) kept at +56 and fills five 16-byte records {value, 2, strlen(name) or 0, index}, then a sixth record {0, 1, 0, 0}.
   Remaining difference: retail keeps a second 16-byte temporary below the record temporary (frame 128 vs 112), the trailing landing pad is missing (91 of 93 words). */
void f_04e74c(char *self, int arg) {
  A5 a = *(A5*)D_1a2be8; B5 b = *(B5*)D_1a2c08;
  *(int*)(self+60) = arg;
  unsigned *p = (unsigned*)SwgHeapAlloc(100);
  *p = 100;
  E *blk = (E*)(p+1);
  *(E**)(self+56) = blk;
  E t; int i = 0;
  do {
    Em2 em; int x = a.v[i]; const char *s = b.v[i];
    int len = s ? slen(s) : 0;
    t.a = x; t.b = 2; t.c = len; t.d = i;
    blk[i] = t;
    i++;
  } while (i < 5);
  t.b = 1; t.c = 0; t.d = 0;
  blk[5].a = 0; blk[5].b = t.b; blk[5].c = t.c; blk[5].d = t.d;
}

}
}

/* ---- swg5d ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 3 worker swg5d (rest_d3) */
namespace swg5d {
extern "C" {
struct Tmp16 { int w[4]; ~Tmp16() {} };
struct G2 { int w[4]; ~G2() {} };
struct It2 {
    void **p;
    void *&operator*() { return *p; }
    It2 &operator++() { ++p; return *this; }
    bool operator!=(const It2 &o) const { return p != o.p; }
};
void *memcpy(void *, const void *, unsigned);
char *f_065060(unsigned, void *) throw();
extern "C" void memcpy_v(void *, const void *, unsigned) throw() __asm__("memcpy");
void f_1310e8(const char *);
extern char D_1a3234[];
extern char D_291400[];
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
void *SwgObjectNew(unsigned n);
void SwgObjectDelete(void *);
void SwgHandleInit(void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleReset(void *);
void SwgHeapFree(void *);
/* @implements 0x061cc8 us f_061cc8
   WHAT IT DOES: builds a string rep from a char range [b,e): for an empty range shares the static empty rep (bumping its count under interrupt suspend); otherwise throws on a null begin, allocates a rep, copies the characters, stores the length and terminates it.
   f_065060 is declared throw() here: its call then no longer ends a block, so n, r and d are block-local and local-alloc gives retail's registers (35 -> 6 words).
   memcpy is called through memcpy_v, a void alias: a value-returning call keeps v0 busy so the d+n temp took v1; with v0 for the temp the return pseudo conflicts with v0 and takes s0, giving retail's shared `move v0,s0` return. */
char *f_061cc8(char *b, char *e, void *a, int x) throw() {
    Tmp16 t;
    if (b == e) {
        char *rp = D_291400;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(rp + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        return rp + 12;
    }
    if (!b) f_1310e8(D_1a3234);
    unsigned n = e - b;
    char *r = f_065060(n, a);
    char *d = r + 12;
    memcpy_v(d, b, n);
    *(unsigned *)r = n;
    d[n] = 0;
    return d;
}
/* @implements 0x061620 us f_061620
   WHAT IT DOES: twin of f_061cc8: builds a string rep from a char range [b,e): for an empty range shares the static empty rep (bumping its count under interrupt suspend); otherwise throws on a null begin, allocates a rep, copies the characters, stores the length and terminates it.
   f_065060 is declared throw() here: its call then no longer ends a block, so n, r and d are block-local and local-alloc gives retail's registers (35 -> 6 words).
   memcpy is called through memcpy_v, a void alias: a value-returning call keeps v0 busy so the d+n temp took v1; with v0 for the temp the return pseudo conflicts with v0 and takes s0, giving retail's shared `move v0,s0` return. */
char *f_061620(char *b, char *e, void *a, int x) throw() {
    Tmp16 t;
    if (b == e) {
        char *rp = D_291400;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(rp + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        return rp + 12;
    }
    if (!b) f_1310e8(D_1a3234);
    unsigned n = e - b;
    char *r = f_065060(n, a);
    char *d = r + 12;
    memcpy_v(d, b, n);
    *(unsigned *)r = n;
    d[n] = 0;
    return d;
}
void f_04e930(void *, void *);
void RbTreeIteratorIncrement(void *);
char *f_05cc58(void *, void *, void *, void *);
struct It4 { int *p; int pad[3]; It4() {} It4(const It4 &o) { p = o.p; } It4 operator++(int) { It4 t(*this); RbTreeIteratorIncrement(this); return t; } };
/* @draft 0x064f10 us f_064f10
   WHAT IT DOES: tree range erase: when the range is the whole tree it empties it (f_04e930 and the header reset); otherwise it unlinks each node in [first,last) with f_05cc58, destroys its value (SwgHandleReset), frees it (SwgHeapFree) and decrements the count.
   Remaining difference (30 of 64 words, 256 vs 248 bytes): the structure is retail's (begin and end iterator objects on the stack, clear out of line, the loop test duplicated at its bottom), but ours loads *last once before the two entry branches and fills the delay slot of the first compare's target with it (a `j L; lw` trampoline), where retail reloads *last at the loop label with a direct branch. Written as a guarded do-while it is 264 bytes. */
static inline bool SwgIterEq(const It4 &a, const It4 &b) { return a.p == b.p; }
static inline void SwgIterNext(It4 &a) { RbTreeIteratorIncrement(&a); }
static inline void SwgTreeClear064f10(char *t) {
    if (*(int *)(t + 8) != 0) {
        f_04e930(t, *(char **)(*(char **)(t + 4) + 4));
        *(int *)(t + 8) = 0;
        *(char **)(*(char **)(t + 4) + 8) = *(char **)(t + 4);
        *(char **)(*(char **)(t + 4) + 4) = 0;
        *(char **)(*(char **)(t + 4) + 12) = *(char **)(t + 4);
    }
}
void f_064f10(char *t, It4 *first, It4 *last) {
    char *hdr = *(char **)(t + 4);
    It4 b; b.p = *(int **)(hdr + 8);
    It4 e; e.p = (int *)hdr;
    if (SwgIterEq(*first, b) && SwgIterEq(*last, e)) {
        SwgTreeClear064f10(t);
    } else {
        while (!SwgIterEq(*first, *last)) {
            It4 c = *first;
            SwgIterNext(*first);
            char *hh = *(char **)(t + 4);
            char *n = f_05cc58(c.p, hh + 4, hh + 8, hh + 12);
            SwgHandleReset(n + 32);
            SwgHeapFree(n);
            *(int *)(t + 8) -= 1;
        }
    }
}
struct E { const char *name; int a, b, c; E() {} };
extern char D_291418[];
extern E D_291900[];
extern char D_1a3388[], D_1a3390[], D_1a339c[], D_1a33a8[], D_1a33b0[], D_1a33bc[], D_1a33c4[];
static inline void ini(E *p, int a, int b, int c) { p->a = a; p->b = b; p->c = c; }
/* @draft 0x065c80 us f_065c80
   WHAT IT DOES: one-time initialisation (guarded by the byte at D_291418) of the 8-entry table at D_291900 (name string, kind and three integers per entry: attachSound, getPan, getVolume, setPan, setVolume, start, stop and a terminator); returns the table.
   Remaining difference: store scheduling and pointer CSE of the entries */
E *f_065c80(void) {
    if (!D_291418[0]) {
        ini(D_291900 + 0, 2, 1, 0);
        ini(D_291900 + 1, 2, 0, 1);
        ini(D_291900 + 2, 2, 0, 2);
        ini(D_291900 + 3, 2, 1, 3);
        ini(D_291900 + 4, 2, 1, 4);
        ini(D_291900 + 5, 2, -1, 5);
        ini(D_291900 + 6, 2, -2, 6);
        ini(D_291900 + 7, 1, 0, 0);
        D_291900[0].name = D_1a3390;
        D_291900[1].name = D_1a3388;
        D_291900[2].name = D_1a339c;
        D_291900[3].name = D_1a33a8;
        D_291900[4].name = D_1a33b0;
        D_291900[5].name = D_1a33bc;
        D_291900[6].name = D_1a33c4;
        D_291900[7].name = 0;
        D_291418[0] = 1;
    }
    return D_291900;
}
void f_1312d4(const char *);
void f_131378(const char *);
extern char D_1a3260[];
char **f_062050(char **, char *, char *, char *, char *);
char **f_062108(char **, char *, char *, char *, char *, int);
inline bool lt5(unsigned a, unsigned b) { return a < b; }
/* @implements 0x061a08 us f_061a08
   WHAT IT DOES: basic_string::replace(pos, n1, s, n2): throws out_of_range when pos exceeds the length and length_error when the result would be too long, clamps n1 to the tail, then calls the safe replace (f_062050) when the string is shared or the source lies outside it, else the overlapping replace (f_062108). */
char **f_061a08(char **self, unsigned pos, unsigned n1, char *s, unsigned n2) {
    unsigned size = *(unsigned *)(*self - 12);
    if (pos > size) f_131378(D_1a3260);
    unsigned rem = size - pos;
    if (!(n1 < rem)) n1 = rem;
    if (0x3ffffffc - n2 < size - n1) f_1312d4(D_1a3260);
    char *d = *self;
    if (*(int *)(d - 4) > 0 || lt5((unsigned)s, (unsigned)d) || lt5((unsigned)(d + size), (unsigned)s))
        goto safe;
    return f_062108(self, d + pos, d + pos + n1, s, s + n2, 0);
safe:
    return f_062050(self, d + pos, d + pos + n1, s, s + n2);
}
int memcmp(const void *, const void *, unsigned) throw();
void SwgStringRelease(void *);
char *f_15c098(int, int, int);
struct S { char *p; int pad[3]; S() {} S(const S &o) { p = o.p; } ~S() { SwgStringRelease(this); } };
void f_05a3e8(S *, char *, void *);
void f_05e4a8(S *, int);
typedef void (*VF)(S *, void *);
typedef S (*VFR)(void *);
inline const unsigned &mn(const unsigned &a, const unsigned &b) { if (b < a) return b; return a; }
inline bool eqsa(S &s1, S &s2) {
    const char *d1 = s1.p;
    unsigned la = *(unsigned *)(d1 - 12);
    unsigned lb = *(unsigned *)(s2.p - 12);
    int r = memcmp(d1, s2.p, mn(la, lb));
    if (!r) r = la - lb;
    return r == 0;
}
inline bool eqs2a(S &s1, S &s2) {
    const char *d2 = s2.p;
    unsigned la = *(unsigned *)(s1.p - 12);
    unsigned lb = *(unsigned *)(d2 - 12);
    int r = memcmp(s1.p, d2, mn(la, lb));
    if (!r) r = la - lb;
    return r == 0;
}
/* @draft 0x0646c0 us f_0646c0
   WHAT IT DOES: compares a string with the name string of the argument object (virtual call at +84): builds the left string from the member at +16 (a literal copy when it is -1, else a lookup through f_15c098/f_05a3e8) or takes the string member at +28 when the flag byte at +8 is set, then compares them with memcmp and the length difference; returns whether they are equal.
   Remaining difference: stack slot of the length pair and one landing pad arrangement (24/94 words) */
bool f_0646c0(unsigned char *self, int *other) {
    bool res;
    S t1;
    if (self[8]) {
        (*(VF *)(*other + 84))(&t1, other);
        res = eqs2a(*(S *)((char *)self + 28), t1);
    } else {
        int k = *(int *)((char *)self + 16);
        if (k == -1) f_05e4a8(&t1, *(int *)((char *)self + 24));
        else {
            Tmp16 g;
            f_05a3e8(&t1, f_15c098(*(int *)(*(int *)((char *)self + 12) + 4), 7, k), &g);
        }
        S t2 = (*(VFR *)(*other + 84))(other);
        res = eqsa(t1, t2);
    }
    return res;
}
inline bool eqsb(S &s1, S &s2) {
    const char *d1 = s1.p;
    unsigned la = *(unsigned *)(d1 - 12);
    unsigned lb = *(unsigned *)(s2.p - 12);
    int r = memcmp(d1, s2.p, mn(la, lb));
    if (!r) r = la - lb;
    return r < 0;
}
inline bool eqs2b(S &s1, S &s2) {
    const char *d2 = s2.p;
    unsigned la = *(unsigned *)(s1.p - 12);
    unsigned lb = *(unsigned *)(d2 - 12);
    int r = memcmp(s1.p, d2, mn(la, lb));
    if (!r) r = la - lb;
    return r < 0;
}
/* @draft 0x064838 us f_064838
   WHAT IT DOES: compares a string with the name string of the argument object (virtual call at +84): builds the left string from the member at +16 (a literal copy when it is -1, else a lookup through f_15c098/f_05a3e8) or takes the string member at +28 when the flag byte at +8 is set, then compares them with memcmp and the length difference; returns whether the left is less than the right.
   Remaining difference: stack slot of the length pair and one landing pad arrangement (24/94 words) */
bool f_064838(unsigned char *self, int *other) {
    bool res;
    S t1;
    if (self[8]) {
        (*(VF *)(*other + 84))(&t1, other);
        res = eqs2b(*(S *)((char *)self + 28), t1);
    } else {
        int k = *(int *)((char *)self + 16);
        if (k == -1) f_05e4a8(&t1, *(int *)((char *)self + 24));
        else {
            Tmp16 g;
            f_05a3e8(&t1, f_15c098(*(int *)(*(int *)((char *)self + 12) + 4), 7, k), &g);
        }
        S t2 = (*(VFR *)(*other + 84))(other);
        res = eqsb(t1, t2);
    }
    return res;
}
inline bool eqsc(S &s1, S &s2) {
    const char *d1 = s1.p;
    unsigned la = *(unsigned *)(d1 - 12);
    unsigned lb = *(unsigned *)(s2.p - 12);
    int r = memcmp(d1, s2.p, mn(la, lb));
    if (!r) r = la - lb;
    return r > 0;
}
inline bool eqs2c(S &s1, S &s2) {
    const char *d2 = s2.p;
    unsigned la = *(unsigned *)(s1.p - 12);
    unsigned lb = *(unsigned *)(d2 - 12);
    int r = memcmp(s1.p, d2, mn(la, lb));
    if (!r) r = la - lb;
    return r > 0;
}
/* @draft 0x0649b0 us f_0649b0
   WHAT IT DOES: compares a string with the name string of the argument object (virtual call at +84): builds the left string from the member at +16 (a literal copy when it is -1, else a lookup through f_15c098/f_05a3e8) or takes the string member at +28 when the flag byte at +8 is set, then compares them with memcmp and the length difference; returns whether the left is greater than the right.
   Remaining difference: stack slot of the length pair and one landing pad arrangement (24/94 words) */
bool f_0649b0(unsigned char *self, int *other) {
    bool res;
    S t1;
    if (self[8]) {
        (*(VF *)(*other + 84))(&t1, other);
        res = eqs2c(*(S *)((char *)self + 28), t1);
    } else {
        int k = *(int *)((char *)self + 16);
        if (k == -1) f_05e4a8(&t1, *(int *)((char *)self + 24));
        else {
            Tmp16 g;
            f_05a3e8(&t1, f_15c098(*(int *)(*(int *)((char *)self + 12) + 4), 7, k), &g);
        }
        S t2 = (*(VFR *)(*other + 84))(other);
        res = eqsc(t1, t2);
    }
    return res;
}
}
}

/* ---- swg6a ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg6a: untagged functions of the SWG player (big_e, big_a). */

namespace swg6a {
extern "C" {
void *SwgHeapAlloc(unsigned n);
void *SwgObjectNew(unsigned n);
void SwgHandleInit(void *self, void *a1);
void SwgObjectDelete(void *);
void SwgHandleReset(void *);
void *f_15c098(void *, int, int);
int f_15c07c(void *, int, int);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void f_15fb50(void *, int);
void *f_15faf0(void *, int);
void *f_15fa60(void *, void *);
void f_05f374(void *, void *, int);
char *f_05f0b8(void *, void *);
void f_05f524(void *, void *, void *);
void SwgHandleAssign(void *, void *);
void f_05f6a8(void *, unsigned, void *);
void f_05f954(void *, void *, void *);
void f_05f998(void *, void *, void *, void *);
void f_05f5dc(void *, void *, void *);
void f_06b050(void *, int);
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE"), D_1a4d14[];
}

struct Ref { int a, b; Ref(void *p); ~Ref() {} };
inline Ref::Ref(void *p) { SwgHandleInit(this, p); }
struct It4 { int *p; It4() {} It4(const It4 &o) { p = o.p; } };
struct Pr { int k, v; };
struct Hd { int a, b; ~Hd() { SwgHandleReset(this); } };
struct Obj64 {
    char pad[64];
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    Obj64(void *x) { f_05f374(this, x, 1); }
};

extern "C" {
/* @draft 0x0678b0 us f_0678b0
   WHAT IT DOES: registers a new child object for the slot index (taken modulo 16384) under the player: reads the character id from the stream argument, resolves it through the player, finds the object of the given type, creates a node and a 64-byte holder for it, appends the node to the player's list at +348 with the given 16-byte record, passes the handle to two virtual calls, stores the node in the object's slot vector (growing it) and records the slot index in the object's map at +48.    Remaining difference: stack-slot layout of the locals (X lives at 112 instead of 176), register assignment of s5/s6, and the delay-slot scheduling of the slot-vector lookup. */
void f_0678b0(char *self, char *obj, int *strm, int *rec, int idx, int *flag)
{
    int s2 = idx;
    if (idx >= 16384) s2 = idx - 16384;
    int ch;
    void *pl = *(void **)(self + 4);
    if (strm[1] == -1) {
        int *sb = (int *)strm[3];
        *(char *)((char *)sb + *(int *)(*(int *)sb - 12)) = D_1a4d14[0];
        ch = *sb;
    } else {
        ch = (int)f_15c098((void *)((int *)strm[0])[1], 7, strm[1]);
    }
    int s0 = f_15c07c(pl, 4, ch);
    if (s0 == -1) return;
    if (!obj) return;
    char *s1 = (char *)__dynamic_cast(obj, ASVariableTypeInfo, ASMovieClipTypeInfo, 0);
    if (!s1) return;
    char *s5 = s1 + 32;
    void *s4 = ((void *(**)(void *))*(void **)s1)[9](s1);
    void *a0 = 0;
    if (s2 < (unsigned)((*(int *)(s5 + 8) - *(int *)(s5 + 4)) >> 2))
        a0 = ((void **)*(void **)(s1 + 36))[s2];
    if (a0) f_15fb50(a0, 0);
    void *X = f_15faf0(s4, s0);
    Obj64 *o = new Obj64(X);
    Ref r(o);
    *(int *)((char *)X + 332) = r.a;
    {
        Hd h;
        h.a = *(int *)(self + 372);
        h.b = *(int *)(self + 376);
        if (h.b) ++*(int *)h.b;
        ((void (**)(void *, void *, void *))*(void **)r.a)[14]((void *)r.a, self + 152, &h);
    }
    if (*flag) ((void (**)(void *, int))*(void **)r.a)[17]((void *)r.a, *flag);
    char *s3 = f_05f0b8(self + 348, &X);
    int rec2[4] = {rec[0], rec[1], rec[2], rec[3]};
    {
        Hd h;
        h.a = r.a; h.b = r.b;
        if (h.b) ++*(int *)h.b;
        int out[6];
        f_05f524(out, rec2, &h);
        *(int *)s3 = out[0]; *(int *)(s3 + 12) = out[3];
        *(int *)(s3 + 4) = out[1]; *(int *)(s3 + 8) = out[2];
        SwgHandleAssign(s3 + 16, out + 4);
    }
    {
        Hd h;
        h.a = r.a; h.b = r.b;
        if (h.b) ++*(int *)h.b;
        ((void (**)(void *, void *, void *))*(void **)s1)[14](s1, rec, &h);
    }
    void *k = X;
    if (!(s2 < (unsigned)((*(int *)(s5 + 8) - *(int *)(s5 + 4)) >> 2))) {
        int z = 0;
        f_05f6a8(s5, s2 + 1, &z);
    }
    *(void **)(*(char **)(s1 + 36) + s2 * 4) = k;
    char *m = s1 + 48;
    int *it;
    f_05f954(&it, m, &k);
    int *hd = *(int **)(m + 4);
    if (it == hd || (unsigned)k < (unsigned)it[4]) {
        int *res;
        int pr[2] = {(int)k, 0};
        f_05f998(&res, m, &it, pr);
        it = res;
    }
    it[5] = s2;
}
/* @draft 0x06b0f0 us f_06b0f0
   WHAT IT DOES: for a non-null object, resolves its node through the player's table, and when the node has a parent object, looks the parent up in the player's list at +348, narrows it with a checked cast and frees the previous slot entry; then creates a 64-byte holder and handle for the node, passes the handle to a virtual call, appends a record copy to the list, and when a parent exists passes the handle to the parent's virtual call, stores the node in the parent's slot vector (growing it) and records the slot index in the parent's map at +48.    Remaining difference: unchecked; the dead stores of the first lookup (sp+0) are not reproduced and the local layout is not matched. */
void f_06b0f0(char *self, char *obj, int *rec, int idx)
{
    int s3 = idx;
    if (idx >= 16384) s3 = idx - 16384;
    char *s4 = 0;
    if (!obj) return;
    void *q = *(void **)(*(char **)(self + 344) + 4);
    void *pa = *(void **)((char *)q + 8);
    void *v = ((void *(**)(void *))*(void **)pa)[9](pa);
    char *X0 = (char *)f_15fa60(obj, v);
    int p192 = *(int *)(X0 + 20);
    if (p192) {
        char *n = f_05f0b8(self + 348, &p192);
        void *a0 = *(void **)(n + 16);
        void *r0 = 0;
        if (a0) r0 = __dynamic_cast(a0, ASVariableTypeInfo, ASMovieClipTypeInfo, 0);
        s4 = (char *)r0;
        char *vec = s4 + 32;
        void *sl = 0;
        if ((unsigned)s3 < (unsigned)((*(int *)(vec + 8) - *(int *)(vec + 4)) >> 2))
            sl = ((void **)*(void **)(s4 + 36))[s3];
        if (sl) f_15fb50(sl, 0);
    }
    Obj64 *o = new Obj64(X0);
    Ref r(o);
    *(int *)(X0 + 332) = r.a;
    {
        Hd h;
        h.a = *(int *)(self + 372);
        h.b = *(int *)(self + 376);
        if (h.b) ++*(int *)h.b;
        ((void (**)(void *, void *, void *))*(void **)r.a)[14]((void *)r.a, self + 152, &h);
    }
    char *s1 = f_05f0b8(self + 348, &X0);
    int rec2[4] = {rec[0], rec[1], rec[2], rec[3]};
    {
        Hd h;
        h.a = r.a; h.b = r.b;
        if (h.b) ++*(int *)h.b;
        int out[6];
        f_05f524(out, rec2, &h);
        *(int *)s1 = out[0]; *(int *)(s1 + 12) = out[3];
        *(int *)(s1 + 4) = out[1]; *(int *)(s1 + 8) = out[2];
        SwgHandleAssign(s1 + 16, out + 4);
    }
    if (p192) {
        {
            Hd h;
            h.a = r.a; h.b = r.b;
            if (h.b) ++*(int *)h.b;
            ((void (**)(void *, void *, void *))*(void **)s4)[14](s4, rec, &h);
        }
        char *vec = s4 + 32;
        void *k = X0;
        if (!((unsigned)s3 < (unsigned)((*(int *)(vec + 8) - *(int *)(vec + 4)) >> 2))) {
            int z = 0;
            f_05f6a8(vec, s3 + 1, &z);
        }
        *(void **)(*(char **)(s4 + 36) + s3 * 4) = k;
        char *m = s4 + 48;
        int *it;
        f_05f954(&it, m, &k);
        int *hd = *(int **)(m + 4);
        if (it == hd || (unsigned)k < (unsigned)it[4]) {
            int *res;
            int pr[2] = {(int)k, 0};
            f_05f998(&res, m, &it, pr);
            it = res;
        }
        it[5] = s3;
    }
}
/* @draft 0x068bc0 us f_068bc0
   WHAT IT DOES: when both objects share the same non-zero parent, finds the parent in the player's list, narrows it with a checked cast, looks both objects up in the parent's map at +48 for their slot indices, removes both entries (f_06b050), then stores each object into the other's slot of the slot vector (growing it as needed) and records the swapped slot index in the map.    Remaining difference: callee-saved register assignment (parent pointer lands in s5 instead of s3, the two slot indices swap s5/s7) and 12 bytes of size. */
void f_068bc0(char *self, char *a, char *b)
{
    int k = *(int *)(a + 20);
    if (!k) return;
    if (k != *(int *)(b + 20)) return;
    char *n = f_05f0b8(self + 348, &k);
    void *pa0 = *(void **)(n + 16);
    char *par = pa0 ? (char *)__dynamic_cast(pa0, ASVariableTypeInfo, ASMovieClipTypeInfo, 0) : 0;
    char *m = par + 48;
    It4 i0; It4 i16; It4 i32; It4 i48; Pr p64; It4 i80; Pr p96;
    char *ka = a; char *kb = b;
    f_05f5dc(&i0, m, &ka);
    int s7 = -1;
    int *hd = *(int **)(m + 4);
    i16.p = hd;
    if (i0.p != hd) s7 = i0.p[5];
    f_05f5dc(&i16, m, &kb);
    int s5 = -1;
    hd = *(int **)(m + 4);
    i0.p = hd;
    if (i16.p != hd) s5 = i16.p[5];
    if ((s5 | s7) < 0) return;
    f_06b050(par, (int)a);
    f_06b050(par, (int)b);
    char *vec = par + 32;
    unsigned sz = (unsigned)((*(int *)(vec + 8) - *(int *)(vec + 4)) >> 2);
    if (!((unsigned)s5 < sz)) {
        int z = 0;
        f_05f6a8(vec, s5 + 1, &z);
    }
    char *ka2 = a;
    (*(char ***)(par + 36))[s5] = ka2;
    f_05f954(&i16, m, &ka2);
    hd = *(int **)(m + 4);
    int *t = i16.p;
    i0.p = hd;
    if (t == hd || (unsigned)ka2 < (unsigned)t[4]) {
        p64.k = (int)ka2; p64.v = 0;
        i80.p = t;
        i48.p = t;
        f_05f998(&i32, m, &i80, &p64);
        i16.p = i32.p;
        t = i32.p;
    }
    t[5] = s5;
    sz = (unsigned)((*(int *)(vec + 8) - *(int *)(vec + 4)) >> 2);
    if (!((unsigned)s7 < sz)) {
        int z = 0;
        f_05f6a8(vec, s7 + 1, &z);
    }
    char *kb2 = b;
    (*(char ***)(par + 36))[s7] = kb2;
    f_05f954(&i80, m, &kb2);
    hd = *(int **)(m + 4);
    t = i80.p;
    i48.p = hd;
    if (t == hd || (unsigned)kb2 < (unsigned)t[4]) {
        p96.k = (int)kb2; p96.v = 0;
        i0.p = t;
        i16.p = t;
        f_05f998(&i32, m, &i0, &p96);
        i80.p = i32.p;
        t = i32.p;
    }
    t[5] = s7;
}
}
}

/* ---- swg6c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 4, worker swg6c */
namespace swg6c {
extern "C" {

void *SwgHeapAlloc(int);
int rand(void);
extern char ASIntegerVtable[];
void SwgHandleReset(void *);
void SwgHeapFree(void *);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
void ASSObject_base_dtor(void *) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
int f_05df80(void *, void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleInit(void *, void *);
void f_05daec(void *);
void SwgStringRelease(void *);
void f_05e4a8(void *, void *);
void f_05a61c(void *, void *, void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
int f_15c098(void *, int);
int iprintf(const char *, ...);
void *f_05b964(void *, void *, void *, void *, int);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char D_291400[];
extern char D_1a3014[], D_1a301c[], D_1a3024[], D_1a302c[], ASBooleanVtable[], ASFloatVtable[], ASStringVtable[];
extern char ASSObjectVtable[], ASSoundObjectVtable[], ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASFunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE"), D_1a4d14[];

/* reference-counted pointer pair: object and a heap count; the destructor is SwgHandleReset */
struct Ref {
    char *p;
    int *rc;
    ~Ref() { SwgHandleReset(this); }
};
struct Tag { char *p0; int b; int p2; char *p3; };
struct StrH { char *p; StrH() {} StrH(const StrH &a) { f_05e4a8(this, (void *)&a); } };
struct P8 { int a, b; };
struct Pa { virtual char m() = 0; };
struct Pb { virtual P8 m() = 0; };
struct Pc { virtual StrH m() = 0; };
typedef char (Pa::*PmA)();
typedef P8 (Pb::*PmB)();
typedef StrH (Pc::*PmC)();

static inline void *vf(void *p, int i) { return (*(void ***)p)[i]; }
static inline char *top(char *t) { return *(char **)(*(char **)(t + 4) + 4); }
static inline void ref_load(Ref *r, char *t) {
    char *n = top(t);
    r->p = *(char **)(n + 8);
    r->rc = *(int **)(n + 12);
    if (r->rc) *r->rc += 1;
}
static inline void pop(char *t) {
    char out[16];
    char *it = top(t);
    HandleListErase(out, t, &it);
}
static inline void push(char *t, Ref *h) {
    char out[16];
    int pos = *(int *)(t + 4);
    HandleListInsert(out, t, &pos, h);
}
static inline char *empty_str() {
    char *s = D_291400;
    int st = sceKernelCpuSuspendIntr();
    *(int *)(s + 8) += 1;
    sceKernelCpuResumeIntr(st);
    return s + 12;
}
/* empty tree header: node allocated and linked to itself */
static inline void init_map(char *m) {
    *(int *)(m + 4) = 0;
    int *n = (int *)SwgHeapAlloc(40);
    *(int **)(m + 4) = n;
    n[1] = 0;
    *(int *)(m + 8) = 0;
    n[2] = (int)n;
    n[0] = 0;
    n[3] = (int)n;
}

struct It { char *n; It() {} It(const It &o) { n = o.n; } };
static inline It begin_it(char *t) { It r; r.n = *(char **)(t + 4); r.n = *(char **)(r.n + 4); return r; }
static inline void load(Ref *a, const It &b) {
    a->p = *(char **)(b.n + 8);
    a->rc = *(int **)(b.n + 12);
    if (a->rc) *a->rc += 1;
}
static inline It erase(char *t, It pos) { It r; HandleListErase(&r, t, &pos); return r; }
static inline It end_it(char *t) { It r; r.n = *(char **)(t + 4); return r; }
static inline It insert(char *t, It pos, Ref *h) { It r; HandleListInsert(&r, t, &pos, h); return r; }

}  // extern "C"
}  // namespace swg6c

/* ---- swg6b ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg6b: large untagged functions of the SWG player (big_b). */
namespace swg6b {
extern "C" {
#define Q6(o, off) (*(int *)((char *)(o) + (off)))
void *SwgHeapAlloc(unsigned); void SwgHandleReset(void *); void SwgHeapFree(void *); void SwgHeapFreeNoThrow(void *, void *);
void f_05f4d0(void *, void *, void *); void SwgHandleInit(void *, void *);
int f_15c0f0(int, int); int f_15c07c(int, int, void *);
void f_05f1f4(void *, void *, void *); void f_05f238(void *, void *, void *, void *);
void f_05a3e8(void *, void *, void *); void f_05e540(void *, void *, void *);
int sprintf(char *, const char *, ...);
unsigned sceKernelCpuSuspendIntr(void); void sceKernelCpuResumeIntr(unsigned);
extern char ASSObjectVtable[], ASMovieClipVtable[];
struct Em6 { ~Em6() {} };
struct Hd6 { int *p; int *c; ~Hd6() { SwgHandleReset(this); } };
struct Str6 {
  char *p;
  ~Str6() {
    Em6 g; char *s0 = p; char *s2 = s0 - 12;
    unsigned intr = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int s1 = *c; *c += -1;
    sceKernelCpuResumeIntr(intr);
    if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
  }
};
/* the 68-byte object built by f_050e04: a vtable, a tree header, the owner key and a sub-object */
struct Obj6 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  Obj6(void *owner) {
    Em6 e;
    Q6(this, 0) = (int)ASSObjectVtable;
    Q6(this, 4) = 0; Q6(this, 12) = 0;
    int *n = (int *)SwgHeapAlloc(40);
    Q6(this, 12) = (int)n; n[1] = 0;
    Q6(this, 0) = (int)ASMovieClipVtable;
    n[2] = (int)n; n[3] = (int)n;
    Q6(this, 24) = (int)owner;
    Q6(this, 16) = 0; n[0] = 0;
    *((char *)this + 28) = 0;
    Q6(this, 36) = 0; Q6(this, 40) = 0; Q6(this, 44) = 0;
    int pad[16];
    f_05f4d0((char *)this + 48, (char *)&owner - 4, pad);
  }
};
struct Pr6 {
  Obj6 *p; int *cnt;
  Pr6(Obj6 *o) { p = o; cnt = 0; if (o) { cnt = (int *)SwgHeapAlloc(4); *cnt = 1; } }
  ~Pr6() { SwgHandleReset(this); }
};
/* find the node for *kp in the tree, inserting a default entry (key, 4 zero-ish words, empty handle) when absent */
static inline char *slot6(char *tree, int *kp) {
  char *it;
  f_05f1f4(&it, tree, kp);
  char *end = *(char **)(tree + 4);
  if (it == end || (unsigned)*kp < (unsigned)Q6(it, 16)) {
    int tmp[6]; char *hint = it, *res;
    tmp[0] = 0; tmp[1] = -1; tmp[2] = 0; tmp[3] = 0;
    SwgHandleInit(&tmp[4], 0);
    int pr[7];
    pr[0] = *kp; pr[1] = tmp[0]; pr[2] = tmp[1]; pr[3] = tmp[2]; pr[4] = tmp[3]; pr[5] = tmp[4]; pr[6] = tmp[5];
    if (pr[6]) ++*(int *)pr[6];
    f_05f238(&res, tree, &hint, pr);
    it = res;
    SwgHandleReset(&pr[5]);
    SwgHandleReset(&tmp[4]);
  }
  return it;
}

extern char D_1a2e94[]; /* "_mc%p_" */

void HandleListErase(void *, void *, void *); void HandleListInsert(void *, void *, void *, void *);
void f_05e4a8(void *, void *); int f_15c098(int, int);
void f_05a44c(void *, const char *, void *); void f_05a578(void *, void *, void *); void f_05fadc(void *, void *);
extern char D_291400[], ASStringVtable[], D_1a2e9c[], D_1a2ea0[];
struct Ob36 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  Ob36(void *path) {
    Em6 e;
    Q6(this, 0) = (int)ASStringVtable; Q6(this, 16) = -1; Q6(this, 4) = 0;
    *((char *)this + 8) = 1;
    Q6(this, 12) = 0; Q6(this, 24) = 0;
    f_05e4a8((char *)this + 28, path);
  }
};
struct Pr36 {
  Ob36 *p; int *cnt;
  Pr36(Ob36 *o) { p = o; cnt = 0; if (o) { cnt = (int *)SwgHeapAlloc(4); *cnt = 1; } }
  ~Pr36() { SwgHandleReset(this); }
};


void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast"); void *f_15fa60(int, void *); void f_15fb50(void *, int);
void *SwgObjectNew(int); void f_05f374(void *, void *, int); void f_05dc90(void *, void *); void f_05daec(void *);
char *f_05f0b8(void *, void *); void f_05f524(void *, void *, void *); void SwgHandleAssign(void *, void *); void f_05db68(void *);
void f_05f6a8(void *, int, void *); void f_05f954(void *, void *, void *); void f_05f998(void *, void *, void *, void *);
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");
struct Rc4 { int w[4]; };
/* take the counted handle two links down the chain at q+4 (what HandleListErase is then asked about) */
static inline void grab6(Hd6 &h, char *q, void *out) {
  int a = Q6(q, 4);
  int *v = *(int **)(a + 4);
  h.p = (int *)v[2]; h.c = (int *)v[3];
  if (h.c) ++*h.c;
  int b = *(int *)(a + 4);
  HandleListErase(out, q, &b);
}


void f_05b780(void *, int); void f_05b858(void *, void *); void f_06053c(void *, void *, void *); void f_04ea4c(void *, void *, void *);
extern char ASFunctionVtable[], ASPropertyHandlerVtable[];
struct Pt6 {
  void *p; int *cnt;
  Pt6(void *o) { p = o; cnt = 0; if (o) { cnt = (int *)SwgHeapAlloc(4); *cnt = 1; } }
  ~Pt6() { SwgHandleReset(this); }
};
static inline void tree6(void *o, int base) {
  int *n = (int *)SwgHeapAlloc(40);
  Q6(o, base + 4) = (int)n; n[1] = 0;
}
struct ObA6 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObA6(void *a, void *b, int n) {
    Em6 e;
    Q6(this, 0) = (int)ASSObjectVtable; Q6(this, 4) = 0; Q6(this, 12) = 0;
    int *nd = (int *)SwgHeapAlloc(40);
    Q6(this, 12) = (int)nd; nd[1] = 0;
    Q6(this, 0) = (int)ASFunctionVtable;
    nd[2] = (int)nd; Q6(this, 16) = 0; nd[3] = (int)nd;
    Q6(this, 28) = (int)b; nd[0] = 0; Q6(this, 24) = (int)a;
    Q6(this, 36) = 0; Q6(this, 40) = 0; Q6(this, 44) = 0;
    f_05b780((char *)this + 32, n);
  }
  ObA6(ObA6 *src) {
    Em6 e;
    Q6(this, 0) = (int)ASSObjectVtable; Q6(this, 4) = 0; Q6(this, 12) = 0;
    int *nd = (int *)SwgHeapAlloc(40);
    Q6(this, 12) = (int)nd; nd[1] = 0;
    Q6(this, 0) = (int)ASFunctionVtable;
    Q6(this, 16) = 0; nd[2] = (int)nd;
    Q6(this, 36) = 0; Q6(this, 40) = 0;
    nd[3] = (int)nd; Q6(this, 24) = Q6(src, 24); Q6(this, 28) = Q6(src, 28); nd[0] = 0;
    Q6(this, 44) = 0;
    if (Q6(src, 36) != Q6(src, 40)) f_05b858((char *)this + 32, (char *)src + 32);
  }
};
struct ObB6 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObB6() {
    Em6 e;
    Q6(this, 0) = (int)ASSObjectVtable; Q6(this, 4) = 0; Q6(this, 12) = 0;
    int *nd = (int *)SwgHeapAlloc(40);
    Q6(this, 12) = (int)nd; nd[1] = 0;
    Q6(this, 0) = (int)ASPropertyHandlerVtable;
    nd[2] = (int)nd; Q6(this, 16) = 0; nd[3] = (int)nd; nd[0] = 0;
    int tag[16]; int junk;
    f_04ea4c((char *)this + 24, &junk, tag);
  }
};


int f_05df80(void *, void *); extern const char *D_1d2d7c[20]; extern char ASUndefinedVtable[];
struct Ob12 {
  void *vt; int x;
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  Ob12() { Em6 e; vt = ASUndefinedVtable; x = 0; }
};
static inline int vcall0(void *o, int slot) { return ((int (*)(void *))(*(void ***)o)[slot])(o); }


/* out = o->slot13(*r), with the self-assignment guard of the handle's operator= */
static inline void asg6(Hd6 &out, void *o, Rc4 *r) {
  Hd6 t = ((Hd6 (*)(void *, void *))(*(void ***)o)[13])(o, r);
  if (&out != &t) {
    SwgHandleReset(&out);
    out.p = t.p; out.c = t.c;
    if (out.c) ++*out.c;
  }
}

}
}
#undef Q6

/* ---- swg6d ---- */
#undef W
#undef B
#undef FLD
#undef DBL
namespace swg6d { extern "C" {
void *SwgObjectNew(int);
void SwgHandleInit(void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleReset(void *);
extern char ASNullVtable[];
struct Holder { int a, b; ~Holder() { SwgHandleReset(this); } };
struct Itr { char *p; Itr(char*q){p=q;} Itr(const Itr&o){p=o.p;} };
struct It { char *p; It(char*q){p=q;} It(const It&o){p=o.p;} };
/* @draft 0x062e80 us f_062e80
   WHAT IT DOES: allocates an 8-byte object holding the ASNullVtable vtable and a zero, wraps it in a Holder, inserts the keyed entry into the tree with HandleListInsert, then walks the element array at +28..+32 of the first argument (8-byte entries) inserting each into the tree.
   Remaining difference: stack layout of the insert temporaries and the iterator slot; two landing pads missing */
void f_062e80(char *s0, char *s) {
    int *p = (int *)SwgObjectNew(8);
    p[0] = (int)ASNullVtable;
    p[1] = 0;
    Holder h;
    SwgHandleInit(&h, p);
    int out[4];
    int v = *(int *)(s + 4);
    HandleListInsert(out, s, &v, &h);
    Itr it(*(char **)(s0 + 28));
    char *end = *(char **)(s0 + 32);
    while (it.p != end) {
        int out2[4];
        int v2 = *(int *)(s + 4);
        HandleListInsert(out2, s, &v2, it.p);
        it.p += 8;
    }
}
extern char ASIntegerVtable[];
struct Vec8 { int a, b, c; int size() { return (c - b) >> 3; } };
/* @draft 0x062d5c us f_062d5c
   WHAT IT DOES: builds the same 8-byte keyed entry as f_062e80 and inserts it, then for each index of the 8-byte-element vector at +24 allocates a 12-byte object (vtable ASIntegerVtable, zero, index), wraps it in a Holder and inserts it into the tree with HandleListInsert.
   Remaining difference: register allocation (object and key pointers swapped between s0/s1) and landing-pad placement */
void f_062d5c(char *s0, char *s) {
    int *p = (int *)SwgObjectNew(8);
    p[0] = (int)ASNullVtable;
    p[1] = 0;
    {
    Holder h;
    SwgHandleInit(&h, p);
    int out[4];
    int v = *(int *)(s + 4);
    HandleListInsert(out, s, &v, &h);
    }
    Vec8 *vec = (Vec8 *)(s0 + 24);
    unsigned i = 0;
    for (;;) {
        if (!(i < (unsigned)vec->size())) break;
        int *q = (int *)SwgObjectNew(12);
        q[0] = (int)ASIntegerVtable;
        q[1] = 0;
        Holder h;
        SwgHandleInit(&h, q);
        q[2] = i;
        int v2 = *(int *)(s + 4);
        int out2[4];
        HandleListInsert(out2, s, &v2, &h);
        i++;
    }
}

struct Itn { char *p; Itn() {} Itn(const Itn &o) { p = o.p; } };
struct Key { void **a; int b; };
struct Obj { void **vt; int x, y; };
struct KObj { void **vt; };
struct Er { char *p; Er() {} Er(const Er &o) { p = o.p; } };
Er f_05c790(char *self, Itn it);
class VK { public: virtual void m0(); virtual void m1(); virtual void m2(); virtual void m3(void *); };
class VE { public: virtual void d0(); };
/* @draft 0x061458 us f_061458
   WHAT IT DOES: walks the circular list whose header is at self+4; for each node whose element's field at +4 equals the key's second word, calls the element's virtual slot 0, the key object's virtual slot 3 with the element, then erases the node with f_05c790 (list remove-by-owner loop).
   Remaining difference: register choice and scheduling in the first iteration (a1/a2, one load order), an extra nop vs move in the virtual-call slot */
void f_061458(char *self, Key *kp) {
    Key key = *kp;
    Key *kk = &key;
    char *hdr = *(char **)(self + 4);
    Itn it; it.p = *(char **)hdr;
    Itn end; end.p = hdr;
    while (it.p != end.p) {
        Itn nx(it);
        nx.p = *(char **)it.p;
        char *e = *(char **)(it.p + 8);
        if (*(int *)(e + 4) == kk->b) {
            (*(VE **)e)->d0();
            ((VK *)kk->a)->m3(e);
            f_05c790(self, it);
        }
        it = nx;
    }
}

struct R4 { int w0, w1, w2, w3; };
struct Pr { char *p; bool f; Pr() {} Pr(const Pr &o) { p = o.p; f = o.f; } };
struct P2 { int a, b; P2() {} P2(const P2 &o) { a = o.a; b = o.b; } };
extern unsigned char D_1a4d14;
int f_15c07c(int, int, char *);
void f_05e540(Pr *, void *, void *);
/* @draft 0x06435c us f_06435c
   WHAT IT DOES: returns a 16-byte result by hidden pointer: if the flag byte at +8 is clear it copies the 16 bytes at +12 out; otherwise it terminates the string at +28 with the D_1a4d14 byte, stores the f_15c07c(x[1], 7, str) status, and on -1 looks up the position with f_05e540 and fills the result's last two words.
   Remaining difference: stack layout of the temporaries (retail keeps pair at sp+0, copies at 16/48) and register allocation; retail path structure partly differs */
R4 f_06435c(char *o, char *x) {
    R4 r;
    if (*(unsigned char *)(o + 8) == 0) {
        r.w0 = *(int *)(o + 12); r.w1 = *(int *)(o + 16);
        r.w2 = *(int *)(o + 20); r.w3 = *(int *)(o + 24);
        return r;
    }
    r.w0 = (int)x;
    r.w2 = 0;
    r.w3 = 0;
    char *d = *(char **)(o + 28);
    d[*(int *)(d - 12)] = D_1a4d14;
    r.w1 = f_15c07c(*(int *)(x + 4), 7, *(char **)(o + 28));
    if (r.w1 == -1) {
        Pr q;
        volatile P2 tp;
        tp.a = r.w0 + 8;
        f_05e540(&q, (void *)tp.a, o + 28);
        Pr c1(q);
        Pr c2(c1);
        tp.b = (int)(q.p + 16);
        r.w3 = tp.b;
        r.w2 = tp.a;
    }
    return r;
}

extern unsigned char D_1a4d14;
extern char ASStringVtable[];
int f_15c098(int, int);
void f_05a3e8(void *, int, void *);
void f_05e4a8(void *, void *);
int f_06264c(void *);
void SwgStringRelease(void *);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgHandleInit(void *, void *);
void SwgHandleAssign(void *, void *);
void SwgHandleReset(void *);
struct StrT { int w; ~StrT() { SwgStringRelease(this); } };
struct Sx {
    char *vt; int w4; unsigned char b8; int w12, w16, w20, w24; int s28;
    ~Sx() { vt = ASStringVtable; SwgStringRelease(&s28); SwgVariableBase_base_dtor(this); }
};
/* @draft 0x062bd4 us f_062bd4
   WHAT IT DOES: builds a source string pointer (via f_15c098 when the key at +4 is not -1, else by terminating the string held through the pointer at +12), wraps it in a COW string with f_05a3e8, builds a local stream-like object (vtable ASStringVtable, byte flag 1, field -1, string copy via f_05e4a8), gets an index from f_06264c, destroys the object, then stores a default Holder into slot idx (8-byte stride) of the array at self+28 with SwgHandleAssign.
   Remaining difference: stack slot layout of the locals, landing-pad blocks and the register for the source pointer; 74 of 98 words differ */
void f_062bd4(char *self, int *a) {
    StrT tmp;
    int g[4];
    int src;
    if (a[1] != -1) {
        src = f_15c098(*(int *)(a[0] + 4), 7);
    } else {
        int *x = (int *)a[3];
        char *d = *(char **)x;
        d[*(int *)(d - 12)] = D_1a4d14;
        src = *x;
    }
    f_05a3e8(&tmp, src, g);
    int idx;
    {
    Sx o;
    o.vt = ASStringVtable;
    o.b8 = 1;
    o.w16 = -1;
    o.w4 = 0; o.w12 = 0; o.w20 = 0; o.w24 = 0;
    f_05e4a8(&o.s28, &tmp);
    idx = f_06264c(&o);
    }
    char *ptr = *(char **)(self + 28) + idx * 8;
    Holder h;
    SwgHandleInit(&h, 0);
    SwgHandleAssign(ptr, &h);
}

struct KEnt { const char *name; int a, b, c; };
extern char D_291688[];
extern KEnt D_291694[11];
extern char D_1a34c0[]; /* "DOWN" */
extern char D_1a34c8[]; /* "UP" */
extern char D_1a34cc[]; /* "RIGHT" */
extern char D_1a34d4[]; /* "LEFT" */
extern char D_1a34dc[]; /* "SPACE" */
extern char D_1a34e4[]; /* "BACKSPACE" */
extern char D_1a34f0[]; /* "getCode" */
extern char D_1a34f8[]; /* "isDown" */
extern char D_1a3500[]; /* "addListener" */
extern char D_1a350c[]; /* "removeListener" */
static inline void ini(KEnt *e, int a, int b, int c) { e->a = a; e->c = c; e->b = b; }
/* @draft 0x0665bc us f_0665bc
   WHAT IT DOES: on first call fills the static 11-entry key-name table at D_291694 (name pointer plus three ints per 16-byte entry, names DOWN/UP/RIGHT/LEFT/SPACE/BACKSPACE/getCode/isDown/addListener/removeListener, codes 0 to 9, null terminator entry), sets the init flag, and returns the table.
   Remaining difference: instruction scheduling and constant register sharing (retail keeps 1 and 2 in a2/a3 from function entry) */
KEnt *f_0665bc(void) {
    if (!D_291688[0]) {
        KEnt *t = D_291694;
        ini(&t[0], 0, 0, 0);
        ini(&t[1], 0, 0, 1);
        ini(&t[2], 0, 0, 2);
        ini(&t[3], 0, 0, 3);
        ini(&t[4], 0, 0, 4);
        ini(&t[5], 0, 0, 5);
        ini(&t[6], 2, 0, 6);
        ini(&t[7], 2, 1, 7);
        ini(&t[8], 2, 1, 8);
        ini(&t[9], 2, 1, 9);
        ini(&t[10], 1, 0, 0);
        t[0].name = D_1a34c8;
        t[1].name = D_1a34c0;
        t[2].name = D_1a34cc;
        t[3].name = D_1a34d4;
        t[4].name = D_1a34dc;
        t[5].name = D_1a34e4;
        t[6].name = D_1a34f0;
        t[7].name = D_1a34f8;
        t[8].name = D_1a3500;
        t[9].name = D_1a350c;
        t[10].name = 0;
        D_291688[0] = 1;
    }
    return D_291694;
}
}}

/* ---- swg7c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
namespace swg7c {
extern "C" {
void *SwgHeapAlloc(int);
void SwgHandleReset(void *);
void SwgHeapFree(void *);
void SwgHandleInit(void *, void *);
void SwgStringRelease(void *);
void f_05e4a8(void *, void *);
void f_05dff0(void *, void *, void *);
void f_064e98(void *, void *, void *);
void f_064f10(void *, void *, void *);
void RbTreeIteratorIncrement(void *);
void RbTreeIteratorDecrement(void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
extern char ASSObjectVtable[];
struct RbN { int color; RbN *parent, *left, *right; };
void RbTreeRotateLeft(RbN *, RbN **);
void RbTreeRotateRight(RbN *, RbN **);
void f_04eda0(void *);
void f_04ee08(void *, void *);
void f_04ec74(void *, void *);
extern char ASContextVtable[], SwgASContextBaseVtable[];
void f_061da4(void *, void *, void *, int);
void f_061e30(void *, void *, void *, int);
void f_04e65c2(void *, void *, int) __asm__("f_04e65c");
void f_061c38(void *, void *, void *, int);
void f_1312d4(const char *);
extern char D_1a3074[]; /* "vector::reserve" */
void f_0654a0(void *, void *, void *, void *, void *);
void f_061910(void *, void *, void *);
void RbTreeInsertNode(void *, void *, void *, void *, void *);
void RbTreeInsertUnique(void *, void *, void *);
void f_05f1f4(void *, void *, void *);
bool f_160a30(void *, int);
void f_05c790(void *, void *, void *);
void f_05a3e8(void *, void *, void *);
void f_05e540(void *, void *, void *);
int f_15c07c(void *, int);
struct It4 { int p; It4() {} It4(const It4 &o) { p = o.p; } };
struct RefH { int p, rc; RefH() {} RefH(void *x) { SwgHandleInit(this, x); } RefH(const RefH &o) { p = o.p; rc = o.rc; if (rc) ++*(int *)rc; } ~RefH() { SwgHandleReset(this); } };
struct Val24 { int a, b, c, d; RefH r; Val24() : r((void *)0) {} };
struct KV28 { int key; Val24 v; };
struct KV28;
It4 *f_05f238(It4 *, char *, It4 *, unsigned *);
struct KV28;
It4 *f_05f238(It4 *, char *, It4 *, unsigned *);
struct Pair4 { It4 first, second; Pair4(const It4 &a, const It4 &b) : first(a), second(b) {} };
It4 f_05dff0r(void *, void *) __asm__("f_05dff0");
It4 f_064e98r(void *, void *) __asm__("f_064e98");
void f_064f10r(void *, It4, It4) __asm__("f_064f10");
inline int swgDistance4b(It4 first, It4 last) {
    int n = 0;
    while (first.p != last.p) { RbTreeIteratorIncrement(&first); ++n; }
    return n;
}
inline int swgDistance4(It4 first, It4 last) { return swgDistance4b(first, last); }
/* @draft 0x05e2c4 us f_05e2c4
   WHAT IT DOES: map::erase(key): takes the equal range of the key (lower and upper bound, f_05dff0 / f_064e98), counts the entries in it by stepping an iterator (RbTreeIteratorIncrement) until it reaches the end of the range, then erases the range (f_064f10) and returns the count.
   HOW: the SGI map::erase(key): equal_range builds the pair from the two bound results (temporaries at sp+16/+32), distance() is two nested inline by-value wrappers (copies at sp+16/+32 then sp+48/+64, so the iterators are address-taken stack slots) returning the count, and the erase arguments are fresh by-value temporaries; this gives retail's 112-byte frame, slots and register assignment.
   Remaining difference: block layout only (25/52 words): retail lays the stepping loop out of line after the epilogue (entry `bne` into it, `j` back at its exit); ours keeps it inline behind a `beq` (the predictor gives the loop entry 65%; whatever makes retail's entry unlikely is not found). */
int f_05e2c4(char *self, void *key) {
    Pair4 p(f_05dff0r(self, key), f_064e98r(self, key));
    int n = swgDistance4(p.first, p.second);
    f_064f10r(self, p.first, p.second);
    return n;
}

struct Tmp { char *p; ~Tmp() { SwgStringRelease(this); } };
struct G2 { int w[4]; ~G2() {} };
struct Rs { int a; char b; Rs() {} Rs(const Rs &o) { a = o.a; b = o.b; } };
struct E8 { int a, b; E8() {} E8(const E8 &o) { a = o.a; b = o.b; } };

extern char ASSObjectVtable[], ASMovieClipVtable[];
/* @draft 0x05f374 us f_05f374
   WHAT IT DOES: constructs a movie-clip style object: base part (vtable ASSObjectVtable, an empty tree at +8 with an allocated 40-byte header node linked to itself), then the derived vtable ASMovieClipVtable, a pointer at +24, a flag byte at +28, an empty four-word vector at +32 and a second empty tree at +48 with a 24-byte header node linked to itself.
   Remaining difference: the three landing pads (base destroy SwgVariableBase_base_dtor, vector buffer free SwgHeapFree, map destroy ASSObject_base_dtor) are not reproduced. */
void f_05f374(char *s0, char *a1, int flag) {
    *(char **)s0 = ASSObjectVtable;
    *(int *)(s0 + 4) = 0;
    *(int *)(s0 + 12) = 0;
    int *n = (int *)SwgHeapAlloc(40);
    *(int **)(s0 + 12) = n;
    n[1] = 0;
    *(char **)s0 = ASMovieClipVtable;
    int *h = *(int **)(s0 + 12);
    h[2] = (int)h;
    int *h2 = *(int **)(s0 + 12);
    *(char **)(s0 + 24) = a1;
    h2[3] = (int)h2;
    *(char *)(s0 + 28) = (char)flag;
    *(int *)(s0 + 16) = 0;
    n[0] = 0;
    *(int *)(s0 + 36) = 0;
    *(int *)(s0 + 40) = 0;
    *(int *)(s0 + 44) = 0;
    *(int *)(s0 + 52) = 0;
    int *m = (int *)SwgHeapAlloc(24);
    *(int **)(s0 + 52) = m;
    m[1] = 0;
    int *m1 = *(int **)(s0 + 52);
    *(int *)(s0 + 56) = 0;
    m1[2] = (int)m1;
    int *m2 = *(int **)(s0 + 52);
    m[0] = 0;
    m2[3] = (int)m2;
}

/* @draft 0x05c698 us f_05c698
   WHAT IT DOES: walks the list at +4 of the object; for each node it tests the node's value against the first word of the range argument (f_160a30); on a match it calls the value's virtual +0 and then virtual +12 of the second word with the value, and erases that node (f_05c790). Steps to the next link saved before the erase.
   Remaining difference: not compared. */
void f_05c698(char *self, int *rng) {
    int r[2];
    r[1] = rng[1];
    r[0] = rng[0];
    int *hdr = *(int **)(self + 4);
    It4 it, nx, end;
    it.p = *hdr;
    end.p = (int)hdr;
    while (it.p != end.p) {
        nx.p = it.p;
        char *v = *(char **)(it.p + 8);
        nx.p = *(int *)it.p;
        bool hit = f_160a30(v, r[0]);
        if (hit) {
            (*(void (**)(void *))*(void **)v)(v);
            void *o = (void *)r[1];
            (*(void (**)(void *, void *))((char *)*(void **)o + 12))(o, v);
        }
        if (hit) {
            It4 out, a;
            a.p = it.p;
            f_05c790(&out, self, &a);
        }
        it = nx;
    }
}

/* @draft 0x05f0b8 us f_05f0b8
   WHAT IT DOES: map subscript: finds the entry for the key (f_05f1f4); when it is the end or its key is greater than the requested one, builds a default value (zero fields, -1, an empty counted reference) and inserts the key/value pair at that position with f_05f238; returns the address of the value (+20) of the found or inserted node.
   HOW: the library map::operator[] with the iterator copies in order (i, end, result, by-value copy) and the temporaries kv and T0 built before the by-value hint copy (arguments in the wrapper are ordered kv, then pos, so the copy comes last in the frame); the assignment of the result is inside the full expression, before the temporaries are destroyed.
   Remaining difference: 12 words. Retail keeps &T0 (the default value temporary) in s2 across the insert call and uses it for both destructor calls (addiu s2,sp,112 right after the null test); ours recomputes sp+112 at each use. The address is a saved pseudo in retail; what makes it one is not found. */
struct KLess05f0b8 { bool operator()(const unsigned &a, const unsigned &b) const { return a < b; } };
struct ItB05f0b8 { int p; int pad[3]; ItB05f0b8() {} ItB05f0b8(const ItB05f0b8 &o) { p = o.p; } ItB05f0b8 &operator=(const ItB05f0b8 &o) { p = o.p; return *this; } };
struct VT05f0b8 { int a, b, c, d; RefH r; VT05f0b8() : a(0), b(-1), c(0), d(0), r((void *)0) {} };
struct KV05f0b8 { int key; VT05f0b8 v; KV05f0b8(const unsigned &k, const VT05f0b8 &t) : key(k), v(t) {} };
static inline void Ins05f0b8(ItB05f0b8 *res, ItB05f0b8 *dst, char *self, const KV05f0b8 &kv, ItB05f0b8 pos) {
    f_05f238((It4 *)res, self, (It4 *)&pos, (unsigned *)&kv);
    *dst = *res;
}
char *f_05f0b8(char *self, unsigned *key) {
    ItB05f0b8 i;
    f_05f1f4(&i, self, key);
    ItB05f0b8 e;
    e.p = *(int *)(self + 4);
    if (i.p == e.p || KLess05f0b8()(*key, *(unsigned *)(i.p + 16))) {
        ItB05f0b8 res;
        ItB05f0b8 a48(i);
        Ins05f0b8(&res, &i, self, KV05f0b8(*key, VT05f0b8()), a48);
    }
    return (char *)i.p + 20;
}

struct KLessFn5f { bool operator()(const unsigned &a, const unsigned &b) const { return a < b; } };
struct It4w { int p; int pad[3]; It4w() {} };
/* @implements 0x05f238 us f_05f238
   WHAT IT DOES: red-black tree unique insert with a position hint. At the leftmost position it inserts there when the tree is non-empty and the key is smaller; at the end position it inserts after the rightmost when that key is smaller; otherwise it steps the hint back one (RbTreeIteratorDecrement) and inserts between neighbours when the key fits, choosing the left or right slot by the predecessor's right child. In every other case it falls back to the plain unique insert (RbTreeInsertUnique). Result is written through the first argument.
   HOW: the libstdc++ shape: key compares through an inline bool functor (the andi), the hint re-read through pos each time (not cached across the call), two 16-byte iterator slots declared at function scope (r first, then before), and the end case written with an explicit else.
   WAITS: no
   entry: a0 = result, a1 = tree owner, a2 = hint iterator, a3 = key; exit: v0 = a0 */
It4 *f_05f238(It4 *out, char *self, It4 *pos, unsigned *v) {
    It4w r;
    It4w before;
    char *hdr = *(char **)(self + 4);
    if ((char *)pos->p == *(char **)(hdr + 8)) {
        if (*(int *)(self + 8) != 0 && KLessFn5f()(*v, *(unsigned *)((char *)pos->p + 16))) {
            RbTreeInsertNode(out, self, (char *)pos->p, (char *)pos->p, v);
            return out;
        }
    } else if ((char *)pos->p == hdr) {
        char *rm = *(char **)((char *)pos->p + 12);
        if (KLessFn5f()(*(unsigned *)(rm + 16), *v)) {
            RbTreeInsertNode(out, self, 0, rm, v);
            return out;
        } else {
            RbTreeInsertUnique(&r, self, v);
            out->p = r.p;
            return out;
        }
    } else {
        before.p = pos->p;
        RbTreeIteratorDecrement((void *)&before);
        char *b = (char *)before.p;
        if (KLessFn5f()(*(unsigned *)(b + 16), *v) && KLessFn5f()(*v, *(unsigned *)((char *)pos->p + 16))) {
            if (*(int *)(b + 12) == 0) RbTreeInsertNode(out, self, 0, b, v);
            else RbTreeInsertNode(out, self, (char *)pos->p, (char *)pos->p, v);
            return out;
        }
    }
    RbTreeInsertUnique(&r, self, v);
    out->p = r.p;
    return out;
}

/* @implements 0x05f998 us f_05f998
   WHAT IT DOES: red-black tree unique insert with a position hint (twin of f_05f238 over f_0654a0 and f_061910). At the leftmost position it inserts there when the tree is non-empty and the key is smaller; at the end position it inserts after the rightmost when that key is smaller; otherwise it steps the hint back one (RbTreeIteratorDecrement) and inserts between neighbours when the key fits. In every other case it falls back to the plain unique insert. Result is written through the first argument.
   HOW: the libstdc++ shape: key compares through an inline bool functor (the andi), the hint re-read through pos each time (not cached across the call), two 16-byte iterator slots declared at function scope (r first, then before), and the end case written with an explicit else.
   WAITS: no
   entry: a0 = result, a1 = tree owner, a2 = hint iterator, a3 = key; exit: v0 = a0 */
It4 *f_05f998(It4 *out, char *self, It4 *pos, unsigned *v) {
    It4w r;
    It4w before;
    char *hdr = *(char **)(self + 4);
    if ((char *)pos->p == *(char **)(hdr + 8)) {
        if (*(int *)(self + 8) != 0 && KLessFn5f()(*v, *(unsigned *)((char *)pos->p + 16))) {
            f_0654a0(out, self, (char *)pos->p, (char *)pos->p, v);
            return out;
        }
    } else if ((char *)pos->p == hdr) {
        char *rm = *(char **)((char *)pos->p + 12);
        if (KLessFn5f()(*(unsigned *)(rm + 16), *v)) {
            f_0654a0(out, self, 0, rm, v);
            return out;
        } else {
            f_061910(&r, self, v);
            out->p = r.p;
            return out;
        }
    } else {
        before.p = pos->p;
        RbTreeIteratorDecrement((void *)&before);
        char *b = (char *)before.p;
        if (KLessFn5f()(*(unsigned *)(b + 16), *v) && KLessFn5f()(*v, *(unsigned *)((char *)pos->p + 16))) {
            if (*(int *)(b + 12) == 0) f_0654a0(out, self, 0, b, v);
            else f_0654a0(out, self, (char *)pos->p, (char *)pos->p, v);
            return out;
        }
    }
    f_061910(&r, self, v);
    out->p = r.p;
    return out;
}

static inline void destroy_r(char *f, char *l) { for (;;) { if (f == l) break; SwgHandleReset(f); f += 8; } }
/* @draft 0x05be04 us f_05be04
   WHAT IT DOES: vector reserve for a vector of 8-byte counted references (start +4, finish +8, end of storage +12): throws length_error "vector::reserve" above 0x1fffffff elements; if the capacity is smaller, allocates n*8 bytes, copies the elements over (f_061c38, freeing the new block and rethrowing on an exception), destroys the old elements (SwgHandleReset), frees the old block (SwgHeapFree) and installs the new start/finish/end.
   Remaining difference: not compared. */
void f_05be04(int *v, unsigned n) {
    if (n > 0x1fffffff) f_1312d4(D_1a3074);
    if ((v[3] - v[1]) >> 3 < n) {
        char *s2 = (char *)v[1];
        char *s0 = (char *)v[2];
        int cnt = (s0 - s2) >> 3;
        char *tmp = (char *)SwgHeapAlloc(n * 8);
        try {
            f_061c38(s2, s0, tmp, 0);
        } catch (...) {
            if (tmp) SwgHeapFree(tmp);
            throw;
        }
        destroy_r((char *)v[1], (char *)v[2]);
        if (v[1]) SwgHeapFree((void *)v[1]);
        v[3] = (int)(tmp + n * 8);
        v[2] = (int)(tmp + cnt * 8);
        v[1] = (int)tmp;
    }
}

struct E44 { char b[44]; };
static inline void destroy_44(E44 *f, E44 *l) {
    for (;;) {
        if (f == l) break;
        (*(void (**)(void *))*(void **)f)(f);
        f++;
    }
}
/* @draft 0x05bfe4 us f_05bfe4
   WHAT IT DOES: vector reserve for a vector of 44-byte polymorphic elements (start +4, finish +8, end of storage +12): throws length_error "vector::reserve" above 0x5d1745d elements; if the capacity is smaller, allocates n*44 bytes, copies the elements over (f_061da4, freeing the new block and rethrowing on an exception), calls each old element's virtual +0, frees the old block (SwgHeapFree) and installs the new start/finish/end.
   Remaining difference: not compared. */
void f_05bfe4(int *v, unsigned n) {
    if (n > 0x5d1745d) f_1312d4(D_1a3074);
    if ((E44 *)v[3] - (E44 *)v[1] < (int)n) {
        E44 *s1 = (E44 *)v[1];
        E44 *s0 = (E44 *)v[2];
        int cnt = s0 - s1;
        E44 *tmp = (E44 *)SwgHeapAlloc(n * 44);
        try {
            f_061da4(s1, s0, tmp, 0);
        } catch (...) {
            if (tmp) SwgHeapFree(tmp);
            throw;
        }
        destroy_44((E44 *)v[1], (E44 *)v[2]);
        if (v[1]) SwgHeapFree((void *)v[1]);
        v[1] = (int)tmp;
        v[3] = (int)(tmp + n);
        v[2] = (int)(tmp + cnt);
    }
}

struct E56 { char b[56]; };
/* @draft 0x05c154 us f_05c154
   WHAT IT DOES: vector reserve for a vector of 56-byte elements (start +4, finish +8, end of storage +12): throws length_error "vector::reserve" above the maximum element count; if the capacity is smaller, allocates n*56 bytes, copies the elements over (f_061e30, freeing the new block and rethrowing on an exception), destroys the old range (f_04e65c), frees the old block (SwgHeapFree) and installs the new start/finish/end.
   Remaining difference: not compared. */
void f_05c154(int *v, unsigned n) {
    if (n > 0x4924924) f_1312d4(D_1a3074);
    if ((E56 *)v[3] - (E56 *)v[1] < (int)n) {
        E56 *s1 = (E56 *)v[1];
        E56 *s0 = (E56 *)v[2];
        int cnt = s0 - s1;
        E56 *tmp = (E56 *)SwgHeapAlloc(n * 56);
        try {
            f_061e30(s1, s0, tmp, 0);
        } catch (...) {
            if (tmp) SwgHeapFree(tmp);
            throw;
        }
        f_04e65c2((void *)v[1], (void *)v[2], 0);
        if (v[1]) SwgHeapFree((void *)v[1]);
        v[3] = (int)(tmp + n);
        v[2] = (int)(tmp + cnt);
        v[1] = (int)tmp;
    }
}

struct HRef { char *p; int *rc; ~HRef() { SwgHandleReset(this); } };
struct HTag { char *p0; int b; int p2; char *p3; };
static inline void *vfn(void *p, int i) { return (*(void ***)p)[i]; }
static inline char *top_(char *t) { return *(char **)(*(char **)(t + 4) + 4); }
static inline void ref_load_(HRef *r, char *t) {
    char *n = top_(t);
    r->p = *(char **)(n + 8);
    r->rc = *(int **)(n + 12);
    if (r->rc) *r->rc += 1;
}
static inline void pop_(char *t) {
    char out[16];
    char *it = top_(t);
    HandleListErase(out, t, &it);
}
static inline void push_(char *t, HRef *h) {
    char out[16];
    int pos = *(int *)(t + 4);
    HandleListInsert(out, t, &pos, h);
}
static inline void init_map_(char *m) {
    *(int *)(m + 4) = 0;
    int *n = (int *)SwgHeapAlloc(40);
    *(int **)(m + 4) = n;
    n[1] = 0;
    *(int *)(m + 8) = 0;
    n[2] = (int)n;
    n[0] = 0;
    n[3] = (int)n;
}

struct RefD { char *p; int *rc; ~RefD() { SwgHandleReset(this); } };
struct VecD3 { int a, b, c; ~VecD3() { f_04eda0(this); SwgHeapFree((void *)b); } };
struct VecD2 { int a, b; ~VecD2() { f_04eda0(this); SwgHeapFree((void *)b); } };
struct MapE { int a; int *hdr; int cnt;
    ~MapE() { if (cnt) f_04ee08(this, (void *)hdr[1]); cnt = 0; hdr[2] = (int)hdr; hdr[1] = 0; hdr[3] = (int)hdr; SwgHeapFree(hdr); } };
struct MapE16 { int a; int *hdr; int cnt; int d;
    ~MapE16() { if (cnt) f_04ee08(this, (void *)hdr[1]); cnt = 0; hdr[2] = (int)hdr; hdr[1] = 0; hdr[3] = (int)hdr; SwgHeapFree(hdr); } };
struct MapF { int a; int *hdr; int cnt;
    ~MapF() { if (cnt) f_04ec74(this, (void *)hdr[1]); cnt = 0; hdr[2] = (int)hdr; hdr[1] = 0; hdr[3] = (int)hdr; SwgHeapFree(hdr); } };
struct CtxBase { char *vt; ~CtxBase() { vt = SwgASContextBaseVtable; } };
struct Ctx : CtxBase {
    int pad4;
    MapF m8;
    char pad20[244];
    RefD r264, r272, r280, r288;
    RefD ra[4];
    VecD3 v328;
    VecD2 v340;
    MapE16 m348;
    VecD2 v364;
    RefD r372, r380;
    ~Ctx() { vt = ASContextVtable; }
};
/* @draft 0x05d368 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED1Ev
   WHAT IT DOES: destructor of the ActionScript context object: sets the derived vtable (ASContextVtable), then destroys the members from the last to the first (two counted references at +380 and +372, the vector at +364, the tree at +348, the vectors at +340 and +328, the array of four references at +296, the references at +288..+264, and the tree at +8) and finally stores the base vtable SwgASContextBaseVtable. The landing pads destroy the not yet destroyed members when one destructor throws.
   Remaining difference: not compared. */
void ASContext_dtor(Ctx *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED1Ev");
void ASContext_dtor(Ctx *self) {
    self->~Ctx();
}

/* @draft 0x05d6dc us f_05d6dc
   WHAT IT DOES: second copy of the context object destructor (same member destruction sequence as ASContext_dtor, at a different address).
   Remaining difference: not compared. */
void f_05d6dc(Ctx *self) {
    self->~Ctx();
}

/* @draft 0x05cc58 us f_05cc58
   WHAT IT DOES: red-black tree node removal with rebalancing (the standard rebalance-for-erase): unlinks node z, substituting its in-order successor when it has two children, then recolours and rotates (RbTreeRotateLeft rotate left, RbTreeRotateRight rotate right) up from the replacement until the black-height is restored; the root, leftmost and rightmost slots are passed by address (leftmost and rightmost are updated when z was one of them). Returns z.
   Remaining difference: not compared. */
RbN *f_05cc58(RbN *z, RbN **root, RbN **lm, RbN **rm) {
    RbN *y = z;
    RbN *x;
    RbN *xp;
    if (y->left == 0) x = y->right;
    else if (y->right == 0) x = y->left;
    else {
        y = y->right;
        while (y->left != 0) y = y->left;
        x = y->right;
    }
    if (y != z) {
        z->left->parent = y;
        y->left = z->left;
        if (y != z->right) {
            xp = y->parent;
            if (x) x->parent = y->parent;
            y->parent->left = x;
            y->right = z->right;
            z->right->parent = y;
        } else xp = y;
        if (*root == z) *root = y;
        else if (z->parent->left == z) z->parent->left = y;
        else z->parent->right = y;
        y->parent = z->parent;
        int c = y->color;
        y->color = z->color;
        z->color = c;
        y = z;
    } else {
        xp = y->parent;
        if (x) x->parent = y->parent;
        if (*root == z) *root = x;
        else if (z->parent->left == z) z->parent->left = x;
        else z->parent->right = x;
        if (*lm == z) {
            if (z->right == 0) *lm = z->parent;
            else {
                RbN *t = x;
                while (t->left) t = t->left;
                *lm = t;
            }
        }
        if (*rm == z) {
            if (z->left == 0) *rm = z->parent;
            else {
                RbN *t = x;
                while (t->right) t = t->right;
                *rm = t;
            }
        }
    }
    if (y->color != 0) {
        while (x != *root && (x == 0 || x->color == 1)) {
            if (x == xp->left) {
                RbN *w = xp->right;
                if (w->color == 0) {
                    w->color = 1;
                    xp->color = 0;
                    RbTreeRotateLeft(xp, root);
                    w = xp->right;
                }
                if ((w->left == 0 || w->left->color == 1) && (w->right == 0 || w->right->color == 1)) {
                    w->color = 0;
                    x = xp;
                    xp = xp->parent;
                } else {
                    if (w->right == 0 || w->right->color == 1) {
                        if (w->left) w->left->color = 1;
                        w->color = 0;
                        RbTreeRotateRight(w, root);
                        w = xp->right;
                    }
                    w->color = xp->color;
                    xp->color = 1;
                    if (w->right) w->right->color = 1;
                    RbTreeRotateLeft(xp, root);
                    break;
                }
            } else {
                RbN *w = xp->left;
                if (w->color == 0) {
                    w->color = 1;
                    xp->color = 0;
                    RbTreeRotateRight(xp, root);
                    w = xp->left;
                }
                if ((w->right == 0 || w->right->color == 1) && (w->left == 0 || w->left->color == 1)) {
                    w->color = 0;
                    x = xp;
                    xp = xp->parent;
                } else {
                    if (w->left == 0 || w->left->color == 1) {
                        if (w->right) w->right->color = 1;
                        w->color = 0;
                        RbTreeRotateLeft(w, root);
                        w = xp->left;
                    }
                    w->color = xp->color;
                    xp->color = 1;
                    if (w->left) w->left->color = 1;
                    RbTreeRotateRight(xp, root);
                    break;
                }
            }
        }
        if (x) x->color = 1;
    }
    return y;
}

/* @draft 0x05cfe8 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED0Ev
   WHAT IT DOES: deleting destructor of the ActionScript context object: runs the same member destruction sequence as ASContext_dtor and then frees the allocation, which starts 4 bytes before the object (the size word written by the allocator), with SwgHeapFree.
   Remaining difference: not compared. */
void ASContext_deleting_dtor(Ctx *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED0Ev");
void ASContext_deleting_dtor(Ctx *self) {
    self->~Ctx();
    SwgHeapFree((char *)self - 4);
}

}  // extern "C"
}  // namespace swg7c

/* ---- swg7b ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg7b: large untagged functions of the SWG player (big_b, second half). */
namespace swg7b {
extern "C" {
#define Q7(o, off) (*(int *)((char *)(o) + (off)))
void *SwgHeapAlloc(unsigned); void SwgHandleReset(void *); void SwgHeapFree(void *); void SwgHeapFreeNoThrow(void *, void *);
void SwgHandleInit(void *, void *);
int f_15c0f0(int, int); int f_15c07c(int, int, void *);
void f_05a3e8(void *, void *, void *); void f_05e540(void *, void *, void *);
void HandleListErase(void *, void *, void *); int f_05df80(void *, void *);
unsigned sceKernelCpuSuspendIntr(void); void sceKernelCpuResumeIntr(unsigned);
extern int D_1d2d7c[];
struct Em7 { ~Em7() {} };
struct Rc7 { int w[4]; };
/* the virtual interface of the movie-clip / character objects (slot numbers are retail vtable slots) */
struct Str7 {
  char *p;
  ~Str7() {
    Em7 g; char *s0 = p; char *s2 = s0 - 12;
    unsigned intr = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int s1 = *c; *c += -1;
    sceKernelCpuResumeIntr(intr);
    if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
  }
};
struct Vo;
struct Hd7 { Vo *p; int *c; ~Hd7() { SwgHandleReset(this); } };
struct Vo {
  virtual void s0();
  virtual void s1();
  virtual void s2();
  virtual void s3();
  virtual void s4();
  virtual void s5();
  virtual int s6();
  virtual char *s7();
  virtual void s8();
  virtual int s9();
  virtual Vo *s10();
  virtual void *s11();
  virtual void s12(void *);
  virtual Hd7 s13(void *);
  virtual void s14(void *, void *);
  virtual void s15();
  virtual void s16(void *);
  virtual void s17();
  virtual void s18();
  virtual void s19();
  virtual Rc7 s20(void *);
  virtual Str7 s21();
  virtual int s22();
  virtual int s23();
  virtual double s24();
  virtual void s25();
  virtual void s26();
  virtual void s27();
  virtual void s28();
  virtual void s29();
  virtual void s30();
  virtual void s31();
  virtual void s32();
  virtual void s33();
  virtual void s34();
  virtual void s35();
  virtual void s36();
  virtual void s37();
  virtual int s38(void *);
  virtual void s39();
  virtual void s40();
  virtual int *s41();
  virtual void s42(void *);
  virtual void s43();
  virtual void s44();
  virtual int s45(void *, void *, void *);
};
static inline void grab7(Hd7 &h, char *q, void *out) {
  int a = Q7(q, 4);
  int *v = *(int **)(a + 4);
  h.p = (Vo *)v[2]; h.c = (int *)v[3];
  if (h.c) ++*h.c;
  int b = *(int *)(a + 4);
  HandleListErase(out, q, &b);
}

/* --- f_0502bc: native-call marshalling --- */
void *f_04ebf4(void *, int);
extern char *D_1a2c08[5]; extern char *D_1a2e60[5]; extern char ASIntegerVtable[]; extern char ASFloatVtable[];
extern void *D_1a2e74[];
struct T5 { char *w[5]; };
struct Cb {
  virtual void c0(); virtual void c1(); virtual int c2(int); virtual int c3(int, int); virtual float c4(int);
  virtual void c5(int, int); virtual void c6(int, float);
};
struct ObI {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObI(int v) { Q7(this, 4) = 0; Q7(this, 0) = (int)ASIntegerVtable; Q7(this, 8) = v; }
};
struct ObF {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObF(float v) { double d = v; Q7(this, 0) = (int)ASFloatVtable; *(double *)((char *)this + 8) = d; Q7(this, 4) = 0; }
};
struct Pr7 {
  void *p; int *cnt;
  Pr7(void *o) { p = o; cnt = 0; if (o) { cnt = (int *)SwgHeapAlloc(4); *cnt = 1; } }
  ~Pr7() { SwgHandleReset(this); }
};
struct Ar { Vo *o; int x; };

/* @draft 0x0502bc us f_0502bc
   WHAT IT DOES: marshals the arguments of a native call: for the descriptor's kind (0..4, at +12) it reads the argument format string, gathers the call's arguments (objects at +52, count at +48) into a temporary word buffer, converting 'I' arguments through virtual slot 23 and 'F' ones through slot 24 (double to float), then dispatches on the kind to one of five virtual methods of the target object at +60 (void/int/float results, optionally with a float parameter), frees the buffer and wraps the result by the kind's return format ('I' as a 16-byte integer object, 'F' as a 20-byte float object, otherwise an empty handle).
   Remaining difference: not scored beyond the draft; stack layout of the format tables and register allocation unmatched. */
Pr7 f_0502bc(char *args, int unused, char *desc) {
  unsigned kind = Q7(desc, 12);
  if (kind < 5) {
    T5 af = *(T5 *)D_1a2c08;
    T5 rf = *(T5 *)D_1a2e60;
    float fv = 0;
    int iv = 0;
    int *buf = 0;
    int n = Q7(args, 48);
    if (n > 0) {
      buf = (int *)f_04ebf4(args, n * 4);
      int *w = buf;
      for (int i = 0; i < Q7(args, 48); i++) {
        int c = af.w[kind][i];
        if (c == 73) {
          *w++ = (*(Ar **)(args + 52))[i].o->s23();
        } else if (c == 70) {
          *(float *)w++ = (float)(*(Ar **)(args + 52))[i].o->s24();
        }
      }
    }
    Cb *t = *(Cb **)(args + 60);
    if (t) {
      switch (kind) {
        case 0: t->c5(buf[0], buf[1]); break;
        case 1: iv = buf[1]; t->c6(buf[0], *(float *)&iv); break;
        case 2: iv = t->c2(buf[0]); break;
        case 3: fv = t->c4(buf[0]); break;
        case 4: iv = t->c3(buf[0], buf[1]); break;
      }
    }
    if (buf) SwgHeapFree((char *)buf - 4);
    int c = rf.w[kind][0];
    if (c == 70) return Pr7(new ObF(fv));
    if (c == 73) return Pr7(new ObI(iv));
  }
  return Pr7(0);
}

/* --- f_04e1a0: constructor of the player core object --- */
void f_04ec74(void *, void *); void f_04eda0(void *); void f_04ee08(void *, void *);
extern char ASContextVtable[]; extern char SwgASContextBaseVtable[];
struct Hn { int *p; int *c; Hn() { p = 0; c = 0; } ~Hn() { SwgHandleReset(this); } };
struct Ent7 { int a, b, c, d; Ent7() { a = 0; b = -1; c = 0; d = 0; } };
struct NdA { int a, b, c, d, e; };
struct TrA {
  int pad; NdA *h; int n;
  TrA() { pad = 0; h = (NdA *)SwgHeapAlloc(20); h->b = 0; n = 0; h->c = (int)h; h->a = 0; h->d = (int)h; }
  ~TrA() {
    if (n) { f_04ec74(this, (void *)h->b); n = 0; h->c = (int)h; h->b = 0; h->d = (int)h; }
    SwgHeapFree(h);
  }
};
struct TrB {
  int pad; int *h;
  TrB() { h = (int *)SwgHeapAlloc(16); h[1] = (int)h; h[0] = (int)h; }
  ~TrB() { f_04eda0(this); SwgHeapFree((void *)h); }
};
struct TrC {
  int pad; int *h; int n;
  TrC() { h = 0; h = (int *)SwgHeapAlloc(44); h[1] = 0; n = 0; h[2] = (int)h; h[0] = 0; h[3] = (int)h; }
  ~TrC() {
    if (n) { f_04ee08(this, (void *)h[1]); n = 0; h[2] = (int)h; h[1] = 0; h[3] = (int)h; }
    SwgHeapFree(h);
  }
};
struct TrD {
  int pad; int *h;
  TrD() { h = (int *)SwgHeapAlloc(16); h[1] = (int)h; h[0] = (int)h; }
  ~TrD() { SwgHeapFree(h); }
};
struct CoreB { void *vt; CoreB() { vt = SwgASContextBaseVtable; } ~CoreB() {} };
struct Core : CoreB {
  TrA tree8; Ent7 ent[14]; char u1[16];
  Hn h264, h272, h280, h288; Hn arr[4];
  TrB t328; TrB t340; TrC t348; TrD t364; Hn h372; int w380, w384;
  inline __attribute__((always_inline)) Core() { vt = ASContextVtable; w384 = 0; w380 = 0; }
};
inline void *operator new(unsigned, void *p) throw() { return p; }

/* @draft 0x04e1a0 us f_04e1a0
   WHAT IT DOES: constructs the player core object in place: sets its vtable, builds the empty tree at +8, the fourteen {0,-1,0,0} slot records at +24, the counted-handle members at +264..+288 and the four-handle array at +296, the empty trees at +328, +340, +348 and +364, and the handle and words at +372..+384.
   Remaining difference: not scored beyond the draft; the exception cleanup pads are generated from member destructors and are not matched. */
void f_04e1a0(void *self) { new (self) Core; }

/* --- f_04f940: emits the dotted names of a list of owners --- */
void HandleListInsert(void *, void *, void *, void *); void f_05e4a8(void *, void *); int f_15c098(int, int);
void RbTreeIteratorIncrement(void *);
extern char ASNullVtable[]; extern char ASStringVtable[];
struct ObN {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObN() { Q7(this, 0) = (int)ASNullVtable; Q7(this, 4) = 0; }
};
struct Ob37 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  Ob37(void *path) {
    Em7 e;
    Q7(this, 0) = (int)ASStringVtable; Q7(this, 16) = -1; Q7(this, 4) = 0;
    *((char *)this + 8) = 1;
    Q7(this, 12) = 0; Q7(this, 24) = 0;
    f_05e4a8((char *)this + 28, path);
  }
};

/* --- f_04f428: register a record with its owner, falling back to the local map --- */
void f_05dff0(void *, void *, void *); void f_05e068(void *, void *, void *, void *); int TaggedIteratorLess(void *, void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"); extern char ASPropertyHandlerTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE15PropertyHandlerE");
static inline bool eqk(int *a, int *b) {
  int x = a[1], y = b[1];
  if (x == -1 && y == -1) return a[3] == b[3];
  if (x == -1 || y == -1) return false;
  return x == y;
}

/* @draft 0x04f428 us f_04f428
   WHAT IT DOES: offers the record (four words) and a counted handle to the owner at +4 through its virtual slot 45; when the owner accepts, returns 1 at once. Otherwise finds the record's key in the map at +8 (inserting {record, empty handle} when absent), stores the handle in the entry, and, if the handle's object (virtual slot 10) carries an identical registration key at +152, casts the handle's object with __dynamic_cast and reports it through virtual slot 12 of this object (or the result of the handle's virtual slot 11 when there is no cast). Always returns 1.
   Remaining difference: not scored beyond the draft; handle copies and landing pads are open-coded, register allocation unmatched. */
int f_04f428(Vo *self, int *rec, Hd7 *h) {
  bool found = false;
  {
    Hd7 hc; hc.p = h->p; hc.c = h->c; if (hc.c) ++*hc.c;
    if (Q7(self, 4)) {
      Hd7 c; c.p = hc.p; c.c = hc.c; if (c.c) ++*c.c;
      int r = ((Vo *)Q7(self, 4))->s45(self, rec, &c);
      found = r != 0;
    }
  }
  if (found) return 1;
  char *tr = (char *)self + 8;
  char *it; f_05dff0(&it, tr, rec);
  char *end = *(char **)(tr + 4);
  if (it == end || TaggedIteratorLess(rec, it + 16)) {
    int pair[6]; char *hint = it, *res;
    pair[0] = rec[0]; pair[1] = rec[1]; pair[2] = rec[2]; pair[3] = rec[3]; pair[4] = 0; pair[5] = 0;
    f_05e068(&res, tr, &hint, pair);
    it = res;
    SwgHandleReset(&pair[4]);
  }
  char *dst = it + 32;
  if (dst != (char *)h) {
    SwgHandleReset(dst);
    Q7(it, 32) = (int)h->p; Q7(it, 36) = (int)h->c;
    if (h->c) ++*h->c;
  }
  Vo *o = h->p->s10();
  if (o) {
    int *k = (int *)((char *)o + 152);
    if (eqk(k, rec)) {
      void *x = 0;
      if (h->p) x = __dynamic_cast(h->p, ASVariableTypeInfo, ASPropertyHandlerTypeInfo, 0);
      if (x) self->s12(x); else self->s12(h->p->s11());
    }
  }
  return 1;
}

/* --- f_04d8a4: allocator dump --- */
int iprintf(const char *, ...); void f_126f1c(const char *);
extern char D_1a2c28[], D_1a2c38[], D_1a2c40[], D_1a2c48[], D_1a2c54[], D_1a2c64[], D_1a2c74[], D_1a2c80[], D_1a2c8c[];
extern char D_1a2c94[], D_1a2ca0[], D_1a2cb0[], D_1a2cc0[], D_1a2cd0[], D_1a2ce4[], D_1a2cf4[];
extern unsigned D_291424; extern int D_291744, D_291420, D_291668, D_29166c;
extern int **D_291690; extern int *D_291410; extern int *D_29174c;

/* @draft 0x04d8a4 us f_04d8a4
   WHAT IT DOES: prints a dump of the "lwalloc" small-block allocator: for every size class the free-list length and bytes held, then each free block address, then the used list and the leak list with each block's size (rounded to the class size plus a 16-byte header), and finally the allocator statistics (total, max used, header, free, used and leak byte counts).
   Remaining difference: not scored beyond the draft; list-walk loop shapes and register allocation unmatched. */
void f_04d8a4(void) {
  int freeb = 0, usedb = 0, leakb = 0;
  unsigned i;
  int *p;
  f_126f1c(D_1a2c28);
  f_126f1c(D_1a2c38);
  if (D_291424) {
    for (i = 0; i < D_291424; i++) {
      iprintf(D_1a2c48, i);
      int cnt = 0;
      for (p = D_291690[i]; p; p = (int *)*p) cnt++;
      int sz = 1 << (i + D_291744 + 1);
      int tot = (sz + 16) * cnt;
      iprintf(D_1a2c54, sz, 16, cnt, tot);
      freeb += tot;
      for (p = D_291690[i]; p; p = (int *)*p) iprintf(D_1a2c64, p);
    }
  }
  f_126f1c(D_1a2c40);
  for (p = D_291410; p; p = (int *)*p) {
    iprintf(D_1a2c74, p, p[2]);
    unsigned n = p[2];
    int sz = (n + 15) & -16;
    if (n < D_291424) sz = 1 << (n + D_291744 + 1);
    iprintf(D_1a2c80, sz, 16);
    usedb += sz + 16;
  }
  f_126f1c(D_1a2c8c);
  for (p = D_29174c; p; p = (int *)*p) {
    iprintf(D_1a2c74, p, p[2]);
    unsigned n = p[2];
    int sz = (n + 15) & -16;
    if (n < D_291424) sz = 1 << (n + D_291744 + 1);
    iprintf(D_1a2c80, sz, 16);
    leakb += sz + 16;
  }
  f_126f1c(D_1a2c94);
  iprintf(D_1a2ca0, D_291420);
  iprintf(D_1a2cb0, D_291420 - D_291668);
  iprintf(D_1a2cc0, D_291424 << 2);
  iprintf(D_1a2cd0, freeb, D_29166c);
  iprintf(D_1a2ce4, usedb);
  iprintf(D_1a2cf4, leakb);
}

/* --- f_05152c: unregister an object from the player --- */
void f_05f56c(void *, void *, void *); void f_05f1f4(void *, void *, void *); void f_05f238(void *, void *, void *, void *);
void f_05f5dc(void *, void *, void *); void *f_05cc58(void *, void *, void *, void *);
extern char ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");
/* find the node for *kp in the tree, inserting a default entry (key, 4 zero-ish words, empty handle) when absent */
static inline char *slot7(char *tree, int *kp) {
  char *it;
  f_05f1f4(&it, tree, kp);
  char *end = *(char **)(tree + 4);
  if (it == end || (unsigned)*kp < (unsigned)Q7(it, 16)) {
    int tmp[6]; char *hint = it, *res;
    tmp[0] = 0; tmp[1] = -1; tmp[2] = 0; tmp[3] = 0;
    SwgHandleInit(&tmp[4], 0);
    int pr[7];
    pr[0] = *kp; pr[1] = tmp[0]; pr[2] = tmp[1]; pr[3] = tmp[2]; pr[4] = tmp[3]; pr[5] = tmp[4]; pr[6] = tmp[5];
    if (pr[6]) ++*(int *)pr[6];
    f_05f238(&res, tree, &hint, pr);
    it = res;
    SwgHandleReset(&pr[5]);
    SwgHandleReset(&tmp[4]);
  }
  return it;
}

/* --- f_050018: rebuild the name-to-id map from the owner's name table --- */
void f_05e7bc(void *, void *, void *); void f_05e834(void *, void *, void *, void *); void f_04ee68(void *, void *);

/* --- f_053e2c --- */
extern char ASUndefinedVtable[];
struct ObM {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObM() { Q7(this, 0) = (int)ASUndefinedVtable; Q7(this, 4) = 0; }
};

/* --- f_05582c --- */

/* --- f_054574 --- */
extern char ASBooleanVtable[]; extern unsigned char D_1d2dc8[];
struct ObT {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObT(bool b) { Q7(this, 0) = (int)ASBooleanVtable; Q7(this, 4) = 0; *((char *)this + 8) = b; }
};

/* --- f_0555d4 --- */

/* --- f_050754: first-use setup of the root clip --- */
void f_05e980(void); void f_05dc90(void *, void *); void f_05daec(void *); void f_05e6cc(void *, void *, void *);
extern char ASSObjectVtable[]; extern char D_1a2e90[];
struct ObR {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObR() {
    Em7 e;
    Q7(this, 0) = (int)ASSObjectVtable; Q7(this, 4) = 0; Q7(this, 12) = 0;
    int *n = (int *)SwgHeapAlloc(40);
    Q7(this, 12) = (int)n; n[1] = 0;
    Q7(this, 16) = 0; n[2] = (int)n; n[0] = 0; n[3] = (int)n;
  }
};
struct HdR { Vo *p; int *c; HdR(Vo *o) { p = o; c = 0; if (o) { c = (int *)SwgHeapAlloc(4); *c = 1; } } ~HdR() { SwgHandleReset(this); } };

/* --- f_056168 --- */
static inline Hd7 two7(Vo *h, char *self) {
  Hd7 r1 = h->s13(self + 152);
  return r1.p->s13(self + 136);
}

/* --- f_055d80 --- */

/* --- f_054e28 / f_054c08 --- */

/* --- f_054358 / f_0547d0 / f_0549ec: member-pointer predicate wrappers --- */
extern char D_1a2fc4[], D_1a2fcc[], D_1a2fd4[];
typedef char (Vo::*Pm7)(Vo *);
struct Rf7 { void *p; int *c; Rf7(void *o) { SwgHandleInit(this, o); } ~Rf7() { SwgHandleReset(this); } };
struct ObT2 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObT2(char b) { Q7(this, 0) = (int)ASBooleanVtable; *((char *)this + 8) = b; Q7(this, 4) = 0; }
};

/* --- f_055bc0 --- */
int f_05aaf8(void *, void *, void *, void *);

/* --- f_055fa4 --- */

}
}

/* ---- swg7a ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg7a: untagged functions of the SWG player (big_e, big_a). */

namespace swg7a {
extern "C" {
void *SwgObjectNew(unsigned n);
void SwgHandleInit(void *self, void *a1);
void SwgObjectDelete(void *);
void SwgHandleReset(void *);
void SwgHandleAssign(void *, void *);
void f_05e6cc(void *, int, void *);
void f_15f1e8(void *, float *, float *);
void f_15f238(void *, float *, float *);
void SwgStringRelease(void *);
void f_05e4a8(void *, void *);
void f_05fadc(void *, void *);
void f_05a3e8(void *, const char *, void *);
char *f_05f0b8(void *, void *);
char *f_15c098(void *, int, int);
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char D_291400[], ASStringVtable[], D_1a2e9c[], D_1a2ea0[];
int f_15c0f0(int, int);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void f_06b050(void *, int);
void f_15fb50(void *, int);
void f_05f6a8(void *, unsigned, void *);
void f_05f954(void *, void *, void *);
void f_05f998(void *, void *, void *, void *);
void f_04e6d0(void *);
void f_0604dc(void *);
void f_05b780(void *, int);
void f_06053c(void *, void *, void *);
void *SwgHeapAlloc(unsigned n);
extern char ASSObjectVtable[], ASFunctionVtable[];
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASSoundObjectTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectE"), ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");
extern char ASFloatVtable[], D_1a35bc[], D_1a35c0[];
}

struct Rf {
    int a, b;
    Rf() {}
    Rf(void *p) { SwgHandleInit(this, p); }
    ~Rf() { SwgHandleReset(this); }
    Rf &operator=(const Rf &o) { SwgHandleAssign(this, (void *)&o); return *this; }
};
struct NumD {
    void *vt; int z; double d;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    NumD(double x) { vt = (void *)ASFloatVtable; d = x; z = 0; }
};
struct VA { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8(); virtual void *v9(); };
struct VB { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual Rf v13(void *k); virtual void v14(void *k, const Rf &r); };
struct VC { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23(); virtual double v24(); };

struct Tmp16 { int w[4]; ~Tmp16() {} };
struct StrT {
    char *p;
    StrT() {}
    ~StrT() { SwgStringRelease(this); }
    StrT &operator=(const StrT &o) { f_05fadc(this, (void *)&o); return *this; }
};
extern "C" {
StrT f_05a44c(const char *, const StrT &);
StrT f_05a578(const StrT &, const StrT &);
}
struct NameStr : StrT {
    NameStr(char *node, Tmp16 &tg) {
        if (*(int *)(node + 4) == -1) {
            f_05e4a8(this, node + 12);
        } else {
            f_05a3e8(this, f_15c098(((void **)*(void **)node)[1], 7, *(int *)(node + 4)), &tg);
        }
    }
};
struct It4 { int *p; It4() {} It4(const It4 &o) { p = o.p; } };
struct Pr { int k, v; };
struct ObjBase { void *vt; int z; unsigned char b; int w[4]; ~ObjBase() { SwgVariableBase_base_dtor(this); } };
struct ObjS : ObjBase {
    StrT s;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    ObjS(StrT &a) {
        vt = ASStringVtable; b = 1; w[0] = -1;
        z = 0; w[1] = 0; w[2] = 0; w[3] = 0;
        f_05e4a8(&s, &a);
    }
};
struct Key4 { int a, b, c, d; };
struct ObjR : ObjBase {
    StrT s;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    void fin(const Key4 &k) {
        Tmp16 g;
        vt = ASStringVtable; z = 0; b = 0;
        w[0] = k.a; w[1] = k.b; w[2] = k.c; w[3] = k.d;
        char *e = D_291400;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(e + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        s.p = e + 12;
    }
    ObjR(char *self, char *v) {
        Key4 k;
        k.a = *(int *)(self + 40); k.b = f_15c0f0(*(int *)(self + 56), *(int *)(v + 164)); k.c = 0; k.d = 0;
        fin(k);
    }
    ObjR(char *self) {
        Key4 k;
        f_05e6cc(&k, *(int *)(self + 40), D_1a2e9c);
        fin(k);
    }
};
struct ObjSt : ObjS {
    ObjSt(StrT &a) : ObjS(a) {}
    ~ObjSt() { vt = ASStringVtable; }
};
struct VS { virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual StrT v21(); };
struct B8c0 { void *vt; int x; B8c0() { vt = ASSObjectVtable; x = 0; } ~B8c0() { SwgVariableBase_base_dtor(this); } };
struct M6d0 {
    int w8; int *hdr; int cnt; int w20;
    M6d0() {
        hdr = 0;
        int *nd = (int *)SwgHeapAlloc(40);
        hdr = nd; nd[1] = 0;
        nd[2] = (int)nd; cnt = 0; nd[3] = (int)nd; nd[0] = 0;
    }
    ~M6d0() { f_04e6d0(this); }
};
struct Mid : B8c0 { M6d0 m; ~Mid() __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev"); };
struct VecM { int pad; int *b, *e, *c; ~VecM() { f_0604dc(this); } };
struct Fin6b4 : Mid {
    int a24, a28;
    VecM vec;
    Fin6b4(int a1, int a2, int n, unsigned char *p) __attribute__((always_inline));
};
inline Fin6b4::Fin6b4(int a1, int a2, int n, unsigned char *p) {
    vt = ASFunctionVtable;
    a24 = a1; a28 = a2;
    vec.b = 0; vec.e = 0; vec.c = 0;
    f_05b780(&vec, n);
    for (int i = 0; i < n; i++) {
        int val = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
        p += 4;
        if (vec.e == vec.c) {
            f_06053c(&vec, vec.e, &val);
        } else {
            if (vec.e) *vec.e = val;
            vec.e++;
        }
    }
}
inline void *operator new(unsigned, void *p) { return p; }

extern "C" {
/* @implements 0x0682fc us f_0682fc
   WHAT IT DOES: looks up two keyed values (D_1a35bc, D_1a35c0) in the object's table through its virtual getter, and when the first yields a handle, reads two doubles from it, builds two boxed double values and stores them under the keys through the object's virtual setter; always returns an empty handle. */
Rf f_0682fc(char *self)
{
    VA *va = *(VA **)(self + 44);
    void *s0 = va->v9();
    char k1[16];
    f_05e6cc(k1, *(int *)(self + 40), D_1a35bc);
    Rf h(0);
    VB *vb = **(VB ***)(self + 52);
    h = vb->v13(k1);
    if (!h.a) return Rf(0);
    float fa = (float)((VC *)h.a)->v24();
    char k2[16];
    f_05e6cc(k2, *(int *)(self + 40), D_1a35c0);
    vb = **(VB ***)(self + 52);
    h = vb->v13(k2);
    if (!h.a) return Rf(0);
    float fb = (float)((VC *)h.a)->v24();
    f_15f1e8(s0, &fa, &fb);
    VB *p1 = **(VB ***)(self + 52);
    p1->v14(k1, Rf(new NumD(fa)));
    VB *p2 = **(VB ***)(self + 52);
    p2->v14(k2, Rf(new NumD(fb)));
    return Rf(0);
}
/* @implements 0x067ebc us f_067ebc
   WHAT IT DOES: looks up two keyed values (D_1a35bc, D_1a35c0) in the object's table through its virtual getter, and when the first yields a handle, reads two doubles from it, builds two boxed double values and stores them under the keys through the object's virtual setter; always returns an empty handle. */
Rf f_067ebc(char *self)
{
    VA *va = *(VA **)(self + 44);
    void *s0 = va->v9();
    char k1[16];
    f_05e6cc(k1, *(int *)(self + 40), D_1a35bc);
    Rf h(0);
    VB *vb = **(VB ***)(self + 52);
    h = vb->v13(k1);
    if (!h.a) return Rf(0);
    float fa = (float)((VC *)h.a)->v24();
    char k2[16];
    f_05e6cc(k2, *(int *)(self + 40), D_1a35c0);
    vb = **(VB ***)(self + 52);
    h = vb->v13(k2);
    if (!h.a) return Rf(0);
    float fb = (float)((VC *)h.a)->v24();
    f_15f238(s0, &fa, &fb);
    VB *p1 = **(VB ***)(self + 52);
    p1->v14(k1, Rf(new NumD(fa)));
    VB *p2 = **(VB ***)(self + 52);
    p2->v14(k2, Rf(new NumD(fb)));
    return Rf(0);
}
/* @draft 0x068ff8 us f_068ff8
   WHAT IT DOES: builds a dotted path string for an object: starts from an empty string, walks the parent chain from the object's first link (virtual slot 9 of the object at +44), and for each parent looks up its record in the map at +348 of the owner, takes its stored name or the name built from the id (f_15c098/f_05a3e8), joins it with a separator ("." style D_1a2ea0 when more parents follow, D_1a2e9c otherwise) in front of the string built so far, and finally returns a new 32-byte string object (vtable ASStringVtable) holding the result, wrapped in a handle.
   Remaining difference: the compiler threads the s0==0 separator test into a duplicated loop tail, and the string temporaries take s3..s5 in a different order. */
Rf f_068ff8(char *self)
{
    StrT r;
    {
        char *e = D_291400;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(e + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        r.p = e + 12;
    }
    VA *va = *(VA **)(self + 44);
    char *s0 = (char *)va->v9();
    if (s0) {
        do {
            int key = (int)s0;
            s0 = *(char **)(s0 + 20);
            char *node = f_05f0b8(*(char **)(self + 40) + 348, &key);
            Tmp16 tg;
            r = f_05a578(f_05a44c(s0 ? D_1a2ea0 : D_1a2e9c, NameStr(node, tg)), r);
        } while (s0);
    }
    return Rf(new ObjS(r));
}
/* @draft 0x068588 us f_068588
   WHAT IT DOES: takes the first parent of the object (virtual slot 9 of the object at +44) and returns a handle to a new 32-byte string object (vtable ASStringVtable) holding an empty string and a four-word record: when the parent's id at +164 is set the record is {object's key at +40, f_15c0f0(object's table at +56, id), 0, 0}, otherwise it is built by f_05e6cc from the key and D_1a2e9c.
   Remaining difference: landing pads and frame (retail 560 bytes, the build 464). */
Rf f_068588(char *self)
{
    VA *va = *(VA **)(self + 44);
    char *v = (char *)va->v9();
    if (*(int *)(v + 164) != -1)
        return Rf(new ObjR(self, v));
    return Rf(new ObjR(self));
}
/* @draft 0x067024 us f_067024
   WHAT IT DOES: when the object has a parent at +44 that casts (__dynamic_cast) to the target type, builds a string through virtual slot 21 of the object's helper at +52, puts it in a temporary string object (vtable ASStringVtable, flag 1, id -1), copies the temporary's flag byte and four words into the target at +24 and assigns its string to the target's string at +52 (f_05fadc), then destroys the temporary; always returns an empty handle.
   Remaining difference: block order (retail places the shared empty-handle return before the body), s0/s1 swapped, 8 bytes of size. */
Rf f_067024(char *self)
{
    char *p = *(char **)(self + 44);
    if (!p) return Rf(0);
    char *t = (char *)__dynamic_cast(p, ASVariableTypeInfo, ASSoundObjectTypeInfo, 0);
    if (!t) return Rf(0);
    VS *vs = **(VS ***)(self + 52);
    StrT str = vs->v21();
    ObjSt o(str);
    *(unsigned char *)(t + 32) = o.b;
    *(int *)(t + 28) = o.z;
    *(int *)(t + 36) = o.w[0]; *(int *)(t + 40) = o.w[1];
    *(int *)(t + 44) = o.w[2]; *(int *)(t + 48) = o.w[3];
    f_05fadc(t + 52, &o.s);
    return Rf(0);
}
/* @draft 0x068e6c us f_068e6c
   WHAT IT DOES: when the object has a non-zero parent at +20, finds the parent in the owner's list at +348, narrows it with a checked cast, frees the previous entry of its slot vector at the given index (f_15fb50), removes the object from the parent (f_06b050), then stores the object into that slot (growing the vector as needed) and records the index in the parent's map at +48. */
void f_068e6c(char *self, char *obj, unsigned idx)
{
    int k = *(int *)(obj + 20);
    if (k) {
    char *n = f_05f0b8(self + 348, &k);
    void *pa0 = *(void **)(n + 16);
    char *par = 0;
    if (pa0) par = (char *)__dynamic_cast(pa0, ASVariableTypeInfo, ASMovieClipTypeInfo, 0);
    char *vec = par + 32;
    void *sl = 0;
    if (idx < (unsigned)((*(int *)(vec + 8) - *(int *)(vec + 4)) >> 2))
        sl = ((void **)*(void **)(par + 36))[idx];
    if (sl) f_15fb50(sl, 0);
    f_06b050(par, (int)obj);
    char *ko = obj;
    if (!(idx < (unsigned)((*(int *)(vec + 8) - *(int *)(vec + 4)) >> 2))) {
        int z = 0;
        f_05f6a8(vec, idx + 1, &z);
    }
    (*(char ***)(par + 36))[idx] = ko;
    char *m = par + 48;
    It4 i0; It4 i16; It4 i32; It4 i48; Pr p64; It4 i80;
    f_05f954(&i0, m, &ko);
    int *hd = *(int **)(m + 4);
    i16.p = hd;
    int *t = i0.p;
    if (t == hd || (unsigned)ko < (unsigned)t[4]) {
        p64.k = (int)ko; p64.v = 0;
        i80.p = t;
        i48.p = t;
        f_05f998(&i32, m, &i80, &p64);
        i0.p = i32.p;
        t = i0.p;
    }
    t[5] = idx;
    }
}
/* @draft 0x06b4a4 us f_06b4a4
   WHAT IT DOES: constructor of a table object: stores the vtables ASSObjectVtable then ASFunctionVtable, builds an empty 40-byte tree header node (SwgHeapAlloc), keeps the two leading arguments at +24 and +28, reserves room (f_05b780) for count entries in the vector at +32 and fills it with count little-endian 32-bit words read from the byte pointer, using f_06053c when the vector is full.
   Remaining difference: landing-pad block layout (12 bytes) and a smaller frame than retail's 80 bytes. */
void f_06b4a4(void *self, int a1, int a2, int n, unsigned char *p)
{
    new (self) Fin6b4(a1, a2, n, p);
}
}
}

/* ---- swg8a ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment by worker swg8a. */
namespace swg8a {
template <class T> static inline T &Y(void *p, int o) { return *(T *)((char *)p + o); }
#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"
static inline float VCos(float a) {
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvcos.s S401, S400\n\tsv.s S401, %0" VFPU_END : "=m"(r) : "m"(a) : "memory");
    return r;
}
static inline float VSin(float a) {
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvsin.s S401, S400\n\tsv.s S401, %0" VFPU_END : "=m"(r) : "m"(a) : "memory");
    return r;
}
extern "C" {
void *SwgHeapAlloc(unsigned);
void f_04b724(void *);
int SwgDataIsValid(void *);
void f_04e694(void *, void *);
void f_15b170(void *, void *, void *, void *, void *, void *, void *, int, int);
void f_15ba88(void *);
void f_15ba34(void *, void *);
void f_04e1a0(void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void f_04ea4c(void *, void *, void *);
void *f_04ebf4(void *, int);
unsigned strlen(const char *);
extern int SwgMemoryVtable, AnCSwgRendererVtable, AnCSwgSoundControllerVtable, AnCSwgCallBackVtable, AnCASContextVtable, ASSObjectVtable, ASPropertyHandlerVtable, AnCASContextSWGHandlerVtable;
extern int D_1a2be8[5], D_1a2c08[5];
extern char D_1a3b18[], D_1a3b64[];
extern int D_24100c;
void f_046620(void *, int);
void f_04637c(void *, int);
void f_04639c(void *);
int f_07dacc(int, int, void *, int);
void f_0463a4(void *, int, int, int, int, int, int, int, int, int, int, float, float, float, float);
extern float D_1a2b10, D_1a2b50, D_1a2b54, D_1a2b58, D_1a2b7c, D_1a2b80, D_1a2b84, D_1a2b88, D_1a2b8c, D_1a2b90;

/* @draft 0x04a648 us SwgMovieCreate
   WHAT IT DOES: builds a player movie instance: allocates its three holder objects (when not supplied), creates the 332-byte movie object, optionally builds a 68-byte text-style record with five 16-byte entries from two constant tables, and copies the two index arrays of the source data into the holder.
   Remaining difference: transcribed with plain pointer arithmetic; exception landing pads and exact register allocation not reproduced. */
int SwgMovieCreate(char *out, char *data, int x, int unused, char *t0, char *t1, char *t2) {
    f_04b724(out);
    if (!data || !SwgDataIsValid(data)) return 0;
    int *s6 = (int *)SwgHeapAlloc(80);
    s6[0] = (int)&SwgMemoryVtable;
    Y<int>(s6, 16) = 0; Y<int>(s6, 20) = 0; Y<int>(s6, 24) = 0;
    Y<int>(s6, 32) = 0; Y<int>(s6, 36) = 0; Y<int>(s6, 40) = 0;
    char buf[64];
    f_04e694((char *)s6 + 44, buf);
    char *h2;
    if (!t2) {
        Y<int>(out, 4) = 1;
        h2 = 0;
        char *p = (char *)SwgHeapAlloc(32);
        if (p) {
            h2 = p;
            Y<int>(p, 0) = (int)&AnCSwgRendererVtable;
            Y<int>(p, 24) = (int)&D_24100c;
            Y<int>(p, 20) = 0;
        }
        Y<int>(h2, 28) = Y<int>(out, 28);
    } else {
        h2 = t2;
        Y<int>(out, 4) = 0;
    }
    char *s1;
    if (!t1) {
        Y<int>(out, 8) = 1;
        s1 = 0;
        char *p = (char *)SwgHeapAlloc(16);
        if (p) { s1 = p; Y<int>(p, 0) = (int)&AnCSwgSoundControllerVtable; }
        Y<int>(s1, 12) = 0; Y<int>(s1, 8) = 0;
    } else {
        s1 = t1;
        Y<int>(out, 8) = 0;
    }
    char *s4;
    if (!t0) {
        Y<int>(out, 12) = 1;
        s4 = 0;
        char *p = (char *)SwgHeapAlloc(28);
        if (p) { s4 = p; Y<int>(p, 0) = (int)&AnCSwgCallBackVtable; }
        Y<int>(s4, 16) = 0;
        Y<int>(s4, 20) = 0;
        Y<int>(s4, 16) = Y<int>(out, 28);
        Y<int>(s4, 8) = 0; Y<int>(s4, 12) = 0; Y<int>(s4, 24) = 0;
    } else {
        s4 = t0;
        Y<int>(out, 12) = 0;
    }
    char *s2 = 0;
    char *m = (char *)SwgHeapAlloc(332);
    if (m) {
        f_15b170(m, s6, data, h2, s1, 0, s4, 60, 0);
        s2 = m;
    }
    if (Y<int>(Y<char *>(s2, 12), 40) & 1) {
        char *q = (char *)SwgHeapAlloc(400);
        Y<int>(q, 0) = 400;
        char *r = q + 4;
        f_04e1a0(r);
        Y<int>(q, 4) = (int)&AnCASContextVtable;
        Y<int>(r, 388) = 0;
        Y<char>(r, 392) = 0;
        f_15ba34(s2, r);
    }
    {
        char *a0 = Y<char *>(s2, 232);
        char *found = 0;
        if (a0) found = (char *)__dynamic_cast(a0, D_1a3b18, D_1a3b64, 0);
        if (found) {
            int s6o = Y<int>(out, 28);
            char *p = (char *)SwgHeapAlloc(68);
            char *s0 = p + 12, *s5 = p + 4;
            Y<int>(p, 0) = 68;
            Y<int>(p, 4) = (int)&ASSObjectVtable;
            Y<int>(s5, 4) = 0;
            Y<int>(s0, 4) = 0;
            char *n = (char *)SwgHeapAlloc(40);
            Y<char *>(s0, 4) = n;
            Y<int>(n, 4) = 0;
            Y<int>(s5, 0) = (int)&ASPropertyHandlerVtable;
            Y<char *>(Y<char *>(s0, 4), 8) = Y<char *>(s0, 4);
            Y<int>(s0, 8) = 0;
            Y<char *>(Y<char *>(s0, 4), 12) = Y<char *>(s0, 4);
            char b2[16], b3[16], b4[16];
            Y<int>(n, 0) = 0;
            f_04ea4c(s5 + 24, b2, b3);
            int ta[5], tb[5];
            for (int k = 0; k < 5; k++) ta[k] = D_1a2be8[k];
            for (int k = 0; k < 5; k++) tb[k] = D_1a2c08[k];
            Y<int>(s5, 0) = (int)&AnCASContextSWGHandlerVtable;
            Y<char *>(found, 388) = s5;
            Y<int>(s5, 60) = s6o;
            Y<int>(s5, 56) = 0;
            char *a5 = (char *)f_04ebf4(s5, 96);
            Y<char *>(s5, 56) = a5;
            int ent[4];
            for (int i = 0; i < 5; i++) {
                const char *str = (const char *)tb[i];
                int len = 0;
                if (str) { len = strlen(str); a5 = Y<char *>(s5, 56); }
                ent[0] = ta[i];
                ent[1] = 2;
                ent[2] = len;
                ent[3] = i;
                int *dst = (int *)(a5 + i * 16);
                dst[0] = ent[0]; dst[1] = ent[1]; dst[2] = ent[2]; dst[3] = ent[3];
            }
            ent[1] = 1; ent[2] = 0; ent[3] = 0; ent[0] = 0;
            Y<int>(a5, 80) = 0;
            Y<int>(a5, 84) = ent[1];
            Y<int>(a5, 88) = ent[2];
            Y<int>(a5, 92) = ent[3];
        }
        f_15ba88(s2);
        int cnt = (Y<int>(s2, 44) - Y<int>(s2, 40)) >> 2;
        if (cnt * (int)0xaaaaaaab > 0) Y<int>(s2, 240) = x;
        Y<char *>(out, 0) = s2;
        if (Y<int>(out, 12)) {
            int n0 = Y<int>(data, 144);
            Y<char *>(s4, 20) = out + 16;
            Y<char *>(s4, 24) = out + 24;
            int off = Y<int>(data, 148);
            if (n0 > 0) {
                int *d = (int *)SwgHeapAlloc(n0 * 4);
                Y<int *>(s4, 8) = d;
                int *src = (int *)(off + data);
                for (int i = 0; i < n0; i++) d[i] = (int)(data + src[i]);
            }
            int n1 = Y<int>(data, 168);
            int off1 = Y<int>(data, 172);
            if (n1 > 0) {
                int *d = (int *)SwgHeapAlloc(n1 * 4);
                Y<int *>(s4, 12) = d;
                int *src = (int *)(off1 + data);
                for (int i = 0; i < n1; i++) d[i] = (int)(data + src[i]);
            }
        }
        return 1;
    }
    return 1;
}

/* @draft 0x04c4c8 us f_04c4c8
   WHAT IT DOES: rotates the four corner points of entry a1 about the point (cx,cy) offset by the entry's first corner, using the vector unit's sine and cosine of the angle, writes the rotated corners into the entry's vertex slots, and stores the scaled min x at +80 and max x plus one at +84.
   The entry pointer is computed in place in s (retail's addu a0,a0,v0): 41 -> 25 words. Remaining difference (25/104): sched1 issues the D_1a2b50 load and the ang multiply before the two corner loads and cx/cy adds (retail: after, so the 172 constant is in v0 not v1), and the min/max block's float registers. */
void f_04c4c8(char *s, int a1, float cx, float cy, float ang) {
    if (Y<int>(s, 32) >= a1) {
        s = Y<char *>(s, 36) + a1 * 172;
        float *f = (float *)s;
        cx = cx + f[23];
        cy = cy + f[27];
        ang = ang * D_1a2b50;
        for (int i = 0; i < 4; i++) {
            float dx = f[23 + i] - cx;
            f[2 + i * 5] = dx * VCos(ang) - (f[27 + i] - cy) * VSin(ang) + cx;
            float dx2 = f[23 + i] - cx;
            f[3 + i * 5] = dx2 * VSin(ang) + (f[27 + i] - cy) * VCos(ang) + cy;
        }
        float lo = f[2];
        if (f[7] < lo) lo = f[7];
        if (f[12] < lo) lo = f[12];
        if (f[17] < lo) lo = f[17];
        *(int *)(s + 80) = (int)(lo * D_1a2b54);
        float hi = f[2];
        if (hi < f[7]) hi = f[7];
        if (hi < f[12]) hi = f[12];
        if (hi < f[17]) hi = f[17];
        *(int *)(s + 84) = (int)((hi + D_1a2b58) * D_1a2b54);
    }
}

/* @draft 0x04cb48 us f_04cb48
   WHAT IT DOES: scales the corner offsets of entry a1 by (sx,sy) about the point (cx,cy), rotates them with the vector unit's sine and cosine of the angle, writes four rotated vertices at +8/+12, +28/+32, +68/+72 and +48/+52, and stores the scaled min x at +80 and max x plus one at +84. 
   The entry pointer is computed in place in s (retail's addu a0,a0,v0): 79 -> 74 words. Remaining: FP register numbering and the order of the corner-offset arithmetic before the first VCos. */
void f_04cb48(char *s, int a1, float cx, float cy, float ang, float sx, float sy) {
    if (Y<int>(s, 32) >= a1) {
        s = Y<char *>(s, 36) + a1 * 172;
        float *f = (float *)s;
        float u0 = -(cx * sx), v0 = -(cy * sy);
        float x0 = f[23], y0 = f[27];
        float u1 = (f[24] - x0) * sx + u0;
        float v1 = (f[29] - y0) * sy + v0;
        cx = cx + x0;
        cy = cy + y0;
        ang = ang * D_1a2b7c;
        float x00 = u0 * VCos(ang) - v0 * VSin(ang) + cx;
        f[2] = x00;
        f[3] = u0 * VSin(ang) + v0 * VCos(ang) + cy;
        float x10 = u1 * VCos(ang) - v0 * VSin(ang) + cx;
        f[7] = x10;
        f[8] = u1 * VSin(ang) + v0 * VCos(ang) + cy;
        float x11 = u1 * VCos(ang) - v1 * VSin(ang) + cx;
        f[17] = x11;
        f[18] = u1 * VSin(ang) + v1 * VCos(ang) + cy;
        float x01 = u0 * VCos(ang) - v1 * VSin(ang) + cx;
        f[12] = x01;
        f[13] = u0 * VSin(ang) + v1 * VCos(ang) + cy;
        float lo = x00;
        if (x10 < lo) lo = x10;
        if (x01 < lo) lo = x01;
        if (x11 < lo) lo = x11;
        *(int *)(s + 80) = (int)(lo * D_1a2b80);
        float hi = x00;
        if (hi < x10) hi = x10;
        if (hi < x01) hi = x01;
        if (hi < x11) hi = x11;
        *(int *)(s + 84) = (int)((hi + D_1a2b84) * D_1a2b80);
    }
}

/* @draft 0x04ce2c us f_04ce2c
   WHAT IT DOES: like f_04cb48 but the rotation centre is the translation point (tx+cx, ty+cy) rather than the entry corner; scales the corner offsets of entry a1 by (sx,sy) about the point (cx,cy), rotates them with the vector unit's sine and cosine of the angle, writes four rotated vertices at +8/+12, +28/+32, +68/+72 and +48/+52, and stores the scaled min x at +80 and max x plus one at +84. 
   The entry pointer is computed in place in s (retail's addu a0,a0,v0): 91 -> 86 words. Remaining: FP register numbering and the order of the corner-offset arithmetic before the first VCos. */
void f_04ce2c(char *s, int a1, float cx, float cy, float ang, float sx, float sy, float tx, float ty) {
    if (Y<int>(s, 32) >= a1) {
        s = Y<char *>(s, 36) + a1 * 172;
        float *f = (float *)s;
        float u0 = -(cx * sx), v0 = -(cy * sy);
        float x0 = f[23], y0 = f[27];
        float u1 = (f[24] - x0) * sx + u0;
        float v1 = (f[29] - y0) * sy + v0;
        float ex = tx + cx;
        float ey = ty + cy;
        ang = ang * D_1a2b88;
        float x00 = u0 * VCos(ang) - v0 * VSin(ang) + ex;
        f[2] = x00;
        f[3] = u0 * VSin(ang) + v0 * VCos(ang) + ey;
        float x10 = u1 * VCos(ang) - v0 * VSin(ang) + ex;
        f[7] = x10;
        f[8] = u1 * VSin(ang) + v0 * VCos(ang) + ey;
        float x11 = u1 * VCos(ang) - v1 * VSin(ang) + ex;
        f[17] = x11;
        f[18] = u1 * VSin(ang) + v1 * VCos(ang) + ey;
        float x01 = u0 * VCos(ang) - v1 * VSin(ang) + ex;
        f[12] = x01;
        f[13] = u0 * VSin(ang) + v1 * VCos(ang) + ey;
        float lo = x00;
        if (x10 < lo) lo = x10;
        if (x01 < lo) lo = x01;
        if (x11 < lo) lo = x11;
        *(int *)(s + 80) = (int)(lo * D_1a2b8c);
        float hi = x00;
        if (hi < x10) hi = x10;
        if (hi < x01) hi = x01;
        if (hi < x11) hi = x11;
        *(int *)(s + 84) = (int)((hi + D_1a2b90) * D_1a2b8c);
    }
}

}
}

/* ---- swg8c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 4, worker swg8c */
namespace swg8c {
extern "C" {

void SwgHandleReset(void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
struct Ref {
    char *p;
    int *rc;
    ~Ref() { SwgHandleReset(this); }
};

void f_05e4a8(void *, void *) throw();
void SwgHeapFreeNoThrow(void *s, void *tag);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char D_1a4d14[];
struct G2 { int w[4]; ~G2() {} };
struct Str {
    char *p;
    Str() {}
    Str(Str &a) { f_05e4a8(this, &a); }
    Str(const Str &a) { f_05e4a8(this, (Str *)&a); }
    ~Str() {
        G2 g;
        char *s0 = p;
        char *s2 = s0 - 12;
        int intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    }
};
typedef Str (*VFs)(char *);
static inline void *vf8(void *p, int i) { return (*(void ***)p)[i]; }
int f_15e078(int, char *);

void *memmove(void *, const void *, unsigned);
void *SwgHeapAlloc(int);
void SwgHeapFree(void *);
void f_06544c(unsigned *, unsigned *, const unsigned *);
unsigned *f_06547c(unsigned *, unsigned, const unsigned *);
unsigned *f_0618ec(unsigned *, unsigned, const unsigned *);
struct Vec8 { int pad; unsigned *b, *e, *c; };
inline const unsigned &mx8(const unsigned &a, const unsigned &b) { if (a < b) return b; return a; }
struct It { char *n; It() {} It(const It &o) { n = o.n; } };

/* @implements 0x059000 us f_059000
   WHAT IT DOES: pops the argument stack at +328 once, loads the next top as a reference-counted handle, pops it, calls virtual slot 22 on the object and, when it returns nonzero, pops four more entries; then pops once more and releases the handle. */
void f_059000(char *s) {
    char *t = s + 328;
    It it, r, arg;
    Ref a;
    it.n = *(char **)(t + 4);
    arg.n = (it.n = *(char **)(it.n + 4));
    HandleListErase(&r, t, &arg);
    arg.n = *(char **)(t + 4);
    char *nd = *(char **)(arg.n + 4);
    a.rc = *(int * volatile *)(nd + 12);
    a.p = *(char * volatile *)(nd + 8);
    arg.n = nd;
    if (a.rc) *a.rc += 1;
    arg.n = *(char **)(t + 4);
    it.n = (arg.n = *(char **)(arg.n + 4));
    HandleListErase(&r, t, &it);
    if (((int (*)(void *))(*(void ***)a.p)[22])(a.p)) {
        arg.n = *(char **)(t + 4);
        it.n = (arg.n = *(char **)(arg.n + 4));
        HandleListErase(&r, t, &it);
        arg.n = *(char **)(t + 4);
        it.n = (arg.n = *(char **)(arg.n + 4));
        HandleListErase(&r, t, &it);
        arg.n = *(char **)(t + 4);
        it.n = (arg.n = *(char **)(arg.n + 4));
        HandleListErase(&r, t, &it);
        arg.n = *(char **)(t + 4);
        it.n = (arg.n = *(char **)(arg.n + 4));
        HandleListErase(&r, t, &it);
    }
    arg.n = *(char **)(t + 4);
    it.n = (arg.n = *(char **)(arg.n + 4));
    HandleListErase(&r, t, &it);
}

int memcmp(const void *, const void *, unsigned) throw();
void RbTreeIteratorDecrement(void *);
int *f_0650fc(int *, char *, char *, char *, void *);
inline const unsigned &min8(const unsigned &a, const unsigned &b) { if (b < a) return b; return a; }
struct Sp8 { char *p; };
inline bool cmp8(Sp8 &ka, Sp8 &kb) {
    char *ap = ka.p;
    char *bp = kb.p;
    const unsigned a = *(unsigned *)(ap - 12);
    const unsigned b = *(unsigned *)(bp - 12);
    int r = memcmp(ap, bp, min8(a, b));
    if (!r) r = a - b;
    return r < 0;
}
struct NodeIt8 { char *n; int pad[3]; };
struct InsRes8 { char *it; unsigned char ok; };

/* @draft 0x05e540 us f_05e540
   Remaining difference: the string length compare reloads its lengths after memcmp and the frame is 16 bytes short.
   WHAT IT DOES: unique insert into the string keyed tree: walks down comparing the key string with memcmp and the length difference, checks the predecessor for an equal key, and either inserts through f_0650fc (returning the new node and 1) or returns the existing node and 0. */
InsRes8 *f_05e540(InsRes8 *out, char *t, Sp8 *key) {
    char *x;
    char *y = *(char **)(t + 4);
    x = *(char **)(y + 4);
    int comp = 1;
    Sp8 k = *key;
    while (x) {
        y = x;
        comp = cmp8(k, *(Sp8 *)(x + 16));
        x = comp ? *(char **)(x + 8) : *(char **)(x + 12);
    }
    NodeIt8 j;
    NodeIt8 lm;
    NodeIt8 r;
    j.n = y;
    if (comp) {
        lm.n = *(char **)(*(char **)(t + 4) + 8);
        if (j.n != lm.n)
            RbTreeIteratorDecrement(&j);
        else
            goto ins;
    }
    if (!cmp8(*(Sp8 *)(j.n + 16), *key)) {
        out->ok = 0;
        out->it = j.n;
        return out;
    }
ins:
    {
        f_0650fc((int *)&r, t, x, y, key);
        out->ok = 1;
        out->it = r.n;
    }
    return out;
}

extern char ASIntegerVtable[];
struct ObL {
    void *vt; int x; int c;
    static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { SwgHeapFree((unsigned *)p - 1); }
    ObL(const Str &s) { vt = ASIntegerVtable; x = 0; c = *(int *)(s.p - 12); }
};
struct RefN {
    char *p; int *rc;
    RefN(char *o) { p = o; rc = 0; if (o) { int *c = (int *)SwgHeapAlloc(4); *c = 1; rc = c; } }
    ~RefN() { SwgHandleReset(this); }
};
static inline void ins8(It *out, char *t, It *pos, const RefN &h) {
    pos->n = *(char **)(t + 4);
    HandleListInsert(out, t, pos, (void *)&h);
}

extern char SwgMemoryVtable[], SwgMemoryBaseVtable[];
void f_060c80(void *, void *, void *);
void f_05da50(void *);
void f_04e65c(void *, void *, int);
struct Lm { int pad; char *hd; ~Lm() { f_05da50(this); SwgHeapFree(hd); } };
struct Vb { int pad; char *b, *e, *c; ~Vb() { f_04e65c(b, e, 0); if (b) SwgHeapFree(b); } };
struct Vc {
    int pad; char *b, *e, *c;
    ~Vc() {
        for (char *p = b; p != e; p += 44) ((void (*)(void *))vf8(p, 0))(p);
        if (b) SwgHeapFree(b);
    }
};
struct Tmp16 { int w[4]; ~Tmp16() {} };
struct Base9 { void *vt; ~Base9() { vt = SwgMemoryBaseVtable; } };
struct Obj9 : Base9 {
    int w[2];
    Vc c;
    Vb b;
    Lm a;
    ~Obj9() {
        vt = SwgMemoryVtable;
        char *s0 = (char *)this + 44;
        void *out[4];
        void *x;
        x = *(void **)(*(char **)(s0 + 4));
        void *y = *(void **)x;
        out[0] = y;
        Tmp16 tmp;
        f_060c80(out, &x, this);
        f_05da50(s0);
    }
};

void f_059848(void *);
struct Obj9b : Base9 {
    int w[2];
    Vc c;
    Vb b;
    Lm a;
    static void operator delete(void *p) { SwgHeapFree(p); }
    ~Obj9b() {
        vt = SwgMemoryVtable;
        f_059848(this);
    }
};

/* @draft 0x058a44 us f_058a44
   Remaining difference: one word, the inlined string destructor on the unwind path uses blez where retail has blezl (branch likely). dbr fills the slot from the target block (move a0,s2 for SwgHeapFreeNoThrow, label used once) non-annulled because a0 is set first at the fall-through (move a0,sp for SwgHandleReset, REG_BR_PROB 531); retail's annul means a0 counted as live there (opposite_needed), cause not found. Checked 2026-11-16 (f1fb5e, .s): the block layout, the three j stubs and the filled jal SwgHandleReset / move a0,sp slot all match retail, and the SwgHeapFreeNoThrow call sits in its own EH region (LEHB898); the fall-through label starts a block, so mark_target_live_regs takes a0 from live_at_start (dead). Row 59's throw() lever runs the other way (it removed a blezl), so it is not the fix here.
   WHAT IT DOES: pops the top argument as a handle; asks the object at the next entry of the list at +344 (virtual slot 9) for a value, then if the handle's type (slot 6) is 7 and the value is nonzero, fetches its name string (slot 21), terminates it and passes it to f_15e078, otherwise returns slot 23 of the handle minus one; returns -1 for the null value case. */
int f_058a44(char *s) {
    char *t = s + 328;
    Ref a;
    It it, r, arg;
    it.n = *(char **)(t + 4);
    char *nd = *(char **)(it.n + 4);
    a.rc = *(int * volatile *)(nd + 12);
    a.p = *(char * volatile *)(nd + 8);
    it.n = nd;
    if (a.rc) *a.rc += 1;
    it.n = *(char **)(t + 4);
    arg.n = (it.n = *(char **)(it.n + 4));
    HandleListErase(&r, t, &arg);
    arg.n = *(char **)(s + 344);
    char *n2 = *(char **)(arg.n + 4);
    char *o = *(char **)(n2 + 8);
    arg.n = n2;
    int obj = ((int (*)(void *))vf8(o, 9))(o);
    int res = -1;
    if (((int (*)(void *))vf8(a.p, 6))(a.p) == 7) {
        if (obj) {
            Str str = (*(VFs *)(*(char **)a.p + 84))(a.p);
            str.p[*(int *)(str.p - 12)] = D_1a4d14[0];
            res = f_15e078(obj, str.p);
        }
    } else {
        res = ((int (*)(void *))vf8(a.p, 23))(a.p) - 1;
    }
    return res;
}

/* @draft 0x05f774 us f_05f774
   Remaining difference: register allocation only (retail keeps the vector in s2 and reuses s1 for the element count in the in-place path; here x lives in s4), 4 bytes longer.
   WHAT IT DOES: vector fill insert: inserts n copies of *x at pos in a vector of 4-byte elements; when the spare capacity suffices it shifts the tail up with memmove and fills (uninitialized fill for the part past the old end), otherwise allocates a block of size old + max(old, n), memmoves the head, fills, memmoves the tail, frees the old block and updates begin, end and capacity. */
void f_05f774(Vec8 *v, unsigned *pos, unsigned n, const unsigned *x) {
    if (n != 0) {
        if ((unsigned)(v->c - v->e) >= n) {
            unsigned xc = *x;
            unsigned *old = v->e;
            unsigned ab = (char *)old - (char *)pos;
            unsigned after = (int)ab >> 2;
            if (n < after) {
                memmove(old, old - n, (char *)old - (char *)(old - n));
                v->e += n;
                memmove(old - (old - n - pos), pos, (old - n - pos) * 4);
                f_06544c(pos, pos + n, &xc);
            } else {
                f_06547c(old, n - after, &xc);
                v->e += n - after;
                memmove(v->e, pos, ab);
                v->e += after;
                f_06544c(pos, old, &xc);
            }
        } else {
            unsigned osz = v->e - v->b;
            unsigned len = osz + mx8(osz, n);
            unsigned *nb = (unsigned *)SwgHeapAlloc(len * 4);
            unsigned bytes = (char *)pos - (char *)v->b;
            memmove(nb, v->b, bytes);
            unsigned *p = f_0618ec((unsigned *)((char *)nb + bytes), n, x);
            unsigned tail = (char *)v->e - (char *)pos;
            memmove(p, pos, tail);
            if (v->b) SwgHeapFree(v->b);
            v->c = nb + len;
            v->e = (unsigned *)((char *)p + tail);
            v->b = nb;
        }
    }
}

/* @draft 0x059890 us _ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED1Ev
   Remaining difference: 452 vs 508 bytes; retail has a separate unwind stub per member-destructor call site (six small landing pads), here they merge; the vtable store is scheduled differently.
   WHAT IT DOES: destructor: sets the derived vtable SwgMemoryVtable, empties the list at +44 (f_060c80 over its range, then f_05da50 and freeing its head), destroys the byte-range vector at +28, runs the virtual destructor slot of every 44-byte element of the vector at +12 and frees it, then sets the base vtable SwgMemoryBaseVtable. */
void SwgMemory_dtor(Obj9 *o) __asm__("_ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED1Ev");
void SwgMemory_dtor(Obj9 *o) {
    o->~Obj9();
}

/* @draft 0x059a8c us _ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED0Ev
   Remaining difference: 424 vs 488 bytes; same missing per-call-site unwind stubs as SwgMemory_dtor.
   WHAT IT DOES: deleting destructor of the object destroyed by SwgMemory_dtor: sets the derived vtable SwgMemoryVtable, empties the list at +44 through f_059848, destroys the members (list, byte-range vector, virtual-destructor element vector), sets the base vtable SwgMemoryBaseVtable and frees the object with SwgHeapFree. */
void SwgMemory_deleting_dtor(Obj9b *o) __asm__("_ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED0Ev");
void SwgMemory_deleting_dtor(Obj9b *o) {
    o->~Obj9b();
    Obj9b::operator delete(o);
}

}  // extern "C"
}  // namespace swg8c

/* ---- swg8bd ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg8bd: large untagged functions of the SWG player (big_b, second half). */
namespace swg8bd {
extern "C" {
#define Q7(o, off) (*(int *)((char *)(o) + (off)))
void *SwgHeapAlloc(unsigned); void SwgHandleReset(void *); void SwgHeapFree(void *); void SwgHeapFreeNoThrow(void *, void *);
void SwgHandleInit(void *, void *);
int f_15c0f0(int, int); int f_15c07c(int, int, void *);
void f_05a3e8(void *, void *, void *); void f_05e540(void *, void *, void *);
void HandleListErase(void *, void *, void *); int f_05df80(void *, void *);
unsigned sceKernelCpuSuspendIntr(void); void sceKernelCpuResumeIntr(unsigned);
extern int D_1d2d7c[];
struct Em7 { ~Em7() {} };
struct Rc7 { int w[4]; };
/* the virtual interface of the movie-clip / character objects (slot numbers are retail vtable slots) */
struct Str7 {
  char *p;
  ~Str7() {
    Em7 g; char *s0 = p; char *s2 = s0 - 12;
    unsigned intr = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int s1 = *c; *c += -1;
    sceKernelCpuResumeIntr(intr);
    if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
  }
};
struct Vo;
struct Hd7 { Vo *p; int *c; ~Hd7() { SwgHandleReset(this); } };
struct Hr {
  Vo *p; int *c;
  Hr(Vo *a, int *b) { p = a; c = b; }
  Hr(const Hr &o) { p = o.p; c = o.c; if (c) ++*c; }
  ~Hr() { SwgHandleReset(this); }
};
struct Hu { Vo *p; int *c; ~Hu() { SwgHandleReset(this); } };
struct Vo {
  virtual void s0();
  virtual void s1();
  virtual void s2();
  virtual void s3();
  virtual void s4();
  virtual void s5();
  virtual int s6();
  virtual char *s7();
  virtual void s8();
  virtual int s9();
  virtual Vo *s10();
  virtual void *s11();
  virtual void s12(void *);
  virtual Hr s13(void *);
  virtual void s14(void *, void *);
  virtual void s15();
  virtual void s16(void *);
  virtual void s17();
  virtual void s18();
  virtual void s19();
  virtual Rc7 s20(void *);
  virtual Str7 s21();
  virtual int s22();
  virtual int s23();
  virtual double s24();
  virtual void s25();
  virtual void s26();
  virtual void s27();
  virtual void s28();
  virtual void s29();
  virtual void s30();
  virtual void s31();
  virtual void s32();
  virtual void s33();
  virtual void s34();
  virtual void s35();
  virtual void s36();
  virtual void s37();
  virtual int s38(void *);
  virtual void s39();
  virtual void s40();
  virtual int *s41();
  virtual void s42(void *);
  virtual Hr s43(int);
  virtual void s44();
  virtual int s45(void *, void *, void *);
};
static inline void grab7(Hd7 &h, char *q, void *out) {
  int a = Q7(q, 4);
  int *v = *(int **)(a + 4);
  h.p = (Vo *)v[2]; h.c = (int *)v[3];
  if (h.c) ++*h.c;
  int b = *(int *)(a + 4);
  HandleListErase(out, q, &b);
}

void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast"); void *f_15fb50(void *, int);
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"); extern char ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");

void f_05dd24(void *, void *, void *);
struct Ia { char *n; int pad[3]; };
struct Ib { char *n; int pad[7]; };
void f_05a61c(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
extern char ASNullVtable[];
void RbTreeIteratorIncrement(void *);
struct Ob12 {
  void *vt; int x;
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  Ob12() { Em7 e; vt = ASNullVtable; x = 0; }
};
struct Pq { void *p; int *cnt;
  Pq(void *o) { p = o; cnt = 0; if (o) { cnt = (int *)SwgHeapAlloc(4); *cnt = 1; } }
  ~Pq() { SwgHandleReset(this); } };
struct Ik { int *n; Ik() {} Ik(const Ik &o) { n = o.n; } };
extern char ASSObjectTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectE");
void f_04eda0(void *);
struct Rz {
  int *p; int *c; int pad[6];
  Rz() { p = 0; c = 0; }
  ~Rz() { SwgHandleReset(this); }
  Rz &operator=(const Rz &o) {
    if (this != &o) { SwgHandleReset(this); c = o.c; p = o.p; if (c) ++*c; }
    return *this;
  }
};
/* @draft 0x04f248 us f_04f248
   WHAT IT DOES: asks the object (virtual slot 13) for a counted handle for the key; if it is non-null returns a copy. Otherwise looks the key up in the map at +24; when the entry is missing or its payload state is 2 it returns an empty handle, else stores the third argument at +44, clears +48 and returns the result of virtual slot 43 with 0.
   Retail has no unused second argument (val in a2, key in a3). Remaining difference: saved-register assignment (20 of 69 words): retail m=s0, key=s1, self=s3 (ours key=s0, self=s1, m=s3), and it.n/nd in a3 (ours v1). */
Hr f_04f248(Vo *self, int val, void *key) {
  Hr t = self->s13(key);
  if (t.p) return Hr(t);
  Ia it; Ib end;
  char *m = (char *)self + 24;
  f_05dd24(&it, m, key);
  end.n = *(char **)(m + 4);
  if (it.n != end.n) {
    char *nd = *(char **)(it.n + 32);
    if ((*(int *)(nd + 4) ^ 2) != 0) {
      Q7(self, 44) = val; Q7(self, 48) = 0;
      return self->s43(0);
    }
  }
  return Hr(0, 0);
}

/* @implements 0x050cc4 us f_050cc4
   WHAT IT DOES: resets the object: replaces the counted handle at +272 with an empty one, clears the container at +328 (f_04eda0), empties the four handles at +296 + 8*i, clears the container at +340 and empties the handle at +288. */
void f_050cc4(char *self) {
  { Rz t; *(Rz *)(self + 272) = t; }
  f_04eda0(self + 328);
  for (int i = 0; i < 4; i++) { Rz t; *(Rz *)(self + 296 + i * 8) = t; }
  f_04eda0(self + 340);
  { Rz t; *(Rz *)(self + 288) = t; }
}
void f_04ee68(void *, void *); void ASSObject_base_dtor(void *);
extern char ASPropertyHandlerVtable[]; extern char AnCASContextSWGHandlerVtable[];
struct Node1 { Node1 *l; Node1 *p; Node1 *r; Node1 *q; };
struct EmL1 { ~EmL1() {} };
static inline void FreeL1(void *p) { SwgHeapFree(p); }
struct Lst1 : EmL1 { int pad; Node1 *head; int size;
  void clear() { if (size) { f_04ee68(this, head->p); size = 0; head->r = head; head->p = 0; head->q = head; } }
  ~Lst1() { Node1 *h = head; FreeL1(h); } };
struct BaseT { void *vt; int w[5]; ~BaseT() { ASSObject_base_dtor(this); } };
struct Tr1 : BaseT { Lst1 m; ~Tr1() { vt = ASPropertyHandlerVtable; m.clear(); } };
struct Tr3 : Tr1 { int pad3[5]; char *buf; static void operator delete(void *p) { SwgHeapFree((char *)p - 4); } ~Tr3() { vt = AnCASContextSWGHandlerVtable; if (buf) SwgHeapFree(buf - 4); } };
/* @draft 0x04ef20 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD1Ev
   WHAT IT DOES: destructor of a tree container with an owned buffer at +56: sets the derived vtable, frees the buffer (pointer minus its 4-byte header) if present, then runs the tree container destructor (empty the tree at +24, free its header node, base destructor).
   Remaining difference (4 of 86 words, 344 vs 336 bytes): the header owner Lst1 now has an empty-destructor base and frees its header through an inline function (the pattern of f_04e6d0: it gives retail's s2/s0-based header-free pads), and everything but the pad stubs matches; ours has one plain stub (`j L; move s0,a0`) more than retail's three, i.e. one region too many around the header free or the base-destructor call. */
struct Tmp16 { int w[4]; ~Tmp16() {} };
void AnCASContextSWGHandler_dtor(Tr3 *o) __asm__("_ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD1Ev");
void AnCASContextSWGHandler_dtor(Tr3 *o) { Tmp16 g; o->~Tr3(); }
/* @draft 0x04f070 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD0Ev
   WHAT IT DOES: deleting destructor of the tree container with an owned buffer: runs the destructor of AnCASContextSWGHandler_dtor and then frees the object (pointer minus its 4-byte header).
   Remaining difference: same landing-pad chain as AnCASContextSWGHandler_dtor (32 of 87 words). */
void AnCASContextSWGHandler_deleting_dtor(Tr3 *o) __asm__("_ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD0Ev");
void AnCASContextSWGHandler_deleting_dtor(Tr3 *o) { Tmp16 g; o->~Tr3(); Tr3::operator delete(o); }
int f_05aaf8(void *, void *, void *, void *);
struct Hq { Vo *p; int *c; Hq(const Hd7 &o) { c = o.c; p = o.p; if (c) ++*c; } ~Hq() { SwgHandleReset(this); } };
struct Rq { int *p; int *c; int pad[6]; Rq() { p = 0; c = 0; } ~Rq() { SwgHandleReset(this); } };
/* @implements 0x055a98 us f_055a98
   WHAT IT DOES: takes the counted handle two links down the chain at +328, builds the +328 output buffer with HandleListErase, then calls f_05aaf8 with this object, the argument, a counted copy of the handle and an empty handle, returning its result. The link is read as an int so it aliases the spill to buf[0] and stays after it. */
int f_055a98(char *self, void *arg) {
  Hd7 h; int buf[4]; int out[4]; int b[4];
  char *q = self + 328;
  int a = Q7(q, 4);
  buf[0] = a;
  int *v = (int *)Q7(a, 4);
  h.c = (int *)v[3]; h.p = (Vo *)v[2];
  buf[0] = (int)v;
  if (h.c) ++*h.c;
  buf[0] = a;
  int t = Q7(a, 4);
  buf[0] = t;
  b[0] = t;
  HandleListErase(out, q, b);
  Hq cp(h);
  Rq e;
  return f_05aaf8(self, arg, &cp, &e);
}
}
}

/* ---- swg9a ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment by worker swg9a. */
namespace swg9a {
template <class T> static inline T &Y(void *p, int o) { return *(T *)((char *)p + o); }
extern "C" {
void SendTextureToGe(int, int);
void *AllocFrameData(unsigned) __asm__("_Z14AllocFrameDataj");
void f_1181c0(unsigned);
void GuDrawArray(int, int, int, int, void *);
extern float D_1a2af0;
static inline unsigned cvp(float f) { return (unsigned)(f * D_1a2af0); }
void f_046620(void *, int);
void f_04637c(void *, void *);
void f_04639c(void *);
int f_07dacc(void *, int, int, int);
void f_0463a4(float, float, float, float, void *, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
#define MAX(a, b) ((a) > (b) ? (a) : (b))
void *memcpy(void *, const void *, unsigned);
void *FindTextureInfo(int);
int f_0e7114(int, void *);
int f_0e71d4(int, void *);
int f_0cb3f4(int, int, void *, int);
extern int D_1d2d74, D_1d2d78;
extern float D_1a2b14;
extern float D_1a2b18;
extern float D_1a2b20, D_1a2b24, D_1a2b28, D_1a2b2c;
static inline unsigned cvq(float f) { return (unsigned)(f * D_1a2b2c); }
extern char D_1a2c1c[]; /* "NotSWGFILE" */
extern char D_1a3b18[], D_1a3b64[];
extern int SwgMemoryVtable, AnCSwgRenderer2Vtable, AnCSwgSoundControllerVtable, AnCSwgCallBackVtable, AnCASContextVtable, ASSObjectVtable, ASPropertyHandlerVtable, AnCASContextSWGHandlerVtable, D_24100c;
void f_126f1c(char *);
void *SwgHeapAlloc(unsigned);
void f_04b724(void *);
int SwgDataIsValid(void *);
void f_04e694(void *, void *);
void f_15b170(void *, void *, void *, void *, void *, void *, void *, int, int);
void f_15ba88(void *);
void f_15ba34(void *, void *);
void f_04e1a0(void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void f_04ea4c(void *, void *, void *);
void f_04e74c(void *, int);


/* @draft 0x04b9c4 us f_04b9c4
   WHAT IT DOES: builds a player movie instance from an SWG file image: rejects a missing or invalid file (printing the NotSWGFILE message), allocates the parser state and the three always-new holder objects, creates the 332-byte movie object with f_15b170, builds a 400-byte extension record when the movie flags say so, attaches a 68-byte text-style record when the named clip is found, resolves the array of texture handles through FindTextureInfo and stores the movie, the handle array and the extra argument into the owner; returns 1.
   Remaining difference: transcribed with plain pointer arithmetic; exception landing pads and exact register allocation not reproduced. */
int f_04b9c4(char *out, char *data, int *tex, int a3, int a4) {
    f_04b724(out);
    if (!data) return 0;
    if (!SwgDataIsValid(data)) {
        f_126f1c(D_1a2c1c);
        return 0;
    }
    int *s3 = (int *)SwgHeapAlloc(80);
    s3[0] = (int)&SwgMemoryVtable;
    Y<int>(s3, 16) = 0; Y<int>(s3, 20) = 0; Y<int>(s3, 24) = 0;
    Y<int>(s3, 32) = 0; Y<int>(s3, 36) = 0; Y<int>(s3, 40) = 0;
    char buf[64];
    f_04e694((char *)s3 + 44, buf);
    Y<int>(out, 4) = 1;
    char *h2 = 0;
    char *p = (char *)SwgHeapAlloc(36);
    if (p) {
        h2 = p;
        Y<int>(p, 0) = (int)&AnCSwgRenderer2Vtable;
        Y<int>(p, 24) = (int)&D_24100c;
        Y<int>(p, 28) = 0;
    }
    Y<int>(out, 8) = 1;
    char *s2 = 0;
    p = (char *)SwgHeapAlloc(16);
    if (p) { s2 = p; Y<int>(p, 0) = (int)&AnCSwgSoundControllerVtable; }
    Y<int>(out, 12) = 1;
    Y<int>(s2, 12) = 0;
    Y<int>(s2, 8) = 0;
    char *s0 = 0;
    p = (char *)SwgHeapAlloc(28);
    if (p) { s0 = p; Y<int>(p, 0) = (int)&AnCSwgCallBackVtable; }
    Y<int>(s0, 16) = 0;
    Y<int>(s0, 20) = 0;
    Y<int>(s0, 16) = Y<int>(out, 28);
    Y<int>(s0, 8) = 0; Y<int>(s0, 12) = 0; Y<int>(s0, 24) = 0;
    char *m = 0;
    p = (char *)SwgHeapAlloc(332);
    if (p) {
        f_15b170(p, s3, data, h2, s2, 0, s0, 60, 0);
        m = p;
    }
    if (!(Y<int>(Y<char *>(m, 12), 40) & 1)) {
    } else {
        char *q = (char *)SwgHeapAlloc(400);
        Y<int>(q, 0) = 400;
        char *r = q + 4;
        f_04e1a0(r);
        Y<int>(q, 4) = (int)&AnCASContextVtable;
        Y<int>(r, 388) = 0;
        f_15ba34(m, r);
        Y<char>(r, 392) = 0;
    }
    char *found = 0;
    if (Y<char *>(m, 232)) found = (char *)__dynamic_cast(Y<char *>(m, 232), D_1a3b18, D_1a3b64, 0);
    if (found) {
        int own = Y<int>(out, 28);
        char *t = (char *)SwgHeapAlloc(68);
        Y<int>(t, 0) = 68;
        char *st = t + 12, *sb = t + 4;
        Y<int>(t, 4) = (int)&ASSObjectVtable;
        Y<int>(sb, 4) = 0;
        char *n = (char *)SwgHeapAlloc(40);
        Y<int>(st, 4) = 0;
        Y<char *>(st, 4) = n;
        Y<int>(n, 4) = 0;
        Y<int>(sb, 0) = (int)&ASPropertyHandlerVtable;
        Y<char *>(Y<char *>(st, 4), 8) = Y<char *>(st, 4);
        Y<int>(st, 8) = 0;
        Y<char *>(Y<char *>(st, 4), 12) = Y<char *>(st, 4);
        char b2[16], b3[16];
        Y<int>(n, 0) = 0;
        f_04ea4c(sb + 24, b3, b2);
        Y<int>(sb, 0) = (int)&AnCASContextSWGHandlerVtable;
        Y<char *>(found, 388) = sb;
        f_04e74c(sb, own);
        Y<int>(sb, 56) = 0;
    }
    f_15ba88(m);
    {
        int i = 0;
        char *mm = m + 40;
        if (((Y<int>(mm, 4) - Y<int>(m, 40)) >> 2) * (int)0xaaaaaaab > 0) {
            int *q = tex;
            do {
                *q = (int)FindTextureInfo(*q);
                i++;
                q++;
            } while (i < ((Y<int>(mm, 4) - Y<int>(m, 40)) >> 2) * (int)0xaaaaaaab);
            Y<int *>(m, 240) = tex;
        }
    }
    Y<int>(out, 52) = a4;
    Y<char *>(out, 0) = m;
    Y<int>(out, 40) = a3;
    return 1;
}
}
}

/* ---- swg9c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 4, worker swg9c */
namespace swg9c {
extern "C" {

#define Q9(o, off) (*(int *)((char *)(o) + (off)))
void SwgHandleReset(void *);
void f_05a61c(void *, void *, void *);
void HandleListErase(void *, void *, void *);
void *SwgHeapAlloc(unsigned);
void SwgHeapFree(void *);
void SwgHeapFreeNoThrow(void *s, void *tag);
void f_05e4a8(void *, void *);
void f_05a3e8(void *, void *, void *);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char ASStringVtable[];
struct Ref {
    char *p;
    int *rc;
    ~Ref() { SwgHandleReset(this); }
};
struct G2 { int w[4]; ~G2() {} };
struct Str {
    char *p;
    ~Str() {
        G2 g;
        char *s0 = p;
        char *s2 = s0 - 12;
        int intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    }
};
struct It { char *n; It() {} It(const It &o) { n = o.n; } };
struct Em { ~Em() {} };
struct Pr;
void HandleListInsert(void *, void *, void *, const Pr &);
void f_05e394v(void *, void *, void *, void *) __asm__("HandleListInsert");
struct Pr {

    void *p; int *cnt;
    Pr(void *o) { p = o; cnt = 0; if (o) { cnt = (int *)SwgHeapAlloc(4); *cnt = 1; } }
    ~Pr() { SwgHandleReset(this); }
};
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
struct ObjBase { void *vt; int z; unsigned char b; int w[4]; ~ObjBase() { SwgVariableBase_base_dtor(this); } };
struct Ob37 : ObjBase {
    char *s;
    static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
    Ob37(void *a) {
        vt = ASStringVtable; b = 1; w[0] = -1;
        z = 0; w[1] = 0; w[2] = 0; w[3] = 0;
        f_05e4a8(&s, a);
    }
};

void f_060ac4(void *);
extern char ASIntegerVtable[];
struct Vo {
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual void s20(); virtual Str s21();
};
struct ObC {
    static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
    ObC(const Str &a) {
        Em e;
        if (*(int *)(a.p - 4) < 0) f_060ac4((void *)&a);
        Q9(this, 0) = (int)ASIntegerVtable; Q9(this, 4) = 0;
        *((char *)this + 8) = a.p[0];
    }
};

struct K16 { int a, b, c, d; };
void f_15fb94(void *, void *);
extern char D_1a4d14[];
struct Vp {
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual int s6(); virtual void s7(); virtual void s8(); virtual void *s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual K16 s20(void *); virtual Str s21();
};

/* @draft 0x058d94 us f_058d94
   Remaining difference: same size and instruction sequence; only register numbering differs (second pop keeps the chain link in a2, the object temporaries swap s0/s1/s2).
   WHAT IT DOES: pops two reference-counted handles from the argument stack at +328 and drops one more entry; asks the first object for its type (virtual slot 6) and, unless it is 10, builds a registration record from it (virtual slot 20) and resolves a handle for it through f_05a61c; takes the slot 9 result of that object; when it is nonzero, asks the second object for a string (virtual slot 21), writes the terminator byte after its length and passes the target and the string text to f_15fb94. */
void f_058d94(char *s) {
    char *t = s + 328;
    Ref a;
    It it, r, arg;
    it.n = *(char **)(t + 4);
    char *nd = *(char **)(it.n + 4);
    a.rc = *(int * volatile *)(nd + 12);
    a.p = *(char * volatile *)(nd + 8);
    it.n = nd;
    if (a.rc) *a.rc += 1;
    it.n = *(char **)(t + 4);
    arg.n = (it.n = *(char **)(it.n + 4));
    HandleListErase(&r, t, &arg);
    Ref b;
    arg.n = *(char **)(t + 4);
    nd = *(char **)(arg.n + 4);
    b.rc = *(int * volatile *)(nd + 12);
    b.p = *(char * volatile *)(nd + 8);
    arg.n = nd;
    if (b.rc) *b.rc += 1;
    arg.n = *(char **)(t + 4);
    it.n = (arg.n = *(char **)(arg.n + 4));
    HandleListErase(&r, t, &it);
    void *obj;
    if (((Vp *)a.p)->s6() == 10) {
        obj = ((Vp *)a.p)->s9();
    } else {
        Ref h;
        K16 k = ((Vp *)a.p)->s20(s);
        f_05a61c(&h, s, &k);
        obj = ((Vp *)h.p)->s9();
    }
    if (obj) {
        Str str = ((Vp *)b.p)->s21();
        str.p[*(int *)(str.p - 12)] = D_1a4d14[0];
        f_15fb94(obj, str.p);
    }
}

}
}

/* ---- swg9bd ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 fragment swg9bd: large + small untagged functions of the SWG player. */
namespace swg9bd {
extern "C" {
extern char D_1a2ea4[]; /* "_x" */
extern char D_1a2ea8[]; /* "_y" */
extern char D_1a2eac[]; /* "_xscale" */
extern char D_1a2eb4[]; /* "_yscale" */
extern char D_1a2ebc[]; /* "_currentframe" */
extern char D_1a2ecc[]; /* "_totalframes" */
extern char D_1a2edc[]; /* "_alpha" */
extern char D_1a2ee4[]; /* "_visible" */
extern char D_1a2f00[]; /* "_rotation" */
extern char D_1a2f0c[]; /* "_target" */
extern char D_1a2f14[]; /* "_framesloaded" */
extern char D_1a2f24[]; /* "_name" */
extern char D_1a31b0[]; /* "_parent" */
extern char D_1a3220[]; /* "onKeyDown" */
extern char D_1a322c[]; /* "onKeyUp" */
extern char D_1a33c4[]; /* "stop" */
extern char D_1a33cc[]; /* "attachMovie" */
extern char D_1a33d8[]; /* "duplicateMovieClip" */
extern char D_1a33ec[]; /* "getBytesTotal" */
extern char D_1a33fc[]; /* "getBytesLoaded" */
extern char D_1a340c[]; /* "gotoAndPlay" */
extern char D_1a3418[]; /* "globalToLocal" */
extern char D_1a3428[]; /* "loadMovie" */
extern char D_1a3434[]; /* "gotoAndStop" */
extern char D_1a3440[]; /* "localToGlobal" */
extern char D_1a3450[]; /* "nextFrame" */
extern char D_1a345c[]; /* "play" */
extern char D_1a3464[]; /* "prevFrame" */
extern char D_1a3470[]; /* "removeMovieClip" */
extern char D_1a3480[]; /* "swapDepths" */
extern char D_1a348c[]; /* "_xmouse" */
extern char D_1a3494[]; /* "_ymouse" */
extern char D_1a349c[]; /* "onLoad" */
extern char D_1a34a4[]; /* "onUnload" */
extern char D_1a34b0[]; /* "onEnterFrame" */struct Ent { const char *n; int a, b, id; };
extern Ent D_291428[36];
extern char D_291678;
/* @draft 0x065f60 us f_065f60
   WHAT IT DOES: on first call fills the 36-entry table at D_291428 (16-byte records: name string, two flag words, sequential id; the movie-clip property and method names _alpha, _currentframe, attachMovie ...) and sets the done byte at D_291678; returns the table address.
   Remaining difference: store order/scheduling of the table fill. */
void *f_065f60(void) {
  Ent *t = D_291428;
  if (!D_291678) {
  t[0].n = D_1a2edc; t[0].a = 1; t[0].b = 1; t[0].id = 0;
  t[1].n = D_1a2ebc; t[1].a = 0; t[1].b = 0; t[1].id = 1;
  t[2].n = D_1a33cc; t[2].a = 2; t[2].b = -4; t[2].id = 2;
  t[3].n = D_1a33d8; t[3].a = 2; t[3].b = 2; t[3].id = 3;
  t[4].n = D_1a2f14; t[4].a = 0; t[4].b = 0; t[4].id = 4;
  t[5].n = D_1a33fc; t[5].a = 0; t[5].b = 0; t[5].id = 5;
  t[6].n = D_1a33ec; t[6].a = 0; t[6].b = 0; t[6].id = 6;
  t[7].n = D_1a3418; t[7].a = 2; t[7].b = 1; t[7].id = 7;
  t[8].n = D_1a340c; t[8].a = 2; t[8].b = 1; t[8].id = 8;
  t[9].n = D_1a3434; t[9].a = 2; t[9].b = 1; t[9].id = 9;
  t[10].n = D_1a3428; t[10].a = 2; t[10].b = 1; t[10].id = 10;
  t[11].n = D_1a3440; t[11].a = 2; t[11].b = 1; t[11].id = 11;
  t[12].n = D_1a2f24; t[12].a = 0; t[12].b = 0; t[12].id = 12;
  t[13].n = D_1a3450; t[13].a = 2; t[13].b = 0; t[13].id = 13;
  t[14].n = D_1a31b0; t[14].a = 0; t[14].b = 0; t[14].id = 14;
  t[15].n = D_1a345c; t[15].a = 2; t[15].b = 0; t[15].id = 15;
  t[16].n = D_1a3464; t[16].a = 2; t[16].b = 0; t[16].id = 16;
  t[17].n = D_1a3470; t[17].a = 2; t[17].b = 0; t[17].id = 17;
  t[18].n = D_1a2f00; t[18].a = 1; t[18].b = 1; t[18].id = 18;
  t[19].n = D_1a33c4; t[19].a = 2; t[19].b = 0; t[19].id = 19;
  t[20].n = D_1a3480; t[20].a = 2; t[20].b = 1; t[20].id = 20;
  t[21].n = D_1a2f0c; t[21].a = 0; t[21].b = 0; t[21].id = 21;
  t[22].n = D_1a2ecc; t[22].a = 0; t[22].b = 0; t[22].id = 22;
  t[23].n = D_1a2ee4; t[23].a = 1; t[23].b = 1; t[23].id = 23;
  t[24].n = D_1a2ea4; t[24].a = 1; t[24].b = 1; t[24].id = 24;
  t[25].n = D_1a348c; t[25].a = 0; t[25].b = 0; t[25].id = 25;
  t[26].n = D_1a2eac; t[26].a = 1; t[26].b = 1; t[26].id = 26;
  t[27].n = D_1a2ea8; t[27].a = 1; t[27].b = 1; t[27].id = 27;
  t[28].n = D_1a3494; t[28].a = 0; t[28].b = 0; t[28].id = 28;
  t[29].n = D_1a2eb4; t[29].a = 1; t[29].b = 1; t[29].id = 29;
  t[30].n = D_1a349c; t[30].a = 1; t[30].b = 1; t[30].id = 30;
  t[31].n = D_1a34a4; t[31].a = 1; t[31].b = 1; t[31].id = 31;
  t[32].n = D_1a34b0; t[32].a = 1; t[32].b = 1; t[32].id = 32;
  t[33].n = D_1a3220; t[33].a = 1; t[33].b = 1; t[33].id = 33;
  t[34].n = D_1a322c; t[34].a = 1; t[34].b = 1; t[34].id = 34;
  t[35].n = 0; t[35].a = 1; t[35].b = 0; t[35].id = 0;
    D_291678 = 1;
  }
  return t;
}

/* ---- vector of 56-byte nodes (each holding a vector of 36-byte records) ---- */
void *SwgHeapAlloc(unsigned); void SwgHeapFree(void *);
void *f_061f88(void *, void *, void *, int);
struct In9 { int w; char *b, *e, *c; In9() {} In9(const In9 &o) : w(o.w), b(o.b), e(o.e), c(o.c) {} In9 &operator=(const In9 &o) { c = o.c; b = o.b; e = o.e; w = o.w; return *this; } ~In9() { for (char *p = b; p != e; p += 36) { } } };
struct Nd9 { int f0, f1; In9 v; int g[8]; static void *operator new(unsigned, void *p) throw() { return p; } };
struct Vc9 { int al; Nd9 *b, *e, *c; };
/* @draft 0x060f8c us f_060f8c
   WHAT IT DOES: vector insert-with-reallocation helper (_M_insert_aux) for a vector of 56-byte nodes: with spare capacity it copy-constructs the last node one slot up, shifts the range [pos, end-1) up by one and assigns a copy of the value to pos; otherwise it allocates twice the size (1 when empty), copies [begin,pos), the value and [pos,end) into it (destroying and freeing the new block and rethrowing on an exception), destroys and frees the old block and stores the new begin, end and capacity.
   Remaining difference: register allocation and copy scheduling (235 of 279 words differ, 1104 vs 1116 bytes); the catch block calls the right helpers. */
void f_060f8c(Vc9 *v, Nd9 *pos, const Nd9 *x) {
  if (v->e != v->c) {
    Nd9 *e = v->e;
    new (e) Nd9(e[-1]);
    v->e = e + 1;
    Nd9 xc = *x;
    Nd9 *last = e - 1, *dst = e;
    int n = last - pos;
    while (n > 0) { --last; --dst; *dst = *last; --n; }
    *pos = xc;
    return;
  }
  unsigned old = v->e - v->b;
  unsigned len = old != 0 ? 2 * old : 1;
  Nd9 *ns = (Nd9 *)SwgHeapAlloc(len * 56);
  Nd9 *nf = ns;
  try {
    nf = (Nd9 *)f_061f88(v->b, pos, nf, 0);
    new (nf) Nd9(*x);
    ++nf;
    nf = (Nd9 *)f_061f88(pos, v->e, nf, 0);
  } catch (...) {
    for (Nd9 *p = ns; p != nf; ++p) p->~Nd9();
    if (ns) SwgHeapFree(ns);
    throw;
  }
  for (Nd9 *p = v->b; p != v->e; ++p) p->~Nd9();
  if (v->b) SwgHeapFree(v->b);
  v->c = ns + len;
  v->e = nf;
  v->b = ns;
}
extern char D_1a3524[]; /* "abs" */
extern char D_1a351c[]; /* "acos" */
extern char D_1a3528[]; /* "asin" */
extern char D_1a3538[]; /* "atan" */
extern char D_1a3530[]; /* "atan2" */
extern char D_1a3544[]; /* "ceil" */
extern char D_1a3540[]; /* "cos" */
extern char D_1a3550[];
extern char D_1a354c[]; /* "exp" */
extern char D_1a3558[]; /* "floor" */
extern char D_1a3554[]; /* "log" */
extern char D_1a3560[]; /* "LOG2E" */
extern char D_1a3568[]; /* "LOG10E" */
extern char D_1a3570[]; /* "LN2" */
extern char D_1a3574[]; /* "LN10" */
extern char D_1a357c[]; /* "max" */
extern char D_1a3580[]; /* "min" */
extern char D_1a3588[]; /* "PI" */
extern char D_1a3584[]; /* "pow" */
extern char D_1a358c[]; /* "random" */
extern char D_1a3598[]; /* "round" */
extern char D_1a3594[]; /* "sin" */
extern char D_1a35a8[]; /* "sqrt" */
extern char D_1a35a0[]; /* "SQRT1_2" */
extern char D_1a35b4[]; /* "SQRT2" */
extern char D_1a35b0[]; /* "tan" */

extern Ent D_291750[27];
extern char D_291670;
/* @draft 0x0668f4 us f_0668f4
   WHAT IT DOES: on first call fills the 27-entry table at D_291750 (16-byte records: name string, two flag words, sequential id; the last record is a terminator with a null name) and sets the done byte at D_291670; returns the table address.
   Remaining difference: store order and scheduling of the table fill (retail walks a per-record pointer for the three number fields). */
void *f_0668f4(void) {
  Ent *t = D_291750;
  if (!D_291670) {
  t[0].n = D_1a3524; t[0].a = 2; t[0].b = 1; t[0].id = 0;
  t[1].n = D_1a351c; t[1].a = 2; t[1].b = 1; t[1].id = 1;
  t[2].n = D_1a3528; t[2].a = 2; t[2].b = 1; t[2].id = 2;
  t[3].n = D_1a3538; t[3].a = 2; t[3].b = 1; t[3].id = 3;
  t[4].n = D_1a3530; t[4].a = 2; t[4].b = 2; t[4].id = 4;
  t[5].n = D_1a3544; t[5].a = 2; t[5].b = 1; t[5].id = 5;
  t[6].n = D_1a3540; t[6].a = 2; t[6].b = 1; t[6].id = 6;
  t[7].n = D_1a3550; t[7].a = 0; t[7].b = 0; t[7].id = 7;
  t[8].n = D_1a354c; t[8].a = 2; t[8].b = 1; t[8].id = 8;
  t[9].n = D_1a3558; t[9].a = 2; t[9].b = 1; t[9].id = 9;
  t[10].n = D_1a3554; t[10].a = 2; t[10].b = 1; t[10].id = 10;
  t[11].n = D_1a3560; t[11].a = 0; t[11].b = 0; t[11].id = 11;
  t[12].n = D_1a3568; t[12].a = 0; t[12].b = 0; t[12].id = 12;
  t[13].n = D_1a3570; t[13].a = 0; t[13].b = 0; t[13].id = 13;
  t[14].n = D_1a3574; t[14].a = 0; t[14].b = 0; t[14].id = 14;
  t[15].n = D_1a357c; t[15].a = 2; t[15].b = 2; t[15].id = 15;
  t[16].n = D_1a3580; t[16].a = 2; t[16].b = 2; t[16].id = 16;
  t[17].n = D_1a3588; t[17].a = 0; t[17].b = 0; t[17].id = 17;
  t[18].n = D_1a3584; t[18].a = 2; t[18].b = 2; t[18].id = 18;
  t[19].n = D_1a358c; t[19].a = 2; t[19].b = 0; t[19].id = 19;
  t[20].n = D_1a3598; t[20].a = 2; t[20].b = 1; t[20].id = 20;
  t[21].n = D_1a3594; t[21].a = 2; t[21].b = 1; t[21].id = 21;
  t[22].n = D_1a35a8; t[22].a = 2; t[22].b = 1; t[22].id = 22;
  t[23].n = D_1a35a0; t[23].a = 0; t[23].b = 0; t[23].id = 23;
  t[24].n = D_1a35b4; t[24].a = 0; t[24].b = 0; t[24].id = 24;
  t[25].n = D_1a35b0; t[25].a = 2; t[25].b = 1; t[25].id = 25;
  t[26].n = 0; t[26].a = 1; t[26].b = 0; t[26].id = 0;

    D_291670 = 1;
  }
  return t;
}

/* ---- vector of 8-byte counted handles: fill insert ---- */
void SwgHandleReset(void *);
void SwgHandleInit(void *, void *);
void *f_061c38(void *, void *, void *, int);
void *f_061c7c(void *, void *, void *, int);
void *f_065a5c(void *, unsigned, void *, int);
void *f_065aa0(void *, void *, void *, int);
void *f_065aec(void *, unsigned, void *, int);
void SwgHandleAssign(void *, void *);
void f_0659fc(void *, void *, void *);
void f_0606a0(void *, void *, int);
struct Hd9 { void *p; int *c; static void *operator new(unsigned, void *q) throw() { return q; } Hd9(void *o) { SwgHandleInit(this, o); } Hd9(const Hd9 &o) { p = o.p; c = o.c; if (c) ++*c; } ~Hd9() { SwgHandleReset(this); } };
struct Hv9 { int al; Hd9 *b, *e, *c; };
static inline const unsigned &mx9(const unsigned &a, const unsigned &b) { return a < b ? b : a; }
/* @draft 0x06574c us f_06574c
   WHAT IT DOES: vector fill-insert (_M_fill_insert) of n copies of a counted handle at pos in a vector of 8-byte handles: with enough spare capacity it copies the value, shifts the tail up (assigning handle by handle) and fills the gap; otherwise it allocates old+max(old,n) elements, copies [begin,pos), the n copies and [pos,end) into it (destroying and freeing on an exception and rethrowing), destroys and frees the old block and stores the new begin, end and capacity.
   Remaining difference: not yet matched; the fill call and its stack slot at +16 and the register allocation differ. */
void f_06574c(Hv9 *v, Hd9 *pos, unsigned n, const Hd9 *x) {
  if (n == 0) return;
  if ((unsigned)(v->c - v->e) >= n) {
    Hd9 xc(*x);
    unsigned after = v->e - pos;
    Hd9 *old = v->e;
    if (n < after) {
      f_061c38(old - n, old, old, 0);
      v->e += n;
      Hd9 *s = old - n, *d = old;
      int k = s - pos;
      while (k > 0) { --s; --d; SwgHandleAssign(d, s); --k; }
      f_0659fc(pos, pos + n, &xc);
    } else {
      f_065a5c(old, n - after, &xc, 0);
      v->e += n - after;
      f_065aa0(pos, old, v->e, 0);
      v->e += after;
      f_0659fc(pos, old, &xc);
    }
    return;
  }
  unsigned osz = v->e - v->b;
  unsigned len = osz + mx9(osz, n);
  Hd9 *ns = (Hd9 *)SwgHeapAlloc(len * 8);
  Hd9 *nf = ns;
  try {
    nf = (Hd9 *)f_061c7c(v->b, pos, ns, 0);
    nf = (Hd9 *)f_065aec(nf, n, (void *)x, 0);
    nf = (Hd9 *)f_061c7c(pos, v->e, nf, 0);
  } catch (...) {
    for (Hd9 *q = ns; q != nf; ++q) q->~Hd9();
    if (ns) SwgHeapFree(ns);
    throw;
  }
  f_0606a0(v->b, v->e, 0);
  if (v->b) SwgHeapFree(v->b);
  v->c = ns + len;
  v->e = nf;
  v->b = ns;
}

/* ---- shared by the keyed-slot setters (0x06297c, 0x0626ec) ---- */
void SwgStringRelease(void *);
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void f_05a3e8(void *, void *, void *);
void f_05e4a8(void *, void *);
void SwgHandleInit(void *, void *);
void *SwgObjectNew(unsigned);
int f_15c098(int, int);
int f_06264c(void *);
int f_05de94(void *, void *, void *);
void f_065670(void *, void *, void *);
extern char ASStringVtable[];
extern char ASUndefinedVtable[];
extern unsigned char D_1a4d14;
struct Ar9 { int *o; int k; int pad; int **st; };
struct St9 { char *p; ~St9() { SwgStringRelease(this); } };
struct Bs9 { void *vt; int z; char b; int w[4]; ~Bs9() { SwgVariableBase_base_dtor(this); } };
struct Ob9 : Bs9 {
  St9 s;
  Ob9(St9 *t) { vt = ASStringVtable; w[1] = -1; z = 0; b = 1; w[0] = 0; w[2] = 0; w[3] = 0; f_05e4a8(&s, t); }
  ~Ob9() { vt = ASStringVtable; }
};
struct Hh9 { int *p; int *c; Hh9() {} ~Hh9() { SwgHandleReset(this); } };
/* the slot-index object's name: read from the argument's stream when its index is -1 */
static inline int slotidx9(Ar9 *a) {
  int *obj;
  if (a->k == -1) { int *q = (int *)*a->st; *((char *)q + q[-3]) = D_1a4d14; obj = q; }
  else obj = a->o;
  int r = f_15c098(((int *)obj)[1], 7);
  St9 tmp; char tag[16];
  f_05a3e8(&tmp, (void *)r, tag);
  Ob9 o(&tmp);
  return f_06264c(&o);
}
/* @draft 0x06297c us f_06297c
   WHAT IT DOES: stores the handle a2 under a key: if f_05de94 already accepts it for the key argument it returns 1; otherwise it derives a slot index from the key argument (through a temporary name object), and in the slot vector at +24 either replaces the handle at that index or, when the index is past the end, builds a fresh 8-byte default object (vtable ASUndefinedVtable) handle, resizes the vector to index+1 with it, and then assigns the handle; returns 1.
   Remaining difference: not scored beyond the draft; landing pads and register allocation unchecked. */
int f_06297c(char *self, Ar9 *a, Hd9 *val) {
  int found;
  { Hd9 c(*val); found = f_05de94(self, a, &c); }
  if (found) return 1;
  unsigned idx = slotidx9(a);
  Hv9 *v = (Hv9 *)(self + 24);
  if (idx < (unsigned)(v->e - v->b)) {
    SwgHandleAssign(v->b + idx, val);
    return 1;
  }
  unsigned *o = (unsigned *)SwgObjectNew(8);
  o[0] = (unsigned)ASUndefinedVtable; o[1] = 0;
  Hh9 r; SwgHandleInit(&r, o);
  unsigned n1 = idx + 1;
  if (n1 < (unsigned)(v->e - v->b)) f_065670(v, v->b + n1, v->e);
  else f_06574c(v, v->e, n1 - (v->e - v->b), (Hd9 *)&r);
  SwgHandleAssign(((Hv9 *)(self + 24))->b + idx, val);
  return 1;
}

int strtol(void *, int, int);
void f_05dbf4(void *, void *, void *);
/* @draft 0x0626ec us f_0626ec
   WHAT IT DOES: looks the key argument up with f_05dbf4 and returns a copy of the found counted handle; when nothing is found it parses the key's name (the string of a temporary name object, terminated in place, converted with strtol base 0) into a slot index and returns a copy of the handle at that index in the slot vector at +24, or, when the index is past the end, a fresh handle around a new 8-byte default object (vtable ASUndefinedVtable).
   Remaining difference: not scored beyond the draft; landing pads and register allocation unchecked. */
Hd9 f_0626ec(char *self, Ar9 *a) {
  Hh9 t;
  f_05dbf4(&t, self, a);
  if (t.p) return *(Hd9 *)&t;
  int *obj;
  if (a->k == -1) { int *q = (int *)*a->st; *((char *)q + q[-3]) = D_1a4d14; obj = q; }
  else obj = a->o;
  int r = f_15c098(((int *)obj)[1], 7);
  unsigned idx;
  {
    St9 tmp; char tag[16];
    f_05a3e8(&tmp, (void *)r, tag);
    Ob9 o(&tmp);
    char *str = o.s.p;
    *(str + ((int *)str)[-3]) = D_1a4d14;
    idx = strtol(str, 0, 0);
  }
  Hv9 *v = (Hv9 *)(self + 24);
  if (idx < (unsigned)(v->e - v->b)) return v->b[idx];
  unsigned *o = (unsigned *)SwgObjectNew(8);
  o[0] = (unsigned)ASUndefinedVtable; o[1] = 0;
  return Hd9(o);
}

/* @draft 0x0606e4 us f_0606e4
   WHAT IT DOES: vector insert-with-reallocation helper (_M_insert_aux) for a vector of 8-byte counted handles: with spare capacity it copy-constructs the last handle one slot up, shifts the range [pos, end-1) up by one (assigning handle by handle) and assigns a copy of the value to pos; otherwise it allocates twice the size (1 when empty), copies [begin,pos), the value and [pos,end) into it (destroying and freeing the new block and rethrowing on an exception), destroys the old handles, frees the old block and stores the new begin, end and capacity.
   Remaining difference: not scored beyond the draft; register allocation and the iterator stack slot (+16) unchecked. */
void f_0606e4(Hv9 *v, Hd9 *pos, const Hd9 *x) {
  if (v->e != v->c) {
    Hd9 *e = v->e;
    new (e) Hd9(e[-1]);
    v->e = e + 1;
    Hd9 xc(*x);
    Hd9 *last = v->e - 2, *dst = v->e - 1;
    int n = last - pos;
    while (n > 0) { --dst; --last; SwgHandleAssign(dst, last); --n; }
    SwgHandleAssign(pos, &xc);
    return;
  }
  unsigned old = v->e - v->b;
  unsigned len = old != 0 ? 2 * old : 1;
  Hd9 *ns = (Hd9 *)SwgHeapAlloc(len * 8);
  Hd9 *nf = ns;
  try {
    nf = (Hd9 *)f_061c7c(v->b, pos, nf, 0);
    new (nf) Hd9(*x);
    ++nf;
    nf = (Hd9 *)f_061c7c(pos, v->e, nf, 0);
  } catch (...) {
    for (Hd9 *q = ns; q != nf; ++q) q->~Hd9();
    if (ns) SwgHeapFree(ns);
    throw;
  }
  for (Hd9 *q = v->b; q != v->e; ++q) q->~Hd9();
  if (v->b) SwgHeapFree(v->b);
  v->c = ns + len;
  v->e = nf;
  v->b = ns;
}

/* ---- vector of 4-byte words: insert-aux ---- */
void *memmove(void *, const void *, unsigned);
struct Vi9 { int al; int *b, *e, *c; };
/* @draft 0x06053c us f_06053c
   WHAT IT DOES: vector insert-with-reallocation helper (_M_insert_aux) for a vector of 4-byte words: with spare capacity it copies the last word one slot up, memmoves [pos, end-1) up by one word and stores the value at pos; otherwise it allocates twice the size (1 when empty), memmoves [begin,pos) into it, stores the value, memmoves [pos,end) after it, frees the old block and stores the new begin, end and capacity.
   Remaining difference: not scored beyond the draft. */
void f_06053c(Vi9 *v, int *pos, const int *x) {
  if (v->e != v->c) {
    int *e = v->e;
    if (e) *e = e[-1];
    v->e = e + 1;
    int xc = *x;
    memmove(e - ((e - 1) - pos), pos, ((e - 1) - pos) * 4);
    *pos = xc;
    return;
  }
  unsigned old = v->e - v->b;
  unsigned len = old != 0 ? 2 * old : 1;
  int *ns = (int *)SwgHeapAlloc(len * 4);
  int nb = pos - v->b;
  memmove(ns, v->b, nb * 4);
  int *nf = ns + nb;
  if (nf) *nf = *x;
  ++nf;
  int tail = v->e - pos;
  memmove(nf, pos, tail * 4);
  if (v->b) SwgHeapFree(v->b);
  v->c = ns + len;
  v->e = nf + tail;
  v->b = ns;
}

/* @draft 0x060e40 us f_060e40
   WHAT IT DOES: vector erase of the range [first, last) in a vector of 56-byte nodes: assigns the tail [last, end) down onto first node by node, destroys the nodes left over at the end, pulls the end pointer back by the number of erased nodes and returns first.
   Remaining difference: not scored beyond the draft; retail also keeps the copy's end iterator in a stack slot. */
Nd9 *f_060e40(Vc9 *v, Nd9 *first, Nd9 *last) {
  Nd9 *e = v->e;
  int n = e - last;
  Nd9 *s = last, *d = first;
  while (n > 0) { *d = *s; ++d; ++s; --n; }
  for (Nd9 *p = d; p != e; ++p) p->~Nd9();
  v->e = e - (last - first);
  return first;
}

/* ---- key-event dispatch (0x060b14) ---- */
void f_05e6cc(void *, void *, void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void f_161e48(void *, int, void *);
void HandleListInsert(void *, void *, void *, void *);
extern char D_1a3220[]; /* "onKeyDown" */
extern char D_1a322c[]; /* "onKeyUp" */
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASFunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE");
struct Hq9 { int *p; int *c; Hq9() {} ~Hq9() { SwgHandleReset(this); } };
struct Vq9 {
  virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
  virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8();
  virtual void *s9();
  virtual void s10(); virtual void s11(); virtual void s12();
  virtual Hq9 s13(void *);
};
struct It9 { int *p; It9() {} It9(const It9 &o) { p = o.p; } };
/* @draft 0x060b14 us f_060b14
   WHAT IT DOES: builds a key record for "onKeyDown" (a2 non-zero) or "onKeyUp" through f_05e6cc, then walks the list at +368; for each entry asks its object (virtual slot 13) for a handle for the key, casts the handle's object with __dynamic_cast (tags ASVariableTypeInfo/ASFunctionTypeInfo) and, when that succeeds, takes virtual slot 9 of the entry's object: with a non-null result it calls f_161e48 with the cast object's field +28, otherwise it first records the entry in the map at +340 through HandleListInsert and calls f_161e48 with a null value.
   Remaining difference: not scored beyond the draft. */
void f_060b14(char *self, void *a1, unsigned char down) {
  int *end = *(int **)(self + 368);
  It9 it; it.p = (int *)*end;
  char key[16];
  f_05e6cc(key, self, down ? D_1a3220 : D_1a322c);
  while (it.p != end) {
    Hq9 r = ((Vq9 *)it.p[2])->s13(key);
    if (r.p) {
      char *c = (char *)__dynamic_cast(r.p, ASVariableTypeInfo, ASFunctionTypeInfo, 0);
      if (c) {
        void *v = ((Vq9 *)it.p[2])->s9();
        if (v) f_161e48(a1, *(int *)(c + 28), v);
        else {
          int out[4]; int k = ((int *)(self + 340))[1];
          HandleListInsert(out, self + 340, &k, it.p + 2);
          f_161e48(a1, *(int *)(c + 28), 0);
        }
      }
    }
    it.p = (int *)*it.p;
  }
}

/* ---- copy-on-write string: mutate ---- */
void *f_065060(unsigned, void *);
void SwgHeapFreeNoThrow(void *, void *);
unsigned sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(unsigned);
void *memcpy(void *, const void *, unsigned);
struct Em9 { ~Em9() {} };
/* @draft 0x060920 us f_060920
   WHAT IT DOES: copy-on-write string _M_mutate(pos, len1, len2): makes room for replacing len1 characters at pos with len2: when the string is shared or too small it allocates a new buffer (f_065060, doubling the capacity when growing past 4068), copies the head and the tail, releases the old buffer (interrupt-safe refcount drop, SwgHeapFreeNoThrow when it was the last) and takes the new one; otherwise it moves the tail in place. Then clears the share count, stores the new length and the terminating NUL.
   Remaining difference: not scored beyond the draft. */
void f_060920(char **self, unsigned pos, unsigned len1, unsigned len2) {
  Em9 g;
  char *d = *self;
  unsigned old = *(unsigned *)(d - 12);
  unsigned newsz = old + len2 - len1;
  unsigned how = old - pos - len1;
  int *rep = (int *)(d - 12);
  if (rep[2] > 0 || (unsigned)rep[1] < newsz) {
    unsigned req = newsz;
    if ((unsigned)rep[1] < newsz && newsz >= 4068) { unsigned t = rep[1] * 2; req = t < newsz ? newsz : t; }
    char *r = (char *)f_065060(req, &g);
    if (pos) memcpy(r + 12, d, pos);
    if (how) memcpy(r + 12 + pos + len2, d + pos + len1, how);
    char *s0 = *self; char *s3 = s0 - 12;
    unsigned intr = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int s2 = *c; *c += -1;
    sceKernelCpuResumeIntr(intr);
    if (s2 <= 0) SwgHeapFreeNoThrow(s3, &g);
    *self = r + 12;
  } else if (how && len1 != len2) {
    memmove(d + pos + len2, d + pos + len1, how);
  }
  d = *self;
  *(int *)(d - 4) = 0;
  *(unsigned *)(d - 12) = newsz;
  d[newsz] = 0;
}

/* ---- pointer-to-member call on a value object (0x0602c0) ---- */
void HandleListErase(void *, void *, void *);
extern char ASIntegerVtable[];
struct Pa9 { };
typedef void (Pa9::*Pm9)();
struct Vz9 {
  virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4(); virtual void s5();
  virtual int s6(); virtual void s7(); virtual void *s8();
};
struct Hz9 { Vz9 *p; int *c; ~Hz9() { SwgHandleReset(this); } };
/* @draft 0x0602c0 us f_0602c0
   WHAT IT DOES: takes the counted handle two links down the chain at +328, builds a counted handle around a value object (a fresh 12-byte zeroed number object, vtable ASIntegerVtable, when virtual slot 6 of the handle's object returns 3, otherwise the result of its virtual slot 8), calls the given pointer-to-member function on that value object, then records the result in the map at +328 through HandleListInsert.
   Remaining difference: not scored beyond the draft; temporaries are open-coded and stack slots may differ. */
void f_0602c0(char *self, const Pm9 &pm) {
  Pm9 m = pm;
  char *q = self + 328;
  Hz9 h;
  int out[4]; int b;
  int a = *(int *)(q + 4);
  int *v = *(int **)(a + 4);
  h.p = (Vz9 *)v[2]; h.c = (int *)v[3]; if (h.c) ++*h.c;
  b = *(int *)(a + 4);
  HandleListErase(out, q, &b);
  void *obj;
  if (h.p->s6() == 3) {
    unsigned *o = (unsigned *)SwgObjectNew(12);
    o[0] = (unsigned)ASIntegerVtable; o[1] = 0; o[2] = 0;
    obj = o;
  } else obj = h.p->s8();
  Hd9 r(obj);
  (((Pa9 *)r.p)->*m)();
  int out2[4]; int a2 = *(int *)(q + 4);
  HandleListInsert(out2, q, &a2, &r);
}
}
}

/* ---- swg10c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 4, worker swg10c */
namespace swg10c {
extern "C" {
void *SwgHeapAlloc(unsigned);
void SwgHeapFree(void *);
void *memset(void *, int, unsigned);
void f_15db40(void *, void *, void *, int, int, int *, int);
void f_05c698(void *, void *);
extern char SwgMovieMemoryVtable[];
extern char SwgMovieMemoryBaseVtable[];
struct VB4888 { void *vt; ~VB4888() { vt = SwgMovieMemoryBaseVtable; } };
struct Bg {
    char pad[344];
    static void *operator new(unsigned n) throw() { return SwgHeapAlloc(n); }
    Bg(void *b, void *a, int c, int d, int *e, int f) { f_15db40(this, a, b, c, d, e, f); }
};
struct Vx { virtual void s0(); virtual void s1(); virtual void *s2(int); virtual void s3(); virtual void s4(); virtual void s5(void *); };
struct O36 : VB4888 {
    char *self; int n; char *a; char *b; char *c; char *d; int e; int z;
    static void *operator new(unsigned n) { return SwgHeapAlloc(n); }
    static void operator delete(void *p) { SwgHeapFree(p); }
    O36(char *s, int *np) {
        vt = SwgMovieMemoryVtable;
        int k;
        self = s; k = *np << 2; n = *np;
        a = (char *)((Vx *)s)->s2(k);
        b = (char *)((Vx *)self)->s2(k);
        c = a; d = b;
        memset(a, 0, k);
        memset(b, 0, k);
        e = (int)((Vx *)self)->s2(k);
        z = 0;
    }
};
/* @draft 0x05a01c us f_05a01c
   Remaining difference: retail keeps the two allocation flags in s4/s6 (plus one byte at 60(sp)); this form puts them in stack slots (592 vs 572 bytes).
   WHAT IT DOES: allocates a 344-byte object, builds a 36-byte helper recording the argument count and three buffers obtained through virtual slot 2 of the owner (two of them zero-filled), constructs the object with f_15db40, optionally notifies the owner's object at +232 (virtual slot 5) and, unless the index is -1, registers the object with f_05c698 on the list at +44; returns the object. */
void *f_05a01c(char *s, int a1, int a2, int *n, int k, unsigned char fl) {
    Bg *o = new Bg(new O36(s, n), *(void **)(s + 4), a1, a2, n, k);
    char *p = *(char **)(s + 4);
    if ((*(int *)(*(char **)(p + 12) + 40) & 1) && !fl)
        ((Vx *)*(char **)(p + 232))->s5(o);
    if (k != -1) { int args[2]; args[0] = (int)o; args[1] = (int)s; f_05c698(s + 44, args); }
    return o;
}

void *SwgHeapAlloc(unsigned);
void SwgHandleReset(void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE");
extern char ASStackPosValueTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE13StackPosValueE");
extern char ASUndefinedVtable[];
struct Rf {
    char *p; int *rc;
    Rf() {}
    ~Rf() { SwgHandleReset(this); }
    Rf &operator=(const Rf &o) {
        if (this != &o) {
            SwgHandleReset(this);
            char *q = o.p; int *r2 = o.rc;
            p = q; rc = r2;
            if (r2) *r2 += 1;
        }
        return *this;
    }
};
struct Pq;
struct Pq : Rf {
    Pq(char *o) { p = o; rc = 0; if (o) { rc = (int *)SwgHeapAlloc(4); *rc = 1; } }
};
struct It { char *n; It() {} It(const It &o) { n = o.n; } };
struct Ob8 {
    char *vt; int z;
    static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    Ob8() { vt = ASUndefinedVtable; z = 0; }
};
struct Vq { virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual void s20(); virtual void s21(); virtual void s22(); virtual int s23(); };
struct E16x { int q; };
struct E16 { char *n; int pad[3]; E16() {} E16(const E16 &o) { n = o.n; } };
struct It2 { char *c; char *e; };
}
void *SwgHeapAlloc(unsigned);
void SwgHeapFree(void *);
void SwgHandleReset(void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void f_05be04(void *, int);
void f_0606e4(void *, void *, void *);
void f_0606a0(void *, void *, int);
void f_060670(void *);
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
extern char ASSObjectVtable[];
extern char ASArrayVtable[];
struct Rf2 {
    char *p; int *rc;
    Rf2() {}
    ~Rf2() { SwgHandleReset(this); }
};
struct Pq2 : Rf2 {
    Pq2(char *o) { p = o; rc = 0; if (o) { rc = (int *)SwgHeapAlloc(4); *rc = 1; } }
};
struct E16b { char *n; int pad[3]; E16b() {} E16b(const E16b &o) { n = o.n; } };
struct Vq2 { virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual void s20(); virtual void s21(); virtual void s22(); virtual int s23(); };
struct Bs { int vt, x; ~Bs() { SwgVariableBase_base_dtor(this); } };
struct M60670 { int w[4]; ~M60670() { f_060670(this); } };
struct Vc { int pad; Rf2 *b, *e, *c; };
struct Ob44 : Bs {
    int pad8; char *head; int cnt; int pad20;
    M60670 m;
    static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
    Ob44(int n) {
        vt = (int)ASSObjectVtable; x = 0;
        head = 0;
        char *h = (char *)SwgHeapAlloc(40);
        head = h; ((char **)h)[1] = 0;
        vt = (int)ASArrayVtable;
        ((char **)h)[2] = h; cnt = 0; ((char **)head)[3] = head; ((int *)h)[0] = 0;
        m.w[1] = 0; m.w[2] = 0; m.w[3] = 0;
        f_05be04(&m, n);
    }
};
}

/* ---- swg10d ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 4, worker swg10d */
namespace swg10d {
extern "C" {

void SwgHandleReset(void *);
void *SwgHeapAlloc(unsigned);
void SwgHeapFree(void *);
void SwgHeapFreeNoThrow(void *s, void *tag);
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void f_05e4a8(void *, void *);
void f_05a3e8(void *, void *, void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void f_05be04(void *, int);
void f_0606e4(void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
int f_15c35c(int, void *, void *, void *, int);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char ASStringVtable[];
extern char ASUndefinedVtable[];
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE");
extern char ASFunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE");
extern char D_1a4d14[];
extern char D_1a2e9c[]; /* the empty-list name string */

struct Rf {
    char *p;
    int *rc;
    Rf() {}
    Rf(void *o) { p = (char *)o; rc = 0; if (o) { rc = (int *)SwgHeapAlloc(4); *rc = 1; } }
    Rf(const Rf &o) { p = o.p; rc = o.rc; if (rc) *rc += 1; }
    Rf &operator=(const Rf &o) {
        if (this != &o) { SwgHandleReset(this); rc = o.rc; p = o.p; if (rc) *rc += 1; }
        return *this;
    }
    ~Rf() { SwgHandleReset(this); }
};
int f_05b964(void *, Rf, void *, int, int);
struct G2 { int w[4]; ~G2() {} };
struct Str {
    char *p;
    Str() {}
    Str(const char *c) { G2 g; f_05a3e8(this, (void *)c, &g); }
    ~Str() {
        G2 g;
        char *s0 = p;
        char *s2 = s0 - 12;
        int intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    }
};
struct It { char *n; It() {} It(const It &o) { n = o.n; } };
struct Em { ~Em() {} };
struct ObjBase { void *vt; int z; unsigned char b; int w[4]; ~ObjBase() { SwgVariableBase_base_dtor(this); } };
struct Ob37 : ObjBase {
    char *s;
    static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
    Ob37(const Str &a) {
        vt = ASStringVtable; b = 1; w[0] = -1;
        z = 0; w[1] = 0; w[2] = 0; w[3] = 0;
        f_05e4a8(&s, (void *)&a);
    }
};
struct Ob8 {
    void *vt; int x;
    static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *) {}
    Ob8() { Em e; vt = ASUndefinedVtable; x = 0; }
};
struct K16 { int a, b, c, d; };
struct RfVec {
    int pad; Rf *b; Rf *e; Rf *c;
    ~RfVec() {
        for (Rf *q = b; q != e; q++) q->~Rf();
        if (b) SwgHeapFree(b);
    }
};
struct Vq {
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual int s6(); virtual void s7(); virtual void s8(); virtual char *s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual Rf s13(void *); virtual void s14();
    virtual Rf s15(void *, void *); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual K16 s20(void *); virtual Str s21(); virtual void s22(); virtual int s23();
};
#define POP(R) do { \
    nd = *(char **)(it.n + 4); \
    R.rc = *(int * volatile *)(nd + 12); \
    R.p = *(char * volatile *)(nd + 8); \
    it.n = nd; \
    if (R.rc) *R.rc += 1; \
} while (0)

void SwgHandleInit(void *, void *);
void f_05dc90(void *, const void *);
void SwgHandleAssign(void *, void *);
void *SwgObjectNew(unsigned);
void f_050018(void *, void *);
void f_04ea4c(void *, void *, void *);
void f_04ec74(void *, int);
void f_04ee08(void *, int);
void f_04eda0(void *);
K16 f_05e6cc(void *, const char *);
extern char ASSObjectVtable[];
extern char ASPropertyHandlerVtable[];
extern char ASMathHandlerVtable[];
extern char ASKeyHandlerVtable[];
extern char ASMovieClipHandlerVtable[];
extern char ASSoundObjectHandlerVtable[];
extern char D_1a3214[]; /* "Math" */
extern char D_1a321c[]; /* "Key" */
extern char *D_1d2e8c[];
#define I5(o, off) (*(int *)((char *)(o) + (off)))

struct Rg {
    char *p; int *rc;
    Rg(void *o) { SwgHandleInit(this, o); }
    Rg(const Rg &o) { f_05dc90(this, &o); }
    ~Rg() { SwgHandleReset(this); }
};
struct Vk {
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13();
    virtual void s14(const K16 &, Rg);
};
struct Vm {
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual void s20(); virtual void s21(); virtual void s22(); virtual void s23(); virtual void s24();
    virtual void s25(); virtual void s26(); virtual void s27(); virtual void s28(); virtual void s29();
    virtual void s30(); virtual void s31(); virtual void s32(); virtual void s33(); virtual void s34();
    virtual void s35(); virtual void s36(); virtual void s37(); virtual void s38(); virtual void s39();
    virtual void s40(); virtual void s41(); virtual void s42(void *);
};
/* the 24-byte tree-bearing object: vtable, a zero word and a tree whose header node is 40 bytes */
static inline char *mk_tree_obj(unsigned n) {
    char *o = (char *)SwgObjectNew(n);
    char *t = o + 8;
    I5(o, 0) = (int)ASSObjectVtable;
    I5(o, 4) = 0;
    I5(t, 4) = 0;
    char *nd = (char *)SwgHeapAlloc(40);
    I5(t, 4) = (int)nd;
    I5(nd, 4) = 0;
    int h = I5(t, 4);
    I5(t, 8) = 0;
    I5(h, 8) = h;
    int h2 = I5(t, 4);
    I5(nd, 0) = 0;
    I5(h2, 12) = h2;
    return o;
}

/* @draft 0x05e980 us f_05e980
   Remaining difference: 1680 vs 1848 bytes; landing pads (the object classes are written as raw field stores here) are not reproduced.
   WHAT IT DOES: stores the argument at +4, empties the two trees at +8 and +348 if they hold entries, fills the 15 sixteen-byte records at +24 from the name table D_1d2e8c (f_05e6cc), then builds the manager objects: two handles installed at +280 and +264 (a 24-byte and a 56-byte tree object, the latter initialised through its virtual slot 42), registers them under the keys at +152, "Math" and "Key", and creates three 60-byte tree objects whose handles are stored at +372 and +380 (and one registered), finishing with f_04eda0 on +364. */
void f_05e980(char *s, int a1) {
    char *t = s + 8;
    I5(s, 4) = a1;
    if (I5(t, 8)) {
        f_04ec74(t, I5(I5(t, 4), 4));
        int h = I5(t, 4);
        I5(t, 8) = 0;
        I5(h, 8) = h;
        I5(I5(t, 4), 4) = 0;
        h = I5(t, 4);
        I5(h, 12) = h;
    }
    int i;
    for (i = 0; i < 15; i++) *(K16 *)(s + 24 + 16 * i) = f_05e6cc(s, D_1d2e8c[i]);
    char *u = s + 348;
    if (I5(u, 8)) {
        f_04ee08(u, I5(I5(u, 4), 4));
        int h = I5(u, 4);
        I5(u, 8) = 0;
        I5(h, 8) = h;
        I5(I5(u, 4), 4) = 0;
        h = I5(u, 4);
        I5(h, 12) = h;
    }
    {
        Rg e(0);
        SwgHandleAssign(s + 280, &e);
    }
    {
        char *o = mk_tree_obj(24);
        Rg r(o);
        SwgHandleAssign(s + 264, &r);
    }
    char *o2 = (char *)SwgObjectNew(56);
    I5(o2, 0) = (int)ASSObjectVtable;
    I5(o2, 4) = 0;
    I5(o2 + 8, 4) = 0;
    {
        char *nd = (char *)SwgHeapAlloc(40);
        I5(o2 + 8, 4) = (int)nd;
        I5(nd, 4) = 0;
        int h = I5(o2 + 8, 4);
        I5(o2 + 8, 8) = 0;
        I5(h, 8) = h;
        I5(nd, 0) = 0;
    }
    char c1[16], c2[16];
    I5(o2, 0) = (int)ASPropertyHandlerVtable;
    f_04ea4c(o2 + 24, c1, c2);
    I5(o2, 0) = (int)ASMathHandlerVtable;
    ((Vm *)o2)->s42(s);
    Rg e2(o2);
    Rg r1(mk_tree_obj(24));
    {
        Rg cp(e2);
        ((Vk *)r1.p)->s14(*(K16 *)(s + 152), cp);
    }
    {
        K16 k = f_05e6cc(s, D_1a3214);
        Rg cp(r1);
        ((Vk *)I5(s, 264))->s14(k, cp);
    }
    char *o4 = (char *)SwgObjectNew(60);
    I5(o4, 0) = (int)ASSObjectVtable;
    I5(o4, 4) = 0;
    I5(o4 + 8, 4) = 0;
    {
        char *nd = (char *)SwgHeapAlloc(40);
        I5(o4 + 8, 4) = (int)nd;
        I5(nd, 4) = 0;
        int h = I5(o4 + 8, 4);
        I5(o4 + 8, 8) = 0;
        I5(h, 8) = h;
        I5(nd, 0) = 0;
    }
    I5(o4, 0) = (int)ASPropertyHandlerVtable;
    f_04ea4c(o4 + 24, c1 + 1, c2);
    I5(o4, 0) = (int)ASKeyHandlerVtable;
    f_050018(o4, s);
    I5(o4, 56) = I5(s, 4);
    Rg e4(o4);
    Rg r2(mk_tree_obj(24));
    {
        Rg cp(e4);
        ((Vk *)r1.p)->s14(*(K16 *)(s + 152), cp);
    }
    {
        K16 k = f_05e6cc(s, D_1a321c);
        Rg cp(r2);
        ((Vk *)I5(s, 264))->s14(k, cp);
    }
    char *o6 = (char *)SwgObjectNew(60);
    I5(o6, 0) = (int)ASSObjectVtable;
    I5(o6, 4) = 0;
    I5(o6 + 8, 4) = 0;
    {
        char *nd = (char *)SwgHeapAlloc(40);
        I5(o6 + 8, 4) = (int)nd;
        I5(nd, 4) = 0;
        int h = I5(o6 + 8, 4);
        I5(o6 + 8, 8) = 0;
        I5(h, 8) = h;
        I5(nd, 0) = 0;
    }
    I5(o6, 0) = (int)ASPropertyHandlerVtable;
    f_04ea4c(o6 + 24, c1 + 2, c2);
    I5(o6, 0) = (int)ASMovieClipHandlerVtable;
    f_050018(o6, s);
    I5(o6, 56) = I5(s, 4);
    {
        Rg h6(o6);
        SwgHandleAssign(s + 372, &h6);
    }
    char *o7 = (char *)SwgObjectNew(60);
    I5(o7, 0) = (int)ASSObjectVtable;
    I5(o7, 4) = 0;
    I5(o7 + 8, 4) = 0;
    {
        char *nd = (char *)SwgHeapAlloc(40);
        I5(o7 + 8, 4) = (int)nd;
        I5(nd, 4) = 0;
        int h = I5(o7 + 8, 4);
        I5(o7 + 8, 8) = 0;
        I5(h, 8) = h;
        I5(nd, 0) = 0;
    }
    I5(o7, 0) = (int)ASPropertyHandlerVtable;
    f_04ea4c(o7 + 24, c1 + 3, c2);
    I5(o7, 0) = (int)ASSoundObjectHandlerVtable;
    f_050018(o7, s);
    I5(o7, 56) = I5(s, 4);
    {
        Rg h7(o7);
        SwgHandleAssign(s + 380, &h7);
    }
    f_04eda0(s + 364);
}

}
}

/* ---- swg10b ---- */
#undef W
#undef B
#undef FLD
#undef DBL
namespace swg10b {
extern "C" {
void SwgHandleInit(void *, void *);
void SwgHandleReset(void *);
void f_05f1f4(void *, void *, void *);
void SwgHeapFreeNoThrow(void *s, void *tag);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
int f_15c07c(void *, int, void *);
void f_05e540(void *, void *, void *);
void HandleListErase(void *, void *, void *);
extern char D_1a4d14[];
struct G2 { int w[4]; ~G2() {} };
struct Str {
    char *p;
    Str() {}
    ~Str() {
        G2 g;
        char *s0 = p;
        char *s2 = s0 - 12;
        int intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    }
};
struct Rs { int a; char b; Rs() {} Rs(const Rs &o) { a = o.a; b = o.b; } Rs &operator=(const Rs &o) { a = o.a; b = o.b; return *this; } };
struct E8 { int a, b; E8() {} E8(const E8 &o) { a = o.a; b = o.b; } };
struct Vs {
  virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
  virtual void s5(); virtual void s6(); virtual int s7(); virtual void s8(); virtual void s9();
  virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
  virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
  virtual void s20();
  virtual Str s21();

};
struct It4 { int p; int pad[3]; It4() {} It4(int v) { p = v; } It4(const It4 &o) { p = o.p; } It4 &operator=(const It4 &o) { p = o.p; return *this; } };
struct RefH { int p, rc; RefH() {} RefH(void *x) { SwgHandleInit(this, x); } RefH(const RefH &o) { p = o.p; rc = o.rc; if (rc) ++*(int *)rc; } ~RefH() { SwgHandleReset(this); } };
void HandleListInsert(void *, void *, void *, void *);
struct Val24 { int a, b, c, d; RefH r; };
struct V32 { int a, b, c, d; RefH r; int pad[2]; V32() : a(0), b(-1), c(0), d(0), r((void *)0) {} };
struct KV28 { int key; int a, b, c, d; RefH r; int pad; KV28() {} };
static inline bool lt(unsigned a, unsigned b) { return a < b; }
void f_05f238(void *, void *, void *, void *);
struct H2 : It4 { H2(const It4 &o) { p = o.p; } ~H2() {} };

int f_126e54x(const char *, ...) __asm__("iprintf");
extern char D_1a2fec[];
struct Hn { Vs *p; int *c; Hn() {} ~Hn() { SwgHandleReset(this); } };

/* @draft 0x05099c us f_05099c
   WHAT IT DOES: finds the entry for the key in the map at +348 (f_05f1f4), inserting a default entry (zero fields, -1, an empty counted reference) at that position with f_05f238 when it is absent or its key is larger; then calls HandleListInsert on the tree at +340 with that tree's end position and the entry's value reference (+36).
   Remaining difference: 11 of 87 words: argument setup order at the first call and the order of two scratch stores in the insert arm. */
void f_05099c(char *self, unsigned key) {
  char *m = self + 348;
  char *t = self + 340;
  It4 pos, end, res, h;
  f_05f1f4(&pos, m, &key);
  end.p = *(int *)(m + 4);
  if (pos.p == end.p || lt(key, *(unsigned *)(pos.p + 16))) {
    h.p = pos.p;
    KV28 kv;
    V32 v;
    kv.key = key; kv.a = v.a; kv.b = v.b; kv.c = v.c; kv.d = v.d;
    kv.r.p = v.r.p; kv.r.rc = v.r.rc;
    if (kv.r.rc) ++*(int *)kv.r.rc;
    H2 h2(h);
    f_05f238(&res, m, &h2, &kv);
    pos = res;
  }
  It4 out, e2;
  e2.p = *(int *)(t + 4);
  HandleListInsert(&out, t, &e2, (char *)pos.p + 36);
}

/* @draft 0x0552c4 us f_0552c4
   WHAT IT DOES: takes the top node of the registry tree at +328, copies its counted handle (+8/+12), erases the node (HandleListErase), then asks the handle's object for an integer (virtual slot 7) and its name string (virtual slot 21), terminates the name and prints both with iprintf (D_1a2fec); releases the name and the handle.
   The iterator argument is a temporary It4(nxp) (no named copy: retail's 128-byte frame), h is declared before it (retail h at 0, it at 16), and the top-node link is read as int so the first it.p store survives flow's dead-store pass (41 -> 1 word).
   Remaining difference (1/96): blez vs retail blezl on the unwind-path string destructor, the same unexplained dbr case as TaggedIteratorLess's note (line ~12524). */
void f_05f64cv(void *, void *, It4) __asm__("HandleListErase");
void f_0552c4(char *self) {
    char *t = self + 328;
    Hn h;
    It4 it;
    it.p = *(int *)(t + 4);
    char *hdr = (char *)it.p;
    char *top = (char *)*(int *)(hdr + 4);
    it.p = (int)top;
    h.p = *(Vs **)(top + 8);
    h.c = *(int **)(top + 12);
    if (h.c) ++*h.c;
    it.p = (int)hdr;
    int nxp = *(int *)(hdr + 4);
    int out[4];
    it.p = nxp;
    f_05f64cv(out, t, It4(nxp));
    int n = h.p->s7();
    Str s = h.p->s21();
    s.p[*(int *)(s.p - 12)] = D_1a4d14[0];
    f_126e54x(D_1a2fec, n, s.p);
}
}}

/* ---- swg11c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 3, worker swg11c */
namespace swg11c {
extern "C" {
void *SwgHeapAlloc(unsigned);
void SwgHeapFree(void *);
extern char SwgButtonControllerVtable[];
extern char SwgControllerVtable[];
void f_060d18(void *, void *, void *);
void f_05bfe4(void *, unsigned);
void f_160834(void *, void *);
void f_060f8c(void *, void *, void *);
void f_15fd18(void *, void *, void *, void *, int, void *);
void f_05c154(void *, unsigned);
void f_161df8(void *, void *);
void f_060e40(void *, void *, void *);

struct B44 { void *vt; ~B44() { vt = SwgControllerVtable; } };
struct Sub44 { int a, b, c; };
struct E44 : B44 {
    int w1, w2, w3, w4, b, c, d1, d2, d3, d4;
    static void *operator new(unsigned, void *p) throw() { return p; }
    E44() {}
    E44(const E44 &o) {
        const Sub44 *ss = (const Sub44 *)&o.w4;
        Sub44 *ds = (Sub44 *)&w4;
        d3 = o.d3; ds->c = ss->c; d4 = o.d4;
        vt = SwgButtonControllerVtable;
        w1 = o.w1; w2 = o.w2; w3 = o.w3; w4 = o.w4;
        d1 = o.d1; d2 = o.d2; ds->b = ss->b;
    }
    E44 &operator=(const E44 &o) {
        const Sub44 *ss = (const Sub44 *)&o.w4;
        Sub44 *ds = (Sub44 *)&w4;
        ds->c = ss->c; ds->b = ss->b;
        w1 = o.w1; w2 = o.w2; w3 = o.w3; w4 = o.w4;
        d1 = o.d1; d2 = o.d2; d3 = o.d3; d4 = o.d4;
        return *this;
    }
    ~E44() { vt = SwgButtonControllerVtable; for (char *p = (char *)w4; p != (char *)b; p += 8) { } }
};
struct V44 { int al; unsigned b, e, c; };
struct In9 { int w; char *b, *e, *c; In9() {} In9(const In9 &o) : w(o.w), b(o.b), e(o.e), c(o.c) {} ~In9() { for (char *p = b; p != e; p += 36) { } } };
struct Nd9 { int f0, f1; In9 v; int g[8]; static void *operator new(unsigned, void *p) throw() { return p; } };
struct IL { int *b, *e; };
struct JI { int a, b, c; };
struct JL { JI *b, *e; };
struct V56 { int al; Nd9 *b, *e, *c; };

void SwgHeapFree(void *);
struct It44 {
    E44 *p;
    E44 &operator*() const { return *p; }
    It44 &operator++() { ++p; return *this; }
    bool operator!=(const It44 &o) const { return p != o.p; }
};
static inline It44 mkIt44(E44 *p) { It44 i; i.p = p; return i; }
static inline void kill44(E44 *f, E44 *l) {
    for (; f != l; ++f) (*(void (**)(void *))*(void **)f)(f);
}
/* @draft 0x061ee0 us f_061ee0
   Remaining difference (41 of 42 words, 152 vs 168 bytes): moved into the E44 namespace so the record is constructed by the shared copy constructor; retail keeps the by-value class iterator in a stack slot (sw at entry, lw/sw around the increment) and reads the record fields in the order sub8, +40, +4..+16, sub4, +28..+36 with the vtable stored last; here the iterator is promoted to a register (no call in the loop to force the slot, unlike f_0659fc) and the field order is the constructor's own.
   WHAT IT DOES: uninitialized copy of 44-byte polymorphic records through a class iterator: copy-constructs each record of [first, last) in place at res (skipping a null slot) and returns the end of res; the fourth argument is the library's empty type tag. */
extern "C" E44 *f_061ee0(It44 first, It44 last, E44 *res, int tag) {
    for (; first != last; ++first, ++res) new (res) E44(*first);
    return res;
}

/* @draft 0x05c2b0 us f_05c2b0
   WHAT IT DOES: vector insert helper (_M_insert_aux) for a vector of 44-byte polymorphic elements: with spare capacity it copy-constructs the last element one slot up, shifts [pos, end-1) up by one and assigns a copy of the value to pos; otherwise it allocates twice the size (1 when empty), copies [begin,pos), the value and [pos,end) into it (destroying and freeing the new block and rethrowing on an exception), destroys and frees the old block and stores the new begin, end and capacity. */
void f_05c2b0(V44 *vv, E44 *pos, const E44 *x) {
  struct W { int al; E44 *b, *e, *c; };
  W *v = (W *)vv;
  if (v->e != v->c) {
    E44 *e = v->e;
    new (e) E44(e[-1]);
    v->e = e + 1;
    E44 xc(*x);
    E44 *last = e - 1, *dst = e;
    int n = last - pos;
    while (n > 0) { --last; --dst; *dst = *last; --n; }
    *pos = xc;
    return;
  }
  unsigned old = v->e - v->b;
  unsigned len = old != 0 ? 2 * old : 1;
  E44 *ns = (E44 *)SwgHeapAlloc(len * 44);
  E44 *nf = ns;
  try {
    nf = f_061ee0(mkIt44(v->b), mkIt44(pos), nf, 0);
    new (nf) E44(*x);
    ++nf;
    nf = f_061ee0(mkIt44(pos), mkIt44(v->e), nf, 0);
  } catch (...) {
    kill44(ns, nf);
    if (ns) SwgHeapFree(ns);
    throw;
  }
  kill44(v->b, v->e);
  if (v->b) SwgHeapFree(v->b);
  v->c = ns + len;
  v->e = nf;
  v->b = ns;
}

/* @draft 0x059cd4 us f_059cd4
   WHAT IT DOES: stores the source object and id at +8/+4, clears the 44-byte element vector at +12 and reserves one slot per entry of the source's int list at +80; for each entry builds a 44-byte element (f_160834) from the table at +56 of the source and appends it (f_05c2b0 when full); then does the same for the 12-byte entries at +68 into the 56-byte element vector at +28 (f_15fd18, f_060f8c), and finally calls f_161df8 on the member at +52. */
void f_059cd4(char *self, int a1, char *src) {
    *(char **)(self + 8) = src;
    *(int *)(self + 4) = a1;
    f_060d18(self + 12, *(void **)(self + 16), *(void **)(self + 20));
    IL *l = (IL *)(src + 80);
    f_05bfe4(self + 12, l->e - l->b);
    int *it = l->b;
    int *ie = l->e;
    V44 *v = (V44 *)(self + 12);
    for (; it != ie; ++it) {
        E44 t;
        char *s = *(char **)(self + 8);
        f_160834(&t, *(char **)s + *(int *)(*(char **)(s + 56) + *it * 8 + 4));
        if (v->e == v->c) f_05c2b0(v, (E44 *)v->e, &t);
        else { new ((void *)v->e) E44(t); v->e += 44; }
    }
    char *o = *(char **)(self + 8);
    V56 *w = (V56 *)(self + 28);
    f_060e40(w, *(void **)(self + 32), *(void **)(self + 36));
    JL *m = (JL *)(o + 68);
    f_05c154(w, m->e - m->b);
    JI *ji = m->b;
    JI *je = m->e;
    for (; ji != je; ++ji) {
        Nd9 t;
        f_15fd18(&t, *(void **)(self + 4), self, *(void **)(self + 8), w->e - w->b, ji);
        if (w->e == w->c) f_060f8c(w, w->e, &t);
        else { new (w->e) Nd9(t); ++w->e; }
    }
    f_161df8(self + 52, (void *)a1);
}
}
}

/* ---- swg11d ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 4, worker swg11d */
namespace swg11d {
extern "C" {

void SwgHandleReset(void *);
void *SwgObjectNew(unsigned);
void SwgObjectDelete(void *);
void SwgHandleInit(void *, void *);
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgStringRelease(void *);
void f_05e4a8(void *, void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
extern char ASFloatVtable[];
extern char ASIntegerVtable[];
extern char ASStringVtable[];
extern int D_1a2f88; /* constant member pointer, second word */

struct Hn { char *p; int *rc; int pad[2]; ~Hn() { SwgHandleReset(this); } };
struct Hr { char *p; int *rc; int pad[2]; Hr(void *o) { SwgHandleInit(this, o); } ~Hr() { SwgHandleReset(this); } };
struct It { char *n; It() {} It(const It &o) { n = o.n; } };
struct P8 { int a, b; };
struct Em { ~Em() {} };
struct Sg { char *p; int pad[3]; ~Sg() { SwgStringRelease(this); } };
struct Vx {
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual int s6(); virtual void s7(); virtual void *s8(); virtual void s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual void s20(); virtual Sg s21(); virtual void s22(); virtual void s23(); virtual long long s24();
};
struct Pa { };
typedef void (Pa::*Pm)(void *);
struct PmW { int a, b; };

struct ObBase {
    void *vt; int z; unsigned char b; int w[4];
    ~ObBase() { SwgVariableBase_base_dtor(this); }
};
struct ObS : ObBase {
    char *s;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    ObS(const Sg &a) {
        vt = ASStringVtable; b = 1; w[0] = -1;
        z = 0; w[1] = 0; w[2] = 0; w[3] = 0;
        f_05e4a8(&s, (void *)&a);
    }
};
struct ObP {
    void *vt; int z; int a, b;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    ObP(long long v) { vt = ASFloatVtable; z = 0; a = (int)v; b = (int)(v >> 32); }
};
struct ObI {
    void *vt; int z; int c;
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *) {}
    ObI() { Em e; vt = ASIntegerVtable; z = 0; c = 0; }
};

/* @draft 0x05fce4 us f_05fce4
   WHAT IT DOES: pops two counted handles from the argument stack at +328, asks both objects for their type code (virtual slot 6) and picks a receiver by the type pair: for (non-7, 7) a boxed string object built from the second object's string (slot 21); for (5, 6) and for (5, 5) with the member pointer equal to the constant one, a boxed 8-byte pair object from slot 24; for type 3 a fresh boxed zero; otherwise the handle of slot 8. Calls the passed pointer-to-member function (virtual dispatch when the low bit of its adjustment is set) on that receiver with the first object, then reports the stack position to HandleListInsert with the receiver.
   Remaining difference: unscored first draft. */
void f_05fce4(char *self, Pm *pmp) {
    Pm pm = *pmp;
    Pm *pq = &pm;
    char *t = self + 328;
    Hn h1;
    It a;
    int o[4];
    It b;
    char *nd;
    a.n = *(char **)(t + 4);
    nd = *(char **)(a.n + 4);
    h1.rc = *(int * volatile *)(nd + 12);
    h1.p = *(char * volatile *)(nd + 8);
    a.n = nd;
    if (h1.rc) *h1.rc += 1;
    a.n = *(char **)(t + 4);
    b.n = (a.n = *(char **)(a.n + 4));
    HandleListErase(o, t, &b);
    Hn h2;
    b.n = *(char **)(t + 4);
    nd = *(char **)(b.n + 4);
    h2.rc = *(int * volatile *)(nd + 12);
    h2.p = *(char * volatile *)(nd + 8);
    b.n = nd;
    if (h2.rc) *h2.rc += 1;
    b.n = *(char **)(t + 4);
    a.n = (b.n = *(char **)(b.n + 4));
    HandleListErase(o, t, &a);
    int s2 = ((Vx *)h2.p)->s6();
    int ty = ((Vx *)h1.p)->s6();
    if (s2 != 7 && ty == 7) {
        Hr r(new ObS(((Vx *)h2.p)->s21()));
        (((Pa *)r.p)->**pq)(h1.p);
        o[0] = *(int *)(t + 4);
        HandleListInsert(&b, t, o, &r);
        return;
    }
    if ((s2 == 5 && ty == 6) ||
        (s2 == 5 && ty == 5 && ((PmW *)&pm)->a == 120 && ((PmW *)&pm)->b == D_1a2f88)) {
        Hr r(new ObP(((Vx *)h2.p)->s24()));
        (((Pa *)r.p)->**pq)(h1.p);
        o[0] = *(int *)(t + 4);
        HandleListInsert(&b, t, o, &r);
        return;
    }
    if (s2 == 3) {
        Hr r(new ObI);
        (((Pa *)r.p)->**pq)(h1.p);
        o[0] = *(int *)(t + 4);
        HandleListInsert(&b, t, o, &r);
        return;
    }
    Hr r(((Vx *)h2.p)->s8());
    (((Pa *)r.p)->**pq)(h1.p);
    o[0] = *(int *)(t + 4);
    HandleListInsert(&b, t, o, &r);
}

}
}

/* ---- w60: functions written after the first pass ---- */
namespace swgW60 {
extern "C" {
extern char ASFunctionVtable[];
void f_0604dc(void *);
void ASSObject_base_dtor(void *) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");

/* @implements 0x063068 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD1Ev
   WHAT IT DOES: stores the vtable address ASFunctionVtable into the object, destroys the sub-object at +32 with f_0604dc, then runs the base destructor ASSObject_base_dtor on the object.
   HOW: derived destructor that sets the vtable, a member whose destructor calls f_0604dc and a base whose destructor calls ASSObject_base_dtor (the base gives the landing pad around the member destructor); same pattern as ASString_dtor.
   WAITS: no
   entry: a0 = object; exit: none */
struct Base063068 {
    void *vt; int pad[7];
    ~Base063068() { ASSObject_base_dtor(this); }
};
struct Mem063068 {
    int p;
    ~Mem063068() { f_0604dc(this); }
};
struct Der063068 : Base063068 {
    Mem063068 m;
    ~Der063068() { vt = ASFunctionVtable; }
};
void ASFunction_dtor(char *s) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD1Ev");
void ASFunction_dtor(char *s) {
    ((Der063068 *)s)->~Der063068();
}

extern const char *f_15c098(void *, int, int);
void f_05a3e8(void *, const char *, void *);
void f_05e4a8(void *, void *) throw();
struct EmptyAlloc064454 { ~EmptyAlloc064454() {} };
struct Str064454 {
    char *p;
    Str064454(const char *s, EmptyAlloc064454 &a) { f_05a3e8(this, s, &a); }
    Str064454(const Str064454 &o) { f_05e4a8(this, (void *)&o); }
};
struct Owner064454 { int m0, m4; };
struct Item064454 {
    int m0, m4;
    unsigned char flag;
    Owner064454 *owner;
    int idx;
    int m20;
    Str064454 *shared;
    Str064454 inl;
};
/* @implements 0x064454 us f_064454
   WHAT IT DOES: returns by value the name of an item: the embedded string at +28 when the item is flagged, the shared string at +24 when it has no table index, otherwise the string looked up in the owner's table at the index.
   HOW: three separate returns (cross-jumping merges the two copy constructions only after register allocation, which is what puts a1 = item + 28 in the jump's delay slot); the flag is an unsigned char (lbu); the lookup builds a string from the table's C string with an empty-destructor allocator at sp+0.
   WAITS: no
   entry: a0 = result string, a1 = item; exit: v0 = a0 */
Str064454 f_064454(Item064454 *o) {
    if (o->flag) {
        return Str064454(o->inl);
    }
    int idx = o->idx;
    if (idx == -1) {
        return Str064454(*o->shared);
    }
    EmptyAlloc064454 a;
    return Str064454(f_15c098((void *)o->owner->m4, 7, idx), a);
}

extern char D_1a4d14[];
int f_15e078(void *, char *);
void SwgStringRelease(void *);
struct Str06b624 {
    char *p;
    ~Str06b624() { SwgStringRelease(this); }
};
struct Val06b624 {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual int kind();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual Str06b624 text();
    virtual void v22();
    virtual int count();
};
/* @implements 0x06b624 us f_06b624
   WHAT IT DOES: for a value whose kind (slot 6) is 7 (string) and a non-null out, takes the value's text (slot 21, a string returned by value), writes the byte D_1a4d14 at the end of its data and hands the data to f_15e078 with out, returning that result; for any other kind returns the value's count (slot 23) minus one; -1 when out is null.
   HOW: the string temporary has a destructor (SwgStringRelease), which gives the landing pad; every virtual call re-reads the value through the pointer.
   WAITS: no
   entry: a1 = out, a2 = pointer to the value; exit: v0 = result */
int f_06b624(void *self, void *out, Val06b624 **pp) {
    int r = -1;
    if ((*pp)->kind() == 7) {
        if (out) {
            Str06b624 s = (*pp)->text();
            s.p[*(int *)(s.p - 12)] = D_1a4d14[0];
            r = f_15e078(out, s.p);
        }
    } else {
        r = (*pp)->count() - 1;
    }
    return r;
}

}
}

/* ---- swgGlyph: the drawing of one picture item ---- */
namespace swgGlyph {
struct Colour { unsigned char r, g, b, a; };
struct PictureItem { int index; int w4[4]; unsigned short blend; short h22; Colour colour; };   /* 28 bytes */
struct PictureDraw { int id; short h4; unsigned short blend; int w8[3]; Colour colour; };     /* 24 bytes */
struct DrawState { float m[12]; float x, y; float w56, w60; float tint[4]; };
struct Picture { int w0; char name[1]; };
struct PictureHook {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8();
    virtual int draw(Picture *p, float x, float y, float r, float g, float b, float a);   /* 9 */
    int blend;      /* +4 */
    int depth;      /* +8 */
};
struct PictureTarget {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual void draw(const PictureDraw *p, int arg, DrawState *state);                   /* 10 */
};
struct PictureTable { int w0, w4; Picture **items; int w12; PictureHook *hook; };
int ParseInt(const char *) __asm__("atoi");
extern "C" {
/* @draft 0x04de10 us f_04de10
   WHAT IT DOES: draws one picture item of a movie. When the table has a hook object it is told the item's blend and depth and offered the picture with its position and tinted colour (each byte over 255, times the state's tint); when there is none or it declines, a 24-byte draw record with the number the picture's name spells, its blend and colour goes to the target's slot 10.
   entry: a0 = picture table, a1 = target, a2 = unused, a3 = item, t0 = argument passed on, t1 = drawing state; exit: none
   Remaining difference (compiled 372 bytes, retail 384; 48/96 words differ): s3/s4 are exchanged and retail computes the item's offset apart in the two arms; ours shares it. */
void f_04de10(PictureTable *self, PictureTarget *target, int unused, const PictureItem *item, int arg, DrawState *state) {
    PictureHook *hook = self->hook;
    int index = item->index;
    if (hook) {
        hook->blend = item->blend;
        hook->depth = (int)state->m[3];
        if (hook->draw(self->items[index], state->x, state->y,
                       item->colour.r / 255.0f * state->tint[0], item->colour.g / 255.0f * state->tint[1],
                       item->colour.b / 255.0f * state->tint[2], item->colour.a / 255.0f * state->tint[3])) return;
    }
    PictureDraw draw;
    draw.id = ParseInt(self->items[index]->name);
    draw.colour = item->colour;
    draw.blend = item->blend;
    target->draw(&draw, arg, state);
}
}
}

/* ---- swgVm: the script machine's own functions (the virtuals of swg::ASContext<>), written on one set of classes ----
   The machine keeps a list of counted value handles as its operand stack (+328) and another as its scope chain (+340).
   Popping is back() followed by pop_back(), pushing is push_back() of a temporary handle around a new value object.
   Two different empty allocator objects are declared where retail declares them: a CharAllocator in the value objects'
   operator new / operator delete and in the string class, a CountAllocator in the handle constructor. */
#undef W
#undef B
#undef FLD
#undef DBL
inline void *operator new(unsigned, void *p) throw() { return p; }
namespace swgVm {
void *HeapAlloc(unsigned) __asm__("SwgHeapAlloc");
void HeapFree(void *) __asm__("SwgHeapFree");
void HeapFreeNt(void *, void *) __asm__("SwgHeapFreeNoThrow");
void HandleReset(void *) __asm__("SwgHandleReset");
void HandleInit(void *, void *) __asm__("SwgHandleInit");
void HandleCopy(void *, const void *) throw() __asm__("f_05dc90");
void HandleDestroy(void *) __asm__("f_05daec");
unsigned CpuSuspendIntr() __asm__("sceKernelCpuSuspendIntr");
void CpuResumeIntr(unsigned) __asm__("sceKernelCpuResumeIntr");
void VariableBaseDtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void ThrowOutOfRange(const char *) __asm__("f_131378");
void SObjectDtor(void *) throw() __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void IntVectorDtor(void *) throw() __asm__("f_06050c");
void IntVectorBaseDtor(void *) throw() __asm__("f_0604dc");
void ElementVectorBaseDtor(void *) throw() __asm__("f_060670");
void DestroyHandles(void *, void *, int) __asm__("f_0606a0");
void HookMapCtor(void *, const void *, const void *) __asm__("f_04ea4c");
void ClipVectorDtor(void *) throw() __asm__("f_05f4a0");
void LevelMapCtor(void *, const void *, const void *) __asm__("f_05f4d0");
void TreeNext(void *) throw() __asm__("RbTreeIteratorIncrement");
struct TreeNode;
TreeNode *RebalanceForErase(TreeNode *, TreeNode *&, TreeNode *&, TreeNode *&) __asm__("f_05cc58");
void *DynamicCast(const void *, const void *, const void *, int) throw() __asm__("__dynamic_cast") __attribute__((pure));
extern "C" {
extern char ASNullVtable[], ASUndefinedVtable[], ASBooleanVtable[], ASIntegerVtable[], ASFloatVtable[], ASStringVtable[];
extern char ASSObjectVtable[], ASMovieClipVtable[], ASStackPosValueVtable[], ASFunctionVtable[], ASPropertyHandlerVtable[], ASSoundObjectVtable[], ASArrayVtable[];
extern char D_1a4d14[], D_1a2ffc[], D_1a2e90[], D_1a2e94[], D_1a2e9c[], D_1a2ea0[], D_1a302c[], D_291400[];
extern const char *D_1d2d7c[];
extern unsigned char D_1d2dc8[14][14];
extern char D_1a2fc4[], D_1a2fcc[], D_1a2fd4[];
}
extern char VariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE");
extern char SObjectTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectE");
extern char MovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");
extern char StackPosTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE13StackPosValueE");
extern char FunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE");

struct CharAllocator { ~CharAllocator() {} };
struct CountAllocator { ~CountAllocator() {} };
struct NodeAllocator { ~NodeAllocator() {} };
struct VectorAllocator { ~VectorAllocator() {} };
struct MapAllocator { ~MapAllocator() {} };
struct Variable;
struct HandleVector;
struct HookName;
struct ASContext;
struct Str;
void StrFromChars(Str *, const char *, const CharAllocator *) __asm__("f_05a3e8");
void StrCopy(Str *, const Str *) __asm__("f_05e4a8");
void StrSubstring(Str *, const Str *, unsigned, unsigned) __asm__("f_05bf40");
void StrRelease(void *) __asm__("SwgStringRelease");

/* the counted string: a pointer to the characters, with length at -12 and count at -4 */
struct Str {
    char *p;
    void unshare() __asm__("f_060ac4");
    char &operator[](unsigned i) { if (((int *)p)[-1] >= 0) unshare(); return p[i]; }
    Str() throw() {
        char *rep = D_291400;
        unsigned intr = CpuSuspendIntr();
        volatile int *c = (volatile int *)(rep + 8);
        int o = *c; (void)o;
        *c += 1;
        CpuResumeIntr(intr);
        p = rep + 12;
    }
    Str(const char *s, const CharAllocator &a = CharAllocator()) { StrFromChars(this, s, &a); }
    Str(const Str &o) { StrCopy(this, &o); }
    Str(const Str &o, unsigned pos, unsigned n) { StrSubstring(this, &o, pos, n); }
    unsigned length() const { return *(unsigned *)(p - 12); }
    const char *c_str() const { p[length()] = D_1a4d14[0]; return p; }
    Str substr(unsigned pos, unsigned n) const {
        if (pos > length()) ThrowOutOfRange(D_1a2ffc);
        return Str(*this, pos, n);
    }
    Str &operator=(const Str &o) __asm__("f_05fadc");
    ~Str() {
        CharAllocator g;
        char *s0 = p;
        char *s2 = s0 - 12;
        unsigned intr = CpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        CpuResumeIntr(intr);
        if (s1 <= 0) HeapFreeNt(s2, &g);
    }
};
/* the same string where retail calls the destructor out of line */
struct StrOut {
    char *p;
    StrOut(const char *s, const CharAllocator &a = CharAllocator()) { StrFromChars((Str *)this, s, &a); }
    ~StrOut() { StrRelease(this); }
};

/* the reference-counted holder of a value object */
enum HandleOutOfLine { handleOutOfLine };
struct VarHandle {
    Variable *object;
    int *refs;
    VarHandle() { CountAllocator g; object = 0; refs = 0; }
    VarHandle(void *p) {
        CountAllocator g;
        object = (Variable *)p;
        refs = 0;
        if (p) { int *n = (int *)HeapAlloc(4); *n = 1; refs = n; }
    }
    VarHandle(HandleOutOfLine, void *p) { HandleInit(this, p); }
    VarHandle(const VarHandle &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    VarHandle &operator=(const VarHandle &o) {
        if (this != &o) { HandleReset(this); object = o.object; refs = o.refs; if (refs) ++*refs; }
        return *this;
    }
    ~VarHandle() { HandleReset(this); }
    Variable *operator->() const { return object; }
    bool isNull() const { return object == 0; }
};
struct VarHandleInit : VarHandle { VarHandleInit(void *p) : VarHandle(handleOutOfLine, p) {} };

/* the operand stack and the scope chain: a circular doubly linked list of handles */
struct ListNodeBase { ListNodeBase *next, *prev; };
struct ListNode : ListNodeBase { VarHandle value; };
struct ListIter {
    ListNodeBase *node;
    ListIter(ListNodeBase *n) : node(n) {}
    ListIter(const ListIter &o) : node(o.node) {}
    ListIter &operator=(const ListIter &o) { node = o.node; return *this; }
    ListIter &operator++() { node = node->next; return *this; }
    ListIter operator++(int) { ListIter tmp = *this; node = node->next; return tmp; }
    ListIter &operator--() { node = node->prev; return *this; }
    VarHandle &operator*() const { return ((ListNode *)node)->value; }
    bool operator!=(const ListIter &o) const { return node != o.node; }
};
struct HandleList {
    int alloc;
    ListNodeBase *head;
    ListIter erase(ListIter pos) __asm__("HandleListErase");
    ListIter insert(ListIter pos, const VarHandle &x) __asm__("HandleListInsert");
    ListIter eraseRange(ListIter first, ListIter last) { while (first != last) erase(first++); return last; }
    ListIter begin() { return ListIter(head->next); }
    ListIter end() { return ListIter(head); }
    VarHandle &back() { ListIter tmp = end(); --tmp; return *tmp; }
    void pop_back() { ListIter tmp = end(); erase(--tmp); }
    void push_back(const VarHandle &x) { insert(end(), x); }
};

/* the machine's set of names that the movie does not know, and a reference to an entry of it */
struct TreeNode { int color; TreeNode *parent, *left, *right; };
struct NameNode : TreeNode { Str value; };
struct NameIter {
    TreeNode *node;
    NameIter(const NameIter &o) : node(o.node) {}
};
struct NameInsert {
    NameIter first;
    bool second;
    NameInsert(const NameIter &f, const bool &s) : first(f), second(s) {}
    NameInsert(const NameInsert &o) : first(o.first), second(o.second) {}
};
struct NameSet {
    int alloc;
    TreeNode *header;
    int count;
    NameInsert insertUnique(const Str &s) __asm__("f_05e540");
    NameInsert insert(const Str &s) {
        NameInsert p = insertUnique(s);
        const NameInsert &r = NameInsert(p.first, p.second);
        return r;
    }
};
struct NameRef {
    NameSet *set;
    const Str *key;
    NameRef() : set(0), key(0) {}
    NameRef(const NameRef &o) : set(o.set), key(o.key) {}
    NameRef(NameSet *s, const Str &n) : set(s) {
        NameInsert r = s->insert(n);
        key = &((NameNode *)r.first.node)->value;
    }
    NameRef &operator=(const NameRef &o) { set = o.set; key = o.key; return *this; }
};
int FindName(void *movie, int kind, const char *name) __asm__("f_15c07c");
int NameToId(void *movie, int name) __asm__("f_15c0f0");
const char *MovieGetString(void *movie, int kind, int id) __asm__("_ZN3swg5Movie9GetStringEii");

/* a member name: the movie's id for it, or a reference to an entry of the machine's own name set */
struct PropertyKey {
    ASContext *owner;
    int id;
    NameRef name;
    PropertyKey() : owner(0), id(-1) {}
    PropertyKey(ASContext *o, int i) : owner(o), id(i) {}
    PropertyKey(ASContext *o, const char *s);
    PropertyKey(ASContext *o, const Str &s);
    bool known() const { return id != -1; }
    bool operator==(const PropertyKey &o) const { return equal(o); }
    bool equal(const PropertyKey &o) const __asm__("f_05df80");
    const char *c_str() const;
    Str text() const;
};

struct Clip { char pad0[20]; Clip *parent; char pad24[140]; int name; char pad168[164]; Variable *object; void *host; };

/* the arguments of a call */
struct HandleVectorBase {
    int alloc;
    VarHandle *first, *last, *cap;
    HandleVectorBase() : first(0), last(0), cap(0) {}
    ~HandleVectorBase() { if (first) HeapFree(first); }
};
struct HandleVector : HandleVectorBase {
    HandleVector(int n) { reserve(n); }
    ~HandleVector() { for (VarHandle *p = first, *e = last; p != e; ++p) HandleReset(p); }
    void reserve(int n) __asm__("f_05be04");
    void grow(VarHandle *pos, const VarHandle &x) __asm__("f_0606e4");
    void push_back(const VarHandle &x) { if (last != cap) { new (last) VarHandle(x); ++last; } else grow(last, x); }
    bool empty() const { return first == last; }
};
struct HookName { const char *name; int kind; int w8[2]; };

/* the script values (slot numbers are retail's vtable slots) */
struct Variable {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual int kind();                                             /* 6 */
    virtual const char *kindName();                                 /* 7 */
    virtual void v8();
    virtual Clip *clip();                                           /* 9 */
    virtual void v10(); virtual void v11(); virtual void v12();
    virtual VarHandle getMember(const PropertyKey &key);            /* 13 */
    virtual void setMember(const PropertyKey &key, VarHandle value);/* 14 */
    virtual VarHandle call(const PropertyKey &key, const HandleVector &args); /* 15 */
    virtual void deleteMember(const PropertyKey &key);              /* 16 */
    virtual void v17();
    virtual void enumerate(HandleList *out);                        /* 18 */
    virtual void enumerateValues(HandleList *out);                  /* 19 */
    virtual PropertyKey toKey(ASContext *vm);                       /* 20 */
    virtual Str toString();                                         /* 21 */
    virtual bool toBool();                                          /* 22 */
    virtual int toInteger();                                        /* 23 */
    virtual double toNumber();                                      /* 24 */
    virtual void v25(); virtual void v26(); virtual void v27(); virtual void v28(); virtual void v29(); virtual void v30();
    virtual void v31(); virtual void v32(); virtual void v33(); virtual void v34(); virtual void v35(); virtual void v36();
    virtual bool compare37(Variable *o); virtual bool compare38(Variable *o);
    virtual bool compare39(Variable *o); virtual bool compare40(Variable *o);
    virtual const HookName *hooks();                                /* 41 */
    virtual void attach(ASContext *vm);                             /* 42 */
};
static inline void *castClip(Variable *v) { return v ? DynamicCast(v, VariableTypeInfo, MovieClipTypeInfo, 0) : 0; }
static inline void *castSObject(Variable *v) { return v ? DynamicCast(v, VariableTypeInfo, SObjectTypeInfo, 0) : 0; }
static inline void *castStackPos(Variable *v) { return v ? DynamicCast(v, VariableTypeInfo, StackPosTypeInfo, 0) : 0; }
static inline void *castFunction(Variable *v) { return v ? DynamicCast(v, VariableTypeInfo, FunctionTypeInfo, 0) : 0; }

/* the objects retail builds inline */
struct ValueBase {
    void *vt;
    int tag;
    ValueBase(void *v) : vt(v), tag(0) {}
    ~ValueBase() { VariableBaseDtor(this); }
    static void *operator new(unsigned n) { CharAllocator g; unsigned *p = (unsigned *)HeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { CharAllocator g; HeapFree((char *)p - 4); }
};
struct ASNull : ValueBase { ASNull() : ValueBase(ASNullVtable) {} };
struct ASUndefined : ValueBase { ASUndefined() : ValueBase(ASUndefinedVtable) {} };
struct ASBoolean : ValueBase { bool value; ASBoolean(bool v) : ValueBase(ASBooleanVtable), value(v) {} };
struct ASInteger : ValueBase { int value; ASInteger(int v) : ValueBase(ASIntegerVtable), value(v) {} };
struct ASFloat : ValueBase { double value; ASFloat(double v) : ValueBase(ASFloatVtable), value(v) {} };
struct ASStackPos : ValueBase { ListIter pos; ASStackPos(ListIter p) : ValueBase(ASStackPosValueVtable), pos(p) {} ListIter position() const { return pos; } };
struct ASString : ValueBase {
    bool hasText;
    PropertyKey key;
    Str text;
    ASString() : ValueBase(ASStringVtable), hasText(true) {}
    ASString(const Str &s) : ValueBase(ASStringVtable), hasText(true), text(s) {}
    ASString(const PropertyKey &k) : ValueBase(ASStringVtable), hasText(false), key(k) {}
};
/* the member iterator: a node of a member map, value handle at +32 */
struct MemberNode : TreeNode { PropertyKey key; VarHandle value; };
struct MemberIter {
    TreeNode *node;
    MemberIter(TreeNode *n) : node(n) {}
    MemberIter(const MemberIter &o) : node(o.node) {}
    MemberNode *operator->() const { return (MemberNode *)node; }
    bool operator!=(const MemberIter &o) const { return node != o.node; }
    MemberIter &operator++() { TreeNext(this); return *this; }
};
struct MemberMap {
    int alloc;
    TreeNode *header;
    int count;
    int compare;
    MemberIter find(const PropertyKey &k) __asm__("f_05dddc");
    MemberMap() : header(0) {
        { NodeAllocator g; header = (TreeNode *)HeapAlloc(40); }
        count = 0;
        header->color = 0;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
struct SObject : ValueBase {
    MemberMap members;
    SObject() : ValueBase(ASSObjectVtable) {}
    SObject(void *derived) : ValueBase(ASSObjectVtable) { vt = derived; }
    ~SObject() { SObjectDtor(this); }
    MemberIter begin() { return MemberIter(members.header->left); }
    MemberIter end() { return MemberIter(members.header); }
};
/* the parameter list of a script function */
struct IntVector {
    int alloc;
    int *first, *last, *cap;
    IntVector(const VectorAllocator &a = VectorAllocator()) : first(0), last(0), cap(0) {}
    ~IntVector() { IntVectorDtor(this); }
    void reserve(int n) __asm__("f_05b780");
    void grow(int *pos, const int &v) __asm__("f_06053c");
    void push_back(const int &v) { if (last != cap) { new (last) int(v); ++last; } else grow(last, v); }
};
struct ASFunction : SObject {
    ASContext *owner;       /* +24 */
    int entry;              /* +28 */
    IntVector params;       /* +32 */
    ASFunction(ASContext *vm, int at, int n) : SObject(ASFunctionVtable), owner(vm), entry(at) { params.reserve(n); }
};
/* the same object copied: a throwing copy of the parameters leaves only the vector's base to clean up */
struct IntVectorBase {
    int alloc;
    int *first, *last, *cap;
    IntVectorBase() : first(0), last(0), cap(0) {}
    ~IntVectorBase() { IntVectorBaseDtor(this); }
};
struct IntVectorCopy : IntVectorBase {
    IntVectorCopy(const IntVector &o) { if (o.first != o.last) assign(o); }
    void assign(const IntVector &o) __asm__("f_05b858");
};
struct ASFunctionCopy : SObject {
    ASContext *owner;
    int entry;
    IntVectorCopy params;
    ASFunctionCopy(const ASFunction &o) : SObject(ASFunctionVtable), owner(o.owner), entry(o.entry), params(o.params) {}
};
/* the elements of a script array, where retail destroys the vector out of line */
struct ElementVectorBase {
    int alloc;
    VarHandle *first, *last, *cap;
    ElementVectorBase() : first(0), last(0), cap(0) {}
    ~ElementVectorBase() { ElementVectorBaseDtor(this); }
};
struct ElementVector : ElementVectorBase {
    ElementVector(const VectorAllocator &a = VectorAllocator()) {}
    ~ElementVector() { DestroyHandles(first, last, 0); }
    void reserve(int n) __asm__("f_05be04");
    void grow(VarHandle *pos, const VarHandle &x) __asm__("f_0606e4");
    void push_back(const VarHandle &x) { if (last != cap) { new (last) VarHandle(x); ++last; } else grow(last, x); }
};
struct ASArray : SObject {
    ElementVector items;    /* +24 */
    ASArray(int n) : SObject(ASArrayVtable) { items.reserve(n); }
    void add(VarHandle v) { items.push_back(v); }
};
struct HookLess { char unused; };
struct HookMap { int w[4]; HookMap(const HookLess &c = HookLess(), const MapAllocator &a = MapAllocator()) { HookMapCtor(this, &c, &a); } };
struct PropertyObject : SObject { HookMap hooks; int w40[4]; PropertyObject() : SObject(ASPropertyHandlerVtable) {} };

/* the machine's map from a clip of the movie to its script object */
struct ClipEntry {
    PropertyKey key;
    VarHandle object;
    ClipEntry() : object(handleOutOfLine, 0) {}
    ClipEntry(PropertyKey k, VarHandle o) : key(k), object(o) {}
    ClipEntry &operator=(const ClipEntry &o) { key = o.key; object = o.object; return *this; }
};
struct ClipPair {
    Clip *first;
    ClipEntry second;
    ClipPair(Clip *const &f, const ClipEntry &s) : first(f), second(s) {}
};
struct ClipNode : TreeNode { ClipPair value; };
struct ClipIter {
    TreeNode *node;
    ClipIter(TreeNode *n) : node(n) {}
    ClipIter(const ClipIter &o) : node(o.node) {}
    ClipIter &operator=(const ClipIter &o) { node = o.node; return *this; }
    ClipPair *operator->() const { return &((ClipNode *)node)->value; }
    bool operator==(const ClipIter &o) const { return node == o.node; }
    bool operator!=(const ClipIter &o) const { return node != o.node; }
};
static inline bool clipLess(Clip *const &a, Clip *const &b) { return a < b; }
struct ClipMap {
    int alloc;
    TreeNode *header;
    int count;
    ClipIter lowerBound(Clip *const &k) __asm__("f_05f1f4");
    ClipIter insertUnique(ClipIter pos, const ClipPair &v) __asm__("f_05f238");
    ClipIter find(Clip *const &k) __asm__("f_05f56c");
    ClipIter end() { return ClipIter(header); }
    ClipIter insert(ClipIter pos, const ClipPair &v) { return insertUnique(pos, v); }
    void eraseNode(ClipIter pos) {
        TreeNode *n = RebalanceForErase(pos.node, header->parent, header->left, header->right);
        HandleReset(&((ClipNode *)n)->value.second.object);
        HeapFree(n);
        --count;
    }
    void erase(ClipIter pos) { eraseNode(pos); }
    ClipEntry &operator[](Clip *const &k) {
        ClipIter i = lowerBound(k);
        if (i == end() || clipLess(k, i->first)) i = insert(i, ClipPair(k, ClipEntry()));
        return i->second;
    }
};

/* a clip object's children: a vector of clips by level and a map from clip to level */
struct LevelNode : TreeNode { Clip *clip; int level; };
struct LevelIter {
    TreeNode *node;
    LevelIter(TreeNode *n) : node(n) {}
    LevelIter(const LevelIter &o) : node(o.node) {}
    LevelIter &operator=(const LevelIter &o) { node = o.node; return *this; }
    LevelNode *operator->() const { return (LevelNode *)node; }
    bool operator==(const LevelIter &o) const { return node == o.node; }
    bool operator!=(const LevelIter &o) const { return node != o.node; }
};
struct LevelPair { Clip *first; int second; LevelPair(Clip *const &f, const int &s) : first(f), second(s) {} };
struct ClipLess { char unused; };
struct LevelMap {
    int alloc;
    TreeNode *header;
    int count;
    int compare;
    LevelMap(const ClipLess &c = ClipLess(), const MapAllocator &a = MapAllocator()) { LevelMapCtor(this, &c, &a); }
    LevelIter lowerBound(Clip *const &k) __asm__("f_05f954");
    LevelIter insertUnique(LevelIter pos, const LevelPair &v) __asm__("f_05f998");
    LevelIter find(Clip *const &k) __asm__("f_05f5dc");
    LevelIter end() { return LevelIter(header); }
    LevelIter insert(LevelIter pos, const LevelPair &v) { return insertUnique(pos, v); }
    int &operator[](Clip *const &k) {
        LevelIter i = lowerBound(k);
        if (i == end() || clipLess(k, i->clip)) i = insert(i, LevelPair(k, int()));
        return i->level;
    }
    void eraseNode(LevelIter pos) {
        TreeNode *n = RebalanceForErase(pos.node, header->parent, header->left, header->right);
        HeapFree(n);
        --count;
    }
    void erase(LevelIter pos) { eraseNode(pos); }
};
struct ClipVector {
    int alloc;
    Clip **first, **last, **cap;
    ClipVector(const VectorAllocator &a = VectorAllocator()) : first(0), last(0), cap(0) {}
    ~ClipVector() { ClipVectorDtor(this); }
    unsigned size() const { return last - first; }
    void resize(unsigned n, Clip *const &v = 0) __asm__("f_05f6a8");
};
struct SoundObject : SObject { ASString name; SoundObject() : SObject(ASSoundObjectVtable) {} };
struct MovieClipObject : SObject {
    Clip *instance;         /* +24 */
    char flag;              /* +28 */
    ClipVector levels;      /* +32 */
    LevelMap depths;        /* +48 */
    MovieClipObject(Clip *c, char f) : SObject(ASMovieClipVtable), instance(c), flag(f) {}
    Clip *levelAt(unsigned n) const { return n < levels.size() ? levels.first[n] : 0; }
    void setLevel(unsigned n, Clip *c) {
        if (!(n < levels.size())) levels.resize(n + 1);
        levels.first[n] = c;
        depths[c] = n;
    }
    void dropLevel(Clip *c) {
        LevelIter i = depths.find(c);
        if (i != depths.end()) {
            if (levels.first[i->level] == c) levels.first[i->level] = 0;
            depths.erase(i);
        }
    }
    Variable *asVariable() { return (Variable *)this; }
};

/* the machine */
struct ASContext {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual void enterClip(Clip *c);        /* 10 */
    virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16();
    virtual void pushUndefined();           /* 17 */
    virtual void v18(); virtual void v19(); virtual void v20();
    virtual void pushInteger(int v);        /* 21 */
    virtual void v22(); virtual void v23(); virtual void v24();
    virtual void getVariable();             /* 25 */
    virtual void v26(); virtual void v27(); virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31();
    virtual void v32(); virtual void v33(); virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37();
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41(); virtual void v42(); virtual void v43();
    virtual void v44(); virtual void v45(); virtual void v46(); virtual void v47(); virtual void v48(); virtual void v49();
    virtual void v50(); virtual void v51(); virtual void v52(); virtual void v53(); virtual void v54(); virtual void v55();
    virtual void v56(); virtual void v57(); virtual void v58(); virtual void v59(); virtual void v60(); virtual void v61();
    virtual void v62(); virtual void v63(); virtual void v64(); virtual void v65();
    virtual void makeArray();               /* 66 */
    virtual void makeObject();              /* 67 */
    void *movie;                            /* +4 */
    NameSet names;                          /* +8 */
    int w20;
    PropertyKey keyEmpty;                   /* +24, the current scope */
    PropertyKey keyThis;                    /* +40 */
    PropertyKey keyRoot;                    /* +56 */
    PropertyKey keyLevel0;                  /* +72 */
    PropertyKey keyParent;                  /* +88 */
    PropertyKey keyGlobal;                  /* +104 */
    PropertyKey keyPrototype;               /* +120 */
    PropertyKey keyConstructor;             /* +136 */
    PropertyKey keyProto;                   /* +152 */
    PropertyKey keyArray;                   /* +168 */
    PropertyKey keyBoolean;                 /* +184 */
    PropertyKey keyNumber;                  /* +200 */
    PropertyKey keyObject;                  /* +216 */
    PropertyKey keyString;                  /* +232 */
    PropertyKey keySound;                   /* +248 */
    VarHandle global;                       /* +264 */
    VarHandle locals;                       /* +272 */
    VarHandle root;                         /* +280 */
    VarHandle self;                         /* +288 */
    VarHandle registers[4];                 /* +296 */
    HandleList stack;                       /* +328 */
    ListIter frame;                         /* +336 */
    HandleList scopes;                      /* +340 */
    ClipMap clips;                          /* +348 */
    char pad360[12];
    VarHandle clipClass;                    /* +372 */
    VarHandle soundClass;                   /* +380 */
    Variable *extension;                    /* +388 */
    bool extensionReady;                    /* +392 */
};
inline PropertyKey::PropertyKey(ASContext *o, const char *s) : owner(o) {
    id = FindName(o->movie, 7, s);
    if (id == -1) name = NameRef(&owner->names, Str(s));
}
inline PropertyKey::PropertyKey(ASContext *o, const Str &s) : owner(o) {
    id = FindName(o->movie, 7, s.c_str());
    if (id == -1) name = NameRef(&owner->names, s);
}
inline const char *PropertyKey::c_str() const { return id == -1 ? name.key->c_str() : MovieGetString(owner->movie, 7, id); }
inline Str PropertyKey::text() const {
    if (id != -1) return Str(MovieGetString(owner->movie, 7, id));
    return *name.key;
}
static inline Clip *toClip(Variable *v) { return ((Variable *)castClip(v))->clip(); }

VarHandle LookupVariable(ASContext *vm, const PropertyKey &key) __asm__("f_05a61c");
int CallFunction(ASContext *vm, VarHandle self, ASFunction *fn, int ret, bool pushSelf) __asm__("f_05b964");
int CallObject(ASContext *vm, int arg, VarHandle fn, VarHandle self) __asm__("f_05aaf8");
void PlayClip(Clip *clip, int on) __asm__("f_15fb50");
int PrintTrace(const char *, ...) __asm__("iprintf");
typedef bool (Variable::*Compare)(Variable *);
Str operator+(const char *a, const Str &b) __asm__("f_05a44c");
Str operator+(const Str &a, const Str &b) __asm__("f_05a578");
int FormatText(char *, const char *, ...) __asm__("sprintf");
void MakePropertyKey(PropertyKey *key, ASContext *vm, const char *name) __asm__("f_05e6cc");
void ContextStart(ASContext *vm) __asm__("f_05e980");
/* the key a value names in an object: a clip's numbered properties are looked up by their built-in names */
static inline PropertyKey memberKey(ASContext *vm, Variable *object, const VarHandle &name) {
    if (object->kind() == 10 && name->kind() != 7) {
        int i = name->toInteger();
        if ((unsigned)i < 20) return PropertyKey(vm, D_1d2d7c[i]);
    }
    return name->toKey(vm);
}
extern "C" {

/* @draft 0x0529a4 us f_0529a4
   WHAT IT DOES: pushes a null value onto the machine's operand stack.
   HOW: push_back of a temporary handle around a new ASNull; the handle, the object's operator new and the handle constructor each declare the allocator object retail declares.
   entry: a0 = machine; exit: none
   Remaining difference (6/46 words differ, first at +0x2c): the order of the stores around the new object: retail stores the vtable before the size word, the tag before the handle's pointer and the count before the handle's count pointer; ours each the other way round (scheduler ties, cause not found). */
void f_0529a4(ASContext *vm) { vm->stack.push_back(VarHandle(new ASNull)); }

/* @draft 0x052a5c us f_052a5c
   WHAT IT DOES: pushes an undefined value onto the machine's operand stack.
   HOW: as f_0529a4 with ASUndefined.
   entry: a0 = machine; exit: none
   Remaining difference (6/46 words differ, first at +0x2c): the order of the stores around the new object: retail stores the vtable before the size word, the tag before the handle's pointer and the count before the handle's count pointer; ours each the other way round (scheduler ties, cause not found). */
void f_052a5c(ASContext *vm) { vm->stack.push_back(VarHandle(new ASUndefined)); }

/* @draft 0x052b54 us f_052b54
   WHAT IT DOES: pushes a boolean value onto the machine's operand stack.
   HOW: as f_0529a4 with ASBoolean.
   entry: a0 = machine, a1 = value; exit: none
   Remaining difference (4/50 words differ, first at +0x34): two pairs of stores: retail stores the vtable before the size word and the count before the handle's count pointer; ours the other way round (scheduler ties, cause not found). */
void f_052b54(ASContext *vm, bool v) { vm->stack.push_back(VarHandle(new ASBoolean(v))); }

/* @draft 0x052c1c us f_052c1c
   WHAT IT DOES: pushes a number onto the machine's operand stack.
   HOW: as f_0529a4 with ASFloat (a double).
   entry: a0 = machine, a2/a3 = value; exit: none
   Remaining difference (4/54 words differ, first at +0x3c): two pairs of stores: retail stores the vtable before the size word and the count before the handle's count pointer; ours the other way round (scheduler ties, cause not found). */
void f_052c1c(ASContext *vm, double v) { vm->stack.push_back(VarHandle(new ASFloat(v))); }

/* @draft 0x052cf4 us f_052cf4
   WHAT IT DOES: pushes an integer onto the machine's operand stack.
   HOW: as f_0529a4 with ASInteger.
   entry: a0 = machine, a1 = value; exit: none
   Remaining difference (2/50 words differ, first at +0x5c): one pair of stores: retail stores the count before the handle's count pointer; ours the other way round (scheduler tie, cause not found). */
void f_052cf4(ASContext *vm, int v) { vm->stack.push_back(VarHandle(new ASInteger(v))); }

/* @draft 0x05280c us f_05280c
   WHAT IT DOES: pushes a string value that is given by the movie's id for it: the object keeps the key (machine, id) and an empty text.
   HOW: the key is a temporary copied into the new ASString; the empty string shares the static empty rep, counted up with interrupts off inside a throw() constructor.
   entry: a0 = machine, a1 = name id; exit: none
   Remaining difference (compiled 404 bytes, retail 408; 74/102 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_05280c(ASContext *vm, int id) { vm->stack.push_back(VarHandle(new ASString(PropertyKey(vm, id)))); }

/* @implements 0x052dfc us f_052dfc
   WHAT IT DOES: swaps the two values on top of the operand stack.
   HOW: pops both, pushes the first popped, then the second.
   entry: a0 = machine; exit: none */
void f_052dfc(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(a);
    stack.push_back(b);
}

/* @implements 0x052f84 us f_052f84
   WHAT IT DOES: replaces the name on top of the operand stack with the value of the variable it names.
   HOW: pops the name, makes the member key from it (slot 20), looks it up with f_05a61c and pushes the handle that returns.
   entry: a0 = machine; exit: none */
void f_052f84(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    stack.push_back(LookupVariable(vm, name->toKey(vm)));
}

/* @implements 0x0540a0 us f_0540a0
   WHAT IT DOES: replaces the name on top of the operand stack with the member names of the object it refers to: resolves the variable (slot 25), pops it and has it enumerate itself onto the stack (slot 18).
   entry: a0 = machine; exit: none */
void f_0540a0(ASContext *vm) {
    vm->getVariable();
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    h->enumerate(&stack);
}

/* @implements 0x05414c us f_05414c
   WHAT IT DOES: like f_0540a0 with the object's slot 19.
   entry: a0 = machine; exit: none */
void f_05414c(ASContext *vm) {
    vm->getVariable();
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    h->enumerateValues(&stack);
}

/* @implements 0x052720 us f_052720
   WHAT IT DOES: leaves the innermost scope and returns the clip of the scope that is current again (slot 9).
   entry: a0 = machine; exit: v0 = clip */
Clip *f_052720(ASContext *vm) {
    HandleList &scopes = vm->scopes;
    scopes.pop_back();
    return scopes.back()->clip();
}

/* @draft 0x051df8 us f_051df8
   WHAT IT DOES: pops a value and, when it is a movie clip, starts that clip playing (f_15fb50 with 1).
   HOW: the cast result is kept as a plain word: retail lays the call out of line, which a pointer variable's non-null prediction would prevent.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 208 bytes, retail 212; 29/53 words differ): the null arm of the inlined cast: retail branches away and clears the result there, ours clears it in the branch's delay slot. */
void f_051df8(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    unsigned clip = (unsigned)castClip(h.object);
    if (clip) PlayClip(((Variable *)clip)->clip(), 1);
}

/* @implements 0x0524dc us f_0524dc
   WHAT IT DOES: pops a name, looks the variable up, and when it stands for a movie clip makes that clip the current scope (slot 10); returns the clip.
   entry: a0 = machine; exit: v0 = clip or null */
Clip *f_0524dc(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle v = LookupVariable(vm, name->toKey(vm));
    Clip *c = v->clip();
    if (c) vm->enterClip(c);
    return c;
}

/* @draft 0x0525f4 us f_0525f4
   WHAT IT DOES: opens a "with" scope: pops a value and pushes it on the scope chain when it is an object with members, else pushes the current scope again; returns the value's clip (slot 9).
   entry: a0 = machine; exit: v0 = clip
   Remaining difference (37/75 words differ, first at +0x74): the null arm of the inlined cast: retail branches away and clears the result there, ours clears it in the branch's delay slot. */
Clip *f_0525f4(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    if ((unsigned)castSObject(h.object)) vm->scopes.push_back(h);
    else vm->scopes.push_back(vm->scopes.back());
    return h->clip();
}

/* @implements 0x055bc0 us f_055bc0
   WHAT IT DOES: pops a function value and an object and calls the one on the other through f_05aaf8, both handles passed by value; returns its result.
   entry: a0 = machine, a1 = argument for f_05aaf8; exit: v0 = result */
int f_055bc0(ASContext *vm, int arg) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    return CallObject(vm, arg, a, b);
}

/* @draft 0x05687c us f_05687c
   WHAT IT DOES: pops a name, looks the variable up and calls it as a script function with the machine's current "this" (f_05b964); returns that function's result.
   entry: a0 = machine, a1 = return position; exit: v0 = position to go on at
   Remaining difference (20/93 words differ, first at +0xa4): retail does the cast before it copies the handle for the call; ours copies the handle first, so the cast belongs in a statement of its own. */
int f_05687c(ASContext *vm, int ret) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle fn = LookupVariable(vm, name->toKey(vm));
    return CallFunction(vm, vm->self, (ASFunction *)castFunction(fn.object), ret, false);
}

/* @draft 0x054358 us f_054358
   WHAT IT DOES: pops two values and pushes whether the second popped compares true against the first with the member function at D_1a2fc4 (slot 38, equality).
   HOW: the member pointer is copied out of the constant first; the pushed handle is built by the out-of-line SwgHandleInit.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 552 bytes, retail 540; 92/138 words differ): retail reads the stack's head before it copies the member function pointer constant; ours copies the constant first, and is three instructions longer. */
void f_054358(ASContext *vm) {
    Compare op = *(const Compare *)D_1a2fc4;
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandleInit(new ASBoolean((b.object->*op)(a.object))));
}

/* @draft 0x0547d0 us f_0547d0
   WHAT IT DOES: as f_054358 with the member function at D_1a2fcc (slot 39).
   entry: a0 = machine; exit: none
   Remaining difference (compiled 552 bytes, retail 540; 92/138 words differ): retail reads the stack's head before it copies the member function pointer constant; ours copies the constant first, and is three instructions longer. */
void f_0547d0(ASContext *vm) {
    Compare op = *(const Compare *)D_1a2fcc;
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandleInit(new ASBoolean((b.object->*op)(a.object))));
}

/* @draft 0x0549ec us f_0549ec
   WHAT IT DOES: as f_054358 with the member function at D_1a2fd4 (slot 40).
   entry: a0 = machine; exit: none
   Remaining difference (compiled 552 bytes, retail 540; 92/138 words differ): retail reads the stack's head before it copies the member function pointer constant; ours copies the constant first, and is three instructions longer. */
void f_0549ec(ASContext *vm) {
    Compare op = *(const Compare *)D_1a2fd4;
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandleInit(new ASBoolean((b.object->*op)(a.object))));
}

/* @draft 0x054574 us f_054574
   WHAT IT DOES: the untyped equality action: pops two values and pushes whether they are equal, where the 14 by 14 table at D_1d2dc8 says which pairs of kinds can be equal at all and slot 38 of the second popped decides the rest.
   entry: a0 = machine; exit: none
   Remaining difference (9/151 words differ, first at +0xf0): s6 and s7 (the constructor-running flag and the zero) are exchanged, nothing else. */
void f_054574(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASBoolean(D_1d2dc8[b->kind()][a->kind()] && b->compare38(a.object))));
}

/* @draft 0x054c08 us f_054c08
   WHAT IT DOES: the logical "and" action: pops two values and pushes whether both are true (slot 22), asking the second popped first.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 540 bytes, retail 544; 78/136 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_054c08(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASBoolean(b->toBool() && a->toBool())));
}

/* @draft 0x054e28 us f_054e28
   WHAT IT DOES: the logical "or" action: pops two values and pushes whether either is true (slot 22), asking the second popped first.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 544 bytes, retail 548; 79/137 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_054e28(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASBoolean(b->toBool() || a->toBool())));
}

/* @draft 0x05508c us f_05508c
   WHAT IT DOES: the logical "not" action: pops a value and pushes whether it is false (slot 22).
   entry: a0 = machine; exit: none
   Remaining difference (compiled 400 bytes, retail 404; 63/101 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_05508c(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASBoolean(!a->toBool())));
}

/* @draft 0x055444 us f_055444
   WHAT IT DOES: the "to integer" action: pops a value and pushes its integer value (slot 23).
   entry: a0 = machine; exit: none
   Remaining difference (compiled 396 bytes, retail 400; 62/100 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_055444(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASInteger(a->toInteger())));
}

/* @draft 0x0555d4 us f_0555d4
   WHAT IT DOES: the "to string" action: pops a value and pushes its text (slot 21).
   entry: a0 = machine; exit: none
   Remaining difference (compiled 596 bytes, retail 600; 111/150 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_0555d4(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASString(a->toString())));
}

/* @draft 0x05582c us f_05582c
   WHAT IT DOES: the "typeof" action: pops a value and pushes the name of its kind (slot 7) as a string.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 616 bytes, retail 620; 113/155 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_05582c(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASString(Str(a->kindName()))));
}

/* @draft 0x05814c us f_05814c
   WHAT IT DOES: the "string extract" action: pops a count, a 1-based position and a string and pushes the part of the string from there; a position of 0 counts as the start, one past the end raises the string library's range error.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 1068 bytes, retail 1088; 177/272 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_05814c(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle count = stack.back(); stack.pop_back();
    VarHandle start = stack.back(); stack.pop_back();
    VarHandle text = stack.back(); stack.pop_back();
    int v = start->toInteger();
    int pos = v ? v - 1 : 0;
    stack.push_back(VarHandle(new ASString(text->toString().substr(pos, count->toInteger()))));
}

/* @draft 0x055d80 us f_055d80
   WHAT IT DOES: the "delete" action: pops a member name and an object, removes that member and pushes whether it had been defined (its kind was other than 3, undefined).
   entry: a0 = machine; exit: none
   Remaining difference (2/137 words differ, first at +0x158): one pair of stores: retail stores the new object's vtable before its size word; ours the other way round (scheduler tie, cause not found). */
void f_055d80(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    PropertyKey key = name->toKey(vm);
    bool defined = object->getMember(key)->kind() != 3;
    object->deleteMember(key);
    stack.push_back(VarHandle(new ASBoolean(defined)));
}

/* @draft 0x055fa4 us f_055fa4
   WHAT IT DOES: as f_055d80 for a variable: pops a name, removes that member of the machine's current "this" object and pushes whether it had been defined.
   entry: a0 = machine; exit: none
   Remaining difference (2/113 words differ, first at +0x10c): one pair of stores: retail stores the new object's vtable before its size word; ours the other way round (scheduler tie, cause not found). */
void f_055fa4(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    PropertyKey key = name->toKey(vm);
    bool defined = vm->self->getMember(key)->kind() != 3;
    vm->self->deleteMember(key);
    stack.push_back(VarHandle(new ASBoolean(defined)));
}

/* @draft 0x056168 us f_056168
   WHAT IT DOES: the "instance of" action: pops a constructor and an object and pushes whether the object's __proto__.constructor is that constructor.
   entry: a0 = machine; exit: none
   Remaining difference (2/138 words differ, first at +0x138): one pair of stores: retail stores the new object's vtable before its size word; ours the other way round (scheduler tie, cause not found). */
void f_056168(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle ctor = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    VarHandle made = object->getMember(vm->keyProto)->getMember(vm->keyConstructor);
    stack.push_back(VarHandle(new ASBoolean(ctor.object == made.object)));
}

/* @draft 0x053e2c us f_053e2c
   WHAT IT DOES: defines a local variable: takes the value from the operand stack when the flag is set, else a new undefined value; pops the name and sets that member of the machine's locals object.
   entry: a0 = machine, a1 = value is on the stack; exit: none
   Remaining difference (6/157 words differ, first at +0x1a8): the order of the stores around the new object: retail stores the vtable before the size word, the tag before the handle's pointer and the count before the handle's count pointer; ours each the other way round (scheduler ties, cause not found). */
void f_053e2c(ASContext *vm, bool hasValue) {
    VarHandle value;
    if (hasValue) { value = vm->stack.back(); vm->stack.pop_back(); }
    else value = VarHandle(new ASUndefined);
    VarHandle name = vm->stack.back(); vm->stack.pop_back();
    vm->locals->setMember(name->toKey(vm), value);
}

/* @draft 0x0539dc us f_0539dc
   WHAT IT DOES: the "set member" action: pops a value, a member name and an object and sets the member. An object given as the empty string stands for the current scope; for a clip (kind 10) a number below 20 picks one of the built-in property names at D_1d2d7c.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 1108 bytes, retail 1104; 63/277 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_0539dc(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle value = stack.back(); stack.pop_back();
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    if (object->kind() == 7 && object->toKey(vm) == vm->keyEmpty) object = vm->scopes.back();
    Variable *o = object.object;
    o->setMember(memberKey(vm, o, name), value);
}
}
/* the member key without the inlined string destructor (the out-of-line copy of the constructor) */
struct NameRefOut {
    NameSet *set;
    const Str *key;
    NameRefOut(NameSet *s, const StrOut &n) : set(s) {
        NameInsert r = s->insert((const Str &)n);
        key = &((NameNode *)r.first.node)->value;
    }
};
/* handles passed by value with retail's out-of-line copy constructor; retail destroys the first inline, the second not */
struct HandleArgA { Variable *object; int *refs; HandleArgA(const VarHandle &o) { HandleCopy(this, &o); } ~HandleArgA() { HandleReset(this); } };
struct HandleArgB { Variable *object; int *refs; HandleArgB(const VarHandle &o) { HandleCopy(this, &o); } ~HandleArgB() { HandleDestroy(this); } };
template <class Arg> struct SetMemberOf {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13();
    virtual void setMember(const PropertyKey &key, Arg value);      /* 14 */
};
struct KeyOut { int w[4]; };
struct MemberKeyOut : KeyOut { MemberKeyOut(ASContext *vm, const char *s) { MakePropertyKey((PropertyKey *)this, vm, s); } };
extern "C" {

/* @draft 0x05e6cc us f_05e6cc
   WHAT IT DOES: builds a member key from a name: the movie's id for it, or, when the movie does not know it (-1), a reference to the entry of the machine's own name set, where it is added if missing.
   HOW: the out-of-line copy of the PropertyKey constructor that f_0539dc and f_053534 inline; here retail calls the string destructor (SwgStringRelease).
   entry: a0 = key to build, a1 = machine, a2 = name; exit: none
   Remaining difference (50/60 words differ, first at +0x8): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_05e6cc(PropertyKey *key, ASContext *vm, const char *s) {
    NameRef *ref = &key->name;
    key->owner = vm;
    key->name.set = 0;
    ref->key = 0;
    key->id = FindName(vm->movie, 7, s);
    if (key->id == -1) {
        const NameRefOut &r = NameRefOut(&key->owner->names, StrOut(s));
        ref->set = r.set;
        ref->key = r.key;
    }
}

/* @draft 0x04fddc us f_04fddc
   WHAT IT DOES: the member key a value stands for: its text (slot 21) looked up as in f_05e6cc.
   HOW: returns a PropertyKey by value built in place from the string temporary.
   entry: a0 = result, a1 = value, a2 = machine; exit: v0 = result
   Remaining difference (compiled 368 bytes, retail 372; 21/93 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
PropertyKey f_04fddc(Variable *self, ASContext *vm) {
    Str s = self->toString();
    return PropertyKey(vm, s);
}

/* @draft 0x04fc40 us f_04fc40
   WHAT IT DOES: enumerates an object's members onto the operand stack: pushes a null as end mark, then the handle at +32 of every node of the member map.
   entry: a0 = object, a1 = operand stack; exit: none
   Remaining difference (6/74 words differ, first at +0x38): the order of the stores around the new object: retail stores the vtable before the size word, the tag before the handle's pointer and the count before the handle's count pointer; ours each the other way round (scheduler ties, cause not found). */
void f_04fc40(SObject *self, HandleList *out) {
    out->push_back(VarHandle(new ASNull));
    for (MemberIter i = self->begin(), e = self->end(); i != e; ++i) out->push_back(i->value);
}


/* @draft 0x050754 us f_050754
   WHAT IT DOES: makes the host's extension object available to scripts, once: starts the machine (f_05e980), attaches the object at +388, wraps it in a handle and installs it as the __proto__ of a new object that becomes the member "SWG" of the global object.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 568 bytes, retail 584; 144/146 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_050754(ASContext *vm) {
    if (vm->extension && !vm->extensionReady) {
        ContextStart(vm);
        vm->extension->attach(vm);
        VarHandle proto(vm->extension);
        VarHandle object(new SObject);
        ((SetMemberOf<HandleArgA> *)object.object)->setMember(vm->keyProto, proto);
        ((SetMemberOf<HandleArgB> *)vm->global.object)->setMember((const PropertyKey &)MemberKeyOut(vm, D_1a2e90), object);
        vm->extensionReady = true;
    }
}

/* @implements 0x050af8 us f_050af8
   WHAT IT DOES: starts a run of actions for a clip: makes the clip the current scope (slot 10) and "this", pushes the return position -1 (slot 21), marks the bottom of the frame and gives the run a new empty locals object.
   entry: a0 = machine, a1 = clip; exit: none */
void f_050af8(ASContext *vm, Clip *clip) {
    vm->enterClip(clip);
    vm->self = vm->scopes.back();
    vm->pushInteger(-1);
    vm->frame = vm->stack.begin();
    vm->locals = VarHandle(new SObject);
}

/* @draft 0x0530a8 us f_0530a8
   WHAT IT DOES: the "set variable" action: pops a value and a name and stores the value where the name is already a member, trying the locals, "this", each scope of the chain and the global object in turn; a new name goes into the current scope.
   entry: a0 = machine; exit: none
   Remaining difference (45/291 words differ, first at +0x21c): ours computes the scope chain's address (+340) once and early, retail at its use; the rest is shifted by that one instruction. */
void f_0530a8(ASContext *vm) {
    VarHandle value = vm->stack.back(); vm->stack.pop_back();
    VarHandle name = vm->stack.back(); vm->stack.pop_back();
    PropertyKey key = name->toKey(vm);
    VarHandle old;
    old = vm->locals->getMember(key);
    if (!old.isNull()) { vm->locals->setMember(key, value); return; }
    old = vm->self->getMember(key);
    if (!old.isNull()) { vm->self->setMember(key, value); return; }
    for (ListIter e = vm->scopes.end(), i = vm->scopes.begin(); i != e; ++i) {
        old = (*i)->getMember(key);
        if (!old.isNull()) { (*i)->setMember(key, value); return; }
    }
    old = vm->global->getMember(key);
    if (!old.isNull()) { vm->global->setMember(key, value); return; }
    vm->scopes.back()->setMember(key, value);
}

/* @draft 0x053534 us f_053534
   WHAT IT DOES: the "get member" action: pops a member name and an object and pushes the member's value, or undefined when there is none; the object and key rules are those of f_0539dc.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 1188 bytes, retail 1192; 157/298 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_053534(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    if (object->kind() == 7 && object->toKey(vm) == vm->keyEmpty) object = vm->scopes.back();
    Variable *o = object.object;
    PropertyKey key = memberKey(vm, o, name);
    VarHandle v = o->getMember(key);
    stack.push_back(!v.isNull() ? v : VarHandle(new ASUndefined));
}

/* @draft 0x05a61c us f_05a61c
   WHAT IT DOES: finds the value of a variable: the names the movie knows as "", this, _root, _level0, _parent and _global stand for the current scope, the "this" object, the root object, the parent clip's object (the root when there is none) and the global object; any other name is asked of the locals, "this", each scope of the chain and the global object in turn; an unknown name gives a new undefined value.
   entry: a0 = result, a1 = machine, a2 = key; exit: v0 = result
   Remaining difference (compiled 1272 bytes, retail 1244; 301/318 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
VarHandle f_05a61c(ASContext *vm, const PropertyKey &key) {
    if (key.known()) {
        if (key == vm->keyEmpty) return vm->scopes.back();
        if (key == vm->keyThis) return vm->self;
        if (key == vm->keyRoot) return vm->root;
        if (key == vm->keyLevel0) return vm->root;
        if (key == vm->keyParent) {
            Clip *parent = toClip(vm->self.object)->parent;
            if (parent) return vm->clips[parent].object;
            return vm->root;
        }
        if (key == vm->keyGlobal) return vm->global;
    }
    VarHandle v;
    v = vm->locals->getMember(key);
    if (!v.isNull()) return v;
    v = vm->self->getMember(key);
    if (!v.isNull()) return v;
    for (ListIter i = vm->scopes.begin(), e = vm->scopes.end(); i != e; ++i) {
        v = (*i)->getMember(key);
        if (!v.isNull()) return v;
    }
    v = vm->global->getMember(key);
    if (!v.isNull()) return v;
    return VarHandle(new ASUndefined);
}

/* @draft 0x05b964 us f_05b964
   WHAT IT DOES: enters a script function: makes its locals object, pops the argument count and that many arguments, binding each to its parameter's name; then saves the frame on the operand stack ("this" when asked for, the old frame position, the return position, the old locals and the old "this") and switches to the new ones. A null function only drops the arguments.
   entry: a0 = machine, a1 = "this" handle (by value), a2 = function or null, a3 = return position, t0 = also push "this" for a constructor; exit: v0 = the function's first position, or a3 for a null function
   Remaining difference (compiled 1164 bytes, retail 1184; 273/296 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
int f_05b964(ASContext *vm, VarHandle self, ASFunction *fn, int ret, bool pushSelf) {
    VarHandle locals;
    int start = ret;
    if (fn) start = fn->entry;
    if (fn) locals = VarHandle(new SObject);
    VarHandle count = vm->stack.back(); vm->stack.pop_back();
    int n = count->toInteger();
    for (int i = 0; i < n; i++) {
        if (fn) locals->setMember(PropertyKey(vm, fn->params.first[i]), vm->stack.back());
        vm->stack.pop_back();
    }
    if (fn) {
        if (pushSelf) vm->stack.push_back(self);
        vm->stack.push_back(VarHandle(new ASStackPos(vm->frame)));
        vm->frame = vm->stack.end();
        --vm->frame;
        vm->pushInteger(ret);
        vm->stack.push_back(vm->locals);
        vm->locals = locals;
        vm->stack.push_back(vm->self);
        vm->self = self;
    }
    return start;
}

/* @draft 0x0591c0 us f_0591c0
   WHAT IT DOES: calls a script function of a clip by name with one string argument: finds the clip's object, reads the member, and when that is a function pushes the argument and the count 1 and enters it (f_05b964) with return position -1.
   entry: a0 = machine, a1 = clip, a2 = function name, a3 = argument; exit: v0 = the function's first position, -1 when there is no such function
   Remaining difference (compiled 1476 bytes, retail 1468; 356/369 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
int f_0591c0(ASContext *vm, Clip *clip, const char *name, const char *arg) {
    VarHandle object = vm->clips[clip].object;
    VarHandle member = object->getMember(PropertyKey(vm, name));
    ASFunction *fn = (ASFunction *)castFunction(member.object);
    if (!fn) return -1;
    vm->stack.push_back(VarHandle(new ASString(Str(arg))));
    vm->stack.push_back(VarHandle(new ASInteger(1)));
    return CallFunction(vm, object, fn, -1, false);
}

/* @draft 0x050e04 us f_050e04
   WHAT IT DOES: gives a new clip its script object: a MovieClip object whose __proto__ is the clip class, linked from the clip (+332), entered in the clip map under its instance name (or "_mc<address>_" when it has none) and made a member of its parent's object under that name; a clip without parent becomes the root object.
   entry: a0 = machine, a1 = clip; exit: none
   Remaining difference (compiled 1848 bytes, retail 1832; 436/462 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_050e04(ASContext *vm, Clip *clip) {
    VarHandle object(new MovieClipObject(clip, 0));
    clip->object = object.object;
    object->setMember(vm->keyProto, vm->clipClass);
    PropertyKey key;
    char text[32];
    if (clip->name != -1) {
        key = PropertyKey(vm, NameToId(vm->movie, clip->name));
    } else {
        FormatText(text, D_1a2e94, clip);
        key = PropertyKey(vm, text);
    }
    vm->clips[clip] = ClipEntry(key, object);
    Clip *parent = clip->parent;
    if (parent) vm->clips[parent].object->setMember(key, object);
    else vm->root = object;
}

/* @draft 0x05152c us f_05152c
   WHAT IT DOES: forgets a clip that goes away: takes it out of its parent object's level tables, deletes the parent's member of its name when that still is this clip, and erases its entry from the clip map.
   entry: a0 = machine, a1 = clip; exit: none
   Remaining difference (compiled 724 bytes, retail 716; 163/181 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_05152c(ASContext *vm, Clip *clip) {
    ClipIter i = vm->clips.find(clip);
    if (i != vm->clips.end()) {
        Clip *parent = clip->parent;
        if (parent) {
            MovieClipObject *p = (MovieClipObject *)castClip(vm->clips[parent].object.object);
            p->dropLevel(clip);
            VarHandle v = p->asVariable()->getMember(i->second.key);
            if (v->clip() == clip) p->asVariable()->deleteMember(i->second.key);
        }
        vm->clips.erase(i);
    }
}

/* @draft 0x051ecc us f_051ecc
   WHAT IT DOES: the "target path" action: pops a value and pushes the dotted path of its clip, built from the clip's name outwards through its parents; empty for a value that is no clip.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 1556 bytes, retail 1552; 307/389 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_051ecc(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    Str path;
    Clip *clip = h->clip();
    while (clip) {
        Clip *c = clip;
        clip = clip->parent;
        path = (clip ? D_1a2ea0 : D_1a2e9c) + vm->clips[c].key.text() + path;
    }
    stack.push_back(VarHandle(new ASString(path)));
}
}
/* the handle and the clip entry where retail calls their members out of line */
struct HandleOut { Variable *object; int *refs; HandleOut(void *p) { HandleInit(this, p); } ~HandleOut() { HandleDestroy(this); } };
struct HandleArgC { Variable *object; int *refs; HandleArgC(const void *o) { HandleCopy(this, o); } ~HandleArgC() { HandleDestroy(this); } };
void ClipEntryCtor(void *, const PropertyKey *, const void *) __asm__("f_05f524");
void ClipEntryDtor(void *) __asm__("f_05db68");
void HandleAssign(void *, const void *) __asm__("SwgHandleAssign");
struct KeyWords { ASContext *owner; int id; NameSet *set; const Str *key; };
struct ClipEntryOut {
    KeyWords key;
    int object[2];
    ClipEntryOut(PropertyKey k, HandleArgC o) { ClipEntryCtor(this, &k, &o); }
    ~ClipEntryOut() { ClipEntryDtor(this); }
};
struct ClipEntryRef {
    KeyWords key;
    int object[2];
    void set(const ClipEntryOut &o) { key.owner = o.key.owner; key.id = o.key.id; key.set = o.key.set; key.key = o.key.key; HandleAssign(object, o.object); }
};
ClipEntryRef &ClipMapEntry(ClipMap *map, Clip *const &clip) __asm__("f_05f0b8");
Clip *DuplicateClip(Clip *clip, Clip *into) __asm__("f_15fa60");
void *ObjectNew(unsigned) __asm__("SwgObjectNew");
void ObjectDelete(void *) __asm__("SwgObjectDelete");
void MovieClipObjectCtor(void *, Clip *, int) __asm__("f_05f374");
struct MovieClipObjectOut {
    int w[16];
    static void *operator new(unsigned n) { return ObjectNew(n); }
    static void operator delete(void *p) { ObjectDelete(p); }
    MovieClipObjectOut(Clip *c, int flag) { MovieClipObjectCtor(this, c, flag); }
};

/* "new Boolean(x)" and its like: replaces the constructor's arguments on the stack with one value object made from the first */
template <class Value, class T> static inline void constructValue(HandleList &stack, T (Variable::*convert)()) {
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    Value *v = new Value(n > 0 ? (stack.back().object->*convert)() : T());
    for (int i = 0; i < n; i++) stack.pop_back();
    stack.push_back(VarHandleInit(v));
}
typedef bool (Variable::*ToBool)();
typedef double (Variable::*ToNumber)();
struct StrTemp : Str { StrTemp() {} };
typedef Str (Variable::*ToText)();
extern "C" {
extern char D_1a3014[], D_1a301c[], D_1a3024[];

/* @draft 0x0517f8 us f_0517f8
   WHAT IT DOES: the "clone sprite" action: pops a level, a name and a clip, duplicates the clip (f_15fa60), stops the clip that already sat at that level of its parent, and gives the copy its script object: __proto__ from the clip class, an entry in the clip map under the new name, a member of the parent's object and the parent's level tables. Levels from 16384 up count from there.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 1540 bytes, retail 1536; 286/385 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_0517f8(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle depth = stack.back(); stack.pop_back();
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle source = stack.back(); stack.pop_back();
    Clip *clip = source->clip();
    PropertyKey key = name->toKey(vm);
    int level = depth->toInteger();
    if (level >= 16384) level -= 16384;
    if (clip) {
        Clip *made = DuplicateClip(clip, vm->scopes.back()->clip());
        MovieClipObject *into = 0;
        Clip *parent = made->parent;
        if (parent) {
            into = (MovieClipObject *)castClip(vm->clips[parent].object.object);
            Clip *old = into->levelAt(level);
            if (old) PlayClip(old, 0);
        }
        HandleOut object(new MovieClipObjectOut(made, 1));
        made->object = object.object;
        ((SetMemberOf<HandleArgC> *)object.object)->setMember(vm->keyProto, HandleArgC(&vm->clipClass));
        ClipMapEntry(&vm->clips, made).set(ClipEntryOut(key, HandleArgC(&object)));
        if (parent) {
            ((SetMemberOf<HandleArgC> *)into)->setMember(key, HandleArgC(&object));
            into->setLevel(level, made);
        }
    }
}

/* @draft 0x056390 us f_056390
   WHAT IT DOES: the "define function" action: makes a function object for the code at the given position with its parameter names (little-endian words of the action's data), and a prototype object whose constructor member is a copy of the function; the function goes into the current scope under its name, or onto the operand stack when it has none (-1).
   entry: a0 = machine, a1 = code position, a2 = name id or -1, a3 = parameter count, t0 = parameter name ids; exit: none
   Remaining difference (compiled 1264 bytes, retail 1260; 307/316 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_056390(ASContext *vm, int entry, int name, int n, const unsigned char *p) {
    ASFunction *fn = new ASFunction(vm, entry, n);
    for (int i = 0; i < n; i++) {
        int id = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
        p += 4;
        fn->params.push_back(id);
    }
    PropertyObject *proto = new PropertyObject;
    ((Variable *)proto)->attach(vm);
    ((Variable *)proto)->setMember(vm->keyConstructor, VarHandle(new ASFunctionCopy(*fn)));
    ((Variable *)fn)->setMember(vm->keyPrototype, VarHandle(proto));
    if (name != -1) vm->scopes.back()->setMember(PropertyKey(vm, name), VarHandle(fn));
    else vm->stack.push_back(VarHandle(fn));
}

/* @draft 0x05aaf8 us f_05aaf8
   WHAT IT DOES: the "new object" action: with the argument count and arguments on the operand stack, makes the object for a constructor given by name: the built-in Array, Boolean, Number, Object, String and Sound directly, any other name through its script function, which is entered with a new object whose __proto__ is the function's prototype; an unknown constructor is reported and drops its arguments.
   entry: a0 = machine, a1 = return position, a2 = constructor name handle; exit: v0 = position to go on at
   Remaining difference (compiled 3232 bytes, retail 3208; 782/808 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
int f_05aaf8(ASContext *vm, int ret, VarHandle ctor, VarHandle unused) {
    PropertyKey key = ctor->toKey(vm);
    if (key == vm->keyArray) {
        vm->makeArray();
    } else if (key == vm->keyBoolean) {
        constructValue<ASBoolean, bool>(vm->stack, *(const ToBool *)D_1a3014);
    } else if (key == vm->keyNumber) {
        constructValue<ASFloat, double>(vm->stack, *(const ToNumber *)D_1a301c);
    } else if (key == vm->keyObject) {
        vm->makeObject();
    } else if (key == vm->keyString) {
        constructValue<ASString, Str>(vm->stack, *(const ToText *)D_1a3024);
    } else if (key == vm->keySound) {
        HandleList &stack = vm->stack;
        int n = stack.back()->toInteger();
        stack.pop_back();
        for (; n > 0; n--) stack.pop_back();
        SoundObject *sound = new SoundObject;
        ((Variable *)sound)->setMember(vm->keyProto, vm->soundClass);
        stack.push_back(VarHandle(sound));
    } else {
        VarHandle member = LookupVariable(vm, key);
        ASFunction *fn = (ASFunction *)castFunction(member.object);
        if (fn) {
            VarHandle object(new SObject);
            object->setMember(vm->keyProto, ((Variable *)fn)->getMember(vm->keyPrototype));
            ret = CallFunction(vm, object, fn, ret, true);
        } else {
            PrintTrace(D_1a302c, key.c_str(), member->kindName());
            VarHandle count = vm->stack.back(); vm->stack.pop_back();
            int n = count->toInteger();
            for (int i = 0; i < n; i++) vm->stack.pop_back();
            vm->pushUndefined();
            vm->pushUndefined();
        }
        return ret;
    }
    vm->pushUndefined();
    return ret;
}
}
int RandomNumber() throw() __asm__("rand");
static inline int randomBelow(int n) { int r = RandomNumber(); return n ? r % n : 0; }
int CallHost(void *host, const char *name, const char *arg, char *answer, int size) __asm__("f_15c35c");

/* the map from a member key to the built-in method table's entry */
struct HookNode : TreeNode { PropertyKey key; const HookName *hook; };
struct HookIter {
    TreeNode *node;
    HookIter(TreeNode *n) : node(n) {}
    HookIter(const HookIter &o) : node(o.node) {}
    HookIter &operator=(const HookIter &o) { node = o.node; return *this; }
    HookNode *operator->() const { return (HookNode *)node; }
    bool operator==(const HookIter &o) const { return node == o.node; }
};
struct HookPair { PropertyKey key; const HookName *hook; HookPair(const PropertyKey &k, const HookName *const &h) : key(k), hook(h) {} };
bool KeyLess(const PropertyKey &a, const PropertyKey &b) throw() __asm__("TaggedIteratorLess");
struct HookTable {
    int alloc;
    TreeNode *header;
    int count;
    int compare;
    void eraseSubtree(TreeNode *n) __asm__("f_04ee68");
    HookIter find(const PropertyKey &k) __asm__("f_05dd24");
    HookIter lowerBound(const PropertyKey &k) __asm__("f_05e7bc");
    HookIter insertUnique(HookIter pos, const HookPair &v) __asm__("f_05e834");
    HookIter insert(HookIter pos, const HookPair &v) { return insertUnique(pos, v); }
    HookIter end() { return HookIter(header); }
    void clear() {
        if (count != 0) {
            eraseSubtree(header->parent);
            header->left = header;
            header->parent = 0;
            header->right = header;
            count = 0;
        }
    }
    const HookName *&operator[](const PropertyKey &k) {
        HookIter i = lowerBound(k);
        if (i == end() || KeyLess(k, i->key)) i = insert(i, HookPair(k, 0));
        return i->hook;
    }
};
struct HookedObject : SObject {
    HookTable hooks;            /* +24 */
    ASContext *owner;           /* +40 */
    Variable *caller;           /* +44 */
    int count;                  /* +48 */
    const VarHandle *args;      /* +52 */
};
/* the same object seen through its vtable: slot 43 runs a built-in method (0 = read a property, 2 = call) */
struct HookedVariable : Variable { virtual VarHandle invoke(int how, const HookName *hook); };
static inline HookedVariable *hooked(HookedObject *o) { return (HookedVariable *)o; }
void CheckHookArgs(const HookName *hook, int count) __asm__("f_05e264");
VarHandle SObjectGetMember(SObject *self, const PropertyKey &key) __asm__("f_05dbf4");

/* a list of polymorphic entries and the filter that removes from it */
struct Entry { virtual void removed(); };
struct EntryReceiver { virtual void v0(); virtual void v1(); virtual void v2(); virtual void take(Entry *e); };
bool EntryMatches(Entry *e, void *what) __asm__("f_160a30");
struct EntryFilter {
    void *what;
    EntryReceiver *receiver;
    EntryFilter(const EntryFilter &o) : what(o.what), receiver(o.receiver) {}
    bool operator()(Entry *e) const {
        bool r = EntryMatches(e, what);
        if (r) { e->removed(); receiver->take(e); }
        return r;
    }
};
struct EntryNode { EntryNode *next, *prev; Entry *value; };
struct EntryIter {
    EntryNode *node;
    EntryIter(EntryNode *n) : node(n) {}
    EntryIter(const EntryIter &o) : node(o.node) {}
    EntryIter &operator=(const EntryIter &o) { node = o.node; return *this; }
    EntryIter &operator++() { node = node->next; return *this; }
    Entry *&operator*() const { return node->value; }
    bool operator!=(const EntryIter &o) const { return node != o.node; }
};
struct EntryList {
    int alloc;
    EntryNode *head;
    EntryIter erase(EntryIter pos) __asm__("f_05c790");
    EntryIter begin() { return EntryIter(head->next); }
    EntryIter end() { return EntryIter(head); }
    void removeIf(EntryFilter accept) {
        EntryIter first = begin();
        EntryIter last = end();
        while (first != last) {
            EntryIter next = first;
            ++next;
            if (accept(*first)) erase(first);
            first = next;
        }
    }
};
extern "C" {

/* @draft 0x0575c0 us f_0575c0
   WHAT IT DOES: leaves a script function: keeps the value on top of the operand stack (or a new undefined value), reads back what f_05b964 saved at the frame position (the old frame, the return position, the locals and the "this"), drops the function's part of the stack and pushes the value.
   entry: a0 = machine, a1 = a value is on the stack; exit: v0 = return position, -1 when no function is running
   Remaining difference (compiled 788 bytes, retail 796; 157/199 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
int f_0575c0(ASContext *vm, bool hasValue) {
    int ret = -1;
    if (vm->frame != vm->stack.begin()) {
        VarHandle value;
        if (hasValue) { value = vm->stack.back(); vm->stack.pop_back(); }
        else value = VarHandle(new ASUndefined);
        ListIter mark = vm->frame;
        ListIter i = vm->frame;
        vm->frame = ((ASStackPos *)castStackPos((*i).object))->position();
        ++i;
        ret = (*i)->toInteger();
        ++i;
        vm->locals = *i;
        ++i;
        vm->self = *i;
        vm->stack.eraseRange(mark, vm->stack.end());
        vm->stack.push_back(value);
    }
    return ret;
}

/* @draft 0x0578dc us f_0578dc
   WHAT IT DOES: the "init array" action: pops a count and that many values and pushes a new array of them, first popped first.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 804 bytes, retail 812; 112/203 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_0578dc(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    ASArray *array = new ASArray(n);
    for (int i = 0; i < n; i++) {
        VarHandle v = stack.back(); stack.pop_back();
        array->add(v);
    }
    stack.push_back(VarHandle(array));
}

/* @implements 0x057c08 us f_057c08
   WHAT IT DOES: the "init object" action: pops a count and that many pairs of value and member name and pushes a new object with those members.
   entry: a0 = machine; exit: none */
void f_057c08(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    SObject *object = new SObject;
    for (int i = 0; i < n; i++) {
        VarHandle value = stack.back(); stack.pop_back();
        VarHandle name = stack.back(); stack.pop_back();
        ((Variable *)object)->setMember(name->toKey(vm), value);
    }
    stack.push_back(VarHandle(object));
}

/* @draft 0x057f2c us f_057f2c
   WHAT IT DOES: the "string length" action: pops a value and pushes the length of its text.
   entry: a0 = machine; exit: none
   Remaining difference (16/136 words differ, first at +0x80): s4/s5 and s1/s2 are exchanged, nothing else. */
void f_057f2c(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASInteger(a->toString().length())));
}

/* @draft 0x05858c us f_05858c
   WHAT IT DOES: the "character to code" action: pops a value and pushes the first character of its text as an integer.
   HOW: the text's non-const operator[] first makes the characters its own (f_060ac4) when the count says they may be shared.
   entry: a0 = machine; exit: none
   Remaining difference (compiled 580 bytes, retail 588; 105/147 words differ): retail loads the popped object into one register, reads its vtable from that and moves it to the argument register; ours loads it straight into the argument register, one instruction less (cause not found). */
void f_05858c(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new ASInteger(a->toString()[0])));
}

/* @draft 0x0587d8 us f_0587d8
   WHAT IT DOES: the "code to character" action: pops an integer and pushes a string of that one character.
   entry: a0 = machine; exit: none
   Remaining difference (6/155 words differ, first at +0xe8): the order of the key id and tag stores, and s2/s3 exchanged in the string's release. */
void f_0587d8(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    char text[2];
    text[0] = a->toInteger();
    text[1] = 0;
    stack.push_back(VarHandle(new ASString(Str(text))));
}

/* @implements 0x058c10 us f_058c10
   WHAT IT DOES: the "random number" action: pops a limit and pushes a random integer below it, 0 for a limit of 0.
   entry: a0 = machine; exit: none */
void f_058c10(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    int limit = a->toInteger();
    stack.push_back(VarHandle(new ASInteger(randomBelow(limit))));
}

/* @draft 0x0569f0 us f_0569f0
   WHAT IT DOES: the "call method" action: pops a member name and an object. When the member is a script function it is entered with the object as "this". Otherwise the argument count and arguments are popped into a vector; a clip with a host interface (+336) is offered the call as two strings (name and first argument) and its answer pushed when it takes it; else the object's own built-in method (slot 15) is called, with the machine's "this" set to the object meanwhile, and its result, or undefined, is pushed.
   entry: a0 = machine, a1 = return position; exit: v0 = position to go on at
   Remaining difference (compiled 2960 bytes, retail 3024; 604/756 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
int f_0569f0(ASContext *vm, int ret) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    VarHandle member = object->getMember(name->toKey(vm));
    ASFunction *fn = (ASFunction *)castFunction(member.object);
    if (fn) return CallFunction(vm, object, fn, ret, false);
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    HandleVector args(n);
    for (int i = 0; i < n; i++) {
        args.push_back(stack.back());
        stack.pop_back();
    }
    if (object->kind() == 10) {
        void *host = object->clip()->host;
        if (host) {
            char answer[256];
            VarHandle arg;
            if (!args.empty()) arg = *args.first;
            else arg = VarHandle(new ASString(Str(D_1a2e9c)));
            int r = CallHost(host, name->toString().c_str(), arg->toString().c_str(), answer, 256);
            if (r >= 0) {
                stack.push_back(VarHandle(new ASString(Str(answer))));
                return ret;
            }
        }
    }
    VarHandle saved = vm->self;
    vm->self = object;
    VarHandle result = object->call(name->toKey(vm), args);
    if (!result.isNull()) stack.push_back(result);
    else stack.push_back(VarHandle(new ASUndefined));
    vm->self = saved;
    return ret;
}

/* @draft 0x04f940 us f_04f940
   WHAT IT DOES: enumerates an object's member names onto the operand stack: pushes a null as end mark, then each key's text as a string value.
   entry: a0 = object, a1 = operand stack; exit: none
   Remaining difference (compiled 760 bytes, retail 768; 178/192 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_04f940(SObject *self, HandleList *out) {
    out->push_back(VarHandle(new ASNull));
    for (MemberIter i = self->begin(), e = self->end(); i != e; ++i) out->push_back(VarHandle(new ASString(i->key.text())));
}

/* @draft 0x050018 us f_050018
   WHAT IT DOES: attaches an object with built-in methods to a machine: remembers the machine, empties the object's method map and enters each name of its table (slot 41, 16-byte entries ended by a null name) under the machine's key for it.
   entry: a0 = object, a1 = machine; exit: none
   Remaining difference (compiled 640 bytes, retail 648; 111/162 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
void f_050018(HookedObject *self, ASContext *vm) {
    self->owner = vm;
    self->hooks.clear();
    for (const HookName *h = ((Variable *)self)->hooks(); h && h->name; ++h) {
        PropertyKey key(vm, h->name);
        self->hooks[key] = h;
    }
}



/* @draft 0x04f718 us f_04f718
   WHAT IT DOES: calls a built-in method by key: when the method map holds the key and the entry is a call (kind 2), the caller and the arguments are remembered, their count checked (f_05e264) and the entry run (slot 43, how = 2); null otherwise.
   entry: a0 = result handle, a1 = object, a2 = caller, a3 = key, t0 = argument count, t1 = arguments; exit: v0 = a0
   Remaining difference (compiled 216 bytes, retail 212; 36/54 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
VarHandle f_04f718(HookedObject *self, Variable *caller, const PropertyKey &key, int count, const VarHandle *args) {
    HookIter i = self->hooks.find(key);
    if (i == self->hooks.end() || i->hook->kind != 2) return VarHandle();
    self->caller = caller;
    self->count = count;
    self->args = args;
    CheckHookArgs(i->hook, count);
    return hooked(self)->invoke(2, i->hook);
}

}
}

/* ---- swgText: the text drawers ----
   A drawer keeps the last twenty laid-out texts. f_07dacc lays a text out into a TextRecord: groups (lines) of glyphs, each
   with its place, its corner in the font texture and the texture's number in the thousands of the v coordinate. Every
   drawer walks the glyphs and hands two opposite corners to f_0463a4. */
#undef W
#undef B
#undef FLD
#undef DBL
namespace swgText {
struct Glyph { short x, y, u0, v0, u1, v1; int w12; };                      /* 16 bytes */
struct TextGroup { int count; Glyph glyph[400]; };                          /* 6404 bytes */
struct TextRecord { int groups; TextGroup group[7]; };                      /* 0xaf20 bytes */
struct TextDrawer {
    void *source;
    int w4;
    int page;               /* +8, first texture of the text in hand */
    int w12, w16;
    int next;               /* +20, slot of the ring of kept texts */
    TextRecord *records;    /* +24 */
    int key[20];            /* +28 */
    char pad108[640];
    int width[20];          /* +748 */
    int pages[20];          /* +828 */
    unsigned char dirty;    /* +908 */
};
struct SpriteVertex { unsigned short u, v, x, y, z; } __attribute__((packed));
void *AllocFrameData(unsigned) __asm__("_Z14AllocFrameDataj");
extern "C" {
void SendTextureToGe(int, int);
void f_1181c0(unsigned);
void GuDrawArray(int, int, int, int, void *);
void f_046620(void *, int);
void f_04637c(void *, int);
void f_04639c(void *);
int f_07dacc(void *source, int key, TextRecord *rec, int width);

/* @implements 0x0455e8 us f_0455e8
   WHAT IT DOES: draws a textured quad: unless the texture number is -1, sends the texture, fills four 10-byte vertices (texture coordinate and position as halfwords) in the frame buffer memory, sets the colour packed from four floats and draws them as a strip.
   HOW: packed halfword vertices, so every store is two byte stores; the vertices come in as corners 0, 1, 3, 2.
   entry: a1.. = x, y, z, u, v of each corner, then the texture number, $f12-$f15 = colour; exit: v0 = 0 */
int f_0455e8(void *state, int x0, int y0, int z0, int u0, int v0, int x1, int y1, int z1, int u1, int v1, int x3, int y3, int z3, int u3, int v3, int x2, int y2, int z2, int u2, int v2, int texture, float r, float g, float b, float a) {
    if (texture != -1) {
        unsigned colour = (ChannelToByte(r) & 0xff) | (ChannelToByte(g) & 0xff) << 8 | (ChannelToByte(b) & 0xff) << 16 | ChannelToByte(a) << 24;
        SendTextureToGe(texture, 0);
        SpriteVertex *vertex = (SpriteVertex *)AllocFrameData(4 * sizeof(SpriteVertex));
        vertex[0].x = x0; vertex[1].x = x1; vertex[2].x = x2; vertex[3].x = x3;
        vertex[0].y = y0; vertex[1].y = y1; vertex[2].y = y2; vertex[3].y = y3;
        vertex[0].z = z0; vertex[1].z = z1; vertex[2].z = z2; vertex[3].z = z3;
        vertex[0].u = u0; vertex[1].u = u1; vertex[2].u = u2; vertex[3].u = u3;
        vertex[0].v = v0; vertex[1].v = v1; vertex[2].v = v2; vertex[3].v = v3;
        f_1181c0(colour);
        GuDrawArray(4, 0x800102, 4, 0, vertex);
    }
    return 0;
}

/* @implements 0x0463a4 us f_0463a4
   WHAT IT DOES: draws a glyph as a sprite of two corners: nothing when it lies right of the screen or ends left of it; otherwise packs the colour from four floats, fills two 10-byte vertices in the frame buffer memory, sets the colour and draws them.
   entry: a1.. = x, y, z, u, v of each corner, $f12-$f15 = colour; exit: v0 = 0 */
int f_0463a4(void *state, int x0, int y0, int z0, int u0, int v0, int x1, int y1, int z1, int u1, int v1, float r, float g, float b, float a) {
    if ((x0 > 480) | (x1 < 0)) return 0;
    unsigned colour = (ChannelToByte(r) & 0xff) | (ChannelToByte(g) & 0xff) << 8 | (ChannelToByte(b) & 0xff) << 16 | ChannelToByte(a) << 24;
    SpriteVertex *vertex = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
    vertex[0].x = x0; vertex[1].x = x1;
    vertex[0].y = y0; vertex[1].y = y1;
    vertex[0].z = z0; vertex[1].z = z1;
    vertex[0].u = u0; vertex[1].u = u1;
    vertex[0].v = v0; vertex[1].v = v1;
    f_1181c0(colour);
    GuDrawArray(6, 0x800102, 2, 0, vertex);
    return 0;
}

/* the opening every drawer shares: find the text among the kept ones or lay it out, and move the ring on */
#define TEXT_RECORD(rec, width_) \
    void *source = self->source; \
    if (x > 480) return 0; \
    int slot = self->next; \
    TextRecord *rec = self->records + slot; \
    self->page = self->pages[slot]; \
    if (key != self->key[slot] || self->width[slot] != width_ || self->dirty) { \
        int page = f_07dacc(source, key, rec, width_); \
        self->page = page; \
        if (page == -1) return 0; \
        slot = self->next; \
        self->pages[slot] = page; \
        self->key[slot] = key; \
        self->width[slot] = width_; \
    } \
    self->dirty = 0; \
    self->next = slot + 1; \
    if (self->next >= 20) self->next = 0
/* a glyph's texture corners; the thousands of v number the texture, which is sent when it changes */
#define GLYPH_TEXTURE(g) \
    u[0] = (g).u0; u[1] = (g).u1; \
    v[0] = (g).v0; v[1] = (g).v1; \
    int number = v[0] / 1000; \
    if (number != current) { \
        current = number; \
        f_04639c(state); \
        f_04637c(state, textures[self->page + number * 10]); \
    } \
    v[0] %= 1000; v[1] %= 1000
#define DRAW_GLYPH(alpha) \
    f_0463a4(state, px[0], py[0], -1, u[0], v[0], px[1], py[1], -1, u[1], v[1], r, g, b, alpha)
#define LOWER(a, b) ((a) > (b) ? (a) : (b))

/* @draft 0x046de0 us SwgDrawTextCentred
   WHAT IT DOES: draws a text with each line centred on x: sums the line's glyph widths, starts half of that left of x and draws the glyphs; the next line starts one row below the lowest glyph so far (an empty line keeps the row before). Returns 1, or 0 when x is off the screen or the text cannot be laid out.
   entry: a0 = drawer, a1/a2 = x, y, a3 = text key, t0 = width, t1 = texture table, $f12-$f15 = colour; exit: v0 = 1 when drawn
   Remaining difference (compiled 1116 bytes, retail 1128; 258/282 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int SwgDrawTextCentred(TextDrawer *self, int x, int y, int key, int width, int *textures, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    f_046620(state, -1);
    int bottom = 0, previous = 0;
    f_04637c(state, textures[self->page]);
    for (i = 0; i < rec->groups; i++) {
        int length = 0;
        for (j = 0; j < rec->group[i].count; j++) {
            u[0] = rec->group[i].glyph[j].u0;
            u[1] = rec->group[i].glyph[j].u1;
            length += u[1] - u[0];
        }
        int left = x - length / 2;
        for (j = 0; j < rec->group[i].count; j++) {
            GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + left;
            py[0] = rec->group[i].glyph[j].y + y;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + left;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = LOWER(bottom, py[1]);
            DRAW_GLYPH(a);
        }
        if (bottom == 0) bottom = previous;
        y = bottom + 1;
        previous = bottom;
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x047248 us SwgDrawTextScaled
   WHAT IT DOES: as SwgDrawTextCentred with the glyphs scaled by sx and sy: the running x advances by the scaled width plus the gap to the next glyph.
   entry: as SwgDrawTextCentred with $f12/$f13 = sx, sy and $f14-$f17 = colour; exit: v0 = 1 when drawn
   Remaining difference (compiled 1332 bytes, retail 1384; 314/346 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int SwgDrawTextScaled(TextDrawer *self, int x, int y, int key, int width, int *textures, float sx, float sy, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    f_046620(state, -1);
    int bottom = 0, previous = 0;
    f_04637c(state, textures[self->page]);
    int top = rec->group[0].glyph[0].y;
    for (i = 0; i < rec->groups; i++) {
        float length = 0;
        int at = rec->group[i].glyph[0].x;
        for (j = 0; j < rec->group[i].count; j++) {
            u[0] = rec->group[i].glyph[j].u0;
            u[1] = rec->group[i].glyph[j].u1;
            length += (u[1] - u[0]) * sx;
        }
        float left = x - length * 0.5f;
        for (j = 0; j < rec->group[i].count; j++) {
            GLYPH_TEXTURE(rec->group[i].glyph[j]);
            if (j == rec->group[i].count - 1) {
                px[0] = (int)(at + left);
                py[0] = top + y;
                py[1] = top + (int)((v[1] - v[0]) * sy) + y;
                at += (int)((u[1] - u[0]) * sx);
                px[1] = (int)(at + left);
            } else {
                px[0] = (int)(at + left);
                py[0] = top + y;
                py[1] = top + (int)((v[1] - v[0]) * sy) + y;
                at += (int)((u[1] - u[0]) * sx);
                px[1] = (int)(at + left);
                at = at + rec->group[i].glyph[j + 1].x - (rec->group[i].glyph[j].x + (u[1] - u[0]));
            }
            bottom = LOWER(bottom, py[1]);
            DRAW_GLYPH(a);
        }
        if (bottom == 0) bottom = previous;
        y = bottom + 1;
        previous = bottom;
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x0477b0 us SwgDrawText
   WHAT IT DOES: draws a text at x, y: lays it out or takes it from the ring of kept ones, then draws each line's glyphs; the next line starts one row below the lowest glyph so far. Returns 1, or 0 when x is off the screen or the text cannot be laid out.
   entry: a0 = drawer, a1/a2 = x, y, a3 = text key, t0 = width, t1 = texture table, $f12-$f15 = colour; exit: v0 = 1 when drawn
   Remaining difference (compiled 968 bytes, retail 980; 220/245 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int SwgDrawText(TextDrawer *self, int x, int y, int key, int width, int *textures, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    f_046620(state, -1);
    int bottom = 0;
    f_04637c(state, textures[self->page]);
    for (i = 0; i < rec->groups; i++) {
        for (j = 0; j < rec->group[i].count; j++) {
            GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + x;
            py[0] = rec->group[i].glyph[j].y + y;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = LOWER(bottom, py[1]);
            DRAW_GLYPH(a);
        }
        y = bottom + 1;
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x047b84 us f_047b84
   WHAT IT DOES: as SwgDrawText with an x offset for each line.
   entry: as SwgDrawText with t0 = offsets, t1 = width, t2 = texture table; exit: v0 = 1 when drawn
   Remaining difference (compiled 1008 bytes, retail 1016; 224/254 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int f_047b84(TextDrawer *self, int x, int y, int key, int *offsets, int width, int *textures, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    f_046620(state, -1);
    int bottom = 0;
    f_04637c(state, textures[self->page]);
    for (i = 0; i < rec->groups; i++) {
        for (j = 0; j < rec->group[i].count; j++) {
            GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + x + offsets[i];
            py[0] = rec->group[i].glyph[j].y + y;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x + offsets[i];
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = LOWER(bottom, py[1]);
            DRAW_GLYPH(a);
        }
        y = bottom + 1;
    }
    f_04639c(state);
    return 1;
}

/* the scaled place of a glyph and the running x behind it; the last glyph of a line has no gap after it */
#define SCALED_CORNERS() \
    if (j == rec->group[i].count - 1) { \
        px[0] = at + x; \
        py[0] = top + y; \
        py[1] = top + (int)((v[1] - v[0]) * sy) + y; \
        at += (int)((u[1] - u[0]) * sx); \
        px[1] = at + x; \
    } else { \
        px[0] = at + x; \
        py[0] = top + y; \
        py[1] = top + (int)((v[1] - v[0]) * sy) + y; \
        at += (int)((u[1] - u[0]) * sx); \
        px[1] = at + x; \
        at = at + rec->group[i].glyph[j + 1].x - (rec->group[i].glyph[j].x + (u[1] - u[0])); \
    }

/* @draft 0x047f7c us f_047f7c
   WHAT IT DOES: as SwgDrawText with the glyphs scaled by sx and sy: the running x advances by the scaled width plus the gap to the next glyph.
   entry: as SwgDrawText with $f12/$f13 = sx, sy and $f14-$f17 = colour; exit: v0 = 1 when drawn
   Remaining difference (compiled 1132 bytes, retail 1172; 292/293 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int f_047f7c(TextDrawer *self, int x, int y, int key, int width, int *textures, float sx, float sy, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    f_046620(state, -1);
    int bottom = 0;
    f_04637c(state, textures[self->page]);
    int top = rec->group[0].glyph[0].y;
    for (i = 0; i < rec->groups; i++) {
        int at = rec->group[i].glyph[0].x;
        for (j = 0; j < rec->group[i].count; j++) {
            GLYPH_TEXTURE(rec->group[i].glyph[j]);
            SCALED_CORNERS();
            bottom = LOWER(bottom, py[1]);
            DRAW_GLYPH(a);
        }
        y = bottom + 1;
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x048410 us SwgDrawTextFading
   WHAT IT DOES: as SwgDrawText with an alpha that fades along the text: each glyph multiplies it by (from - t), kept in 0..1, and t grows by step for every glyph.
   entry: as SwgDrawText with $f16 = from, $f17 = step; exit: v0 = 1 when drawn
   Remaining difference (compiled 1032 bytes, retail 1064; 263/266 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int SwgDrawTextFading(TextDrawer *self, int x, int y, int key, int width, int *textures, float r, float g, float b, float a, float from, float step) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    f_046620(state, -1);
    int bottom = 0;
    float t = 0;
    f_04637c(state, textures[self->page]);
    for (i = 0; i < rec->groups; i++) {
        for (j = 0; j < rec->group[i].count; j++) {
            GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + x;
            py[0] = rec->group[i].glyph[j].y + y;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = LOWER(bottom, py[1]);
            float fade = from - t;
            if (fade < 0.0f) fade = 0.0f;
            if (fade > 1.0f) fade = 1.0f;
            a *= fade;
            DRAW_GLYPH(a);
            t += step;
        }
        y = bottom + 1;
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x048838 us f_048838
   WHAT IT DOES: as f_047f7c (scaled) with SwgDrawTextFading's fading alpha.
   entry: as SwgDrawText with $f12/$f13 = sx, sy, $f14-$f17 = colour, $f18 = from, $f19 = step; exit: v0 = 1 when drawn
   Remaining difference (compiled 1212 bytes, retail 1252; 312/313 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int f_048838(TextDrawer *self, int x, int y, int key, int width, int *textures, float sx, float sy, float r, float g, float b, float a, float from, float step) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    f_046620(state, -1);
    int bottom = 0;
    float t = 0;
    f_04637c(state, textures[self->page]);
    int top = rec->group[0].glyph[0].y;
    for (i = 0; i < rec->groups; i++) {
        int at = rec->group[i].glyph[0].x;
        for (j = 0; j < rec->group[i].count; j++) {
            GLYPH_TEXTURE(rec->group[i].glyph[j]);
            SCALED_CORNERS();
            bottom = LOWER(bottom, py[1]);
            float fade = from - t;
            if (fade < 0.0f) fade = 0.0f;
            if (fade > 1.0f) fade = 1.0f;
            a *= fade;
            DRAW_GLYPH(a);
            t += step;
        }
        y = bottom + 1;
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x048d1c us SwgDrawTextScrolling
   WHAT IT DOES: draws one line that scrolls round and round in a window: the scroll is kept between minus the line's length (with a gap) and 0, each glyph is wrapped by that length and cut at the window's edges, and glyphs outside are left out. Returns 1, or 0 when x is off the screen or the text cannot be laid out.
   entry: a0 = drawer, a1/a2 = x, y, a3 = text key, t0 = window width, t1 = gap, t2 = texture table, t3 = scroll (kept by the caller), $f12-$f15 = colour; exit: v0 = 1 when drawn
   Remaining difference (compiled 1120 bytes, retail 1132; 273/283 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int SwgDrawTextScrolling(TextDrawer *self, int x, int y, int key, int width, int gap, int *textures, float *scroll, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    float shift = *scroll;
    int current = self->page;
    f_046620(state, -1);
    f_04637c(state, textures[self->page]);
    int count = rec->group->count;
    int length = (rec->group->glyph[count - 1].x - rec->group->glyph[0].x) + (rec->group->glyph[count - 1].u1 - rec->group->glyph[count - 1].u0) + gap;
    int top = rec->group->glyph[0].y;
    if (shift > 0) { shift -= length; *scroll = shift; }
    if (shift < -length) { shift += length; *scroll = shift; }
    for (int j = 0; j < rec->group->count; j++) {
        GLYPH_TEXTURE(rec->group->glyph[j]);
        px[0] = (int)(rec->group->glyph[j].x + x + shift);
        if (px[0] < x - (u[1] - u[0])) px[0] += length;
        else if (px[0] > x + length) px[0] -= length;
        py[0] = top + y;
        px[1] = u[1] - u[0] + px[0];
        py[1] = top + (v[1] - v[0]) + y;
        if (px[1] < x || px[0] > x + width) continue;
        if (px[0] < x) { u[0] += x - px[0]; px[0] = x; }
        if (px[1] > x + width) { u[1] -= px[1] - x - width; px[1] = x + width; }
        DRAW_GLYPH(a);
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x049188 us SwgDrawTextScrollingLine
   WHAT IT DOES: as SwgDrawTextScrolling with a window whose left edge is given apart from the text's x.
   entry: as SwgDrawTextScrolling with t0 = window left, t1 = window width, t2 = gap, t3 = texture table, stack = scroll; exit: v0 = 1 when drawn
   Remaining difference (compiled 1140 bytes, retail 1144; 201/286 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int SwgDrawTextScrollingLine(TextDrawer *self, int x, int y, int key, int left, int width, int gap, int *textures, float *scroll, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    float shift = *scroll;
    int current = self->page;
    f_046620(state, -1);
    f_04637c(state, textures[self->page]);
    int count = rec->group->count;
    int length = (rec->group->glyph[count - 1].x - rec->group->glyph[0].x) + (rec->group->glyph[count - 1].u1 - rec->group->glyph[count - 1].u0) + gap;
    int top = rec->group->glyph[0].y;
    if (shift > 0) { shift -= length; *scroll = shift; }
    if (shift < -length) { shift += length; *scroll = shift; }
    for (int j = 0; j < rec->group->count; j++) {
        GLYPH_TEXTURE(rec->group->glyph[j]);
        px[0] = (int)(rec->group->glyph[j].x + x + shift);
        if (px[0] < x - (u[1] - u[0])) px[0] += length;
        else if (px[0] > x + length) px[0] -= length;
        py[0] = top + y;
        px[1] = u[1] - u[0] + px[0];
        py[1] = top + (v[1] - v[0]) + y;
        if (px[1] < left || px[0] > left + width) continue;
        if (px[0] < left) { u[0] += left - px[0]; px[0] = left; }
        if (px[1] > left + width) { u[1] -= px[1] - left - width; px[1] = left + width; }
        DRAW_GLYPH(a);
    }
    f_04639c(state);
    return 1;
}

/* @draft 0x049600 us f_049600
   WHAT IT DOES: as SwgDrawTextScrolling with the glyphs scaled by sx and sy; the parts cut off at the window's edges are scaled back into the texture.
   entry: as SwgDrawTextScrolling with $f12/$f13 = sx, sy and $f14-$f17 = colour; exit: v0 = 1 when drawn
   Remaining difference (compiled 1324 bytes, retail 1336; 324/334 words differ): retail computes number * 10 before the f_04639c call (f_04699c, the same loop without the opening, shows it alone), ours after; and the opening keeps its values in other registers and order. */
int f_049600(TextDrawer *self, int x, int y, int key, int width, int gap, int *textures, float *scroll, float sx, float sy, float r, float g, float b, float a) {
    TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    float shift = *scroll;
    int current = self->page;
    f_046620(state, -1);
    f_04637c(state, textures[self->page]);
    int count = rec->group->count;
    int length = (int)(((rec->group->glyph[count - 1].x - rec->group->glyph[0].x) + (rec->group->glyph[count - 1].u1 - rec->group->glyph[count - 1].u0)) * sx) + gap;
    int top = rec->group->glyph[0].y;
    if (shift > 0) { shift -= length; *scroll = shift; }
    if (shift < -length) { shift += length; *scroll = shift; }
    for (int j = 0; j < rec->group->count; j++) {
        GLYPH_TEXTURE(rec->group->glyph[j]);
        px[0] = (int)((rec->group->glyph[j].x - rec->group->glyph[0].x) * sx + rec->group->glyph[0].x) + x;
        px[0] = (int)(px[0] + shift);
        if (px[0] < x - (u[1] - u[0]) * sx) px[0] += length;
        else if (px[0] > x + length) px[0] -= length;
        py[0] = top + y;
        px[1] = (int)((u[1] - u[0]) * sx) + px[0];
        py[1] = top + (int)((v[1] - v[0]) * sy) + y;
        if (px[1] < x || px[0] > x + width) continue;
        if (px[0] < x) { u[0] += (int)((x - px[0]) / sx); px[0] = x; }
        if (px[1] > x + width) { u[1] -= (int)((px[1] - x - width) / sx); px[1] = x + width; }
        DRAW_GLYPH(a);
    }
    f_04639c(state);
    return 1;
}
#undef TEXT_RECORD
#undef GLYPH_TEXTURE
#undef DRAW_GLYPH
#undef SCALED_CORNERS
#undef LOWER
#define LOWER(a, b) ((a) > (b) ? (a) : (b))

/* @draft 0x04699c us f_04699c
   WHAT IT DOES: draws a text that is already laid out, as SwgDrawText does once it has the record.
   entry: a0 = unused, a1/a2 = x, y, a3 = record, t0 = first texture, t1 = texture table, $f12-$f15 = colour; exit: v0 = 1
   Remaining difference (14/183 words differ, first at +0x120): retail computes number * 10 before the f_04639c call (it lives in s0 across it), ours after; the rest is equal but for the maximum's operand order. The offset belongs in a variable of its own set before that call. */
int f_04699c(void *unused, int x, int y, TextRecord *rec, int page, int *textures, float r, float g, float b, float a) {
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int bottom = 0;
    f_046620(state, -1);
    f_04637c(state, textures[page]);
    int current = page;
    for (i = 0; i < rec->groups; i++) {
        for (j = 0; j < rec->group[i].count; j++) {
            u[0] = rec->group[i].glyph[j].u0;
            u[1] = rec->group[i].glyph[j].u1;
            v[0] = rec->group[i].glyph[j].v0;
            v[1] = rec->group[i].glyph[j].v1;
            int number = v[0] / 1000;
            if (number != current) {
                current = number;
                f_04639c(state);
                f_04637c(state, textures[page + number * 10]);
            }
            v[0] %= 1000;
            v[1] %= 1000;
            px[0] = rec->group[i].glyph[j].x + x;
            py[0] = rec->group[i].glyph[j].y + y;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = LOWER(bottom, py[1]);
            f_0463a4(state, px[0], py[0], -1, u[0], v[0], px[1], py[1], -1, u[1], v[1], r, g, b, a);
        }
        y = bottom + 1;
    }
    f_04639c(state);
    return 1;
}
#undef LOWER

/* the list of quads a movie draws in one pass: 172 bytes each, with the 64-pixel columns the quad covers */
struct QuadVertex { unsigned short u, v; unsigned colour; float x, y, z; };
struct Quad {
    QuadVertex vertex[4];
    int firstColumn, lastColumn;    /* +80 */
    unsigned colour;                /* +88 */
    float x[4], y[4];               /* +92, +108 */
    int texture;                    /* +124 */
    int depth;                      /* +128 */
    int palette;                    /* +132 */
    bool visible, clipped;          /* +136 */
    int clip[4];                    /* +140 */
    void *effect;                   /* +156 */
    int effectArgument;             /* +160 */
    unsigned char kind;             /* +164 */
    int blend;                      /* +168 */
};
struct SpriteSize { int w0; short width, height; int w8; };
struct SpriteMovie { char pad0[40]; SpriteSize *sprites; char pad44[196]; int *textures; };
struct QuadList { int w0; SpriteMovie *movie; char pad8[20]; Quad *quads; int count; };
struct SpriteItem { int w0, w4, w8; int index; };
extern const float D_1a2b24;    /* 63.0f, read as a variable: retail keeps the sum apart from the scale by 1/64 */

/* @draft 0x049fcc us f_049fcc
   WHAT IT DOES: adds a sprite to the list of quads: with no list it only counts; otherwise it places the sprite's four corners by the matrix, fills the four vertices with place, texture corner and the colour of the state, notes the 64-pixel columns the quad covers and clears the clip and effect fields.
   HOW: every field is written through quads[count]: the type of each field decides when retail reads count and quads again (the pointer at +156 and the bools at +136/+137 leave the int count alone, the byte at +164 does not).
   entry: a0 = list, a1 = sprite item, a2 = drawing state (matrix, then colour at +64); exit: none
   Remaining difference (24/333 words differ, first at +0x70): $f10/$f11 (the x translation) are exchanged and retail reads the texture table before the corner arrays are stored; ours after. */
void f_049fcc(QuadList *self, SpriteItem *item, float *m) {
    if (!self->quads) {
        self->count++;
        return;
    }
    SpriteMovie *movie = self->movie;
    SpriteSize *sprite = &movie->sprites[item->index];
    float m0 = m[0], m1 = m[1], m4 = m[4], m5 = m[5];
    float tx = m[12], ty = m[13];
    int width = sprite->width, height = sprite->height;
    float fw = (float)width, fh = (float)height;
    float x[4], y[4];
    int u[4], v[4];
    float colour[4];
    x[0] = tx;
    y[0] = ty;
    x[1] = fw * m0 + tx;
    y[1] = fw * m1 + ty;
    x[2] = fw * m0 + fh * m4 + tx;
    y[2] = fw * m1 + fh * m5 + ty;
    x[3] = fh * m4 + tx;
    y[3] = fh * m5 + ty;
    u[0] = 0; v[0] = 0; u[1] = width; v[1] = 0; u[2] = width; v[2] = height; u[3] = 0; v[3] = height;
    colour[0] = m[16]; colour[1] = m[17]; colour[2] = m[18]; colour[3] = m[19];
    int *textures = movie->textures;
#define QUAD self->quads[self->count]
    QUAD.effect = 0;
    QUAD.kind = 0;
    QUAD.palette = 0;
    QUAD.texture = textures[item->index];
    QUAD.x[0] = x[0]; QUAD.x[1] = x[1]; QUAD.x[2] = x[3]; QUAD.x[3] = x[2];
    QUAD.vertex[0].x = x[0]; QUAD.vertex[1].x = x[1]; QUAD.vertex[2].x = x[3]; QUAD.vertex[3].x = x[2];
    QUAD.y[0] = y[0]; QUAD.y[1] = y[1]; QUAD.y[2] = y[3]; QUAD.y[3] = y[2];
    QUAD.vertex[0].y = y[0]; QUAD.vertex[1].y = y[1]; QUAD.vertex[2].y = y[3]; QUAD.vertex[3].y = y[2];
    float edge = x[0];
    if (x[1] < edge) edge = x[1];
    if (x[2] < edge) edge = x[2];
    if (x[3] < edge) edge = x[3];
    QUAD.firstColumn = (int)(edge * (1.0f / 64.0f));
    if (edge < x[0]) edge = x[0];
    if (edge < x[1]) edge = x[1];
    if (edge < x[2]) edge = x[2];
    if (edge < x[3]) edge = x[3];
    QUAD.lastColumn = (int)((edge + D_1a2b24) * (1.0f / 64.0f));
    QUAD.vertex[3].z = -1.0f; QUAD.vertex[0].z = -1.0f; QUAD.vertex[1].z = -1.0f; QUAD.vertex[2].z = -1.0f;
    QUAD.vertex[0].u = u[0]; QUAD.vertex[1].u = u[1]; QUAD.vertex[2].u = u[3]; QUAD.vertex[3].u = u[2];
    QUAD.vertex[0].v = v[0]; QUAD.vertex[1].v = v[1]; QUAD.vertex[2].v = v[3]; QUAD.vertex[3].v = v[2];
    QUAD.colour = (ChannelToByte(colour[0]) & 0xff) | (ChannelToByte(colour[1]) & 0xff) << 8 | (ChannelToByte(colour[2]) & 0xff) << 16 | ChannelToByte(colour[3]) << 24;
    QUAD.vertex[0].colour = QUAD.colour;
    QUAD.vertex[1].colour = QUAD.colour;
    QUAD.vertex[2].colour = QUAD.colour;
    QUAD.vertex[3].colour = QUAD.colour;
    QUAD.visible = true;
    QUAD.depth = (int)m[3];
    QUAD.clipped = false;
    QUAD.clip[0] = 0;
    QUAD.clip[2] = 0;
    QUAD.clip[1] = 0;
    QUAD.clip[3] = 0;
    QUAD.blend = 0;
    self->count++;
#undef QUAD
}

struct ListState { int texture; int blend; };
struct TextureCalls { char pad0[220]; unsigned list, palette; };
unsigned *f_0e7114(unsigned *list, Quad *quad);
unsigned *f_0e71d4(unsigned *list, Quad *quad);
unsigned *f_0cb3f4(void *effect, int argument, TextureCalls *texture, unsigned *list);
TextureCalls *FindTextureInfo(int);
void *memcpy(void *, const void *, unsigned);
extern unsigned D_1d2d74, D_1d2d78;
#define LIST_CALL(address) \
    *list++ = ((address) >> 24 & 0xf) << 16 | 0x10000000; \
    *list++ = ((address) & 0xffffff) | 0x0a000000

/* @draft 0x045f8c us f_045f8c
   WHAT IT DOES: writes one quad's drawing commands into a display list: the effect kinds 1 and 2 first add their own words, a changed blend mode its three words, a changed texture its palette and texture list calls, then the vertices are copied to frame memory and drawn, once inside the quad's clip rectangle or once for each 64-pixel column it covers.
   HOW: each word is stored through *list++, so the pointer moves after every store; the copy goes to a void pointer, whose alignment is not known, so the block move tests it.
   entry: a0 = the texture and blend in force, a1 = quad, a2 = texture table, a3 = list; exit: v0 = end of the list
   Remaining difference (compiled 928 bytes, retail 1008; 229/252 words differ): not named; the shape and the calls agree with the listing, registers and stack places do not. */
unsigned *f_045f8c(ListState *state, Quad *quad, int *textures, unsigned *list) {
    if (quad->kind == 1) list = f_0e7114(list, quad);
    else if (quad->kind == 2) list = f_0e71d4(list, quad);
    if (state->blend != quad->blend) {
        if (quad->blend == 1) {
            *list++ = 0xdf0000a2; *list++ = 0xe0000000; *list++ = 0xe10000ff;
        } else if (quad->blend == 2) {
            *list++ = 0xdf0002a2; *list++ = 0xe0000000; *list++ = 0xe10000ff;
        } else {
            *list++ = 0xdf000032; *list++ = 0xe0000000; *list++ = 0xe1000000;
        }
        state->blend = quad->blend;
    }
    if (state->texture != quad->texture) {
        TextureCalls *texture = (TextureCalls *)quad->texture;
        if (quad->palette) {
            texture = FindTextureInfo(textures[quad->palette]);
            if (quad->effect) list = f_0cb3f4(quad->effect, quad->effectArgument, texture, list);
            if (texture->list) { LIST_CALL(texture->list); }
            texture = (TextureCalls *)quad->texture;
        } else {
            if (quad->effect) list = f_0cb3f4(quad->effect, quad->effectArgument, texture, list);
            if (texture->list) { LIST_CALL(texture->list); }
        }
        if (texture->palette) { LIST_CALL(texture->palette); }
        state->texture = quad->texture;
    }
    void *vertex = AllocFrameData(sizeof(quad->vertex));
    memcpy(vertex, quad->vertex, sizeof(quad->vertex));
    *list++ = D_1d2d78;
    *list++ = ((unsigned)vertex >> 24 & 0xf) << 16 | 0x10000000;
    unsigned vertexWord = ((unsigned)vertex & 0xffffff) | 0x01000000;
    if (quad->clipped) {
        *list++ = quad->clip[0] | quad->clip[1] << 10 | 0xd4000000;
        *list++ = quad->clip[2] | quad->clip[3] << 10 | 0xd5000000;
        *list++ = vertexWord;
        *list++ = D_1d2d74;
    } else {
        for (int column = quad->firstColumn; column < quad->lastColumn; column++) {
            *list++ = column * 64 | 0xd4000000;
            *list++ = (column * 64 + 63) | 0xd5043c00;
            *list++ = vertexWord;
            *list++ = D_1d2d74;
        }
    }
    *list++ = 0xd4000000;
    *list++ = 0xd5043ddf;
    return list;
}
#undef LIST_CALL
}
}
