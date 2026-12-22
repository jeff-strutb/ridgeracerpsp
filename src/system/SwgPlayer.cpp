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

extern int g_swgHeapReady;
extern char AnCSwgSubVtable[];

void SwgHeapDump(void);
void GuTexFilter(int, int);
void GuEnable(int);
void ClearScreen(int);
void SendTextureToGe(void *, int);
void SwgTextDrawerInit(void *);
void SwgTextDrawerRelease(void *);
void AttachMessageFile(void *);
void SetMessageArgAscii(void *);
void SetMessageArgSjis(void *);
void SetMessageArgText(void *);
int LayOutMessage(void *, int, int, int);
void SwgBeginDrawState(void *);
void MovieRestart(void *) __asm__("_ZN3swg5Movie7RestartEv");
void MovieUpdate(void *, float) __asm__("_ZN3swg5Movie6UpdateEf");
void MovieDrawWithMode(void *, int) __asm__("_ZN3swg5Movie12DrawWithModeENS_4ModeE");
void MovieOnEvent(void *, void *) __asm__("_ZN3swg5Movie7OnEventEPKNS_5EventE");
void MovieFindName(void *, int, int) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void MovieQueueSetPosition(void *, int, int) __asm__("_ZN3swg5Movie16QueueSetPositionEiffb");
void MovieQueueRotate(void *, int, int) __asm__("_ZN3swg5Movie11QueueRotateEifb");
void MovieQueueSetVisible(void *, int, int, int) __asm__("_ZN3swg5Movie15QueueSetVisibleEibb");
void MovieQueueGotoFrame(void *, int, int, int) __asm__("_ZN3swg5Movie14QueueGotoFrameEiib");
void MovieQueueGotoLabel(void *, int, int, int) __asm__("_ZN3swg5Movie14QueueGotoLabelEiib");
void MovieQueuePlay(void *, int, int) __asm__("_ZN3swg5Movie9QueuePlayEib");
void MovieQueueStop(void *, int, int) __asm__("_ZN3swg5Movie9QueueStopEib");
void SwgAttachMessageFile(char *);
void SwgResetTextRing(char *);
void SwgMovieBaseDestruct(void *);
void SwgMovieInit(void *);
void _ZdlPv(void *);

/* @implements 0x0453d0 us SwgHeapDumpIfReady
   WHAT IT DOES: if the global at g_swgHeapReady is set, calls SwgHeapDump. */
void SwgHeapDumpIfReady(void) {
    if (g_swgHeapReady) SwgHeapDump();
}

/* @implements 0x04559c us SwgEndQuadState
   WHAT IT DOES: calls GuTexFilter(7, 1), then GuEnable(1) and GuEnable(6). */
void SwgEndQuadState(void) {
    GuTexFilter(7, 1);
    GuEnable(1);
    GuEnable(6);
}

/* @implements 0x0455cc us SwgClearDepth
   WHAT IT DOES: calls ClearScreen(4). */
void SwgClearDepth(void) {
    ClearScreen(4);
}

/* @implements 0x04637c us SwgSendTexture
   WHAT IT DOES: passes its second argument to SendTextureToGe with a zero second argument. */
void SwgSendTexture(void *self, void *x) {
    (void)self;
    SendTextureToGe(x, 0);
}

/* @implements 0x04639c us SwgEndGlyphRun
   WHAT IT DOES: returns immediately. */
void SwgEndGlyphRun(void *self) {
    (void)self;
}

/* @implements 0x046684 us SwgTextDrawerBaseConstruct
   WHAT IT DOES: zeroes the words at offsets 24, 0 and 4 of the object, then calls SwgTextDrawerInit on it. */
void SwgTextDrawerBaseConstruct(int *s) {
    s[0] = 0;
    s[1] = 0;
    s[6] = 0;
    SwgTextDrawerInit(s);
}

/* @implements 0x0466ac us SwgTextDrawerConstruct
   WHAT IT DOES: zeroes the words at offsets 24, 0 and 4 of the object, then calls SwgTextDrawerInit on it. */
void SwgTextDrawerConstruct(int *s) {
    s[0] = 0;
    s[1] = 0;
    s[6] = 0;
    SwgTextDrawerInit(s);
}

/* @implements 0x0466d4 us SwgTextDrawerBaseDestruct
   WHAT IT DOES: calls SwgTextDrawerRelease on the object. */
void SwgTextDrawerBaseDestruct(void *s) {
    SwgTextDrawerRelease(s);
}

/* @implements 0x0466f0 us SwgTextDrawerDestruct
   WHAT IT DOES: calls SwgTextDrawerRelease on the object. */
void SwgTextDrawerDestruct(void *s) {
    SwgTextDrawerRelease(s);
}

/* @implements 0x04686c us SwgSetWrapLimit
   WHAT IT DOES: stores the value into the word at offset 408 of the object the first word points to. */
void SwgSetWrapLimit(char **self, int v) {
    *(int *)(*self + 408) = v;
}

/* @implements 0x046878 us SwgAttachMessageFile
   WHAT IT DOES: calls AttachMessageFile with the object pointer loaded from the first word of the object. */
void SwgAttachMessageFile(char *s) {
    AttachMessageFile(*(void **)s);
}

/* @implements 0x0468e8 us SwgSetText
   WHAT IT DOES: sets the byte flag at offset 908 and calls SetMessageArgAscii on the object held in the first word. */
void SwgSetText(char *s) {
    void *o = *(void **)s;
    s[908] = 1;
    SetMessageArgAscii(o);
}

/* @implements 0x046910 us SwgSetTextSjis
   WHAT IT DOES: sets the byte flag at offset 908 and calls SetMessageArgSjis on the object held in the first word. */
void SwgSetTextSjis(char *s) {
    void *o = *(void **)s;
    s[908] = 1;
    SetMessageArgSjis(o);
}

/* @implements 0x046938 us SwgSetTextWide
   WHAT IT DOES: sets the byte flag at offset 908 and calls SetMessageArgText on the object held in the first word. */
void SwgSetTextWide(char *s) {
    void *o = *(void **)s;
    s[908] = 1;
    SetMessageArgText(o);
}

/* @implements 0x046960 us SwgLayOutText
   WHAT IT DOES: calls LayOutMessage on the object with the arguments rotated, and stores its result through the pointer argument a2. */
void SwgLayOutText(char *s, int a1, int *a2, int a3, int t0) {
    *a2 = LayOutMessage(*(void **)s, a3, a1, t0);
}

/* @implements 0x046c78 us SwgResetTextRing
   WHAT IT DOES: clears the byte flag at offset 908 and the word at offset 20. */
void SwgResetTextRing(char *s) {
    *(int *)(s + 20) = 0;
    s[908] = 0;
}

/* @implements 0x046c84 us SwgGetTextRingSlot
   WHAT IT DOES: returns the word at offset 20 of the object. */
int SwgGetTextRingSlot(char *s) {
    return *(int *)(s + 20);
}

/* @implements 0x049b38 us AnCSwgRendererBeginDraw
   WHAT IT DOES: sets the word at offset 8 to -1, calls SwgResetTextRing on the object at offset 24, then calls SwgBeginDrawState on the sub-object at offset 12. */
void AnCSwgRendererBeginDraw(char *s) {
    *(int *)(s + 8) = -1;
    SwgResetTextRing(*(char **)(s + 24));
    SwgBeginDrawState(s + 12);
}

/* @implements 0x049b74 us AnCSwgRendererEndDraw
   WHAT IT DOES: calls GuEnable(1). */
void AnCSwgRendererEndDraw(void) {
    GuEnable(1);
}

/* @implements 0x04a500 us AnCSwgSoundControllerPlay
   WHAT IT DOES: calls the function pointer in the word at offset 8 with the second argument and returns its result; returns the (null) pointer value itself, zero, when there is none. */
int AnCSwgSoundControllerPlay(char *s, void *a1) {
    int r = *(int *)(s + 8);
    if (r)
        r = ((int (*)(void *))r)(a1);
    return r;
}

/* @implements 0x04a530 us AnCSwgSoundControllerStop
   WHAT IT DOES: calls the function pointer in the word at offset 12 with the second argument and returns its result; returns the (null) pointer value itself, zero, when there is none. */
int AnCSwgSoundControllerStop(char *s, void *a1) {
    int r = *(int *)(s + 12);
    if (r)
        r = ((int (*)(void *))r)(a1);
    return r;
}

/* @implements 0x04a560 us AnCSwgSubConstructBase
   WHAT IT DOES: stores the vtable address AnCSwgSubVtable into the first word of the object. */
void AnCSwgSubConstructBase(void **self) {
    *self = AnCSwgSubVtable;
}

/* @implements 0x04a570 us AnCSwgSubConstruct
   WHAT IT DOES: stores the vtable address AnCSwgSubVtable into the first word of the object. */
void AnCSwgSubConstruct(void **self) {
    *self = AnCSwgSubVtable;
}

/* @implements 0x04a580 us AnCSwgSubDestructBase
   WHAT IT DOES: stores the vtable address AnCSwgSubVtable into the first word of the object. */
void AnCSwgSubDestructBase(void **self) {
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

/* @implements 0x04a5c8 us AnCSwgSubHandleEvent
   WHAT IT DOES: returns immediately. */
void AnCSwgSubHandleEvent(void *self) {
    (void)self;
}

/* @implements 0x04a5d0 us AnCSwgSubHandleFloatEvent
   WHAT IT DOES: returns immediately. */
void AnCSwgSubHandleFloatEvent(void *self) {
    (void)self;
}

/* @implements 0x04a5d8 us SwgMovieBaseConstruct
   WHAT IT DOES: calls SwgMovieInit on the object. */
void SwgMovieBaseConstruct(void *s) {
    SwgMovieInit(s);
}

/* @implements 0x04a5f4 us SwgMovieConstruct
   WHAT IT DOES: calls SwgMovieInit on the object. */
void SwgMovieConstruct(void *s) {
    SwgMovieInit(s);
}

/* @implements 0x04a610 us SwgMovieBaseDestruct
   WHAT IT DOES: returns immediately. */
void SwgMovieBaseDestruct(void *self) {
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
   WHAT IT DOES: clears the word at offset 16 and calls MovieRestart on the object held in the first word. */
void SwgMovieRestart(char *s) {
    void *o = *(void **)s;
    *(int *)(s + 16) = 0;
    MovieRestart(o);
}

/* @implements 0x04b234 us SwgMovieDoNothing
   WHAT IT DOES: returns immediately. */
void SwgMovieDoNothing(void *self) {
    (void)self;
}

/* @implements 0x04b23c us SwgMovieSetTextureTable
   WHAT IT DOES: stores the argument into the word at offset 20 of the record at offset 224 of the object the first word points to. */
void SwgMovieSetTextureTable(char *s, int a1) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    *(int *)(q + 20) = a1;
}

/* @implements 0x04b24c us SwgMovieGetTextureTable
   WHAT IT DOES: returns the word at offset 20 of the record at offset 224 of the object the first word points to. */
int SwgMovieGetTextureTable(char *s) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    return *(int *)(q + 20);
}

/* @implements 0x04b25c us SwgMovieAttachMessageText
   WHAT IT DOES: calls SwgAttachMessageFile on the object pointer at offset 24 of the record at offset 224 of the object the first word points to. */
void SwgMovieAttachMessageText(char *s) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    SwgAttachMessageFile(*(char **)(q + 24));
}

/* @implements 0x04b280 us SwgMovieGetTextDrawer
   WHAT IT DOES: returns the word at offset 24 of the record at offset 224 of the object the first word points to. */
int SwgMovieGetTextDrawer(char *s) {
    char *p = *(char **)s;
    char *q = *(char **)(p + 224);
    return *(int *)(q + 24);
}

/* @implements 0x04b290 us SwgMovieStep
   WHAT IT DOES: calls MovieUpdate on the object with the constant 1.0f. */
void SwgMovieStep(char *s) {
    MovieUpdate(*(void **)s, 1.0f);
}

/* @implements 0x04b2b4 us SwgMovieDraw
   WHAT IT DOES: calls MovieDrawWithMode on the object with a zero second argument. */
void SwgMovieDraw(char *s) {
    MovieDrawWithMode(*(void **)s, 0);
}

/* @implements 0x04b2d4 us SwgMovieSetPaused
   WHAT IT DOES: when the argument is non-zero, sets the byte at offset 1 of the object held in the first word to 1; otherwise clears the byte at offset 1 of the object itself. */
void SwgMovieSetPaused(char *s, int a1) {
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

/* @implements 0x04b2f0 us SwgMovieSetPointer
   WHAT IT DOES: builds a local record {1, x, y, false} from its two float arguments and passes it to MovieOnEvent with the object. */

void SwgMovieSetPointer(char *s, float x, float y) {
    L04b2f0 l;
    l.a = 1;
    l.b = x;
    l.c = y;
    l.d = false;
    MovieOnEvent(*(void **)s, &l);
}

/* @implements 0x04b324 us SwgMovieFindClip
   WHAT IT DOES: calls MovieFindName on the object with the constant 3 and the argument. */
void SwgMovieFindClip(char *s, int a1) {
    MovieFindName(*(void **)s, 3, a1);
}

/* @implements 0x04b348 us SwgMovieSetPositionById
   WHAT IT DOES: calls MovieQueueSetPosition on the object with the argument and a zero third argument. */
void SwgMovieSetPositionById(char *s, int a1) {
    MovieQueueSetPosition(*(void **)s, a1, 0);
}

/* @implements 0x04b444 us SwgMovieRotateById
   WHAT IT DOES: calls MovieQueueRotate on the object with the argument and a zero third argument. */
void SwgMovieRotateById(char *s, int a1) {
    MovieQueueRotate(*(void **)s, a1, 0);
}

/* @implements 0x04b4b4 us SwgMovieSetVisibleById
   WHAT IT DOES: calls MovieQueueSetVisible on the object with the argument, the second argument truncated to a byte, and a zero fourth argument. */
void SwgMovieSetVisibleById(char *s, int a1, int a2) {
    MovieQueueSetVisible(*(void **)s, a1, (unsigned char)a2, 0);
}

/* @implements 0x04b528 us SwgMovieGotoFrameById
   WHAT IT DOES: calls MovieQueueGotoFrame on the object with the three arguments, the last one as a boolean. */
void SwgMovieGotoFrameById(char *s, int a1, int a2, int a3) {
    MovieQueueGotoFrame(*(void **)s, a1, a2, a3 != 0);
}

/* @implements 0x04b5a8 us SwgMovieGotoLabelById
   WHAT IT DOES: calls MovieQueueGotoLabel on the object with the three arguments, the last one as a boolean. */
void SwgMovieGotoLabelById(char *s, int a1, int a2, int a3) {
    MovieQueueGotoLabel(*(void **)s, a1, a2, a3 != 0);
}

/* @implements 0x04b644 us SwgMoviePlayById
   WHAT IT DOES: calls MovieQueuePlay on the object with the argument and the second argument as a boolean. */
void SwgMoviePlayById(char *s, int a1, int a2) {
    MovieQueuePlay(*(void **)s, a1, a2 != 0);
}

/* @implements 0x04b6b4 us SwgMovieStopById
   WHAT IT DOES: calls MovieQueueStop on the object with the argument and the second argument as a boolean. */
void SwgMovieStopById(char *s, int a1, int a2) {
    MovieQueueStop(*(void **)s, a1, a2 != 0);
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

/* @implements 0x04b95c us MovieBaseDestruct
   WHAT IT DOES: calls SwgMovieBaseDestruct on the object. */
void MovieBaseDestruct(void *s) {
    SwgMovieBaseDestruct(s);
}

/* @implements 0x04b978 us MovieDestruct
   WHAT IT DOES: calls SwgMovieBaseDestruct on the object. */
void MovieDestruct(void *s) {
    SwgMovieBaseDestruct(s);
}

/* @implements 0x04b994 us MovieInit
   WHAT IT DOES: calls SwgMovieInit on the object, then clears the words at offsets 48, 36 and 40. */
void MovieInit(char *s) {
    SwgMovieInit(s);
    *(int *)(s + 36) = 0;
    *(int *)(s + 40) = 0;
    *(int *)(s + 48) = 0;
}

/* @implements 0x04c07c us SpriteGroupSetBlend
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the second argument at offset 168 of the element of the 172-byte array at offset 36. */
void SpriteGroupSetBlend(char *s, int a1, int a2) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(int *)(e + 168) = a2;
    }
}

/* @implements 0x04c104 us SpriteGroupSetCell
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the second argument at offset 132 of the element of the 172-byte array at offset 36. */
void SpriteGroupSetCell(char *s, int a1, int a2) {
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

/* @implements 0x04c388 us SpriteGroupGetPosition
   WHAT IT DOES: when the count at offset 32 is at least the index, reads the floats at offsets 8 and 12 of the element of the 172-byte array at offset 36 and stores them through the two pointer arguments when those are non-null. */
void SpriteGroupGetPosition(char *s, int a1, float *a2, float *a3) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        float f0 = *(float *)(e + 8);
        float f1 = *(float *)(e + 12);
        if (a2) *a2 = f0;
        if (a3) *a3 = f1;
    }
}

/* @implements 0x04d110 us SpriteGroupSetTexture
   WHAT IT DOES: when the count at offset 32 is at least the index, stores the second argument at offset 124 of the element of the 172-byte array at offset 36. */
void SpriteGroupSetTexture(char *s, int a1, int a2) {
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        *(int *)(e + 124) = a2;
    }
}

/* @implements 0x04d13c us SpriteGroupGetTexture
   WHAT IT DOES: returns the word at offset 124 of the element of the 172-byte array at offset 36, or -1 when the index is past the count at offset 32. */
int SpriteGroupGetTexture(char *s, int a1) {
    int r = -1;
    if (*(int *)(s + 32) >= a1) {
        char *e = *(char **)(s + 36) + a1 * 172;
        r = *(int *)(e + 124);
    }
    return r;
}

/* @implements 0x04d16c us SpriteGroupSetMode1
   WHAT IT DOES: when the count at offset 32 is at least the index, sets the byte flag at offset 164 of the element of the 172-byte array at offset 36 to 1. */
void SpriteGroupSetMode1(char *s, int a1) {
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
void SwgPlayerStaticInitDestroy(int, int);
void *SwgHeapAlloc(void *);
void SwgHeapFree(void *);
void ASContextDestructAsBase(void *);
void ASMemberMapEraseKey(void *);
void _ZdlPv(void *);
void BeginCallList(void);
void GuDisable(int);
void GuBlendFunc(int, int, int, int, int);
void SwgTextDrawerConstruct(void *);
void SwgTextDrawerDestruct(void *);
void ASVariableCallMethod(void *);
void ASMemberMapEraseSubtree(void *, char *);
void SwgHandleReset(char *);
void ASMemberMapDestruct(char *);
void SwgClipMapEraseSubtree(char *, char *);
void ASHookMapEraseSubtree(char *, char *);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern int g_swgHeapClassCount;
extern char g_swgEmptyStringRep[];
extern char g_swgTextDrawer[];
extern char ASSObjectVtable[];
extern char ASNullVtable[];

/* @implements 0x04d19c us SpriteGroupSetMode2
   WHAT IT DOES: when the index a1 is not below the count at +32, sets the byte at +164 of the
   172-byte entry a1 in the array at +36 to 2. */
void SpriteGroupSetMode2(void *self, int a1) {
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

/* @implements 0x04d708 us SwgPlayerStaticConstruct
   WHAT IT DOES: calls SwgPlayerStaticInitDestroy(1, 0xffff). */
void SwgPlayerStaticConstruct(void) {
    SwgPlayerStaticInitDestroy(1, 0xffff);
}

/* @implements 0x04d728 us SwgPlayerStaticDestroy
   WHAT IT DOES: calls SwgPlayerStaticInitDestroy(0, 0xffff). */
void SwgPlayerStaticDestroy(void) {
    SwgPlayerStaticInitDestroy(0, 0xffff);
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

/* @implements 0x04d780 us SwgCallbackAttach
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void SwgCallbackAttach(void *self, int v) {
    FLD(int, self, 4) = v;
}

/* @implements 0x04d788 us SwgRendererAttach
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void SwgRendererAttach(void *self, int v) {
    FLD(int, self, 4) = v;
}

/* @implements 0x04d790 us SwgSoundControllerAttach
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void SwgSoundControllerAttach(void *self, int v) {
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

/* @implements 0x04d7d0 us SwgVariableBaseUpdate
   WHAT IT DOES: empty body (an empty virtual function). */
void SwgVariableBaseUpdate(void *self) {
    (void)self;
}

/* @implements 0x04d7d8 us SwgVariableBaseDraw
   WHAT IT DOES: empty body (an empty virtual function). */
void SwgVariableBaseDraw(void *self) {
    (void)self;
}

/* @implements 0x04d7e0 us SwgVariableBaseOnEvent
   WHAT IT DOES: empty body (an empty virtual function). */
void SwgVariableBaseOnEvent(void *self) {
    (void)self;
}

/* @implements 0x04d7e8 us SwgVariableBaseRelease
   WHAT IT DOES: empty body (an empty virtual function). */
void SwgVariableBaseRelease(void *self) {
    (void)self;
}

/* @implements 0x04d7f0 us AnCSwgSubAnswerQuery
   WHAT IT DOES: returns 0. */
int AnCSwgSubAnswerQuery(void) {
    return 0;
}

/* @implements 0x04d7f8 us AnCSwgSubAnswerIndexedQuery
   WHAT IT DOES: returns 0. */
int AnCSwgSubAnswerIndexedQuery(void) {
    return 0;
}

/* @implements 0x04d800 us AnCSwgSubAnswerFloatQuery
   WHAT IT DOES: returns the float constant 0.0. */
float AnCSwgSubAnswerFloatQuery(void) {
    return 0.0f;
}

/* @implements 0x04d80c us AnCSwgSubDrawModel
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgSubDrawModel(void *self) {
    (void)self;
}

/* @implements 0x04d814 us AnCSwgSubEmptySlot8
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgSubEmptySlot8(void *self) {
    (void)self;
}

/* @implements 0x04d81c us AnCSwgSubDrawItem
   WHAT IT DOES: returns 1. */
int AnCSwgSubDrawItem(void) {
    return 1;
}

/* @implements 0x04d824 us AnCSwgSubHandleCommand
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgSubHandleCommand(void *self) {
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

/* @implements 0x04dbc4 us AnCSwgRendererEnterMode1
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRendererEnterMode1(void *self) {
    (void)self;
}

/* @implements 0x04dbcc us AnCSwgRendererLeaveMode1
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRendererLeaveMode1(void *self) {
    (void)self;
}

/* @implements 0x04dbd4 us AnCSwgRendererEnterMode2
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRendererEnterMode2(void *self) {
    (void)self;
}

/* @implements 0x04dbdc us AnCSwgRendererEnterMode0
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRendererEnterMode0(void *self) {
    (void)self;
}

/* @implements 0x04dbe4 us AnCSwgRendererDrawPlainShape
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRendererDrawPlainShape(void *self) {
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

/* @implements 0x04dc24 us AnCSwgRenderer2BeginDraw
   WHAT IT DOES: sets the word at offset 32 of the object to 0. */
void AnCSwgRenderer2BeginDraw(void *self) {
    FLD(int, self, 32) = 0;
}

/* @implements 0x04dc2c us AnCSwgRenderer2EnterMode1
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRenderer2EnterMode1(void *self) {
    (void)self;
}

/* @implements 0x04dc34 us AnCSwgRenderer2LeaveMode1
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRenderer2LeaveMode1(void *self) {
    (void)self;
}

/* @implements 0x04dc3c us AnCSwgRenderer2EnterMode2
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRenderer2EnterMode2(void *self) {
    (void)self;
}

/* @implements 0x04dc44 us AnCSwgRenderer2EnterMode0
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRenderer2EnterMode0(void *self) {
    (void)self;
}

/* @implements 0x04dc4c us AnCSwgRenderer2DrawPlainShape
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRenderer2DrawPlainShape(void *self) {
    (void)self;
}

/* @implements 0x04dc54 us AnCSwgRenderer2DrawText
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRenderer2DrawText(void *self) {
    (void)self;
}

/* @implements 0x04dc5c us AnCSwgRenderer2EndDraw
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgRenderer2EndDraw(void *self) {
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

/* @implements 0x04dc9c us AnCSwgSoundControllerGetPan
   WHAT IT DOES: returns 0. */
int AnCSwgSoundControllerGetPan(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04dca4 us AnCSwgSoundControllerSetPan
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgSoundControllerSetPan(void *self) {
    (void)self;
}

/* @implements 0x04dcac us AnCSwgSoundControllerGetVolume
   WHAT IT DOES: returns 0. */
int AnCSwgSoundControllerGetVolume(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04dcb4 us AnCSwgSoundControllerSetVolume
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgSoundControllerSetVolume(void *self) {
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

/* @implements 0x04dcf4 us AnCSwgCallBackOnLoad
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgCallBackOnLoad(void *self) {
    (void)self;
}

/* @implements 0x04dcfc us AnCSwgCallBackOnRestart
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgCallBackOnRestart(void *self) {
    (void)self;
}

/* @implements 0x04dd04 us AnCSwgCallBackBeginUpdate
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgCallBackBeginUpdate(void *self) {
    (void)self;
}

/* @implements 0x04dd0c us AnCSwgCallBackEndUpdate
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgCallBackEndUpdate(void *self) {
    (void)self;
}

/* @implements 0x04de00 us AnCSwgCallBackPassActionData
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgCallBackPassActionData(void *self) {
    (void)self;
}

/* @implements 0x04de08 us AnCSwgCallBackDrawButton
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgCallBackDrawButton(void *self) {
    (void)self;
}

/* @implements 0x04df90 us AnCSwgCallBackLoadMovie
   WHAT IT DOES: returns 0. */
int AnCSwgCallBackLoadMovie(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04df98 us AnCSwgCallBackUnloadMovie
   WHAT IT DOES: empty body (an empty virtual function). */
void AnCSwgCallBackUnloadMovie(void *self) {
    (void)self;
}

/* @implements 0x04e638 us SwgHeapFreeIfSet
   WHAT IT DOES: if the second argument is non-null, passes it to SwgHeapFree. */
void SwgHeapFreeIfSet(void *self, void *a1) {
    (void)self;
    if (a1) {
        SwgHeapFree(a1);
    }
}

/* @implements 0x04e65c us ItemSelectorRangeDestroy
   WHAT IT DOES: destroys a range [first,last) of 56-byte elements: for each, runs the (trivial)
   element destructor loop over its inner vector of 36-byte records (words +12..+16).
   HOW: nested loops; the inner one has an empty body but the compiler keeps it.
   WAITS: no
   entry: a0 = first, a1 = last; exit: none. */
void ItemSelectorRangeDestroy(char *a0, char *a1) {
    for (; a0 != a1; a0 += 56) {
        char *e = FLD(char *, a0, 16);
        char *p = FLD(char *, a0, 12);
        for (; p != e; p += 36) {
        }
    }
}

/* @implements 0x04e694 us MovieCommandListConstruct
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
void MovieCommandListConstruct(void *self) {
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

/* @implements 0x04ebf4 us SwgHeapAllocSized
   WHAT IT DOES: allocates a node for the pointer a1+4, stores that pointer in the node and
   returns the node address plus 4.
   Remaining difference: 10/15 words differ, first at +0x0; size 52 vs 60. */
char *SwgHeapAllocSized(void *a0, char *a1) {
    (void)a0;
    GuardE g;
    char *s0 = a1 + 4;
    char *v0 = (char *)SwgHeapAlloc(s0);
    *(char **)v0 = s0;
    return v0 + 4;
}

/* @implements 0x04eec0 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEED1Ev
   WHAT IT DOES: stores the vtable address AnCASContextVtable into the object, then calls the base
   destructor ASContextDestructAsBase (declared throw() so the guard needs no landing pad). */
extern "C" void f_05d6dc_nt(void *) throw() __asm__("ASContextDestructAsBase");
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

/* @implements 0x04f1cc us ASPropertyHandlerGetKind
   WHAT IT DOES: returns 13. */
int ASPropertyHandlerGetKind(void *self) {
    (void)self;
    return 13;
}

/* @implements 0x04f1d4 us ASPropertyHandlerGetTypeName
   WHAT IT DOES: returns the string "propertyhandler".
   Remaining difference: the code matches, but in the whole object file the literal is followed by
   another part's "sound..." string where retail has a zero word; the literals between 0x04ffc4
   and 0x05c698 are not written yet. */
const char *ASPropertyHandlerGetTypeName(void *self) {
    (void)self;
    return "propertyhandler";
}

/* @implements 0x04f228 us ASVariableGetClip
   WHAT IT DOES: returns 0. */
int ASVariableGetClip(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04f230 us ASPropertyHandlerGetContext
   WHAT IT DOES: returns the word at offset 40 of the object. */
int ASPropertyHandlerGetContext(void *self) {
    return FLD(int, self, 40);
}

/* @implements 0x04f238 us ASVariableGetPrototype
   WHAT IT DOES: returns the word at offset 4 of the object. */
int ASVariableGetPrototype(void *self) {
    return FLD(int, self, 4);
}

/* @implements 0x04f240 us ASVariableSetPrototype
   WHAT IT DOES: stores the second argument at offset 4 of the object. */
void ASVariableSetPrototype(void *self, int v) {
    FLD(int, self, 4) = v;
}

/* @implements 0x04f858 us ASSObjectDeleteMember
   WHAT IT DOES: calls ASMemberMapEraseKey on the object's sub-object at offset 8. */
void ASSObjectDeleteMember(char *self) {
    ASMemberMapEraseKey(self + 8);
}

/* @implements 0x04ff50 us ASVariableToBoolean
   WHAT IT DOES: returns 0. */
int ASVariableToBoolean(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04ff58 us ASVariableToInteger
   WHAT IT DOES: returns 0. */
int ASVariableToInteger(void *self) {
    (void)self;
    return 0;
}

/* @implements 0x04ff60 us ASVariableToNumber
   WHAT IT DOES: calls the virtual function in vtable slot 23 of the object and returns its
   int result converted to double. */
double ASVariableToNumber(void *self) {
    void **vt = *(void ***)self;
    int r = ((int (*)(void *))vt[23])(self);
    return (double)r;
}

/* @implements 0x04ff8c us ASVariableIncrement
   WHAT IT DOES: empty body (an empty virtual function). */
void ASVariableIncrement(void *self) {
    (void)self;
}

/* @implements 0x04ff94 us ASVariableDecrement
   WHAT IT DOES: empty body (an empty virtual function). */
void ASVariableDecrement(void *self) {
    (void)self;
}

/* @implements 0x04ff9c us ASVariableAdd
   WHAT IT DOES: empty body (an empty virtual function). */
void ASVariableAdd(void *self) {
    (void)self;
}

/* @implements 0x04ffa4 us ASVariableSubtract
   WHAT IT DOES: empty body (an empty virtual function). */
void ASVariableSubtract(void *self) {
    (void)self;
}

/* @implements 0x04ffac us ASVariableMultiply
   WHAT IT DOES: empty body (an empty virtual function). */
void ASVariableMultiply(void *self) {
    (void)self;
}

/* @implements 0x04ffb4 us ASVariableDivide
   WHAT IT DOES: empty body (an empty virtual function). */
void ASVariableDivide(void *self) {
    (void)self;
}

/* @implements 0x04ffbc us ASVariableModulo
   WHAT IT DOES: empty body (an empty virtual function). */
void ASVariableModulo(void *self) {
    (void)self;
}

/* @implements 0x04d1cc us SpriteGroupGetSize
   WHAT IT DOES: for entry a1 of the 172-byte entry array at +36 (when a1 does not exceed the count
   at +32), writes the difference of two float pairs into a2 and a3 when those pointers are
   non-null.
   HOW: the object pointer is reused as the entry pointer. The function is declared to return
   an int it never sets (it falls off the end), so the compiler keeps v0 live and leaves the
   branch delay slots unfilled, as retail does.
   WAITS: no
   entry: a0 = object, a1 = entry index, a2/a3 = optional float outputs; exit: v0 undefined. */
int SpriteGroupGetSize(char *p, int a1, float *a2, float *a3) {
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

/* @implements 0x04d68c us SwgPlayerStaticInitDestroy
   WHAT IT DOES: calls SwgTextDrawerConstruct on the global g_swgTextDrawer when a0 is 1 and a1 is 0xffff; calls SwgTextDrawerDestruct
   on it when a0 is 0 and a1 is 0xffff.
   Remaining difference: 2/31 words differ, first at +0x1c; size 124 vs 124. */
void SwgPlayerStaticInitDestroy(int a0, int a1) {
    if ((a1 == 0xffff) & (a0 == 1)) {
        SwgTextDrawerConstruct(g_swgTextDrawer);
    }
    if ((a1 == 0xffff) & (a0 == 0)) {
        SwgTextDrawerDestruct(g_swgTextDrawer);
    }
}

/* ---- the script values as the functions below see them: a counted handle, a member key, the map of an
   object's own members (+8) and the map of its built-in methods (+24) ---- */
void *swg04Alloc(unsigned) __asm__("SwgHeapAlloc");
void swg04Free(void *) __asm__("SwgHeapFree");
void swg04HandleReset(void *) __asm__("SwgHandleReset");
void swg04ObjectEnd(void *) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void swg04EraseHooks(void *, void *) __asm__("ASHookMapEraseSubtree");
extern char swg04PropertyHandlerVtable[] __asm__("ASPropertyHandlerVtable");
extern char swg04SwgHandlerVtable[] __asm__("AnCASContextSWGHandlerVtable");
struct swg04Allocator { ~swg04Allocator() {} };
struct swg04Variable;
struct swg04Object;
struct swg04Machine;
struct swg04Handle {
    swg04Variable *object;
    int *refs;
    swg04Handle(void *p) {
        swg04Allocator g;
        object = (swg04Variable *)p;
        refs = 0;
        if (p) { int *n = (int *)swg04Alloc(4); *n = 1; refs = n; }
    }
    swg04Handle(const swg04Handle &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    swg04Handle &operator=(const swg04Handle &o) {
        if (this != &o) { swg04HandleReset(this); object = o.object; refs = o.refs; if (refs) ++*refs; }
        return *this;
    }
    ~swg04Handle() { swg04HandleReset(this); }
    swg04Variable *operator->() const { return object; }
    swg04Variable *get() const { return object; }
    bool isNull() const { return object == 0; }
};
/* a member name: the movie's id for it, or (-1) an entry of the machine's own names */
struct swg04Key {
    swg04Machine *owner;
    int id;
    void *set;
    const void *name;
    inline __attribute__((always_inline)) bool equals(const swg04Key &o) const {
        if (id != -1 && o.id != -1) return id == o.id;
        if (id != -1) {
            if (o.id == -1) return false;
        }
        if (id == -1) {
            if (o.id != id) return false;
        }
        return name == o.name;
    }
};
bool swg04KeyLess(const swg04Key &a, const swg04Key &b) throw() __asm__("TaggedIteratorLess");
struct swg04KeyOrder { bool operator()(const swg04Key &a, const swg04Key &b) const { return swg04KeyLess(a, b); } };
struct swg04Machine { char pad0[152]; swg04Key keyProto; };
/* a built-in method: its name, its kind (2 = called with arguments) */
struct swg04HookName {
    const char *name;
    int kind;
    int w8[2];
    bool isCall() const { return kind == 2; }
};
struct swg04Variable {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual swg04Machine *machine();                                        /* 10 */
    virtual swg04Object *hookedPart();                                      /* 11 */
    virtual void setPrototype(swg04Object *o);                              /* 12 */
    virtual swg04Handle getMember(const swg04Key &key);                     /* 13 */
    virtual void setMember(const swg04Key &key, swg04Handle value);         /* 14 */
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19(); virtual void v20();
    virtual void v21(); virtual void v22(); virtual void v23(); virtual void v24(); virtual void v25(); virtual void v26();
    virtual void v27(); virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31(); virtual void v32();
    virtual void v33(); virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37(); virtual void v38();
    virtual void v39(); virtual void v40(); virtual void v41(); virtual void v42();
    virtual swg04Handle invoke(int how, const swg04HookName *hook);         /* 43 */
    virtual void v44();
    virtual int takeMember(swg04Object *of, const swg04Key &key, swg04Handle value);  /* 45 */
};
struct swg04TreeNode { int colour; swg04TreeNode *parent, *left, *right; };
void swg04NextNode(swg04TreeNode **node) __asm__("RbTreeIteratorIncrement");
struct swg04MemberNode : swg04TreeNode { swg04Key key; swg04Handle value; };
struct swg04HookNode : swg04TreeNode { swg04Key key; const swg04HookName *hook; };
struct swg04MemberPair {
    const swg04Key key;
    swg04Handle value;
    swg04MemberPair(const swg04Key &k, const swg04Handle &v) : key(k), value(v) {}
};
struct swg04MemberIter {
    swg04TreeNode *node;
    swg04MemberIter(swg04TreeNode *n) : node(n) {}
    swg04MemberIter(const swg04MemberIter &o) : node(o.node) {}
    swg04MemberNode *operator->() const { return (swg04MemberNode *)node; }
    bool operator==(const swg04MemberIter &o) const { return node == o.node; }
};
struct swg04MemberMap {
    int alloc;
    swg04TreeNode *header;
    int count;
    int compare;
    swg04MemberIter find(const swg04Key &k) throw() __asm__("ASMemberMapFind");
    swg04MemberIter lowerBound(const swg04Key &k) __asm__("ASMemberMapLowerBound");
    swg04MemberIter insertUnique(swg04MemberIter pos, const swg04MemberPair &v) __asm__("ASMemberMapInsertHint");
    swg04MemberIter insert(swg04MemberIter pos, const swg04MemberPair &v) { return insertUnique(pos, v); }
    swg04MemberIter end() { return swg04MemberIter(header); }
    swg04Handle &operator[](const swg04Key &k) {
        swg04MemberIter i = lowerBound(k);
        if (i == end() || swg04KeyOrder()(k, i->key)) i = insert(i, swg04MemberPair(k, swg04Handle(0)));
        return i->value;
    }
};
struct swg04HookIter {
    swg04TreeNode *node;
    swg04HookIter(swg04TreeNode *n) : node(n) {}
    swg04HookIter(const swg04HookIter &o) : node(o.node) {}
    swg04HookNode *operator->() const { return (swg04HookNode *)node; }
    bool operator==(const swg04HookIter &o) const { return node == o.node; }
};
struct swg04HookMap {
    int alloc;
    swg04TreeNode *header;
    int count;
    int compare;
    swg04HookIter find(const swg04Key &k) throw() __asm__("ASHookMapFind");
    swg04HookIter end() { return swg04HookIter(header); }
};
struct swg04Object : swg04Variable {
    swg04Variable *prototype;       /* +4 */
    swg04MemberMap members;         /* +8 */
};
struct swg04Hooked : swg04Object {
    swg04HookMap hooks;             /* +24 */
    void *owner;                    /* +40 */
    swg04Variable *caller;          /* +44 */
    int count;                      /* +48 */
    const swg04Handle *args;        /* +52 */
};
/* the two questions an object asks its prototype */
swg04Handle swg04PrototypeMember(swg04Object *self, const swg04Key &key) __asm__("ASVariableGetMember");
swg04Handle swg04PrototypeCall(swg04Object *self, const swg04Key &key, const void *args) __asm__("ASVariableCallMethod");

/* the handler of the game's own functions as its destructors see it: the object, its method map and the
   table of function names, a block with its size in the word before it */
static inline void swg04FreeSized(void *p) { swg04Allocator g; swg04Free((char *)p - 4); }
static inline void swg04FreeHeader(void *p) { swg04Free(p); }
struct swg04ObjectPart { void *vt; int w4[5]; ~swg04ObjectPart() { swg04ObjectEnd(this); } };
struct swg04HookStorage : swg04Allocator {
    int alloc;
    swg04TreeNode *header;
    int count;
    ~swg04HookStorage() { swg04FreeHeader(header); }
    void clear() {
        if (count) {
            swg04EraseHooks(this, header->parent);
            count = 0;
            header->left = header;
            header->parent = 0;
            header->right = header;
        }
    }
};
struct swg04PropertyHandler : swg04ObjectPart {
    swg04HookStorage hooks;         /* +24 */
    int w36[5];
    ~swg04PropertyHandler() { vt = swg04PropertyHandlerVtable; hooks.clear(); }
};
struct swg04SwgHandler : swg04PropertyHandler {
    char *names;                    /* +56 */
    void *host;                     /* +60 */
    ~swg04SwgHandler() { vt = swg04SwgHandlerVtable; if (names) swg04FreeSized(names); }
};

/* @implements 0x04d82c us SwgHeapSizeClass
   WHAT IT DOES: the free list that serves blocks of a size: the number of the highest bit set in the argument (0 for 0), or -1 when the player's heap keeps no list for so large a size.
   HOW: the binary search for the leading bit without branches: each step shifts by 8, 4 and 2 when the value is still small and adds the shift to n; the last two bits are read off with y & ~(y >> 1).
   WAITS: no
   entry: a0 = (size - 1) >> smallest shift; exit: v0 = class or -1 */
int SwgHeapSizeClass(unsigned x) {
    int n, m;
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
        m = 13 - n + (x & ~(x >> 1));
        if (m >= g_swgHeapClassCount) m = -1;
        r = m;
    }
    return r;
}

/* @implements 0x04e6d0 us ASMemberMapDestruct
   WHAT IT DOES: destroys a red-black tree: when the count at +8 is non-zero, erases the nodes below the header (ASMemberMapEraseSubtree) and resets the header to the empty state; then frees the header node (SwgHeapFree).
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
            ASMemberMapEraseSubtree(this, (char *)header->parent);
            header->left = header;
            header->parent = 0;
            header->right = header;
            count = 0;
        }
    }
};
void ASMemberMapDestruct(char *s) {
    ((Tree04e6d0 *)s)->~Tree04e6d0();
}

/* @implements 0x04e8d8 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev
   WHAT IT DOES: sets the vtable address ASSObjectVtable into the object, runs ASMemberMapDestruct on the sub-object at
   +8 and then the base destructor SwgVariableBase_base_dtor on the object. */
struct Base8c0 {
    int vt, x;
    ~Base8c0() { SwgVariableBase_base_dtor(this); }
};
struct Mem6d0 {
    ~Mem6d0() { ASMemberMapDestruct((char *)this); }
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

/* @implements 0x04e930 us ASMemberMapEraseSubtree
   WHAT IT DOES: walks a singly linked list of nodes starting at a1 (link at +8, child at +12): for each
   node recurses on its child, runs SwgHandleReset on the node's +32 sub-object and frees the node with
   SwgHeapFree. */
void ASMemberMapEraseSubtree(void *s2, char *s1) {
    if (s1) {
        do {
            ASMemberMapEraseSubtree(s2, FLD(char *, s1, 12));
            char *s0 = FLD(char *, s1, 8);
            SwgHandleReset(s1 + 32);
            SwgHeapFree(s1);
            s1 = s0;
        } while (s1);
    }
}

/* @implements 0x04e990 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD1Ev
   WHAT IT DOES: sets the vtable address ASSObjectVtable into the object, runs ASMemberMapDestruct on the sub-object at +8
   and then the base destructor SwgVariableBase_base_dtor on the object. */
void ASSObject_dtor(char *a0) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD1Ev");
void ASSObject_dtor(char *a0) {
    GuardE g;
    ((Der8d8 *)a0)->~Der8d8();
}

/* @implements 0x04e9e8 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD0Ev
   WHAT IT DOES: sets the vtable address ASSObjectVtable, runs ASMemberMapDestruct on the sub-object at +8, the base
   destructor SwgVariableBase_base_dtor on the object and then frees the object at -4 with SwgHeapFree.
   The free call may throw and only an empty-dtor local is live around it: its landing pad is
   the _Unwind_Resume call itself (retail's LSDA), which leaves that call's delay slot a nop. */
extern "C" void f_04e4b4_nt(void *) throw() __asm__("SwgHeapFree");
void ASSObject_deleting_dtor(char *a0) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD0Ev");
void ASSObject_deleting_dtor(char *a0) {
    ((Der8d8 *)a0)->~Der8d8();
    { GuardE g; SwgHeapFree(a0 - 4); }
}

/* @implements 0x04ea4c us ASHookMapConstruct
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
void ASHookMapConstruct(char *a0) {
    new (a0) TreeHdr04ea4c;
}

/* @implements 0x04ec30 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEED0Ev
   WHAT IT DOES: sets the vtable address AnCASContextVtable into the object, calls ASContextDestructAsBase on the object, then
   frees the object at -4 with SwgHeapFree.
   The free may throw with only an empty-dtor local live; its landing pad is the _Unwind_Resume
   call (retail's LSDA). */
extern "C" void f_04e4b4_nt(void *) throw() __asm__("SwgHeapFree");
void AnCASContext_deleting_dtor(char *a0) __asm__("_ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEED0Ev");
void AnCASContext_deleting_dtor(char *a0) {
    *(void **)a0 = AnCASContextVtable;
    ASContextDestructAsBase(a0);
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

/* @implements 0x04eda0 us HandleListClear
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
void HandleListClear(List04eda0 *l) {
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

/* @implements 0x04ee08 us SwgClipMapEraseSubtree
   WHAT IT DOES: recursively destroys a tree of nodes (child at +12, link at +8): for each node in the
   chain it recurses on the child, runs SwgHandleReset on the node's +36 sub-object and frees the node. */
void SwgClipMapEraseSubtree(char *s2, char *s1) {
    if (s1) {
        do {
            SwgClipMapEraseSubtree(s2, FLD(char *, s1, 12));
            char *s0 = FLD(char *, s1, 8);
            SwgHandleReset(s1 + 36);
            SwgHeapFree(s1);
            s1 = s0;
        } while (s1);
    }
}

/* @implements 0x04ee68 us ASHookMapEraseSubtree
   WHAT IT DOES: recursively destroys a chain of nodes (child at +12, link at +8): recurses on the child,
   then frees the node with SwgHeapFree. */
void ASHookMapEraseSubtree(char *s2, char *s1) {
    if (s1) {
        do {
            ASHookMapEraseSubtree(s2, FLD(char *, s1, 12));
            char *s0 = FLD(char *, s1, 8);
            SwgHeapFree(s1);
            s1 = s0;
        } while (s1);
    }
}

/* @implements 0x04f1e0 us ASSObjectClone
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
void *ASSObjectClone(void) {
    GuardE g;
    return new Obj04f1e0;
}

/* @implements 0x04f7ec us ASSObjectCallMethod
   WHAT IT DOES: calls a method of a script object that has none of its own: asks the prototype (ASVariableCallMethod) and returns its answer, an empty handle when it has none.
   HOW: each return builds the result and then releases the local handle; the empty handle comes from the constructor that would allocate a count for an object.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = key, a3 = arguments; exit: v0 = a0 */
swg04Handle ASSObjectCallMethod(swg04Object *self, const swg04Key &key, const void *args) {
    swg04Handle result = swg04PrototypeCall(self, key, args);
    if (!result.isNull()) return result;
    return swg04Handle(0);
}

/* a new counted string: all empty ones share one block, whose use count goes up with interrupts off */
struct swg04EmptyText {
    char *chars;
    swg04EmptyText() throw() {
        GuardE allocator;
        char *block = g_swgEmptyStringRep;
        int interrupts = sceKernelCpuSuspendIntr();
        volatile int *count = (volatile int *)(block + 8);
        int before = *count;
        (void)before;
        *count += 1;
        sceKernelCpuResumeIntr(interrupts);
        chars = block + 12;
    }
    swg04EmptyText(const swg04EmptyText &o);
    ~swg04EmptyText();
};

/* @implements 0x04fd68 us ASSObjectToString
   WHAT IT DOES: the text of a value that has none: returns an empty string.
   HOW: the string's throw() constructor is expanded into the result: it counts one more user of the shared empty block at g_swgEmptyStringRep and points at its characters, 12 bytes in.
   WAITS: no
   entry: a0 = result string; exit: v0 = a0 */
swg04EmptyText ASSObjectToString(void) { return swg04EmptyText(); }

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

extern const char kASAddMethod[];
extern const char kASSubtractMethod[];
extern const char kASMultiplyMethod[];
extern const char kASDivideMethod[];
extern const char kASModuloMethod[];
extern const char kASBitAndMethod[];
extern const char kASBitOrMethod[];
extern const char kASBitXorMethod[];
extern const char kASShiftLeftMethod[];
extern const char kASShiftRightMethod[];
extern const char kASShiftRightUnsignedMethod[];
extern const char kASIncrementMethod[];
extern const char kASDecrementMethod[];

void ASContextBinaryOperator(void *self, const char *name);
void ASContextUnaryOperator(void *self, const char *name);
void ASContextSendKeyEvent(void *self, void *arg, int flag);
void SwgHeapFree(void *p);
void *SwgHeapAlloc(void *p);
void MovieCommandListRemoveFor(void *obj, void *pair);
void MovieCommandListInsert(void *out, void *obj, int *a, void *b);
void ASPropertyHandlerAttach(void);
void HandleListErase(void *out, void *obj, int *a);
void HandleListInsert(void *out, void *obj, int *a, void *b);
void MovieCommandRangeDestroy(void *out, void *a, void *obj);
void MovieCommandListClear(void *obj);
void *SwgStringConstructChars(char *s, char *end, int len, int z);
unsigned int strlen(const char *s);

/* @implements 0x04ffc4 us ASVariableBitAnd
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void ASVariableBitAnd(void *p)
{
    (void)p;
}

/* @implements 0x04ffcc us ASVariableBitOr
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void ASVariableBitOr(void *p)
{
    (void)p;
}

/* @implements 0x04ffd4 us ASVariableBitXor
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void ASVariableBitXor(void *p)
{
    (void)p;
}

/* @implements 0x04ffdc us ASVariableShiftLeft
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void ASVariableShiftLeft(void *p)
{
    (void)p;
}

/* @implements 0x04ffe4 us ASVariableShiftRight
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void ASVariableShiftRight(void *p)
{
    (void)p;
}

/* @implements 0x04ffec us ASVariableShiftRightUnsigned
   WHAT IT DOES: Empty hook (returns at once); the object is not used. */
void ASVariableShiftRightUnsigned(void *p)
{
    (void)p;
}

/* @implements 0x04fff4 us ASSObjectEquals
   WHAT IT DOES: Returns 1 when the two words are equal, else 0. */
int ASSObjectEquals(int a, int b)
{
    return a == b;
}

/* @implements 0x050000 us ASVariableLessThan
   WHAT IT DOES: Returns zero; the object is not used. */
int ASVariableLessThan(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x050008 us ASVariableGreaterThan
   WHAT IT DOES: Returns zero; the object is not used. */
int ASVariableGreaterThan(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x050010 us AnCASContextSWGHandlerGetHooks
   WHAT IT DOES: Returns the word at +56 of the object (a field read). */
int AnCASContextSWGHandlerGetHooks(int *p)
{
    return *(int *)((char *)p + 56);
}

/* @implements 0x050718 us ASPropertyHandlerGetHooks
   WHAT IT DOES: Returns zero; the object is not used. */
int ASPropertyHandlerGetHooks(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x050738 us ASSObjectGetKind
   WHAT IT DOES: Returns the constant 8; the object is not used. */
int ASSObjectGetKind(void *p)
{
    (void)p;
    return 8;
}

/* @implements 0x05074c us ASVariableGetContext
   WHAT IT DOES: Returns zero; the object is not used. */
int ASVariableGetContext(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x05a3e0 us SwgMemoryGetReplayer
   WHAT IT DOES: Returns the address of the sub-object at offset 52 of the object. */
char *SwgMemoryGetReplayer(char *p)
{
    return p + 52;
}

/* Empty-bodied local whose destructor is inline: it makes the calls below sit in an
   EH region (the landing pad only resumes unwinding), as in retail. */
struct Guard4 {
    int w[4];
    ~Guard4() {}
};

/* @implements 0x050720 us ASPropertyHandlerInvoke
   WHAT IT DOES: Zeroes the two words of the object through a temporary and returns the object. */
struct Pair2 {
    int a, b;
};

void *ASPropertyHandlerInvoke(Pair2 *p)
{
    Pair2 t = {0, 0};
    *p = t;
    return p;
}

/* @implements 0x05a360 us SwgMemoryGetItemSelector
   WHAT IT DOES: Returns the element at index i of the array held at +32 of the object
   (elements are 56 bytes). */
char *SwgMemoryGetItemSelector(char *p, int i)
{
    return *(char **)(p + 32) + i * 56;
}

/* @implements 0x0502a0 us AnCASContextSWGHandlerAttach
   WHAT IT DOES: Calls ASPropertyHandlerAttach with no arguments. */
void AnCASContextSWGHandlerAttach(void)
{
    ASPropertyHandlerAttach();
}

/* @implements 0x059188 us ASContextKeyDown
   WHAT IT DOES: Calls ASContextSendKeyEvent with the object and argument, flag 1. */
void ASContextKeyDown(void *p, void *arg)
{
    ASContextSendKeyEvent(p, arg, 1);
}

/* @implements 0x0591a4 us ASContextKeyUp
   WHAT IT DOES: Calls ASContextSendKeyEvent with the object and argument, flag 0. */
void ASContextKeyUp(void *p, void *arg)
{
    ASContextSendKeyEvent(p, arg, 0);
}

/* @implements 0x0541f8 us ASContextAdd2
   WHAT IT DOES: Passes the name string kASAddMethod to ASContextBinaryOperator for this object. */
void ASContextAdd2(void *p)
{
    ASContextBinaryOperator(p, kASAddMethod);
}

/* @implements 0x054218 us ASContextSubtract
   WHAT IT DOES: Passes the name string kASSubtractMethod to ASContextBinaryOperator for this object. */
void ASContextSubtract(void *p)
{
    ASContextBinaryOperator(p, kASSubtractMethod);
}

/* @implements 0x054238 us ASContextMultiply
   WHAT IT DOES: Passes the name string kASMultiplyMethod to ASContextBinaryOperator for this object. */
void ASContextMultiply(void *p)
{
    ASContextBinaryOperator(p, kASMultiplyMethod);
}

/* @implements 0x054258 us ASContextDivide
   WHAT IT DOES: Passes the name string kASDivideMethod to ASContextBinaryOperator for this object. */
void ASContextDivide(void *p)
{
    ASContextBinaryOperator(p, kASDivideMethod);
}

/* @implements 0x054278 us ASContextModulo
   WHAT IT DOES: Passes the name string kASModuloMethod to ASContextBinaryOperator for this object. */
void ASContextModulo(void *p)
{
    ASContextBinaryOperator(p, kASModuloMethod);
}

/* @implements 0x054298 us ASContextBitAnd
   WHAT IT DOES: Passes the name string kASBitAndMethod to ASContextBinaryOperator for this object. */
void ASContextBitAnd(void *p)
{
    ASContextBinaryOperator(p, kASBitAndMethod);
}

/* @implements 0x0542b8 us ASContextBitOr
   WHAT IT DOES: Passes the name string kASBitOrMethod to ASContextBinaryOperator for this object. */
void ASContextBitOr(void *p)
{
    ASContextBinaryOperator(p, kASBitOrMethod);
}

/* @implements 0x0542d8 us ASContextBitXor
   WHAT IT DOES: Passes the name string kASBitXorMethod to ASContextBinaryOperator for this object. */
void ASContextBitXor(void *p)
{
    ASContextBinaryOperator(p, kASBitXorMethod);
}

/* @implements 0x0542f8 us ASContextBitLShift
   WHAT IT DOES: Passes the name string kASShiftLeftMethod to ASContextBinaryOperator for this object. */
void ASContextBitLShift(void *p)
{
    ASContextBinaryOperator(p, kASShiftLeftMethod);
}

/* @implements 0x054318 us ASContextBitRShift
   WHAT IT DOES: Passes the name string kASShiftRightMethod to ASContextBinaryOperator for this object. */
void ASContextBitRShift(void *p)
{
    ASContextBinaryOperator(p, kASShiftRightMethod);
}

/* @implements 0x054338 us ASContextBitURShift
   WHAT IT DOES: Passes the name string kASShiftRightUnsignedMethod to ASContextBinaryOperator for this object. */
void ASContextBitURShift(void *p)
{
    ASContextBinaryOperator(p, kASShiftRightUnsignedMethod);
}

/* @implements 0x05504c us ASContextIncrement
   WHAT IT DOES: Passes the name string kASIncrementMethod to ASContextUnaryOperator for this object. */
void ASContextIncrement(void *p)
{
    ASContextUnaryOperator(p, kASIncrementMethod);
}

/* @implements 0x05506c us ASContextDecrement
   WHAT IT DOES: Passes the name string kASDecrementMethod to ASContextUnaryOperator for this object. */
void ASContextDecrement(void *p)
{
    ASContextUnaryOperator(p, kASDecrementMethod);
}

/* @implements 0x059cb0 us SwgMemoryFree
   WHAT IT DOES: Calls SwgHeapFree with the pointer 4 bytes below the argument. */
void SwgMemoryFree(void *p, char *q)
{
    Guard4 g;
    (void)p;
    SwgHeapFree(q - 4);
}

/* @implements 0x05a3b0 us SwgMemoryRemoveCommands
   WHAT IT DOES: Packs the object and its argument into a two-word temporary and passes
   the temporary to MovieCommandListRemoveFor with the sub-object at +44. */
void SwgMemoryRemoveCommands(void *p, void *q)
{
    void *tmp[2];
    tmp[0] = p;
    tmp[1] = q;
    MovieCommandListRemoveFor((char *)p + 44, tmp);
}

/* @implements 0x052f4c us ASContextPop
   WHAT IT DOES: Passes the sub-object at +328 and the value chain +328 -> +4 -> +4 to
   HandleListErase, with the output buffer at sp+16.
   */
void ASContextPop(char *p)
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

/* @implements 0x05a378 us SwgMemorySubmitCommand
   WHAT IT DOES: Passes the sub-object at +44, its word at +4 and the argument (by
   address) to MovieCommandListInsert with a 16-byte output buffer.
   The argument is a pointer: as an int its spill to sp+32 shares the int buffer's alias
   set and sched2 orders it after the addiu of a3. */
void SwgMemorySubmitCommand(char *p, char *arg)
{
    char *q = p + 44;
    int out[4];
    int v[4];
    v[0] = *(int *)(q + 4);
    MovieCommandListInsert(out, q, v, &arg);
}

/* @implements 0x059c74 us SwgMemoryAlloc
   WHAT IT DOES: Calls SwgHeapAlloc to allocate a block, stores the pointer 4 bytes past the
   argument at its start, and returns the block advanced by 4. */
void *SwgMemoryAlloc(void *p, char *q)
{
    Guard4 g;
    char *s = q + 4;
    char **r = (char **)SwgHeapAlloc(s);
    *r = s;
    (void)p;
    return (char *)r + 4;
}

/* @implements 0x052b14 us ASContextPushRegister
   WHAT IT DOES: Passes the output buffer, obj+328, the word at obj+328+4 and the
   sub-object at obj+296+index*8 to HandleListInsert.    Remaining difference: argument setup order: retail sets a2 (sp+16) before a0 (sp); ours the reverse (2 of 16 words differ, first at +0x24).
   */
void ASContextPushRegister(char *p, int idx)
{
    char *q = p + 328;
    int L1[4];
    int L2[4];
    L2[0] = *(int *)(q + 4);
    HandleListInsert(L1, q, L2, p + 296 + idx * 8);
}

/* @implements 0x052dbc us ASContextPushDuplicate
   WHAT IT DOES: Passes the chain obj+328 -> +4 -> +4 value and its advanced pointer to
   HandleListInsert.    Remaining difference: store/load order: retail loads the inner word before storing the outer one to sp+16; ours stores first (2 of 16 words differ, first at +0x20).
   */
void ASContextPushDuplicate(char *p)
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

/* @implements 0x059848 us SwgMemoryClearCommands
   WHAT IT DOES: reads the iterator at +4 of the sub-object at +44 and the value it points at, passes
   the value block and the iterator to MovieCommandRangeDestroy together with the object, then calls MovieCommandListClear on
   the sub-object at +44.
   HOW: the iterator is address-taken (stack slot at sp+16), the value block at sp+0.
   WAITS: no
   entry: a0 = object; exit: none. */
void SwgMemoryClearCommands(char *p)
{
    char *s0 = p + 44;
    int out[4];
    int *it;
    it = *(int **)(s0 + 4);
    out[0] = *it;
    MovieCommandRangeDestroy(out, &it, p);
    MovieCommandListClear(s0);
}

/* @implements 0x05a30c us SwgMemoryGetButtonController
   WHAT IT DOES: returns the element at index idx (44-byte records) of the vector at +12 of the object, or null when idx is negative or not below the element count.
   HOW: bounds test through the vector's inline size() (pointer difference of 44-byte records: the multiply by the inverse of 11); the address of the vector is taken after the null result is set, so the interblock scheduler's hoisted addiu lands behind the zero move; the element address reads the first pointer through the object.
   WAITS: no
   entry: a0 = object, a1 = index; exit: v0 = element or 0 */
struct SwgE44 { char b[44]; };
struct SwgVec44 {
    int alloc;
    SwgE44 *first;
    SwgE44 *last;
    int size() { return last - first; }
};
struct SwgHold44 {
    int vtable, w4, w8;
    SwgVec44 v;
};
extern "C" SwgE44 *SwgMemoryGetButtonController(SwgHold44 *p, int idx)
{
    SwgE44 *r = 0;
    SwgVec44 *v = &p->v;
    if (idx >= 0 && idx < v->size()) {
        r = p->v.first + idx;
    }
    return r;
}

/* @implements 0x05a3e8 us SwgStringFromChars
   WHAT IT DOES: Calls SwgStringConstructChars with the string and its end (strlen, or -1 for a null
   string), the length argument and 0, and stores the result in the first word of out. */
void SwgStringFromChars(void *out, char *s, int len)
{
    char *end = (char *)-1;
    if (s)
        end = s + strlen(s);
    *(void **)out = SwgStringConstructChars(s, end, len, 0);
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
extern char kASTypeNameSound[];

void SwgHandleReset(void *);
void SwgHeapFree(void *);
extern "C" void *memset(void *, int, unsigned int);
void *SwgHeapAlloc(unsigned);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgStringRelease(void *);
void SwgStringMutate(void *);

/* @implements 0x05fad4 us ASMovieClipGetClip
   WHAT IT DOES: Returns the word at +24 of the object (a field read). */
int ASMovieClipGetClip(int *p)
{
    return p[6];
}

/* @implements 0x0602b8 us ASStackPosValueEquals
   WHAT IT DOES: Returns zero; the object is not used. */
int ASStackPosValueEquals(void *p)
{
    (void)p;
    return 0;
}

/* @implements 0x0604d4 us ASVariableDeleteMember
   WHAT IT DOES: Empty function. */
void ASVariableDeleteMember(void *p)
{
    (void)p;
}

/* @implements 0x0622a8 us ASSoundObjectGetKind
   WHAT IT DOES: Returns the constant 11. */
int ASSoundObjectGetKind(void *p)
{
    (void)p;
    return 11;
}

/* Named by its retail address: the file's own string pool does not hold retail's neighbours. */
extern char kASTypeNameSound[]; /* "sound" */

/* @implements 0x0622b0 us ASSoundObjectGetTypeName
   WHAT IT DOES: Returns the name string "sound". */
const char *ASSoundObjectGetTypeName(void *p)
{
    (void)p;
    return kASTypeNameSound;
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

/* @implements 0x062408 us SwgMovieMemoryGetController
   WHAT IT DOES: Reads element i of the int array held at +20 of the object. */
int SwgMovieMemoryGetController(int *p, int i)
{
    int *a = (int *)p[5];
    return a[i];
}

/* @implements 0x06241c us SwgMovieMemoryGetPreviousController
   WHAT IT DOES: Reads element i of the int array held at +24 of the object. */
int SwgMovieMemoryGetPreviousController(int *p, int i)
{
    int *a = (int *)p[6];
    return a[i];
}

/* @implements 0x062430 us SwgMovieMemorySetController
   WHAT IT DOES: Writes v into element i of the int array held at +20 of the object. */
void SwgMovieMemorySetController(int *p, int i, int v)
{
    int *a = (int *)p[5];
    a[i] = v;
}

/* @implements 0x05daec us SwgHandleDestruct
   WHAT IT DOES: Calls SwgHandleReset on the object. */
void SwgHandleDestruct(void *p)
{
    SwgHandleReset(p);
}

/* @implements 0x05db68 us SwgClipEntryDestruct
   WHAT IT DOES: Calls SwgHandleReset on the sub-object at +16 of the object. */
void SwgClipEntryDestruct(char *p)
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

/* @implements 0x05dc90 us SwgHandleCopy
   WHAT IT DOES: Copies the two-word link of a list node and, when the node is not empty,
   bumps the count word of the node it now points at. */
void SwgHandleCopy(int *p, int *q)
{
    int v2 = q[0];
    int v3 = q[1];
    p[1] = v3;
    p[0] = v2;
    if (v3)
        ((int *)v3)[0]++;
}

/* @implements 0x062444 us SwgMovieMemoryCreateMovie
   WHAT IT DOES: Calls virtual slot 5 (+20) of the object held in the sub-object at +4. */
void SwgMovieMemoryCreateMovie(int *p, int a1, int a2, int a3, int a4, unsigned char a5)
{
    int *s = (int *)p[1];
    void (*fn)(int *, int, int, int, int, unsigned char) =
        (void (*)(int *, int, int, int, int, unsigned char))((int **)s)[0][5];
    fn(s, a1, a2, a3, a4, a5);
}

/* @implements 0x05f4a0 us SwgClipVectorDestruct
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgDM { ~SwgDM() {} };
struct SwgD5f4a0 {
    int a;
    void *b;
    SwgDM m;
    ~SwgD5f4a0() { if (!b) return; SwgHeapFree(b); }
};
void SwgClipVectorDestruct(int *p)
{
    ((SwgD5f4a0 *)p)->~SwgD5f4a0();
}

/* @implements 0x0604dc us WordVectorDestruct
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgD0604dc {
    int a;
    void *b;
    SwgDM m;
    ~SwgD0604dc() { if (!b) return; SwgHeapFree(b); }
};
void WordVectorDestruct(int *p)
{
    ((SwgD0604dc *)p)->~SwgD0604dc();
}

/* @implements 0x06050c us WordVectorDestructUnwind
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgD06050c {
    int a;
    void *b;
    SwgDM m;
    ~SwgD06050c() { if (!b) return; SwgHeapFree(b); }
};
void WordVectorDestructUnwind(int *p)
{
    ((SwgD06050c *)p)->~SwgD06050c();
}

/* @implements 0x060670 us HandleVectorDestruct
   WHAT IT DOES: Releases the object at +4 through SwgHeapFree when that pointer is non-null. */
struct SwgD060670 {
    int a;
    void *b;
    SwgDM m;
    ~SwgD060670() { if (!b) return; SwgHeapFree(b); }
};
void HandleVectorDestruct(int *p)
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

/* @implements 0x0623d0 us SwgMovieMemorySwapControllers
   WHAT IT DOES: Swaps the buffer pointers at +20 and +24 of the object and zeroes the buffer
   at +24 (word count at +8, four bytes each). */
void *SwgMovieMemorySwapControllers(int *p)
{
    int *buf = (int *)p[6];
    int old = p[5];
    p[5] = (int)buf;
    p[6] = old;
    return memset(buf, 0, p[2] << 2);
}

/* @implements 0x0618ec us SwgClipRangeFillNew
   WHAT IT DOES: Copies n words from the source to the destination and returns the end of the
   destination. */
int *SwgClipRangeFillNew(int *d, int n, int *s)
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

/* @implements 0x0606a0 us HandleRangeDestroy
   WHAT IT DOES: Calls SwgHandleReset on each 8-byte element from first up to last. */
void HandleRangeDestroy(char *first, char *last)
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

/* @implements 0x05f1f4 us SwgClipMapLowerBound
   WHAT IT DOES: map lower_bound: finds the first tree node whose unsigned key at +16 is not
   less than the given key, starting from the root under the header (header = word +4 of the
   map, root = header's +4); stores the node (the header when none) into the result iterator
   and returns it.
   HOW: the library loop; the comparison is a bool-returning functor kept in a local, then
   tested negated, which gives retail's arm layout (the "not less" arm falls through).
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
LbIter SwgClipMapLowerBound(LbMap *map, const unsigned *key) {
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

/* @implements 0x05f954 us ASLevelMapLowerBound
   WHAT IT DOES: map lower_bound: finds the first tree node whose unsigned key at +16 is not
   less than the given key, starting from the root under the header (header = word +4 of the
   map, root = header's +4); stores the node (the header when none) into the result iterator
   and returns it. Identical bytes to SwgClipMapLowerBound (a second instantiation).
   HOW: the library loop; the comparison is a bool-returning functor kept in a local, then
   tested negated, which gives retail's arm layout (the "not less" arm falls through).
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
LbIter ASLevelMapLowerBound(LbMap *map, const unsigned *key) {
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

/* @implements 0x05f524 us SwgClipEntryConstruct
   WHAT IT DOES: Copies a six-word record from the source into the destination, taking the fifth and sixth words from the second argument, and bumps the count word of that last pointer when it is non-null.
   HOW: named fields (not arrays) with pointer-typed last two fields, so the loads are not ordered behind the stores and all six load first; the source's last use is the w3 load and the second argument's last use is the count load, so sched1 issues those first among their groups (REG_DEAD weight).
   WAITS: no
   entry: a0 = destination, a1 = source record, a2 = second record; exit: none */
struct Rec05f524 { int w0, w1, w2, w3; void *w4; int *cnt; };
struct Tail05f524 { void *w0; int *cnt; };
void SwgClipEntryConstruct(Rec05f524 *d, Rec05f524 *s, Tail05f524 *t)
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

/* @implements 0x05c790 us MovieCommandListErase
   WHAT IT DOES: Links the node found at the pointer in the third argument into the list whose
   head is the node's first word, stores the result in the return slot and calls SwgHeapFree on
   that node. */
int *MovieCommandListErase(int *p, int a1, int **a2)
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

/* @implements 0x061c38 us HandleRangeCopyNew
   WHAT IT DOES: Copies the nodes of a range into a destination array, bumping the count of
   each copied node's shared pointer, and returns the end of the destination.
   The shared pointer is read as an int* (its own alias set), so sched1 may hoist that load
   above the int store of the first word, while the stores keep their order. */
int *HandleRangeCopyNew(int *f, int *l, int *d)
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

/* @implements 0x06246c us SwgMovieMemoryDestroyMovie
   WHAT IT DOES: Calls virtual slot 6 of the object held in the sub-object at +4. */
void SwgMovieMemoryDestroyMovie(int *p)
{
    int *s = (int *)p[1];
    void (*fn)(int *) = (void (*)(int *))((int **)s)[0][6];
    fn(s);
}

/* @implements 0x062494 us SwgMovieMemoryGetButton
   WHAT IT DOES: Calls virtual slot 7 of the object held in the sub-object at +4. */
void SwgMovieMemoryGetButton(int *p)
{
    int *s = (int *)p[1];
    void (*fn)(int *) = (void (*)(int *))((int **)s)[0][7];
    fn(s);
}

/* @implements 0x0624bc us SwgMovieMemoryGetScript
   WHAT IT DOES: Calls virtual slot 12 of the object held in the sub-object at +4. */
void SwgMovieMemoryGetScript(int *p)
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

/* Node of the library's red-black tree. */
struct Lnk {
    Lnk *color;
    Lnk *parent;
    Lnk *left;
    Lnk *right;
};

struct Tmp16 {
    int w[4];
    ~Tmp16() {}
};

#define DBL(o, off) (*(double *)((char *)(o) + (off)))

extern "C" {

extern char kASTypeNameArray[];
extern char kASTypeNameStackPos[];
extern char kASTypeNameUndefined[];
extern char kASTypeNameFunction[];
extern char kASTypeNameBoolean[];
extern char kASTypeNameMovieClip[];
extern char kASTypeNameNumber[];
extern char kASTypeNameString[];
extern char kASTypeNameNull[];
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

/* @implements 0x062504 us SwgMovieMemoryGetQueuedScriptCount
   WHAT IT DOES: Returns the word at +32 of the object (the element count of its array). */
int SwgMovieMemoryGetQueuedScriptCount(void *o)
{
    return W(o, 32);
}

/* @implements 0x062520 us SwgMovieMemoryClearQueuedScripts
   WHAT IT DOES: Clears the word at +32. */
void SwgMovieMemoryClearQueuedScripts(void *o)
{
    W(o, 32) = 0;
}

/* @implements 0x062638 us ASArrayGetKind
   WHAT IT DOES: Virtual type tag returning 9. */
int ASArrayGetKind(void *o)
{
    return 9;
}

/* @implements 0x062fd0 us ASStackPosValueGetKind
   WHAT IT DOES: Virtual type tag returning 1. */
int ASStackPosValueGetKind(void *o)
{
    return 1;
}

/* @implements 0x063024 us ASVariableCopyMembers
   WHAT IT DOES: Empty virtual function. */
void ASVariableCopyMembers(void *o)
{
}

/* @implements 0x063120 us ASFunctionGetKind
   WHAT IT DOES: Virtual type tag returning 12. */
int ASFunctionGetKind(void *o)
{
    return 12;
}

/* @implements 0x063194 us ASBooleanGetKind
   WHAT IT DOES: Virtual type tag returning 4. */
int ASBooleanGetKind(void *o)
{
    return 4;
}

/* @implements 0x063238 us ASBooleanToBoolean
   WHAT IT DOES: Returns the byte flag at +8. */
int ASBooleanToBoolean(void *o)
{
    return B(o, 8);
}

/* @implements 0x063240 us ASBooleanToInteger
   WHAT IT DOES: Returns the byte flag at +8 (the same as its neighbour). */
int ASBooleanToInteger(void *o)
{
    return B(o, 8);
}

/* @implements 0x0634a0 us ASUndefinedGetKind
   WHAT IT DOES: Virtual type tag returning 3. */
int ASUndefinedGetKind(void *o)
{
    return 3;
}

/* @implements 0x06351c us ASUndefinedToInteger
   WHAT IT DOES: Virtual function returning 0. */
int ASUndefinedToInteger(void *o)
{
    return 0;
}

/* @implements 0x0638e4 us ASMovieClipGetKind
   WHAT IT DOES: Virtual type tag returning 10. */
int ASMovieClipGetKind(void *o)
{
    return 10;
}

/* @implements 0x063958 us ASFloatGetKind
   WHAT IT DOES: Virtual type tag returning 6. */
int ASFloatGetKind(void *o)
{
    return 6;
}

/* @implements 0x063e14 us ASIntegerGetKind
   WHAT IT DOES: Virtual type tag returning 5. */
int ASIntegerGetKind(void *o)
{
    return 5;
}

/* @implements 0x063ec4 us ASIntegerToInteger
   WHAT IT DOES: Returns the word at +8 (the integer value). */
int ASIntegerToInteger(void *o)
{
    return W(o, 8);
}

/* @implements 0x0642ac us ASStringGetKind
   WHAT IT DOES: Virtual type tag returning 7. */
int ASStringGetKind(void *o)
{
    return 7;
}

/* @implements 0x064b90 us ASNullGetKind
   WHAT IT DOES: Virtual type tag returning 2. */
int ASNullGetKind(void *o)
{
    return 2;
}

/* @implements 0x064c0c us ASNullToInteger
   WHAT IT DOES: Virtual function returning 0. */
int ASNullToInteger(void *o)
{
    return 0;
}

/* @implements 0x062640 us ASArrayGetTypeName
   WHAT IT DOES: Returns the type-name string "array". */
const char *ASArrayGetTypeName(void *o)
{
    return kASTypeNameArray;
}

/* @implements 0x062fd8 us ASStackPosValueGetTypeName
   WHAT IT DOES: Returns the type-name string "stackpos". */
const char *ASStackPosValueGetTypeName(void *o)
{
    return kASTypeNameStackPos;
}

/* @implements 0x063128 us ASFunctionGetTypeName
   WHAT IT DOES: Returns the type-name string "function". */
const char *ASFunctionGetTypeName(void *o)
{
    return kASTypeNameFunction;
}

/* @implements 0x06319c us ASBooleanGetTypeName
   WHAT IT DOES: Returns the type-name string "boolean". */
const char *ASBooleanGetTypeName(void *o)
{
    return kASTypeNameBoolean;
}

/* @implements 0x0634a8 us ASUndefinedGetTypeName
   WHAT IT DOES: Returns the type-name string "undefined". */
const char *ASUndefinedGetTypeName(void *o)
{
    return kASTypeNameUndefined;
}

/* @implements 0x0638ec us ASMovieClipGetTypeName
   WHAT IT DOES: Returns the type-name string "movieclip". */
const char *ASMovieClipGetTypeName(void *o)
{
    return kASTypeNameMovieClip;
}

/* @implements 0x063960 us ASFloatGetTypeName
   WHAT IT DOES: Returns the type-name string "number". */
const char *ASFloatGetTypeName(void *o)
{
    return kASTypeNameNumber;
}

/* @implements 0x063e1c us ASIntegerGetTypeName
   WHAT IT DOES: Returns the type-name string "number" (the same as ASFloatGetTypeName). */
const char *ASIntegerGetTypeName(void *o)
{
    return kASTypeNameNumber;
}

/* @implements 0x0642b4 us ASStringGetTypeName
   WHAT IT DOES: Returns the type-name string "string". */
const char *ASStringGetTypeName(void *o)
{
    return kASTypeNameString;
}

/* @implements 0x064b98 us ASNullGetTypeName
   WHAT IT DOES: Returns the type-name string "null". */
const char *ASNullGetTypeName(void *o)
{
    return kASTypeNameNull;
}

/* @implements 0x063a68 us ASFloatToNumber
   WHAT IT DOES: Returns the 64-bit value stored at +8 (two words, +8 and +12). */
long long ASFloatToNumber(void *o)
{
    return *(long long *)((char *)o + 8);
}

/* @implements 0x063eb8 us ASIntegerToBoolean
   WHAT IT DOES: Returns whether the integer at +8 is nonzero. */
int ASIntegerToBoolean(void *o)
{
    return W(o, 8) != 0;
}

/* @implements 0x063ecc us ASIntegerIncrement
   WHAT IT DOES: Increments the integer at +8. */
void ASIntegerIncrement(void *o)
{
    W(o, 8)++;
}

/* @implements 0x063edc us ASIntegerDecrement
   WHAT IT DOES: Decrements the integer at +8. */
void ASIntegerDecrement(void *o)
{
    W(o, 8)--;
}

/* @implements 0x06250c us SwgMovieMemoryGetQueuedScript
   WHAT IT DOES: Returns element i of the pointer array at +28. */
int SwgMovieMemoryGetQueuedScript(void *o, int i)
{
    return ((int *)W(o, 28))[i];
}

/* @implements 0x0624e4 us SwgMovieMemoryQueueScript
   WHAT IT DOES: Appends a word to the pointer array at +28 and bumps the count at +32. */
void SwgMovieMemoryQueueScript(void *o, void *v)
{
    int n = W(o, 32);
    ((void **)W(o, 28))[n] = v;
    W(o, 32) = n + 1;
}

/* @implements 0x063a48 us ASFloatToInteger
   WHAT IT DOES: Passes the 64-bit value at +8 to __fixdfsi. */
void ASFloatToInteger(void *o)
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

/* @implements 0x0634b4 us ASUndefinedClone
   WHAT IT DOES: Allocates an 8-byte Undefined object, sets its vtable and clears its second word. */
void *ASUndefinedClone(void)
{
    void *p = SwgObjectNew(8);
    *(void **)p = ASUndefinedVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x064ba4 us ASNullClone
   WHAT IT DOES: Allocates an 8-byte Null object, sets its vtable and clears its second word. */
void *ASNullClone(void)
{
    void *p = SwgObjectNew(8);
    *(void **)p = ASNullVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x062fe4 us ASStackPosValueClone
   WHAT IT DOES: Allocates a 12-byte StackPosValue, copies the word at +8 of the source and clears +4. */
extern "C" void *f_05db08_nt(unsigned) throw() __asm__("SwgObjectNew");
struct G62fe4 { ~G62fe4() {} };
void *ASStackPosValueClone(void *o)
{
    G62fe4 g;
    void *p = f_05db08_nt(12);
    W(p, 8) = W(o, 8);
    *(void **)p = ASStackPosValueVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x0631a8 us ASBooleanClone
   WHAT IT DOES: Allocates a 12-byte Boolean, copies the flag byte at +8 of the source and clears +4. */
void *ASBooleanClone(void *o)
{
    void *p = SwgObjectNew(12);
    B(p, 8) = B(o, 8);
    *(void **)p = ASBooleanVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x063320 us ASBooleanBitXor
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the nonzero test of its XOR with the result. */
void ASBooleanBitXor(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (B(o, 8) ^ r) != 0;
}

/* @implements 0x063360 us ASBooleanEquals
   WHAT IT DOES: Virtual call on the argument (slot 22); returns whether the flag at +8 equals its result. */
int ASBooleanEquals(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[22](a);
    return B(o, 8) == r;
}

/* @implements 0x063a08 us ASFloatToBoolean
   WHAT IT DOES: Passes the 64-bit value at +8 and zero to __nedf2 and returns whether it is nonzero. */
int ASFloatToBoolean(void *o)
{
    int res = 0;
    if (__nedf2(*(long long *)((char *)o + 8), 0))
        res = 1;
    return res;
}

/* @implements 0x063e28 us ASIntegerClone
   WHAT IT DOES: Allocates a 12-byte Integer, copies the word at +8 of the source and clears +4. */
void *ASIntegerClone(void *o)
{
    void *p = SwgObjectNew(12);
    W(p, 8) = W(o, 8);
    *(void **)p = ASIntegerVtable;
    W(p, 4) = 0;
    return p;
}

/* @implements 0x063f64 us ASIntegerMultiply
   WHAT IT DOES: Virtual call on the argument (slot 23); multiplies the integer at +8 by the result. */
void ASIntegerMultiply(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) * r;
}

/* @implements 0x0641f8 us ASIntegerEquals
   WHAT IT DOES: Virtual call on the argument (slot 23); returns whether the integer at +8 equals its result. */
int ASIntegerEquals(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    return W(o, 8) == r;
}

/* @implements 0x064274 us ASIntegerGreaterThan
   WHAT IT DOES: Virtual call on the argument (slot 23); returns whether its result is less than the integer at +8. */
int ASIntegerGreaterThan(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    return r < W(o, 8);
}

/* @implements 0x063eec us ASIntegerAdd
   WHAT IT DOES: Virtual call on the argument (slot 23); adds its result to the integer at +8. */
void ASIntegerAdd(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) + r;
}

/* @implements 0x063f28 us ASIntegerSubtract
   WHAT IT DOES: Virtual call on the argument (slot 23); subtracts its result from the integer at +8. */
void ASIntegerSubtract(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) - r;
}

/* @implements 0x06405c us ASIntegerBitAnd
   WHAT IT DOES: Virtual call on the argument (slot 23); ANDs the integer at +8 with its result. */
void ASIntegerBitAnd(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) & r;
}

/* @implements 0x064098 us ASIntegerBitOr
   WHAT IT DOES: Virtual call on the argument (slot 23); ORs the integer at +8 with its result. */
void ASIntegerBitOr(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) | r;
}

/* @implements 0x0640d4 us ASIntegerBitXor
   WHAT IT DOES: Virtual call on the argument (slot 23); XORs the integer at +8 with its result. */
void ASIntegerBitXor(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) ^ r;
}

/* @implements 0x064110 us ASIntegerShiftLeft
   WHAT IT DOES: Virtual call on the argument (slot 23); shifts the integer at +8 left by its result. */
void ASIntegerShiftLeft(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) << r;
}

/* @implements 0x06414c us ASIntegerShiftRight
   WHAT IT DOES: Virtual call on the argument (slot 23); shifts the integer at +8 right (arithmetic) by its result. */
void ASIntegerShiftRight(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) >> r;
}

/* @implements 0x064238 us ASIntegerLessThan
   WHAT IT DOES: Virtual call on the argument (slot 23); returns whether the integer at +8 is less than its result. */
int ASIntegerLessThan(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    return W(o, 8) < r;
}


#define DBL(o, off) (*(double *)((char *)(o) + (off)))

typedef int (*vfn_t)(void *);
typedef double (*dfn_t)(void *);

extern char kASTextTrue[];
extern char kASTextFalse[];
extern char kASIntegerFormat[];
extern char kASFloatFormat[];
extern char kASIntegerDivideWarning[];
extern double kASFloatIncrementStep;
extern double kASFloatDecrementStep;
extern char ASFloatVtable[];
extern char ASStackPosValueVtable[];

void SwgStringFromChars(void *self, const char *s, void *tmp);
int MovieControllerOnEvent(void *a, void *b) __asm__("_ZN3swg15MovieController7OnEventEPKi");
int MovieControllerDrawSubClip(void *a, void *b) __asm__("_ZN3swg15MovieController11DrawSubClipEPS0_");
int __eqdf2(double a, double b);
int __gtdf2(double a, double b);
int __ltdf2(double a, double b);
int MovieControllerRelease(void *a, int b) __asm__("_ZN3swg15MovieController7ReleaseEb");
int sprintf(char *buf, const char *fmt, ...);
int iprintf(const char *fmt, ...);
double __adddf3(double a, double b);
double __subdf3(double a, double b);
double __muldf3(double a, double b);
void WordVectorDestruct(void *self);
void ASSObject_base_dtor(void *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void *SwgObjectNew(unsigned int size);

/* @implements 0x063a74 us ASFloatIncrement
   WHAT IT DOES: Adds the constant double at kASFloatIncrementStep to the double value at +8. */
void ASFloatIncrement(void *o)
{
    DBL(o, 8) = __adddf3(DBL(o, 8), kASFloatIncrementStep);
}

/* @implements 0x063ab8 us ASFloatDecrement
   WHAT IT DOES: Subtracts the constant double at kASFloatDecrementStep from the double value at +8. */
void ASFloatDecrement(void *o)
{
    DBL(o, 8) = __subdf3(DBL(o, 8), kASFloatDecrementStep);
}

/* @implements 0x063248 us ASBooleanAdd
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the OR of its old value and the result, as a bool. */
void ASBooleanAdd(void *o, void *a)
{
    unsigned char b = B(o, 8);
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (b | r) != 0;
}

/* @implements 0x063290 us ASBooleanBitAnd
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the AND of its old value and the result, as a bool. */
void ASBooleanBitAnd(void *o, void *a)
{
    unsigned char b = B(o, 8);
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (b & r) != 0;
}

/* @implements 0x0632d8 us ASBooleanBitOr
   WHAT IT DOES: Virtual call on the argument (slot 22); the flag at +8 becomes the OR of its old value and the result, as a bool (the same as ASBooleanAdd). */
void ASBooleanBitOr(void *o, void *a)
{
    unsigned char b = B(o, 8);
    int r = ((vfn_t *)*(void **)a)[22](a);
    B(o, 8) = (b | r) != 0;
}

/* ---- the player's values as the C++ library and the player's classes hold them ----
   Shared by the array and string values, the member map, the machine's name set, the vector of
   counted handles and the built-in method tables. Functions of the other fragments name these
   types through swgE. */
void swg12HeapFree(void *) __asm__("SwgHeapFree");
void *swg12HeapAlloc(unsigned) __asm__("SwgHeapAlloc");
void *swg12ObjectNew(unsigned) __asm__("SwgObjectNew");
void swg12ObjectDelete(void *) __asm__("SwgObjectDelete");
void swg12ValueDtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void swg12HandleInit(void *, void *) __asm__("SwgHandleInit");
void swg12HandleReset(void *) __asm__("SwgHandleReset");
void swg12TextRelease(void *) __asm__("SwgStringRelease");
void swg12TextInit(void *, const char *, const void *) __asm__("SwgStringFromChars");
void swg12TextCopy(void *, const void *) __asm__("SwgStringCopy");
int swg12FindName(void *movie, int kind, const char *name) __asm__("_ZN3swg5Movie8FindNameEiPKc");
const char *swg12GetString(void *movie, int kind, int id) __asm__("_ZN3swg5Movie9GetStringEii");
int memcmp(const void *, const void *, unsigned) throw();
extern char swg12Terminal[] __asm__("kSwgStringTerminal");
extern char ASStringVtable[];

/* the allocator object the library passes about: empty, but with a destructor */
struct swg12Alloc { ~swg12Alloc() {} };

static inline const unsigned &swg12Min(const unsigned &a, const unsigned &b) { if (b < a) return b; return a; }
static inline const unsigned &swg12Max(const unsigned &a, const unsigned &b) { if (a < b) return b; return a; }
static inline void swg12AssignChar(char &to, const char &from) { to = from; }

/* the counted string: a pointer to its characters, the length, capacity and count in front of them */
struct swg12TextHeader { unsigned length, capacity; int refs; };
struct swg12Text {
    char *p;
    swg12Text(const char *s, const swg12Alloc &a = swg12Alloc()) { swg12TextInit(this, s, &a); }
    swg12Text(const swg12Text &o) { swg12TextCopy(this, &o); }
    ~swg12Text() { swg12TextRelease(this); }
    swg12Text &assign(const swg12Text &o) __asm__("SwgStringAssign");
    swg12Text &append(const swg12Text &o) __asm__("SwgStringAppend");
    swg12Text &operator=(const swg12Text &o) { assign(o); return *this; }
    swg12Text &operator+=(const swg12Text &o) { append(o); return *this; }
    unsigned length() const { return ((const swg12TextHeader *)p)[-1].length; }
    const char *data() const { return p; }
    const char *c_str() const { swg12AssignChar(p[length()], swg12Terminal[0]); return p; }
    int compare(const swg12Text &o) const {
        unsigned size = length();
        unsigned otherSize = o.length();
        unsigned shorter = swg12Min(size, otherSize);
        int r = memcmp(data(), o.data(), shorter);
        if (!r) r = size - otherSize;
        return r;
    }
    bool operator==(const swg12Text &o) const { return compare(o) == 0; }
    bool operator<(const swg12Text &o) const { return compare(o) < 0; }
    bool operator>(const swg12Text &o) const { return compare(o) > 0; }
};
/* a text around ready characters: they are found before the text's address is taken, and the allocator lives to the end of the caller's expression */
static inline swg12Text swg12MakeText(const char *s, const swg12Alloc &a = swg12Alloc()) { return swg12Text(s, a); }

/* the counted holder of a script value */
struct swg12Handle {
    void *object;
    int *refs;
    static void *operator new(unsigned, void *place) throw() { return place; }
    swg12Handle(void *value) { swg12HandleInit(this, value); }
    swg12Handle(const swg12Handle &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    swg12Handle &operator=(const swg12Handle &o) __asm__("SwgHandleAssign");
    ~swg12Handle() { swg12HandleReset(this); }
};

/* the red-black tree: links in front of the value, a header whose parent is the root */
struct swg12Links { int color; swg12Links *parent, *left, *right; };
struct swg12TreeIter {
    swg12Links *node;
    swg12TreeIter(swg12Links *n) { node = n; }
    swg12TreeIter(const swg12TreeIter &o) { node = o.node; }
    void increment() __asm__("RbTreeIteratorIncrement");
    swg12TreeIter operator++(int) { swg12TreeIter old = *this; increment(); return old; }
    bool operator==(const swg12TreeIter &o) const { return node == o.node; }
    bool operator!=(const swg12TreeIter &o) const { return node != o.node; }
};
void swg12Rebalance(swg12Links *node, swg12Links *&root) __asm__("RbTreeRebalance");
swg12Links *swg12Unlink(swg12Links *node, swg12Links *&root, swg12Links *&leftmost, swg12Links *&rightmost) __asm__("RbTreeRebalanceForErase");

/* the machine's set of names the movie does not know, and a reference to an entry of it */
struct swg12NameNode : swg12Links { swg12Text value; };
struct swg12NameInsert {
    swg12TreeIter first;
    bool second;
    swg12NameInsert(const swg12TreeIter &f, const bool &s) : first(f), second(s) {}
    swg12NameInsert(const swg12NameInsert &o) : first(o.first), second(o.second) {}
};
struct swg12NameSet {
    int alloc;
    swg12Links *header;
    int count;
    swg12Links *newNode(const swg12Text &value) __asm__("SwgNameSetNewNode");
    swg12NameInsert insertUnique(const swg12Text &s) __asm__("SwgNameSetInsertUnique");
    swg12NameInsert insert(const swg12Text &s) {
        swg12NameInsert p = insertUnique(s);
        const swg12NameInsert &r = swg12NameInsert(p.first, p.second);
        return r;
    }
};
struct swg12NameRef {
    swg12NameSet *set;
    const swg12Text *key;
    swg12NameRef() : set(0), key(0) {}
    swg12NameRef(const swg12NameRef &o) : set(o.set), key(o.key) {}
    swg12NameRef(swg12NameSet *s, const swg12Text &name) : set(s) {
        swg12NameInsert r = s->insert(name);
        key = &((swg12NameNode *)r.first.node)->value;
    }
    swg12NameRef &operator=(const swg12NameRef &o) { set = o.set; key = o.key; return *this; }
};
struct swg12Machine { void *vtable; void *movie; swg12NameSet names; };

/* a member name: the movie's id for it, or an entry of the machine's own names when the id is -1 */
struct swg12Key {
    swg12Machine *owner;
    int id;
    swg12NameRef name;
    swg12Key() : owner(0), id(-1) {}
    swg12Key(swg12Machine *vm, const swg12Text &s) : owner(vm) {
        id = swg12FindName(vm->movie, 7, s.c_str());
        if (id == -1) name = swg12NameRef(&owner->names, s);
    }
    const char *c_str() const { return id == -1 ? name.key->c_str() : swg12GetString(owner->movie, 7, id); }
};

/* a script value as seen through its vtable: slot 21 gives its text */
struct swg12Value {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20();
    virtual swg12Text toString();
};

/* the values as they are built: the vtable word is stored by hand */
struct swg12Object {
    void *vtable;
    int tag;
    swg12Object(void *v) : vtable(v), tag(0) {}
    ~swg12Object() { swg12ValueDtor(this); }
    static void *operator new(unsigned n) { return swg12ObjectNew(n); }
    static void operator delete(void *p) { swg12ObjectDelete(p); }
};
struct swg12Null : swg12Object { swg12Null() : swg12Object(ASNullVtable) {} };
struct swg12Undefined : swg12Object { swg12Undefined() : swg12Object(ASUndefinedVtable) {} };
struct swg12Integer : swg12Object { int value; swg12Integer(int v) : swg12Object(ASIntegerVtable), value(v) {} };
struct swg12StringValue : swg12Object {
    bool hasText;       /* +8, text is valid; otherwise the key names the string */
    swg12Key key;       /* +12 */
    swg12Text text;     /* +28 */
    swg12StringValue(const swg12Text &s) : swg12Object(ASStringVtable), hasText(true), text(s) {}
    ~swg12StringValue() { vtable = ASStringVtable; }
    swg12Text keyText() const {
        if (key.id != -1) return swg12Text(swg12GetString(key.owner->movie, 7, key.id));
        return *key.name.key;
    }
    int toInteger() __asm__("ASStringToInteger");
};
struct swg12Float { void *vtable; int tag; double value; };

/* the vector of handles and its iterator, a class around the element pointer */
struct swg12Iter {
    swg12Handle *p;
    swg12Iter(swg12Handle *const &q) : p(q) {}
    swg12Handle &operator*() const { return *p; }
    swg12Iter &operator++() { ++p; return *this; }
    swg12Iter operator+(int n) const { return swg12Iter(p + n); }
    swg12Iter operator-(int n) const { return swg12Iter(p - n); }
    int operator-(const swg12Iter &o) const { return p - o.p; }
    bool operator!=(const swg12Iter &o) const { return p != o.p; }
    swg12Handle *const &base() const { return p; }
};
struct swg12HandleVector {
    int alloc;
    swg12Handle *first, *last, *cap;
    unsigned size() const { return last - first; }
    swg12Iter begin() { return swg12Iter(first); }
    swg12Iter end() { return swg12Iter(last); }
    swg12Handle &operator[](unsigned n) { return *(begin() + n); }
    swg12Handle *allocate(unsigned n) { return (swg12Handle *)swg12HeapAlloc(n * sizeof(swg12Handle)); }
    void deallocate(swg12Handle *block) { if (block) swg12HeapFree(block); }
    swg12Iter erase(swg12Iter from, swg12Iter to) __asm__("HandleVectorEraseRange");
    void insert(swg12Iter pos, unsigned n, const swg12Handle &x) __asm__("HandleVectorFillInsert");
    void resize(unsigned n, const swg12Handle &x) {
        if (n < size()) erase(begin() + n, end());
        else insert(end(), n - size(), x);
    }
};

/* the library algorithms on handles; the ones with a last argument are out of line, one per iterator type */
enum { swg12NotTrivial = 0 };
swg12Handle *swg12CopyNewPtr(swg12Handle *from, swg12Handle *to, swg12Handle *out, int) throw() __asm__("HandleRangeCopyNew");
swg12Iter swg12CopyNew(swg12Iter from, swg12Iter to, swg12Iter out, int) throw() __asm__("HandleRangeCopyNewIter");
swg12Handle *swg12CopyNewTail(swg12Iter from, swg12Iter to, swg12Handle *out, int) __asm__("HandleRangeCopyNewTail");
swg12Handle *swg12FillNewPtr(swg12Handle *out, unsigned n, const swg12Handle &x, int) __asm__("HandleRangeFillNew");
swg12Iter swg12FillNew(swg12Iter out, unsigned n, const swg12Handle &x, int) __asm__("HandleRangeFillNewIter");
void swg12Fill(swg12Iter from, swg12Iter to, const swg12Handle &x) __asm__("HandleRangeFill");
void swg12DestroyPtr(swg12Handle *from, swg12Handle *to, int) __asm__("HandleRangeDestroy");
static inline void swg12Construct(swg12Handle *place, const swg12Handle &x) { new (place) swg12Handle(x); }
static inline void swg12Destroy(swg12Iter from, swg12Iter to) { for (; from != to; ++from) swg12HandleReset(&*from); }
static inline swg12Handle *swg12CopyPtr(swg12Handle *from, swg12Handle *to, swg12Handle *out) {
    for (int n = to - from; n > 0; --n) {
        *out = *from;
        ++from;
        ++out;
    }
    return out;
}
static inline swg12Handle *swg12CopyBackPtr(swg12Handle *from, swg12Handle *to, swg12Handle *out) {
    for (int n = to - from; n > 0; --n) *--out = *--to;
    return out;
}
static inline swg12Iter swg12Copy(swg12Iter from, swg12Iter to, swg12Iter out) {
    return swg12Iter(swg12CopyPtr(from.base(), to.base(), out.base()));
}
static inline swg12Iter swg12CopyBack(swg12Iter from, swg12Iter to, swg12Iter out) {
    return swg12Iter(swg12CopyBackPtr(from.base(), to.base(), out.base()));
}

/* a script array: an object with members, then its elements */
struct swg12Array { void *vtable; int tag; int members[4]; swg12HandleVector items; };
int swg12SetMember(swg12Array *self, const swg12Key &key, swg12Handle value) __asm__("ASVariableSetMember");

/* the operand stack: a circular doubly linked list of handles */
struct swg12ListNode { swg12ListNode *next, *prev; };
struct swg12ListIter {
    swg12ListNode *node;
    swg12ListIter(swg12ListNode *n) : node(n) {}
    swg12ListIter(const swg12ListIter &o) : node(o.node) {}
};
struct swg12HandleList {
    int alloc;
    swg12ListNode *head;
    swg12ListIter insert(swg12ListIter pos, const swg12Handle &x) __asm__("HandleListInsert");
    swg12ListIter end() { return swg12ListIter(head); }
    void push_back(const swg12Handle &x) { insert(end(), x); }
};

/* the member map of a script object: name and value behind the links */
struct swg12MemberNode : swg12Links { swg12Key key; swg12Handle value; };
struct swg12MemberMap {
    int alloc;
    swg12Links *header;
    int count;
    void eraseSubtree(swg12Links *n) __asm__("ASMemberMapEraseSubtree");
    swg12TreeIter begin() { return swg12TreeIter(header->left); }
    swg12TreeIter end() { return swg12TreeIter(header); }
    void clear() {
        if (count != 0) {
            eraseSubtree(header->parent);
            count = 0;
            header->left = header;
            header->parent = 0;
            header->right = header;
        }
    }
    void eraseNode(swg12TreeIter pos) {
        swg12MemberNode *n = (swg12MemberNode *)swg12Unlink(pos.node, header->parent, header->left, header->right);
        swg12HandleReset(&n->value);
        swg12HeapFree(n);
        --count;
    }
};

/* a built-in member: its name, 0 = read-only property, 1 = property, 2 = method, its argument count
   (negative: at least one less than that many) and its number. A null name ends a table. */
struct swg12Hook {
    const char *name;
    int kind;
    int arguments;
    int id;
    swg12Hook(const char *n, int k, int a, int i) : name(n), kind(k), arguments(a), id(i) {}
};

/* the object that runs built-in methods, and the member functions its tables hold */
struct swg12Handler { swg12Handler *get() { return this; } };
typedef swg12Handle (swg12Handler::*swg12Method)(int how);
extern swg12Method swg12SoundMethods[] __asm__("ASSoundMethods");
extern swg12Method swg12ClipMethods[] __asm__("ASMovieClipMethods");
extern swg12Method swg12KeyMethods[] __asm__("ASKeyMethods");

/* @implements 0x06396c us ASFloatClone
   WHAT IT DOES: clones a script number: a new 16-byte Float with the same value.
   HOW: slot 8 of ASFloatVtable. As its sibling ASIntegerClone (Integer), but the value is one double, so its two words travel as a register pair.
   WAITS: no
   entry: a0 = source; exit: v0 = the clone */
void *ASFloatClone(swg12Float *source)
{
    swg12Float *copy = (swg12Float *)SwgObjectNew(sizeof(swg12Float));
    copy->value = source->value;
    copy->vtable = ASFloatVtable;
    copy->tag = 0;
    return copy;
}

/* @implements 0x064014 us ASIntegerModulo
   WHAT IT DOES: Virtual call on the argument (slot 23); the integer at +8 becomes its remainder modulo the result. */
void ASIntegerModulo(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    W(o, 8) = W(o, 8) % r;
}

/* @implements 0x064cfc us RbTreeRotateLeft
   WHAT IT DOES: Moves the right child (+12) of this node into its place in the tree whose root is at *a1; its left subtree becomes this node's right one. */
void RbTreeRotateLeft(Lnk *self, Lnk **head)
{
    Lnk *n = self->right;
    Lnk *c = n->left;
    self->right = c;
    if (c)
        c->parent = self;
    n->parent = self->parent;
    if (self == *head) {
        *head = n;
    } else {
        Lnk *p = self->parent;
        if (self == p->left)
            p->left = n;
        else
            p->right = n;
    }
    n->left = self;
    self->parent = n;
}

/* @implements 0x064d44 us RbTreeRotateRight
   WHAT IT DOES: Mirror of RbTreeRotateLeft: moves the left child (+8) of this node into its place in the tree whose root is at *a1. */
void RbTreeRotateRight(Lnk *self, Lnk **head)
{
    Lnk *n = self->left;
    Lnk *c = n->right;
    self->left = c;
    if (c)
        c->parent = self;
    n->parent = self->parent;
    if (self == *head) {
        *head = n;
    } else {
        Lnk *p = self->parent;
        if (self == p->right)
            p->right = n;
        else
            p->left = n;
    }
    n->right = self;
    self->parent = n;
}

/* @implements 0x0633a0 us ASBooleanLessThan
   WHAT IT DOES: If the flag at +8 is clear, asks the argument (slot 22) and returns 1 when it is nonzero; otherwise returns 0. */
int ASBooleanLessThan(void *o, void *a)
{
    int res = 0;
    if (B(o, 8) == 0) {
        if (((vfn_t *)*(void **)a)[22](a))
            res = 1;
    }
    return res;
}

/* @implements 0x0633f0 us ASBooleanGreaterThan
   WHAT IT DOES: If the flag at +8 is set, asks the argument (slot 22) and returns 1 when it returns zero; otherwise returns 0. */
int ASBooleanGreaterThan(void *o, void *a)
{
    int res = 0;
    if (B(o, 8) != 0) {
        if (!((vfn_t *)*(void **)a)[22](a))
            res = 1;
    }
    return res;
}

/* @implements 0x063afc us ASFloatAdd
   WHAT IT DOES: Adds the double returned by the argument (slot 24) to the double value at +8. */
void ASFloatAdd(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    DBL(o, 8) = __adddf3(DBL(o, 8), r);
}

/* @implements 0x063b4c us ASFloatSubtract
   WHAT IT DOES: Subtracts the double returned by the argument (slot 24) from the double value at +8. */
void ASFloatSubtract(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    DBL(o, 8) = __subdf3(DBL(o, 8), r);
}

/* @implements 0x063b9c us ASFloatMultiply
   WHAT IT DOES: Multiplies the double value at +8 by the double returned by the argument (slot 24). */
void ASFloatMultiply(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    DBL(o, 8) = __muldf3(DBL(o, 8), r);
}

/* @implements 0x063ca0 us ASFloatEquals
   WHAT IT DOES: Returns 1 when the double at +8 equals the double returned by the argument (slot 24). */
int ASFloatEquals(void *o, void *a)
{
    int res = 0;
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (__eqdf2(DBL(o, 8), r) == 0)
        res = 1;
    return res;
}

/* @implements 0x063cfc us ASFloatLessThan
   WHAT IT DOES: Returns 1 when the double at +8 is less than the double returned by the argument (slot 24). */
int ASFloatLessThan(void *o, void *a)
{
    int res = 0;
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (__ltdf2(DBL(o, 8), r) < 0)
        res = 1;
    return res;
}

/* @implements 0x063d58 us ASFloatGreaterThan
   WHAT IT DOES: Returns 1 when the double at +8 is greater than the double returned by the argument (slot 24). */
int ASFloatGreaterThan(void *o, void *a)
{
    int res = 0;
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (__gtdf2(DBL(o, 8), r) > 0)
        res = 1;
    return res;
}

/* @implements 0x063524 us ASUndefinedEquals
   WHAT IT DOES: Returns whether the argument and this object give the same value for the slot-6 query. */
int ASUndefinedEquals(void *o, void *a)
{
    int ra = ((vfn_t *)*(void **)a)[6](a);
    int rt = ((vfn_t *)*(void **)o)[6](o);
    return ra == rt;
}

/* @implements 0x064c14 us ASNullEquals
   WHAT IT DOES: Same as ASUndefinedEquals: returns whether the argument and this object give the same slot-6 result. */
int ASNullEquals(void *o, void *a)
{
    int ra = ((vfn_t *)*(void **)a)[6](a);
    int rt = ((vfn_t *)*(void **)o)[6](o);
    return ra == rt;
}

/* @implements 0x0639b4 us ASFloatToString
   WHAT IT DOES: Formats the double value at +8 of the argument with "%g" and sets this object from the string. */
void *ASFloatToString(void *o, void *a)
{
    char buf[32];
    Tmp16 t;
    sprintf(buf, kASFloatFormat, DBL(a, 8));
    SwgStringFromChars(o, buf, &t);
    return o;
}

/* @implements 0x063e68 us ASIntegerToString
   WHAT IT DOES: Formats the integer at +8 of the argument with "%d" and sets this object from the string. */
void *ASIntegerToString(void *o, void *a)
{
    char buf[32];
    Tmp16 t;
    sprintf(buf, kASIntegerFormat, W(a, 8));
    SwgStringFromChars(o, buf, &t);
    return o;
}

/* @implements 0x063fa4 us ASIntegerDivide
   WHAT IT DOES: Integer division of the value at +8 by the argument (slot 23); a zero divisor prints a warning and sets 0x7fffffff. */
void ASIntegerDivide(void *o, void *a)
{
    int r = ((vfn_t *)*(void **)a)[23](a);
    if (r == 0) {
        iprintf(kASIntegerDivideWarning, W(o, 8));
        W(o, 8) = 0x7fffffff;
    } else {
        W(o, 8) = W(o, 8) / r;
    }
}





/* @implements 0x06302c us ASStackPosValueToString
   WHAT IT DOES: Sets this object from the string "undefined" through SwgStringFromChars, with a temporary whose destructor is empty, and returns the object. */
void *ASStackPosValueToString(void *o)
{
    Tmp16 t;
    SwgStringFromChars(o, kASTypeNameUndefined, &t);
    return o;
}

/* @implements 0x0634e0 us ASUndefinedToString
   WHAT IT DOES: Sets this object from the string "undefined" through SwgStringFromChars (the same as ASStackPosValueToString) and returns the object. */
void *ASUndefinedToString(void *o)
{
    Tmp16 t;
    SwgStringFromChars(o, kASTypeNameUndefined, &t);
    return o;
}

/* @implements 0x064bd0 us ASNullToString
   WHAT IT DOES: Sets this object from the string "null" through SwgStringFromChars and returns the object. */
void *ASNullToString(void *o)
{
    Tmp16 t;
    SwgStringFromChars(o, kASTypeNameNull, &t);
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
void *MovieControllerNextFrame(void *);
void *MovieControllerPlay(void *);
void *MovieControllerPrevFrame(void *);
void *MovieControllerStop(void *);
void *MovieControllerRelease(void *, unsigned) __asm__("_ZN3swg15MovieController7ReleaseEb");
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleAssign(void *, void *);
extern char ASIntegerVtable;
extern char ASFloatVtable;
extern unsigned kASMathELow;
extern unsigned kASMathEHigh;
extern unsigned kASMathLOG2ELow;
extern unsigned kASMathLOG2EHigh;
extern unsigned kASMathLN10Low;
extern unsigned kASMathLN10High;
extern unsigned kASMathPILow;
extern unsigned kASMathPIHigh;
extern unsigned kASMathSQRT1_2Low;
extern unsigned kASMathSQRT1_2High;
extern unsigned kASMathSQRT2Low;
extern unsigned kASMathSQRT2High;
extern unsigned kASMathLOG10ELow;
extern unsigned kASMathLOG10EHigh;
extern unsigned kASMathLN2Low;
extern unsigned kASMathLN2High;



void SwgStringCopy(void *, void *);
void *SwgHeapAlloc(unsigned n);
void ASMovieClipAccessEventHandler(void *self, void *a1, void *a2, unsigned tag);
void *SwgObjectNew(unsigned n);
void SwgHandleInit(void *self, void *a1);
void HandleListRemove(void *a0, void *a1);
void *SwgStringConstructChars(void *a0, void *a1, void *a2, void *a3);
void SwgHeapFree(void *self);
void _Unwind_Resume(void *e);
}

/* @implements 0x06547c us WordRangeFillNew
   WHAT IT DOES: fills n consecutive words at dst with the word at src and returns the advanced destination pointer. */
extern "C" unsigned *WordRangeFillNew(unsigned *dst, unsigned n, const unsigned *src) {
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

/* @implements 0x06544c us WordRangeFill
   WHAT IT DOES: std::fill over [first, last) of words with the value at a2.
   HOW: the library loop on a class iterator; the cursor is kept in a stack slot (stored
   at entry and after the loop).
   WAITS: no
   entry: a0 = first, a1 = last, a2 = pointer to the value; exit: none. */
extern "C" void WordRangeFill(WordIter first, WordIter last, const unsigned *x) {
    for (; first != last; ++first) *first = *x;
}

/* @implements 0x0698b8 us ASMovieClipAccessOnLoad
   WHAT IT DOES: forwards to the shared constructor helper with tag 0 and returns the object pointer. */
extern "C" void *ASMovieClipAccessOnLoad(void *self, void *a1, void *a2) {
    ASMovieClipAccessEventHandler(self, a1, a2, 0);
    return self;
}

/* @implements 0x069a20 us ASMovieClipAccessOnUnload
   WHAT IT DOES: forwards to the shared constructor helper with tag 1 and returns the object pointer. */
extern "C" void *ASMovieClipAccessOnUnload(void *self, void *a1, void *a2) {
    ASMovieClipAccessEventHandler(self, a1, a2, 1);
    return self;
}

/* @implements 0x069a4c us ASMovieClipAccessOnEnterFrame
   WHAT IT DOES: forwards to the shared constructor helper with tag 2 and returns the object pointer. */
extern "C" void *ASMovieClipAccessOnEnterFrame(void *self, void *a1, void *a2) {
    ASMovieClipAccessEventHandler(self, a1, a2, 2);
    return self;
}

/* @implements 0x069a78 us ASMovieClipAccessOnKeyDown
   WHAT IT DOES: forwards to the shared constructor helper with tag 3 and returns the object pointer. */
extern "C" void *ASMovieClipAccessOnKeyDown(void *self, void *a1, void *a2) {
    ASMovieClipAccessEventHandler(self, a1, a2, 3);
    return self;
}

/* @implements 0x069aa4 us ASMovieClipAccessOnKeyUp
   WHAT IT DOES: forwards to the shared constructor helper with tag 4 and returns the object pointer. */
extern "C" void *ASMovieClipAccessOnKeyUp(void *self, void *a1, void *a2) {
    ASMovieClipAccessEventHandler(self, a1, a2, 4);
    return self;
}

/* @implements 0x0655a4 us WordListNewNode
   WHAT IT DOES: allocates a 12-byte node and, when the address of its third word is non-null, constructs the first word of the source there. Returns the node.
   HOW: placement new through a throw() operator keeps the null test on node + 8; returning the node gives the node pseudo enough references to keep v0 (the temporary address goes to v1).
   WAITS: no
   entry: a1 = source word pointer; exit: v0 = node */
struct Word0655a4 {
    unsigned v;
    static void *operator new(unsigned, void *q) throw() { return q; }
    Word0655a4(unsigned x) : v(x) {}
};
extern "C" void *WordListNewNode(void *unused, unsigned *src) {
    char *node = (char *)SwgHeapAlloc(12);
    new (node + 8) Word0655a4(*src);
    return node;
}

/* @implements 0x065634 us SwgStringConstructRange
   WHAT IT DOES: calls SwgStringConstructChars with the arguments rotated one slot and a zero fourth argument, then stores the result word at offset 0 of the object. */
extern "C" void SwgStringConstructRange(void **self, void *a1, void *a2, void *a3) {
    *self = SwgStringConstructChars(a1, a2, a3, 0);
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

/* @implements 0x065a5c us HandleRangeFillNew
   WHAT IT DOES: constructs n copies of a counted handle in place from the source handle,
   skipping null slots, and returns the end of the filled range (std::uninitialized_fill_n).
   HOW: the library loop under a try/catch(...) that only rethrows (its cleanup loop over the
   trivial destructors folds to nothing).
   WAITS: no
   entry: a0 = first slot, a1 = n, a2 = source handle; exit: v0 = first + n. */
extern "C" CountedHandle *HandleRangeFillNew(CountedHandle *first, unsigned n, const CountedHandle *x) {
    CountedHandle *cur = first;
    try {
        for (; n > 0; --n, ++cur) new (cur) CountedHandle(*x);
        return cur;
    } catch (...) {
        throw;
    }
}

/* @implements 0x065aec us HandleRangeFillNewIter
   WHAT IT DOES: same as HandleRangeFillNew (identical bytes, a second instantiation): constructs n copies
   of a counted handle in place and returns the end of the range.
   HOW: as HandleRangeFillNew.
   WAITS: no
   entry: a0 = first slot, a1 = n, a2 = source handle; exit: v0 = first + n. */
extern "C" CountedHandle *HandleRangeFillNewIter(CountedHandle *first, unsigned n, const CountedHandle *x) {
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

/* ---- the player's objects as the built-in methods of clips, sounds and Math see them ----
   Library parts (pair, tree node, list, vector) are written the way the library writes them. */
struct swg13Variable;
struct swg13Movie;
struct swg13Str;
struct swg13Handle;
struct swg13Vm;
struct swg13Key;
struct swg13Room;       /* storage for a placement new that tests its address */
struct swg13Built;      /* storage for one that does not */
inline void *operator new(unsigned, swg13Room *p) throw() { return p; }
inline void *operator new(unsigned, swg13Built *p) { return p; }

void *swg13HeapAlloc(unsigned) __asm__("SwgHeapAlloc");
void swg13HeapFree(void *) __asm__("SwgHeapFree");
void *swg13ObjectNew(unsigned) __asm__("SwgObjectNew");
void swg13ObjectDelete(void *) __asm__("SwgObjectDelete");
unsigned swg13SuspendIntr() __asm__("sceKernelCpuSuspendIntr");
void swg13ResumeIntr(unsigned) __asm__("sceKernelCpuResumeIntr");
void swg13HandleInit(swg13Handle *, void *) __asm__("SwgHandleInit");
void swg13HandleReset(void *) __asm__("SwgHandleReset");
void swg13HandleAssign(void *, const void *) __asm__("SwgHandleAssign");
void swg13VariableDtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void swg13ObjectDtor(void *) throw() __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void swg13IntVectorDtor(void *) throw() __asm__("WordVectorDestruct");
void swg13ClipObjectCtor(void *, struct swg13Clip *, int) __asm__("ASMovieClipConstruct");
void swg13MakeKey(swg13Key *, swg13Vm *, const char *) __asm__("ASMemberKeyFromName");
void swg13EntryCtor(void *, const swg13Key *, const swg13Handle *) __asm__("SwgClipEntryConstruct");
int swg13FindName(swg13Movie *, int kind, const char *name) __asm__("_ZN3swg5Movie8FindNameEiPKc");
const char *swg13GetString(swg13Movie *, int kind, int id) __asm__("_ZN3swg5Movie9GetStringEii");
int swg13NameToId(swg13Movie *, int name) __asm__("GetMovieNameId");
void swg13ReleaseClip(swg13Clip *, int on) __asm__("_ZN3swg15MovieController7ReleaseEb");
swg13Clip *swg13CreateNested(swg13Clip *, int id) __asm__("_ZN3swg15MovieController12CreateNestedEi");
swg13Clip *swg13CloneClip(swg13Clip *, swg13Clip *into) __asm__("_ZN3swg15MovieController5CloneEPS0_");
void *swg13DynamicCast(const void *, const void *, const void *, int) throw() __asm__("__dynamic_cast") __attribute__((pure));
extern char swg13VariableType[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE");
extern char swg13ClipType[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");
extern char swg13SoundType[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectE");
extern char swg13FunctionType[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE");
extern char swg13StringVtable[] __asm__("ASStringVtable");
extern char swg13ObjectVtable[] __asm__("ASSObjectVtable");
extern char swg13FunctionVtable[] __asm__("ASFunctionVtable");
extern char swg13EmptyRep[] __asm__("g_swgEmptyStringRep");        /* length, capacity, count, then the characters */
extern char swg13Terminator[] __asm__("kSwgStringTerminal");
extern const char swg13NoText[] __asm__("kASTextEmpty");    /* "" */
extern const char swg13Dot[] __asm__("kASPathDot");       /* "." */

/* ---- the counted string ---- */
struct swg13CharAllocator { swg13CharAllocator() {} ~swg13CharAllocator() {} };
struct swg13NodeAllocator { ~swg13NodeAllocator() {} };
struct swg13VectorAllocator { ~swg13VectorAllocator() {} };
void swg13StrFromChars(swg13Str *, const char *, const swg13CharAllocator *) __asm__("SwgStringFromChars");
void swg13StrCopy(swg13Str *, const swg13Str *) __asm__("SwgStringCopy");
void swg13StrRelease(swg13Str *) __asm__("SwgStringRelease");

/* one more user of the shared empty text; counted with interrupts off */
static inline char *swg13ShareEmptyText() throw() {
    char *rep = swg13EmptyRep;
    unsigned intr = swg13SuspendIntr();
    volatile int *count = (volatile int *)(rep + 8);
    int old = *count; (void)old;
    *count += 1;
    swg13ResumeIntr(intr);
    return rep + 12;
}
struct swg13Str {
    char *text;
    void hold(char *chars, const swg13CharAllocator &) { text = chars; }
    swg13Str() { hold(swg13ShareEmptyText(), swg13CharAllocator()); }
    swg13Str(const char *s, const swg13CharAllocator &a = swg13CharAllocator()) { swg13StrFromChars(this, s, &a); }
    swg13Str(const swg13Str &o) { swg13StrCopy(this, &o); }
    ~swg13Str() { swg13StrRelease(this); }
    swg13Str &assign(const swg13Str &o) __asm__("SwgStringAssign");
    swg13Str &operator=(const swg13Str &o) { return assign(o); }
    int length() const { return *(int *)(text - 12); }
    const char *c_str() const { text[length()] = swg13Terminator[0]; return text; }
};
swg13Str operator+(const char *, const swg13Str &) __asm__("SwgStringConcatChars");
swg13Str operator+(const swg13Str &, const swg13Str &) __asm__("SwgStringConcat");
/* a string around ready characters: they are found before the string's address is taken */
static inline swg13Str swg13MakeStr(const char *s, const swg13CharAllocator &a = swg13CharAllocator()) { return swg13Str(s, a); }
/* the front part of a joined path, held by reference */
static inline const swg13Str &swg13Front(const swg13Str &front) { return front; }

/* ---- member names: the movie's id for one, or an entry of the machine's own set ---- */
enum swg13Unset { swg13unset };
struct swg13NameSet;
struct swg13NameRef {
    swg13NameSet *set;
    const swg13Str *key;
    swg13NameRef() : set(0), key(0) {}
    swg13NameRef(swg13Unset) {}
    swg13NameRef(const swg13NameRef &o) : set(o.set), key(o.key) {}
    swg13NameRef &operator=(const swg13NameRef &o) { set = o.set; key = o.key; return *this; }
};
struct swg13Key {
    swg13Vm *owner;
    int id;
    swg13NameRef name;
    swg13Key() : owner(0), id(-1) {}
    swg13Key(swg13Vm *o, int i) : owner(o), id(i) {}
    swg13Key(swg13Vm *o, const char *s) : name(swg13unset) { swg13MakeKey(this, o, s); }
    const char *c_str() const;
    swg13Str text() const;
};

/* ---- the counted holder of a script value, and the values ---- */
struct swg13Handle {
    swg13Variable *object;
    int *refs;
    swg13Handle(void *p) { swg13HandleInit(this, p); }
    swg13Handle(const swg13Handle &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    ~swg13Handle() { swg13HandleReset(this); }
    swg13Handle &operator=(const swg13Handle &o) { swg13HandleAssign(this, &o); return *this; }
    swg13Variable *get() const { return object; }
    bool operator==(const swg13Handle &o) const { return object == o.object; }
    swg13Variable *operator->() const { return object; }
};
/* the handle of a new object: the object is finished before the handle's address is taken */
static inline swg13Handle swg13Own(void *made) { return swg13Handle(made); }
struct swg13Clip {
    char pad0[20];
    swg13Clip *parent;          /* +20 */
    char pad24[140];
    int name;                   /* +164, -1 when it has none */
    char pad168[3];
    bool visible;               /* +171 */
    char pad172[160];
    struct swg13ClipObject *object; /* +332, its script object */
    swg13Clip *above() const { return parent; }
};
struct swg13Variable {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual int kind();                                                 /* 6 */
    virtual void v7(); virtual void v8();
    virtual swg13Clip *clip();                                          /* 9 */
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual int setMember(const swg13Key &key, swg13Handle value);      /* 14, says whether the member was taken */
    virtual void v15(); virtual void v16();
    virtual void takeMembers(swg13Variable *from);                      /* 17 */
    virtual void v18(); virtual void v19(); virtual void v20();
    virtual swg13Str toString();                                        /* 21 */
    virtual bool toBool();                                              /* 22 */
    virtual int toInteger();                                            /* 23 */
    virtual double toNumber();                                          /* 24 */
    int tag;                    /* +4 */
};
struct swg13Object : swg13Variable { int members[4]; };

/* ---- library containers ---- */
template <class First, class Second> struct swg13Pair {
    First first;
    Second second;
    swg13Pair(const First &f, const Second &s) : first(f), second(s) {}
};
enum swg13Color { swg13Red, swg13Black };
struct swg13Links { swg13Color color; swg13Links *parent, *left, *right; };
template <class Value> struct swg13Node : swg13Links { Value value; };

template <class T, class U> static inline void swg13Construct(T *p, const U &x) { new ((swg13Room *)p) T(x); }
/* the list of handles */
struct swg13ListLinks { swg13ListLinks *next, *prev; };
struct swg13ListNode : swg13ListLinks { swg13Handle value; };
struct swg13ListIter {
    swg13ListLinks *node;
    swg13ListIter(swg13ListLinks *n) : node(n) {}
    swg13ListIter(const swg13ListIter &o) : node(o.node) {}
    swg13ListIter &operator++() { node = node->next; return *this; }
    swg13ListIter &operator--() { node = node->prev; return *this; }
    swg13Handle &operator*() const { return ((swg13ListNode *)node)->value; }
    bool operator!=(const swg13ListIter &o) const { return node != o.node; }
};
struct swg13HandleList {
    int alloc;
    swg13ListLinks *head;
    swg13ListIter begin() { return swg13ListIter(head->next); }
    swg13ListIter end() { return swg13ListIter(head); }
    swg13ListIter erase(swg13ListIter pos) __asm__("HandleListErase");
    swg13Handle &back() { swg13ListIter tmp = end(); --tmp; return *tmp; }
};

/* the machine's map from a clip to its name and script object */
struct swg13EntryTemp;
struct swg13Entry {
    swg13Key key;
    swg13Handle object;
    swg13Entry &operator=(const swg13EntryTemp &o);
};
struct swg13EntryTemp {
    swg13Vm *owner; int id; swg13NameSet *set; const swg13Str *key;
    int object[2];
    swg13EntryTemp(swg13Key k, swg13Handle o) { swg13EntryCtor(this, &k, &o); }
    ~swg13EntryTemp() { swg13HandleReset(object); }
};
inline swg13Entry &swg13Entry::operator=(const swg13EntryTemp &o) {
    key.owner = o.owner;
    key.id = o.id;
    key.name.set = o.set;
    key.name.key = o.key;
    swg13HandleAssign(&object, o.object);
    return *this;
}
struct swg13ClipMap {
    int alloc;
    swg13Links *header;
    int count;
    swg13Entry &operator[](swg13Clip *const &clip) __asm__("SwgClipMapGetOrAdd");
};

/* a clip object's children: the clips by level, and a map from a clip to its level */
static inline bool swg13ClipLess(swg13Clip *const &a, swg13Clip *const &b) { return a < b; }
typedef swg13Pair<swg13Clip *const, int> swg13LevelPair;
struct swg13LevelIter {
    swg13Links *node;
    swg13LevelIter(swg13Links *n) : node(n) {}
    swg13LevelIter(const swg13LevelIter &o) : node(o.node) {}
    swg13LevelPair *operator->() const { return &((swg13Node<swg13LevelPair> *)node)->value; }
    bool operator==(const swg13LevelIter &o) const { return node == o.node; }
};
static inline bool operator!=(const swg13LevelIter &a, const swg13LevelIter &b) { return a.node != b.node; }
struct swg13LevelMap {
    int alloc;
    swg13Links *header;
    int count;
    int compare;
    swg13LevelIter lowerBound(swg13Clip *const &k) __asm__("ASLevelMapLowerBound");
    swg13LevelIter insertUnique(swg13LevelIter pos, const swg13LevelPair &v) __asm__("ASLevelMapInsertHint");
    swg13LevelIter findNode(swg13Clip *const &k) __asm__("ASLevelMapFind");
    swg13LevelIter find(swg13Clip *const &k) { return findNode(k); }
    swg13LevelIter end() { return swg13LevelIter(header); }
    swg13LevelIter insert(swg13LevelIter pos, const swg13LevelPair &v) { return insertUnique(pos, v); }
    int &operator[](swg13Clip *const &k) {
        swg13LevelIter i = lowerBound(k);
        if (i == end() || swg13ClipLess(k, i->first)) i = insert(i, swg13LevelPair(k, int()));
        return i->second;
    }
};
struct swg13ClipIter { swg13Clip **pos; explicit swg13ClipIter(swg13Clip **const &p) : pos(p) {} };
struct swg13ClipVector {
    int alloc;
    swg13Clip **first, **last, **cap;
    unsigned size() const { return last - first; }
    swg13ClipIter begin() { return swg13ClipIter(first); }
    swg13Clip *&at(unsigned n) { return *(begin().pos + n); }
    void resize(unsigned n, swg13Clip *const &v = 0) __asm__("SwgClipVectorResize");
};
struct swg13ClipObject : swg13Object {
    swg13Clip *instance;        /* +24 */
    char flag;                  /* +28 */
    swg13ClipVector levels;     /* +32 */
    swg13LevelMap depths;       /* +48 */
    swg13Clip *levelAt(unsigned n) {
        swg13Clip *there;
        if (n < levels.size()) there = levels.at(n);
        else there = 0;
        return there;
    }
    void setLevel(unsigned n, swg13Clip *c) {
        if (!(n < levels.size())) levels.resize(n + 1);
        levels.at(n) = c;
        depths[c] = n;
    }
    int levelOf(swg13Clip *c) {
        swg13LevelIter i = depths.find(c);
        return i != depths.end() ? i->second : -1;
    }
    void dropLevel(swg13Clip *c) __asm__("ASMovieClipDropLevel");
};
/* a new clip object, built out of line */
struct swg13NewClipObject {
    int w[16];
    static void *operator new(unsigned n) { return swg13ObjectNew(n); }
    static void operator delete(void *p) { swg13ObjectDelete(p); }
    swg13NewClipObject(swg13Clip *c, int flag) { swg13ClipObjectCtor(this, c, flag); }
};

/* ---- the machine ---- */
struct swg13Vm {
    void *vtable;
    swg13Movie *movie;          /* +4 */
    char pad8[144];
    swg13Key keyProto;          /* +152 */
    char pad168[172];
    swg13HandleList scopes;     /* +340 */
    swg13ClipMap clips;         /* +348 */
    char pad360[4];
    swg13HandleList listeners;  /* +364 */
    swg13Handle clipClass;      /* +372 */
};
inline const char *swg13Key::c_str() const { return id != -1 ? swg13GetString(owner->movie, 7, id) : name.key->c_str(); }
inline swg13Str swg13Key::text() const {
    if (id == -1) return *name.key;
    return swg13MakeStr(swg13GetString(owner->movie, 7, id));
}

/* an object with built-in methods; the caller, argument count and arguments are those of the running call */
struct swg13HookName { const char *name; int kind; int arguments; int method; };
struct swg13Hooked : swg13Object {
    int hooks[4];               /* +24 */
    swg13Vm *owner;             /* +40 */
    swg13Variable *caller;      /* +44 */
    int count;                  /* +48 */
    const swg13Handle *args;    /* +52 */
    swg13Movie *movie;          /* +56 */
    int movieName(int name) const { return swg13NameToId(movie, name); }
    swg13Hooked *get() { return this; }
};
typedef swg13Handle (swg13Hooked::*swg13Method)(int how);
extern swg13Method swg13MathMethods[] __asm__("ASMathMethods");

/* ---- values built inline ---- */
struct swg13Value {
    void *vtable;
    int *link;                  /* +4, a pointer: clearing it leaves a key's id known */
    swg13Value(void *v) : vtable(v), link(0) {}
    ~swg13Value() { swg13VariableDtor(this); }
    swg13Value &operator=(const swg13Value &o) { link = o.link; return *this; }
    static void *operator new(unsigned n) { return swg13ObjectNew(n); }
    static void operator delete(void *p) { swg13ObjectDelete(p); }
};
struct swg13String : swg13Value {
    bool hasText;
    swg13Key key;
    swg13Str text;
    swg13String(const swg13Str &s) : swg13Value(swg13StringVtable), hasText(true), text(s) {}
    swg13String(const swg13Key &k) : swg13Value(swg13StringVtable), hasText(false), key(k) {}
    ~swg13String() { vtable = swg13StringVtable; }
};
struct swg13SoundObject : swg13Object {
    swg13String name;           /* +24 */
    void setName(const swg13String &s) { name = s; }
};
struct swg13Function : swg13Object { swg13Vm *owner; int entry; };

/* the member map of a new object: a header node linked to itself */
struct swg13MemberMap {
    int alloc;
    swg13Links *header;
    int count;
    int compare;
    swg13MemberMap() : header(0) {
        { swg13NodeAllocator g; header = (swg13Links *)swg13HeapAlloc(40); }
        count = 0;
        header->color = swg13Red;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
struct swg13ObjectInit : swg13Value {
    swg13MemberMap members;
    swg13ObjectInit() : swg13Value(swg13ObjectVtable) {}
    static void *operator new(unsigned, swg13Built *p) { return p; }
};
/* the finished object part: from here on a throw destroys it with the object's own destructor */
struct swg13FunctionBase {
    void *vtable;
    int tag;
    int members[4];
    swg13FunctionBase() { new ((swg13Built *)this) swg13ObjectInit; vtable = swg13FunctionVtable; }
    ~swg13FunctionBase() { swg13ObjectDtor(this); }
};
struct swg13IntIter { int *pos; explicit swg13IntIter(int *const &p) : pos(p) {} };
struct swg13IntVector {
    int alloc;
    int *first, *last, *cap;
    swg13IntVector(const swg13VectorAllocator &a = swg13VectorAllocator()) : first(0), last(0), cap(0) {}
    ~swg13IntVector() { swg13IntVectorDtor(this); }
    void reserve(int n) __asm__("WordVectorReserve");
    void grow(swg13IntIter pos, const int &v) __asm__("WordVectorInsertAux");
    swg13IntIter end() { return swg13IntIter(last); }
    void push_back(const int &v) { if (last != cap) { swg13Construct(last, v); ++last; } else grow(end(), v); }
};
struct swg13FunctionCode : swg13FunctionBase {
    swg13Vm *owner;             /* +24 */
    int entry;                  /* +28 */
    swg13IntVector params;      /* +32 */
    swg13FunctionCode(swg13Vm *vm, int at, int n, const unsigned char *names) : owner(vm), entry(at) {
        params.reserve(n);
        for (int i = 0; i < n; i++) {
            int id = names[0] | (names[1] << 8) | (names[2] << 16) | (names[3] << 24);
            names += 4;
            params.push_back(id);
        }
    }
};

/* dynamic_cast with the compiler's own null test, null arm first */
static inline swg13ClipObject *swg13AsClip(swg13Variable *v) {
    return v == 0 ? 0 : (swg13ClipObject *)swg13DynamicCast(v, swg13VariableType, swg13ClipType, 0);
}
static inline bool swg13NoLevel(int a, int b) { return (a | b) < 0; }

/* @implements 0x066fe0 us ASLevelMapNewNode
   WHAT IT DOES: makes a node of a clip object's level map (clip to level) holding a copy of the pair.
   HOW: the library's _M_create_node, which gives the node back when the copy throws.
   WAITS: no
   entry: a0 = tree (unused), a1 = pair; exit: v0 = node */
extern "C" void *ASLevelMapNewNode(void *tree, const swg13LevelPair &x) {
    typedef swg13Node<swg13LevelPair > Node;
    Node *node = (Node *)swg13HeapAlloc(sizeof(Node));
    try {
        swg13Construct(&node->value, x);
    } catch (...) {
        swg13HeapFree(node);
        throw;
    }
    return node;
}

/* @implements 0x069e5c us ASKeyRemoveListener
   WHAT IT DOES: calls HandleListRemove with the two sub-object fields of the source object (the field at +40 offset by 364, and the field at +52) and then clears the reference-count link of this object through SwgHandleInit. Returns this. */
extern "C" void *ASKeyRemoveListener(void *self, unsigned *obj) {
    HandleListRemove((void *)(obj[10] + 364), (void *)obj[13]);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x0687b8 us ASMovieClipNextFrame
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to MovieControllerNextFrame, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASMovieClipNextFrame(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    MovieControllerNextFrame(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x068898 us ASMovieClipPlay
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to MovieControllerPlay, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASMovieClipPlay(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    MovieControllerPlay(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x0688e8 us ASMovieClipPrevFrame
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to MovieControllerPrevFrame, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASMovieClipPrevFrame(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    MovieControllerPrevFrame(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x068ab8 us ASMovieClipStop
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to MovieControllerStop, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASMovieClipStop(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    MovieControllerStop(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x068938 us ASMovieClipRemoveMovieClip
   WHAT IT DOES: calls virtual slot 9 on the object held at +44 of the source, passes the result to MovieControllerRelease with a flag of 1, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASMovieClipRemoveMovieClip(void *self, unsigned *obj) {
    void *v = (void *)obj[11];
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    MovieControllerRelease(r, 1);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x067e14 us ASMovieClipGetBytesLoaded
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

extern "C" void *ASMovieClipGetBytesLoaded(void *self) {
    new (self) SwgFC;
    return self;
}

/* @implements 0x067e68 us ASMovieClipGetBytesTotal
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
extern "C" void *ASMovieClipGetBytesTotal(void *self) {
    new (self) SwgFC067e68;
    return self;
}

/* @implements 0x069ad0 us ASKeyUP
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
extern "C" void *ASKeyUP(void *self) {
    new (self) SwgFC069ad0;
    return self;
}

/* @implements 0x069b28 us ASKeyDOWN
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
extern "C" void *ASKeyDOWN(void *self) {
    new (self) SwgFC069b28;
    return self;
}

/* @implements 0x069b80 us ASKeyRIGHT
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
extern "C" void *ASKeyRIGHT(void *self) {
    new (self) SwgFC069b80;
    return self;
}

/* @implements 0x069bd8 us ASKeyLEFT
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
extern "C" void *ASKeyLEFT(void *self) {
    new (self) SwgFC069bd8;
    return self;
}

/* @implements 0x069c30 us ASKeySPACE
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
extern "C" void *ASKeySPACE(void *self) {
    new (self) SwgFC069c30;
    return self;
}

/* @implements 0x069c88 us ASKeyBACKSPACE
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
extern "C" void *ASKeyBACKSPACE(void *self) {
    new (self) SwgFC069c88;
    return self;
}

/* @implements 0x069ce0 us ASKeyGetCode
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
extern "C" void *ASKeyGetCode(void *self, unsigned *obj) {
    unsigned *n = (unsigned *)SwgObjectNew(12);
    new (self) SwgFC069ce0(n, obj);
    return self;
}

/* @implements 0x069e08 us ASKeyAddListener
   WHAT IT DOES: calls HandleListInsert with two stack temporaries, the first receiving the sub-object at +40 offset by 364 and the second holding that sub-object's second word, and the object's field at +52, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASKeyAddListener(void *self, unsigned *obj) {
    unsigned L1[4];
    unsigned L2[4];
    unsigned *sub = (unsigned *)(obj[10] + 364);
    L2[0] = sub[1];
    HandleListInsert(L1, sub, L2, (void *)obj[13]);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x06a534 us ASMathE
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
extern "C" void *ASMathE(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a534(n);
    return self;
}

/* @implements 0x06a7b8 us ASMathLOG2E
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
extern "C" void *ASMathLOG2E(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a7b8(n);
    return self;
}

/* @implements 0x06a8f0 us ASMathLN10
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
extern "C" void *ASMathLN10(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a8f0(n);
    return self;
}

/* @implements 0x06aa50 us ASMathPI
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
extern "C" void *ASMathPI(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06aa50(n);
    return self;
}

/* @implements 0x06aecc us ASMathSQRT1_2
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
extern "C" void *ASMathSQRT1_2(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06aecc(n);
    return self;
}

/* @implements 0x06af34 us ASMathSQRT2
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
extern "C" void *ASMathSQRT2(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06af34(n);
    return self;
}

/* @implements 0x066e94 us SwgNameSetNewNode
   WHAT IT DOES: allocates a 20-byte list node and constructs its element (at +16) from the
   source with SwgStringCopy; if the construction throws, the node is freed (SwgHeapFree) and the
   exception rethrown. Returns the node.
   HOW: allocate; try { null-checked construct } catch (...) { free node; throw; }.
   WAITS: no
   entry: a1 = source element; exit: v0 = node. */
extern "C" void *SwgNameSetNewNode(void *unused, void *a1) {
    (void)unused;
    char *n = (char *)SwgHeapAlloc(20);
    try {
        char *p = n + 16;
        if (p) SwgStringCopy(p, a1);
    } catch (...) {
        SwgHeapFree(n);
        throw;
    }
    return n;
}

/* @implements 0x066e1c us ASMemberMapNewNode
   WHAT IT DOES: makes a node of an object's member map (name to value handle) holding a copy of the pair.
   HOW: the library's _M_create_node; the copy of the handle counts one more user.
   WAITS: no
   entry: a0 = tree (unused), a1 = pair; exit: v0 = node */
typedef swg13Pair<const swg13Key, swg13Handle> swg13MemberPair;
extern "C" void *ASMemberMapNewNode(void *tree, const swg13MemberPair &x) {
    typedef swg13Node<swg13MemberPair > Node;
    Node *node = (Node *)swg13HeapAlloc(sizeof(Node));
    try {
        swg13Construct(&node->value, x);
    } catch (...) {
        swg13HeapFree(node);
        throw;
    }
    return node;
}

/* @implements 0x0672b0 us ASSoundSetPan
   WHAT IT DOES: when the object at +228 of the source's child is non-null, calls its virtual slot 23 on the object at +52 and passes that result to its virtual slot 6, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASSoundSetPan(void *self, unsigned *obj) {
    unsigned *s = (unsigned *)((unsigned *)obj[14])[57];
    if (s != 0) {
        void *o = (void *)((unsigned *)obj[13])[0];
        void *r = ((void *(*)(void *))((void **)*(void **)o)[23])(o);
        ((void (*)(void *, void *))((void **)*(void **)s)[6])(s, r);
    }
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x067320 us ASSoundSetVolume
   WHAT IT DOES: when the object at +228 of the source's child is non-null, calls its virtual slot 23 on the object at +52 and passes that result to its virtual slot 8, then clears this object's link through SwgHandleInit. Returns this. */
extern "C" void *ASSoundSetVolume(void *self, unsigned *obj) {
    unsigned *s = (unsigned *)((unsigned *)obj[14])[57];
    if (s != 0) {
        void *o = (void *)((unsigned *)obj[13])[0];
        void *r = ((void *(*)(void *))((void **)*(void **)o)[23])(o);
        ((void (*)(void *, void *))((void **)*(void **)s)[8])(s, r);
    }
    SwgHandleInit(self, 0);
    return self;
}
/* @implements 0x065aa0 us HandleRangeCopyNewTail
   WHAT IT DOES: copy-constructs the handles of [first, last) of a vector into raw storage, skipping null places, and returns the end of the copies.
   HOW: std::uninitialized_copy from the vector's class iterator to a bare pointer; the reference the construct step takes from the iterator is the second register for the source element.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = storage; exit: v0 = storage + (last - first) */
extern "C" swgE::swg12Handle *HandleRangeCopyNewTail(swgE::swg12Iter first, swgE::swg12Iter last, swgE::swg12Handle *out) {
    swgE::swg12Handle *cur = out;
    try {
        for (; first != last; ++first, ++cur) swgE::swg12Construct(&*cur, *first);
        return cur;
    } catch (...) {
        throw;
    }
}

/* @implements 0x0655dc us ASLevelMapEraseSubtree
   WHAT IT DOES: walks a singly linked list of nodes (next at +8, child at +12), recursing into each child and then releasing the node through SwgHeapFree. */
extern "C" void ASLevelMapEraseSubtree(void *self, unsigned *node) {
    while (node != 0) {
        ASLevelMapEraseSubtree(self, (unsigned *)node[3]);
        unsigned *next = (unsigned *)node[2];
        SwgHeapFree(node);
        node = next;
    }
}

/* @implements 0x066f04 us ASHookMapNewNode
   WHAT IT DOES: makes a node of the built-in method map (name to method table entry) holding a copy of the pair.
   HOW: the library's _M_create_node.
   WAITS: no
   entry: a0 = tree (unused), a1 = pair; exit: v0 = node */
typedef swg13Pair<const swg13Key, const swg13HookName *> swg13HookPair;
extern "C" void *ASHookMapNewNode(void *tree, const swg13HookPair &x) {
    typedef swg13Node<swg13HookPair > Node;
    Node *node = (Node *)swg13HeapAlloc(sizeof(Node));
    try {
        swg13Construct(&node->value, x);
    } catch (...) {
        swg13HeapFree(node);
        throw;
    }
    return node;
}
struct HandleElem8 { int a, b; };
struct HandleIter8 {
    HandleElem8 *p;
    HandleElem8 &operator*() const { return *p; }
    HandleIter8 &operator++() { ++p; return *this; }
    bool operator!=(const HandleIter8 &o) const { return p != o.p; }
};
/* @implements 0x0659fc us HandleRangeFill
   WHAT IT DOES: assigns one handle to every element of [first, last) of a vector of handles.
   HOW: std::fill on the vector's class iterator, as WordRangeFill for words: the cursor lives in a stack slot. It returns nothing; the assignment returns a reference, so the reload of the cursor behind the call avoids v0.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = the handle; exit: none */
extern "C" void HandleRangeFill(swgE::swg12Iter first, swgE::swg12Iter last, const swgE::swg12Handle &value) {
    for (; first != last; ++first) *first = value;
}

/* @implements 0x06a820 us ASMathLOG10E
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
extern "C" void *ASMathLOG10E(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a820(n);
    return self;
}

/* @implements 0x06a888 us ASMathLN2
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
extern "C" void *ASMathLN2(void *self) {
    unsigned *n = (unsigned *)SwgObjectNew(16);
    new (self) SwgFC06a888(n);
    return self;
}
struct SwgPmRet { int a, b, c; };
struct SwgPmObj { };
typedef SwgPmRet (SwgPmObj::*SwgPmFn)(int);
/* @implements 0x065d94 us ASSoundObjectHandlerInvoke
   WHAT IT DOES: runs a built-in member of the Sound object: the member function its number selects.
   HOW: slot 43 of ASSoundObjectHandlerVtable. The pointer to member is copied out of the table first (hence the stack slot); the returned handle is built through the hidden result pointer.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = how (0 = read, 1 = write, 2 = call), a3 = the member's table entry; exit: v0 = a0 */
extern "C" swgE::swg12Handle ASSoundObjectHandlerInvoke(swgE::swg12Handler *self, int how, const swgE::swg12Hook *hook) {
    int id = hook->id;
    swgE::swg12Method method = swgE::swg12SoundMethods[id];
    return (self->get()->*method)(how);
}

/* @implements 0x0663f0 us ASMovieClipHandlerInvoke
   WHAT IT DOES: runs a built-in member of a movie clip: the member function its number selects.
   HOW: slot 43 of ASMovieClipHandlerVtable. The pointer to member is copied out of the table first (hence the stack slot); the returned handle is built through the hidden result pointer.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = how (0 = read, 1 = write, 2 = call), a3 = the member's table entry; exit: v0 = a0 */
extern "C" swgE::swg12Handle ASMovieClipHandlerInvoke(swgE::swg12Handler *self, int how, const swgE::swg12Hook *hook) {
    int id = hook->id;
    swgE::swg12Method method = swgE::swg12ClipMethods[id];
    return (self->get()->*method)(how);
}

/* @implements 0x066728 us ASKeyHandlerInvoke
   WHAT IT DOES: runs a built-in member of the Key object: the member function its number selects.
   HOW: slot 43 of ASKeyHandlerVtable. The pointer to member is copied out of the table first (hence the stack slot); the returned handle is built through the hidden result pointer.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = how (0 = read, 1 = write, 2 = call), a3 = the member's table entry; exit: v0 = a0 */
extern "C" swgE::swg12Handle ASKeyHandlerInvoke(swgE::swg12Handler *self, int how, const swgE::swg12Hook *hook) {
    int id = hook->id;
    swgE::swg12Method method = swgE::swg12KeyMethods[id];
    return (self->get()->*method)(how);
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
void swg2bFreeText(void *block, void *allocator) throw() __asm__("SwgHeapFreeNoThrow");
void SwgHandleInit(void *s, int z);
void SwgStringReserve(void *a, void *b);
void f_05c7dcn(void *, unsigned) __asm__("SwgStringReserve");
void SwgStringReplaceSpan(void *a, char *e1, char *e2, char *b, char *e3);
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

/* @implements 0x05da50 us MovieCommandListClear
   WHAT IT DOES: frees each node of the circular list headed at +4 with SwgHeapFree, then makes the
   head self-linked. */
void MovieCommandListClear(char *a0) {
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
   HOW: the same separate-step tag tests as ASMemberKeyEqual (the second tag is re-read after the first test); the last compare goes through an inline bool helper, which gives the andi 0xff and keeps the result in a0.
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

/* @implements 0x05db84 us SwgStringRelease
   WHAT IT DOES: reads the object at the first word of *a0, decrements its counter at -4 inside an
   interrupt-disabled section, and calls SwgHeapFreeNoThrow when the old counter was zero or less. */
void SwgStringRelease(char **a0) {
    G2 g;
    char *s0 = *a0;
    char *s2 = s0 - 12;
    int intr = sceKernelCpuSuspendIntr();
    volatile int *c = (volatile int *)(s0 - 4);
    int s1 = *c;
    *c += -1;
    sceKernelCpuResumeIntr(intr);
    if (s1 <= 0) swg2bFreeText(s2, &g);
}

/* @implements 0x05c8d0 us SwgStringAppend
   WHAT IT DOES: appends one counted string to another.
   HOW: the library's append: the needed length is the sum of both, the string reserves it when its capacity is smaller, and the empty range at its end is replaced by the other string's characters. Both character pointers are read from their strings again after the reserve.
   WAITS: no
   entry: a0 = string, a1 = string to append; exit: none */
static inline unsigned swg09aLength(char *const *s) { return *(unsigned *)(*s - 12); }
static inline unsigned swg09aCapacity(char *const *s) { return *(unsigned *)(*s - 8); }
static inline char *swg09aEnd(char *const *s) { return *s + swg09aLength(s); }
void SwgStringAppend(char **a0, char **a1) {
    unsigned size = swg09aLength(a1);
    unsigned length = size + swg09aLength(a0);
    if (length > swg09aCapacity(a0)) f_05c7dcn(a0, length);
    SwgStringReplaceSpan(a0, swg09aEnd(a0), swg09aEnd(a0), *a1, swg09aEnd(a1));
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

/* @implements 0x05de94 us ASVariableSetMember
   WHAT IT DOES: when the object at +4 of a0 is non-null, copies the pair at a2 into a local
   (taking a reference), calls its virtual slot 45 with a0 as this, and releases the local.
   HOW: the local's scope ends before the result is tested, so the raw result lives across its
   destructor (s0) and 1 / 0 come from branches; the false return is one block shared with the
   null-object exit (its two predecessors keep if-conversion from making an sltu).
   WAITS: no
   entry: a0 = object, a1 = key, a2 = counted pair; exit: v0 = 1 if the call returned nonzero */
int ASVariableSetMember(char *a0, void *a1, Pr *a2) {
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

/* @implements 0x05dbf4 us ASVariableGetMember
   WHAT IT DOES: when the object at +4 of a1 is non-null, asks its virtual slot 44 for a pair,
   stores that pair in the object at a0 (with a reference) or clears a0 through SwgHandleInit.
   HOW: the pair local has no destructor (retail has no landing pad); it is reset explicitly on
   both paths, and the null-object exit shares the SwgHandleInit tail with the null-pair path.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = key; exit: v0 = a0 */
struct Pair05dbf4 { void *object; int *count; };
void *ASVariableGetMember(char *s0, char *a1, void *a2) {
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

/* ---- the player's vectors as the C++ library holds them: elements copied by constructor ----
   Shared by the copies of item selectors and button controllers, and by the vectors of selectors,
   buttons and words. */
namespace swgV {
extern "C" {
void *swg11HeapAlloc(unsigned) __asm__("SwgHeapAlloc");
void swg11HeapFree(void *) __asm__("SwgHeapFree");
void *swg11MoveBytes(void *, const void *, unsigned) throw() __asm__("memmove");
extern char SwgButtonControllerVtable[];
}

/* a range over records of the movie file, copied as a view: its destructor only walks it */
struct swg11Entry { int a, b; };                                            /* 8 bytes */
struct swg11EntryRange {
    swg11Entry *first, *last, *cap;
    swg11EntryRange(const swg11EntryRange &o) : first(o.first), last(o.last), cap(o.cap) {}
    swg11EntryRange &operator=(const swg11EntryRange &o) { first = o.first; last = o.last; cap = o.cap; return *this; }
};
struct swg11Choice { int w[9]; };                                           /* 36 bytes */
struct swg11ChoiceRange {
    swg11Choice *first, *last;
    int count;
    swg11ChoiceRange(const swg11ChoiceRange &o) : first(o.first), last(o.last), count(o.count) {}
    swg11ChoiceRange &operator=(const swg11ChoiceRange &o) { first = o.first; last = o.last; count = o.count; return *this; }
    ~swg11ChoiceRange() { destroy(first, last); }
    static void destroy(swg11Choice *from, swg11Choice *to) { for (swg11Choice *p = from; p != to; ++p) (&*p)->~swg11Choice(); }
};
struct swg11Selector {                                                      /* 56 bytes */
    void *owner;
    void *movie;
    void *record;
    swg11ChoiceRange items;     /* +12 */
    int index;
    int current;
    int hot;
    void *w36;
    int w40;
    int cantPressName, cantPassName, noFocusName;
    static void *operator new(unsigned, void *p) throw() { return p; }
};
struct swg11Button {                                                        /* 44 bytes */
    void *vt;
    const void *command;
    int *cursor;
    void *table;
    swg11EntryRange actions;    /* +16 */
    int flag;
    void *parent;
    swg11Button *prev;
    swg11Button *next;
    static void *operator new(unsigned, void *p) throw() { return p; }
    swg11Button(const swg11Button &o)
        : vt(SwgButtonControllerVtable), command(o.command), cursor(o.cursor), table(o.table), actions(o.actions),
          flag(o.flag), parent(o.parent), prev(o.prev), next(o.next) {}
};

/* the library's iterator: a class around the element pointer */
template <class T> struct swg11Iter {
    T *p;
    swg11Iter(T *const &q) : p(q) {}
    T &operator*() const { return *p; }
    swg11Iter &operator++() { ++p; return *this; }
    swg11Iter operator+(int n) const { return swg11Iter(p + n); }
    swg11Iter operator-(int n) const { return swg11Iter(p - n); }
    int operator-(const swg11Iter &o) const { return p - o.p; }
    bool operator!=(const swg11Iter &o) const { return p != o.p; }
    T *const &base() const { return p; }
};
template <class T> struct swg11Vector {
    int alloc;
    T *first, *last, *cap;
    unsigned size() const { return last - first; }
    swg11Iter<T> begin() { return swg11Iter<T>(first); }
    swg11Iter<T> end() { return swg11Iter<T>(last); }
    T *allocate(unsigned n) { return (T *)swg11HeapAlloc(n * sizeof(T)); }
    void deallocate(T *block) { if (block) swg11HeapFree(block); }
};

/* the library algorithms */
template <class T> static inline void swg11Construct(T *place, const T &x) { new (place) T(x); }
template <class T> static inline void swg11Destroy(swg11Iter<T> from, swg11Iter<T> to) { for (; from != to; ++from) (&*from)->~T(); }
template <class T> static inline T *swg11CopyPtr(T *from, T *to, T *out) {
    for (int n = to - from; n > 0; --n) {
        *out = *from;
        ++from;
        ++out;
    }
    return out;
}
template <class T> static inline T *swg11CopyBackPtr(T *from, T *to, T *out) {
    for (int n = to - from; n > 0; --n) *--out = *--to;
    return out;
}
template <class T> static inline swg11Iter<T> swg11Copy(swg11Iter<T> from, swg11Iter<T> to, swg11Iter<T> out) {
    return swg11Iter<T>(swg11CopyPtr(from.base(), to.base(), out.base()));
}
template <class T> static inline swg11Iter<T> swg11CopyBack(swg11Iter<T> from, swg11Iter<T> to, swg11Iter<T> out) {
    return swg11Iter<T>(swg11CopyBackPtr(from.base(), to.base(), out.base()));
}
template <class T> static inline swg11Iter<T> swg11Erase(swg11Vector<T> *v, swg11Iter<T> first, swg11Iter<T> last) {
    swg11Iter<T> i(swg11Copy(last, v->end(), first));
    swg11Destroy(i, v->end());
    v->last = v->last - (last - first);
    return first;
}

/* the same on plain words, which the library moves as a block */
struct swg11Word {
    int value;
    swg11Word(int v) : value(v) {}
    static void *operator new(unsigned, void *p) throw() { return p; }
};
static inline int *swg11CopyWordsPtr(const int *from, const int *to, int *out) {
    swg11MoveBytes(out, from, sizeof(int) * (to - from));
    return out + (to - from);
}
static inline int *swg11CopyWordsBackPtr(const int *from, const int *to, int *out) {
    const int n = to - from;
    swg11MoveBytes(out - n, from, sizeof(int) * n);
    return out - n;
}
static inline swg11Iter<int> swg11CopyWords(swg11Iter<int> from, swg11Iter<int> to, swg11Iter<int> out) {
    return swg11Iter<int>(swg11CopyWordsPtr(from.base(), to.base(), out.base()));
}
static inline swg11Iter<int> swg11CopyWordsBack(swg11Iter<int> from, swg11Iter<int> to, swg11Iter<int> out) {
    return swg11Iter<int>(swg11CopyWordsBackPtr(from.base(), to.base(), out.base()));
}
static inline void swg11ConstructWord(int *place, const int &x) { new (place) swg11Word(x); }
static inline void swg11DestroyWords(swg11Iter<int>, swg11Iter<int>) {}

/* out of line, one per element type; the last argument is the library's empty tag */
enum { swg11NotTrivial = 0 };
swgE::swg12Iter swg11CopyNewHandles(swgE::swg12Iter from, swgE::swg12Iter to, swgE::swg12Iter out, int) __asm__("HandleRangeCopyNewIter");
void swg11FillWords(swg11Iter<int> from, swg11Iter<int> to, const int &x) throw() __asm__("WordRangeFill");
int *swg11FillNewWordsPtr(int *out, unsigned n, const int &x) throw() __asm__("WordRangeFillNew");
swg11Iter<int> swg11FillNewWords(swg11Iter<int> out, unsigned n, const int &x) throw() __asm__("SwgClipRangeFillNew");
}

/* ---- swg2c ---- */
/* TU 117 fragment swg2c: retail 0x05df24..0x061cc8 (the Flash/ActionScript player range,
   C++ with exceptions). Shared-pointer style copy and release helpers, list and vector
   helpers, and the ASContextImpl property hook trace and insert wrappers. Callees outside
   this fragment are declared extern "C" with their retail addresses. */

namespace swg2c {

extern "C" {

extern char ASStringVtable[];
extern char kASWarnTooFewArguments[];
extern char kASWarnArgumentMismatch[];

void *SwgHeapAlloc(void *);
void SwgHeapFree(void *);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgHandleReset(char *);
void SwgStringRelease(void *);
char *SwgClipVectorErase(char *, char *, char *, int);
void SwgClipVectorFillInsert(char *, char *, int, int);
void SwgStringMutate(void *, unsigned, unsigned, unsigned);
void *memmove(void *, const void *, unsigned);
int iprintf(const char *, ...);
void _Unwind_Resume(void *);
void *HandleListNewNode(void *, void *);
void *WordListNewNode(void *, void *);
unsigned char TaggedIteratorLess(char *, void *);
void SwgObjectDelete(void *);

/* @implements 0x061c7c us HandleRangeCopyNewIter
   WHAT IT DOES: std::uninitialized_copy over vector iterators for counted handles (8 bytes): copy-constructs [first, last) at out, counting each one up, and returns the end of the copies.
   HOW: the library loop on class iterators; its try block leaves no code, but keeps the instructions of the loop in their blocks.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = out; exit: v0 = end of the copies */
swgE::swg12Iter HandleRangeCopyNewIter(swgE::swg12Iter first, swgE::swg12Iter last, swgE::swg12Iter out) {
    swgE::swg12Iter cur(out);
    try {
        for (; first != last; ++first, ++cur) swgE::swg12Construct(&*cur, *first);
        return cur;
    } catch (...) { throw; }
}

/* @implements 0x060ac4 us SwgStringLeakHard
   WHAT IT DOES: basic_string::_M_leak_hard: gives the string a buffer of its own when it shares one, then marks the buffer as handed out (count -1).
   HOW: the shared test is a value of its own (_M_is_shared), so the branch tests a flag, which carries no guess about its sign: the call is then the unlikely arm and goes after the return.
   WAITS: no
   entry: a0 = string; exit: none */
struct Rep060ac4 { unsigned length, capacity; int refs; };
static inline int isShared060ac4(const char *data) { return ((const Rep060ac4 *)data - 1)->refs > 0; }
void SwgStringLeakHard(char **s) {
    int shared = isShared060ac4(*s);
    if (shared) SwgStringMutate(s, 0, 0, 0);
    ((Rep060ac4 *)*s - 1)->refs = -1;
}

/* @implements 0x05f4d0 us ASLevelMapConstruct
   WHAT IT DOES: constructs an empty red-black tree header (the map's) in place: allocates the
   24-byte header node (stored at +4), sets the node count at +8 to 0 and makes the node empty
   (color 0, no parent, left and right pointing at itself). Same as ASHookMapConstruct with a bigger node.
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
void ASLevelMapConstruct(char *self) {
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

/* @implements 0x061be0 us WordVectorAllocateAndCopy
   WHAT IT DOES: vector<int>::_M_allocate_and_copy: allocates room for n words, copies [first, last) into it and returns the block.
   HOW: the copy is the library's trivial one, a memmove of the range's bytes, whose length is worked out after the allocation.
   WAITS: no
   entry: a0 = vector, a1 = n, a2 = first, a3 = last; exit: v0 = block */
static inline int *copyWords061be0(const int *first, const int *last, int *result) {
    memmove(result, first, sizeof(int) * (last - first));
    return result + (last - first);
}
void *WordVectorAllocateAndCopy(void *self, unsigned n, const int *first, const int *last) {
    (void)self;
    int *result = (int *)SwgHeapAlloc((void *)(n * sizeof(int)));
    copyWords061be0(first, last, result);
    return result;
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

/* @implements 0x05e264 us ASPropertyHookCheckArgNum
   WHAT IT DOES: property hook trace: reports the value at +8 of the object through iprintf,
   choosing the format from the sign of that value and whether it matches the argument. */
void ASPropertyHookCheckArgNum(char *self, int a1) {
    char **t = (char **)self;
    int v1 = *(int *)(self + 8);
    int lim = -v1 - 1;
    int v0 = a1 < lim;
    if (v1 < 0) {
        if (v0) iprintf(kASWarnTooFewArguments, *t, -v1, a1);
    } else {
        if (v1 != a1) iprintf(kASWarnArgumentMismatch, *t, v1, a1);
    }
}

/* @implements 0x05f6a8 us SwgClipVectorResize
   WHAT IT DOES: vector<Clip *>::resize: brings a vector of words to n elements, new ones being copies of x.
   HOW: a smaller size erases from first + n to the end, any other size inserts the missing copies at the end (SwgClipVectorFillInsert). The erase takes the vector and the range only.
   WAITS: no
   entry: a0 = vector, a1 = new element count, a2 = the filler (by address); exit: none */
char *VectorErase05f6a8(char *self, char *first, char *last) __asm__("SwgClipVectorErase");
void SwgClipVectorResize(char *self, unsigned i, int x) {
    int *end = *(int **)(self + 8);
    int *begin = *(int **)(self + 4);
    unsigned count = end - begin;
    if (i < count) VectorErase05f6a8(self, (char *)(begin + i), (char *)end);
    else SwgClipVectorFillInsert(self, (char *)end, (int)(i - count), x);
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

/* @implements 0x05f708 us SwgClipVectorErase
   WHAT IT DOES: erases the range from the second pointer up to the third from the vector (the
   first argument): moves the tail down with memmove, then lowers the end pointer at +8 by the
   erased byte count rounded to whole words; returns the first pointer. */
char *SwgClipVectorErase(char *self, char *pos, char *end, int x) {
    (void)x;
    char *v = *(char **)(self + 8);
    memmove(pos, end, (unsigned)(v - end));
    int n = (((int)(end - pos)) >> 2) << 2;
    *(char **)(self + 8) = *(char **)(self + 8) - n;
    return pos;
}

/* @implements 0x05df80 us ASMemberKeyEqual
   WHAT IT DOES: equality of two tagged iterator values: when both tags at +4 are valid (not -1)
   they are equal if the tags are equal; when exactly one is -1 they differ; when both are -1 the
   words at +12 are compared.
   HOW: the tag test is spelled as separate steps, so the second tag is re-read after the first
   test, as retail does.
   WAITS: no
   entry: a0, a1 = the two values; exit: v0 = 1 when equal. */
struct TagVal05df80 { int pad; int tag; int pad2; int x; };
bool ASMemberKeyEqual(TagVal05df80 *self, TagVal05df80 *o) {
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

/* @implements 0x05f56c us SwgClipMapFind
   WHAT IT DOES: map find-position: lower-bound search on the tree under the header (word +4 of
   the map) for the key at a2; stores the found node into the result iterator, or the header
   (end) when the key is absent or less than the node's key, and returns the iterator.
   HOW: library loop (bool functor in a local, tested negated), then the iterator temporaries
   j and end (address-taken, so both live in the stack frame) and the j == end || key < key(j)
   test.
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
FindIter SwgClipMapFind(FindMap *map, const unsigned *key) {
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

/* @implements 0x05f5dc us ASLevelMapFind
   WHAT IT DOES: map find-position: lower-bound search on the tree under the header (word +4 of
   the map) for the key at a2; stores the found node into the result iterator, or the header
   (end) when the key is absent or less than the node's key, and returns the iterator. Identical bytes to SwgClipMapFind (a second instantiation).
   HOW: library loop (bool functor in a local, tested negated), then the iterator temporaries
   j and end (address-taken, so both live in the stack frame) and the j == end || key < key(j)
   test.
   WAITS: no
   entry: a0 = result iterator, a1 = map, a2 = key pointer; exit: v0 = a0. */
FindIter ASLevelMapFind(FindMap *map, const unsigned *key) {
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


/* @implements 0x0613e8 us MovieCommandListInsert
   WHAT IT DOES: same node insertion as HandleListInsert, allocating through WordListNewNode instead of
   HandleListNewNode: builds a node from the two arguments, links it before the node the third argument
   points to, stores it into the first argument and returns that. */
char *MovieCommandListInsert(char *self, void *a1, char **pp, void *a3) {
    char *n = (char *)WordListNewNode(a1, a3);
    *(char **)n = *pp;
    *(char **)(n + 4) = *(char **)(*pp + 4);
    *(char **)(*(char **)(*pp + 4)) = n;
    *(char **)(*pp + 4) = n;
    *(char **)self = n;
    return self;
}

/* @implements 0x05dff0 us ASMemberMapLowerBound
   WHAT IT DOES: map lower_bound over a tree whose node test is the out-of-line key comparison TaggedIteratorLess: walks from the root of the second argument's header (+4); when the test is false it keeps the node and goes left, when true it goes right; stores the last kept node (the header when none) into the first argument and returns that.
   HOW: the library loop of rule 9 (`lt` kept in a local, the negated test first); the test result is a byte (`unsigned char lt`) taken from the int-returning call, which gives retail's `andi 0xff`.
   WAITS: no
   entry: a0 = result slot, a1 = the tree owner, a2 = key; exit: v0 = a0, *a0 = the node. */
int f_05dcb8b(char *, void *) __asm__("TaggedIteratorLess");
char *ASMemberMapLowerBound(char *self, char *a1, void *a2) {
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
int ASContextFrameFromValue(void *, void *, void *);
void MovieControllerGotoFrame(void *, void *);
void MovieControllerPlay(void *);
extern char ASIntegerVtable[];
extern char ASFloatVtable[];
extern char ASBooleanVtable[];
int MovieControllerGetShownFrame(void *) __asm__("_ZNK3swg15MovieController13GetShownFrameEv");
void MovieControllerGetPosition(void *, float *, float *) __asm__("_ZNK3swg15MovieController11GetPositionEPfS1_");
void MovieControllerSetPosition(void *, float *, float *) __asm__("_ZN3swg15MovieController11SetPositionEPKfS2_");
double atan2(double, double);
double pow(double, double);
void ASContextSwapClipDepths(void *, void *, int);
void ASContextSetClipDepth(void *, void *, int);
int MovieTestBit(void *, int) __asm__("_ZN3swg5Movie7TestBitEa");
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
double acos(double);
double asin(double);
double atan(double);
double ceil(double);
double cos(double);
double exp(double);
double floor(double);
double log(double);
double sin(double);
double sqrt(double);
double tan(double);
}

inline double vc(char *obj) {
    void *a = **(void ***)(obj + 52);
    return ((double (*)(void *))((void **)*(void **)a)[24])(a);
}

extern "C" {
int MovieControllerGetFrameCount(void *) __asm__("_ZNK3swg15MovieController13GetFrameCountEv");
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

double acos(double);
double asin(double);
double atan(double);
double ceil(double);
double cos(double);
double exp(double);
double floor(double);
double log(double);
double sin(double);
double sqrt(double);
double tan(double);

/* @implements 0x0671b0 us ASSoundGetPan
   WHAT IT DOES: builds a 12-byte integer value object (vtable ASIntegerVtable) holding the result of a virtual call on the object at +228 of the one at +56 (0 when absent) and stores it into the returned reference through SwgHandleInit. */
Ref0 ASSoundGetPan(char *obj) {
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

/* @implements 0x067230 us ASSoundGetVolume
   WHAT IT DOES: builds a 12-byte integer value object (vtable ASIntegerVtable) holding the result of a virtual call on the object at +228 of the one at +56 (0 when absent) and stores it into the returned reference through SwgHandleInit. */
Ref0 ASSoundGetVolume(char *obj) {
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

/* @implements 0x0694bc us ASMovieClipGetXMouse
   WHAT IT DOES: builds a 16-byte double value object (vtable ASFloatVtable) from a float field of the object at +56 and stores it into the returned reference through SwgHandleInit. */
Ref0 ASMovieClipGetXMouse(char *obj) {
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

/* @implements 0x069738 us ASMovieClipGetYMouse
   WHAT IT DOES: builds a 16-byte double value object (vtable ASFloatVtable) from a float field of the object at +56 and stores it into the returned reference through SwgHandleInit. */
Ref0 ASMovieClipGetYMouse(char *obj) {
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

/* @implements 0x0681cc us ASMovieClipGotoAndStop
   WHAT IT DOES: calls virtual slot 9 on the object at +44, converts through ASContextFrameFromValue and MovieControllerGotoFrame (and MovieControllerPlay in the second form), then clears the returned reference through SwgHandleInit; returns the result slot. */
void *ASMovieClipGotoAndStop(void *self, char *obj) {
    void *v = *(void **)(obj + 44);
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    int t = ASContextFrameFromValue(*(void **)(obj + 40), r, *(void **)(obj + 52));
    MovieControllerGotoFrame(r, &t);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x06a958 us ASMathMax
   WHAT IT DOES: asks a virtual predicate on the object at +52 and returns a reference-counted handle copy of either its first or its second handle (offset 0 or 8), incrementing the refcount. */
H ASMathMax(char *obj) {
    char *p = *(char **)(obj + 52);
    void *a = *(void **)p;
    int r = ((int (*)(void *, int))((void **)*(void **)a)[40])(a, *(int *)(p + 8));
    const H &s = r ? *(H *)*(char **)(obj + 52) : *(H *)(*(char **)(obj + 52) + 8);
    return s;
}

/* @implements 0x06a9d4 us ASMathMin
   WHAT IT DOES: asks a virtual predicate on the object at +52 and returns a reference-counted handle copy of either its first or its second handle (offset 0 or 8), incrementing the refcount. */
H ASMathMin(char *obj) {
    char *p = *(char **)(obj + 52);
    void *a = *(void **)p;
    int r = ((int (*)(void *, int))((void **)*(void **)a)[39])(a, *(int *)(p + 8));
    const H &s = r ? *(H *)*(char **)(obj + 52) : *(H *)(*(char **)(obj + 52) + 8);
    return s;
}

/* @implements 0x06aba4 us ASMathRandom
   WHAT IT DOES: allocates a 16-byte double value object whose value comes from drand48 and stores it into the returned reference, with a delete cleanup if the constructor throws. */
Ref ASMathRandom(void) {
    Ref r(new Num);
    return r;
}

/* @implements 0x066f5c us SwgClipMapNewNode
   WHAT IT DOES: makes a node of the machine's clip map (clip to its name and script object) holding a copy of the pair.
   HOW: the library's _M_create_node; the copy of the handle counts one more user.
   WAITS: no
   entry: a0 = tree (unused), a1 = pair; exit: v0 = node */
typedef swgF::swg13Pair<swgF::swg13Clip *const, swgF::swg13Entry> swg13ClipPair;
void *SwgClipMapNewNode(void *tree, const swg13ClipPair &x) {
    typedef swgF::swg13Node<swg13ClipPair > Node;
    Node *node = (Node *)swgF::swg13HeapAlloc(sizeof(Node));
    try {
        swgF::swg13Construct(&node->value, x);
    } catch (...) {
        swgF::swg13HeapFree(node);
        throw;
    }
    return node;
}

/* @implements 0x068148 us ASMovieClipGotoAndPlay
   WHAT IT DOES: calls virtual slot 9 on the object at +44, converts through ASContextFrameFromValue and MovieControllerGotoFrame (and MovieControllerPlay in the second form), then clears the returned reference through SwgHandleInit; returns the result slot. */
void *ASMovieClipGotoAndPlay(void *self, char *obj) {
    void *v = *(void **)(obj + 44);
    void *r = ((void *(*)(void *))((void **)*(void **)v)[9])(v);
    int t = ASContextFrameFromValue(*(void **)(obj + 40), r, *(void **)(obj + 52));
    MovieControllerGotoFrame(r, &t);
    MovieControllerPlay(r);
    SwgHandleInit(self, 0);
    return self;
}

/* @implements 0x06a0c4 us ASMathAcos
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathAcos(char *obj) {
    Ref r(new NumD(acos(vc(obj))));
    return r;
}

/* @implements 0x06a178 us ASMathAsin
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathAsin(char *obj) {
    Ref r(new NumD(asin(vc(obj))));
    return r;
}

/* @implements 0x06a22c us ASMathAtan
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathAtan(char *obj) {
    Ref r(new NumD(atan(vc(obj))));
    return r;
}

/* @implements 0x06a3cc us ASMathCeil
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathCeil(char *obj) {
    Ref r(new NumD(ceil(vc(obj))));
    return r;
}

/* @implements 0x06a480 us ASMathCos
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathCos(char *obj) {
    Ref r(new NumD(cos(vc(obj))));
    return r;
}

/* @implements 0x06a59c us ASMathExp
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathExp(char *obj) {
    Ref r(new NumD(exp(vc(obj))));
    return r;
}

/* @implements 0x06a650 us ASMathFloor
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathFloor(char *obj) {
    Ref r(new NumD(floor(vc(obj))));
    return r;
}

/* @implements 0x06a704 us ASMathLog
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathLog(char *obj) {
    Ref r(new NumD(log(vc(obj))));
    return r;
}

/* @implements 0x06ad64 us ASMathSin
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathSin(char *obj) {
    Ref r(new NumD(sin(vc(obj))));
    return r;
}

/* @implements 0x06ae18 us ASMathSqrt
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathSqrt(char *obj) {
    Ref r(new NumD(sqrt(vc(obj))));
    return r;
}

/* @implements 0x06af9c us ASMathTan
   WHAT IT DOES: Math function wrapper: applies a libm routine to the double returned by virtual slot 24 of the object at +52 and returns it as a new double value object in the returned reference. */
Ref ASMathTan(char *obj) {
    Ref r(new NumD(tan(vc(obj))));
    return r;
}

/* @implements 0x067d60 us ASMovieClipGetFramesLoaded
   WHAT IT DOES: calls virtual slot 9 on the object at +44, passes it to MovieControllerGetFrameCount and returns the integer in a new 12-byte value object stored in the returned reference. */
Ref ASMovieClipGetFramesLoaded(char *obj) {
    void *x = vc9(obj);
    Ref r(new NumI(MovieControllerGetFrameCount(x)));
    return r;
}

/* @implements 0x069248 us ASMovieClipGetTotalFrames
   WHAT IT DOES: calls virtual slot 9 on the object at +44, passes it to MovieControllerGetFrameCount and returns the integer in a new 12-byte value object stored in the returned reference. */
Ref ASMovieClipGetTotalFrames(char *obj) {
    void *x = vc9(obj);
    Ref r(new NumI(MovieControllerGetFrameCount(x)));
    return r;
}

/* @implements 0x0676d0 us ASMovieClipGetCurrentFrame
   WHAT IT DOES: calls virtual slot 9 on the object at +44, passes it to MovieControllerGetShownFrame, adds 1 and returns the integer in a new 12-byte value object stored in the returned reference. */
Ref ASMovieClipGetCurrentFrame(char *obj) {
    void *x = vc9(obj);
    Ref r(new NumI(MovieControllerGetShownFrame(x) + 1));
    return r;
}
/* @implements 0x069d48 us ASKeyIsDown
   WHAT IT DOES: builds a 12-byte byte-value object (vtable ASBooleanVtable) from MovieTestBit applied to the field at +56 and the byte result of virtual slot 22 of the object at +52. */
Ref ASKeyIsDown(char *obj) {
    Ref r(new NumB(MovieTestBit(*(void **)(obj + 56), (char)((int (*)(void *))((void **)*(void **)**(void ***)(obj + 52))[23])(**(void ***)(obj + 52)))));
    return r;
}

/* @implements 0x068b08 us ASMovieClipSwapDepths
   WHAT IT DOES: dispatches on a virtual result of the object at +52: calls ASContextSwapClipDepths when nonzero, otherwise ASContextSetClipDepth with another virtual result, then clears the returned reference. */
void *ASMovieClipSwapDepths(void *self, char *obj) {
    void *x = vc9(obj);
    void *a = **(void ***)(obj + 52);
    int r = ((int (*)(void *))((void **)*(void **)a)[9])(a);
    if (r) {
        ASContextSwapClipDepths(*(void **)(obj + 40), x, r);
    } else {
        void *b = **(void ***)(obj + 52);
        ASContextSetClipDepth(*(void **)(obj + 40), x, ((int (*)(void *))((void **)*(void **)b)[23])(b));
    }
    SwgHandleInit(self, 0);
    return self;
}
/* @implements 0x06a2e0 us ASMathAtan2
   WHAT IT DOES: binary Math function wrapper (atan2 or pow): applies it to the doubles from virtual slot 24 of the two objects at +52 and returns a new double value object in the returned reference. */
Ref ASMathAtan2(char *obj) {
    Ref r(new NumD(atan2(vc(obj), vc2(obj))));
    return r;
}

/* @implements 0x06aab8 us ASMathPow
   WHAT IT DOES: binary Math function wrapper (atan2 or pow): applies it to the doubles from virtual slot 24 of the two objects at +52 and returns a new double value object in the returned reference. */
Ref ASMathPow(char *obj) {
    Ref r(new NumD(pow(vc(obj), vc2(obj))));
    return r;
}

/* @implements 0x0692fc us ASMovieClipAccessVisible
   WHAT IT DOES: clip property "_visible": read, a new boolean value of the clip's flag; written, the flag is set from the first argument (slot 22) and an empty handle returned.
   HOW: one return per arm, each building its handle.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = 0 to read; exit: v0 = a0 */
Ref ASMovieClipAccessVisible(char *obj, int how) {
    swgF::swg13Clip *clip = (swgF::swg13Clip *)vc9(obj);
    if (how == 0) return Ref(new NumB(clip->visible));
    clip->visible = ((swgF::swg13Hooked *)obj)->args[0]->toBool();
    return Ref(0);
}
/* @implements 0x0693c0 us ASMovieClipAccessX
   WHAT IT DOES: clip property "_x": read, a new number value of the clip's x; written, x is set from the first argument (slot 24), y kept, and an empty handle returned.
   HOW: one return per arm, each building its handle, as ASMovieClipAccessXScale.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = 0 to read; exit: v0 = a0 */
Ref ASMovieClipAccessX(char *obj, int how) {
    void *clip = vc9(obj);
    float x, y;
    MovieControllerGetPosition(clip, &x, &y);
    if (how == 0) return Ref(new NumD(x));
    float value = (float)vc(obj);
    MovieControllerSetPosition(clip, &value, &y);
    return Ref(0);
}
/* @implements 0x06963c us ASMovieClipAccessY
   WHAT IT DOES: clip property "_y": read, a new number value of the clip's y; written, y is set from the first argument (slot 24), x kept, and an empty handle returned.
   HOW: one return per arm, each building its handle, as ASMovieClipAccessXScale.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = 0 to read; exit: v0 = a0 */
Ref ASMovieClipAccessY(char *obj, int how) {
    void *clip = vc9(obj);
    float x, y;
    MovieControllerGetPosition(clip, &x, &y);
    if (how == 0) return Ref(new NumD(y));
    float value = (float)vc(obj);
    MovieControllerSetPosition(clip, &x, &value);
    return Ref(0);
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
void SwgStringCopy(Str *, Str *) throw();
void SwgStringAppend(Str *, Str *);
struct G2 { int w[4]; ~G2() {} };
/* COW string handle: the data pointer; the inline destructor drops the rep's reference. */
struct Str {
    char *p;
    Str() {}
    Str(Str &a) { SwgStringCopy(this, &a); }
    Str(const Str &a) { SwgStringCopy(this, (Str *)&a); }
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

/* @implements 0x05e7bc us ASHookMapLowerBound
   WHAT IT DOES: descends the tree from the root comparing keys with TaggedIteratorLess, going left when the node is not less than the key, and stores the lowest node not less than the key in *out (lower bound). */
char *ASHookMapLowerBound(char **out, char *tree, void *key) {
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

/* @implements 0x05fbdc us ASVariableEnumerateNames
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
void ASVariableEnumerateNames(void *self, char *s) {
    int *p = (int *)SwgObjectNew(8);
    new (self) Ctor05fbdc(s, p);
}

/* @implements 0x05fc60 us ASVariableEnumerateValues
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
void ASVariableEnumerateValues(void *self, char *s) {
    int *p = (int *)SwgObjectNew(8);
    new (self) Ctor05fc60(s, p);
}

void *memcpy(void *, const void *, unsigned);
char *SwgStringNewRep(unsigned);
char *SwgStringClone(unsigned *, void *, unsigned);


/* the head of a string's characters */
struct Swg10Rep {
    unsigned length, capacity;
    int refs;
    char *data() { return (char *)(this + 1); }
};
Swg10Rep *Swg10NewRep(unsigned capacity, const void *alloc) __asm__("SwgStringNewRep");
void *Swg10CopyChars(void *, const void *, unsigned) throw() __asm__("memcpy");

/* @implements 0x05e404 us SwgStringClone
   WHAT IT DOES: makes a copy of a string's characters with room for some more (the library's _M_clone): a block that has to grow past a page gets at least twice the old capacity.
   HOW: the library's text: a new head for the wanted size, the characters, the length and the end mark. The two size tests are joined without a branch. The copy is guarded and cannot throw, so its handler leaves no code but keeps the compiler from moving anything between the blocks.
   WAITS: no
   entry: a0 = head of the characters, a1 = allocator, a2 = extra room; exit: v0 = the new characters */
char *SwgStringClone(unsigned *s, void *alloc, unsigned extra) {
    Swg10Rep *rep = (Swg10Rep *)s;
    unsigned wanted = rep->length + extra;
    Swg10Rep *made;
    if ((wanted > rep->capacity) & (wanted > 4067))
        made = Swg10NewRep(wanted > 2 * rep->capacity ? wanted : 2 * rep->capacity, alloc);
    else
        made = Swg10NewRep(wanted, alloc);
    if (rep->length) {
        try {
            Swg10CopyChars(made->data(), rep->data(), rep->length);
        } catch (...) {
            SwgHeapFreeNoThrow(made, alloc);
            throw;
        }
    }
    made->length = rep->length;
    made->data()[rep->length] = 0;
    return made->data();
}

/* @implements 0x05a578 us SwgStringConcat
   WHAT IT DOES: copies the first string into the result and appends the second with SwgStringAppend, returning the result (string concatenation). */
Str SwgStringConcat(Str &a, Str &b) {
    Str r(a);
    SwgStringAppend(&r, &b);
    return r;
}

/* drops one reference of a string's characters (count at -4) and says whether it was the last; the test comes back as a
   bool, so the caller's branch is a test of a flag */
static inline bool Swg10DropReference(char *text) {
    int intr = sceKernelCpuSuspendIntr();
    volatile int *refs = (volatile int *)(text - 4);
    int old = *refs;
    *refs += -1;
    sceKernelCpuResumeIntr(intr);
    return old <= 0;
}

/* the library's _M_refcopy: a throw() function, so only its two interrupt calls sit in an exception-specification region */
static inline char *Swg10ShareText(char *text) throw() {
    int intr = sceKernelCpuSuspendIntr();
    volatile int *refs = (volatile int *)(text - 4);
    int old = *refs; (void)old;
    *refs += 1;
    sceKernelCpuResumeIntr(intr);
    return text;
}

/* @implements 0x05e4a8 us SwgStringCopy
   WHAT IT DOES: copy constructor of the counted string: shares the source's characters, or clones them when they are marked unshareable (negative count).
   HOW: the library's _M_grab with its three allocator temporaries; the sharing arm is an inlined throw() function (as in SwgStringAssign), the function itself has no exception specification.
   WAITS: no
   entry: a0 = new string, a1 = source; exit: none */
void Swg10CopyString(Str *out, Str *a) __asm__("SwgStringCopy");
void Swg10CopyString(Str *out, Str *a) {
    G2 g; G2 g1; G2 g2;
    char *text = a->p;
    char *rep = text - 12;
    char *r;
    if (*(int *)(rep + 8) < 0) r = SwgStringClone((unsigned *)rep, &g, 0);
    else r = Swg10ShareText(text);
    out->p = r;
}

extern char kSwgStringCheckText[];
void __throw_out_of_range(const char *) __asm__("_ZSt20__throw_out_of_rangePKc");
char *SwgStringNewRepFromSubstring(char *, char *, void *, int);

static inline unsigned swg09bLength(char *const *s) { return *(unsigned *)(*s - 12); }
static inline char *swg09bCheck(char *const *s, unsigned pos) {
    if (pos > swg09bLength(s)) __throw_out_of_range(kSwgStringCheckText);
    return *s + pos;
}
static inline char *swg09bFold(char *const *s, unsigned pos, unsigned n) {
    bool fits = n < swg09bLength(s) - pos;
    unsigned count = fits ? n : swg09bLength(s) - pos;
    return *s + pos + count;
}

/* @implements 0x05bf40 us SwgStringFromPart
   WHAT IT DOES: constructs a string from a part of another: n characters from pos, or those up to its end when there are fewer.
   HOW: the library's substring constructor: the checked start (which raises "basic_string::_M_check" past the end) and the clamped end are the range the new characters are built from (SwgStringNewRepFromSubstring). Two allocator temporaries, the first handed to that call.
   WAITS: no
   entry: a0 = string to build, a1 = source, a2 = pos, a3 = n; exit: none */
void SwgStringFromPart(char **out, char **src, unsigned pos, unsigned n) {
    G2 g; G2 g0;
    *out = SwgStringNewRepFromSubstring(swg09bCheck(src, pos), swg09bFold(src, pos, n), &g, 0);
}


typedef Holder (*VF1e1b4)(char *self, char *obj, int a2, int cnt, int beg);
/* @implements 0x05e1b4 us ASVariableCallMethod
   WHAT IT DOES: asks the object's owner (virtual call at +184) to look up a reference-counted pair for the given range; if found, stores it in the output with its count incremented, otherwise initialises the output as empty with SwgHandleInit. */
int *ASVariableCallMethod(int *out, char *obj, int k, char *r) {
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
extern char kSwgStringReplaceText[];
void __throw_length_error(const char *) __asm__("_ZSt20__throw_length_errorPKc");
void SwgStringMutate(char **, int, int, unsigned);
/* @implements 0x05c950 us SwgStringReplaceSpan
   WHAT IT DOES: replaces the character range [b,e) of a string with the source range [sb,se): throws via __throw_length_error when the new length is too large, resizes the gap with SwgStringMutate and copies the source in with memcpy.
   The limit is a local (libstdc++'s `__dmax = max_size(); if (__dmax <= __dnew)`): fold cannot
   canonicalise it to `0x3ffffffb < n`, and cse's constant gives sltu with 0x3ffffffc + beqz. */
char **SwgStringReplaceSpan(char **s, char *b, char *e, char *sb, char *se) {
    unsigned n = se - sb;
    unsigned olen = e - b;
    unsigned dmax = 0x3ffffffc;
    if (dmax <= n) __throw_length_error(kSwgStringReplaceText);
    int off = b - *s;
    SwgStringMutate(s, off, olen, n);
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
/* @implements 0x05dd24 us ASHookMapFind
   WHAT IT DOES: tree find: takes the lower bound of the key with TaggedIteratorLess, and returns the header (end) if no node matches or the key is less than the found node, else the found node.
   HOW: the library loop of SwgClipMapFind with the out-of-line key compare (byte result), then iterator temporaries j and end in the frame; the end iterator of the result is built again from the re-read header (a fresh FindIter), not copied from the temporary.
   WAITS: no
   entry: a0 = result iterator, a1 = tree owner, a2 = key; exit: v0 = a0 */
int f_05dcb8c(void *, void *) __asm__("TaggedIteratorLess");
FindIter ASHookMapFind(FindMap *tree, void *key) {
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

/* @implements 0x05dddc us ASMemberMapFind
   WHAT IT DOES: tree find: takes the lower bound of the key with TaggedIteratorLess, and returns the header (end) if no node matches or the key is less than the found node, else the found node.
   HOW: the library loop of SwgClipMapFind with the out-of-line key compare (byte result), then iterator temporaries j and end in the frame; the end iterator of the result is built again from the re-read header (a fresh FindIter), not copied from the temporary.
   WAITS: no
   entry: a0 = result iterator, a1 = tree owner, a2 = key; exit: v0 = a0 */
FindIter ASMemberMapFind(FindMap *tree, void *key) {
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

extern char kASTextEmpty[];
extern char kSwgStringTerminal[];
typedef Str (*VFs)(char *);
/* the counted string as the library writes it: the record in front of the characters gives itself back, which cannot throw */
void swg08FreeText(void *record, void *allocator) throw() __asm__("SwgHeapFreeNoThrow");
static inline int swg08AddAtomic(volatile int *count, int change) {
    int intr = sceKernelCpuSuspendIntr();
    int old = *count;
    *count += change;
    sceKernelCpuResumeIntr(intr);
    return old;
}
struct swg08TextRecord {
    unsigned length, capacity;
    int refs;
    void dispose(const G2 &a) { if (swg08AddAtomic(&refs, -1) <= 0) swg08FreeText(this, (void *)&a); }
};
struct swg08Text {
    char *p;
    swg08Text(const swg08Text &o);
    ~swg08Text() { G2 g; ((swg08TextRecord *)(p - 12))->dispose(g); }
};
/* the machine's scope chain as this function reads it */
struct swg08Value {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20();
    virtual swg08Text toString();               /* 21 */
};
struct swg08Handle { swg08Value *object; int *refs; swg08Value *operator->() const { return object; } };
struct swg08Link { swg08Link *next, *prev; };
struct swg08Node : swg08Link { swg08Handle value; };
struct swg08Iter {
    swg08Link *node;
    swg08Iter(swg08Link *n) : node(n) {}
    swg08Iter(const swg08Iter &o) : node(o.node) {}
    swg08Iter &operator--() { node = node->prev; return *this; }
    swg08Handle &operator*() const { return ((swg08Node *)node)->value; }
};
struct swg08List {
    int alloc;
    swg08Link *head;
    bool empty() const { return head->next == head; }
    swg08Iter end() { return swg08Iter(head); }
    swg08Handle &back() { swg08Iter tmp = end(); --tmp; return *tmp; }
};
static inline char *swg08Chars(const swg08Text &s) { s.p[*(unsigned *)(s.p - 12)] = kSwgStringTerminal[0]; return s.p; }
static inline char *swg08TopText(swg08List &stack) { return swg08Chars(stack.back()->toString()); }

/* @implements 0x05977c us ASContextGetTopText
   WHAT IT DOES: the text of the value on top of the machine's operand stack, the empty string when the stack is empty.
   HOW: the text is a temporary that is released before the return; the characters stay readable as long as the value holds them too.
   WAITS: no
   entry: a0 = machine; exit: v0 = characters */
char *ASContextGetTopText(char *obj) {
    swg08List &stack = *(swg08List *)(obj + 328);
    if (stack.empty()) return kASTextEmpty;
    return swg08TopText(stack);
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
extern char kSwgCommandKeyRepeatOn[]; /* "_SWGKEYREPEATON" */
extern char kSwgCommandKeyRepeatOff[]; /* "_SWGKEYREPEATOFF" */
extern char kSwgCommandEnd[]; /* "_SWGEND" */

/* @implements 0x04dd14 us AnCSwgCallBackRunCommand
   WHAT IT DOES: handles the _SWGKEYREPEATON/_SWGKEYREPEATOFF/_SWGEND command names by setting the matching flag, else forwards the name to the default handler through the vtable. */
void AnCSwgCallBackRunCommand(char *s, int i) {
    char **names = (char **)W(s, 12);
    if (strcmp(names[i], kSwgCommandKeyRepeatOn) == 0) {
        int p = W(s, 24);
        if (p) *(char*)p = 1; else dflt(s, i);
    } else if (strcmp(((char **)W(s, 12))[i], kSwgCommandKeyRepeatOff) == 0) {
        int p = W(s, 24);
        if (p) *(char*)p = 0; else dflt(s, i);
    } else if (strcmp(((char **)W(s, 12))[i], kSwgCommandEnd) == 0) {
        int p = W(s, 20);
        if (p) *(int*)p = 1; else dflt(s, i);
    } else dflt(s, i);
}



int iprintf(const char *, ...);
extern unsigned g_swgHeapBase, g_swgHeapSize, g_swgHeapUsedBlocks, g_swgHeapClassCount, g_swgHeapClassShift, g_swgHeapTop, g_swgHeapBytesLeft, g_swgHeapLargeBlocks;
extern unsigned *g_swgHeapFreeLists;
extern char kSwgHeapErrorFreeAlign[], kSwgHeapErrorFreePool[], kSwgHeapErrorFreeRange[];
extern unsigned g_swgHeapLeastLeft;
extern char kSwgHeapErrorHeader[], kSwgHeapErrorTooLarge[], kSwgHeapErrorMallocZero[];
int puts(const char *);
int SwgHeapSizeClass(unsigned);
/* the player's heap: every block has this header; the free ones of a size class, the ones in use and the
   large ones given back hang on lists */
struct swg04Block {
    swg04Block *next, *prev;
    unsigned size;              /* the size class, or the byte count of a large block */
    int pool;                   /* 0: the only pool */
};
extern swg04Block *swg04UsedBlocks __asm__("g_swgHeapUsedBlocks");
extern swg04Block *swg04LargeBlocks __asm__("g_swgHeapLargeBlocks");
extern swg04Block **swg04FreeBlocks __asm__("g_swgHeapFreeLists");
extern swg04Block *swg04HeapTop __asm__("g_swgHeapTop");

/* the address n bytes past a block */
static inline unsigned swg04After(void *p, unsigned n) { return (unsigned)((char *)p + n); }

/* @implements 0x04dfa0 us SwgHeapAlloc
   WHAT IT DOES: takes a block of n bytes from the movie player's heap: from the free list of its size class, else from the top of the heap, else out of a large block that was given back. The block goes on the list of blocks in use; the address after its 16-byte header is returned. Asking for 0 bytes, a free list that points outside the heap and a full heap are reported and give 0.
   HOW: a large block is taken whole when it has the exact size, or loses its tail when more than a header would be left. The second read of the heap top goes through a volatile address because retail loads it again.
   WAITS: no
   entry: a0 = byte count; exit: v0 = block address or 0 */
void *SwgHeapAlloc(unsigned n) {
    if (n == 0) {
        puts(kSwgHeapErrorMallocZero);
        return 0;
    }
    int cls = SwgHeapSizeClass((n - 1) >> g_swgHeapClassShift);
    unsigned at, first;
    if (cls != -1 && (first = g_swgHeapFreeLists[cls]) != 0) {
        at = first;
        if (at < g_swgHeapBase || at >= g_swgHeapBase + g_swgHeapSize) {
            iprintf(kSwgHeapErrorHeader, at);
            return 0;
        }
        g_swgHeapFreeLists[cls] = *(unsigned *)at;
    } else {
        unsigned size = n + 15;
        size &= ~15u;
        at = g_swgHeapTop;
        if (cls != -1) size = 1u << (g_swgHeapClassShift + cls + 1);
        unsigned total = size + 16;
        if (g_swgHeapBytesLeft < total) {
            swg04Block *f;
            for (f = swg04LargeBlocks; f; f = f->next) {
                unsigned whole = ((f->size + 15) & ~15u) + 16;
                at = whole - total;
                if (at == 0) {
                    if (f->prev) f->prev->next = f->next;
                    if (f->next) f->next->prev = f->prev;
                    if (swg04LargeBlocks == f) swg04LargeBlocks = f->next;
                    at = (unsigned)f;
                    break;
                }
                if (at > 16) {
                    f->size = f->size - total;
                    at = swg04After(f, at);
                    break;
                }
            }
            if (!f) {
                iprintf(kSwgHeapErrorTooLarge, n);
                return 0;
            }
        } else {
            unsigned left = g_swgHeapBytesLeft - total;
            *(volatile unsigned *)&g_swgHeapTop += total;
            g_swgHeapBytesLeft = left;
            if (left < g_swgHeapLeastLeft) g_swgHeapLeastLeft = left;
        }
    }
    swg04Block *b = (swg04Block *)at;
    if (cls == -1) b->size = n;
    else b->size = cls;
    swg04Block *used = swg04UsedBlocks;
    b->prev = 0;
    if (used) used->prev = b;
    b->next = used;
    swg04UsedBlocks = b;
    b->pool = 0;
    return b + 1;
}

/* @implements 0x04e4b4 us SwgHeapFree
   WHAT IT DOES: gives a block back to the movie player's heap: takes it off the list of blocks in use, then lowers the heap's top when it was the last block, else puts it on the free list of its size class or, when it is too large for one, on the list of large blocks. An address that is not aligned, a wrong pool number and an address outside the heap are reported.
   WAITS: no
   entry: a0 = address from SwgHeapAlloc, or 0; exit: none */
void SwgHeapFree(void *pp) {
    unsigned p = (unsigned)pp;
    if (p == 0) return;
    swg04Block *b = (swg04Block *)(p - 16);
    if ((unsigned)b & 15) { iprintf(kSwgHeapErrorFreeAlign, p); return; }
    if (b->pool) { iprintf(kSwgHeapErrorFreePool, b->pool, 0); return; }
    unsigned lo = g_swgHeapBase;
    unsigned hi = lo + g_swgHeapSize;
    if (p < lo || !(p < hi)) { iprintf(kSwgHeapErrorFreeRange, lo, p, hi); return; }
    swg04Block *prev = b->prev;
    if (prev) prev->next = b->next;
    swg04Block *next = b->next;
    if (next) next->prev = prev;
    if (swg04UsedBlocks == b) swg04UsedBlocks = next;
    unsigned size = b->size;
    unsigned total = (size >= g_swgHeapClassCount ? (size + 15) & ~15u : 1u << (size + g_swgHeapClassShift + 1)) + 16;
    if (swg04HeapTop == (swg04Block *)((char *)b + total)) {
        swg04HeapTop = b;
        g_swgHeapBytesLeft += total;
        return;
    }
    if (size >= g_swgHeapClassCount) {
        if (swg04LargeBlocks) swg04LargeBlocks->prev = b;
        b->prev = 0;
        b->next = swg04LargeBlocks;
        swg04LargeBlocks = b;
    } else {
        b->next = swg04FreeBlocks[size];
        swg04FreeBlocks[size] = b;
    }
}

/* @implements 0x04eaa0 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE15PropertyHandlerD1Ev
   WHAT IT DOES: destructor of a container object: stores its vtable, clears the list member, frees it and runs the base destructor. */

extern char ASPropertyHandlerVtable[];
void ASHookMapEraseSubtree(void*,void*);
void ASSObject_base_dtor(void*) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void SwgHeapFree(void *);
struct Base { int a; ~Base() { ASSObject_base_dtor(this);} };
struct Node { Node*l; Node*p; Node*r; Node*q; };
struct Lst { int pad; Node *head; int size;
 void clear(){
  if (size) {
    ASHookMapEraseSubtree(this, head->p);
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

unsigned sceKernelCpuSuspendIntr(void); void sceKernelCpuResumeIntr(unsigned);
void SwgHeapFreeNoThrow(void*, void*);
/* a counted string: the characters, with their use count in the word before them and the block's start 12 bytes back */
void swg04FreeChars(void *block, void *allocator) throw() __asm__("SwgHeapFreeNoThrow");
struct swg04Chars {
    char *chars;
    ~swg04Chars() {
        Em allocator;
        char *text = chars;
        char *block = text - 12;
        unsigned interrupts = sceKernelCpuSuspendIntr();
        volatile int *count = (volatile int *)(text - 4);
        int before = *count;
        *count += -1;
        sceKernelCpuResumeIntr(interrupts);
        if (before <= 0) swg04FreeChars(block, &allocator);
    }
};
struct swg04NameNode { int colour; swg04NameNode *parent, *left, *right; swg04Chars name; };

/* @implements 0x04ec74 us SwgNameSetEraseSubtree
   WHAT IT DOES: frees a subtree of the script machine's set of names: each node's string is released and the node freed.
   HOW: calls itself for the right side and goes on with the left one.
   WAITS: no
   entry: a0 = name set, a1 = subtree or 0; exit: none */
void SwgNameSetEraseSubtree(void *set, swg04NameNode *n) {
    while (n) {
        SwgNameSetEraseSubtree(set, n->right);
        swg04NameNode *left = n->left;
        n->name.~swg04Chars();
        SwgHeapFree(n);
        n = left;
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

void ASHookMapFind(void*, void*, int); void ASPropertyHookCheckArgNum(void*, int);
struct R5 { int a, b, c, d; };
struct It5 { int n, p[3]; };
/* An object with built-in members (the layout of HookedObject): a map from the member's key to an entry of the
   object's member table, and a virtual slot that runs an entry. */
struct swg05Handle { void *object; int *refs; ~swg05Handle() { SwgHandleReset(this); } };
struct swg05Hook {
    const char *name;
    int kind;                   /* 1 = value, 2 = method */
    int count;                  /* arguments it wants, negative = at least */
    int call;                   /* how the native side is called */
    bool isValue() const { return kind == 1; }
};
struct swg05HookNode { int color; swg05HookNode *parent, *left, *right; int key[4]; const swg05Hook *hook; };
struct swg05HookIter {
    swg05HookNode *node;
    swg05HookIter(swg05HookNode *n) : node(n) {}
    swg05HookIter(const swg05HookIter &o) : node(o.node) {}
    swg05HookNode *operator->() const { return node; }
    bool operator!=(const swg05HookIter &o) const { return node != o.node; }
};
struct swg05HookMap {
    int alloc;
    swg05HookNode *header;
    int count;
    int compare;
    swg05HookIter find(const void *key) __asm__("ASHookMapFind");
    swg05HookIter end() { return swg05HookIter(header); }
};
struct swg05Hooked {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23();
    virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27(); virtual void v28(); virtual void v29();
    virtual void v30(); virtual void v31(); virtual void v32(); virtual void v33(); virtual void v34(); virtual void v35();
    virtual void v36(); virtual void v37(); virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41();
    virtual void v42();
    virtual swg05Handle invoke(int how, const swg05Hook *hook);     /* 43 */
    int members[5];
    swg05HookMap hooks;         /* +24 */
    void *owner;                /* +40 */
    void *caller;               /* +44 */
    int count;                  /* +48 */
    const void *args;           /* +52 */
};

/* @implements 0x050650 us ASPropertyHandlerSetProperty
   WHAT IT DOES: sets a built-in member of an object by key: when the member map holds the key and the entry is a value (kind 1), the caller and the new value (as the one argument) are remembered, the argument count checked (ASPropertyHookCheckArgNum) and the entry run (slot 43, how = 1). Says whether the key was such a member.
   HOW: the kind is tested through the entry's own predicate, so the comparison is made as a value; the handle that slot 43 returns is dropped at once.
   WAITS: no
   entry: a0 = object, a1 = caller, a2 = key, a3 = value handle; exit: v0 = 1 when the member was set, 0 otherwise */
bool ASPropertyHandlerSetProperty(swg05Hooked *self, void *caller, const void *key, const void *value) {
    swg05HookIter i = self->hooks.find(key);
    bool handled = false;
    if (i != self->hooks.end() && i->hook->isValue()) {
        self->count = 1;
        self->caller = caller;
        self->args = value;
        ASPropertyHookCheckArgNum((void *)i->hook, 1);
        self->invoke(1, i->hook);
        handled = true;
    }
    return handled;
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
void SwgMovieBaseConstruct(void *);
void SwgMovieBaseDestruct(void *);
void MovieInit(void *);
int MovieFindName(void *, int, int) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void MovieQueueSetVisible(void *, int, int, int) __asm__("_ZN3swg5Movie15QueueSetVisibleEibb");
void MovieQueuePlay(void *, int, int) __asm__("_ZN3swg5Movie9QueuePlayEib");
void MovieQueueStop(void *, int, int) __asm__("_ZN3swg5Movie9QueueStopEib");
void f_07d880a(void *) asm("SetMessageArgId");
void f_15c870d(void *, int, int, float, float) asm("_ZN3swg5Movie16QueueSetPositionEiffb");
void f_15ca34f(void *, int, float, int) asm("_ZN3swg5Movie11QueueRotateEifb");
void MovieQueueGotoFrame(void *, int, int, int) __asm__("_ZN3swg5Movie14QueueGotoFrameEiib");
void MovieQueueGotoLabel(void *, int, int, int) __asm__("_ZN3swg5Movie14QueueGotoLabelEiib");
void GuBlendFunc(int, int, int, int, int);
void GuEnable(int);
void MovieFreeBlock(void *);
void SwgMovieStep(void *);
void SwgMovieDraw(void *);
void *SwgHeapAlloc(int);
void *MovieFindController(void *, int) __asm__("_ZN3swg5Movie14FindControllerEi");
void MovieControllerGetPosition(void *, float *, float *) __asm__("_ZNK3swg15MovieController11GetPositionEPfS1_");
void MessageText_dtor(void *) __asm__("_ZN12CMessageTextD1Ev");
void _ZdlPv(void *);
void BeginCallList(void);
void EndCallList(void);
void f_045400a(void *) asm("SwgBeginQuadState");
void f_04559ca(void *) asm("SwgEndQuadState");
void SwgDrawQuad(void *, void *);
int LayOutMessage(void *, int, int, int);
void GuDisable(int);
void GuTexFilter(int, int);
void GuTexWrap(int, int);
void GuTexLevelMode(int, float);
extern void *g_swgHeapReady;
extern void *g_swgHeapArena;
void _ZdaPv(void *);
void MessageText_ctor(void *) __asm__("_ZN12CMessageTextC1Ev");
void DrawColorStrip(void *, void *, void *, void *, void *, void *, void *, void *, int);
void *memset(void *, int, unsigned);
extern int g_swgHeapClassCount, g_swgHeapBase, g_swgHeapFreeLists, g_swgHeapSize, g_swgHeapLeastLeft, g_swgHeapBytesLeft, g_swgHeapTop, g_swgHeapLargeBlocks, g_swgHeapUsedBlocks;
void DrawColorLines(void *, void *, void *, void *, void *, void *, void *, void *, int);
}
void operator delete[](void *) throw();
extern "C" {
}

struct B { B() { SwgMovieBaseConstruct(this); } ~B() { SwgMovieBaseDestruct(this); } };
struct D : B { D() { MovieInit(this); } };

extern "C" {

/* @implements 0x04b8cc us MovieBaseConstruct
   WHAT IT DOES: placement-constructs a derived player object in the storage passed in (base ctor helper SwgMovieBaseConstruct, then MovieInit). */
void MovieBaseConstruct(void *s) {
    new (s) D;
}

/* @implements 0x04b914 us MovieConstruct
   WHAT IT DOES: twin of MovieBaseConstruct: placement-constructs the derived object in the passed storage. */
void MovieConstruct(void *s) {
    new (s) D;
}

/* @implements 0x04b4d8 us SwgMovieSetVisible
   WHAT IT DOES: resolves the movie-clip id for a1 via MovieFindName and passes it with the byte a2 to MovieQueueSetVisible on the player's object. */
void SwgMovieSetVisible(char *s, int a1, unsigned char a2) {
    void *o = *(void **)s;
    MovieQueueSetVisible(o, MovieFindName(o, 3, a1), a2, 0);
}

/* @implements 0x04b664 us SwgMoviePlay
   WHAT IT DOES: resolves the clip id for a1 and calls MovieQueuePlay with the boolean a2 != 0. */
void SwgMoviePlay(char *s, int a1, int a2) {
    void *o = *(void **)s;
    MovieQueuePlay(o, MovieFindName(o, 3, a1), a2 != 0);
}

/* @implements 0x04b6d4 us SwgMovieStop
   WHAT IT DOES: resolves the clip id for a1 and calls MovieQueueStop with the boolean a2 != 0. */
void SwgMovieStop(char *s, int a1, int a2) {
    void *o = *(void **)s;
    MovieQueueStop(o, MovieFindName(o, 3, a1), a2 != 0);
}


/* a laid-out text: groups (lines) of glyphs, each with its place and its two corners in the font texture */
struct swg01Glyph { short x, y, u0, v0, u1, v1; int w12; };                 /* 16 bytes */
struct swg01Group { int count; swg01Glyph glyph[400]; };                    /* 6404 bytes */
struct swg01Record { int groups; swg01Group group[7]; };                    /* 0xaf20 bytes */
/* the text drawer, with the record it measures texts in and the references put into the kept texts */
struct swg01Drawer {
    void *source;
    swg01Record *measured;  /* +4, the text laid out last by SwgMeasureText */
    int page;               /* +8, first texture of the text in hand */
    int measuredKey;        /* +12 */
    int measuredWidth;      /* +16 */
    int next;               /* +20, slot of the ring of kept texts */
    swg01Record *records;   /* +24 */
    int key[20];            /* +28 */
    int refs[160];          /* +108, twenty slots for each of the eight references */
    int width[20];          /* +748 */
    int pages[20];          /* +828 */
    unsigned char dirty;    /* +908 */
};
int swg01LayOut(void *source, int key, swg01Record *rec, int width) __asm__("LayOutMessage");
void swg01SetSourceRef(void *source, int index, int ref) __asm__("SetMessageArgId");

/* the opening every drawer shares: find the text among the kept ones or lay it out, and move the ring on */
#define SWG01_TEXT_RECORD(rec, width_) \
    void *source = self->source; \
    if (x > 480) return 0; \
    TextRecord *rec = self->records; \
    int slot = self->next; \
    rec += slot; \
    self->page = self->pages[slot]; \
    if (key != self->key[slot] || self->width[slot] != width_ || self->dirty) { \
        int page = LayOutMessage(source, key, rec, width_); \
        self->page = page; \
        if (page == -1) return 0; \
        slot = self->next; \
        self->key[slot] = key; \
        self->width[slot] = width_; \
        self->pages[slot] = page; \
    } \
    self->dirty = 0; \
    self->next = slot + 1; \
    if (self->next >= 20) self->next = 0
/* a glyph's texture corners; the thousands of v number the texture, which is sent when it changes */
#define SWG01_GLYPH_TEXTURE(g) \
    u[0] = (g).u0; u[1] = (g).u1; \
    v[0] = (g).v0; v[1] = (g).v1; \
    int number = v[0] / 1000; \
    if (number != current) { \
        current = number; \
        int offset = number * 10; \
        SwgEndGlyphRun(state); \
        SwgSendTexture(state, textures[self->page + offset]); \
    } \
    v[0] %= 1000; v[1] %= 1000
#define SWG01_DRAW_GLYPH() \
    SwgDrawGlyph(state, px[0], py[0], -1, u[0], v[0], px[1], py[1], -1, u[1], v[1], r, g, b, a)
#define SWG01_LOWER(a, b) ((a) < (b) ? (b) : (a))
/* the scaled place of a glyph, its x made from the running x by PLACE, and the running x behind it;
   the last glyph of a line has no gap after it */
#define SWG01_SCALED_CORNERS(PLACE) \
    if (j != rec->group[i].count - 1) { \
        px[0] = PLACE(at); \
        at += (int)((u[1] - u[0]) * sx); \
        px[1] = PLACE(at); \
        py[0] = top + y; \
        py[1] = top + (int)((v[1] - v[0]) * sy) + y; \
        at = at + rec->group[i].glyph[j + 1].x - (rec->group[i].glyph[j].x + (u[1] - u[0])); \
    } else { \
        px[0] = PLACE(at); \
        at += (int)((u[1] - u[0]) * sx); \
        px[1] = PLACE(at); \
        py[0] = top + y; \
        py[1] = top + (int)((v[1] - v[0]) * sy) + y; \
    }
#define SWG01_FROM_X(at) ((at) + x)
#define SWG01_FROM_LEFT(at) ((int)((at) + left))
/* a list call: the base word with the address's upper bits, then the call; none for a null list */
#define SWG01_CALL_LIST(address) \
    call = (address); \
    if (call) { \
        *list++ = ((unsigned)call >> 24 & 0xf) << 16 | 0x10000000; \
        *list++ = ((unsigned)call & 0xffffff) | 0x0a000000; \
    }

/* @implements 0x046894 us SwgSetTextRef
   WHAT IT DOES: puts a reference (a number a text shows in one of its places) into the text drawer: a changed one is noted for the kept text in turn and marks the drawer dirty, so the text is laid out again; the text source is told in any case.
   HOW: the references lie twenty to an index, one for each kept text; SetMessageArgId takes the index and the reference on.
   WAITS: no
   entry: a0 = drawer, a1 = index of the reference, a2 = reference; exit: none */
void SwgSetTextRef(swg01Drawer *self, int index, int ref) {
    if (self->refs[index * 20 + self->next] != ref) {
        self->refs[index * 20 + self->next] = ref;
        self->dirty = 1;
    }
    swg01SetSourceRef(self->source, index, ref);
}

/* @implements 0x045378 us SwgHeapTerm
   WHAT IT DOES: if the global g_swgHeapReady is set, frees the array g_swgHeapArena (if any) and clears both globals. */
void SwgHeapTerm(void) {
    if (g_swgHeapReady) {
        if (g_swgHeapArena) _ZdaPv(g_swgHeapArena);
        g_swgHeapArena = 0;
        g_swgHeapReady = 0;
    }
}

/* @implements 0x04b464 us SwgMovieRotate
   WHAT IT DOES: resolves the clip id for a1 and calls MovieQueueRotate with the float x and a zero flag.
   HOW: the player's movie object is read once into a saved register; x stays in a saved float register across the id lookup.
   WAITS: no
   entry: a0 = player, a1 = clip name, f12 = x; exit: none */
void SwgMovieRotate(char *s, int a1, float x) {
    void *o = *(void **)s;
    f_15ca34f(o, MovieFindName(o, 3, a1), x, 0);
}

/* @implements 0x04b368 us SwgMovieSetPosition
   WHAT IT DOES: resolves the clip id for a1 and calls MovieQueueSetPosition with 0 and the floats x, y. */
void SwgMovieSetPosition(char *s, int a1, float x, float y) {
    void *o = *(void **)s;
    f_15c870d(o, MovieFindName(o, 3, a1), 0, x, y);
}

/* @implements 0x04b548 us SwgMovieGotoFrame
   WHAT IT DOES: resolves the clip id for a1 and calls MovieQueueGotoFrame with a2 and the boolean a3 != 0. */
void SwgMovieGotoFrame(char *s, int a1, int a2, int a3) {
    void *o = *(void **)s;
    MovieQueueGotoFrame(o, MovieFindName(o, 3, a1), a2, a3 != 0);
}

/* @implements 0x04b5c8 us SwgMovieGotoLabel
   WHAT IT DOES: resolves clip ids for a1 and a2 and calls MovieQueueGotoLabel with both and the boolean a3 != 0. */
void SwgMovieGotoLabel(char *s, int a1, int a2, int a3) {
    void *o = *(void **)s;
    int x = MovieFindName(o, 3, a1);
    int y = MovieFindName(o, 0, a2);
    MovieQueueGotoLabel(o, x, y, a3 != 0);
}

/* @implements 0x04b3c8 us SwgMovieGetPosition
   WHAT IT DOES: looks up the object for clip a1; if found, fetches its two floats with MovieControllerGetPosition and stores them through a2 and a3. */
void SwgMovieGetPosition(char *s, int a1, float *a2, float *a3) {
    void *o = *(void **)s;
    void *r = MovieFindController(o, MovieFindName(o, 3, a1));
    float x, y;
    if (r) {
        MovieControllerGetPosition(r, &x, &y);
        *a2 = x;
        *a3 = y;
    }
}

/* @implements 0x046620 us SwgSetBlendMode
   WHAT IT DOES: selects a blend mode by m (1, 2 or default), sets it with GuBlendFunc, then calls GuEnable(4). */
void SwgSetBlendMode(void *s, int m) {
    switch (m) {
    case 1: GuBlendFunc(0, 2, 10, 0, 255); break;
    case 2: GuBlendFunc(2, 2, 10, 0, 255); break;
    default: GuBlendFunc(0, 2, 3, 0, 0); break;
    }
    GuEnable(4);
}

/* @implements 0x04c160 us SpriteGroupSetRectIndex
   WHAT IT DOES: if index a1 is within the entry count at s+32, copies a 16-byte record (selected by a2) into the entry's halfword fields at four positions. */
void SpriteGroupSetRectIndex(char *s, int a1, int a2) {
    if (*(int *)(s + 32) >= a1) {
        Rec16 *r = (Rec16 *)(*(char **)(s + 40) + a2 * 16);
        unsigned short *e = (unsigned short *)(*(char **)(s + 36) + a1 * 172);
        e[0] = r->a; e[10] = r->c; e[1] = r->b; e[20] = r->a; e[30] = r->c; e[11] = r->b; e[21] = r->d;
        e[31] = r->d;
    }
}

/* @implements 0x04bef8 us MovieMakeEntries
   WHAT IT DOES: initialises the player's entry table: runs setup helpers, counts entries, allocates count*172 bytes, stores the block in the player and its owner, and recounts. */
void MovieMakeEntries(char *s) {
    MovieFreeBlock(s);
    char *q = *(char **)(*(char **)s + 224);
    SwgMovieStep(s);
    *(int *)(q + 32) = 0;
    SwgMovieDraw(s);
    int n = *(int *)(q + 32);
    *(int *)(s + 32) = n;
    void *p = SwgHeapAlloc(n * 172);
    *(void **)(s + 36) = p;
    *(void **)(q + 28) = p;
    *(int *)(q + 32) = 0;
    SwgMovieDraw(s);
}

/* @implements 0x04c0a8 us SpriteGroupSetWindow
   WHAT IT DOES: if index a1 is valid, either clears the entry's flag byte (a4 or a5 not positive) or stores a2..a5 into the entry and sets the flag byte.
   HOW: the entry pointer is read from the array at +36 and then advanced by a1 * 172 in its own
   statement (so retail's lw a0,36(t2) loads straight into the entry's register).
   WAITS: no.
   entry: s (count at +32, 172-byte entries at +36), a1 index, a2..a5 four ints; exit: entry +137 flag, +140..+152. */
void SpriteGroupSetWindow(char *s, int a1, int a2, int a3, int a4, int a5) {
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


/* @implements 0x0467ec us SwgTextDrawerRelease
   WHAT IT DOES: destroys the player's objects: runs MessageText_dtor and deletes the first, deletes the second, delete[]s the third, clearing each pointer. */
void SwgTextDrawerRelease(char *s) {
    void *a = *(void **)s;
    void *b = *(void **)(s + 4);
    if (a) {
        MessageText_dtor(a);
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
   WHAT IT DOES: same as SpriteGroupSetRectIndex but takes the 16-byte record by value. */
void SpriteGroupSetRect(char *s, int a1, Rec16 r) {
    if (*(int *)(s + 32) >= a1) {
        unsigned short *e = (unsigned short *)(*(char **)(s + 36) + a1 * 172);
        e[0] = r.a; e[10] = r.c; e[1] = r.b; e[20] = r.a; e[30] = r.c; e[11] = r.b; e[21] = r.d;
        e[31] = r.d;
    }
}

/* @implements 0x046d50 us SwgCountTextLines
   WHAT IT DOES: caches a lookup: if the key pair (a1, a2) differs from the cached one, calls LayOutMessage, stores the result (returns 0 on -1) and the key; returns the first int of the buffer. */
int SwgCountTextLines(char *s, int a1, int a2) {
    int *p = *(int **)(s + 4);
    void *o = *(void **)s;
    if (a1 != *(int *)(s + 12) || *(int *)(s + 16) != a2) {
        int r = LayOutMessage(o, a1, (int)p, a2);
        *(int *)(s + 8) = r;
        if (r == -1) return 0;
        *(int *)(s + 12) = a1;
        *(int *)(s + 16) = a2;
    }
    return *p;
}

/* @implements 0x04d2c0 us MovieDrawEntriesDirect
   WHAT IT DOES: draws all entries: starts a batch (BeginCallList), initialises a context, calls SwgDrawQuad for every entry whose flag byte at +136 is set, closes the context and ends the batch (EndCallList).
   HOW: the entry pointer is read once before the loop and advanced by 172; the count at +32 is
   re-read after every call.
   WAITS: no
   entry: a0 = object (count at +32, 172-byte entries at +36); exit: none. */
void MovieDrawEntriesDirect(char *s) {
    int i = 0;
    int o[4];
    BeginCallList();
    f_045400a(o);
    char *e = *(char **)(s + 36);
    for (; i < *(int *)(s + 32); i++, e += 172) {
        if (*(unsigned char *)(e + 136)) SwgDrawQuad(o, e);
    }
    f_04559ca(o);
    EndCallList();
}


/* @implements 0x045400 us SwgBeginQuadState
   WHAT IT DOES: initialises a draw-state struct: sets its first two words to -1, sets the blend mode via GuBlendFunc and calls GuEnable(4). */
void SwgBeginQuadState(int *p) {
    p[0] = -1;
    p[1] = -1;
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
    GuEnable(5);
    GuDisable(7);
    GuDisable(9);
    GuTexFilter(7, 1);
    GuTexWrap(1, 1);
    GuTexLevelMode(0, 0.0f);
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

/* @implements 0x0454d4 us SwgBeginDrawState
   WHAT IT DOES: sets p[0] to -1 and issues a fixed sequence of GPU state calls (GuBlendFunc, GuEnable, GuDisable, GuTexFilter, GuTexWrap, GuTexLevelMode) ending in the default blend mode. */
void SwgBeginDrawState(int *p) {
    p[0] = -1;
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
    GuEnable(5);
    GuDisable(7);
    GuDisable(9);
    GuTexFilter(7, 1);
    GuTexWrap(1, 1);
    GuTexLevelMode(0, 0.0f);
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
    int id = MovieFindName(o, 3, a1);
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

/* @implements 0x04d4c4 us SpriteGroupDrawLine
   WHAT IT DOES: packs twelve float arguments into seven 16-byte vectors on the stack (one of them zero) and calls DrawColorLines with an output buffer and them. */
void SpriteGroupDrawLine(float x1, float x2, float x4, float x5, float x6, float x7,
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
   WHAT IT DOES: if g_swgHeapReady is set, clears the g_swgHeapBase buffer, derives the 16-byte-aligned end, and resets the allocation pointers and counters. */
void SwgHeapReset(void) {
    if (g_swgHeapReady) {
        int n = g_swgHeapClassCount << 2;
        g_swgHeapFreeLists = g_swgHeapBase;
        memset((void *)g_swgHeapBase, 0, n);
        int base = g_swgHeapBase;
        int e = (base + n + 15) & -16;
        int a = g_swgHeapSize - (e - base);
        g_swgHeapBytesLeft = a;
        g_swgHeapLargeBlocks = 0;
        g_swgHeapUsedBlocks = 0;
        g_swgHeapLeastLeft = a;
        g_swgHeapTop = e;
    }
}

/* @implements 0x046c8c us SwgMeasureText
   WHAT IT DOES: lays a text out into the drawer's own record and returns its length: the sum of its glyphs' widths when it is a single line, 0 when it has more lines or cannot be laid out.
   HOW: the text's key and line width are kept with the record, so that SwgCountTextLines can use it again.
   WAITS: no
   entry: a0 = drawer, a1 = text key, a2 = line width; exit: v0 = length */
int SwgMeasureText(swg01Drawer *self, int key, int width) {
    void *source = self->source;
    swg01Record *rec = self->measured;
    int page = swg01LayOut(source, key, rec, width);
    self->page = page;
    if (page == -1) return 0;
    self->measuredKey = key;
    self->measuredWidth = width;
    if (rec->groups != 1) return 0;
    int u[2];
    int length = 0;
    for (int i = 0; i < rec->group->count; i++) {
        u[0] = rec->group->glyph[i].u0;
        u[1] = rec->group->glyph[i].u1;
        length += u[1] - u[0];
    }
    return length;
}

}

extern "C" void *OperatorNew(unsigned) __asm__("_Znwj");
extern "C" void *OperatorNewArray(unsigned) __asm__("_Znaj");
struct Obj924 {
    char pad[924];
    Obj924() { MessageText_ctor(this); }
    static void *operator new(unsigned n) { return OperatorNew(n); }
    static void operator delete(void *p) { _ZdlPv(p); }
};

extern "C" {
/* @implements 0x04670c us SwgTextDrawerInit
   WHAT IT DOES: resets the cache keys at s+12/s+16 to -1; if neither object pointer (s+0, s+4) exists yet, allocates and constructs the 924-byte object, a 0xaf20-byte buffer and a 0xdae80-byte array, fills the 10x20 int table at s+28 with -1 and clears the byte at s+908 and the word at s+20. */
void SwgTextDrawerInit(int *s) {
    s[3] = -1;
    s[4] = -1;
    if (s[0] == 0 && s[1] == 0) {
        Obj924 *o = new Obj924;
        s[1] = (int)OperatorNew(0xaf20);
        s[0] = (int)o;
        s[6] = (int)OperatorNewArray(0xdae80);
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

/* @implements 0x04d3d8 us SpriteGroupDrawBar
   WHAT IT DOES: packs twenty-eight float arguments into seven 4-float vectors on the stack (the third all zero) and calls DrawColorStrip with an output buffer and them. */
void SpriteGroupDrawBar(float x1, float x2, float x4, float x5, float x6, float x7,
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

/* ---- lot swg03: the movie player object, its quads and the objects it builds ---- */

/* one drawn sprite: four corners, the 64-pixel columns they cover and the rectangle it starts from */
struct Swg03Vertex { short u, v; unsigned colour; float x, y, z; };
struct Swg03Quad {
    Swg03Vertex vertex[4];
    int firstColumn, lastColumn;    /* +80 */
    unsigned colour;                /* +88 */
    float x[4], y[4];               /* +92, +108: the corners before any movement */
    int texture;                    /* +124 */
    int state[11];                  /* +128 */
};
struct Swg03Corner { float x, y, u, v; };

void *Swg03Alloc(unsigned) __asm__("SwgHeapAlloc");
void Swg03Free(void *) __asm__("SwgHeapFree");
/* the empty allocator object the player's containers and allocations take; it lives to the end of the expression it is made in */
struct Swg03Allocator {
    ~Swg03Allocator() {}
    void *allocate(unsigned n) { return Swg03Alloc(n); }
    void deallocate(void *p) { if (p) Swg03Free(p); }
};
static inline void Swg03Release(void *p) { Swg03Allocator g; Swg03Free(p); }
/* each container has an allocator type of its own: temporaries of different types never share a stack slot */
struct Swg03BlockAllocator { ~Swg03BlockAllocator() {} };
struct Swg03GroupAllocator { ~Swg03GroupAllocator() {} };
struct Swg03ListAllocator { ~Swg03ListAllocator() {} };
struct Swg03MemberAllocator { ~Swg03MemberAllocator() {} };
struct Swg03MemberNodeAllocator { ~Swg03MemberNodeAllocator() {} };
struct Swg03HookAllocator { ~Swg03HookAllocator() {} };
static inline void *Swg03MemberNodeStorage(unsigned n) { Swg03MemberNodeAllocator g; return Swg03Alloc(n); }

extern char Swg03MemoryVtable[] __asm__("SwgMemoryVtable");
extern char Swg03MemoryBaseVtable[] __asm__("SwgMemoryBaseVtable");
extern char Swg03RendererVtable[] __asm__("AnCSwgRendererVtable");
extern char Swg03Renderer2Vtable[] __asm__("AnCSwgRenderer2Vtable");
extern char Swg03SoundVtable[] __asm__("AnCSwgSoundControllerVtable");
extern char Swg03CallBackVtable[] __asm__("AnCSwgCallBackVtable");
extern char Swg03ContextVtable[] __asm__("AnCASContextVtable");
extern char Swg03ValueVtable[] __asm__("SwgVariableBaseVtable");
extern char Swg03ObjectVtable[] __asm__("ASSObjectVtable");
extern char Swg03PropertyVtable[] __asm__("ASPropertyHandlerVtable");
extern char Swg03HandlerVtable[] __asm__("AnCASContextSWGHandlerVtable");
extern char Swg03MessageText[] __asm__("g_swgTextDrawer");
extern char Swg03ContextBaseType[] __asm__("_ZTIN3swg13ASContextBaseE");
extern char Swg03ContextType[] __asm__("_ZTIN2An10CASContextIN3stx11lwallocatorIcLi0EEEEE");
void Swg03ListInit(void *list, const Swg03ListAllocator *a) __asm__("MovieCommandListConstruct");
void Swg03DestroyGroups(void *first, void *last, int) __asm__("ItemSelectorRangeDestroy");
void Swg03FreeGroups(void *vector, void *first, int n) __asm__("SwgHeapFreeIfSet");
void Swg03MovieInit(void *movie, void *memory, void *file, void *renderer, void *sound, void *context, void *callBack,
                    int frameLength, int flag) __asm__("_ZN3swg5MovieC1EPNS_8RendererEPvPNS_4HookES5_iPNS_15SoundControllerEih");
void Swg03ContextInit(void *) __asm__("ASContextConstruct");
void Swg03ValueEnd(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void Swg03ObjectEnd(void *) throw() __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void Swg03MemberMapEnd(void *) __asm__("ASMemberMapDestruct");
unsigned Swg03DynamicCast(const void *, const void *, const void *, int) throw() __asm__("__dynamic_cast") __attribute__((pure));

/* the movie's memory (swg::Memory<>): two vectors and a list of blocks */
struct Swg03MemoryBase {
    void *vt;
    Swg03MemoryBase(void *v) : vt(v) {}
    ~Swg03MemoryBase() { vt = Swg03MemoryBaseVtable; }
};
struct Swg03Block { virtual ~Swg03Block(); int w4[10]; };
static inline void Swg03DestroyBlocks(Swg03Block *first, Swg03Block *last) {
    if (first != last) {
        do {
            first->~Swg03Block();
            ++first;
        } while (first != last);
    }
}
struct Swg03BlockVectorBase {
    int alloc;
    Swg03Block *first, *last, *cap;
    Swg03BlockVectorBase() : first(0), last(0), cap(0) {}
    ~Swg03BlockVectorBase() { Swg03Allocator().deallocate(first); }
};
struct Swg03BlockVector : Swg03BlockVectorBase {
    Swg03BlockVector(const Swg03BlockAllocator &a = Swg03BlockAllocator()) {}
    ~Swg03BlockVector() { Swg03DestroyBlocks(first, last); }
};
struct Swg03Group { int w0[14]; };
static inline void Swg03DestroyGroupRange(void *first, void *last) { Swg03DestroyGroups(first, last, 0); }
struct Swg03GroupVector {
    int alloc;
    Swg03Group *first, *last, *cap;
    Swg03GroupVector(const Swg03GroupAllocator &a = Swg03GroupAllocator()) : first(0), last(0), cap(0) {}
    ~Swg03GroupVector() {
        Swg03DestroyGroupRange(first, last);
        Swg03GroupAllocator g;
        Swg03FreeGroups(this, first, cap - first);
    }
};
struct Swg03List {
    int alloc;
    void *head;
    Swg03List(const Swg03ListAllocator &a = Swg03ListAllocator()) { Swg03ListInit(this, &a); }
};
struct Swg03Memory : Swg03MemoryBase {
    int w4, w8;
    Swg03BlockVector blocks;    /* +12 */
    Swg03GroupVector groups;    /* +28 */
    Swg03List list;             /* +44 */
    int w52[7];
    Swg03Memory() : Swg03MemoryBase(Swg03MemoryVtable) {}
    static void *operator new(unsigned n) { Swg03Allocator g; return Swg03Alloc(n); }
    static void operator delete(void *p) { Swg03Release(p); }
};

/* the four objects a movie works through; each is built in storage from the player's heap */
struct Swg03Placed { static void *operator new(unsigned, void *p) throw() { return p; } };
struct Swg03Renderer : Swg03Placed {
    void *vt;
    int w4[4];
    int *textures;              /* +20 */
    void *text;                 /* +24, the message text drawer */
    void *hook;                 /* +28 */
    Swg03Renderer() : vt(Swg03RendererVtable), textures(0), text(Swg03MessageText) {}
};
struct Swg03Renderer2 : Swg03Placed {   /* the one that only collects the quads */
    void *vt;
    int w4[4];
    int *textures;
    void *text;
    Swg03Quad *quads;           /* +28 */
    int quadCount;
    Swg03Renderer2() : vt(Swg03Renderer2Vtable), text(Swg03MessageText), quads(0) {}
};
struct Swg03Sound : Swg03Placed {
    void *vt;
    int w4;
    void *play, *stop;          /* +8, +12: the game's two functions */
    Swg03Sound() : vt(Swg03SoundVtable) {}
};
struct Swg03CallBack : Swg03Placed {
    void *vt;
    int w4;
    char **pictures;            /* +8 */
    char **texts;               /* +12 */
    void *hook;                 /* +16 */
    int *state;                 /* +20 */
    bool *repeats;              /* +24 */
    Swg03CallBack() : vt(Swg03CallBackVtable) {}
};

/* the file: a list is a count and the offset of a table of offsets */
struct Swg03File {
    char pad0[144];
    int pictureCount, pictureTable;     /* +144 */
    int w152[4];
    int textCount, textTable;           /* +168 */
};
struct Swg03Header { char pad0[40]; int flags; };
struct Swg03Sprite { int w0, w4, w8; };
struct Swg03SpriteVector {
    Swg03Sprite *first, *last, *cap;
    int size() const { return last - first; }
};
struct Swg03Context;
struct Swg03Movie {
    bool flag0, flag1, flag2;
    float elapsed;
    char *base;                 /* +8 */
    Swg03Header *header;        /* +12 */
    char pad16[24];
    Swg03SpriteVector sprites;  /* +40 */
    char pad52[168];
    Swg03Memory *memory;        /* +220 */
    void *renderer;             /* +224 */
    Swg03Sound *sound;          /* +228 */
    Swg03Context *context;      /* +232 */
    Swg03CallBack *callBack;    /* +236 */
    int *textures;              /* +240 */
    char pad244[88];
    Swg03Movie(Swg03Memory *m, void *file, void *r, Swg03Sound *s, Swg03CallBack *c) {
        Swg03MovieInit(this, m, file, r, s, 0, c, 60, 0);
    }
    static void *operator new(unsigned, void *p) throw() { return p; }
    static void operator delete(void *, void *) throw() {}
};

/* script objects are allocated with their size in the word before them */
struct Swg03Sized {
    static void *operator new(unsigned n) {
        Swg03Allocator g;
        unsigned size = n + 4;
        unsigned *p = (unsigned *)Swg03Alloc(size);
        *p = size;
        return p + 1;
    }
    static void operator delete(void *p) { Swg03Release((char *)p - 4); }
};
struct Swg03Value {
    void *vt;
    int tag;
    Swg03Value(void *v) : vt(v), tag(0) {}
    ~Swg03Value() { vt = Swg03ValueVtable; }
};
struct Swg03TreeNode { int colour; Swg03TreeNode *parent, *left, *right; };
struct Swg03MemberMap {
    int alloc;
    Swg03TreeNode *header;
    int count;
    int compare;
    Swg03MemberMap(const Swg03MemberAllocator &a = Swg03MemberAllocator()) : header(0) {
        header = (Swg03TreeNode *)Swg03MemberNodeStorage(40);
        count = 0;
        header->colour = 0;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
struct Swg03Object : Swg03Value {
    Swg03MemberMap members;
    Swg03Object() : Swg03Value(Swg03ObjectVtable) {}
    static void *operator new(unsigned, void *p) { return p; }
};
/* the object as the base of a handler: built in place, ended by the shared destructor */
struct Swg03ObjectPart {
    void *vt;
    int tag;
    int members[4];
    Swg03ObjectPart() { new ((void *)this) Swg03Object; vt = Swg03PropertyVtable; }
    ~Swg03ObjectPart() { Swg03ObjectEnd(this); }
};
struct Swg03HookLess { Swg03HookLess() {} };
void Swg03HookMapInit(void *map, const Swg03HookLess &less, const Swg03HookAllocator &a) __asm__("ASHookMapConstruct");
struct Swg03HookMap {
    int w0[4];
    Swg03HookMap() { Swg03HookMapInit(this, Swg03HookLess(), Swg03HookAllocator()); }
};
/* a built-in function a script can call: its name, a kind (1 ends the table) and its argument count */
struct Swg03HookName {
    const char *name;
    int kind, arguments, index;
    Swg03HookName() { kind = 1; arguments = 0; index = 0; name = 0; }
    Swg03HookName(const char *n, int k, int a, int i) : name(n), kind(k), arguments(a), index(i) {}
};
/* An::CASContext<>::SWGHandler: gives the scripts the game's SetIntData, GetIntData and so on */
struct Swg03Handler : Swg03Sized {
    Swg03ObjectPart object;
    Swg03HookMap hooks;         /* +24 */
    int w40[4];
    Swg03HookName *names;       /* +56 */
    void *hook;                 /* +60 */
    Swg03Handler() { object.vt = Swg03HandlerVtable; names = 0; }
};
struct Swg03ContextBase {
    void *vt;
    int w4[96];
    Swg03ContextBase() { Swg03ContextInit(this); }
};
struct Swg03Context : Swg03ContextBase, Swg03Sized {
    Swg03Handler *handler;      /* +388 */
    bool handlerReady;          /* +392 */
    Swg03Context() { vt = Swg03ContextVtable; handler = 0; handlerReady = false; }
};
/* dynamic_cast to the game's context; the answer is a plain word, about whose null test the compiler guesses nothing */
static inline unsigned Swg03CastContext(Swg03Context *c) {
    return Swg03DynamicCast(c, Swg03ContextBaseType, Swg03ContextType, 0);
}

/* the movie player */
struct Swg03Player {
    Swg03Movie *movie;
    int ownsRenderer, ownsSound, ownsCallBack;  /* +4 */
    int state;                  /* +16 */
    int w20;
    bool repeats;               /* +24, a held direction is sent again */
    void *hook;                 /* +28, the game's object behind the movie */
    int quadCount;              /* +32 */
    Swg03Quad *quads;           /* +36 */
    int w40, w44, w48, w52;
};

/* @implements 0x04c910 us SpriteGroupScale
   WHAT IT DOES: shows a sprite of the player at part of its size: the right edge goes to the fraction fx of the width and the lower edge to the fraction fy of the height, as a bar or gauge fills up.
   HOW: the two moved edges are worked out from the sprite's starting rectangle and stored in the corners that lie on them, then the covered 64-pixel columns are noted; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   WAITS: no
   entry: a0 = player, a1 = sprite, f12, f13 = fractions; exit: none */
void SpriteGroupScale(Swg03Player *self, int index, float fx, float fy) {
    if (self->quadCount >= index) {
        Swg03Quad *quad = self->quads;
        quad += index;
        float right = quad->x[0] + (quad->x[1] - quad->x[0]) * fx;
        quad->vertex[1].x = right;
        quad->vertex[3].x = right;
        float bottom = quad->y[0] + (quad->y[2] - quad->y[0]) * fy;
        quad->vertex[2].y = bottom;
        quad->vertex[3].y = bottom;
        float edge = quad->vertex[0].x;
        if (quad->vertex[1].x < edge) edge = quad->vertex[1].x;
        if (quad->vertex[2].x < edge) edge = quad->vertex[2].x;
        if (quad->vertex[3].x < edge) edge = quad->vertex[3].x;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = quad->vertex[0].x;
        if (edge < quad->vertex[1].x) edge = quad->vertex[1].x;
        if (edge < quad->vertex[2].x) edge = quad->vertex[2].x;
        if (edge < quad->vertex[3].x) edge = quad->vertex[3].x;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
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

extern char kASTextTrue[];
extern char kASTextFalse[];
extern char ASFunctionVtable[];
extern char ASSoundObjectVtable[];
extern char ASStringVtable[];
extern char kSwgStringTerminal[];
extern char kSwgStringReplaceText[];
extern char SwgButtonControllerVtable[];
extern char kASFloatDivideWarning[];
extern double kASFloatMax;
extern char ASPropertyHandlerVtable[];
extern char kSwgStringCreateText[];

void SwgStringFromChars(void *self, const char *s, void *tmp);
void WordVectorDestruct(void *self);
void ASSObject_base_dtor(void *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void SwgObjectDelete(void *self);
int MovieControllerRelease(void *a, int b) __asm__("_ZN3swg15MovieController7ReleaseEb");
int MovieControllerDrawSubClip(void *a, void *b) __asm__("_ZN3swg15MovieController11DrawSubClipEPS0_");
int MovieControllerOnEvent(void *a, void *b) __asm__("_ZN3swg15MovieController7OnEventEPKi");
char *MovieGetString(void *a, int b, int c) __asm__("_ZN3swg5Movie9GetStringEii");
int TaggedIteratorLess(void *a, void *b);
void SwgStringRelease(void *o);
void SwgVariableBase_base_dtor(void *o) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void ASHookMapInsertNode(void *out, void *t, void *x, void *y, void *key);
void ASMemberMapInsertNode(void *out, void *t, void *x, void *y, void *key);
void SwgStringMutate(void *s, int pos, int n1, int n2);
void *memcpy(void *d, const void *s, unsigned n);
int MovieControllerUpdateChild(void *a, void *b) __asm__("_ZN3swg15MovieController11UpdateChildEPS0_");
int __eqdf2(double a, double b);
int iprintf(const char *fmt, ...);
int strtod(void *a, int b);
int strtol(void *a, int b, int c);
void ASHookMapEraseSubtree(void *a, int b);
void SwgHeapFree(void *p);
void RbTreeIteratorDecrement(char **it);
void *SwgHeapAlloc(unsigned n);
void __throw_length_error(const char *s) __asm__("_ZSt20__throw_length_errorPKc");

/* @implements 0x0631e8 us ASBooleanToString
   WHAT IT DOES: calls SwgStringFromChars(self, string, tmp) with kASTextTrue if byte 8 of the argument is set, else kASTextFalse, and returns self. */
void *ASBooleanToString(void *o, void *a)
{
    Tmp16 t;
    SwgStringFromChars(o, B(a, 8) ? kASTextTrue : kASTextFalse, &t);
    return o;
}

struct B04e8d8 {
    ~B04e8d8() { ASSObject_base_dtor(this); }
};
struct D0630c0 : B04e8d8 {
    ~D0630c0() { WordVectorDestruct((char *)this + 32); }
};

/* @implements 0x0630c0 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD0Ev
   WHAT IT DOES: destructor: stores the vtable ASFunctionVtable, destroys the member at +32 (WordVectorDestruct) and the base (ASSObject_base_dtor), then calls SwgObjectDelete(self). */
void ASFunction_deleting_dtor(void *o) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD0Ev");
void ASFunction_deleting_dtor(void *o)
{
    *(void **)o = ASFunctionVtable;
    ((D0630c0 *)o)->~D0630c0();
    SwgObjectDelete(o);
}

/* @implements 0x063880 us ASMovieClipRelease
   WHAT IT DOES: walks the pointer vector at +36..+40 and calls MovieControllerRelease(item, 0) on every non-null element. */
void ASMovieClipRelease(void *o)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it)
            MovieControllerRelease(*it, 0);
    }
}

/* @implements 0x0637a4 us ASMovieClipDraw
   WHAT IT DOES: walks the pointer vector at +36..+40 and calls MovieControllerDrawSubClip(owner at +24, item) on every non-null element. */
void ASMovieClipDraw(void *o)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it)
            MovieControllerDrawSubClip((void *)W(o, 24), *it);
    }
}

/* @implements 0x063810 us ASMovieClipOnEvent
   WHAT IT DOES: walks the pointer vector at +36..+40 and calls MovieControllerOnEvent(item, arg) on every non-null element. */
void ASMovieClipOnEvent(void *o, void *a)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it)
            MovieControllerOnEvent(*it, a);
    }
}

/* @implements 0x064188 us ASIntegerShiftRightUnsigned
   WHAT IT DOES: asks the argument object (virtual slot 23) for a level n; if n > 0 divides the int at +8 by 2^n. */
void ASIntegerShiftRightUnsigned(void *o, void *a)
{
    int n = ((vfn_t *)*(void **)a)[23](a);
    if (n > 0) {
        int d = 2;
        for (int i = 1; i < n; i++)
            d *= 2;
        W(o, 8) = W(o, 8) / d;
    }
}

/* @implements 0x0644d0 us ASStringToBoolean
   WHAT IT DOES: returns whether a stream-like object is good: from the buffer at +28 if byte 8 is set, else reads the next character through MovieGetString (or the cached one) and returns whether it is non-zero. */
int ASStringToBoolean(void *o)
{
    if (B(o, 8))
        return W(W(o, 28), -12) != 0;
    char *r;
    int c = W(o, 16);
    if (c == -1) {
        char **p = (char **)W(o, 24);
        *(*p + W(*p, -12)) = kSwgStringTerminal[0];
        r = *p;
    } else {
        r = MovieGetString((void *)W(W(o, 12), 4), 7, c);
    }
    return *r != 0;
}

/* @implements 0x064e98 us ASMemberMapUpperBound
   WHAT IT DOES: tree lower-bound search: descends from the root of tree t comparing key with TaggedIteratorLess and stores the best node into *out, returning out. */
void *ASMemberMapUpperBound(void **out, void *t, void *key)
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

/* @implements 0x064548 us ASStringToNumber
   WHAT IT DOES: returns strtod(stream, 0) on the buffer at +28 if byte 8 is set, else fetches the next character via MovieGetString or the cached one and returns strtod on it. */
int ASStringToNumber(void *o)
{
    if (B(o, 8)) {
        char *q = (char *)W(o, 28);
        *(q + W(q, -12)) = kSwgStringTerminal[0];
        return strtod((void *)W(o, 28), 0);
    }
    void *r;
    int c = W(o, 16);
    if (c == -1) {
        char **p = (char **)W(o, 24);
        *(*p + W(*p, -12)) = kSwgStringTerminal[0];
        r = *p;
    } else {
        r = MovieGetString((void *)W(W(o, 12), 4), 7, c);
    }
    return strtod(r, 0);
}

/* @implements 0x06264c us ASStringToInteger
   WHAT IT DOES: returns strtol(stream, 0, 0) on the buffer at +28 if byte 8 is set, else fetches the next character via MovieGetString or the cached one and returns strtol on it. */
int ASStringToInteger(void *o)
{
    if (B(o, 8)) {
        char *q = (char *)W(o, 28);
        *(q + W(q, -12)) = kSwgStringTerminal[0];
        return strtol((void *)W(o, 28), 0, 0);
    }
    void *r;
    int c = W(o, 16);
    if (c == -1) {
        char **p = (char **)W(o, 24);
        *(*p + W(*p, -12)) = kSwgStringTerminal[0];
        r = *p;
    } else {
        r = MovieGetString((void *)W(W(o, 12), 4), 7, c);
    }
    return strtol(r, 0, 0);
}

/* @implements 0x065060 us SwgStringNewRep
   WHAT IT DOES: allocates a string buffer for a capacity (rounded to the allocator size classes, calling __throw_length_error on overflow) and returns it.
   The empty-destructor guard gives retail's 32-byte frame and _Unwind_Resume pad; the header is written capacity, refcount, length (sched2 swaps the last two). */
void *SwgStringNewRep(unsigned cap)
{
    swgB::GuardE g;
    if (cap > 0x3ffffffc)
        __throw_length_error(kSwgStringCreateText);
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
            ASHookMapEraseSubtree(mp, W(mp->hdr, 4));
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

/* @implements 0x061e30 us SelectorRangeCopyNew
   WHAT IT DOES: std::uninitialized_copy over plain pointers for item selectors (56 bytes): copy-constructs [first, last) at result and returns the end of the copies.
   HOW: a selector is copied member by member, its item range (+12) through that range's own copy constructor. The library's try block leaves no code, but keeps the instructions of the loop in their blocks.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = result; exit: v0 = end of the copies */
swgV::swg11Selector *SelectorRangeCopyNew(swgV::swg11Selector *first, swgV::swg11Selector *last, swgV::swg11Selector *result)
{
    swgV::swg11Selector *cur = result;
    try {
        for (; first != last; ++first, ++cur) swgV::swg11Construct(&*cur, *first);
        return cur;
    } catch (...) { throw; }
}

/* @implements 0x0636fc us ASMovieClipUpdate
   WHAT IT DOES: walks the pointer vector at +36..+40; for each non-null item either calls MovieControllerRelease(item, 0) or MovieControllerUpdateChild(owner at +24, item) depending on byte 340 of the item, then calls MovieControllerRelease again if that byte is set. */
void ASMovieClipUpdate(void *o)
{
    It2 it; it.p = (void **)W(o, 36);
    It2 e; e.p = (void **)W(o, 40);
    for (; it != e; ++it) {
        if (*it) {
            if (B(*it, 340))
                MovieControllerRelease(*it, 0);
            else
                MovieControllerUpdateChild((void *)W(o, 24), *it);
            if (B(*it, 340))
                MovieControllerRelease(*it, 0);
        }
    }
}

/* @implements 0x063bec us ASFloatDivide
   WHAT IT DOES: asks the argument (virtual slot 24) for a double r; if __eqdf2(r, 0.0) is non-zero divides the double at +8 by r, else prints it with iprintf and sets it to kASFloatMax. */
void ASFloatDivide(void *o, void *a)
{
    double r = ((dfn_t *)*(void **)a)[24](a);
    if (__eqdf2(r, 0.0) != 0) {
        DBL(o, 8) = DBL(o, 8) / r;
    } else {
        iprintf(kASFloatDivideWarning, DBL(o, 8));
        DBL(o, 8) = kASFloatMax;
    }
}

/* @implements 0x062050 us SwgStringReplaceSafeChars
   WHAT IT DOES: string replace: checks the new length against the limit (__throw_length_error on overflow), calls SwgStringMutate to open a gap at the iterator position, memcpy's the new characters in and returns self.
   The limit is held in a local (`__dmax <= __dnew`), as in SwgStringReplaceSpan. */
void *SwgStringReplaceSafeChars(char **self, char *i1, char *i2, char *k1, char *k2)
{
    unsigned n2 = k2 - k1;
    unsigned n1 = i2 - i1;
    unsigned dmax = 0x3ffffffc;
    if (dmax <= n2)
        __throw_length_error(kSwgStringReplaceText);
    int pos = i1 - *self;
    SwgStringMutate(self, pos, n1, n2);
    if (n2)
        memcpy(*self + pos, k1, n2);
    return self;
}

/* @implements 0x0616fc us ASHookMapInsertUnique
   WHAT IT DOES: ordered-tree unique insert: walks down comparing the key through TaggedIteratorLess, checks the predecessor for an equal key and either inserts a new node through ASHookMapInsertNode (writing the node and 1) or writes the existing node and 0 to the result pair.
   HOW: the libstdc++ insert_unique shape with the node insert written at both of its call sites (cross-jumping merges them after allocation), the compare through the out-of-line TaggedIteratorLess masked to a byte (as RbTreeInsertUnique).
   WAITS: no
   entry: a0 = result pair, a1 = tree, a2 = key; exit: v0 = a0 */
InsRes *ASHookMapInsertUnique(InsRes *out, char *t, void *key)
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
            ASHookMapInsertNode(&r, t, x, y, key);
            out->ok = 1;
            out->it = r.n;
            return out;
        }
        RbTreeIteratorDecrement((char **)&j);
    }
    if (TaggedIteratorLess((char *)j.n + 16, key) & 0xff) {
        ASHookMapInsertNode(&r, t, x, y, key);
        out->ok = 1;
        out->it = r.n;
        return out;
    }
    out->ok = 0;
    out->it = j.n;
    return out;
}

/* @implements 0x061528 us ASMemberMapInsertUnique
   WHAT IT DOES: ordered-tree unique insert: walks down comparing the key through TaggedIteratorLess, checks the predecessor for an equal key and either inserts a new node through ASMemberMapInsertNode (writing the node and 1) or writes the existing node and 0 to the result pair.
   HOW: the libstdc++ insert_unique shape with the node insert written at both of its call sites (cross-jumping merges them after allocation), the compare through the out-of-line TaggedIteratorLess masked to a byte (as RbTreeInsertUnique).
   WAITS: no
   entry: a0 = result pair, a1 = tree, a2 = key; exit: v0 = a0 */
InsRes *ASMemberMapInsertUnique(InsRes *out, char *t, void *key)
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
            ASMemberMapInsertNode(&r, t, x, y, key);
            out->ok = 1;
            out->it = r.n;
            return out;
        }
        RbTreeIteratorDecrement((char **)&j);
    }
    if (TaggedIteratorLess((char *)j.n + 16, key) & 0xff) {
        ASMemberMapInsertNode(&r, t, x, y, key);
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
void HandleRangeDestroy(void *a, void *b, int c);
void HandleVectorDestruct(void *p);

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

struct M060670 { int w[6]; ~M060670() { HandleVectorDestruct(this); } };
struct D062528 : B04e8d8 {
    int w[6];
    M060670 m;
    ~D062528() {
        M060670 *p = &m;
        void *a = (void *)W(p, 4); void *b = (void *)W(p, 8);
        *(void **)this = ASArrayVtable;
        HandleRangeDestroy(a, b, 0);
    }
};

/* @implements 0x062528 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE5ArrayD1Ev
   WHAT IT DOES: destructor: stores vtable ASArrayVtable, calls HandleRangeDestroy on the member at +24, destroys it (HandleVectorDestruct), then destroys the base (ASSObject_base_dtor). */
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

/* @implements 0x061da4 us ButtonRangeCopyNew
   WHAT IT DOES: std::uninitialized_copy over plain pointers for button controllers (44 bytes): copy-constructs [first, last) at result and returns the end of the copies.
   HOW: a button is copied member by member, its actions (+16) through that range's own copy constructor; the vtable is stored last, since nothing waits for it. The try block is the library's, as in SelectorRangeCopyNew.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = result; exit: v0 = end of the copies */
swgV::swg11Button *ButtonRangeCopyNew(swgV::swg11Button *first, swgV::swg11Button *last, swgV::swg11Button *result)
{
    swgV::swg11Button *cur = result;
    try {
        for (; first != last; ++first, ++cur) swgV::swg11Construct(&*cur, *first);
        return cur;
    } catch (...) { throw; }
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

/* @implements 0x060c80 us MovieCommandRangeDestroy
   WHAT IT DOES: destroys the objects of a list and gives their storage back: std::for_each over a list of object pointers with a functor that holds the memory object.
   HOW: the functor runs the object's destructor (slot 0) and hands the object to the memory object's slot 3; the list iterators are classes with a copy constructor, so they come by address and are advanced there. Returns the functor.
   WAITS: no
   entry: a0 = first (by address), a1 = last (by address), a2 = functor (the memory object); exit: v0 = functor */
struct Object060c80 { virtual void destroy(); };
struct Memory060c80 {
    virtual void v0(); virtual void v1(); virtual void v2();
    virtual void release(Object060c80 *object);         /* 3 */
};
struct Node060c80 { Node060c80 *next, *prev; Object060c80 *value; };
struct Iter060c80 {
    Node060c80 *node;
    Iter060c80(const Iter060c80 &o) : node(o.node) {}
    Object060c80 *&operator*() const { return node->value; }
    Iter060c80 &operator++() { node = node->next; return *this; }
    bool operator!=(const Iter060c80 &o) const { return node != o.node; }
};
struct Destroyer060c80 {
    Memory060c80 *memory;
    void operator()(Object060c80 *object) const { object->destroy(); memory->release(object); }
};
Destroyer060c80 MovieCommandRangeDestroy(Iter060c80 first, Iter060c80 last, Destroyer060c80 f)
{
    for (; first != last; ++first) f(*first);
    return f;
}

int SwgStringReplaceSpan(void *a, void *b, void *c, int d, int e);
struct L062108 { int w[4]; ~L062108() { SwgStringRelease(this); } };
struct Tmp16;
void SwgStringConstructRange(void *o, void *a, void *b, void *c);
struct Tmp16b : Tmp16 { Tmp16b() {} };
L062108 f_065634r(void *a, void *b, const Tmp16 &c) __asm__("SwgStringConstructRange");
struct L062108b : L062108 {
    L062108b(void *a, void *b, const Tmp16 &c) { SwgStringConstructRange(this, a, b, (void *)&c); }
};

/* @implements 0x062108 us SwgStringReplaceViaCopy
   WHAT IT DOES: builds a temporary via SwgStringConstructRange, then calls SwgStringReplaceSpan(a, b, c, t, t + t[-12]) with its first word and returns the result, destroying the temporary (SwgStringRelease).
   HOW: the object is constructed by a ctor that takes a 16-byte empty-destructor temporary (so the object's dtor is registered only after SwgStringConstructRange returns, the object sits at sp+0 and the temporary at sp+16, as retail).
   Remaining difference: retail has a second landing pad (a bare _Unwind_Resume stub for the SwgStringConstructRange call, 8 bytes, which the other pad jumps to); the temporary's empty cleanup leaves no pad here, while a named empty-dtor local declared after the object gives the pad but puts the slots the wrong way round. */
int SwgStringReplaceViaCopy(void *a, void *b, void *c, void *d, void *e)
{
    L062108 l = f_065634r(d, e, Tmp16b());
    int t = l.w[0];
    return SwgStringReplaceSpan(a, b, c, t, t + W(t, -12));
}

extern char ASMovieClipVtable[];
void ASLevelMapEraseSubtree(void *t, int n);
void SwgClipVectorDestruct(void *p);
struct EmA063 { ~EmA063() {} };
static inline void FreeA063(void *p) { SwgHeapFree(p); }
struct HdrA : EmA063 { int a; int hdr; ~HdrA() { FreeA063((void *)hdr); } };
struct Tree063 : HdrA {
    int cnt;
    ~Tree063() {
        if (cnt) {
            ASLevelMapEraseSubtree(this, W(hdr, 4));
            cnt = 0;
            W(hdr, 8) = hdr;
            W(hdr, 4) = 0;
            W(hdr, 12) = hdr;
        }
    }
};
struct M05f4a0 { int w[4]; ~M05f4a0() { SwgClipVectorDestruct(this); } };
struct D06357c : B04e8d8 {
    int w[8];
    M05f4a0 m;
    Tree063 t;
    ~D06357c() { *(void **)this = ASMovieClipVtable; }
};

/* @implements 0x06357c us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipD1Ev
   WHAT IT DOES: destructor: stores vtable ASMovieClipVtable, empties the tree member at +48 (ASLevelMapEraseSubtree, reset header), frees its header (SwgHeapFree), destroys the member at +32 (SwgClipVectorDestruct) and the base (ASSObject_base_dtor).
   HOW: the tree header owner has an empty-destructor base (retail's bare second landing pad) and frees through an inline function (the argument stays a pseudo, so sched1 hoists its load above the exception-pointer copy), as ASMemberMapDestruct.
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
/* @implements 0x061f88 us SelectorRangeCopyNewIter
   WHAT IT DOES: std::uninitialized_copy over vector iterators for item selectors (56 bytes): copy-constructs [first, last) at result and returns the end of the copies.
   HOW: as SelectorRangeCopyNew on class iterators, the first of which has a frame slot; nothing in a selector is a pointer to a selector, so the loop keeps the cursor in a register and stores it at the end.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = result; exit: v0 = end of the copies */
swgV::swg11Iter<swgV::swg11Selector> SelectorRangeCopyNewIter(swgV::swg11Iter<swgV::swg11Selector> first, swgV::swg11Iter<swgV::swg11Selector> last, swgV::swg11Iter<swgV::swg11Selector> result)
{
    swgV::swg11Iter<swgV::swg11Selector> cur(result);
    try {
        for (; first != last; ++first, ++cur) swgV::swg11Construct(&*cur, *first);
        return cur;
    } catch (...) { throw; }
}

void SwgHandleAssign(void *d, void *s);
void SwgHandleReset(void *p);
struct Rng8 { char *b; char *c; };
/* @implements 0x065670 us HandleVectorEraseRange
   WHAT IT DOES: erases the range [first, last) of a vector of handles: assigns the tail down over it, releases the handles left over at the end and pulls the end back. Returns first.
   HOW: the library's vector erase: copy (a counted loop on the bare pointers, its result wrapped in an iterator), then _Destroy with a class iterator, whose cursor lives in a stack slot.
   WAITS: no
   entry: a0 = vector, a1 = first, a2 = last; exit: v0 = first */
swgE::swg12Iter HandleVectorEraseRange(swgE::swg12HandleVector *items, swgE::swg12Iter first, swgE::swg12Iter last)
{
    using namespace swgE;
    swg12Iter i(swg12Copy(last, items->end(), first));
    swg12Destroy(i, items->end());
    items->last = items->last - (last - first);
    return first;
}

void SwgStringCopy(void *s, int a);
void SwgStringAssign(void *a, void *b);
void SwgStringAppend(void *a, void *b);
/* @implements 0x0645e0 us ASStringAdd
   WHAT IT DOES: appends another value's text to a script string, first turning the string's key into text of its own.
   HOW: slot 27 of ASStringVtable. The key's text is a temporary assigned to the member; the other value's text comes from its slot 21.
   WAITS: no
   entry: a0 = string value, a1 = value to append; exit: none */
void ASStringAdd(swgE::swg12StringValue *self, swgE::swg12Value *other)
{
    if (!self->hasText) {
        self->hasText = true;
        self->text = self->keyText();
    }
    self->text += other->toString();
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
int ASContextFrameFromValue(void *, void *, void *);
void MovieControllerGotoFrame(void *, void *);
void MovieControllerPlay(void *);
extern char ASIntegerVtable[];
extern char ASFloatVtable[];
extern char ASBooleanVtable[];
int MovieControllerGetShownFrame(void *) __asm__("_ZNK3swg15MovieController13GetShownFrameEv");
void MovieControllerGetPosition(void *, float *, float *) __asm__("_ZNK3swg15MovieController11GetPositionEPfS1_");
void MovieControllerSetPosition(void *, float *, float *) __asm__("_ZN3swg15MovieController11SetPositionEPKfS2_");
double atan2(double, double);
double pow(double, double);
void ASContextSwapClipDepths(void *, void *, int);
void ASContextSetClipDepth(void *, void *, int);
int MovieTestBit(void *, int) __asm__("_ZN3swg5Movie7TestBitEa");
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
double acos(double);
double asin(double);
double atan(double);
double ceil(double);
double cos(double);
double exp(double);
double floor(double);
double log(double);
double sin(double);
double sqrt(double);
double tan(double);
}

inline double vc(char *obj) {
    void *a = **(void ***)(obj + 52);
    return ((double (*)(void *))((void **)*(void **)a)[24])(a);
}

extern "C" {
int MovieControllerGetFrameCount(void *) __asm__("_ZNK3swg15MovieController13GetFrameCountEv");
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

double acos(double);
double asin(double);
double atan(double);
double ceil(double);
double cos(double);
double exp(double);
double floor(double);
double log(double);
double sin(double);
double sqrt(double);
double tan(double);

struct Sx3 { int a, b, c; };
struct Pa { };
typedef Sx3 (Pa::*PMf)(void *);
extern PMf ASMathMethods[];
struct Xi { int p[3]; int idx; };
/* @implements 0x066c60 us ASMathHandlerInvoke
   WHAT IT DOES: runs a built-in method of the Math object: the entry's number selects a member function of the table ASMathMethods, which gets the way of the call (0 = read, else write or call) and returns a value handle.
   HOW: a call through a pointer to member kept in a local; the handle is built in the caller's place.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = how, a3 = entry; exit: v0 = a0 */
swgF::swg13Handle ASMathHandlerInvoke(swgF::swg13Hooked *self, int how, const swgF::swg13HookName *hook) {
    swgF::swg13Method method = swgF::swg13MathMethods[hook->method];
    return (self->get()->*method)(how);
}

struct It4 { int *p; It4() {} It4(const It4 &o) { p = o.p; } void inc() { p = (int *)*p; } It4 &operator=(const It4 &o) { p = o.p; return *this; } };
void HandleListErase(void *, void *, void *);
/* @implements 0x069ea0 us HandleListRemove
   WHAT IT DOES: removes every handle to the given object from a list of handles.
   HOW: the library's list::remove: the next position is taken before the element is erased.
   WAITS: no
   entry: a0 = list, a1 = handle to compare with; exit: none */
void HandleListRemove(swgF::swg13HandleList *list, const swgF::swg13Handle &value) {
    swgF::swg13ListIter first = list->begin();
    swgF::swg13ListIter last = list->end();
    while (first != last) {
        swgF::swg13ListIter next = first;
        ++next;
        if (value == *first) list->erase(first);
        first = next;
    }
}

char *SwgClipMapGetOrAdd(void *, void *) __attribute__((pure)); /* retail defines the (read-only) find earlier in this TU, so the compiler saw it as pure and gave its call arm no unlikely-call penalty */
/* @implements 0x068808 us ASMovieClipGetParent
   WHAT IT DOES: returns a reference-counted handle copied from the entry the player's object at +40 holds for the key (virtual slot 9 of the +44 object, field +20): looked up through SwgClipMapGetOrAdd when the key is non-zero, otherwise the default handle at +280; the count is incremented.
   HOW: one `return` per arm (per-arm loads, cross-jumped stores); the lookup is declared pure so its arm stays in line.
   WAITS: no
   entry: a0 = result slot, a1 = the object (retail has no self argument); exit: the handle copy. */
H ASMovieClipGetParent(char *o) {
    void *v = *(void **)(o + 44);
    char *w = ((char *(*)(void *))((void **)*(void **)v)[9])(v);
    int k = *(int *)(w + 20);
    if (k) return *(H *)(SwgClipMapGetOrAdd(*(char **)(o + 40) + 348, &k) + 16);
    else return *(H *)(*(char **)(o + 40) + 280);
}

void ASLevelMapFind(void *, void *, void *);
void *RbTreeRebalanceForErase(void *, void *, void *, void *);
void SwgHeapFree(void *);
/* @implements 0x06b050 us ASMovieClipDropLevel
   WHAT IT DOES: finds the node for the key in the tree at +48 (ASLevelMapFind); if found, clears the slot of the table at +36 indexed by the node's field +20 when it still holds the key, unlinks the node (RbTreeRebalanceForErase), frees it (SwgHeapFree) and decrements the tree's count at +8. */
void ASMovieClipDropLevel(char *self, int k) {
    It4 out; It4 end; It4 c1; It4 c2;
    char *t = self + 48;
    ASLevelMapFind(&out, t, &k);
    int *hdr = *(int **)(t + 4); int *n = out.p;
    end.p = hdr;
    if (n != hdr) {
        int **slot = (int **)(*(char **)(self + 36) + n[5] * 4);
        if ((int)*slot == k) *slot = 0;
        c1.p = n;
        c2.p = n;
        SwgHeapFree(RbTreeRebalanceForErase(n, hdr + 1, hdr + 2, hdr + 3));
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
void ASContextDuplicateMovieClip(void *, int, void *, int);
/* @implements 0x067cbc us ASMovieClipDuplicateMovieClip
   WHAT IT DOES: calls virtual slot 20 of the object at +52 (with the object at +40, result into a local), virtual slot 23 of its second element, and passes the slot-9 result of the +44 object, the local and that value with the +40 object to ASContextDuplicateMovieClip; returns an empty reference through SwgHandleInit. */
Ref ASMovieClipDuplicateMovieClip(char *o) {
    void *v = *(void **)(o + 44);
    int s1 = ((int (*)(void *))((void **)*(void **)v)[9])(v);
    Q2 *a = **(Q2 ***)(o + 52);
    Sx sp = a->s20(*(void **)(o + 40));
    Q2 *d = ((Q2 **)*(void **)(o + 52))[2];
    int x = d->s23();
    ASContextDuplicateMovieClip(*(void **)(o + 40), s1, &sp, x);
    return Ref(0);
}

void SwgStringRelease(void *);
void MovieControllerLoadMovie(int, int) __asm__("_ZN3swg15MovieController9LoadMovieEi");
extern char kSwgStringTerminal[];
struct Sd { int w[4]; ~Sd() { SwgStringRelease(this); } };
struct Q {
 virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
 virtual void s5(); virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9();
 virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
 virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
 virtual void s20(); virtual Sd s21();
};
/* @implements 0x068248 us ASMovieClipLoadMovie
   WHAT IT DOES: obtains the output stream object from virtual slot 21 of the object at +52, stores the character at kSwgStringTerminal into its virtual base, passes the slot-9 result of the +44 object and the stream to MovieControllerLoadMovie, destroys the stream (SwgStringRelease) and returns an empty reference. */
Ref ASMovieClipLoadMovie(char *o) {
    void *v = *(void **)(o + 44);
    int s1 = ((int (*)(void *))((void **)*(void **)v)[9])(v);
    Q *a = **(Q ***)(o + 52);
    {
        Sd sp = a->s21();
        int *vt = (int *)sp.w[0];
        *((char *)vt + vt[-3]) = kSwgStringTerminal[0];
        MovieControllerLoadMovie(s1, sp.w[0]);
    }
    return Ref(0);
}

struct Pv { virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4(const void *); };
extern char kASTextEmpty[];
inline const void *sdstr(const Sd &s) {
    int *vt = (int *)s.w[0];
    *((char *)vt + vt[-3]) = kSwgStringTerminal[0];
    return (const void *)s.w[0];
}
/* @implements 0x0674e8 us ASSoundStop
   WHAT IT DOES: if the object at +228 of the one at +56 exists, calls its virtual slot 4 with a string: when the count at +48 is positive, the text of a stream obtained from virtual slot 21 of the +52 object (a character stored into its virtual base), otherwise the constant string kASTextEmpty; the temporary stream is destroyed afterwards; returns an empty reference. */
Ref ASSoundStop(char *o) {
    Pv *p = *(Pv **)(*(char **)(o + 56) + 228);
    if (p) {
        p->s4(*(int *)(o + 48) > 0 ? sdstr((**(Q ***)(o + 52))->s21()) : (const void *)kASTextEmpty);
    }
    return Ref(0);
}

extern double kASAlphaPercent;
/* @implements 0x0675cc us ASMovieClipAccessAlpha
   WHAT IT DOES: with the slot-9 result of the +44 object: when the flag is zero returns a reference to a new double object holding the float at +140 times 100; otherwise stores the slot-24 value of the +52 object divided by 100 into the float at +140 and returns an empty reference. */
Ref ASMovieClipAccessAlpha(char *o, int flag) {
    char *s = (char *)vc9(o);
    if (flag == 0) {
        return Ref(new NumD(*(float *)(s + 140) * 100.0f));
    }
    *(float *)(s + 140) = (float)(vc(o) / kASAlphaPercent);
    return Ref(0);
}

struct T64 { float x; float pad[4]; float y; };
/* @implements 0x069538 us ASMovieClipAccessXScale
   WHAT IT DOES: reads the two floats at +64 and +84 of the slot-9 object of the +44 object; with a zero flag returns a reference to a new double object holding the first, otherwise stores the slot-24 value of the +52 object as the first float, writes the second back and returns an empty reference. */
Ref ASMovieClipAccessXScale(char *o, int flag) {
    char *s = (char *)vc9(o);
    T64 *t = (T64 *)(s + 64);
    float x = t->x;
    float y = t->y;
    if (flag == 0) return Ref(new NumD(x));
    t->x = (float)vc(o);
    t->y = y;
    return Ref(0);
}
/* @implements 0x0697b4 us ASMovieClipAccessYScale
   WHAT IT DOES: as ASMovieClipAccessXScale with the roles of the two floats swapped: the second float (+84) is read or replaced by the slot-24 value and the first (+64) is written back unchanged. */
Ref ASMovieClipAccessYScale(char *o, int flag) {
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
/* @implements 0x06898c us ASMovieClipAccessRotation
   WHAT IT DOES: with a zero flag returns a reference to a new double object holding the angle float at +160 of the slot-9 object; otherwise stores the slot-24 value of the +52 object there, converts degrees to radians and writes the 2x2 rotation (cos, sin, -sin, cos) into the matrix floats at +64. */
Ref ASMovieClipAccessRotation(char *o, int flag) {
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
void ASContextAttachMovie(void *, void *, void *, void *, int, void *);
struct Hd {
    int a; int *rc;
    Hd(void *p) { SwgHandleInit(this, p); }
    Hd(const Hd &o) { a = o.a; rc = o.rc; if (rc) ++*rc; }
    ~Hd() { SwgHandleReset(this); }
};
/* @implements 0x067788 us ASMovieClipAttachMovie
   WHAT IT DOES: builds two stream-like results from virtual slot 20 of the first and third elements of the +52 table (with the +40 object), takes the slot-23 value of its fifth element, makes a handle (a copy of the one at +24 of the table when the mode at +48 is 4, otherwise empty) and passes everything with the +40 and +44 objects to ASContextAttachMovie; destroys the handle and returns an empty reference. */
Ref ASMovieClipAttachMovie(char *o) {
    void **tb = *(void ***)(o + 52);
    Q2 *a = (Q2 *)tb[0];
    Sx sp0 = a->s20(*(void **)(o + 40));
    Q2 *b = (Q2 *)((void **)*(void **)(o + 52))[2];
    Sx sp16 = b->s20(*(void **)(o + 40));
    Q2 *d = (Q2 *)((void **)*(void **)(o + 52))[4];
    int x = d->s23();
    {
        Hd h = (*(int *)(o + 48) == 4) ? Hd(*(Hd *)((char *)*(void **)(o + 52) + 24)) : Hd(0);
        ASContextAttachMovie(*(void **)(o + 40), *(void **)(o + 44), &sp0, &sp16, x, &h);
    }
    return Ref(0);
}

extern double kASMathRoundHalf;
int __fixdfsi(double);
/* @implements 0x06ac38 us ASMathRound
   WHAT IT DOES: takes the slot-24 value of the +52 object, rounds it to an integer (floor, plus one when the fractional part is at least kASMathRoundHalf) and returns a reference to a new integer object holding it. */
Ref ASMathRound(char *o) {
    double d = vc(o);
    double fl = floor(d);
    int i = __fixdfsi(fl);
    if (!(d - fl < kASMathRoundHalf)) return Ref(new NumI(i + 1));
    return Ref(new NumI(i));
}

void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void MovieControllerSetSlot(void *, void *, int) __asm__("_ZN3swg15MovieController7SetSlotEii");
int MovieControllerGetSlot(void *, void *) __asm__("_ZN3swg15MovieController7GetSlotEi");
void ASFunctionConstruct(void *, void *, int, int, int);
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE");
extern char ASFunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE");
struct Ob48 {
    char b[48];
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
    Ob48(char *o, int c, int d, int e) { ASFunctionConstruct(this, *(void **)(o + 40), c, d, e); }
};
/* @implements 0x0698e4 us ASMovieClipAccessEventHandler
   WHAT IT DOES: a clip's event handler property (the slot tells which event): written, the clip's slot gets the code position of the script function in the first argument, or -1 when that is no function, and an empty handle is returned; read, a new function value for the slot's code position, without parameters.
   HOW: the cast is retail's dynamic_cast: a null test, then the run-time call, which only reads.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = 0 to read, a3 = event slot; exit: v0 = a0 */
Ref ASMovieClipAccessEventHandler(char *o, int how, void *slot) {
    void *clip = vc9(o);
    if (how) {
        swgF::swg13Variable *value = ((swgF::swg13Hooked *)o)->args[0].object;
        unsigned function;
        if (value == 0 || (function = (unsigned)swgF::swg13DynamicCast(value, swgF::swg13VariableType, swgF::swg13FunctionType, 0)) == 0)
            MovieControllerSetSlot(clip, slot, -1);
        else
            MovieControllerSetSlot(clip, slot, ((swgF::swg13Function *)function)->entry);
        return Ref(0);
    }
    return Ref(new Ob48(o, MovieControllerGetSlot(clip, slot), 0, 0));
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
/* @implements 0x067390 us ASSoundStart
   WHAT IT DOES: when the object at +228 of the +56 object and the +44 object both exist and the +44 object dynamic-casts to the target class, obtains the text of a stream from its virtual slot 21 (a character stored into the stream's virtual base), reads an optional float (the slot-24 value when the count at +48 is positive) and an integer (1, or the slot-23 value when the count is at least 2), and passes text, integer and float to virtual slot 3 of the +228 object; destroys the stream and returns an empty reference. */
Ref ASSoundStart(char *o) {
    Pw *p = *(Pw **)(*(char **)(o + 56) + 228);
    if (p && *(void **)(o + 44)) {
        char *r = (char *)__dynamic_cast(*(void **)(o + 44), ASVariableTypeInfo, ASSoundObjectTypeInfo, 0);
        if (r) {
            Sd sp = ((Q *)(r + 24))->s21();
            int *vt = (int *)sp.w[0];
            *((char *)vt + vt[-3]) = kSwgStringTerminal[0];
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
/* @implements 0x069f28 us ASMathAbs
   WHAT IT DOES: absolute value of the number held by the +52 object: when its type code (virtual slot 6) is 6 returns a reference to a new double object holding the absolute value of the slot-24 value, otherwise to a new integer object holding the absolute value of the slot-23 value. */
Ref ASMathAbs(char *o) {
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
extern int g_swgHeapReady, g_swgHeapRequestedSize;
extern void *g_swgHeapArena;
extern unsigned g_swgHeapBase, g_swgHeapSize, g_swgHeapUsedBlocks, g_swgHeapClassCount, g_swgHeapClassShift, g_swgHeapTop, g_swgHeapBytesLeft, g_swgHeapLargeBlocks, g_swgHeapLeastLeft;
extern unsigned *g_swgHeapFreeLists;
void *OperatorNewArray(unsigned) __asm__("_Znaj");
int SwgHeapSizeClass(int);
void *memset(void *, int, unsigned);
int SwgMeasureText(void *, int);
void f_046de0a(void *, int, int, int, int, int, float, float, float, float) __asm__("SwgDrawTextCentred");
void f_0477b0a(void *, int, int, int, int, int, float, float, float, float) __asm__("SwgDrawText");
void SwgHeapFree(void *);
void Movie_dtor(void *) __asm__("_ZN3swg5MovieD1Ev");
#define VC(o, k) ((*(void (***)(void *))(o))[k](o))
void CallTextureLists(int) __asm__("_Z16CallTextureListsPN6RRBios14TextureManager5CInfoE");
void *AllocFrameData(unsigned) __asm__("_Z14AllocFrameDataj");
void GuSetScissor(int, int, int, int);
void GuDrawArray(int, int, int, int, void *);
void *memcpy(void *, const void *, unsigned);
void BeginCallList(void) throw();
void EndCallList(void) throw();
void SwgBeginQuadState(void *) throw();
void SwgEndQuadState(void *) throw();
int NextCallListStart(void) throw() __asm__("_Z17NextCallListStartv");
void CloseCallList(int) throw() __asm__("_Z13CloseCallListPj");
int EndDiscMask(int, void *) throw();
int WriteDiscMask(int, void *) throw();
int SwgWriteQuad(void *, void *, int, int) throw();


/* @implements 0x04c3c8 us SpriteGroupMove
   WHAT IT DOES: puts a sprite of the player at (x, y) from its starting place.
   HOW: adds the offset to the four starting corners, then notes the 64-pixel columns covered; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   WAITS: no
   entry: a0 = player, a1 = sprite, f12, f13 = offset; exit: none */
void SpriteGroupMove(swg3a::Swg03Player *self, int index, float x, float y) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        for (int i = 0; i < 4; i++) {
            quad->vertex[i].x = quad->x[i] + x;
            quad->vertex[i].y = quad->y[i] + y;
        }
        float edge = quad->vertex[0].x;
        if (quad->vertex[1].x < edge) edge = quad->vertex[1].x;
        if (quad->vertex[2].x < edge) edge = quad->vertex[2].x;
        if (quad->vertex[3].x < edge) edge = quad->vertex[3].x;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = quad->vertex[0].x;
        if (edge < quad->vertex[1].x) edge = quad->vertex[1].x;
        if (edge < quad->vertex[2].x) edge = quad->vertex[2].x;
        if (edge < quad->vertex[3].x) edge = quad->vertex[3].x;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
    }
}

/* @implements 0x04d548 us MovieDrawEntries
   WHAT IT DOES: runs the NextCallListStart bracketed pass over the entries of the 172-byte array, dispatching each by its flags to SwgWriteQuad, WriteDiscMask or EndDiscMask, then closes with CloseCallList. */
void MovieDrawEntries(char *s) {
    int loc[4];
    int v, i;
    unsigned char *e;
    BeginCallList();
    SwgBeginQuadState(loc);
    EndCallList();
    e = *(unsigned char **)(s + 36);
    v = NextCallListStart();
    for (i = 0; i < *(int *)(s + 32); i++, e += 172) {
        if (e[136]) {
            v = SwgWriteQuad(loc, e, *(int *)(s + 52), v);
        } else if (e[164] == 1) {
            v = WriteDiscMask(v, e);
        } else if (e[164] == 2) {
            v = EndDiscMask(v, e);
        }
    }
    CloseCallList(v);
    BeginCallList();
    SwgEndQuadState(loc);
    EndCallList();
}

/* @implements 0x04c278 us SpriteGroupMoveTo
   WHAT IT DOES: moves a sprite of the player so that its first corner lies at (x, y).
   HOW: the place is turned into an offset from the first starting corner and added to all four, then the 64-pixel columns covered are noted; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   WAITS: no
   entry: a0 = player, a1 = sprite, f12, f13 = place; exit: none */
void SpriteGroupMoveTo(swg3a::Swg03Player *self, int index, float x, float y) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        x -= quad->x[0];
        y -= quad->y[0];
        for (int i = 0; i < 4; i++) {
            quad->vertex[i].x = quad->x[i] + x;
            quad->vertex[i].y = quad->y[i] + y;
        }
        float edge = quad->vertex[0].x;
        if (quad->vertex[1].x < edge) edge = quad->vertex[1].x;
        if (quad->vertex[2].x < edge) edge = quad->vertex[2].x;
        if (quad->vertex[3].x < edge) edge = quad->vertex[3].x;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = quad->vertex[0].x;
        if (edge < quad->vertex[1].x) edge = quad->vertex[1].x;
        if (edge < quad->vertex[2].x) edge = quad->vertex[2].x;
        if (edge < quad->vertex[3].x) edge = quad->vertex[3].x;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
    }
}
/* @implements 0x04bf6c us SpriteGroupSetCorners
   WHAT IT DOES: gives a sprite of the player four new corners, each with its place on the screen and in the texture.
   HOW: copies the corners one by one, the texture place cut to whole pixels, then notes the 64-pixel columns covered; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   WAITS: no
   entry: a0 = player, a1 = sprite, a2 = four corners of x, y, u, v; exit: none */
void SpriteGroupSetCorners(swg3a::Swg03Player *self, int index, swg3a::Swg03Corner *corner) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        swg3a::Swg03Vertex *vertex = quad->vertex;
        for (int i = 0; i < 4; i++) {
            vertex->u = (int)corner->u;
            vertex->v = (int)corner->v;
            vertex->x = corner->x;
            vertex->y = corner->y;
            corner++;
            vertex++;
        }
        float edge = quad->vertex[0].x;
        if (quad->vertex[1].x < edge) edge = quad->vertex[1].x;
        if (quad->vertex[2].x < edge) edge = quad->vertex[2].x;
        if (quad->vertex[3].x < edge) edge = quad->vertex[3].x;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = quad->vertex[0].x;
        if (edge < quad->vertex[1].x) edge = quad->vertex[1].x;
        if (edge < quad->vertex[2].x) edge = quad->vertex[2].x;
        if (edge < quad->vertex[3].x) edge = quad->vertex[3].x;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
    }
}

/* @implements 0x045e58 us SwgDrawQuad
   WHAT IT DOES: when the cached value at offset 0 differs from the one at 124 of the descriptor a1, calls CallTextureLists and updates it; copies the 80-byte descriptor into a block from AllocFrameData and, for each index from a1[80] up to a1[84], calls GuSetScissor and GuDrawArray; returns 0. */
int SwgDrawQuad(int *s, char *a1) {
    if (*s != *(int *)(a1 + 124)) {
        CallTextureLists(*(int *)(a1 + 124));
        *s = *(int *)(a1 + 124);
    }
    void *t = AllocFrameData(80);
    __builtin_memcpy(t, a1, 80);
    int i = *(int *)(a1 + 80);
    if (i < *(int *)(a1 + 84)) {
        do {
            GuSetScissor(i << 6, 0, 64, 272);
            GuDrawArray(4, 0x80019e, 4, 0, t);
            i++;
        } while (i < *(int *)(a1 + 84));
    }
    return 0;
}

/* @implements 0x04c7b8 us SpriteGroupSetCornerColors
   WHAT IT DOES: packs four float channels (scaled by 255 and converted to unsigned bytes) from the arrays r, g, b and a into the colour word of each corner of the player's quad `index`, at offset 4 + 20*i. */
void SpriteGroupSetCornerColors(swg3a::Swg03Player *self, int index, float *r, float *g, float *b, float *a) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        unsigned *w = &quad->vertex[0].colour;
        for (int i = 0; i < 4; i++) {
            *w = (ChannelToByte(r[i]) & 0xff) | (ChannelToByte(g[i]) & 0xff) << 8 |
                 (ChannelToByte(b[i]) & 0xff) << 16 | ChannelToByte(a[i]) << 24;
            w += 5;
        }
    }
}

/* any of the movie's objects, seen only through its virtual destructor */
struct Swg03Owned { virtual ~Swg03Owned(); };
static inline void Swg03Destroy(void *object) {
    ((Swg03Owned *)object)->~Swg03Owned();
    SwgHeapFree(object);
}

/* @implements 0x04b724 us SwgMovieRelease
   WHAT IT DOES: takes a player's movie down and leaves the player without one.
   HOW: the callback object (with its two tables), the sound controller and the renderer are destroyed only when the player made them; the movie, its script machine and its memory always. The movie is kept as a plain word: retail guesses nothing about its null tests, so its destruction lies behind the function's end.
   WAITS: no
   entry: a0 = player; exit: none */
void SwgMovieRelease(swg3a::Swg03Player *self) {
    unsigned movie = (unsigned)self->movie;
    if (movie) {
        swg3a::Swg03Memory *memory = ((swg3a::Swg03Movie *)movie)->memory;
        void *renderer = ((swg3a::Swg03Movie *)movie)->renderer;
        swg3a::Swg03Sound *sound = ((swg3a::Swg03Movie *)movie)->sound;
        swg3a::Swg03CallBack *callBack = ((swg3a::Swg03Movie *)movie)->callBack;
        if (callBack && self->ownsCallBack) {
            if (callBack->pictures) SwgHeapFree(callBack->pictures);
            callBack->pictures = 0;
            if (callBack->texts) SwgHeapFree(callBack->texts);
            callBack->texts = 0;
            Swg03Destroy(callBack);
        }
        if (sound && self->ownsSound) Swg03Destroy(sound);
        if (renderer && self->ownsRenderer) Swg03Destroy(renderer);
        if (movie) {
            Movie_dtor((char *)movie);
            SwgHeapFree((void *)movie);
        }
        Swg03Owned *context = (Swg03Owned *)((swg3a::Swg03Movie *)movie)->context;
        delete context;
        delete (Swg03Owned *)memory;
        self->movie = 0;
    }
}

extern "C" {
int SwgMeasureLine(void *drawer, int key, int width) __asm__("SwgMeasureText");
}
/* a text of a movie: which message, how it lies about its point, and its colour */
enum Swg02Align { SWG02_LEFT = 0, SWG02_RIGHT = 20, SWG02_CENTRE = 40 };
struct Swg02TextItem {
    int key;
    short w4;
    unsigned short align;       /* +6 */
    char pad8[12];
    unsigned char colour[4];    /* +20 */
};
/* where and in which colour a movie object is drawn */
struct Swg02Placement {
    float matrix[4][4];         /* the last row is the position */
    float r, g, b, a;           /* +64 */
};
struct Swg02TextOwner {
    char pad0[20];
    int textures;               /* +20, table of texture numbers */
    void *drawer;               /* +24 */
};

/* @implements 0x049e0c us AnCSwgRendererDrawText
   WHAT IT DOES: draws a movie's text item at its placement: a right aligned text is moved left by its width, a centred one by half of it, and both are drawn like a left aligned one; any other alignment is drawn with SwgDrawTextCentred. The colour is the placement's times the item's.
   HOW: SwgMeasureText takes the line width 480 as its third argument; that argument is set ahead of the alignment tests, which keeps y in a float register until the draw calls.
   WAITS: no
   entry: a0 = owner (texture table, drawer), a1 = item, a2 = unused, a3 = placement; exit: drawn */
void AnCSwgRendererDrawText(Swg02TextOwner *owner, Swg02TextItem *item, int unused, Swg02Placement *place) {
    int x = (int)place->matrix[3][0];
    int y = (int)place->matrix[3][1];
    unsigned align = item->align;
    int length;
    if (align != SWG02_LEFT) {
        if (align == SWG02_RIGHT) {
            length = SwgMeasureLine(owner->drawer, item->key, 480);
            x -= length;
        } else if (align == SWG02_CENTRE) {
            length = SwgMeasureLine(owner->drawer, item->key, 480);
            x -= length / 2;
        } else {
            f_046de0a(owner->drawer, x, y, item->key, 480, owner->textures,
                      place->r * (item->colour[0] / 255.0f), place->g * (item->colour[1] / 255.0f),
                      place->b * (item->colour[2] / 255.0f), place->a * (item->colour[3] / 255.0f));
            return;
        }
    }
    f_0477b0a(owner->drawer, x, y, item->key, 480, owner->textures,
              place->r * (item->colour[0] / 255.0f), place->g * (item->colour[1] / 255.0f),
              place->b * (item->colour[2] / 255.0f), place->a * (item->colour[3] / 255.0f));
}

/* @implements 0x0451b4 us SwgHeapInit
   WHAT IT DOES: one-time init of the SWG player's heap: returns 1 when g_swgHeapReady is already set; otherwise allocates the a0-byte arena (OperatorNewArray), sets up the 10-bucket free-list table (memset), computes the aligned remaining size and publishes the arena globals, sets g_swgHeapReady and returns 0. */
int SwgHeapInit(unsigned a0) {
    if (g_swgHeapReady) return 1;
    void *p = OperatorNewArray(a0);
    g_swgHeapArena = p;
    g_swgHeapBase = (unsigned)p;
    g_swgHeapClassCount = 10;
    g_swgHeapSize = a0;
    g_swgHeapClassShift = SwgHeapSizeClass(16) - 1;
    unsigned n = g_swgHeapClassCount << 2;
    g_swgHeapFreeLists = (unsigned *)g_swgHeapBase;
    memset((void *)g_swgHeapBase, 0, n);
    unsigned e = (g_swgHeapBase + n + 15) & ~15u;
    unsigned r = g_swgHeapSize - (e - g_swgHeapBase);
    g_swgHeapLeastLeft = g_swgHeapBytesLeft = r;
    g_swgHeapRequestedSize = a0;
    g_swgHeapReady = 1;
    g_swgHeapTop = e;
    g_swgHeapLargeBlocks = 0;
    g_swgHeapUsedBlocks = 0;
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
void ASHookMapEraseSubtree(void *, void *);
void SwgStringCopy(void *, void *);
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
        SwgStringCopy(&s, &o->s);
    }
};
extern "C" {
/* @implements 0x0642c0 us ASStringClone
   WHAT IT DOES: clones an object: allocates 32 bytes, copies the byte and four words and the string member.
   HOW: the four words are named fields (not an array), so the loads from the source are not ordered behind the stores into the clone and all five load first, as retail does.
   WAITS: no
   entry: a0 = source; exit: v0 = the clone */
void *ASStringClone(Obj0 *o) { return new Obj0(o); }
}

struct Node1 { Node1*l; Node1*p; Node1*r; Node1*q; };
struct Lst1 { int pad; Node1 *head; int size;
 void clear(){
  if (size) {
    ASHookMapEraseSubtree(this, head->p);
    size=0;
    head->r = head;
    head->p = 0;
    head->q = head;
  } }
 ~Lst1(){ Node1 *h = head; SwgHeapFree(h);} };
struct BaseT { void *vt; int w[5]; ~BaseT() { ASSObject_base_dtor(this); } };
struct Tr1 : BaseT { Lst1 m; ~Tr1() { vt = ASPropertyHandlerVtable; m.clear(); } };
extern "C" void SwgClipVectorDestruct(void *);
extern "C" void ASLevelMapEraseSubtree(void *, void *);
struct Lst2 { int pad; Node1 *head; int size;
 void clear(){
  if (size) {
    ASLevelMapEraseSubtree(this, head->p);
    size=0;
    head->r = head;
    head->p = 0;
    head->q = head;
  } }
 ~Lst2(){ Node1 *h = head; SwgHeapFree(h);} };
struct M32 { int w[4]; ~M32() { SwgClipVectorDestruct(this); } };
struct Tr2 : BaseT { int pad2[2]; M32 clips; Lst2 m; ~Tr2() { vt = ASMovieClipVtable; m.clear(); } };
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
char *SwgClipMapNewNode(void *, void *);
void RbTreeRebalance(void *, void *);
/* @implements 0x065348 us RbTreeInsertNode
   WHAT IT DOES: tree insert helper: creates a node for the key with SwgClipMapNewNode, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *RbTreeInsertNode(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || lt4d(*(unsigned *)key, *(unsigned *)(y + 16))) {
        z = SwgClipMapNewNode(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = SwgClipMapNewNode(t, key);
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
char *ASLevelMapNewNode(void *, void *);
char *ASHookMapNewNode(void *, void *);
char *ASMemberMapNewNode(void *, void *);
int TaggedIteratorLess(void *, void *);
/* @implements 0x0654a0 us ASLevelMapInsertNode
   WHAT IT DOES: tree insert helper (twin of RbTreeInsertNode): creates a node for the key with ASLevelMapNewNode, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *ASLevelMapInsertNode(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || lt4d(*(unsigned *)key, *(unsigned *)(y + 16))) {
        z = ASLevelMapNewNode(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = ASLevelMapNewNode(t, key);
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
/* @implements 0x06523c us ASHookMapInsertNode
   WHAT IT DOES: tree insert helper (twin of RbTreeInsertNode): creates a node for the key with ASHookMapNewNode, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *ASHookMapInsertNode(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || (TaggedIteratorLess(key, y + 16) & 0xff)) {
        z = ASHookMapNewNode(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = ASHookMapNewNode(t, key);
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
/* @implements 0x064d8c us ASMemberMapInsertNode
   WHAT IT DOES: tree insert helper (twin of RbTreeInsertNode): creates a node for the key with ASMemberMapNewNode, links it as the left or right child of y (updating the header's leftmost/rightmost), rebalances with RbTreeRebalance, bumps the count and returns the iterator in *out. */
int *ASMemberMapInsertNode(int *out, char *t, char *x, char *y, void *key) {
    char *z;
    if (y == *(char **)(t + 4) || x != 0 || (TaggedIteratorLess(key, y + 16) & 0xff)) {
        z = ASMemberMapNewNode(t, key);
        *(char **)(y + 8) = z;
        if (y == *(char **)(t + 4)) {
            *(char **)(y + 4) = z;
            *(char **)(*(char **)(t + 4) + 12) = z;
        } else if (y == *(char **)(*(char **)(t + 4) + 8)) {
            *(char **)(*(char **)(t + 4) + 8) = z;
        }
    } else {
        z = ASMemberMapNewNode(t, key);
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
char *SwgNameSetNewNode(void *, void *);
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
/* @implements 0x0650fc us SwgNameSetInsertNode
   WHAT IT DOES: links a new name into the machine's name set under a given parent, left of it when the place is known, the parent is the header or the name sorts before it, and returns the iterator to it.
   HOW: the library's tree _M_insert (twin of RbTreeInsertNode) with the string compare inline: std::min by reference puts both lengths in stack slots.
   WAITS: no
   entry: a0 = result iterator, a1 = set, a2 = known place or null, a3 = parent, t0 = name; exit: v0 = a0 */
swgE::swg12TreeIter SwgNameSetInsertNode(swgE::swg12NameSet *set, swgE::swg12Links *x, swgE::swg12Links *y, const swgE::swg12Text &name) {
    using namespace swgE;
    swg12Links *z;
    if (y == set->header || x != 0 || name < ((swg12NameNode *)y)->value) {
        z = set->newNode(name);
        y->left = z;
        if (y == set->header) {
            y->parent = z;
            set->header->right = z;
        } else if (y == set->header->left) {
            set->header->left = z;
        }
    } else {
        z = set->newNode(name);
        y->right = z;
        if (y == set->header->right) set->header->right = z;
    }
    z->parent = y;
    z->left = 0;
    z->right = 0;
    swg12Rebalance(z, set->header->parent);
    ++set->count;
    return swg12TreeIter(z);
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
/* @implements 0x061910 us ASLevelMapInsertUnique
   WHAT IT DOES: unique insert into the tree (twin of RbTreeInsertUnique, inserting through ASLevelMapInsertNode): finds the insertion parent, checks the predecessor for an equal key and either inserts (returning the node and 1) or returns the existing node and 0.
   HOW: the libstdc++ insert_unique shape with the node insert written at both of its call sites (cross-jumped later), which changes the register counts the allocator sees: x then y get s0 and s1, out s2, key s3.
   WAITS: no
   entry: a0 = result pair, a1 = tree owner, a2 = key; exit: v0 = a0 */
InsRes4 *ASLevelMapInsertUnique(InsRes4 *out, char *t, unsigned *key) {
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
            ASLevelMapInsertNode((int *)&r, t, x, y, key);
            out->ok = 1;
            out->it = r.n;
            return out;
        }
        RbTreeIteratorDecrement(&j);
    }
    if (lt4d(*(unsigned *)(j.n + 16), *key)) {
        ASLevelMapInsertNode((int *)&r, t, x, y, key);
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
/* @implements 0x060d18 us ButtonVectorErase
   WHAT IT DOES: vector<ButtonController>::erase(first, last): closes the gap of [first, last) and returns first.
   HOW: the library body: the elements behind the range are assigned down over it, the ones left over at the end are destroyed (virtual destructor, slot 0) and the end pointer comes back by the range's length. The iterators are classes: the new end and the destroying cursor each keep a frame slot.
   WAITS: no
   entry: a0 = vector, a1 = first, a2 = last; exit: v0 = first */
struct Button060d18 {
    virtual ~Button060d18();
    const void *command;
    int *cursor;
    void *table;
    swgV::swg11EntryRange actions;
    int flag;
    void *parent;
    Button060d18 *prev;
    Button060d18 *next;
};
swgV::swg11Iter<Button060d18> ButtonVectorErase(swgV::swg11Vector<Button060d18> *v, swgV::swg11Iter<Button060d18> first, swgV::swg11Iter<Button060d18> last) {
    return swgV::swg11Erase(v, first, last);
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

void MovieControllerRunSlot(void *, int) throw() __asm__("_ZN3swg15MovieController7RunSlotEi");
void SwgHeapFree(void *);
struct Tmp16 { int w[4]; ~Tmp16() {} };

struct Obj;
/* the host of the movies, the object that is told of a clip that goes away, and the clip with its own memory */
struct swg08ClipListener {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void clipRemoved(Obj *clip);        /* 6 */
};
struct swg08ClipMemory { virtual void destroy(); virtual void destroyAndFree(); };
struct swg08ClipConfig { char pad0[40]; unsigned flags; };
struct swg08ClipHost { int w0, w4, w8; swg08ClipConfig *config; char pad16[216]; swg08ClipListener *listener; };
struct Par { int w0; swg08ClipHost *host; };
struct Obj {
    virtual ~Obj();
    int w4, w8, w12;
    swg08ClipMemory *memory;    /* +16 */
    char pad20[312];
    void *object;               /* +332, the clip's script object */
    void stop() { MovieControllerRunSlot(this, 1); }
};

/* @implements 0x05a258 us SwgMemoryDeleteMovieController
   WHAT IT DOES: destroys a clip and frees it: stops it (MovieControllerRunSlot), runs its destructor (slot 0), tells the host's listener (slot 6) when the host asks for that and the clip has a script object, deletes the clip's own memory object (+16) and frees the clip's block.
   HOW: the memory object is read before the destructor runs and deleted after the listener has been told.
   WAITS: no
   entry: a0 = owner, a1 = clip; exit: none */
void SwgMemoryDeleteMovieController(Par *self, Obj *o) {
    Tmp16 allocator;
    o->stop();
    swg08ClipMemory *memory = o->memory;
    o->~Obj();
    if (self->host->config->flags & 1) {
        void *object = o->object;
        if (object) self->host->listener->clipRemoved(o);
    }
    if (memory) memory->destroyAndFree();
    SwgHeapFree(o);
}

void *SwgHeapAlloc(unsigned);
void *memmove(void *, const void *, unsigned);
void __throw_length_error(const char *) __asm__("_ZSt20__throw_length_errorPKc");
extern char kSwgVectorReserveText[];

struct swg09IntVector { int alloc; int *first, *last, *cap; };
void *swg09MoveWords(void *, const void *, unsigned) throw() __asm__("memmove");
/* the library's _M_deallocate: the block comes as a pointer parameter, so its null test keeps the free in line */
static inline void swg09Deallocate(void *p) { if (p) SwgHeapFree(p); }

/* @implements 0x05b780 us WordVectorReserve
   WHAT IT DOES: reserve of a vector of words: raises "vector::reserve" above the largest count; when the capacity is below n it moves the elements into a new block of n and frees the old one.
   HOW: the library's text, the guarded copy included: memmove cannot throw, so the handler leaves no code. By sched-rgn.c and except.c a leftover must-not-throw region of the handler turns off motion between blocks in the first scheduling pass, which would explain why retail moves nothing out of the two arms (read from the compiler's source, not measured).
   WAITS: no
   entry: a0 = vector, a1 = n; exit: none */
void WordVectorReserve(swg09IntVector *v, unsigned n) {
    if (n > 0x3fffffff) __throw_length_error(kSwgVectorReserveText);
    if ((unsigned)(v->cap - v->first) < n) {
        int *first = v->first;
        int *last = v->last;
        unsigned count = last - first;
        int *block = (int *)SwgHeapAlloc(n * sizeof(int));
        try {
            swg09MoveWords(block, first, (char *)last - (char *)first);
        } catch (...) {
            if (block) SwgHeapFree(block);
            throw;
        }
        swg09Deallocate(v->first);
        v->first = block;
        v->last = block + count;
        v->cap = block + n;
    }
}

int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
void SwgHeapFreeNoThrow(void *s, void *tag);
char *SwgStringClone(unsigned *, void *, unsigned);
extern char kSwgStringReserveText[];
struct G2 { int w[4]; ~G2() {} };

/* @implements 0x05c7dc us SwgStringReserve
   WHAT IT DOES: string reserve: returns when the rep already has enough capacity and is unshared; otherwise throws on a size above the maximum, clones the rep to the larger capacity with SwgStringClone, drops the old rep's reference under interrupt suspend (freeing it when it hits zero) and installs the new data pointer. */
void SwgStringReserve(char **self, unsigned n) {
    unsigned *rep = (unsigned *)(*self - 12);
    if (!(rep[1] < n) && (int)rep[2] <= 0) return;
    if (n > 0x3ffffffc) __throw_length_error(kSwgStringReserveText);
    unsigned *r0 = (unsigned *)(*self - 12);
    unsigned len = r0[0];
    if (n < len) n = len;
    G2 g;
    char *nd = SwgStringClone(r0, &g, n - len);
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

/* @implements 0x05fadc us SwgStringAssign
   WHAT IT DOES: string assignment: when the two handles differ, takes a copy of the source (sharing its rep by bumping the count under interrupt suspend, or cloning an unshareable one with SwgStringClone), drops the old rep's reference (freeing it at zero) and installs the new data pointer; returns the destination. */
char **SwgStringAssign(char **self, char **a) {
    char *s0 = *a;
    char *rp = s0 - 12;
    if (*self - 12 != rp) {
        char *r;
        G2 g; G2 g1;
        if (*(int *)(rp + 8) < 0) {
            r = SwgStringClone((unsigned *)rp, &g, 0);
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

char *WordVectorAllocateAndCopy(unsigned, char *, char *);

struct Vec { int pad; int *b, *e, *c; };

int *swg09AllocateAndCopy(Vec *self, unsigned n, const int *first, const int *last) __asm__("WordVectorAllocateAndCopy");
static inline unsigned swg09Count(const int *first, const int *last) { return last - first; }

/* @implements 0x05b858 us WordVectorAssign
   WHAT IT DOES: assignment of a vector of words: a source longer than the capacity is copied into a new block that replaces the old one, else its elements are moved over the existing ones and, past those, behind them.
   HOW: the library's operator=. The new block comes from WordVectorAllocateAndCopy, which takes the vector itself as its first argument.
   WAITS: no
   entry: a0 = vector, a1 = source; exit: v0 = vector */
Vec *WordVectorAssign(Vec *self, Vec *x) {
    if (x != self) {
        unsigned n = swg09Count(x->b, x->e);
        if (n > swg09Count(self->b, self->c)) {
            int *block = swg09AllocateAndCopy(self, n, x->b, x->e);
            swg09Deallocate(self->b);
            self->b = block;
            self->c = block + n;
        } else if (swg09Count(self->b, self->e) >= n) {
            memmove(self->b, x->b, (char *)x->e - (char *)x->b);
        } else {
            memmove(self->b, x->b, swg09Count(self->b, self->e) * sizeof(int));
            int *rest = x->b + swg09Count(self->b, self->e);
            memmove(self->e, rest, (char *)x->e - (char *)rest);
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
extern char g_swgEmptyStringRep[];
void SwgStringReplace(Str *, unsigned, unsigned, const char *, unsigned);
void SwgStringAppend(Str *, Str *);

/* the counted string with the constructor that shares the empty text */
struct swg08Allocator { ~swg08Allocator() {} };
unsigned swg08Length(const char *) throw() __asm__("strlen") __attribute__((pure));
void swg08FreeText(void *record, void *allocator) throw() __asm__("SwgHeapFreeNoThrow");
static inline int swg08AddAtomic(volatile int *count, int change) {
    int intr = sceKernelCpuSuspendIntr();
    int old = *count;
    *count += change;
    sceKernelCpuResumeIntr(intr);
    return old;
}
struct swg08TextRecord {
    unsigned length, capacity;
    int refs;
    void dispose(const swg08Allocator &a) { if (swg08AddAtomic(&refs, -1) <= 0) swg08FreeText(this, (void *)&a); }
};
struct swg08Text {
    char *p;
    swg08Text() throw() {
        char *rep = g_swgEmptyStringRep;
        unsigned intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(rep + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(intr);
        p = rep + 12;
    }
    swg08Text(const swg08Text &o);
    ~swg08Text() {
        swg08Allocator g;
        ((swg08TextRecord *)(p - 12))->dispose(g);
    }
    unsigned length() const { return *(unsigned *)(p - 12); }
    void reserve(unsigned n) __asm__("SwgStringReserve");
    swg08Text &replace(unsigned pos, unsigned n, const char *s, unsigned len) __asm__("SwgStringReplace");
    swg08Text &append(const char *first, const char *last) { return replace(length(), 0, first, last - first); }
    swg08Text &append(const swg08Text &o) __asm__("SwgStringAppend");
};

/* @implements 0x05a44c us SwgStringConcatChars
   WHAT IT DOES: puts a C string and a string together in a new string.
   HOW: the result starts as the shared empty text (counted up with interrupts off, in a throw() constructor, hence the filter in the unwinding path), gets the room for both, then the C string at its end as a range of characters and the second string after it.
   WAITS: no
   entry: a0 = result, a1 = characters, a2 = second string; exit: v0 = result */
swg08Text SwgStringConcatChars(const char *s, const swg08Text &b) {
    unsigned n = swg08Length(s);
    swg08Text r;
    r.reserve(n + b.length());
    r.append(s, s + n);
    r.append(b);
    return r;
}

int TaggedIteratorLess(void *, void *);
void RbTreeIteratorDecrement(char **);
void ASMemberMapInsertNode(int *, char *, char *, char *, void *);
struct InsRes { int a, b; };
void Swg10InsertUnique(InsRes *, char *, void *) __asm__("ASMemberMapInsertUnique");

/* the order of the member keys, called through the library's inline functor */
bool Swg10KeyOrder(const void *, const void *) __asm__("TaggedIteratorLess");
struct Swg10KeyLess { bool operator()(const void *a, const void *b) const { return Swg10KeyOrder(a, b); } };

/* an iterator in its 16-byte stack slot */
struct Swg10HintIter { char *node; int pad[3]; };

/* @implements 0x05e068 us ASMemberMapInsertHint
   WHAT IT DOES: red-black tree unique insert with a position hint, for the member map keyed by TaggedIteratorLess: inserts at the hint when the key fits there, else through the plain unique insert ASMemberMapInsertUnique.
   HOW: the library shape of SwgClipMapInsertHint: the hint is read again through pos each time, the result iterator is declared before the predecessor, and the end case has an else of its own.
   WAITS: no
   entry: a0 = result iterator, a1 = tree, a2 = hint iterator, a3 = value; exit: v0 = a0 */
int *ASMemberMapInsertHint(int *out, char *t, char **pos, void *key) {
    Swg10HintIter r;
    Swg10HintIter before;
    char *header = *(char **)(t + 4);
    if (*pos == *(char **)(header + 8)) {
        if (*(int *)(t + 8) != 0 && Swg10KeyLess()(key, *pos + 16)) {
            ASMemberMapInsertNode(out, t, *pos, *pos, key);
            return out;
        }
    } else if (*pos == header) {
        if (Swg10KeyLess()(*(char **)(*pos + 12) + 16, key)) {
            ASMemberMapInsertNode(out, t, 0, *(char **)(*(char **)(t + 4) + 12), key);
            return out;
        } else {
            Swg10InsertUnique((InsRes *)&r, t, key);
            *out = (int)r.node;
            return out;
        }
    } else {
        before.node = *pos;
        RbTreeIteratorDecrement(&before.node);
        if (Swg10KeyLess()(before.node + 16, key) && Swg10KeyLess()(key, *pos + 16)) {
            if (*(char **)(before.node + 12) == 0) ASMemberMapInsertNode(out, t, 0, before.node, key);
            else ASMemberMapInsertNode(out, t, *pos, *pos, key);
            return out;
        } else {
            Swg10InsertUnique((InsRes *)&r, t, key);
            *out = (int)r.node;
            return out;
        }
    }
    Swg10InsertUnique((InsRes *)&r, t, key);
    *out = (int)r.node;
    return out;
}

void ASHookMapInsertNode(int *, char *, char *, char *, void *);
void Swg10InsertHookUnique(InsRes *, char *, void *) __asm__("ASHookMapInsertUnique");

/* an iterator of the other map in its 16-byte stack slot */
struct Swg10HookHintIter { char *node; int pad[3]; };

/* @implements 0x05e834 us ASHookMapInsertHint
   WHAT IT DOES: red-black tree unique insert with a position hint, for the map of built-in methods: the twin of ASMemberMapInsertHint over ASHookMapInsertNode and ASHookMapInsertUnique.
   HOW: as ASMemberMapInsertHint.
   WAITS: no
   entry: a0 = result iterator, a1 = tree, a2 = hint iterator, a3 = value; exit: v0 = a0 */
int *ASHookMapInsertHint(int *out, char *t, char **pos, void *key) {
    Swg10HookHintIter r;
    Swg10HookHintIter before;
    char *header = *(char **)(t + 4);
    if (*pos == *(char **)(header + 8)) {
        if (*(int *)(t + 8) != 0 && Swg10KeyLess()(key, *pos + 16)) {
            ASHookMapInsertNode(out, t, *pos, *pos, key);
            return out;
        }
    } else if (*pos == header) {
        if (Swg10KeyLess()(*(char **)(*pos + 12) + 16, key)) {
            ASHookMapInsertNode(out, t, 0, *(char **)(*(char **)(t + 4) + 12), key);
            return out;
        } else {
            Swg10InsertHookUnique((InsRes *)&r, t, key);
            *out = (int)r.node;
            return out;
        }
    } else {
        before.node = *pos;
        RbTreeIteratorDecrement(&before.node);
        if (Swg10KeyLess()(before.node + 16, key) && Swg10KeyLess()(key, *pos + 16)) {
            if (*(char **)(before.node + 12) == 0) ASHookMapInsertNode(out, t, 0, before.node, key);
            else ASHookMapInsertNode(out, t, *pos, *pos, key);
            return out;
        } else {
            Swg10InsertHookUnique((InsRes *)&r, t, key);
            *out = (int)r.node;
            return out;
        }
    }
    Swg10InsertHookUnique((InsRes *)&r, t, key);
    *out = (int)r.node;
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
void CustomControllerRepeatVertical(void *);
void CustomControllerPressedVertical(void *);
int CustomControllerPressedHorizontal(void *) __asm__("_ZN10Controller17CCustomController17PressedHorizontalEv");
void SwgMovieSendPadRepeating(int *);
int CustomControllerRepeatHorizontal(void *) __asm__("_ZN10Controller17CCustomController16RepeatHorizontalEv");
void MovieOnEvent(void *, void *) __asm__("_ZN3swg5Movie7OnEventEPKNS_5EventE");
void *AllocFrameData(unsigned) __asm__("_Z14AllocFrameDataj");
void GuDrawArray(int, int, int, int, void *);
void SwgSetBlendMode(void *, int);
void SwgDrawTexturedQuad(void *, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, float, float, float, float);
void SwgClearDepth(void *);
void GuEnable(int);
void GuFrontFace(int);
void GuDisable(int);
void SwgBeginDrawState(void *);
void GuColor(unsigned);
/* A PSP GU vertex of type 0x80019c (GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D). The
   frame-data block is byte aligned, so every word goes out as four byte stores. */
struct ColorVertex { unsigned color; unsigned x, y, z; } __attribute__((packed));

/* @implements 0x04ca04 us SpriteGroupScaleMove
   WHAT IT DOES: shows a sprite of the player at part of its size and moved: the right and lower edges go to the fractions sx and sy of the width and height, then all four corners move by (dx, dy).
   HOW: sets the x of the four corners, then the y, from the starting rectangle, adds the offset to each corner and notes the 64-pixel columns covered; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   WAITS: no
   entry: a0 = player, a1 = sprite, f12, f13 = fractions, f14, f15 = offset; exit: none */
void SpriteGroupScaleMove(swg3a::Swg03Player *self, int index, float sx, float sy, float dx, float dy) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        quad->vertex[0].x = quad->x[0];
        float right = quad->x[0] + (quad->x[1] - quad->x[0]) * sx;
        quad->vertex[1].x = right;
        quad->vertex[2].x = quad->x[2];
        quad->vertex[3].x = right;
        quad->vertex[0].y = quad->y[0];
        quad->vertex[1].y = quad->y[1];
        float bottom = quad->y[0] + (quad->y[2] - quad->y[0]) * sy;
        quad->vertex[2].y = bottom;
        quad->vertex[3].y = bottom;
        swg3a::Swg03Vertex *vertex = quad->vertex;
        for (int i = 0; i < 4; i++) {
            vertex->x += dx;
            vertex->y += dy;
            vertex++;
        }
        float edge = quad->vertex[0].x;
        if (quad->vertex[1].x < edge) edge = quad->vertex[1].x;
        if (quad->vertex[2].x < edge) edge = quad->vertex[2].x;
        if (quad->vertex[3].x < edge) edge = quad->vertex[3].x;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = quad->vertex[0].x;
        if (edge < quad->vertex[1].x) edge = quad->vertex[1].x;
        if (edge < quad->vertex[2].x) edge = quad->vertex[2].x;
        if (edge < quad->vertex[3].x) edge = quad->vertex[3].x;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
    }
}

/* @implements 0x04c668 us SpriteGroupSetColor
   WHAT IT DOES: converts the four floats (r,g,b,a) times 255 to unsigned bytes, packs them into one 32-bit color and stores it into the five vertex color slots of entry a1.
   HOW: the entry pointer is read then advanced in two statements (retail's lw a0,36(a0)); the five
   stores are written 88, 64, 44, 24, 4: sched1 issues the source-last store (the one that kills
   the value) first, giving retail's 4, 88, 64, 44, 24 (handbook rule 48).
   WAITS: no.
   entry: s (count at +32, entries at +36), a1 index, r, g, b, a; exit: entry +4, +24, +44, +64, +88. */
void SpriteGroupSetColor(char *s, int a1, float r, float g, float b, float a) {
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

enum Swg03PadButton {
    Swg03PadSelect = 0x1, Swg03PadStart = 0x8, Swg03PadUp = 0x10, Swg03PadRight = 0x20, Swg03PadDown = 0x40, Swg03PadLeft = 0x80,
    Swg03PadL = 0x100, Swg03PadR = 0x200, Swg03PadTriangle = 0x1000, Swg03PadCircle = 0x2000, Swg03PadCross = 0x4000, Swg03PadSquare = 0x8000
};
int Swg03PressedVertical(void *pad) __asm__("_ZN10Controller17CCustomController15PressedVerticalEv");
int Swg03RepeatVertical(void *pad) __asm__("_ZN10Controller17CCustomController14RepeatVerticalEv");
/* the movies are driven by letter keys: a key press is event 5 with the letter */
struct Swg03KeyEvent { int type; char key; };
static inline void Swg03PressKey(void *movie, char key) {
    Swg03KeyEvent event;
    event.type = 5;
    event.key = key;
    MovieOnEvent(movie, &event);
}

/* @implements 0x04afc8 us SwgMovieSendPadRepeating
   WHAT IT DOES: hands the pad to a player's movie as key presses, a held direction repeating: w, x, a, d for up, down, left, right, else e, c, s, f for a face button pressed with no other face button held; then q, z, r, v for select, start, L and R.
   HOW: one chain of tests picks the first direction or face button; the buttons of the pad come before the stick on each axis.
   WAITS: no
   entry: a0 = player; exit: none */
void SwgMovieSendPadRepeating(int *player) {
    unsigned repeated = g_padReader.d;
    unsigned held = g_padReader.a;
    unsigned pressed = g_padReader.c;
    void *movie = (void *)*player;
    int vertical = Swg03RepeatVertical(&g_pad);
    int horizontal = CustomControllerRepeatHorizontal(&g_pad);
    if (repeated & Swg03PadUp) Swg03PressKey(movie, 'w');
    else if (repeated & Swg03PadDown) Swg03PressKey(movie, 'x');
    else if (vertical > 0) Swg03PressKey(movie, 'w');
    else if (vertical < 0) Swg03PressKey(movie, 'x');
    else if (repeated & Swg03PadLeft) Swg03PressKey(movie, 'a');
    else if (repeated & Swg03PadRight) Swg03PressKey(movie, 'd');
    else if (horizontal < 0) Swg03PressKey(movie, 'a');
    else if (horizontal > 0) Swg03PressKey(movie, 'd');
    else if ((pressed & Swg03PadTriangle) && !(held & (Swg03PadCircle | Swg03PadCross | Swg03PadSquare))) Swg03PressKey(movie, 'e');
    else if ((pressed & Swg03PadCross) && !(held & (Swg03PadTriangle | Swg03PadCircle | Swg03PadSquare))) Swg03PressKey(movie, 'c');
    else if ((pressed & Swg03PadSquare) && !(held & (Swg03PadTriangle | Swg03PadCircle | Swg03PadCross))) Swg03PressKey(movie, 's');
    else if ((pressed & Swg03PadCircle) && !(held & (Swg03PadTriangle | Swg03PadCross | Swg03PadSquare))) Swg03PressKey(movie, 'f');
    if (pressed & Swg03PadSelect) Swg03PressKey(movie, 'q');
    if (pressed & Swg03PadStart) Swg03PressKey(movie, 'z');
    if (pressed & Swg03PadL) Swg03PressKey(movie, 'r');
    if (pressed & Swg03PadR) Swg03PressKey(movie, 'v');
}

/* @implements 0x04ad54 us SwgMovieSendPad
   WHAT IT DOES: hands the pad to a player's movie as key presses: when the player lets a held direction repeat, through 0x04afc8; else each direction counts only at the moment it is pressed. The keys are w, x, a, d for up, down, left, right, else e, c, s, f for a face button pressed with no other face button held; then q, z, r, v for select, start, L and R.
   HOW: the same chain of tests as 0x04afc8, on the buttons newly pressed.
   WAITS: no
   entry: a0 = player; exit: none */
void SwgMovieSendPad(swg3a::Swg03Player *self) {
    if (self->repeats) {
        SwgMovieSendPadRepeating((int *)self);
        return;
    }
    unsigned pressed = g_padReader.c;
    unsigned held = g_padReader.a;
    void *movie = self->movie;
    int vertical = Swg03PressedVertical(&g_pad);
    int horizontal = CustomControllerPressedHorizontal(&g_pad);
    if (pressed & Swg03PadUp) Swg03PressKey(movie, 'w');
    else if (pressed & Swg03PadDown) Swg03PressKey(movie, 'x');
    else if (vertical > 0) Swg03PressKey(movie, 'w');
    else if (vertical < 0) Swg03PressKey(movie, 'x');
    else if (pressed & Swg03PadLeft) Swg03PressKey(movie, 'a');
    else if (pressed & Swg03PadRight) Swg03PressKey(movie, 'd');
    else if (horizontal < 0) Swg03PressKey(movie, 'a');
    else if (horizontal > 0) Swg03PressKey(movie, 'd');
    else if ((pressed & Swg03PadTriangle) && !(held & (Swg03PadCircle | Swg03PadCross | Swg03PadSquare))) Swg03PressKey(movie, 'e');
    else if ((pressed & Swg03PadCross) && !(held & (Swg03PadTriangle | Swg03PadCircle | Swg03PadSquare))) Swg03PressKey(movie, 'c');
    else if ((pressed & Swg03PadSquare) && !(held & (Swg03PadTriangle | Swg03PadCircle | Swg03PadCross))) Swg03PressKey(movie, 's');
    else if ((pressed & Swg03PadCircle) && !(held & (Swg03PadTriangle | Swg03PadCross | Swg03PadSquare))) Swg03PressKey(movie, 'f');
    if (pressed & Swg03PadSelect) Swg03PressKey(movie, 'q');
    if (pressed & Swg03PadStart) Swg03PressKey(movie, 'z');
    if (pressed & Swg03PadL) Swg03PressKey(movie, 'r');
    if (pressed & Swg03PadR) Swg03PressKey(movie, 'v');
}

/* @implements 0x049b90 us AnCSwgRendererDrawSprite
   WHAT IT DOES: looks up the sprite record of the index at a1+12, scales its width and height by the 2x2 matrix and translation in a2 to get four corner points (with texture coordinates 0..w, 0..h), re-selects the record's palette byte when it changed, and submits the quad through SwgDrawTexturedQuad (its four color floats are its last parameters: they go to $f12..$f15 either way, but argument order sets the load order, and retail loads the integer arguments before $f12..$f14) unless mode (a2+96) is 2; in mode 1 with the +80 field equal to 1 it instead runs the SwgClearDepth bracket and the virtual call at slot 7 of the object at +28. */
void AnCSwgRendererDrawSprite(char *s2, char *s3, char *s1) {
    char *a1 = *(char **)(s2 + 4);
    char *rec = *(char **)(a1 + 40) + *(int *)(s3 + 12) * 12;
    float xx = *(float *)(s1 + 0), xy = *(float *)(s1 + 4);
    float yx = *(float *)(s1 + 16), yy = *(float *)(s1 + 20);
    float tx = *(float *)(s1 + 48), ty = *(float *)(s1 + 52);
    int w = *(short *)(rec + 4), h = *(short *)(rec + 6);
    float fw = (float)w, fh = (float)h;
    int X[4], Y[4], U[4], V[4];
    X[0] = (int)tx;
    Y[0] = (int)ty;
    X[1] = (int)(fw * xx + tx);
    Y[1] = (int)(fw * xy + ty);
    X[2] = (int)(fw * xx + fh * yx + tx);
    Y[2] = (int)(fw * xy + fh * yy + ty);
    X[3] = (int)(fh * yx + tx);
    Y[3] = (int)(fh * yy + ty);
    U[0] = 0; V[0] = 0; U[1] = w; V[1] = 0; U[2] = w; V[2] = h; U[3] = 0; V[3] = h;
    int pal = ((signed char *)rec)[8];
    int *tab = *(int **)(a1 + 240);
    if (*(int *)(s2 + 8) != pal) {
        *(int *)(s2 + 8) = pal;
        SwgSetBlendMode(s2 + 12, pal);
    }
    int mode = *(int *)(s1 + 96);
    if (mode == 2) return;
    if (mode == 1 && (int)*(float *)(s1 + 80) == 1) {
        if (*(int *)(s2 + 28)) {
            void *o = s2 + 12;
            SwgClearDepth(o);
            GuEnable(10);
            GuEnable(1);
            GuFrontFace(0);
            void **obj = *(void ***)(s2 + 28);
            ((void (*)(void *, int))((void **)*obj)[7])(obj, (int)*(float *)(s1 + 84));
            GuDisable(10);
            GuDisable(1);
            SwgBeginDrawState(o);
        }
        return;
    }
    SwgDrawTexturedQuad(s2 + 12,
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
void ASHookMapFind(void*,void*,void*); void ASPropertyHookCheckArgNum(void*,int);
void *SwgHeapAlloc(unsigned); void SwgHandleReset(void*); void HandleListInsert(void*,void*,void*,void*);
void HandleListErase(void*,void*,void*); void ASHookMapFind(void*,void*,void*); void ASPropertyHookCheckArgNum(void*,int); void ASVariableGetMember(void*,void*,void*); void ASMemberMapFind(void*,void*,void*);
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

/* @implements 0x055220 us ASContextPopBoolean
   WHAT IT DOES: copies the counted handle found two links down the chain at +328 (bumping its refcount), calls HandleListErase with that chain, then calls virtual slot 22 on the handle's object and returns the result.
   The last scratch-slot store is a plain (non-volatile) store written before b, so sched2 puts it last and dbr can move it into the call's delay slot. */
int ASContextPopBoolean(char *p) {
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
extern int kSwgHandlerHookNames[5]; extern const char *kSwgHandlerHookArgTypes[5];
unsigned slen(const char*) __asm__("strlen");
struct E { int a, b, c, d; };
struct A5 { int v[5]; };
struct B5 { const char *v[5]; };
/* @implements 0x04f35c us ASSObjectGetMember
   WHAT IT DOES: reads a member of a script object: what its prototype chain answers for the key (ASVariableGetMember), else its own member; an empty handle when there is none.
   HOW: each return copies the handle out and then releases the local one; the map's find cannot throw.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = key; exit: v0 = a0 */
swgB::swg04Handle ASSObjectGetMember(swgB::swg04Object *self, const swgB::swg04Key &key) {
    swgB::swg04Handle found = swgB::swg04PrototypeMember(self, key);
    if (!found.isNull()) return found;
    swgB::swg04MemberIter i = self->members.find(key);
    if (!(i == self->members.end())) return i->value;
    return swgB::swg04Handle(0);
}

/* @implements 0x04f874 us ASSObjectCopyMembers
   WHAT IT DOES: copies all members of another script object into this one, each through this object's own setter (slot 14). A value that is no script object, or none, is left alone.
   HOW: walks the other object's member map from the leftmost node to the header.
   WAITS: no
   entry: a0 = object, a1 = value to copy from, or 0; exit: none */
void ASSObjectCopyMembers(swgB::swg04Object *self, swgB::swg04Variable *value) {
    if (!value) return;
    swgB::swg04Object *from = (swgB::swg04Object *)__dynamic_cast(value, ASVariableTypeInfo, ASSObjectTypeInfo, 0);
    if (!from) return;
    swgB::swg04TreeNode *end = from->members.header;
    swgB::swg04TreeNode *node = end->left;
    swgB::swg04MemberNode *member;
    while ((member = (swgB::swg04MemberNode *)node) != end) {
        const swgB::swg04Key &key = member->key;
        self->setMember(key, member->value);
        swgB::swg04NextNode(&node);
    }
}

/* a built-in function a script can call: its name, a kind (2 = called, 1 ends the table), the number of its
   arguments and its place in the table; all four are plain words, copied one by one */
struct swg04FunctionName {
    int word[4];                        /* name, kind, argument count, index */
    swg04FunctionName(int n, int k, int a, int i) { word[0] = n; word[1] = k; word[2] = a; word[3] = i; }
    swg04FunctionName &operator=(const swg04FunctionName &o) {
        word[0] = o.word[0];
        word[1] = o.word[1];
        word[2] = o.word[2];
        word[3] = o.word[3];
        return *this;
    }
};
struct swg04TableGuard { ~swg04TableGuard() {} };
/* the handler's part this function fills */
struct swg04FunctionTable {
    char pad0[56];
    swg04FunctionName *names;           /* +56 */
    void *host;                         /* +60 */
    static swg04FunctionName *allocate(unsigned bytes) {
        swg04TableGuard g;
        unsigned size = bytes + 4;
        unsigned *block = (unsigned *)SwgHeapAlloc(size);
        *block = size;
        return (swg04FunctionName *)(block + 1);
    }
};

/* @implements 0x04e74c us AnCASContextSWGHandlerSetup
   WHAT IT DOES: gives the handler of the game's own functions its host object and the table of the five functions scripts can call: each name with, as its argument count, the length of its argument type string; an entry of kind 1 ends the table.
   WAITS: no
   entry: a0 = handler, a1 = host object; exit: none */
void AnCASContextSWGHandlerSetup(swg04FunctionTable *self, int host) {
    self->host = (void *)host;
    A5 names = *(A5 *)kSwgHandlerHookNames;
    B5 types = *(B5 *)kSwgHandlerHookArgTypes;
    self->names = swg04FunctionTable::allocate(6 * sizeof(swg04FunctionName));
    for (int i = 0; i < 5; i++)
        *(swg04FunctionName *)(i * sizeof(swg04FunctionName) + (unsigned)self->names) = swg04FunctionName(names.v[i], 2, types.v[i] ? slen(types.v[i]) : 0, i);
    self->names[5] = swg04FunctionName(0, 1, 0, 0);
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
char *SwgStringNewRep(unsigned, void *) throw();
extern "C" void memcpy_v(void *, const void *, unsigned) throw() __asm__("memcpy");
void __throw_logic_error(const char *) __asm__("_ZSt19__throw_logic_errorPKc");
extern char kSwgStringNullError[];
extern char g_swgEmptyStringRep[];
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
void *SwgObjectNew(unsigned n);
void SwgObjectDelete(void *);
void SwgHandleInit(void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleReset(void *);
void SwgHeapFree(void *);
/* @implements 0x061cc8 us SwgStringNewRepFromSubstring
   WHAT IT DOES: builds a string rep from a char range [b,e): for an empty range shares the static empty rep (bumping its count under interrupt suspend); otherwise throws on a null begin, allocates a rep, copies the characters, stores the length and terminates it.
   SwgStringNewRep is declared throw() here: its call then no longer ends a block, so n, r and d are block-local and local-alloc gives retail's registers (35 -> 6 words).
   memcpy is called through memcpy_v, a void alias: a value-returning call keeps v0 busy so the d+n temp took v1; with v0 for the temp the return pseudo conflicts with v0 and takes s0, giving retail's shared `move v0,s0` return. */
char *SwgStringNewRepFromSubstring(char *b, char *e, void *a, int x) throw() {
    Tmp16 t;
    if (b == e) {
        char *rp = g_swgEmptyStringRep;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(rp + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        return rp + 12;
    }
    if (!b) __throw_logic_error(kSwgStringNullError);
    unsigned n = e - b;
    char *r = SwgStringNewRep(n, a);
    char *d = r + 12;
    memcpy_v(d, b, n);
    *(unsigned *)r = n;
    d[n] = 0;
    return d;
}
/* @implements 0x061620 us SwgStringConstructChars
   WHAT IT DOES: twin of SwgStringNewRepFromSubstring: builds a string rep from a char range [b,e): for an empty range shares the static empty rep (bumping its count under interrupt suspend); otherwise throws on a null begin, allocates a rep, copies the characters, stores the length and terminates it.
   SwgStringNewRep is declared throw() here: its call then no longer ends a block, so n, r and d are block-local and local-alloc gives retail's registers (35 -> 6 words).
   memcpy is called through memcpy_v, a void alias: a value-returning call keeps v0 busy so the d+n temp took v1; with v0 for the temp the return pseudo conflicts with v0 and takes s0, giving retail's shared `move v0,s0` return. */
char *SwgStringConstructChars(char *b, char *e, void *a, int x) throw() {
    Tmp16 t;
    if (b == e) {
        char *rp = g_swgEmptyStringRep;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(rp + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        return rp + 12;
    }
    if (!b) __throw_logic_error(kSwgStringNullError);
    unsigned n = e - b;
    char *r = SwgStringNewRep(n, a);
    char *d = r + 12;
    memcpy_v(d, b, n);
    *(unsigned *)r = n;
    d[n] = 0;
    return d;
}
void ASMemberMapEraseSubtree(void *, void *);
void RbTreeIteratorIncrement(void *);
char *RbTreeRebalanceForErase(void *, void *, void *, void *);
struct It4 { int *p; int pad[3]; It4() {} It4(const It4 &o) { p = o.p; } It4 operator++(int) { It4 t(*this); RbTreeIteratorIncrement(this); return t; } };
/* @implements 0x064f10 us ASMemberMapEraseRange
   WHAT IT DOES: erases a range of a script object's member map; the whole range empties the map at once.
   HOW: the library's tree erase(first, last): the iterators are by-value class objects with a copy constructor (passed by address), begin() and end() are temporaries, and each step erases first++, which unlinks the node, drops its value's handle and frees it.
   WAITS: no
   entry: a0 = map, a1 = first, a2 = last; exit: none */
void ASMemberMapEraseRange(swgE::swg12MemberMap *map, swgE::swg12TreeIter first, swgE::swg12TreeIter last) {
    if (first == map->begin() && last == map->end())
        map->clear();
    else
        while (first != last) map->eraseNode(first++);
}
extern char kASNameGetPan[], kASNameAttachSound[], kASNameGetVolume[], kASNameSetPan[], kASNameSetVolume[], kASNameStart[], kASNameStop[];
/* @implements 0x065c80 us ASSoundObjectHandlerGetHooks
   WHAT IT DOES: returns the table of built-in members of the Sound object (7 and an end mark), filling it on the first call.
   HOW: slot 41 of ASSoundObjectHandlerVtable: a static table in the function, each entry set by an inline constructor, behind the compiler's guard byte.
   WAITS: no
   entry: none; exit: v0 = the table */
const swgE::swg12Hook *ASSoundObjectHandlerGetHooks(void) {
    using namespace swgE;
    static swg12Hook hooks[] __asm__("g_asSoundObjectHooks") = {
        swg12Hook(kASNameAttachSound, 2, 1, 0),   /* attachSound */
        swg12Hook(kASNameGetPan, 2, 0, 1),   /* getPan */
        swg12Hook(kASNameGetVolume, 2, 0, 2),   /* getVolume */
        swg12Hook(kASNameSetPan, 2, 1, 3),   /* setPan */
        swg12Hook(kASNameSetVolume, 2, 1, 4),   /* setVolume */
        swg12Hook(kASNameStart, 2, -1, 5),   /* start */
        swg12Hook(kASNameStop, 2, -2, 6),   /* stop */
        swg12Hook(0, 1, 0, 0),
    };
    return hooks;
}
void __throw_length_error(const char *) __asm__("_ZSt20__throw_length_errorPKc");
void __throw_out_of_range(const char *) __asm__("_ZSt20__throw_out_of_rangePKc");
extern char kStringReplaceName[];
char **SwgStringReplaceSafeChars(char **, char *, char *, char *, char *);
char **SwgStringReplaceViaCopy(char **, char *, char *, char *, char *, int);
inline bool lt5(unsigned a, unsigned b) { return a < b; }
/* @implements 0x061a08 us SwgStringReplace
   WHAT IT DOES: basic_string::replace(pos, n1, s, n2): throws out_of_range when pos exceeds the length and length_error when the result would be too long, clamps n1 to the tail, then calls the safe replace (SwgStringReplaceSafeChars) when the string is shared or the source lies outside it, else the overlapping replace (SwgStringReplaceViaCopy). */
char **SwgStringReplace(char **self, unsigned pos, unsigned n1, char *s, unsigned n2) {
    unsigned size = *(unsigned *)(*self - 12);
    if (pos > size) __throw_out_of_range(kStringReplaceName);
    unsigned rem = size - pos;
    if (!(n1 < rem)) n1 = rem;
    if (0x3ffffffc - n2 < size - n1) __throw_length_error(kStringReplaceName);
    char *d = *self;
    if (*(int *)(d - 4) > 0 || lt5((unsigned)s, (unsigned)d) || lt5((unsigned)(d + size), (unsigned)s))
        goto safe;
    return SwgStringReplaceViaCopy(self, d + pos, d + pos + n1, s, s + n2, 0);
safe:
    return SwgStringReplaceSafeChars(self, d + pos, d + pos + n1, s, s + n2);
}
int memcmp(const void *, const void *, unsigned) throw();
void SwgStringRelease(void *);
char *MovieGetString(int, int, int) __asm__("_ZN3swg5Movie9GetStringEii");
struct S { char *p; int pad[3]; S() {} S(const S &o) { p = o.p; } ~S() { SwgStringRelease(this); } };
void SwgStringFromChars(S *, char *, void *);
void SwgStringCopy(S *, int);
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
/* @implements 0x0646c0 us ASStringEquals
   WHAT IT DOES: returns whether a script string is equal to another value's text.
   HOW: slot 38 of ASStringVtable. The left side is the string's own text or a temporary made from its key; the library compare takes the shorter length through std::min's references (both lengths in stack slots), then memcmp, then the length difference.
   WAITS: no
   entry: a0 = string value, a1 = other value; exit: v0 = 1 or 0 */
bool ASStringEquals(swgE::swg12StringValue *self, swgE::swg12Value *other) {
    if (self->hasText) return self->text == other->toString();
    return self->keyText() == other->toString();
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
/* @implements 0x064838 us ASStringLessThan
   WHAT IT DOES: returns whether a script string is less than another value's text.
   HOW: slot 39 of ASStringVtable. The left side is the string's own text or a temporary made from its key; the library compare takes the shorter length through std::min's references (both lengths in stack slots), then memcmp, then the length difference.
   WAITS: no
   entry: a0 = string value, a1 = other value; exit: v0 = 1 or 0 */
bool ASStringLessThan(swgE::swg12StringValue *self, swgE::swg12Value *other) {
    if (self->hasText) return self->text < other->toString();
    return self->keyText() < other->toString();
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
/* @implements 0x0649b0 us ASStringGreaterThan
   WHAT IT DOES: returns whether a script string is greater than another value's text.
   HOW: slot 40 of ASStringVtable. The left side is the string's own text or a temporary made from its key; the library compare takes the shorter length through std::min's references (both lengths in stack slots), then memcmp, then the length difference.
   WAITS: no
   entry: a0 = string value, a1 = other value; exit: v0 = 1 or 0 */
bool ASStringGreaterThan(swgE::swg12StringValue *self, swgE::swg12Value *other) {
    if (self->hasText) return self->text > other->toString();
    return self->keyText() > other->toString();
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
void *MovieGetString(void *, int, int) __asm__("_ZN3swg5Movie9GetStringEii");
int MovieFindName(void *, int, int) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void MovieControllerRelease(void *, int) __asm__("_ZN3swg15MovieController7ReleaseEb");
void *MovieControllerCreateNested(void *, int);
void *MovieControllerClone(void *, void *);
void ASMovieClipConstruct(void *, void *, int);
char *SwgClipMapGetOrAdd(void *, void *);
void SwgClipEntryConstruct(void *, void *, void *);
void SwgHandleAssign(void *, void *);
void SwgClipVectorResize(void *, unsigned, void *);
void ASLevelMapLowerBound(void *, void *, void *);
void ASLevelMapInsertHint(void *, void *, void *, void *);
void ASLevelMapFind(void *, void *, void *);
void ASMovieClipDropLevel(void *, int);
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE"), kSwgStringTerminal[];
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
    Obj64(void *x) { ASMovieClipConstruct(this, x, 1); }
};

extern "C" {
/* @implements 0x0678b0 us ASContextAttachMovie
   WHAT IT DOES: attaches a symbol of the movie to a clip under a new name and level: a clip already at that level is released, the new one is created inside the target, gets its script object (prototype from the clip class, members from the init object when there is one), an entry in the machine's clip map, a member of the target's object and a place in the target's level tables. Levels from 16384 up count from there.
   HOW: does nothing when the movie does not know the symbol or the target is no clip.
   WAITS: no
   entry: a0 = machine, a1 = target, a2 = symbol name, a3 = new name, t0 = level, t1 = init object; exit: none */
void ASContextAttachMovie(swgF::swg13Vm *vm, swgF::swg13Variable *target, const swgF::swg13Key &symbol, const swgF::swg13Key &name, int level, const swgF::swg13Handle &init) {
    if (level >= 16384) level -= 16384;
    swgF::swg13Movie *movie = vm->movie;
    int id = swgF::swg13FindName(movie, 4, symbol.c_str());
    if (id == -1) return;
    if (!target) return;
    swgF::swg13ClipObject *into = (swgF::swg13ClipObject *)__dynamic_cast(target, ASVariableTypeInfo, ASMovieClipTypeInfo, 0);
    if (!into) return;
    swgF::swg13Clip *parent = into->clip();
    swgF::swg13Clip *old = into->levelAt(level);
    if (old) swgF::swg13ReleaseClip(old, 0);
    swgF::swg13Clip *made = swgF::swg13CreateNested(parent, id);
    swgF::swg13Handle object(new swgF::swg13NewClipObject(made, 1));
    made->object = (swgF::swg13ClipObject *)object.get();
    object->setMember(vm->keyProto, vm->clipClass);
    if (init.get()) object->takeMembers(init.get());
    vm->clips[made] = swgF::swg13EntryTemp(name, object);
    into->setMember(name, object);
    into->setLevel(level, made);
}
/* @implements 0x06b0f0 us ASContextDuplicateMovieClip
   WHAT IT DOES: duplicates a clip under a new name and level: the copy is made for the current scope's clip, a clip already at that level of the copy's parent is released, and the copy gets its script object (prototype from the clip class), an entry in the machine's clip map and, when it has a parent, a member of the parent's object and a place in the parent's level tables. Levels from 16384 up count from there.
   HOW: the method form of the "clone sprite" action ASContextCloneSprite.
   WAITS: no
   entry: a0 = machine, a1 = clip to copy, a2 = new name, a3 = level; exit: none */
void ASContextDuplicateMovieClip(swgF::swg13Vm *vm, swgF::swg13Clip *source, const swgF::swg13Key &name, int level) {
    if (level >= 16384) level -= 16384;
    if (source) {
        swgF::swg13ClipObject *into = 0;
        swgF::swg13Clip *made = swgF::swg13CloneClip(source, vm->scopes.back()->clip());
        swgF::swg13Clip *parent = made->above();
        if (parent) {
            into = swgF::swg13AsClip(vm->clips[parent].object.object);
            swgF::swg13Clip *old = into->levelAt(level);
            if (old) swgF::swg13ReleaseClip(old, 0);
        }
        swgF::swg13Handle object = swgF::swg13Own(new swgF::swg13NewClipObject(made, 1));
        made->object = (swgF::swg13ClipObject *)object.get();
        object->setMember(vm->keyProto, vm->clipClass);
        vm->clips[made] = swgF::swg13EntryTemp(name, object);
        if (parent) {
            into->setMember(name, object);
            into->setLevel(level, made);
        }
    }
}
/* @implements 0x068bc0 us ASContextSwapClipDepths
   WHAT IT DOES: swaps the levels of two clips with the same parent.
   HOW: finds the parent's script object through the machine's clip map, looks both levels up, drops both clips from the level tables and enters each at the other's level.
   WAITS: no
   entry: a0 = machine, a1, a2 = clips; exit: none */
void ASContextSwapClipDepths(swgF::swg13Vm *vm, swgF::swg13Clip *a, swgF::swg13Clip *b) {
    swgF::swg13Clip *parent = a->parent;
    if (parent && parent == b->parent) {
        swgF::swg13ClipObject *into = swgF::swg13AsClip(vm->clips[parent].object.object);
        int levelA = into->levelOf(a);
        int levelB = into->levelOf(b);
        if (!swgF::swg13NoLevel(levelB, levelA)) {
            into->dropLevel(a);
            into->dropLevel(b);
            into->setLevel(levelB, a);
            into->setLevel(levelA, b);
        }
    }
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
int ASMemberKeyEqual(void *, void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgHandleInit(void *, void *);
void SwgHandleDestruct(void *);
void SwgStringRelease(void *);
void SwgStringCopy(void *, void *);
void ASContextFindVariable(void *, void *, void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
int MovieGetString(void *, int) __asm__("_ZN3swg5Movie9GetStringEii");
int iprintf(const char *, ...);
void *ASContextEnterFunction(void *, void *, void *, void *, int);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char g_swgEmptyStringRep[];
extern char kASToBooleanMethod[], kASToNumberMethod[], kASToStringMethod[], kASNewObjectWarning[], ASBooleanVtable[], ASFloatVtable[], ASStringVtable[];
extern char ASSObjectVtable[], ASSoundObjectVtable[], ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASFunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE"), kSwgStringTerminal[];

/* reference-counted pointer pair: object and a heap count; the destructor is SwgHandleReset */
struct Ref {
    char *p;
    int *rc;
    ~Ref() { SwgHandleReset(this); }
};
struct Tag { char *p0; int b; int p2; char *p3; };
struct StrH { char *p; StrH() {} StrH(const StrH &a) { SwgStringCopy(this, (void *)&a); } };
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
    char *s = g_swgEmptyStringRep;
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
void ASLevelMapConstruct(void *, void *, void *); void SwgHandleInit(void *, void *);
int GetMovieNameId(int, int); int MovieFindName(int, int, void *) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void SwgClipMapLowerBound(void *, void *, void *); void SwgClipMapInsertHint(void *, void *, void *, void *);
void SwgStringFromChars(void *, void *, void *); void SwgNameSetInsertUnique(void *, void *, void *);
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
/* the 68-byte object built by ASContextRegisterClip: a vtable, a tree header, the owner key and a sub-object */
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
    ASLevelMapConstruct((char *)this + 48, (char *)&owner - 4, pad);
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
  SwgClipMapLowerBound(&it, tree, kp);
  char *end = *(char **)(tree + 4);
  if (it == end || (unsigned)*kp < (unsigned)Q6(it, 16)) {
    int tmp[6]; char *hint = it, *res;
    tmp[0] = 0; tmp[1] = -1; tmp[2] = 0; tmp[3] = 0;
    SwgHandleInit(&tmp[4], 0);
    int pr[7];
    pr[0] = *kp; pr[1] = tmp[0]; pr[2] = tmp[1]; pr[3] = tmp[2]; pr[4] = tmp[3]; pr[5] = tmp[4]; pr[6] = tmp[5];
    if (pr[6]) ++*(int *)pr[6];
    SwgClipMapInsertHint(&res, tree, &hint, pr);
    it = res;
    SwgHandleReset(&pr[5]);
    SwgHandleReset(&tmp[4]);
  }
  return it;
}

extern char kASUnnamedClipFormat[]; /* "_mc%p_" */

void HandleListErase(void *, void *, void *); void HandleListInsert(void *, void *, void *, void *);
void SwgStringCopy(void *, void *); int MovieGetString(int, int) __asm__("_ZN3swg5Movie9GetStringEii");
void SwgStringConcatChars(void *, const char *, void *); void SwgStringConcat(void *, void *, void *); void SwgStringAssign(void *, void *);
extern char g_swgEmptyStringRep[], ASStringVtable[], kASTextEmpty[], kASPathDot[];
struct Ob36 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  Ob36(void *path) {
    Em6 e;
    Q6(this, 0) = (int)ASStringVtable; Q6(this, 16) = -1; Q6(this, 4) = 0;
    *((char *)this + 8) = 1;
    Q6(this, 12) = 0; Q6(this, 24) = 0;
    SwgStringCopy((char *)this + 28, path);
  }
};
struct Pr36 {
  Ob36 *p; int *cnt;
  Pr36(Ob36 *o) { p = o; cnt = 0; if (o) { cnt = (int *)SwgHeapAlloc(4); *cnt = 1; } }
  ~Pr36() { SwgHandleReset(this); }
};


void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast"); void *MovieControllerClone(int, void *); void MovieControllerRelease(void *, int) __asm__("_ZN3swg15MovieController7ReleaseEb");
void *SwgObjectNew(int); void ASMovieClipConstruct(void *, void *, int); void SwgHandleCopy(void *, void *); void SwgHandleDestruct(void *);
char *SwgClipMapGetOrAdd(void *, void *); void SwgClipEntryConstruct(void *, void *, void *); void SwgHandleAssign(void *, void *); void SwgClipEntryDestruct(void *);
void SwgClipVectorResize(void *, int, void *); void ASLevelMapLowerBound(void *, void *, void *); void ASLevelMapInsertHint(void *, void *, void *, void *);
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


void WordVectorReserve(void *, int); void WordVectorAssign(void *, void *); void WordVectorInsertAux(void *, void *, void *); void ASHookMapConstruct(void *, void *, void *);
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
    WordVectorReserve((char *)this + 32, n);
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
    if (Q6(src, 36) != Q6(src, 40)) WordVectorAssign((char *)this + 32, (char *)src + 32);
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
    ASHookMapConstruct((char *)this + 24, &junk, tag);
  }
};


int ASMemberKeyEqual(void *, void *); extern const char *kASClipPropertyNames[20]; extern char ASUndefinedVtable[];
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
/* @implements 0x062e80 us ASArrayEnumerateValues
   WHAT IT DOES: enumerates a script array's values onto the operand stack: a null as end mark, then each element.
   HOW: slot 19 of ASArrayVtable. push_back of a temporary handle around the new null, then the library loop with a class iterator, whose cursor lives in a stack slot.
   WAITS: no
   entry: a0 = array, a1 = operand stack; exit: none */
void ASArrayEnumerateValues(swgE::swg12Array *self, swgE::swg12HandleList *out) {
    using namespace swgE;
    out->push_back(swg12Handle(new swg12Null));
    for (swg12Iter i = self->items.begin(), last = self->items.end(); i != last; ++i) out->push_back(*i);
}
extern char ASIntegerVtable[];
struct Vec8 { int a, b, c; int size() { return (c - b) >> 3; } };
/* @implements 0x062d5c us ASArrayEnumerateNames
   WHAT IT DOES: enumerates a script array's member names onto the operand stack: a null as end mark, then each index as an integer value.
   HOW: slot 18 of ASArrayVtable. Each push_back takes a temporary handle around a new value.
   WAITS: no
   entry: a0 = array, a1 = operand stack; exit: none */
void ASArrayEnumerateNames(swgE::swg12Array *self, swgE::swg12HandleList *out) {
    using namespace swgE;
    out->push_back(swg12Handle(new swg12Null));
    swg12HandleVector &items = self->items;
    unsigned i = 0;
    for (;;) {
        if (!(i < items.size())) break;
        out->push_back(swg12Handle(new swg12Integer(i)));
        ++i;
    }
}

struct Itn { char *p; Itn() {} Itn(const Itn &o) { p = o.p; } };
struct Key { void **a; int b; };
struct Obj { void **vt; int x, y; };
struct KObj { void **vt; };
struct Er { char *p; Er() {} Er(const Er &o) { p = o.p; } };
Er MovieCommandListErase(char *self, Itn it);
class VK { public: virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(void *); };
class VE { public: virtual void d0(); };
/* @implements 0x061458 us MovieCommandListRemoveFor
   WHAT IT DOES: list<Object *>::remove_if with a predicate that destroys: every object of the list that belongs to the given owner is destroyed, given back to the memory object and taken off the list.
   HOW: the library loop: the next position is taken before the predicate runs, so the node can be erased (MovieCommandListErase). The predicate compares the object's owner (+4), runs its destructor (slot 0) and passes it to the memory object's slot 3.
   WAITS: no
   entry: a0 = list, a1 = predicate {memory object, owner} (by value: its address); exit: none */
struct Object061458 { virtual void destroy(); void *owner; };
struct Memory061458 {
    virtual void v0(); virtual void v1(); virtual void v2();
    virtual void release(Object061458 *object);         /* 3 */
};
struct Node061458 { Node061458 *next, *prev; Object061458 *value; };
struct Iter061458 {
    Node061458 *node;
    Iter061458(Node061458 *n) : node(n) {}
    Iter061458(const Iter061458 &o) : node(o.node) {}
    Iter061458 &operator=(const Iter061458 &o) { node = o.node; return *this; }
    Object061458 *&operator*() const { return node->value; }
    Iter061458 &operator++() { node = node->next; return *this; }
    bool operator!=(const Iter061458 &o) const { return node != o.node; }
};
struct List061458 {
    int alloc;
    Node061458 *head;
    Iter061458 begin() { return Iter061458(head->next); }
    Iter061458 end() { return Iter061458(head); }
    Iter061458 erase(Iter061458 pos) __asm__("MovieCommandListErase");
};
struct DestroyOwned061458 {
    Memory061458 *memory;
    void *owner;
    bool operator()(Object061458 *object) const {
        if (object->owner == owner) {
            object->destroy();
            memory->release(object);
            return true;
        }
        return false;
    }
};
void MovieCommandListRemoveFor(List061458 *self, DestroyOwned061458 pred) {
    Iter061458 first = self->begin();
    Iter061458 last = self->end();
    while (first != last) {
        Iter061458 next = first;
        ++next;
        if (pred(*first)) self->erase(first);
        first = next;
    }
}

struct R4 { int w0, w1, w2, w3; };
struct Pr { char *p; bool f; Pr() {} Pr(const Pr &o) { p = o.p; f = o.f; } };
struct P2 { int a, b; P2() {} P2(const P2 &o) { a = o.a; b = o.b; } };
extern unsigned char kSwgStringTerminal;
int MovieFindName(int, int, char *) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void SwgNameSetInsertUnique(Pr *, void *, void *);
/* @implements 0x06435c us ASStringToKey
   WHAT IT DOES: gives a script string as a member name: its own key while it has no text, else a key made from the text (the movie's id for it, or an entry of the machine's name set when the movie does not know it).
   HOW: slot 20 of ASStringVtable. The key's constructor is inline: FindName first, then set insert, whose pair is copied twice, and the reference to the new entry's value.
   WAITS: no
   entry: a0 = result key, a1 = string value, a2 = machine; exit: v0 = a0 */
swgE::swg12Key ASStringToKey(swgE::swg12StringValue *self, swgE::swg12Machine *vm) {
    using namespace swgE;
    if (self->hasText) return swg12Key(vm, self->text);
    return self->key;
}

extern unsigned char kSwgStringTerminal;
extern char ASStringVtable[];
int MovieGetString(int, int) __asm__("_ZN3swg5Movie9GetStringEii");
void SwgStringFromChars(void *, int, void *);
void SwgStringCopy(void *, void *);
int ASStringToInteger(void *);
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
/* @implements 0x062bd4 us ASArrayDeleteMember
   WHAT IT DOES: deletes a member of a script array: the element the key names as a number becomes an empty handle.
   HOW: slot 16 of ASArrayVtable. The key's text becomes a temporary string value whose toInteger gives the index; the length is not looked at.
   WAITS: no
   entry: a0 = array, a1 = key; exit: none */
void ASArrayDeleteMember(swgE::swg12Array *self, const swgE::swg12Key &key) {
    using namespace swgE;
    int index = swg12StringValue(swg12MakeText(key.c_str())).toInteger();
    self->items[index] = swg12Handle((void *)0);
}

extern char kASNameDOWN[]; /* "DOWN" */
extern char kASNameUP[]; /* "UP" */
extern char kASNameRIGHT[]; /* "RIGHT" */
extern char kASNameLEFT[]; /* "LEFT" */
extern char kASNameSPACE[]; /* "SPACE" */
extern char kASNameBACKSPACE[]; /* "BACKSPACE" */
extern char kASNameGetCode[]; /* "getCode" */
extern char kASNameIsDown[]; /* "isDown" */
extern char kASNameAddListener[]; /* "addListener" */
extern char kASNameRemoveListener[]; /* "removeListener" */
/* @implements 0x0665bc us ASKeyHandlerGetHooks
   WHAT IT DOES: returns the table of built-in members of the Key object (10 and an end mark), filling it on the first call.
   HOW: slot 41 of ASKeyHandlerVtable: a static table in the function, each entry set by an inline constructor, behind the compiler's guard byte.
   WAITS: no
   entry: none; exit: v0 = the table */
const swgE::swg12Hook *ASKeyHandlerGetHooks(void) {
    using namespace swgE;
    static swg12Hook hooks[] __asm__("g_asKeyHooks") = {
        swg12Hook(kASNameUP, 0, 0, 0),   /* UP */
        swg12Hook(kASNameDOWN, 0, 0, 1),   /* DOWN */
        swg12Hook(kASNameRIGHT, 0, 0, 2),   /* RIGHT */
        swg12Hook(kASNameLEFT, 0, 0, 3),   /* LEFT */
        swg12Hook(kASNameSPACE, 0, 0, 4),   /* SPACE */
        swg12Hook(kASNameBACKSPACE, 0, 0, 5),   /* BACKSPACE */
        swg12Hook(kASNameGetCode, 2, 0, 6),   /* getCode */
        swg12Hook(kASNameIsDown, 2, 1, 7),   /* isDown */
        swg12Hook(kASNameAddListener, 2, 1, 8),   /* addListener */
        swg12Hook(kASNameRemoveListener, 2, 1, 9),   /* removeListener */
        swg12Hook(0, 1, 0, 0),
    };
    return hooks;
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
void SwgStringCopy(void *, void *);
void ASMemberMapLowerBound(void *, void *, void *);
void ASMemberMapUpperBound(void *, void *, void *);
void ASMemberMapEraseRange(void *, void *, void *);
void RbTreeIteratorIncrement(void *);
void RbTreeIteratorDecrement(void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void SwgVariableBase_base_dtor(void *) __asm__("_ZN3swg12VariableBaseD2Ev");
extern char ASSObjectVtable[];
struct RbN { int color; RbN *parent, *left, *right; };
void RbTreeRotateLeft(RbN *, RbN **);
void RbTreeRotateRight(RbN *, RbN **);
void HandleListClear(void *);
void SwgClipMapEraseSubtree(void *, void *);
void SwgNameSetEraseSubtree(void *, void *);
extern char ASContextVtable[], SwgASContextBaseVtable[];
void ButtonRangeCopyNew(void *, void *, void *, int);
void SelectorRangeCopyNew(void *, void *, void *, int);
void f_04e65c2(void *, void *, int) __asm__("ItemSelectorRangeDestroy");
void HandleRangeCopyNew(void *, void *, void *, int);
void __throw_length_error(const char *) __asm__("_ZSt20__throw_length_errorPKc");
extern char kSwgVectorReserveText[]; /* "vector::reserve" */
void ASLevelMapInsertNode(void *, void *, void *, void *, void *);
void ASLevelMapInsertUnique(void *, void *, void *);
void RbTreeInsertNode(void *, void *, void *, void *, void *);
void RbTreeInsertUnique(void *, void *, void *);
void SwgClipMapLowerBound(void *, void *, void *);
bool OwnedSameOwnerIdle(void *, int);
void MovieCommandListErase(void *, void *, void *);
void SwgStringFromChars(void *, void *, void *);
void SwgNameSetInsertUnique(void *, void *, void *);
int MovieFindName(void *, int) __asm__("_ZN3swg5Movie8FindNameEiPKc");
struct It4 { int p; It4() {} It4(const It4 &o) { p = o.p; } };
struct RefH { int p, rc; RefH() {} RefH(void *x) { SwgHandleInit(this, x); } RefH(const RefH &o) { p = o.p; rc = o.rc; if (rc) ++*(int *)rc; } ~RefH() { SwgHandleReset(this); } };
struct Val24 { int a, b, c, d; RefH r; Val24() : r((void *)0) {} };
struct KV28 { int key; Val24 v; };
struct KV28;
It4 *SwgClipMapInsertHint(It4 *, char *, It4 *, unsigned *);
struct KV28;
It4 *SwgClipMapInsertHint(It4 *, char *, It4 *, unsigned *);
struct Pair4 { It4 first, second; Pair4(const It4 &a, const It4 &b) : first(a), second(b) {} };
It4 f_05dff0r(void *, void *) __asm__("ASMemberMapLowerBound");
It4 f_064e98r(void *, void *) __asm__("ASMemberMapUpperBound");
void f_064f10r(void *, It4, It4) __asm__("ASMemberMapEraseRange");
inline int swgDistance4b(It4 first, It4 last) {
    int n = 0;
    while (first.p != last.p) { RbTreeIteratorIncrement(&first); ++n; }
    return n;
}
inline int swgDistance4(It4 first, It4 last) { return swgDistance4b(first, last); }
/* the library's distance() over tree iterators; the iterators are compared by an inline bool function, as operator!= is */
inline bool Swg10Differs(const It4 &a, const It4 &b) { return a.p != b.p; }
inline int Swg10CountSteps(It4 first, It4 last) {
    int n = 0;
    while (Swg10Differs(first, last)) {
        RbTreeIteratorIncrement(&first);
        ++n;
    }
    return n;
}
inline int Swg10Distance(It4 first, It4 last) { return Swg10CountSteps(first, last); }

/* @implements 0x05e2c4 us ASMemberMapEraseKey
   WHAT IT DOES: map::erase(key): takes the equal range of the key (ASMemberMapLowerBound, ASMemberMapUpperBound), counts its entries, erases them (ASMemberMapEraseRange) and returns the count.
   HOW: the library's form: a pair of iterators from the two bounds, distance() as two nested inline functions taking iterators by value, the erase with fresh copies. The loop test is the bool of an inline operator!=, which gets none of the compiler's guesses for a plain compare, so the loop goes behind the function's end.
   WAITS: no
   entry: a0 = tree, a1 = key; exit: v0 = number of entries erased */
int ASMemberMapEraseKey(char *self, void *key) {
    Pair4 p(f_05dff0r(self, key), f_064e98r(self, key));
    int n = Swg10Distance(p.first, p.second);
    f_064f10r(self, p.first, p.second);
    return n;
}

struct Tmp { char *p; ~Tmp() { SwgStringRelease(this); } };
struct G2 { int w[4]; ~G2() {} };
struct Rs { int a; char b; Rs() {} Rs(const Rs &o) { a = o.a; b = o.b; } };
struct E8 { int a, b; E8() {} E8(const E8 &o) { a = o.a; b = o.b; } };

extern char ASSObjectVtable[], ASMovieClipVtable[];
/* the parts of a movie clip's script object, as its constructor builds them */
void Swg10ObjectDtor(void *) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
extern char ASMovieClipVtable[];
struct Swg10ClipAlloc { ~Swg10ClipAlloc() {} };
enum Swg10ClipColor { Swg10ClipRed, Swg10ClipBlack };
struct Swg10ClipNode { Swg10ClipColor color; Swg10ClipNode *parent, *left, *right; };
struct Swg10ClipTree {
    int alloc;
    Swg10ClipNode *header;
    int count;
    int compare;
    Swg10ClipTree(int nodeSize) : header(0) {
        header = (Swg10ClipNode *)SwgHeapAlloc(nodeSize);
        count = 0;
        header->color = Swg10ClipRed;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
/* each container has an allocator type of its own, so each default argument has its own stack place */
struct Swg10ClipMemberAlloc { ~Swg10ClipMemberAlloc() {} };
struct Swg10ClipDepthAlloc { ~Swg10ClipDepthAlloc() {} };
struct Swg10ClipMemberMap : Swg10ClipTree {
    Swg10ClipMemberMap(const Swg10ClipMemberAlloc &a = Swg10ClipMemberAlloc()) : Swg10ClipTree(40) {}
};
struct Swg10ClipDepthMap : Swg10ClipTree {
    Swg10ClipDepthMap(const Swg10ClipDepthAlloc &a = Swg10ClipDepthAlloc()) : Swg10ClipTree(24) {}
};
struct Swg10ClipValue {
    char *vtable;
    int tag;
    Swg10ClipValue(char *v) : vtable(v), tag(0) {}
    ~Swg10ClipValue() { SwgVariableBase_base_dtor(this); }
};
struct Swg10ClipMembers : Swg10ClipValue {
    Swg10ClipMemberMap members;
    Swg10ClipMembers() : Swg10ClipValue(ASSObjectVtable) {}
    static void *operator new(unsigned, void *place) { return place; }
};
/* the object with members; complete, it is destroyed by retail's own destructor */
struct Swg10ClipObject {
    char *vtable;
    int w4[5];
    Swg10ClipObject(char *derived) { new (this) Swg10ClipMembers; vtable = derived; }
    ~Swg10ClipObject() { Swg10ObjectDtor(this); }
};
struct Swg10ClipLevels {
    Swg10ClipAlloc alloc;
    void **first, **last, **cap;
    Swg10ClipLevels(const Swg10ClipAlloc &a = Swg10ClipAlloc()) : first(0), last(0), cap(0) {}
    ~Swg10ClipLevels() { if (first) SwgHeapFree(first); }
};
struct Swg10MovieClip : Swg10ClipObject {
    void *instance;             /* +24 */
    bool flag;                  /* +28 */
    Swg10ClipLevels levels;     /* +32, the children by level */
    Swg10ClipDepthMap depths;   /* +48, the level of each child */
    Swg10MovieClip(void *clip, bool f)
        : Swg10ClipObject(ASMovieClipVtable), instance(clip), flag(f) {}
    static void *operator new(unsigned, void *place) { return place; }
};

/* @implements 0x05f374 us ASMovieClipConstruct
   WHAT IT DOES: constructor of a movie clip's script object: an object with an empty member map, the clip it stands for, a flag, an empty vector of children by level and an empty map from child to level.
   HOW: written as the constructor it is, built in place by a class operator new that is not throw() (no null test). Three default allocator arguments are the three stack slots; a failing allocation destroys what is already built (value base, vector block, member object).
   WAITS: no
   entry: a0 = storage, a1 = clip, a2 = flag; exit: none */
void ASMovieClipConstruct(char *s0, char *a1, bool flag) {
    new (s0) Swg10MovieClip(a1, flag);
}

/* a list of polymorphic entries and the filter that takes entries out of it */
struct swg09Entry { virtual void removed(); };
struct swg09EntryReceiver { virtual void v0(); virtual void v1(); virtual void v2(); virtual void take(swg09Entry *e); };
bool swg09EntryMatches(swg09Entry *e, void *what) __asm__("_ZN5Owned13SameOwnerIdleEPK4Item");
struct swg09EntryFilter {
    void *what;
    swg09EntryReceiver *receiver;
    bool operator()(swg09Entry *e) const {
        bool matches = swg09EntryMatches(e, what);
        if (matches) {
            e->removed();
            receiver->take(e);
        }
        return matches;
    }
};
struct swg09EntryNode { swg09EntryNode *next, *prev; swg09Entry *value; };
struct swg09EntryIter {
    swg09EntryNode *node;
    swg09EntryIter(swg09EntryNode *n) : node(n) {}
    swg09EntryIter(const swg09EntryIter &o) : node(o.node) {}
    swg09EntryIter &operator=(const swg09EntryIter &o) { node = o.node; return *this; }
    swg09EntryIter &operator++() { node = node->next; return *this; }
    swg09Entry *&operator*() const { return node->value; }
    bool operator!=(const swg09EntryIter &o) const { return node != o.node; }
};
struct swg09EntryList {
    int alloc;
    swg09EntryNode *head;
    swg09EntryIter erase(swg09EntryIter pos) __asm__("MovieCommandListErase");
    swg09EntryIter begin() { return swg09EntryIter(head->next); }
    swg09EntryIter end() { return swg09EntryIter(head); }
};

/* @implements 0x05c698 us MovieCommandListRunFor
   WHAT IT DOES: takes the entries a filter accepts out of a list (the library's list::remove_if); the filter tells an accepted entry that it is removed and hands it to its receiver.
   HOW: the library's loop: the step to the next entry is taken before the erase. The filter is a plain pair of words passed by value, which the function copies to its own frame.
   WAITS: no
   entry: a0 = list, a1 = filter; exit: none */
void MovieCommandListRunFor(swg09EntryList *list, swg09EntryFilter accept) {
    swg09EntryIter first = list->begin();
    swg09EntryIter last = list->end();
    while (first != last) {
        swg09EntryIter next = first;
        ++next;
        if (accept(*first)) list->erase(first);
        first = next;
    }
}

/* @implements 0x05f0b8 us SwgClipMapGetOrAdd
   WHAT IT DOES: map subscript: finds the entry for the key (SwgClipMapLowerBound); when it is the end or its key is greater than the requested one, builds a default value (zero fields, -1, an empty counted reference) and inserts the key/value pair at that position with SwgClipMapInsertHint; returns the address of the value (+20) of the found or inserted node.
   HOW: the library map::operator[] over an iterator class with one node pointer; the hint is copied once more for the by-value call. */
struct Swg10EntryValue { int owner, id, nameSet, nameKey; RefH object; Swg10EntryValue() : owner(0), id(-1), nameSet(0), nameKey(0), object((void *)0) {} };
struct Swg10EntryPair { unsigned first; Swg10EntryValue second; Swg10EntryPair(const unsigned &k, const Swg10EntryValue &v) : first(k), second(v) {} };
struct Swg10EntryNode { int color; Swg10EntryNode *parent, *left, *right; Swg10EntryPair value; };
struct Swg10EntryIter {
    Swg10EntryNode *node;
    Swg10EntryIter(Swg10EntryNode *n) : node(n) {}
    Swg10EntryIter(const Swg10EntryIter &o) : node(o.node) {}
    Swg10EntryPair *operator->() const { return &node->value; }
    bool operator==(const Swg10EntryIter &o) const { return node == o.node; }
};
static inline bool Swg10EntryLess(const unsigned &a, const unsigned &b) { return a < b; }
struct Swg10EntryMap {
    int alloc;
    Swg10EntryNode *header;
    Swg10EntryIter lowerBound(const unsigned &k) __asm__("SwgClipMapLowerBound");
    Swg10EntryIter insertUnique(Swg10EntryIter pos, const Swg10EntryPair &v) __asm__("SwgClipMapInsertHint");
    Swg10EntryIter end() { return Swg10EntryIter(header); }
    Swg10EntryIter insert(Swg10EntryIter pos, const Swg10EntryPair &v) { return insertUnique(pos, v); }
    Swg10EntryValue &operator[](const unsigned &k) {
        Swg10EntryIter i = lowerBound(k);
        if (i == end() || Swg10EntryLess(k, i->first)) i = insert(i, Swg10EntryPair(k, Swg10EntryValue()));
        return i->second;
    }
};
char *SwgClipMapGetOrAdd(char *self, unsigned *key) {
    return (char *)&(*(Swg10EntryMap *)self)[*key];
}

struct KLessFn5f { bool operator()(const unsigned &a, const unsigned &b) const { return a < b; } };
struct It4w { int p; int pad[3]; It4w() {} };
/* @implements 0x05f238 us SwgClipMapInsertHint
   WHAT IT DOES: red-black tree unique insert with a position hint. At the leftmost position it inserts there when the tree is non-empty and the key is smaller; at the end position it inserts after the rightmost when that key is smaller; otherwise it steps the hint back one (RbTreeIteratorDecrement) and inserts between neighbours when the key fits, choosing the left or right slot by the predecessor's right child. In every other case it falls back to the plain unique insert (RbTreeInsertUnique). Result is written through the first argument.
   HOW: the libstdc++ shape: key compares through an inline bool functor (the andi), the hint re-read through pos each time (not cached across the call), two 16-byte iterator slots declared at function scope (r first, then before), and the end case written with an explicit else.
   WAITS: no
   entry: a0 = result, a1 = tree owner, a2 = hint iterator, a3 = key; exit: v0 = a0 */
It4 *SwgClipMapInsertHint(It4 *out, char *self, It4 *pos, unsigned *v) {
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

/* @implements 0x05f998 us ASLevelMapInsertHint
   WHAT IT DOES: red-black tree unique insert with a position hint (twin of SwgClipMapInsertHint over ASLevelMapInsertNode and ASLevelMapInsertUnique). At the leftmost position it inserts there when the tree is non-empty and the key is smaller; at the end position it inserts after the rightmost when that key is smaller; otherwise it steps the hint back one (RbTreeIteratorDecrement) and inserts between neighbours when the key fits. In every other case it falls back to the plain unique insert. Result is written through the first argument.
   HOW: the libstdc++ shape: key compares through an inline bool functor (the andi), the hint re-read through pos each time (not cached across the call), two 16-byte iterator slots declared at function scope (r first, then before), and the end case written with an explicit else.
   WAITS: no
   entry: a0 = result, a1 = tree owner, a2 = hint iterator, a3 = key; exit: v0 = a0 */
It4 *ASLevelMapInsertHint(It4 *out, char *self, It4 *pos, unsigned *v) {
    It4w r;
    It4w before;
    char *hdr = *(char **)(self + 4);
    if ((char *)pos->p == *(char **)(hdr + 8)) {
        if (*(int *)(self + 8) != 0 && KLessFn5f()(*v, *(unsigned *)((char *)pos->p + 16))) {
            ASLevelMapInsertNode(out, self, (char *)pos->p, (char *)pos->p, v);
            return out;
        }
    } else if ((char *)pos->p == hdr) {
        char *rm = *(char **)((char *)pos->p + 12);
        if (KLessFn5f()(*(unsigned *)(rm + 16), *v)) {
            ASLevelMapInsertNode(out, self, 0, rm, v);
            return out;
        } else {
            ASLevelMapInsertUnique(&r, self, v);
            out->p = r.p;
            return out;
        }
    } else {
        before.p = pos->p;
        RbTreeIteratorDecrement((void *)&before);
        char *b = (char *)before.p;
        if (KLessFn5f()(*(unsigned *)(b + 16), *v) && KLessFn5f()(*v, *(unsigned *)((char *)pos->p + 16))) {
            if (*(int *)(b + 12) == 0) ASLevelMapInsertNode(out, self, 0, b, v);
            else ASLevelMapInsertNode(out, self, (char *)pos->p, (char *)pos->p, v);
            return out;
        }
    }
    ASLevelMapInsertUnique(&r, self, v);
    out->p = r.p;
    return out;
}

static inline void destroy_r(char *f, char *l) { for (;;) { if (f == l) break; SwgHandleReset(f); f += 8; } }
/* the library's _M_deallocate: the block comes as a pointer parameter, so its null test keeps the free in line */
static inline void swg09Deallocate(void *p) { if (p) SwgHeapFree(p); }
struct swg09HandleEntry { void *object; int *refs; };
struct swg09HandleVector { int alloc; swg09HandleEntry *first, *last, *cap; };

/* @implements 0x05be04 us HandleVectorReserve
   WHAT IT DOES: reserve of a vector of counted handles: raises "vector::reserve" above the largest count; when the capacity is below n it copies the handles into a new block of n, releases the old ones and frees the old block.
   HOW: the library's text; a failing copy frees the new block and is thrown on.
   WAITS: no
   entry: a0 = vector, a1 = n; exit: none */
void HandleVectorReserve(swg09HandleVector *v, unsigned n) {
    if (n > 0x1fffffff) __throw_length_error(kSwgVectorReserveText);
    if ((unsigned)(v->cap - v->first) < n) {
        swg09HandleEntry *first = v->first;
        swg09HandleEntry *last = v->last;
        unsigned count = last - first;
        swg09HandleEntry *block = (swg09HandleEntry *)SwgHeapAlloc(n * sizeof(swg09HandleEntry));
        try {
            HandleRangeCopyNew(first, last, block, 0);
        } catch (...) {
            if (block) SwgHeapFree(block);
            throw;
        }
        swg09HandleEntry *end = v->last;
        destroy_r((char *)v->first, (char *)end);
        swg09Deallocate(v->first);
        v->first = block;
        v->last = block + count;
        v->cap = block + n;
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
struct swg09ControllerVector { int alloc; E44 *first, *last, *cap; };

/* @implements 0x05bfe4 us ButtonVectorReserve
   WHAT IT DOES: reserve of a vector of button controllers (44 bytes, polymorphic): as HandleVectorReserve, the old elements destroyed through their first virtual function.
   HOW: the library's text; a failing copy frees the new block and is thrown on.
   WAITS: no
   entry: a0 = vector, a1 = n; exit: none */
void ButtonVectorReserve(swg09ControllerVector *v, unsigned n) {
    if (n > 0x5d1745d) __throw_length_error(kSwgVectorReserveText);
    if ((unsigned)(v->cap - v->first) < n) {
        E44 *first = v->first;
        E44 *last = v->last;
        unsigned count = last - first;
        E44 *block = (E44 *)SwgHeapAlloc(n * sizeof(E44));
        try {
            ButtonRangeCopyNew(first, last, block, 0);
        } catch (...) {
            if (block) SwgHeapFree(block);
            throw;
        }
        E44 *end = v->last;
        destroy_44(v->first, end);
        swg09Deallocate(v->first);
        v->first = block;
        v->last = block + count;
        v->cap = block + n;
    }
}

struct E56 { char b[56]; };
struct swg09RecordVector { int alloc; E56 *first, *last, *cap; };

/* @implements 0x05c154 us SelectorVectorReserve
   WHAT IT DOES: reserve of a vector of 56-byte records: as HandleVectorReserve, the old records destroyed by the out-of-line range function ItemSelectorRangeDestroy.
   HOW: the library's text; a failing copy frees the new block and is thrown on.
   WAITS: no
   entry: a0 = vector, a1 = n; exit: none */
void SelectorVectorReserve(swg09RecordVector *v, unsigned n) {
    if (n > 0x4924924) __throw_length_error(kSwgVectorReserveText);
    if ((unsigned)(v->cap - v->first) < n) {
        E56 *first = v->first;
        E56 *last = v->last;
        unsigned count = last - first;
        E56 *block = (E56 *)SwgHeapAlloc(n * sizeof(E56));
        try {
            SelectorRangeCopyNew(first, last, block, 0);
        } catch (...) {
            if (block) SwgHeapFree(block);
            throw;
        }
        f_04e65c2(v->first, v->last, 0);
        swg09Deallocate(v->first);
        v->first = block;
        v->last = block + count;
        v->cap = block + n;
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
struct VecD3 { int a, b, c; ~VecD3() { HandleListClear(this); SwgHeapFree((void *)b); } };
struct VecD2 { int a, b; ~VecD2() { HandleListClear(this); SwgHeapFree((void *)b); } };
struct MapE { int a; int *hdr; int cnt;
    ~MapE() { if (cnt) SwgClipMapEraseSubtree(this, (void *)hdr[1]); cnt = 0; hdr[2] = (int)hdr; hdr[1] = 0; hdr[3] = (int)hdr; SwgHeapFree(hdr); } };
struct MapE16 { int a; int *hdr; int cnt; int d;
    ~MapE16() { if (cnt) SwgClipMapEraseSubtree(this, (void *)hdr[1]); cnt = 0; hdr[2] = (int)hdr; hdr[1] = 0; hdr[3] = (int)hdr; SwgHeapFree(hdr); } };
struct MapF { int a; int *hdr; int cnt;
    ~MapF() { if (cnt) SwgNameSetEraseSubtree(this, (void *)hdr[1]); cnt = 0; hdr[2] = (int)hdr; hdr[1] = 0; hdr[3] = (int)hdr; SwgHeapFree(hdr); } };
struct CtxBase { char *vt; ~CtxBase() { vt = SwgASContextBaseVtable; } };
struct Ctx : CtxBase {
    int pad4;
    MapF names;
    char pad20[244];
    RefD r264, r272, r280, r288;
    RefD ra[4];
    VecD3 v328;
    VecD2 v340;
    MapE16 clips;
    VecD2 v364;
    RefD r372, r380;
    ~Ctx() { vt = ASContextVtable; }
};
/* the script machine's members, as its destructor takes them down */
struct Swg10CtxAlloc { ~Swg10CtxAlloc() {} };
static inline void Swg10CtxFree(void *p) { SwgHeapFree(p); }
struct Swg10CtxNode { int color; Swg10CtxNode *parent, *left, *right; };
/* the owner of a tree's header node: it is freed after the entries, also when erasing them throws */
struct Swg10CtxTreeBase : Swg10CtxAlloc {
    int alloc;
    Swg10CtxNode *header;
    ~Swg10CtxTreeBase() { Swg10CtxFree(header); }
};
struct Swg10CtxNames : Swg10CtxTreeBase {
    int count;
    int compare;
    ~Swg10CtxNames() {
        if (count != 0) {
            SwgNameSetEraseSubtree(this, header->parent);
            header->left = header;
            header->parent = 0;
            header->right = header;
            count = 0;
        }
    }
};
struct Swg10CtxClips : Swg10CtxTreeBase {
    int count;
    int compare;
    ~Swg10CtxClips() {
        if (count != 0) {
            SwgClipMapEraseSubtree(this, header->parent);
            header->left = header;
            header->parent = 0;
            header->right = header;
            count = 0;
        }
    }
};
struct Swg10CtxList {
    int alloc;
    void *head;
    ~Swg10CtxList() { HandleListClear(this); Swg10CtxFree(head); }
};
struct Swg10CtxHandle { void *object; int *refs; ~Swg10CtxHandle() { SwgHandleReset(this); } };
struct Swg10ContextBase { char *vtable; ~Swg10ContextBase() { vtable = SwgASContextBaseVtable; } };
struct Swg10Context : Swg10ContextBase {
    void *movie;                    /* +4 */
    Swg10CtxNames names;            /* +8 */
    int keys[15][4];                /* +24 */
    Swg10CtxHandle global;          /* +264 */
    Swg10CtxHandle locals;          /* +272 */
    Swg10CtxHandle root;            /* +280 */
    Swg10CtxHandle self;            /* +288 */
    Swg10CtxHandle registers[4];    /* +296 */
    Swg10CtxList stack;             /* +328 */
    void *frame;                    /* +336 */
    Swg10CtxList scopes;            /* +340 */
    Swg10CtxClips clips;            /* +348 */
    Swg10CtxList links;             /* +364 */
    Swg10CtxHandle clipClass;       /* +372 */
    Swg10CtxHandle soundClass;      /* +380 */
    ~Swg10Context() {}
};

/* @implements 0x05d368 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED1Ev
   WHAT IT DOES: destructor of the script machine: destroys its members from the last to the first (class handles, a list, the clip map, the scope chain, the operand stack, the registers, the four object handles, the name set) and goes back to the base class's vtable.
   HOW: the member-wise destructor of the class; each tree is an owner of the header node plus the entries, so the header is freed even when erasing throws. The empty-destructor local is the stack slot of the operator delete that only the deleting twin runs.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContext_dtor(Ctx *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED1Ev");
void ASContext_dtor(Ctx *self) {
    Swg10Context *vm = (Swg10Context *)self;
    {
        Swg10CtxAlloc g;
        vm->vtable = ASContextVtable;
    }
    vm->~Swg10Context();
}

/* @implements 0x05d6dc us ASContextDestructAsBase
   WHAT IT DOES: the script machine's destructor again, as the copy that a derived machine's destructor calls.
   HOW: as ASContext_dtor.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextDestructAsBase(Ctx *self) {
    Swg10Context *vm = (Swg10Context *)self;
    {
        Swg10CtxAlloc g;
        vm->vtable = ASContextVtable;
    }
    vm->~Swg10Context();
}

/* the library's small helpers of the node removal */
inline void Swg10SwapColors(int &a, int &b) { int tmp = a; a = b; b = tmp; }
inline RbN *Swg10Leftmost(RbN *x) { while (x->left != 0) x = x->left; return x; }
inline RbN *Swg10Rightmost(RbN *x) { while (x->right != 0) x = x->right; return x; }

/* @implements 0x05cc58 us RbTreeRebalanceForErase
   WHAT IT DOES: red-black tree node removal: unlinks node z (putting its successor in its place when it has two children), keeps the root, leftmost and rightmost links right, recolours and rotates until the tree is balanced again, and returns the node to free.
   HOW: the library's _Rb_tree_rebalance_for_erase, word for word: colour 0 is red, 1 is black; the colours are swapped by std::swap and the new ends found by the inline minimum and maximum.
   WAITS: no
   entry: a0 = node, a1 = root, a2 = leftmost, a3 = rightmost (by reference); exit: v0 = the unlinked node */
RbN *RbTreeRebalanceForErase(RbN *z, RbN *&root, RbN *&leftmost, RbN *&rightmost) {
    RbN *y = z;
    RbN *x = 0;
    RbN *xParent = 0;
    if (y->left == 0) {
        x = y->right;
    } else if (y->right == 0) {
        x = y->left;
    } else {
        y = y->right;
        while (y->left != 0) y = y->left;
        x = y->right;
    }
    if (y != z) {
        z->left->parent = y;
        y->left = z->left;
        if (y != z->right) {
            xParent = y->parent;
            if (x) x->parent = y->parent;
            y->parent->left = x;
            y->right = z->right;
            z->right->parent = y;
        } else {
            xParent = y;
        }
        if (root == z) root = y;
        else if (z->parent->left == z) z->parent->left = y;
        else z->parent->right = y;
        y->parent = z->parent;
        Swg10SwapColors(y->color, z->color);
        y = z;
    } else {
        xParent = y->parent;
        if (x) x->parent = y->parent;
        if (root == z) root = x;
        else if (z->parent->left == z) z->parent->left = x;
        else z->parent->right = x;
        if (leftmost == z) {
            if (z->right == 0) leftmost = z->parent;
            else leftmost = Swg10Leftmost(x);
        }
        if (rightmost == z) {
            if (z->left == 0) rightmost = z->parent;
            else rightmost = Swg10Rightmost(x);
        }
    }
    if (y->color != 0) {
        while (x != root && (x == 0 || x->color == 1)) {
            if (x == xParent->left) {
                RbN *w = xParent->right;
                if (w->color == 0) {
                    w->color = 1;
                    xParent->color = 0;
                    RbTreeRotateLeft(xParent, &root);
                    w = xParent->right;
                }
                if ((w->left == 0 || w->left->color == 1) && (w->right == 0 || w->right->color == 1)) {
                    w->color = 0;
                    x = xParent;
                    xParent = xParent->parent;
                } else {
                    if (w->right == 0 || w->right->color == 1) {
                        w->left->color = 1;
                        w->color = 0;
                        RbTreeRotateRight(w, &root);
                        w = xParent->right;
                    }
                    w->color = xParent->color;
                    xParent->color = 1;
                    if (w->right) w->right->color = 1;
                    RbTreeRotateLeft(xParent, &root);
                    break;
                }
            } else {
                RbN *w = xParent->left;
                if (w->color == 0) {
                    w->color = 1;
                    xParent->color = 0;
                    RbTreeRotateRight(xParent, &root);
                    w = xParent->left;
                }
                if ((w->right == 0 || w->right->color == 1) && (w->left == 0 || w->left->color == 1)) {
                    w->color = 0;
                    x = xParent;
                    xParent = xParent->parent;
                } else {
                    if (w->left == 0 || w->left->color == 1) {
                        w->right->color = 1;
                        w->color = 0;
                        RbTreeRotateLeft(w, &root);
                        w = xParent->left;
                    }
                    w->color = xParent->color;
                    xParent->color = 1;
                    if (w->left) w->left->color = 1;
                    RbTreeRotateRight(xParent, &root);
                    break;
                }
            }
        }
        if (x) x->color = 1;
    }
    return y;
}

/* @implements 0x05cfe8 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED0Ev
   WHAT IT DOES: deleting destructor of the script machine: destroys it as ASContext_dtor does and frees its block, which starts 4 bytes before the object.
   HOW: the free may throw with only the empty-destructor allocator live, so its landing pad is the _Unwind_Resume call itself.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContext_deleting_dtor(Ctx *self) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEED0Ev");
void ASContext_deleting_dtor(Ctx *self) {
    Swg10Context *vm = (Swg10Context *)self;
    vm->vtable = ASContextVtable;
    vm->~Swg10Context();
    { Swg10CtxAlloc g; SwgHeapFree((char *)self - 4); }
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
int GetMovieNameId(int, int); int MovieFindName(int, int, void *) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void SwgStringFromChars(void *, void *, void *); void SwgNameSetInsertUnique(void *, void *, void *);
void HandleListErase(void *, void *, void *); int ASMemberKeyEqual(void *, void *);
unsigned sceKernelCpuSuspendIntr(void); void sceKernelCpuResumeIntr(unsigned);
extern int kASClipPropertyNames[];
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

/* --- AnCASContextSWGHandlerInvoke: native-call marshalling --- */
void *SwgHeapAllocSized(void *, int);
extern char *kSwgHandlerHookArgTypes[5]; extern char *kASNativeResultTypes[5]; extern char ASIntegerVtable[]; extern char ASFloatVtable[];
extern void *kASNativeCallCases[];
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

/* a number that goes to or comes from the native side */
union swg05Word { int i; float f; };
struct swg05CountGuard { ~swg05CountGuard() {} };
struct swg05BlockGuard { ~swg05BlockGuard() {} };
/* the counted handle a native call answers with */
struct swg05Result {
    void *object;
    int *refs;
    swg05Result() { swg05CountGuard g; object = 0; refs = 0; }
    swg05Result(void *p) {
        swg05CountGuard g;
        object = p;
        refs = 0;
        if (p) { int *n = (int *)SwgHeapAlloc(4); *n = 1; refs = n; }
    }
    ~swg05Result() { SwgHandleReset(this); }
};
/* the script numbers built for it */
struct swg05Value {
    void *vt;
    long tag;
    swg05Value(void *v) : vt(v), tag(0) {}
    static void *operator new(unsigned n) { swg05BlockGuard g; unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { swg05BlockGuard g; SwgHeapFree((char *)p - 4); }
};
struct swg05Integer : swg05Value { int value; swg05Integer(int v) : swg05Value(ASIntegerVtable), value(v) {} };
struct swg05Float : swg05Value { double value; swg05Float(double v) : swg05Value(ASFloatVtable), value(v) {} };
/* the native object behind a built-in one: each member is known by a number, some with an index */
struct swg05Native {
    virtual void v0(); virtual void v1();
    virtual int getInteger(int id);                     /* 2 */
    virtual int getIntegerAt(int id, int index);        /* 3 */
    virtual float getFloat(int id);                     /* 4 */
    virtual void setInteger(int id, int value);         /* 5 */
    virtual void setFloat(int id, float value);         /* 6 */
};
struct swg05Argument { Vo *object; int *refs; };
struct swg05NativeCall {
    int w0[12];
    int count;                      /* +48 */
    const swg05Argument *args;      /* +52 */
    int w56;
    swg05Native *receiver;          /* +60 */
    const swg05Argument &argument(int i) const { return args[i]; }
};
static inline void swg05Put(long *words, int at, long value) { words[at] = value; }
struct swg05NativeHook { const char *name; int kind; int count; unsigned call; };

/* @draft 0x0502bc us AnCASContextSWGHandlerInvoke
   WHAT IT DOES: runs an entry of a built-in object's member table on the native object behind it. The entry says which of five calls it is (set integer, set float, get integer, get float, get integer by index); a table of format strings per call says what each script argument becomes (I = integer, F = float) and another what the answer is, which is handed back as a new integer or float value; null for a call without answer or an unknown one.
   HOW: the converted arguments go into a heap block of words as long as the argument list; a letter other than I and F ends the conversion. The block holds longs, apart from the int fields read meanwhile. The answer word is a union of integer and float, also used to pass the float argument.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = how it is used (not looked at), a3 = table entry; exit: v0 = a0
   Remaining difference: 2 of 229 words: retail stores the second word of the first table copy (20(sp)) before it clears the block pointer, ours after. Only the first schedule decides it: stores go three cycles apart there, the float's clear takes one of the two free cycles and the pointer's the other. Once the pointer's clear stands behind the second store, the schedule after reload keeps it there, since the float's clear ends the store's wait.
   Single changes that give retail's order: one more instruction in this block of the first schedule, without a memory access, that is set before the pointer's clear in the source (or is a copy that ends its source's life) and is gone or moved by the second schedule. Behind the pointer's clear it does nothing.
   Proof: `int first = 1;` between number and words, handed to both swg05Result constructors as the starting count, is EXACT and loses no other function; no register is left for it, so the 1 is formed again at each use. It is not used here: nothing but the match asks for that local. A constant or an address that is declared at the top and used only at the end is what to look for.
   It must be a constant the compiler cannot place in its use: one that is stored (1, 16, 20) or compared with (70, 73). A constant argument or a zero is put
   into the use before the first schedule and is gone by then.
   No change (2 words): n cleared ahead of the pointer, number as a class with a constructor, the answer as a class with a constructor and inline accessors, or
   stored through an inline by reference. A pointer to the answer: 912 bytes. Worse: the block as a class (920 bytes), with a destructor (1036), the answer ahead of the pointer (4 words), a double in the union (908), a second pointer walking the block (924), number and answer in one record (904).
   Fresh versions: each arm of the conversion loop needs its own step, a plain `for` with the step shared is 888 bytes; one value pointer and one exit 872; the conversion
   as an inline that returns the block 652. Same 2 words: the block as `void *`, `if` for the closing switch. Tables as local arrays with braces give the same code too.
   Worse: a conditional expression for the return (984), an inline that names the answer's kind (940), the number as a union (924), the answer cleared as a float (924).
   In the first schedule cycles 16, 17, 19 and 20 are free between the stores; retail has number, X, pointer, answer in them. X is not among the tests' 70 and 73:
   gcse does not move constants, and the loop's own go to its preheader, not to this block.
   The pointer cleared in an else arm instead (three ways): the clear is lifted above the branch before the first schedule, so the answer's takes the free cycle and
   s6 and s7 change places (17 words). An empty allocator object built ahead of the pointer: 936 bytes. A search of vanish/index.tsv by source
   context found no function that copies a table and keeps a constant from that block for a later one; those it found are stored or compared close by. */
swg05Result AnCASContextSWGHandlerInvoke(swg05NativeCall *self, int how, const swg05NativeHook *hook) {
    unsigned call = hook->call;
    if (call >= 5) return swg05Result();
    T5 argumentTypes = *(T5 *)kSwgHandlerHookArgTypes;
    T5 answerTypes = *(T5 *)kASNativeResultTypes;
    float number = 0;
    long *words = 0;
    swg05Word answer;
    answer.i = 0;
    if (self->count > 0) {
        words = (long *)SwgHeapAllocSized(self, self->count * 4);
        int i = 0, n = 0;
        while (i < self->count) {
            switch (argumentTypes.w[call][i]) {
            case 'I':
                swg05Put(words, n++, self->argument(i).object->s23());
                break;
            case 'F': {
                float x = (float)self->argument(i).object->s24();
                ((float *)words)[n] = x;
                n++;
                i++;
                continue;
            }
            case 'S':
                i = self->count;
                break;
            default:
                i = self->count;
                break;
            }
            i++;
        }
    }
    swg05Native *receiver = self->receiver;
    if (receiver) {
        switch (call) {
        case 0:
            receiver->setInteger(words[0], words[1]);
            break;
        case 1:
            answer.i = words[1];
            receiver->setFloat(words[0], answer.f);
            break;
        case 2:
            answer.i = receiver->getInteger(words[0]);
            break;
        case 3:
            number = receiver->getFloat(words[0]);
            break;
        case 4:
            answer.i = receiver->getIntegerAt(words[0], words[1]);
            break;
        }
    }
    if (words) swg05Value::operator delete(words);
    switch (answerTypes.w[call][0]) {
    case 'I':
        return swg05Result(new swg05Integer(answer.i));
    case 'F':
        return swg05Result(new swg05Float(number));
    }
    return swg05Result();
}

/* the name follows the switch table above in the program's constants */
extern const char kASTypeNameObject[] = "object";

/* @implements 0x050740 us ASSObjectGetTypeName
   WHAT IT DOES: Returns the .rodata name "object" (the ActionScript type name). */
const char *ASSObjectGetTypeName(void *p)
{
    (void)p;
    return kASTypeNameObject;
}

/* --- ASContextConstruct: constructor of the player core object --- */
void SwgNameSetEraseSubtree(void *, void *); void HandleListClear(void *); void SwgClipMapEraseSubtree(void *, void *);
extern char ASContextVtable[]; extern char SwgASContextBaseVtable[];
struct Hn { int *p; int *c; Hn() { p = 0; c = 0; } ~Hn() { SwgHandleReset(this); } };
struct Ent7 { int a, b, c, d; Ent7() { a = 0; b = -1; c = 0; d = 0; } };
struct NdA { int a, b, c, d, e; };
struct TrA {
  int pad; NdA *h; int n;
  TrA() { pad = 0; h = (NdA *)SwgHeapAlloc(20); h->b = 0; n = 0; h->c = (int)h; h->a = 0; h->d = (int)h; }
  ~TrA() {
    if (n) { SwgNameSetEraseSubtree(this, (void *)h->b); n = 0; h->c = (int)h; h->b = 0; h->d = (int)h; }
    SwgHeapFree(h);
  }
};
struct TrB {
  int pad; int *h;
  TrB() { h = (int *)SwgHeapAlloc(16); h[1] = (int)h; h[0] = (int)h; }
  ~TrB() { HandleListClear(this); SwgHeapFree((void *)h); }
};
struct TrC {
  int pad; int *h; int n;
  TrC() { h = 0; h = (int *)SwgHeapAlloc(44); h[1] = 0; n = 0; h[2] = (int)h; h[0] = 0; h[3] = (int)h; }
  ~TrC() {
    if (n) { SwgClipMapEraseSubtree(this, (void *)h[1]); n = 0; h[2] = (int)h; h[1] = 0; h[3] = (int)h; }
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

/* @implements 0x04e1a0 us ASContextConstruct
   WHAT IT DOES: constructs the script machine (swg::ASContext<>) in place: no names of its own, fifteen empty member keys, empty handles for the global, locals, root and "this" objects and the four registers, an empty operand stack and scope chain, no clips, an empty third list and empty handles for the clip and sound classes.
   HOW: the member constructors; when one runs out of memory the members built before it are taken down in reverse order. Every block is asked for and given back through an allocator made on the spot.
   WAITS: no
   entry: a0 = storage for the machine; exit: none */
void swg04RegisterReset(void *) throw() __asm__("SwgHandleReset");
struct swg04NodeAllocator {
    ~swg04NodeAllocator() {}
    void *allocate(unsigned n) { return SwgHeapAlloc(n); }
    void deallocate(void *p) { SwgHeapFree(p); }
};
struct swg04CountGuard { ~swg04CountGuard() {} };
struct swg04ClipAllocator {
    ~swg04ClipAllocator() {}
    void *allocate(unsigned n) { return SwgHeapAlloc(n); }
    void deallocate(void *p) { SwgHeapFree(p); }
};
struct swg04Less { char unused; };
struct swg04Links { int colour; swg04Links *parent, *left, *right; };
/* a map: the owner of the header node, and the map that empties itself before the header goes */
struct swg04NameSetHeader : swg04NodeAllocator {
    int alloc;
    swg04Links *header;
    swg04NameSetHeader() : header(0) { header = (swg04Links *)swg04NodeAllocator().allocate(20); }
    ~swg04NameSetHeader() { swg04NodeAllocator().deallocate(header); }
};
struct swg04NameSet : swg04NameSetHeader {
    int count;
    int compare;
    swg04NameSet(const swg04Less &c = swg04Less()) {
        count = 0;
        header->colour = 0;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
    inline __attribute__((always_inline)) ~swg04NameSet() {
        if (count) {
            SwgNameSetEraseSubtree(this, header->parent);
            count = 0;
            header->left = header;
            header->parent = 0;
            header->right = header;
        }
    }
};
struct swg04ClipMapHeader : swg04ClipAllocator {
    int alloc;
    swg04Links *header;
    swg04ClipMapHeader() : header(0) { header = (swg04Links *)swg04ClipAllocator().allocate(44); }
    ~swg04ClipMapHeader() { swg04ClipAllocator().deallocate(header); }
};
struct swg04ClipMap : swg04ClipMapHeader {
    int count;
    int compare;
    swg04ClipMap(const swg04Less &c = swg04Less(), const swg04ClipAllocator &a = swg04ClipAllocator()) {
        count = 0;
        header->colour = 0;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
    inline __attribute__((always_inline)) ~swg04ClipMap() {
        if (count) {
            SwgClipMapEraseSubtree(this, header->parent);
            count = 0;
            header->left = header;
            header->parent = 0;
            header->right = header;
        }
    }
};
struct swg04ListLinks { swg04ListLinks *next, *prev; };
struct swg04ListNode : swg04ListLinks { void *object; int *refs; };
struct swg04HandleList {
    int alloc;
    swg04ListNode *head;
    swg04HandleList() {
        swg04ListNode *n = (swg04ListNode *)swg04NodeAllocator().allocate(16);
        head = n;
        n->next = n;
        n->prev = n;
    }
    ~swg04HandleList() { HandleListClear(this); swg04NodeAllocator().deallocate(head); }
};
struct swg04Register {
    void *object;
    int *refs;
    swg04Register() { swg04CountGuard g; object = 0; refs = 0; }
    ~swg04Register() { swg04RegisterReset(this); }
};
struct swg04EmptyKey { void *owner; int id; void *set; const void *name; swg04EmptyKey() : owner(0), id(-1), set(0), name(0) {} };
struct swg04ContextBase {
    void *vt;
    int movie;
    swg04ContextBase(void *derived) : vt(derived) {}
    ~swg04ContextBase() { vt = SwgASContextBaseVtable; }
};
struct swg04Context : swg04ContextBase {
    swg04NameSet names;                 /* +8 */
    swg04EmptyKey keys[15];             /* +24 */
    swg04Register global, locals, root, self;   /* +264 */
    swg04Register registers[4];         /* +296 */
    swg04HandleList stack;              /* +328 */
    void *frame;                        /* +336 */
    swg04HandleList scopes;             /* +340 */
    swg04ClipMap clips;                 /* +348 */
    swg04HandleList kept;               /* +364 */
    swg04Register clipClass, soundClass;    /* +372 */
    inline __attribute__((always_inline)) swg04Context() : swg04ContextBase(ASContextVtable) {}
    static void *operator new(unsigned, void *p) { return p; }
};
void ASContextConstruct(void *self) { new (self) swg04Context; }

/* --- ASSObjectEnumerateNames: emits the dotted names of a list of owners --- */
void HandleListInsert(void *, void *, void *, void *); void SwgStringCopy(void *, void *); int MovieGetString(int, int) __asm__("_ZN3swg5Movie9GetStringEii");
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
    SwgStringCopy((char *)this + 28, path);
  }
};

/* --- ASSObjectSetMember: register a record with its owner, falling back to the local map --- */
void ASMemberMapLowerBound(void *, void *, void *); void ASMemberMapInsertHint(void *, void *, void *, void *); int TaggedIteratorLess(void *, void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"); extern char ASPropertyHandlerTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE15PropertyHandlerE");
static inline bool eqk(int *a, int *b) {
  int x = a[1], y = b[1];
  if (x == -1 && y == -1) return a[3] == b[3];
  if (x == -1 || y == -1) return false;
  return x == y;
}

/* offers a new value to the object's prototype, which may have a built-in property of that name */
static inline bool swg04OfferMember(swgB::swg04Object *self, const swgB::swg04Key &key, swgB::swg04Handle value) {
    if (self->prototype) {
        int taken = self->prototype->takeMember(self, key, value);
        if (taken) return true;
    }
    return false;
}

/* @implements 0x04f428 us ASSObjectSetMember
   WHAT IT DOES: sets a member of a script object. The prototype is offered the value first (slot 45) and may take it; else it is stored in the object's own members. When the member is __proto__, the value also becomes the object's prototype (slot 12): the value itself when it is a property handler, else what its slot 11 gives.
   WAITS: no
   entry: a0 = object, a1 = key, a2 = value handle; exit: v0 = 1 */
int ASSObjectSetMember(swgB::swg04Object *self, const swgB::swg04Key &key, const swgB::swg04Handle &value) {
    if (swg04OfferMember(self, key, value)) return 1;
    self->members[key] = value;
    swgB::swg04Machine *machine = value->machine();
    if (machine && machine->keyProto.equals(key)) {
        swgB::swg04Object *prototype;
        void *object = value.object;
        if (object == 0 || (prototype = (swgB::swg04Object *)__dynamic_cast(object, ASVariableTypeInfo, ASPropertyHandlerTypeInfo, 0)) == 0)
            prototype = value->hookedPart();
        self->setPrototype(prototype);
    }
    return 1;
}

/* --- SwgHeapDump: allocator dump --- */
int iprintf(const char *, ...); int puts(const char *);
extern unsigned g_swgHeapClassCount; extern int g_swgHeapClassShift, g_swgHeapSize, g_swgHeapLeastLeft, g_swgHeapBytesLeft;
extern int **g_swgHeapFreeLists; extern int *g_swgHeapUsedBlocks; extern int *g_swgHeapLargeBlocks;

/* @implements 0x04d8a4 us SwgHeapDump
   WHAT IT DOES: prints the state of the player's heap: for every size class the number of free blocks and the bytes they take, with their addresses; then the blocks in use, the large blocks given back ("leak") and the totals.
   HOW: a block costs its rounded size plus a 16-byte header; a size word below the number of classes is a class number and stands for 1 << (class + smallest shift + 1) bytes.
   WAITS: no
   entry: none; exit: none */
struct swg04HeapBlock { swg04HeapBlock *next, *prev; unsigned size; int pool; };
void SwgHeapDump(void) {
    unsigned i = 0;
    int freeBytes = 0, leakBytes = 0, usedBytes = 0;
    swg04HeapBlock *b;
    puts("lwalloc: dump ");
    puts("  free:");
    for (; i < g_swgHeapClassCount; i++) {
        iprintf("    %d: ", i);
        int n = 0;
        for (b = (swg04HeapBlock *)g_swgHeapFreeLists[i]; b; b = b->next) n++;
        int size = 1 << (i + g_swgHeapClassShift + 1);
        freeBytes += (size + 16) * n;
        iprintf("%d+%d %d %d\n", size, 16, n, (size + 16) * n);
        for (b = (swg04HeapBlock *)g_swgHeapFreeLists[i]; b; b = b->next) iprintf("        %08x\n", b);
    }
    puts("  used:");
    for (b = (swg04HeapBlock *)g_swgHeapUsedBlocks; b; b = b->next) {
        iprintf("\t%08x %d", b, b->size);
        unsigned size;
        if (b->size < g_swgHeapClassCount) {
            size = 1 << (b->size + g_swgHeapClassShift + 1);
            usedBytes += size + 16;
        } else {
            size = (b->size + 15) & ~15u;
            usedBytes += size + 16;
        }
        iprintf("(%d+%d)\n", size, 16);
    }
    puts("  leak:");
    for (b = (swg04HeapBlock *)g_swgHeapLargeBlocks; b; b = b->next) {
        iprintf("\t%08x %d", b, b->size);
        unsigned size;
        if (b->size < g_swgHeapClassCount) {
            size = 1 << (b->size + g_swgHeapClassShift + 1);
            leakBytes += size + 16;
        } else {
            size = (b->size + 15) & ~15u;
            leakBytes += size + 16;
        }
        iprintf("(%d+%d)\n", size, 16);
    }
    puts("  stat: ");
    iprintf("     total: %d\n", g_swgHeapSize);
    iprintf("  max used: %d\n", g_swgHeapSize - g_swgHeapLeastLeft);
    iprintf("    header: %d\n", g_swgHeapClassCount * 4);
    iprintf("      free: %d+%d\n", freeBytes, g_swgHeapBytesLeft);
    iprintf("      used: %d\n", usedBytes);
    iprintf("      leak: %d\n", leakBytes);
}

/* --- ASContextUnregisterClip: unregister an object from the player --- */
void SwgClipMapFind(void *, void *, void *); void SwgClipMapLowerBound(void *, void *, void *); void SwgClipMapInsertHint(void *, void *, void *, void *);
void ASLevelMapFind(void *, void *, void *); void *RbTreeRebalanceForErase(void *, void *, void *, void *);
extern char ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");
/* find the node for *kp in the tree, inserting a default entry (key, 4 zero-ish words, empty handle) when absent */
static inline char *slot7(char *tree, int *kp) {
  char *it;
  SwgClipMapLowerBound(&it, tree, kp);
  char *end = *(char **)(tree + 4);
  if (it == end || (unsigned)*kp < (unsigned)Q7(it, 16)) {
    int tmp[6]; char *hint = it, *res;
    tmp[0] = 0; tmp[1] = -1; tmp[2] = 0; tmp[3] = 0;
    SwgHandleInit(&tmp[4], 0);
    int pr[7];
    pr[0] = *kp; pr[1] = tmp[0]; pr[2] = tmp[1]; pr[3] = tmp[2]; pr[4] = tmp[3]; pr[5] = tmp[4]; pr[6] = tmp[5];
    if (pr[6]) ++*(int *)pr[6];
    SwgClipMapInsertHint(&res, tree, &hint, pr);
    it = res;
    SwgHandleReset(&pr[5]);
    SwgHandleReset(&tmp[4]);
  }
  return it;
}

/* --- ASPropertyHandlerAttach: rebuild the name-to-id map from the owner's name table --- */
void ASHookMapLowerBound(void *, void *, void *); void ASHookMapInsertHint(void *, void *, void *, void *); void ASHookMapEraseSubtree(void *, void *);

/* --- ASContextDefineLocal --- */
extern char ASUndefinedVtable[];
struct ObM {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObM() { Q7(this, 0) = (int)ASUndefinedVtable; Q7(this, 4) = 0; }
};

/* --- ASContextTypeOf --- */

/* --- ASContextStrictEquals --- */
extern char ASBooleanVtable[]; extern unsigned char g_asComparableKinds[];
struct ObT {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObT(bool b) { Q7(this, 0) = (int)ASBooleanVtable; Q7(this, 4) = 0; *((char *)this + 8) = b; }
};

/* --- ASContextToString --- */

/* --- AnCASContextStartMovie: first-use setup of the root clip --- */
void ASContextStartMovie(void); void SwgHandleCopy(void *, void *); void SwgHandleDestruct(void *); void ASMemberKeyFromName(void *, void *, void *);
extern char ASSObjectVtable[]; extern char kASNameSWG[];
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

/* --- ASContextInstanceOf --- */
static inline Hd7 two7(Vo *h, char *self) {
  Hd7 r1 = h->s13(self + 152);
  return r1.p->s13(self + 136);
}

/* --- ASContextDelete --- */

/* --- ASContextOr / ASContextAnd --- */

/* --- ASContextEquals2 / ASContextLess2 / ASContextGreater: member-pointer predicate wrappers --- */
extern char kASEqualMethod[], kASLessMethod[], kASGreaterMethod[];
typedef char (Vo::*Pm7)(Vo *);
struct Rf7 { void *p; int *c; Rf7(void *o) { SwgHandleInit(this, o); } ~Rf7() { SwgHandleReset(this); } };
struct ObT2 {
  static void *operator new(unsigned n) { unsigned *p = (unsigned *)SwgHeapAlloc(n + 4); *p = n + 4; return p + 1; }
  static void operator delete(void *p) { SwgHeapFree((char *)p - 4); }
  ObT2(char b) { Q7(this, 0) = (int)ASBooleanVtable; *((char *)this + 8) = b; Q7(this, 4) = 0; }
};

/* --- ASContextNewMethod --- */
int ASContextNewInternal(void *, void *, void *, void *);

/* --- ASContextDelete2 --- */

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
void ASMemberKeyFromName(void *, int, void *);
void MovieControllerToWorld(void *, float *, float *) __asm__("_ZNK3swg15MovieController7ToWorldEPfS1_");
void MovieControllerToLocal(void *, float *, float *) __asm__("_ZNK3swg15MovieController7ToLocalEPfS1_");
void SwgStringRelease(void *);
void SwgStringCopy(void *, void *);
void SwgStringAssign(void *, void *);
void SwgStringFromChars(void *, const char *, void *);
char *SwgClipMapGetOrAdd(void *, void *);
char *MovieGetString(void *, int, int) __asm__("_ZN3swg5Movie9GetStringEii");
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char g_swgEmptyStringRep[], ASStringVtable[], kASTextEmpty[], kASPathDot[];
int GetMovieNameId(int, int);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void ASMovieClipDropLevel(void *, int);
void MovieControllerRelease(void *, int) __asm__("_ZN3swg15MovieController7ReleaseEb");
void SwgClipVectorResize(void *, unsigned, void *);
void ASLevelMapLowerBound(void *, void *, void *);
void ASLevelMapInsertHint(void *, void *, void *, void *);
void ASMemberMapDestruct(void *);
void WordVectorDestruct(void *);
void WordVectorReserve(void *, int);
void WordVectorInsertAux(void *, void *, void *);
void *SwgHeapAlloc(unsigned n);
extern char ASSObjectVtable[], ASFunctionVtable[];
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"), ASSoundObjectTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE11SoundObjectE"), ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");
extern char ASFloatVtable[], kASNamePointX[], kASNamePointY[];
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
    StrT &operator=(const StrT &o) { SwgStringAssign(this, (void *)&o); return *this; }
};
extern "C" {
StrT SwgStringConcatChars(const char *, const StrT &);
StrT SwgStringConcat(const StrT &, const StrT &);
}
struct NameStr : StrT {
    NameStr(char *node, Tmp16 &tg) {
        if (*(int *)(node + 4) == -1) {
            SwgStringCopy(this, node + 12);
        } else {
            SwgStringFromChars(this, MovieGetString(((void **)*(void **)node)[1], 7, *(int *)(node + 4)), &tg);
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
        SwgStringCopy(&s, &a);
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
        char *e = g_swgEmptyStringRep;
        int st = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(e + 8);
        int o = *c; (void)o;
        *c += 1;
        sceKernelCpuResumeIntr(st);
        s.p = e + 12;
    }
    ObjR(char *self, char *v) {
        Key4 k;
        k.a = *(int *)(self + 40); k.b = GetMovieNameId(*(int *)(self + 56), *(int *)(v + 164)); k.c = 0; k.d = 0;
        fin(k);
    }
    ObjR(char *self) {
        Key4 k;
        ASMemberKeyFromName(&k, *(int *)(self + 40), kASTextEmpty);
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
    ~M6d0() { ASMemberMapDestruct(this); }
};
struct Mid : B8c0 { M6d0 m; ~Mid() __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev"); };
struct VecM { int pad; int *b, *e, *c; ~VecM() { WordVectorDestruct(this); } };
struct Fin6b4 : Mid {
    int a24, a28;
    VecM vec;
    Fin6b4(int a1, int a2, int n, unsigned char *p) __attribute__((always_inline));
};
inline Fin6b4::Fin6b4(int a1, int a2, int n, unsigned char *p) {
    vt = ASFunctionVtable;
    a24 = a1; a28 = a2;
    vec.b = 0; vec.e = 0; vec.c = 0;
    WordVectorReserve(&vec, n);
    for (int i = 0; i < n; i++) {
        int val = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
        p += 4;
        if (vec.e == vec.c) {
            WordVectorInsertAux(&vec, vec.e, &val);
        } else {
            if (vec.e) *vec.e = val;
            vec.e++;
        }
    }
}
inline void *operator new(unsigned, void *p) { return p; }

extern "C" {
/* @implements 0x0682fc us ASMovieClipLocalToGlobal
   WHAT IT DOES: looks up two keyed values (kASNamePointX, kASNamePointY) in the object's table through its virtual getter, and when the first yields a handle, reads two doubles from it, builds two boxed double values and stores them under the keys through the object's virtual setter; always returns an empty handle. */
Rf ASMovieClipLocalToGlobal(char *self)
{
    VA *va = *(VA **)(self + 44);
    void *s0 = va->v9();
    char k1[16];
    ASMemberKeyFromName(k1, *(int *)(self + 40), kASNamePointX);
    Rf h(0);
    VB *vb = **(VB ***)(self + 52);
    h = vb->v13(k1);
    if (!h.a) return Rf(0);
    float fa = (float)((VC *)h.a)->v24();
    char k2[16];
    ASMemberKeyFromName(k2, *(int *)(self + 40), kASNamePointY);
    vb = **(VB ***)(self + 52);
    h = vb->v13(k2);
    if (!h.a) return Rf(0);
    float fb = (float)((VC *)h.a)->v24();
    MovieControllerToWorld(s0, &fa, &fb);
    VB *p1 = **(VB ***)(self + 52);
    p1->v14(k1, Rf(new NumD(fa)));
    VB *p2 = **(VB ***)(self + 52);
    p2->v14(k2, Rf(new NumD(fb)));
    return Rf(0);
}
/* @implements 0x067ebc us ASMovieClipGlobalToLocal
   WHAT IT DOES: looks up two keyed values (kASNamePointX, kASNamePointY) in the object's table through its virtual getter, and when the first yields a handle, reads two doubles from it, builds two boxed double values and stores them under the keys through the object's virtual setter; always returns an empty handle. */
Rf ASMovieClipGlobalToLocal(char *self)
{
    VA *va = *(VA **)(self + 44);
    void *s0 = va->v9();
    char k1[16];
    ASMemberKeyFromName(k1, *(int *)(self + 40), kASNamePointX);
    Rf h(0);
    VB *vb = **(VB ***)(self + 52);
    h = vb->v13(k1);
    if (!h.a) return Rf(0);
    float fa = (float)((VC *)h.a)->v24();
    char k2[16];
    ASMemberKeyFromName(k2, *(int *)(self + 40), kASNamePointY);
    vb = **(VB ***)(self + 52);
    h = vb->v13(k2);
    if (!h.a) return Rf(0);
    float fb = (float)((VC *)h.a)->v24();
    MovieControllerToLocal(s0, &fa, &fb);
    VB *p1 = **(VB ***)(self + 52);
    p1->v14(k1, Rf(new NumD(fa)));
    VB *p2 = **(VB ***)(self + 52);
    p2->v14(k2, Rf(new NumD(fb)));
    return Rf(0);
}
/* @implements 0x068ff8 us ASMovieClipGetTarget
   WHAT IT DOES: clip property "_target": the names of the clip and its parents joined with dots, outermost first, as a new string value.
   HOW: walks the parents and puts each name from the machine's clip map in front of the path; the outermost gets no dot.
   WAITS: no
   entry: a0 = result handle, a1 = object; exit: v0 = a0 */
swgF::swg13Handle ASMovieClipGetTarget(swgF::swg13Hooked *self) {
    using namespace swgF;
    swg13Str path;
    swg13Clip *clip = self->caller->clip();
    while (clip) {
        swg13Clip *current = clip;
        clip = clip->parent;
        path = swg13Front(((unsigned)clip == 0 ? swg13NoText : swg13Dot) + self->owner->clips[current].key.text()) + path;
    }
    return swg13Handle(new swg13String(path));
}
/* @implements 0x068588 us ASMovieClipGetName
   WHAT IT DOES: clip property "_name": a new string value given by the movie's id for the clip's name, or the empty name when the clip has none.
   HOW: the string value keeps the key and shares the empty text.
   WAITS: no
   entry: a0 = result handle, a1 = object; exit: v0 = a0 */
swgF::swg13Handle ASMovieClipGetName(swgF::swg13Hooked *self) {
    swgF::swg13Clip *clip = self->caller->clip();
    if (clip->name == -1)
        return swgF::swg13Handle(new swgF::swg13String(swgF::swg13Key(self->owner, swgF::swg13NoText)));
    return swgF::swg13Handle(new swgF::swg13String(swgF::swg13Key(self->owner, self->movieName(clip->name))));
}
/* @implements 0x067024 us ASSoundAttachSound
   WHAT IT DOES: Sound method: gives the calling sound object the name in the first argument; returns an empty handle.
   HOW: a string value made from the argument's text is assigned to the object's own, field by field.
   WAITS: no
   entry: a0 = result handle, a1 = object; exit: v0 = a0
   The null arm stands first and apart, so null counts as the likely case. */
swgF::swg13Handle ASSoundAttachSound(swgF::swg13Hooked *self) {
    swgF::swg13SoundObject *sound;
    if ((unsigned)self->caller == 0)
        sound = 0;
    else
        sound = (swgF::swg13SoundObject *)__dynamic_cast(self->caller, ASVariableTypeInfo, ASSoundObjectTypeInfo, 0);
    if (sound) sound->setName(swgF::swg13String(self->args[0]->toString()));
    return swgF::swg13Handle(0);
}
/* @implements 0x068e6c us ASContextSetClipDepth
   WHAT IT DOES: moves a clip to a level of its parent; a clip already at that level is released first.
   HOW: finds the parent's script object through the machine's clip map, drops the clip from the level tables and enters it at the new level.
   WAITS: no
   entry: a0 = machine, a1 = clip, a2 = level; exit: none */
void ASContextSetClipDepth(swgF::swg13Vm *vm, swgF::swg13Clip *clip, unsigned level) {
    swgF::swg13Clip *parent = clip->above();
    if (parent) {
        swgF::swg13ClipObject *into = swgF::swg13AsClip(vm->clips[parent].object.object);
        swgF::swg13Clip *old = into->levelAt(level);
        if (old) swgF::swg13ReleaseClip(old, 0);
        into->dropLevel(clip);
        into->setLevel(level, clip);
    }
}
/* @implements 0x06b4a4 us ASFunctionConstruct
   WHAT IT DOES: constructor of a script function value: an object with an empty member map, the machine, the position of the function's code and its parameter names, read as little-endian words from the action's data.
   HOW: the object part is built first (its own vtable, then the function's), then the parameter vector is reserved and filled.
   WAITS: no
   entry: a0 = object, a1 = machine, a2 = code position, a3 = parameter count, t0 = parameter name ids; exit: none */
void ASFunctionConstruct(void *self, swgF::swg13Vm *vm, int entry, int n, const unsigned char *names) {
    new ((swgF::swg13Built *)self) swgF::swg13FunctionCode(vm, entry, n, names);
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
void SwgMovieRelease(void *);
int SwgDataIsValid(void *);
void MovieCommandListConstruct(void *, void *);
void Movie_ctor(void *, void *, void *, void *, void *, void *, void *, int, int);
void MovieRestart(void *) __asm__("_ZN3swg5Movie7RestartEv");
void MovieSetScriptContext(void *, void *) __asm__("_ZN3swg5Movie16SetScriptContextEi");
void ASContextConstruct(void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void ASHookMapConstruct(void *, void *, void *);
void *SwgHeapAllocSized(void *, int);
unsigned strlen(const char *);
extern int SwgMemoryVtable, AnCSwgRendererVtable, AnCSwgSoundControllerVtable, AnCSwgCallBackVtable, AnCASContextVtable, ASSObjectVtable, ASPropertyHandlerVtable, AnCASContextSWGHandlerVtable;
extern int kSwgHandlerHookNames[5], kSwgHandlerHookArgTypes[5];
extern char ASContextBase_typeinfo[], ASContext_typeinfo[];
extern int g_swgTextDrawer;
void SwgSetBlendMode(void *, int);
void SwgSendTexture(void *, int);
void SwgEndGlyphRun(void *);
int LayOutMessage(int, int, void *, int);
void SwgDrawGlyph(void *, int, int, int, int, int, int, int, int, int, int, float, float, float, float);
extern float kSwgTextScaledHalf, kSpriteRotateQuarterTurns, kSpriteRotateColumnScale, kSpriteRotateColumnRoundUp, kSpriteScaleRotateQuarterTurns, kSpriteScaleRotateColumnScale, kSpriteScaleRotateColumnRoundUp, kSpriteScaleRotateMoveQuarterTurns, kSpriteScaleRotateMoveColumnScale, kSpriteScaleRotateMoveColumnRoundUp;

/* the handler with the destructor of its object part written out: retail expands it in SwgMovieCreate only */
struct Swg03OpenValue {
    void *vt;
    int tag;
    ~Swg03OpenValue() { swg3a::Swg03ValueEnd(this); }
};
struct Swg03OpenMembers {
    int map[4];
    ~Swg03OpenMembers() { swg3a::Swg03MemberMapEnd(this); }
};
struct Swg03OpenObject : Swg03OpenValue {
    Swg03OpenMembers members;
    ~Swg03OpenObject() { vt = swg3a::Swg03ObjectVtable; }
};
struct Swg03OpenObjectPart {
    void *vt;
    int tag;
    int members[4];
    Swg03OpenObjectPart() { new ((void *)this) swg3a::Swg03Object; vt = swg3a::Swg03PropertyVtable; }
    ~Swg03OpenObjectPart() { ((Swg03OpenObject *)this)->~Swg03OpenObject(); }
};
struct Swg03NameList { const char *text[5]; };
struct Swg03OpenHandler : swg3a::Swg03Sized {
    Swg03OpenObjectPart object;
    swg3a::Swg03HookMap hooks;          /* +24 */
    int w40[4];
    swg3a::Swg03HookName *names;        /* +56 */
    void *hook;                         /* +60 */
    Swg03OpenHandler() { object.vt = swg3a::Swg03HandlerVtable; names = 0; }
};

/* the handler's two constant tables */
extern const Swg03NameList kHookNames __asm__("kSwgHandlerHookNames");
extern const Swg03NameList kHookTypes __asm__("kSwgHandlerHookArgTypes");

/* @implements 0x04a648 us SwgMovieCreate
   WHAT IT DOES: opens a SWG movie for a player, in place of the one it had. A renderer, a sound controller and a callback object can be passed in; the player makes, and later frees, the ones that are not.
   HOW: makes the movie's memory, the missing objects and the movie; when the file asks for scripts, a script machine with the handler of the game's own functions; restarts the movie, gives it the textures, and turns the file's two lists of offsets (pictures and texts) into tables of addresses for the player's own callback object.
   WAITS: no
   entry: a0 = player, a1 = SWG file, a2 = textures, a3 = unused, t0 = callback object, t1 = sound controller, t2 = renderer (each may be 0); exit: v0 = 1, or 0 when there is no valid file */
int SwgMovieCreate(swg3a::Swg03Player *self, swg3a::Swg03File *file, int *textures, int unused, swg3a::Swg03CallBack *callBack,
                   swg3a::Swg03Sound *sound, swg3a::Swg03Renderer *renderer) {
    SwgMovieRelease(self);
    if (!file) return 0;
    if (!SwgDataIsValid(file)) return 0;
    swg3a::Swg03Memory *memory = new swg3a::Swg03Memory;
    swg3a::Swg03Renderer *movieRenderer;
    if (renderer) {
        self->ownsRenderer = 0;
        movieRenderer = renderer;
    } else {
        self->ownsRenderer = 1;
        movieRenderer = new (swg3a::Swg03Allocator().allocate(sizeof(swg3a::Swg03Renderer))) swg3a::Swg03Renderer;
        movieRenderer->hook = self->hook;
    }
    swg3a::Swg03Sound *movieSound;
    if (sound) {
        self->ownsSound = 0;
        movieSound = sound;
    } else {
        self->ownsSound = 1;
        movieSound = new (swg3a::Swg03Allocator().allocate(sizeof(swg3a::Swg03Sound))) swg3a::Swg03Sound;
        movieSound->stop = 0;
        movieSound->play = 0;
    }
    swg3a::Swg03CallBack *movieCallBack;
    if (callBack) {
        self->ownsCallBack = 0;
        movieCallBack = callBack;
    } else {
        self->ownsCallBack = 1;
        movieCallBack = new (swg3a::Swg03Allocator().allocate(sizeof(swg3a::Swg03CallBack))) swg3a::Swg03CallBack;
        movieCallBack->hook = 0;
        movieCallBack->state = 0;
        movieCallBack->hook = self->hook;
        movieCallBack->pictures = 0;
        movieCallBack->texts = 0;
        movieCallBack->repeats = 0;
    }
    swg3a::Swg03Movie *movie = new (swg3a::Swg03Alloc(sizeof(swg3a::Swg03Movie))) swg3a::Swg03Movie(memory, file, movieRenderer, movieSound, movieCallBack);
    if (movie->header->flags & 1) MovieSetScriptContext(movie, new swg3a::Swg03Context);
    unsigned context;
    if (movie->context && (context = swg3a::Swg03CastContext(movie->context)) != 0) {
        void *hook = self->hook;
        Swg03OpenHandler *handler = new Swg03OpenHandler;
        ((swg3a::Swg03Context *)context)->handler = (swg3a::Swg03Handler *)handler;
        /* the table of built-in functions: the name and, as many letters as arguments, the types */
        handler->hook = hook;
        Swg03NameList name = kHookNames;
        Swg03NameList types = kHookTypes;
        handler->names = (swg3a::Swg03HookName *)SwgHeapAllocSized(handler, 6 * sizeof(swg3a::Swg03HookName));
        for (int i = 0; i < 5; i++)
            handler->names[i] = swg3a::Swg03HookName(name.text[i], 2, types.text[i] ? strlen(types.text[i]) : 0, i);
        swg3a::Swg03HookName *end = &handler->names[5];
        *end = swg3a::Swg03HookName();
    }
    MovieRestart(movie);
    if (movie->sprites.size() > 0) movie->textures = textures;
    self->movie = movie;
    if (self->ownsCallBack) {
        movieCallBack->state = &self->state;
        movieCallBack->repeats = &self->repeats;
        int pictureCount = file->pictureCount;
        int pictureTable = file->pictureTable;
        if (pictureCount > 0) {
            char **pictures = (char **)SwgHeapAlloc(pictureCount * sizeof(char *));
            movieCallBack->pictures = pictures;
            for (int i = 0; i < pictureCount; i++) pictures[i] = (char *)file + *(int *)((char *)file + (pictureTable + i * 4));
        }
        int textCount = file->textCount;
        int textTable = file->textTable;
        if (textCount > 0) {
            char **texts = (char **)SwgHeapAlloc(textCount * sizeof(char *));
            movieCallBack->texts = texts;
            for (int i = 0; i < textCount; i++) texts[i] = (char *)file + *(int *)((char *)file + (textTable + i * 4));
        }
    }
    return 1;
}

/* @implements 0x04c4c8 us SpriteGroupRotate
   WHAT IT DOES: turns a sprite of the player by an angle about a point given from its first corner.
   HOW: the angle is brought to quarter turns (2 / pi), as the vector unit's sine and cosine take it; each starting corner is turned about the point, then the 64-pixel columns covered are noted; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   WAITS: no
   entry: a0 = player, a1 = sprite, f12, f13 = the point, f14 = angle in radians; exit: none */
void SpriteGroupRotate(swg3a::Swg03Player *self, int index, float cx, float cy, float angle) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        cx = cx + quad->x[0];
        cy = cy + quad->y[0];
        angle = angle * 0.636619747f;
        for (int i = 0; i < 4; i++) {
            quad->vertex[i].x = (quad->x[i] - cx) * VCos(angle) - (quad->y[i] - cy) * VSin(angle) + cx;
            quad->vertex[i].y = (quad->x[i] - cx) * VSin(angle) + (quad->y[i] - cy) * VCos(angle) + cy;
        }
        float edge = quad->vertex[0].x;
        if (quad->vertex[1].x < edge) edge = quad->vertex[1].x;
        if (quad->vertex[2].x < edge) edge = quad->vertex[2].x;
        if (quad->vertex[3].x < edge) edge = quad->vertex[3].x;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = quad->vertex[0].x;
        if (edge < quad->vertex[1].x) edge = quad->vertex[1].x;
        if (edge < quad->vertex[2].x) edge = quad->vertex[2].x;
        if (edge < quad->vertex[3].x) edge = quad->vertex[3].x;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
    }
}

/* @draft 0x04cb48 us SpriteGroupScaleRotate
   WHAT IT DOES: scales a sprite of the player by (sx, sy) and turns it by an angle, both about a point given from its first corner; the point stays where it is.
   HOW: the scaled edges are measured from the point, the four corners made of them are turned with the vector unit's sine and cosine, and the 64-pixel columns covered are noted; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   Remaining difference: 4 of 185 words, all registers equal: retail multiplies and negates left before top. With left first in the source the order is retail's, but f5 and f6 change places (18 words): the height's chain (13 references, 101 instructions) then ranks 965 in local-alloc and left's (14, 109) 963, and the first takes f5. The constant's address does not count, it is moved behind the height's load before the lives are measured.
   Single changes that put left first: three or more instructions within both lives that print nothing (the ranks meet at 937 and left, set first, wins); one reference more to left; one fewer in the height's chain. Left's life cannot get shorter against the height's, as all eight instructions between their ends are in the listing.
   Nearest: the sine and cosine without the memory clobber (as in EventJob.cpp) and the corners read straight from the quad, as the sibling functions do. That keeps every other function exact and adds one such instruction, the copy of the second corner's x: 955 to 954, still 18 words. Four copies (the x read into locals after the corners) give 937 to 937 and the right registers, but two of them stay as moves (748 bytes). So: what makes three copies in the first block that all vanish.
   No change (18): each corner's x as `float x0 = quad->vertex[0].x = ...` or read back right after its store. The four copies are made but global copy
   propagation removes them, since their targets are set once; a copy that lasts needs a target set more than once and used after this block.
   Worse: smallest and largest of four by an inline helper (748), of two (756), the corners as braced vertices (1188, a temporary each). No change (18): the vector unit's number as a one-float struct filled by braces, which emits no clobber, or handed over by address.
   Fresh versions (reused arguments, a turning class, a corner helper, corners read straight from the quad): none below 18 words. Left loses by one instruction, not
   only by three hidden ones: its life is 8 longer than the height's, 7 would do. It is 7 when the first schedule issues top's product after the four loads. The three
   idle cycles before the quad's address take both products (priority 153) and the angle constant's `lui`; its load has 152 and comes too late, wherever the angle is
   turned to quarter turns (first in the block, ahead of the block: 18). A fourth instruction of priority 153 there would settle it.
   A corner's x read into a temporary vanishes only if all its uses come before the first label (the cse after reload forgets at labels): that is the second corner's alone.
   Worse: the sine and cosine not volatile (656 bytes, equal ones merge, 0x04c4c8 and 0x04ce2c lost), number and result in one struct (756, both lost), `if/else` for the first of the four (760).
   Left first, the angle turned at each use or in radian helpers around the sine and cosine: 18, the same words. Also 18: the
   smallest y worked out and not used. Worse: the angle turned in its own argument (68), left and top negated in a second step (21), the point negated first (20), radian
   helpers with width and height ahead of left (20). vanish/index.tsv: nothing but argument copies and the sine's and cosine's loads vanishes in this function and 0x04ce2c.
   WAITS: no
   entry: a0 = player, a1 = sprite, f12, f13 = the point, f14 = angle in radians, f15, f16 = scale; exit: none */
void SpriteGroupScaleRotate(swg3a::Swg03Player *self, int index, float cx, float cy, float angle, float sx, float sy) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        float startX = quad->x[0];
        float startY = quad->y[0];
        float top = -(cy * sy);
        float left = -(cx * sx);
        cx = cx + startX;
        cy = cy + startY;
        float width = quad->x[1] - startX;
        float height = quad->y[2] - startY;
        width *= sx;
        height *= sy;
        float right = width + left;
        float bottom = height + top;
        float turn = angle * 0.636619747f;
        float x0 = left * VCos(turn) - top * VSin(turn) + cx;
        quad->vertex[0].x = x0;
        quad->vertex[0].y = left * VSin(turn) + top * VCos(turn) + cy;
        float x1 = right * VCos(turn) - top * VSin(turn) + cx;
        quad->vertex[1].x = x1;
        quad->vertex[1].y = right * VSin(turn) + top * VCos(turn) + cy;
        float x3 = right * VCos(turn) - bottom * VSin(turn) + cx;
        quad->vertex[3].x = x3;
        quad->vertex[3].y = right * VSin(turn) + bottom * VCos(turn) + cy;
        float x2 = left * VCos(turn) - bottom * VSin(turn) + cx;
        quad->vertex[2].x = x2;
        quad->vertex[2].y = left * VSin(turn) + bottom * VCos(turn) + cy;
        float edge = x0;
        if (x1 < edge) edge = x1;
        if (x2 < edge) edge = x2;
        if (x3 < edge) edge = x3;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = x0;
        if (edge < x1) edge = x1;
        if (edge < x2) edge = x2;
        if (edge < x3) edge = x3;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
    }
}

/* @implements 0x04ce2c us SpriteGroupScaleRotateMove
   WHAT IT DOES: like 0x04cb48, but the sprite is also moved: the point (cx, cy) of it, about which it is scaled and turned, comes to lie at (x + cx, y + cy).
   HOW: the scaled edges are measured from the point, the four corners made of them are turned with the vector unit's sine and cosine, and the 64-pixel columns covered are noted; the smallest and the largest x are taken in one variable; the last column is rounded up with 63.0f.
   WAITS: no
   entry: a0 = player, a1 = sprite, f12, f13 = the point, f14 = angle in radians, f15, f16 = scale, f17, f18 = place; exit: none */
void SpriteGroupScaleRotateMove(swg3a::Swg03Player *self, int index, float cx, float cy, float angle, float sx, float sy, float x, float y) {
    if (self->quadCount >= index) {
        swg3a::Swg03Quad *quad = self->quads;
        quad += index;
        float startX = quad->x[0];
        float startY = quad->y[0];
        float width = quad->x[1] - startX;
        float height = quad->y[2] - startY;
        float left = -(cx * sx);
        float top = -(cy * sy);
        width *= sx;
        height *= sy;
        float right = width + left;
        float bottom = height + top;
        x = x + cx;
        y = y + cy;
        float turn = angle * 0.636619747f;
        float x0 = left * VCos(turn) - top * VSin(turn) + x;
        quad->vertex[0].x = x0;
        quad->vertex[0].y = left * VSin(turn) + top * VCos(turn) + y;
        float x1 = right * VCos(turn) - top * VSin(turn) + x;
        quad->vertex[1].x = x1;
        quad->vertex[1].y = right * VSin(turn) + top * VCos(turn) + y;
        float x3 = right * VCos(turn) - bottom * VSin(turn) + x;
        quad->vertex[3].x = x3;
        quad->vertex[3].y = right * VSin(turn) + bottom * VCos(turn) + y;
        float x2 = left * VCos(turn) - bottom * VSin(turn) + x;
        quad->vertex[2].x = x2;
        quad->vertex[2].y = left * VSin(turn) + bottom * VCos(turn) + y;
        float edge = x0;
        if (x1 < edge) edge = x1;
        if (x2 < edge) edge = x2;
        if (x3 < edge) edge = x3;
        quad->firstColumn = (int)(edge / 64.0f);
        edge = x0;
        if (edge < x1) edge = x1;
        if (edge < x2) edge = x2;
        if (edge < x3) edge = x3;
        quad->lastColumn = (int)((edge + 63.0f) / 64.0f);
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

void SwgStringCopy(void *, void *) throw();
void SwgHeapFreeNoThrow(void *s, void *tag) throw();
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char kSwgStringTerminal[];
struct G2 { int w[4]; ~G2() {} };
struct Str {
    char *p;
    Str() {}
    Str(Str &a) { SwgStringCopy(this, &a); }
    Str(const Str &a) { SwgStringCopy(this, (Str *)&a); }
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
int MovieControllerGetLabelFrame(int, char *) __asm__("_ZN3swg15MovieController13GetLabelFrameEi");

void *memmove(void *, const void *, unsigned);
void *SwgHeapAlloc(int);
void SwgHeapFree(void *);
void WordRangeFill(unsigned *, unsigned *, const unsigned *);
unsigned *WordRangeFillNew(unsigned *, unsigned, const unsigned *);
unsigned *SwgClipRangeFillNew(unsigned *, unsigned, const unsigned *);
struct Vec8 { int pad; unsigned *b, *e, *c; };
inline const unsigned &mx8(const unsigned &a, const unsigned &b) { if (a < b) return b; return a; }
struct It { char *n; It() {} It(const It &o) { n = o.n; } };

/* @implements 0x059000 us ASContextStartDrag
   WHAT IT DOES: pops the argument stack at +328 once, loads the next top as a reference-counted handle, pops it, calls virtual slot 22 on the object and, when it returns nonzero, pops four more entries; then pops once more and releases the handle. */
void ASContextStartDrag(char *s) {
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
int *SwgNameSetInsertNode(int *, char *, char *, char *, void *);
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

/* the string keys of the name set and their order; memcmp is known to write nothing, so the lengths stay in registers */
int Swg10CompareBytes(const void *, const void *, unsigned) throw() __asm__("memcmp") __attribute__((pure));
inline const unsigned &Swg10Min(const unsigned &a, const unsigned &b) { if (b < a) return b; return a; }
struct Swg10TextHead { unsigned length, capacity; int refs; };
struct Swg10Text {
    char *p;
    unsigned length() const { return ((const Swg10TextHead *)p)[-1].length; }
    const char *data() const { return p; }
    int compare(const Swg10Text &o) const {
        unsigned size = length();
        unsigned otherSize = o.length();
        unsigned common = Swg10Min(size, otherSize);
        int r = Swg10CompareBytes(data(), o.data(), common);
        if (!r) r = size - otherSize;
        return r;
    }
};
inline bool operator<(const Swg10Text &a, const Swg10Text &b) { return a.compare(b) < 0; }
struct Swg10TextOrder { bool operator()(const Swg10Text &a, const Swg10Text &b) const { return a < b; } };
struct Swg10TextNode { int color; Swg10TextNode *parent, *left, *right; Swg10Text value; };
struct Swg10TextTree { int alloc; Swg10TextNode *header; int count; };
struct Swg10TextIter { Swg10TextNode *node; int pad[3]; };

/* @implements 0x05e540 us SwgNameSetInsertUnique
   WHAT IT DOES: unique insert into the machine's set of names: walks down the tree by string compare, looks at the predecessor for an equal name, and either inserts through SwgNameSetInsertNode (new node, 1) or gives the node already there (node, 0).
   HOW: the library's insert_unique with the node insert written at both of its call sites, as RbTreeInsertUnique; the order is basic_string::compare: memcmp over the shorter length (std::min by reference puts both lengths on the stack), then the difference of the lengths.
   WAITS: no
   entry: a0 = result pair, a1 = tree, a2 = string; exit: v0 = a0 */
InsRes8 *SwgNameSetInsertUnique(InsRes8 *out, char *t, Sp8 *key) {
    Swg10TextTree *tree = (Swg10TextTree *)t;
    const Swg10Text &text = *(const Swg10Text *)key;
    Swg10TextNode *x;
    Swg10TextNode *y = tree->header;
    x = y->parent;
    bool comp = true;
    while (x) {
        y = x;
        comp = Swg10TextOrder()(text, x->value);
        x = comp ? x->left : x->right;
    }
    Swg10TextIter j;
    Swg10TextIter first;
    Swg10TextIter r;
    j.node = y;
    if (comp) {
        first.node = tree->header->left;
        if (j.node == first.node) {
            SwgNameSetInsertNode((int *)&r, t, (char *)x, (char *)y, key);
            out->ok = 1;
            out->it = (char *)r.node;
            return out;
        }
        RbTreeIteratorDecrement(&j);
    }
    if (Swg10TextOrder()(j.node->value, text)) {
        SwgNameSetInsertNode((int *)&r, t, (char *)x, (char *)y, key);
        out->ok = 1;
        out->it = (char *)r.node;
        return out;
    }
    out->ok = 0;
    out->it = (char *)j.node;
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
void MovieCommandRangeDestroy(void *, void *, void *);
void MovieCommandListClear(void *);
void ItemSelectorRangeDestroy(void *, void *, int);
struct Lm { int pad; char *hd; ~Lm() { MovieCommandListClear(this); SwgHeapFree(hd); } };
struct Vb { int pad; char *b, *e, *c; ~Vb() { ItemSelectorRangeDestroy(b, e, 0); if (b) SwgHeapFree(b); } };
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
        MovieCommandRangeDestroy(out, &x, this);
        MovieCommandListClear(s0);
    }
};

void SwgMemoryClearCommands(void *);
struct Obj9b : Base9 {
    int w[2];
    Vc c;
    Vb b;
    Lm a;
    static void operator delete(void *p) { SwgHeapFree(p); }
    ~Obj9b() {
        vt = SwgMemoryVtable;
        SwgMemoryClearCommands(this);
    }
};

/* @implements 0x058a44 us ASContextGotoFrame2
   HOW: the free of the string cannot throw, which gives the likely branch on the unwinding path.
   WHAT IT DOES: pops the top argument as a handle; asks the object at the next entry of the list at +344 (virtual slot 9) for a value, then if the handle's type (slot 6) is 7 and the value is nonzero, fetches its name string (slot 21), terminates it and passes it to MovieControllerGetLabelFrame, otherwise returns slot 23 of the handle minus one; returns -1 for the null value case. */
int ASContextGotoFrame2(char *s) {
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
            str.p[*(int *)(str.p - 12)] = kSwgStringTerminal[0];
            res = MovieControllerGetLabelFrame(obj, str.p);
        }
    } else {
        res = ((int (*)(void *))vf8(a.p, 23))(a.p) - 1;
    }
    return res;
}

/* @implements 0x05f774 us SwgClipVectorFillInsert
   WHAT IT DOES: inserts n copies of a word at a place in a vector of words, moving the tail up inside the spare capacity or else moving everything to a new block of twice the size (or more when n asks for it).
   HOW: the library's _M_fill_insert, as HandleVectorFillInsert. Words are moved as blocks (memmove), which cannot throw, so the try block leaves no code.
   WAITS: no
   entry: a0 = vector, a1 = place, a2 = n, a3 = value; exit: none */
void SwgClipVectorFillInsert(swgV::swg11Vector<int> *v, swgV::swg11Iter<int> pos, unsigned n, const int &x) {
    using namespace swgV;
    if (n != 0) {
        if ((unsigned)(v->cap - v->last) >= n) {
            int copy = x;
            const unsigned after = v->end().base() - pos.base();
            swg11Iter<int> oldLast(v->last);
            if (after > n) {
                swg11CopyWordsPtr(v->last - n, v->last, v->last);
                v->last += n;
                swg11CopyWordsBack(pos, oldLast - n, oldLast);
                swg11FillWords(pos, pos + n, copy);
            } else {
                swg11FillNewWordsPtr(v->last, n - after, copy);
                v->last += n - after;
                swg11CopyWordsPtr(pos.base(), oldLast.base(), v->last);
                v->last += after;
                swg11FillWords(pos, oldLast, copy);
            }
        } else {
            const unsigned oldSize = v->size();
            const unsigned size = oldSize + swgE::swg12Max(oldSize, n);
            swg11Iter<int> newFirst(v->allocate(size));
            swg11Iter<int> newLast(newFirst);
            try {
                newLast = swg11CopyWords(v->begin(), pos, newFirst);
                newLast = swg11FillNewWords(newLast, n, x);
                newLast = swg11CopyWords(pos, v->end(), newLast);
            } catch (...) {
                v->deallocate(newFirst.base());
                throw;
            }
            v->deallocate(v->first);
            v->first = newFirst.base();
            v->last = newLast.base();
            v->cap = newFirst.base() + size;
        }
    }
}

/* the owner of the player's movies: two vectors and the list of the movies in use. Each container is the library's:
   an allocator base under it, and its block given back by a small function of its own */
struct swg08Allocator { ~swg08Allocator() {} };
struct swg08VectorAllocator { int alloc; ~swg08VectorAllocator() {} };
struct swg08ListAllocator { int alloc; ~swg08ListAllocator() {} };
struct swg08Link { swg08Link *next, *prev; };
struct swg08Iter {
    swg08Link *node;
    swg08Iter(swg08Link *n) : node(n) {}
    swg08Iter(const swg08Iter &o) : node(o.node) {}
};
struct swg08Movies : swg08ListAllocator {
    swg08Link *head;
    swg08Iter begin() { return swg08Iter(head->next); }
    swg08Iter end() { return swg08Iter(head); }
    void clear() __asm__("MovieCommandListClear");
    void putNode(swg08Link *p) { SwgHeapFree(p); }
    ~swg08Movies() { clear(); putNode(head); }
};
struct swg08Block { char data[4]; };
void swg08DestroyBlocks(swg08Block *first, swg08Block *last, int) throw() __asm__("ItemSelectorRangeDestroy");
struct swg08BlocksBase : swg08VectorAllocator {
    swg08Block *first, *last, *cap;
    static void release(swg08Block *p) { if (p) SwgHeapFree(p); }
    ~swg08BlocksBase() { release(first); }
};
struct swg08Blocks : swg08BlocksBase {
    static void destroy(swg08Block *from, swg08Block *to) { swg08DestroyBlocks(from, to, 0); }
    ~swg08Blocks() { destroy(first, last); }
};
struct swg08Element { virtual void destroy(); int w[10]; };                 /* 44 bytes */
struct swg08ElementsBase : swg08VectorAllocator {
    swg08Element *first, *last, *cap;
    void release(swg08Element *p, unsigned n) { if (p) { swg08Allocator g; SwgHeapFree(p); } }
    ~swg08ElementsBase() { release(first, cap - first); }
};
struct swg08Elements : swg08ElementsBase { ~swg08Elements() { for (swg08Element *p = first, *e = last; p != e; ++p) p->destroy(); } };
struct swg08MemoryBase { void *vt; ~swg08MemoryBase() { vt = SwgMemoryBaseVtable; } };
struct swg08Memory;
void swg08ReleaseEach(swg08Iter first, swg08Iter last, swg08Memory *owner) __asm__("MovieCommandRangeDestroy");
struct swg08Memory : swg08MemoryBase {
    int w4, w8;
    swg08Elements elements;     /* +12 */
    swg08Blocks blocks;         /* +28 */
    swg08Movies movies;         /* +44 */
    void releaseMovies() { swg08ReleaseEach(movies.begin(), movies.end(), this); movies.clear(); }
    ~swg08Memory() { vt = SwgMemoryVtable; releaseMovies(); }
};

/* @implements 0x059890 us _ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED1Ev
   WHAT IT DOES: the destructor of the player's memory object: releases every movie still in use, then the members and the base.
   HOW: MovieCommandRangeDestroy runs over the movie list with the object as receiver, MovieCommandListClear empties the list; then the member destructors in reverse order: the list and its head node, the vector at +28, the vector of 44-byte objects at +12 (virtual destructor of each); each vector is a base that frees the block under a class that destroys the elements.
   WAITS: no
   entry: a0 = object; exit: none */
void SwgMemory_dtor(Obj9 *o) __asm__("_ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED1Ev");
void SwgMemory_dtor(Obj9 *o) {
    ((swg08Memory *)o)->~swg08Memory();
}

/* the same object, its movies released by the function SwgMemoryClearCommands */
struct swg08MemoryD : swg08MemoryBase {
    int w4, w8;
    swg08Elements elements;     /* +12 */
    swg08Blocks blocks;         /* +28 */
    swg08Movies movies;         /* +44 */
    void releaseMovies() __asm__("SwgMemoryClearCommands");
    ~swg08MemoryD() { vt = SwgMemoryVtable; releaseMovies(); }
};

/* @implements 0x059a8c us _ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED0Ev
   WHAT IT DOES: the deleting destructor of the player's memory object: what SwgMemory_dtor does, then the object's own block is freed.
   HOW: the movies are released by the function SwgMemoryClearCommands instead of its inlined body; the members and the base go as in SwgMemory_dtor.
   WAITS: no
   entry: a0 = object; exit: none */
void SwgMemory_deleting_dtor(Obj9b *o) __asm__("_ZN3swg6MemoryIN3stx11lwallocatorIcLi0EEEED0Ev");
void SwgMemory_deleting_dtor(Obj9b *o) {
    ((swg08MemoryD *)o)->~swg08MemoryD();
    {
        swg08Allocator g;
        SwgHeapFree(o);
    }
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
int GetMovieNameId(int, int); int MovieFindName(int, int, void *) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void SwgStringFromChars(void *, void *, void *); void SwgNameSetInsertUnique(void *, void *, void *);
void HandleListErase(void *, void *, void *); int ASMemberKeyEqual(void *, void *);
unsigned sceKernelCpuSuspendIntr(void); void sceKernelCpuResumeIntr(unsigned);
extern int kASClipPropertyNames[];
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

void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast"); void *MovieControllerRelease(void *, int) __asm__("_ZN3swg15MovieController7ReleaseEb");
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE"); extern char ASMovieClipTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE9MovieClipE");

void ASHookMapFind(void *, void *, void *);
struct Ia { char *n; int pad[3]; };
struct Ib { char *n; int pad[7]; };
void ASContextFindVariable(void *, void *, void *);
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
void HandleListClear(void *);
struct Rz {
  int *p; int *c; int pad[6];
  Rz() { p = 0; c = 0; }
  ~Rz() { SwgHandleReset(this); }
  Rz &operator=(const Rz &o) {
    if (this != &o) { SwgHandleReset(this); c = o.c; p = o.p; if (c) ++*c; }
    return *this;
  }
};
/* @implements 0x04f248 us ASPropertyHandlerGetProperty
   WHAT IT DOES: reads a member of an object with built-in methods: an own member first (slot 13); else, when the name is a built-in property, remembers who asks, with no arguments, and lets the object answer it (slot 43, how = 0). A name that is unknown or a method gives an empty handle.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = caller, a3 = key; exit: v0 = a0 */
swgB::swg04Handle ASPropertyHandlerGetProperty(swgB::swg04Hooked *self, swgB::swg04Variable *caller, const swgB::swg04Key &key) {
    swgB::swg04Handle own = self->getMember(key);
    if (own.get()) return own;
    swgB::swg04HookIter i = self->hooks.find(key);
    if (!(i == self->hooks.end() || i->hook->isCall())) {
        self->caller = caller;
        self->count = 0;
        return self->invoke(0, i->hook);
    }
    return swgB::swg04Handle(0);
}

/* @implements 0x050cc4 us ASContextEndActions
   WHAT IT DOES: resets the object: replaces the counted handle at +272 with an empty one, clears the container at +328 (HandleListClear), empties the four handles at +296 + 8*i, clears the container at +340 and empties the handle at +288. */
void ASContextEndActions(char *self) {
  { Rz t; *(Rz *)(self + 272) = t; }
  HandleListClear(self + 328);
  for (int i = 0; i < 4; i++) { Rz t; *(Rz *)(self + 296 + i * 8) = t; }
  HandleListClear(self + 340);
  { Rz t; *(Rz *)(self + 288) = t; }
}
void ASHookMapEraseSubtree(void *, void *); void ASSObject_base_dtor(void *);
extern char ASPropertyHandlerVtable[]; extern char AnCASContextSWGHandlerVtable[];
/* @implements 0x04ef20 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD1Ev
   WHAT IT DOES: destructor of a tree container with an owned buffer at +56: sets the derived vtable, frees the buffer (pointer minus its 4-byte header) if present, then runs the tree container destructor (empty the tree at +24, free its header node, base destructor). */
void AnCASContextSWGHandler_dtor(swgB::swg04SwgHandler *o) __asm__("_ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD1Ev");
void AnCASContextSWGHandler_dtor(swgB::swg04SwgHandler *o) { o->~swg04SwgHandler(); }
/* @implements 0x04f070 us _ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD0Ev
   WHAT IT DOES: deleting destructor of the handler of the game's own functions: as the destructor before it, then frees the object, whose block starts at the size word 4 bytes before it.
   WAITS: no
   entry: a0 = handler; exit: none */
void AnCASContextSWGHandler_deleting_dtor(swgB::swg04SwgHandler *o) __asm__("_ZN2An10CASContextIN3stx11lwallocatorIcLi0EEEE10SWGHandlerD0Ev");
void AnCASContextSWGHandler_deleting_dtor(swgB::swg04SwgHandler *o) {
    o->~swg04SwgHandler();
    swgB::swg04FreeSized(o);
}
int ASContextNewInternal(void *, void *, void *, void *);
struct Hq { Vo *p; int *c; Hq(const Hd7 &o) { c = o.c; p = o.p; if (c) ++*c; } ~Hq() { SwgHandleReset(this); } };
struct Rq { int *p; int *c; int pad[6]; Rq() { p = 0; c = 0; } ~Rq() { SwgHandleReset(this); } };
/* @implements 0x055a98 us ASContextNewObject
   WHAT IT DOES: takes the counted handle two links down the chain at +328, builds the +328 output buffer with HandleListErase, then calls ASContextNewInternal with this object, the argument, a counted copy of the handle and an empty handle, returning its result. The link is read as an int so it aliases the spill to buf[0] and stays after it. */
int ASContextNewObject(char *self, void *arg) {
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
  return ASContextNewInternal(self, arg, &cp, &e);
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
void GuColor(unsigned);
void GuDrawArray(int, int, int, int, void *);
extern float kSwgQuadColourScale;
static inline unsigned cvp(float f) { return (unsigned)(f * kSwgQuadColourScale); }
void SwgSetBlendMode(void *, int);
void SwgSendTexture(void *, void *);
void SwgEndGlyphRun(void *);
int LayOutMessage(void *, int, int, int);
void SwgDrawGlyph(float, float, float, float, void *, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
#define MAX(a, b) ((a) > (b) ? (a) : (b))
void *memcpy(void *, const void *, unsigned);
void *FindTextureInfo(int);
int WriteDiscMask(int, void *);
int EndDiscMask(int, void *);
int WriteClutRamp(int, int, void *, int);
extern int g_swgQuadPrimCommand, g_swgQuadVertexTypeCommand;
extern float kSwgTextFadingMax;
extern float kSwgTextScaledFadingMax;
extern float kSwgQuadListColumnScale, kSwgRenderer2ColumnRoundUp, kSwgQuadListVertexZ, kSwgQuadListColourScale;
static inline unsigned cvq(float f) { return (unsigned)(f * kSwgQuadListColourScale); }
extern char kSwgNotSwgFileText[]; /* "NotSWGFILE" */
extern char ASContextBase_typeinfo[], ASContext_typeinfo[];
extern int SwgMemoryVtable, AnCSwgRenderer2Vtable, AnCSwgSoundControllerVtable, AnCSwgCallBackVtable, AnCASContextVtable, ASSObjectVtable, ASPropertyHandlerVtable, AnCASContextSWGHandlerVtable, g_swgTextDrawer;
int puts(const char *);
void *SwgHeapAlloc(unsigned);
void SwgMovieRelease(void *);
int SwgDataIsValid(void *);
void MovieCommandListConstruct(void *, void *);
void Movie_ctor(void *, void *, void *, void *, void *, void *, void *, int, int);
void MovieRestart(void *) __asm__("_ZN3swg5Movie7RestartEv");
void MovieSetScriptContext(void *, void *) __asm__("_ZN3swg5Movie16SetScriptContextEi");
void ASContextConstruct(void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void ASHookMapConstruct(void *, void *, void *);
void AnCASContextSWGHandlerSetup(void *, int);


/* @implements 0x04b9c4 us MovieLoad
   WHAT IT DOES: opens a SWG movie whose sprites the player draws itself, in place of the one it had. The renderer it makes only collects the movie's quads; the texture numbers passed in are looked up in place.
   HOW: makes the movie's memory, the renderer, sound controller, callback object and the movie; when the file asks for scripts, a script machine with the handler of the game's own functions; restarts the movie, then turns each sprite's texture number into the texture.
   WAITS: no
   entry: a0 = player, a1 = SWG file, a2 = texture numbers, a3, t0 = two words kept in the player; exit: v0 = 1, or 0 when there is no valid file ("NotSWGFILE" is printed for a bad one) */
int MovieLoad(swg3a::Swg03Player *self, void *file, int *textures, int a3, int a4) {
    SwgMovieRelease(self);
    if (!file) return 0;
    if (!SwgDataIsValid(file)) {
        puts(kSwgNotSwgFileText);
        return 0;
    }
    swg3a::Swg03Memory *memory = new swg3a::Swg03Memory;
    self->ownsRenderer = 1;
    swg3a::Swg03Renderer2 *renderer = new (swg3a::Swg03Allocator().allocate(sizeof(swg3a::Swg03Renderer2))) swg3a::Swg03Renderer2;
    self->ownsSound = 1;
    swg3a::Swg03Sound *sound = new (swg3a::Swg03Allocator().allocate(sizeof(swg3a::Swg03Sound))) swg3a::Swg03Sound;
    sound->stop = 0;
    sound->play = 0;
    self->ownsCallBack = 1;
    swg3a::Swg03CallBack *callBack = new (swg3a::Swg03Allocator().allocate(sizeof(swg3a::Swg03CallBack))) swg3a::Swg03CallBack;
    callBack->hook = 0;
    callBack->state = 0;
    callBack->hook = self->hook;
    callBack->pictures = 0;
    callBack->texts = 0;
    callBack->repeats = 0;
    swg3a::Swg03Movie *movie = new (swg3a::Swg03Alloc(sizeof(swg3a::Swg03Movie))) swg3a::Swg03Movie(memory, file, renderer, sound, callBack);
    if (movie->header->flags & 1) MovieSetScriptContext(movie, new swg3a::Swg03Context);
    unsigned context;
    if (movie->context && (context = swg3a::Swg03CastContext(movie->context)) != 0) {
        void *hook = self->hook;
        swg3a::Swg03Handler *handler = new swg3a::Swg03Handler;
        ((swg3a::Swg03Context *)context)->handler = handler;
        AnCASContextSWGHandlerSetup(handler, (int)hook);
    }
    MovieRestart(movie);
    if (movie->sprites.size() > 0) {
        for (int i = 0; i < movie->sprites.size(); i++) textures[i] = (int)FindTextureInfo(textures[i]);
        movie->textures = textures;
    }
    self->movie = movie;
    self->w40 = a3;
    self->w52 = a4;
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
void ASContextFindVariable(void *, void *, void *);
void HandleListErase(void *, void *, void *);
void *SwgHeapAlloc(unsigned);
void SwgHeapFree(void *);
void SwgHeapFreeNoThrow(void *s, void *tag);
void SwgStringCopy(void *, void *);
void SwgStringFromChars(void *, void *, void *);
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
        SwgStringCopy(&s, a);
    }
};

void SwgStringLeakHard(void *);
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
        if (*(int *)(a.p - 4) < 0) SwgStringLeakHard((void *)&a);
        Q9(this, 0) = (int)ASIntegerVtable; Q9(this, 4) = 0;
        *((char *)this + 8) = a.p[0];
    }
};

struct K16 { int a, b, c, d; };
void MovieControllerLoadMovie(void *, void *) __asm__("_ZN3swg15MovieController9LoadMovieEi");
extern char kSwgStringTerminal[];
struct Vp {
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual int s6(); virtual void s7(); virtual void s8(); virtual void *s9();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual K16 s20(void *); virtual Str s21();
};

/* the operand stack as this function needs it: counted handles in a circular list */
struct swg08Allocator { ~swg08Allocator() {} };
struct swg08Text {
    char *p;
    swg08Text(const swg08Text &o);
    unsigned length() const { return *(unsigned *)(p - 12); }
    const char *c_str() const { p[length()] = kSwgStringTerminal[0]; return p; }
    ~swg08Text() {
        swg08Allocator g;
        char *s0 = p;
        char *s2 = s0 - 12;
        unsigned intr = sceKernelCpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        sceKernelCpuResumeIntr(intr);
        if (s1 <= 0) SwgHeapFreeNoThrow(s2, &g);
    }
};
struct swg08Key { int owner, id, set, name; swg08Key(const swg08Key &o); };
struct swg08Value {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual int kind();                         /* 6 */
    virtual void v7(); virtual void v8();
    virtual void *clip();                       /* 9 */
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual swg08Key toKey(void *vm);           /* 20 */
    virtual swg08Text toString();               /* 21 */
};
struct swg08Handle {
    swg08Value *object;
    int *refs;
    swg08Handle(const swg08Handle &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    ~swg08Handle() { SwgHandleReset(this); }
    swg08Value *operator->() const { return object; }
};
struct swg08Link { swg08Link *next, *prev; };
struct swg08Node : swg08Link { swg08Handle value; };
struct swg08Iter {
    swg08Link *node;
    swg08Iter(swg08Link *n) : node(n) {}
    swg08Iter(const swg08Iter &o) : node(o.node) {}
    swg08Iter &operator--() { node = node->prev; return *this; }
    swg08Handle &operator*() const { return ((swg08Node *)node)->value; }
};
struct swg08List {
    int alloc;
    swg08Link *head;
    swg08Iter erase(swg08Iter pos) __asm__("HandleListErase");
    swg08Iter end() { return swg08Iter(head); }
    swg08Handle &back() { swg08Iter tmp = end(); --tmp; return *tmp; }
    void pop_back() { swg08Iter tmp = end(); erase(--tmp); }
};
swg08Handle swg08Lookup(void *vm, const swg08Key &key) __asm__("ASContextFindVariable");
void swg08LoadMovie(void *clip, const char *address) __asm__("_ZN3swg15MovieController9LoadMovieEi");

/* @implements 0x058d94 us ASContextGetURL2
   WHAT IT DOES: the "get URL" action with a target: pops the target and the address and has the target's clip load the movie at that address; the target is a clip value or the name of a variable that holds one.
   HOW: a value of kind 10 is a clip and gives it at once (slot 9), any other is turned into a member key (slot 20) and looked up with ASContextFindVariable; no clip, no load.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextGetURL2(char *s) {
    swg08List &stack = *(swg08List *)(s + 328);
    swg08Handle target = stack.back(); stack.pop_back();
    swg08Handle address = stack.back(); stack.pop_back();
    void *clip;
    if (target->kind() == 10) clip = target->clip();
    else clip = swg08Lookup(s, target->toKey(s))->clip();
    if (clip) swg08LoadMovie(clip, address->toString().c_str());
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
extern char kASNameX[]; /* "_x" */
extern char kASNameY[]; /* "_y" */
extern char kASNameXscale[]; /* "_xscale" */
extern char kASNameYscale[]; /* "_yscale" */
extern char kASNameCurrentframe[]; /* "_currentframe" */
extern char kASNameTotalframes[]; /* "_totalframes" */
extern char kASNameAlpha[]; /* "_alpha" */
extern char kASNameVisible[]; /* "_visible" */
extern char kASNameRotation[]; /* "_rotation" */
extern char kASNameTarget[]; /* "_target" */
extern char kASNameFramesloaded[]; /* "_framesloaded" */
extern char kASNameName[]; /* "_name" */
extern char kASNameParent[]; /* "_parent" */
extern char kASNameOnKeyDown[]; /* "onKeyDown" */
extern char kASNameOnKeyUp[]; /* "onKeyUp" */
extern char kASNameStop[]; /* "stop" */
extern char kASNameAttachMovie[]; /* "attachMovie" */
extern char kASNameDuplicateMovieClip[]; /* "duplicateMovieClip" */
extern char kASNameGetBytesTotal[]; /* "getBytesTotal" */
extern char kASNameGetBytesLoaded[]; /* "getBytesLoaded" */
extern char kASNameGotoAndPlay[]; /* "gotoAndPlay" */
extern char kASNameGlobalToLocal[]; /* "globalToLocal" */
extern char kASNameLoadMovie[]; /* "loadMovie" */
extern char kASNameGotoAndStop[]; /* "gotoAndStop" */
extern char kASNameLocalToGlobal[]; /* "localToGlobal" */
extern char kASNameNextFrame[]; /* "nextFrame" */
extern char kASNamePlay[]; /* "play" */
extern char kASNamePrevFrame[]; /* "prevFrame" */
extern char kASNameRemoveMovieClip[]; /* "removeMovieClip" */
extern char kASNameSwapDepths[]; /* "swapDepths" */
extern char kASNameXmouse[]; /* "_xmouse" */
extern char kASNameYmouse[]; /* "_ymouse" */
extern char kASNameOnLoad[]; /* "onLoad" */
extern char kASNameOnUnload[]; /* "onUnload" */
extern char kASNameOnEnterFrame[]; /* "onEnterFrame" */
/* @implements 0x065f60 us ASMovieClipHandlerGetHooks
   WHAT IT DOES: returns the table of built-in members of a movie clip (35 and an end mark), filling it on the first call.
   HOW: slot 41 of ASMovieClipHandlerVtable: a static table in the function, each entry set by an inline constructor behind the table's guard byte.
   WAITS: no
   entry: none; exit: v0 = the table */
const swgE::swg12Hook *ASMovieClipHandlerGetHooks(void) {
    using namespace swgE;
    static swg12Hook hooks[] __asm__("g_asMovieClipHooks") = {
        swg12Hook(kASNameAlpha, 1, 1, 0), /* _alpha */
        swg12Hook(kASNameCurrentframe, 0, 0, 1), /* _currentframe */
        swg12Hook(kASNameAttachMovie, 2, -4, 2), /* attachMovie */
        swg12Hook(kASNameDuplicateMovieClip, 2, 2, 3), /* duplicateMovieClip */
        swg12Hook(kASNameFramesloaded, 0, 0, 4), /* _framesloaded */
        swg12Hook(kASNameGetBytesLoaded, 0, 0, 5), /* getBytesLoaded */
        swg12Hook(kASNameGetBytesTotal, 0, 0, 6), /* getBytesTotal */
        swg12Hook(kASNameGlobalToLocal, 2, 1, 7), /* globalToLocal */
        swg12Hook(kASNameGotoAndPlay, 2, 1, 8), /* gotoAndPlay */
        swg12Hook(kASNameGotoAndStop, 2, 1, 9), /* gotoAndStop */
        swg12Hook(kASNameLoadMovie, 2, 1, 10), /* loadMovie */
        swg12Hook(kASNameLocalToGlobal, 2, 1, 11), /* localToGlobal */
        swg12Hook(kASNameName, 0, 0, 12), /* _name */
        swg12Hook(kASNameNextFrame, 2, 0, 13), /* nextFrame */
        swg12Hook(kASNameParent, 0, 0, 14), /* _parent */
        swg12Hook(kASNamePlay, 2, 0, 15), /* play */
        swg12Hook(kASNamePrevFrame, 2, 0, 16), /* prevFrame */
        swg12Hook(kASNameRemoveMovieClip, 2, 0, 17), /* removeMovieClip */
        swg12Hook(kASNameRotation, 1, 1, 18), /* _rotation */
        swg12Hook(kASNameStop, 2, 0, 19), /* stop */
        swg12Hook(kASNameSwapDepths, 2, 1, 20), /* swapDepths */
        swg12Hook(kASNameTarget, 0, 0, 21), /* _target */
        swg12Hook(kASNameTotalframes, 0, 0, 22), /* _totalframes */
        swg12Hook(kASNameVisible, 1, 1, 23), /* _visible */
        swg12Hook(kASNameX, 1, 1, 24), /* _x */
        swg12Hook(kASNameXmouse, 0, 0, 25), /* _xmouse */
        swg12Hook(kASNameXscale, 1, 1, 26), /* _xscale */
        swg12Hook(kASNameY, 1, 1, 27), /* _y */
        swg12Hook(kASNameYmouse, 0, 0, 28), /* _ymouse */
        swg12Hook(kASNameYscale, 1, 1, 29), /* _yscale */
        swg12Hook(kASNameOnLoad, 1, 1, 30), /* onLoad */
        swg12Hook(kASNameOnUnload, 1, 1, 31), /* onUnload */
        swg12Hook(kASNameOnEnterFrame, 1, 1, 32), /* onEnterFrame */
        swg12Hook(kASNameOnKeyDown, 1, 1, 33), /* onKeyDown */
        swg12Hook(kASNameOnKeyUp, 1, 1, 34), /* onKeyUp */
        swg12Hook(0, 1, 0, 0),
    };
    return hooks;
}

/* ---- vector of 56-byte nodes (each holding a vector of 36-byte records) ---- */
void *SwgHeapAlloc(unsigned); void SwgHeapFree(void *);
void *SelectorRangeCopyNewIter(void *, void *, void *, int);
struct In9 { int w; char *b, *e, *c; In9() {} In9(const In9 &o) : w(o.w), b(o.b), e(o.e), c(o.c) {} In9 &operator=(const In9 &o) { c = o.c; b = o.b; e = o.e; w = o.w; return *this; } ~In9() { for (char *p = b; p != e; p += 36) { } } };
struct Nd9 { int f0, f1; In9 v; int g[8]; static void *operator new(unsigned, void *p) throw() { return p; } };
struct Vc9 { int al; Nd9 *b, *e, *c; };
/* @implements 0x060f8c us SelectorVectorInsertAux
   WHAT IT DOES: vector<ItemSelector>::_M_insert_aux: inserts a copy of the 56-byte selector *x before pos.
   HOW: the library body, as HandleVectorInsertAux: with room for one more the last selector is copy-constructed one up, the ones from pos move up (copy_backward, whose unused result keeps its frame slot) and a copy of the value is assigned; a full vector gets a block of twice the size (1 when empty), filled by SelectorRangeCopyNewIter. A selector is copied member by member, its item range through that range's own copy functions; its destructor only walks the items. The old block is destroyed through the vector's iterators and freed.
   WAITS: no
   entry: a0 = vector, a1 = position, a2 = value; exit: none */
swgV::swg11Iter<swgV::swg11Selector> swg11CopyNewSelectors(swgV::swg11Iter<swgV::swg11Selector> from, swgV::swg11Iter<swgV::swg11Selector> to, swgV::swg11Iter<swgV::swg11Selector> out, int) __asm__("SelectorRangeCopyNewIter");
void SelectorVectorInsertAux(swgV::swg11Vector<swgV::swg11Selector> *v, swgV::swg11Iter<swgV::swg11Selector> pos, const swgV::swg11Selector &x) {
    using namespace swgV;
    if (v->last != v->cap) {
        swg11Construct(v->last, *(v->last - 1));
        ++v->last;
        swgV::swg11Selector copy = x;
        swg11CopyBack(pos, swg11Iter<swgV::swg11Selector>(v->last - 2), swg11Iter<swgV::swg11Selector>(v->last - 1));
        try { *pos = copy; } catch (...) { throw; }
    } else {
        const unsigned oldSize = v->size();
        const unsigned size = oldSize != 0 ? 2 * oldSize : 1;
        swg11Iter<swgV::swg11Selector> newFirst(v->allocate(size));
        swg11Iter<swgV::swg11Selector> newLast(newFirst);
        try {
            newLast = swg11CopyNewSelectors(v->begin(), pos, newFirst, swg11NotTrivial);
            swg11Construct(newLast.base(), x);
            ++newLast;
            newLast = swg11CopyNewSelectors(pos, v->end(), newLast, swg11NotTrivial);
        } catch (...) {
            swg11Destroy(newFirst, newLast);
            v->deallocate(newFirst.base());
            throw;
        }
        swg11Destroy(v->begin(), v->end());
        v->deallocate(v->first);
        v->first = newFirst.base();
        v->last = newLast.base();
        v->cap = newFirst.base() + size;
    }
}
extern char kASNameAbs[]; /* "abs" */
extern char kASNameAcos[]; /* "acos" */
extern char kASNameAsin[]; /* "asin" */
extern char kASNameAtan[]; /* "atan" */
extern char kASNameAtan2[]; /* "atan2" */
extern char kASNameCeil[]; /* "ceil" */
extern char kASNameCos[]; /* "cos" */
extern char kASNameE[];
extern char kASNameExp[]; /* "exp" */
extern char kASNameFloor[]; /* "floor" */
extern char kASNameLog[]; /* "log" */
extern char kASNameLOG2E[]; /* "LOG2E" */
extern char kASNameLOG10E[]; /* "LOG10E" */
extern char kASNameLN2[]; /* "LN2" */
extern char kASNameLN10[]; /* "LN10" */
extern char kASNameMax[]; /* "max" */
extern char kASNameMin[]; /* "min" */
extern char kASNamePI[]; /* "PI" */
extern char kASNamePow[]; /* "pow" */
extern char kASNameRandom[]; /* "random" */
extern char kASNameRound[]; /* "round" */
extern char kASNameSin[]; /* "sin" */
extern char kASNameSqrt[]; /* "sqrt" */
extern char kASNameSQRT1_2[]; /* "SQRT1_2" */
extern char kASNameSQRT2[]; /* "SQRT2" */
extern char kASNameTan[]; /* "tan" */
/* @implements 0x0668f4 us ASMathHandlerGetHooks
   WHAT IT DOES: returns the table of built-in members of the Math object (26 and an end mark), filling it on the first call.
   HOW: slot 41 of ASMathHandlerVtable: a static table in the function, each entry set by an inline constructor behind the table's guard byte.
   WAITS: no
   entry: none; exit: v0 = the table */
const swgE::swg12Hook *ASMathHandlerGetHooks(void) {
    using namespace swgE;
    static swg12Hook hooks[] __asm__("g_asMathHooks") = {
        swg12Hook(kASNameAbs, 2, 1, 0), /* abs */
        swg12Hook(kASNameAcos, 2, 1, 1), /* acos */
        swg12Hook(kASNameAsin, 2, 1, 2), /* asin */
        swg12Hook(kASNameAtan, 2, 1, 3), /* atan */
        swg12Hook(kASNameAtan2, 2, 2, 4), /* atan2 */
        swg12Hook(kASNameCeil, 2, 1, 5), /* ceil */
        swg12Hook(kASNameCos, 2, 1, 6), /* cos */
        swg12Hook(kASNameE, 0, 0, 7), /* E */
        swg12Hook(kASNameExp, 2, 1, 8), /* exp */
        swg12Hook(kASNameFloor, 2, 1, 9), /* floor */
        swg12Hook(kASNameLog, 2, 1, 10), /* log */
        swg12Hook(kASNameLOG2E, 0, 0, 11), /* LOG2E */
        swg12Hook(kASNameLOG10E, 0, 0, 12), /* LOG10E */
        swg12Hook(kASNameLN2, 0, 0, 13), /* LN2 */
        swg12Hook(kASNameLN10, 0, 0, 14), /* LN10 */
        swg12Hook(kASNameMax, 2, 2, 15), /* max */
        swg12Hook(kASNameMin, 2, 2, 16), /* min */
        swg12Hook(kASNamePI, 0, 0, 17), /* PI */
        swg12Hook(kASNamePow, 2, 2, 18), /* pow */
        swg12Hook(kASNameRandom, 2, 0, 19), /* random */
        swg12Hook(kASNameRound, 2, 1, 20), /* round */
        swg12Hook(kASNameSin, 2, 1, 21), /* sin */
        swg12Hook(kASNameSqrt, 2, 1, 22), /* sqrt */
        swg12Hook(kASNameSQRT1_2, 0, 0, 23), /* SQRT1_2 */
        swg12Hook(kASNameSQRT2, 0, 0, 24), /* SQRT2 */
        swg12Hook(kASNameTan, 2, 1, 25), /* tan */
        swg12Hook(0, 1, 0, 0),
    };
    return hooks;
}

/* ---- vector of 8-byte counted handles: fill insert ---- */
void SwgHandleReset(void *);
void SwgHandleInit(void *, void *);
void *HandleRangeCopyNew(void *, void *, void *, int);
void *HandleRangeCopyNewIter(void *, void *, void *, int);
void *HandleRangeFillNew(void *, unsigned, void *, int);
void *HandleRangeCopyNewTail(void *, void *, void *, int);
void *HandleRangeFillNewIter(void *, unsigned, void *, int);
void SwgHandleAssign(void *, void *);
void HandleRangeFill(void *, void *, void *);
void HandleRangeDestroy(void *, void *, int);
struct Hd9 { void *p; int *c; static void *operator new(unsigned, void *q) throw() { return q; } Hd9(void *o) { SwgHandleInit(this, o); } Hd9(const Hd9 &o) { p = o.p; c = o.c; if (c) ++*c; } ~Hd9() { SwgHandleReset(this); } };
struct Hv9 { int al; Hd9 *b, *e, *c; };
static inline const unsigned &mx9(const unsigned &a, const unsigned &b) { return a < b ? b : a; }
/* @implements 0x06574c us HandleVectorFillInsert
   WHAT IT DOES: inserts n copies of a handle at a place in a vector of handles, moving the tail up inside the spare capacity or else moving everything to a new block of twice the size (or more when n asks for it).
   HOW: the library's _M_fill_insert. The value is copied first, since it may lie in the vector; the new block's elements are released and the block freed when a copy throws.
   WAITS: no
   entry: a0 = vector, a1 = place, a2 = n, a3 = value; exit: none */
void HandleVectorFillInsert(swgE::swg12HandleVector *items, swgE::swg12Iter pos, unsigned n, const swgE::swg12Handle &x) {
    using namespace swgE;
    if (n != 0) {
        if ((unsigned)(items->cap - items->last) >= n) {
            swg12Handle copy = x;
            const unsigned after = items->end().base() - pos.base();
            swg12Iter oldLast(items->last);
            if (after > n) {
                swg12CopyNewPtr(items->last - n, items->last, items->last, swg12NotTrivial);
                items->last += n;
                swg12CopyBack(pos, oldLast - n, oldLast);
                swg12Fill(pos, pos + n, copy);
            } else {
                swg12FillNewPtr(items->last, n - after, copy, swg12NotTrivial);
                items->last += n - after;
                swg12CopyNewTail(pos, oldLast, items->last, swg12NotTrivial);
                items->last += after;
                swg12Fill(pos, oldLast, copy);
            }
        } else {
            const unsigned oldSize = items->size();
            const unsigned size = oldSize + swg12Max(oldSize, n);
            swg12Iter newFirst(items->allocate(size));
            swg12Iter newLast(newFirst);
            try {
                newLast = swg12CopyNew(items->begin(), pos, newFirst, swg12NotTrivial);
                newLast = swg12FillNew(newLast, n, x, swg12NotTrivial);
                newLast = swg12CopyNew(pos, items->end(), newLast, swg12NotTrivial);
            } catch (...) {
                swg12Destroy(newFirst, newLast);
                items->deallocate(newFirst.base());
                throw;
            }
            swg12DestroyPtr(items->first, items->last, swg12NotTrivial);
            items->deallocate(items->first);
            items->first = newFirst.base();
            items->last = newLast.base();
            items->cap = newFirst.base() + size;
        }
    }
}

/* ---- shared by the keyed-slot setters (0x06297c, 0x0626ec) ---- */
void SwgStringRelease(void *);
void SwgVariableBase_base_dtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void SwgStringFromChars(void *, void *, void *);
void SwgStringCopy(void *, void *);
void SwgHandleInit(void *, void *);
void *SwgObjectNew(unsigned);
int MovieGetString(int, int) __asm__("_ZN3swg5Movie9GetStringEii");
int ASStringToInteger(void *);
int ASVariableSetMember(void *, void *, void *);
void HandleVectorEraseRange(void *, void *, void *);
extern char ASStringVtable[];
extern char ASUndefinedVtable[];
extern unsigned char kSwgStringTerminal;
struct Ar9 { int *o; int k; int pad; int **st; };
struct St9 { char *p; ~St9() { SwgStringRelease(this); } };
struct Bs9 { void *vt; int z; char b; int w[4]; ~Bs9() { SwgVariableBase_base_dtor(this); } };
struct Ob9 : Bs9 {
  St9 s;
  Ob9(St9 *t) { vt = ASStringVtable; w[1] = -1; z = 0; b = 1; w[0] = 0; w[2] = 0; w[3] = 0; SwgStringCopy(&s, t); }
  ~Ob9() { vt = ASStringVtable; }
};
struct Hh9 { int *p; int *c; Hh9() {} ~Hh9() { SwgHandleReset(this); } };
/* the slot-index object's name: read from the argument's stream when its index is -1 */
static inline int slotidx9(Ar9 *a) {
  int *obj;
  if (a->k == -1) { int *q = (int *)*a->st; *((char *)q + q[-3]) = kSwgStringTerminal; obj = q; }
  else obj = a->o;
  int r = MovieGetString(((int *)obj)[1], 7);
  St9 tmp; char tag[16];
  SwgStringFromChars(&tmp, (void *)r, tag);
  Ob9 o(&tmp);
  return ASStringToInteger(&o);
}
/* @implements 0x06297c us ASArraySetMember
   WHAT IT DOES: sets a member of a script array: a key the object itself accepts (ASVariableSetMember) is stored there; any other key is read as a number and names the element, the array growing with undefined values up to it.
   HOW: slot 14 of ASArrayVtable. The key's text becomes a temporary string value whose toInteger gives the index; growing is the vector's resize with a handle to a new undefined value.
   WAITS: no
   entry: a0 = array, a1 = key, a2 = value handle; exit: v0 = 1 */
int ASArraySetMember(swgE::swg12Array *self, const swgE::swg12Key &key, swgE::swg12Handle value) {
    using namespace swgE;
    if (swg12SetMember(self, key, value)) return 1;
    unsigned index = swg12StringValue(swg12MakeText(key.c_str())).toInteger();
    swg12HandleVector &items = self->items;
    if (index >= items.size()) items.resize(index + 1, swg12Handle(new swg12Undefined));
    self->items[index] = value;
    return 1;
}

int strtol(void *, int, int);
void ASVariableGetMember(void *, void *, void *);
/* @implements 0x0626ec us ASArrayGetMember
   WHAT IT DOES: a script array's getMember: returns the member the key names, else the element whose number the key's name gives, else an undefined value.
   HOW: the general lookup ASVariableGetMember comes first. When it finds nothing, the key's name becomes a temporary string value whose toInteger (strtol of its text) is the index; past the end of the elements (+24) a new undefined value is returned.
   WAITS: no
   entry: a0 = result handle, a1 = array object, a2 = key; exit: v0 = a0 */
swgE::swg12Handle LookUp0626ec(swgE::swg12Array *self, const swgE::swg12Key &key) __asm__("ASVariableGetMember");
static inline int toInteger0626ec(const swgE::swg12StringValue &s) {
    if (s.hasText) return strtol((void *)s.text.c_str(), 0, 0);
    return strtol((void *)s.key.c_str(), 0, 0);
}
swgE::swg12Handle ASArrayGetMember(swgE::swg12Array *self, const swgE::swg12Key &key) {
    using namespace swgE;
    swg12Handle found = LookUp0626ec(self, key);
    if (void *object = found.object) return found;
    unsigned index = toInteger0626ec(swg12StringValue(swg12MakeText(key.c_str())));
    if (index < self->items.size()) return self->items.first[index];
    return swg12Handle(new swg12Undefined);
}

/* @implements 0x0606e4 us HandleVectorInsertAux
   WHAT IT DOES: vector<VarHandle>::_M_insert_aux: inserts a copy of the counted handle *x before pos.
   HOW: the library body. With room for one more the last handle is copy-constructed one up, the handles from pos move up by assignment (copy_backward, whose unused result keeps its frame slot) and a copy of the value is assigned; a full vector gets a block of twice the size (1 when empty), filled by HandleRangeCopyNewIter, and the old handles are released. A throwing copy destroys what was built, frees the block and rethrows.
   WAITS: no
   entry: a0 = vector, a1 = position, a2 = value; exit: none */
void HandleVectorInsertAux(swgE::swg12HandleVector *items, swgE::swg12Iter pos, const swgE::swg12Handle &x) {
    using namespace swgE;
    if (items->last != items->cap) {
        swg12Construct(items->last, *(items->last - 1));
        ++items->last;
        swg12Handle copy = x;
        swg12CopyBack(pos, swg12Iter(items->last - 2), swg12Iter(items->last - 1));
        *pos = copy;
    } else {
        const unsigned oldSize = items->size();
        const unsigned size = oldSize != 0 ? 2 * oldSize : 1;
        swg12Iter newFirst(items->allocate(size));
        swg12Iter newLast(newFirst);
        try {
            newLast = swgV::swg11CopyNewHandles(items->begin(), pos, newFirst, swg12NotTrivial);
            swg12Construct(newLast.base(), x);
            ++newLast;
            newLast = swgV::swg11CopyNewHandles(pos, items->end(), newLast, swg12NotTrivial);
        } catch (...) {
            swg12Destroy(newFirst, newLast);
            items->deallocate(newFirst.base());
            throw;
        }
        swg12Handle *oldLast = items->last;
        swg12Handle *old = items->first;
        for (;;) {
            if (old == oldLast) break;
            swg12HandleReset(old);
            ++old;
        }
        items->deallocate(items->first);
        items->first = newFirst.base();
        items->last = newLast.base();
        items->cap = newFirst.base() + size;
    }
}

/* ---- vector of 4-byte words: insert-aux ---- */
void *memmove(void *, const void *, unsigned);
struct Vi9 { int al; int *b, *e, *c; };
/* @implements 0x06053c us WordVectorInsertAux
   WHAT IT DOES: vector<int>::_M_insert_aux: inserts *x before pos in a vector of words.
   HOW: the library body. With room for one more the last word is copied up, the words from pos move up by one (copy_backward) and the value is stored; a full vector gets a block of twice the size (1 when empty) that takes the head, the value and the tail and replaces the old one. Destroying words is nothing, but it reads the vector's begin, which the null test of the old block then uses.
   WAITS: no
   entry: a0 = vector, a1 = position, a2 = value; exit: none */
void WordVectorInsertAux(swgV::swg11Vector<int> *v, swgV::swg11Iter<int> pos, const int &x) {
    using namespace swgV;
    if (v->last != v->cap) {
        swg11ConstructWord(v->last, *(v->last - 1));
        ++v->last;
        int copy = x;
        swg11CopyWordsBack(pos, swg11Iter<int>(v->last - 2), swg11Iter<int>(v->last - 1));
        *pos = copy;
    } else {
        const unsigned oldSize = v->size();
        const unsigned size = oldSize != 0 ? 2 * oldSize : 1;
        swg11Iter<int> newFirst(v->allocate(size));
        swg11Iter<int> newLast(newFirst);
        try {
            newLast = swg11CopyWords(v->begin(), pos, newFirst);
            swg11ConstructWord(newLast.base(), x);
            ++newLast;
            newLast = swg11CopyWords(pos, v->end(), newLast);
        } catch (...) {
            v->deallocate(newFirst.base());
            throw;
        }
        swg11DestroyWords(v->begin(), v->end());
        v->deallocate(v->first);
        v->first = newFirst.base();
        v->last = newLast.base();
        v->cap = newFirst.base() + size;
    }
}

/* @implements 0x060e40 us SelectorVectorErase
   WHAT IT DOES: vector<ItemSelector>::erase(first, last): closes the gap of [first, last) and returns first.
   HOW: the library body, as ButtonVectorErase: assign the tail down, destroy what is left over at the end (the destructor only walks the selector's 36-byte items), pull the end pointer back. The iterator to the new end keeps its frame slot.
   WAITS: no
   entry: a0 = vector, a1 = first, a2 = last; exit: v0 = first */
swgV::swg11Iter<swgV::swg11Selector> SelectorVectorErase(swgV::swg11Vector<swgV::swg11Selector> *v, swgV::swg11Iter<swgV::swg11Selector> first, swgV::swg11Iter<swgV::swg11Selector> last) {
    return swgV::swg11Erase(v, first, last);
}

/* ---- key-event dispatch (0x060b14) ---- */
void ASMemberKeyFromName(void *, void *, void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
void RunReplayScript(void *, int, void *);
void HandleListInsert(void *, void *, void *, void *);
extern char kASNameOnKeyDown[]; /* "onKeyDown" */
extern char kASNameOnKeyUp[]; /* "onKeyUp" */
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
/* @implements 0x060b14 us ASContextSendKeyEvent
   WHAT IT DOES: sends a key event to the script objects that listen for keys: calls each one's "onKeyDown" or "onKeyUp" function.
   HOW: makes the member key for the name, then goes through the machine's listener list (+364): asks the object for that member (slot 13), and when it is a function runs its code (RunReplayScript at the function's entry) in the object's clip (slot 9); an object without a clip is put on the scope chain (+340) instead.
   WAITS: no
   entry: a0 = machine, a1 = player, a2 = key went down; exit: none */
struct Key060b14 {
    int w[4];
    Key060b14(void *vm, const char *name) { ASMemberKeyFromName(this, vm, (void *)name); }
};
struct Variable060b14;
struct Function060b14 { char pad0[28]; int entry; };
struct Handle060b14 {
    Variable060b14 *object;
    int *refs;
    Handle060b14(const Handle060b14 &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    ~Handle060b14() { SwgHandleReset(this); }
    Variable060b14 *operator->() const { return object; }
};
struct Variable060b14 {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8();
    virtual void *clip();                               /* 9 */
    virtual void v10(); virtual void v11(); virtual void v12();
    virtual Handle060b14 getMember(const Key060b14 &key); /* 13 */
};
struct Links060b14 { Links060b14 *next, *prev; };
struct Node060b14 : Links060b14 { Handle060b14 value; };
struct Iter060b14 {
    Links060b14 *node;
    Iter060b14(Links060b14 *n) : node(n) {}
    Iter060b14(const Iter060b14 &o) : node(o.node) {}
    Iter060b14 &operator++() { node = node->next; return *this; }
    Handle060b14 &operator*() const { return ((Node060b14 *)node)->value; }
    bool operator!=(const Iter060b14 &o) const { return node != o.node; }
};
struct List060b14 {
    int alloc;
    Links060b14 *head;
    Iter060b14 insert(Iter060b14 pos, const Handle060b14 &x) __asm__("HandleListInsert");
    Iter060b14 begin() { return Iter060b14(head->next); }
    Iter060b14 end() { return Iter060b14(head); }
    void push_back(const Handle060b14 &x) { insert(end(), x); }
};
struct Machine060b14 { char pad0[340]; List060b14 scopes; char pad348[16]; List060b14 listeners; };
/* the cast's result as a plain word: retail makes no guess about its null test */
unsigned castFunction060b14(const void *, const void *, const void *, int) throw() __asm__("__dynamic_cast") __attribute__((pure));
void ASContextSendKeyEvent(char *self, void *player, unsigned char down) {
    Machine060b14 *vm = (Machine060b14 *)self;
    Iter060b14 it = vm->listeners.begin();
    Iter060b14 end = vm->listeners.end();
    Key060b14 key(vm, down ? kASNameOnKeyDown : kASNameOnKeyUp);
    for (; it != end; ++it) {
        Handle060b14 member = (*it)->getMember(key);
        unsigned fn;
        if (member.object == 0 || (fn = castFunction060b14(member.object, ASVariableTypeInfo, ASFunctionTypeInfo, 0)) == 0) {
        } else {
            void *clip = (*it)->clip();
            if (clip) {
                RunReplayScript(player, ((Function060b14 *)fn)->entry, clip);
            } else {
                vm->scopes.push_back(*it);
                RunReplayScript(player, ((Function060b14 *)fn)->entry, 0);
            }
        }
    }
}

/* ---- copy-on-write string: mutate ---- */
void *SwgStringNewRep(unsigned, void *);
void SwgHeapFreeNoThrow(void *, void *);
unsigned sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(unsigned);
void *memcpy(void *, const void *, unsigned);
struct Em9 { ~Em9() {} };
/* @implements 0x060920 us SwgStringMutate
   WHAT IT DOES: basic_string::_M_mutate: makes room to replace oldLen characters at pos by newLen characters (which the caller then writes).
   HOW: the library's text. A string that is shared or too small gets a new buffer from SwgStringNewRep (at least twice the old capacity once the length passes what fits a page, 4067), the head and the tail are copied over and the old buffer loses a reference; else the tail moves within the buffer. Then the string is marked unshared, its length set and its end terminated.
   WAITS: no
   entry: a0 = string, a1 = position, a2 = characters replaced, a3 = characters wanted; exit: none */
void *copyChars060920(void *, const void *, unsigned) throw() __asm__("memcpy");
void freeChars060920(void *, const void *) throw() __asm__("SwgHeapFreeNoThrow");
static inline int exchangeAndAdd060920(volatile int *p, int v) {
    unsigned intr = sceKernelCpuSuspendIntr();
    int old = *p;
    *p += v;
    sceKernelCpuResumeIntr(intr);
    return old;
}
struct Rep060920 {
    unsigned length;
    unsigned capacity;
    int refs;
    char *data() { return (char *)(this + 1); }
    bool isShared() const { return refs > 0; }
    static Rep060920 *create(unsigned capacity, const Em9 &alloc) __asm__("SwgStringNewRep");
    void dispose(const Em9 &alloc) { if (exchangeAndAdd060920(&refs, -1) <= 0) freeChars060920(this, &alloc); }
};
struct Text060920 {
    char *p;
    char *data() const { return p; }
    Rep060920 *rep() const { return (Rep060920 *)p - 1; }
    unsigned size() const { return rep()->length; }
    unsigned capacity() const { return rep()->capacity; }
    Em9 getAllocator() const { return Em9(); }
};
void SwgStringMutate(Text060920 *s, unsigned pos, unsigned oldLen, unsigned newLen) {
    const unsigned oldSize = s->size();
    const unsigned newSize = oldSize + newLen - oldLen;
    const char *src = s->data() + pos + oldLen;
    const unsigned tail = oldSize - pos - oldLen;
    if (s->rep()->isShared() || newSize > s->capacity()) {
        Em9 alloc = s->getAllocator();
        const unsigned pageCapacity = 4096 - 4 * sizeof(void *) - sizeof(Rep060920) - sizeof(char);
        Rep060920 *r;
        if (newSize > s->capacity() && newSize > pageCapacity)
            r = Rep060920::create(newSize > 2 * s->capacity() ? newSize : 2 * s->capacity(), alloc);
        else
            r = Rep060920::create(newSize, alloc);
        try {
            if (pos) copyChars060920(r->data(), s->data(), pos);
            if (tail) copyChars060920(r->data() + pos + newLen, src, tail);
        } catch (...) {
            r->dispose(s->getAllocator());
            throw;
        }
        s->rep()->dispose(alloc);
        s->p = r->data();
    } else if (tail && oldLen != newLen) {
        memmove(s->data() + pos + newLen, src, tail);
    }
    s->rep()->refs = 0;
    s->rep()->length = newSize;
    s->data()[newSize] = 0;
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
/* @implements 0x0602c0 us ASContextUnaryOperator
   WHAT IT DOES: the script machine's one-operand operators (increment, decrement): pops a value, applies the operator to a copy of it and pushes the result.
   HOW: an undefined value (kind 3) is replaced by a new integer 0, any other is cloned (slot 8); each arm builds its own handle, runs the operator on it and pushes it.
   WAITS: no
   entry: a0 = machine, a1 = operator (a pointer to member function passed by value: its address); exit: none */
struct Variable0602c0 {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual int kind();                     /* 6 */
    virtual void v7();
    virtual Variable0602c0 *clone();        /* 8 */
};
typedef void (Variable0602c0::*Operator0602c0)();
/* the counted handle, named by its out-of-line constructor (0x05daa4, SwgHandleInit): called directly, so that the
   handle's address is taken after the new object is built */
struct SwgHandle {
    Variable0602c0 *object;
    int *refs;
    explicit SwgHandle(void *o);
    SwgHandle(const SwgHandle &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    ~SwgHandle() { SwgHandleReset(this); }
    Variable0602c0 *operator->() const { return object; }
    Variable0602c0 *get() const { return object; }
};
typedef SwgHandle Handle0602c0;
struct Links0602c0 { Links0602c0 *next, *prev; };
struct Node0602c0 : Links0602c0 { Handle0602c0 value; };
struct Iter0602c0 {
    Links0602c0 *node;
    Iter0602c0(Links0602c0 *n) : node(n) {}
    Iter0602c0(const Iter0602c0 &o) : node(o.node) {}
    Iter0602c0 &operator--() { node = node->prev; return *this; }
    Handle0602c0 &operator*() const { return ((Node0602c0 *)node)->value; }
};
struct Stack0602c0 {
    int alloc;
    Node0602c0 *head;
    Iter0602c0 erase(Iter0602c0 pos) __asm__("HandleListErase");
    Iter0602c0 insert(Iter0602c0 pos, const Handle0602c0 &x) __asm__("HandleListInsert");
    Iter0602c0 end() { return Iter0602c0(head); }
    Handle0602c0 &back() { Iter0602c0 tmp = end(); --tmp; return *tmp; }
    void pop_back() { Iter0602c0 tmp = end(); erase(--tmp); }
    void push_back(const Handle0602c0 &x) { insert(end(), x); }
};
struct Machine0602c0 { char pad0[328]; Stack0602c0 stack; };
struct Integer0602c0 {
    void *vt;
    int tag;
    int value;
    Integer0602c0(int v) : vt(ASIntegerVtable), tag(0), value(v) {}
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
};
void ASContextUnaryOperator(char *self, Operator0602c0 op) {
    Stack0602c0 &stack = ((Machine0602c0 *)self)->stack;
    Handle0602c0 operand = stack.back(); stack.pop_back();
    if (operand->kind() == 3) {
        Handle0602c0 value(new Integer0602c0(0));
        (value.get()->*op)();
        stack.push_back(value);
    } else {
        Handle0602c0 value(operand->clone());
        (value.get()->*op)();
        stack.push_back(value);
    }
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
void MovieController_ctor(void *, void *, void *, int, int, int *, int) __asm__("_ZN3swg15MovieControllerC1EPNS_5OwnerEPNS_4HostEiPNS_9MovieFileEPNS_6HeaderEi");
void MovieCommandListRunFor(void *, void *);
extern char SwgMovieMemoryVtable[];
extern char SwgMovieMemoryBaseVtable[];
struct VB4888 { __vtbl_ptr_type *vt; ~VB4888() { vt = (__vtbl_ptr_type *)SwgMovieMemoryBaseVtable; } };
struct Bg {
    char pad[344];
    static void *operator new(unsigned n) throw() { return SwgHeapAlloc(n); }
    Bg(void *b, void *a, int c, int d, int *e, int f) { MovieController_ctor(this, a, b, c, d, e, f); }
};
struct Vx { virtual void s0(); virtual void s1(); virtual void *s2(int); virtual void s3(); virtual void s4(); virtual void s5(void *); };
struct O36 : VB4888 {
    char *self; int n; char *a; char *b; char *c; char *d; int e; int z;
    static void *operator new(unsigned n) { return SwgHeapAlloc(n); }
    static void operator delete(void *p) { SwgHeapFree(p); }
    O36(char *s, int *np) {
        vt = (__vtbl_ptr_type *)SwgMovieMemoryVtable;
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
/* the blocks of a new movie: its value stack and its slots, taken from the owner's own allocator (slot 2) */
struct swg08MovieAllocator {
    ~swg08MovieAllocator() {}
    struct swg08Movie *allocate(unsigned n) { return (swg08Movie *)SwgHeapAlloc(n); }
};
struct swg08MemoryAllocator {
    ~swg08MemoryAllocator() {}
    void *allocate(unsigned n) { return SwgHeapAlloc(n); }
    void deallocate(void *p) { SwgHeapFree(p); }
};
/* the base's destructor puts its own vtable back while an allocator made for it is alive */
struct swg08MovieMemoryBase {
    __vtbl_ptr_type *vt;
    ~swg08MovieMemoryBase() { swg08MemoryAllocator(), vt = (__vtbl_ptr_type *)SwgMovieMemoryBaseVtable; }
};
struct swg08MovieMemory : swg08MovieMemoryBase {
    char *owner;                /* +4 */
    int count;                  /* +8 */
    char *slots, *values;       /* +12 */
    char *slotTop, *valueTop;   /* +20 */
    char *work;                 /* +28 */
    int used;                   /* +32 */
    static void *operator new(unsigned n) { return swg08MemoryAllocator().allocate(n); }
    static void operator delete(void *p) { swg08MemoryAllocator().deallocate(p); }
    char *take(int size) { return (char *)((Vx *)owner)->s2(size); }
    swg08MovieMemory(char *s, int n) {
        vt = (__vtbl_ptr_type *)SwgMovieMemoryVtable;
        owner = s;
        count = n;
        int size = n * 4;
        slots = take(size);
        values = take(size);
        slotTop = slots;
        valueTop = values;
        memset(slotTop, 0, size);
        memset(valueTop, 0, size);
        work = take(size);
        used = 0;
    }
};
struct swg08Movie {
    char data[344];
    static void *operator new(unsigned, void *p) throw() { return p; }
    static void operator delete(void *, void *) throw() {}
    swg08Movie(swg08MovieMemory *memory, char *owner, int id, int file, int *header, int slot) { MovieController_ctor(this, *(void **)(owner + 4), memory, id, file, header, slot); }
};
struct swg08Host { int w0, w4, w8; struct swg08HostConfig { char pad[40]; unsigned flags; } *config; char pad16[216]; Vx *listener; };
struct swg08MovieEntry { void *movie; char *owner; };

/* @implements 0x05a01c us SwgMemoryNewMovieController
   WHAT IT DOES: makes a movie: allocates the 344-byte object and the 36-byte record of its memory blocks, constructs it, tells the host's listener (slot 5) when the host asks for that and the caller does not forbid it, and enters it in the list at +44 unless its slot is -1.
   HOW: the object is built with a placement new on a block from the inline allocator; its placement delete takes the same argument, so the unwinding path holds a second allocation that runs into the first one's return. The memory object is allocated, freed and unwound through allocators made for the one call; the movie's constructor gets the owner and reads the host from it.
   WAITS: no
   entry: a0 = owner, a1, a2 = the constructor's id and file, a3 = movie header (first word: slot count), t0 = slot or -1, t1 = do not tell the listener; exit: v0 = movie, null without memory */
void *SwgMemoryNewMovieController(char *s, int a1, int a2, int *n, int k, unsigned char fl) {
    swg08MovieAllocator allocator;
    swg08Movie *movie = new (allocator.allocate(sizeof(swg08Movie))) swg08Movie(new swg08MovieMemory(s, *n), s, a1, a2, n, k);
    swg08Host *host = *(swg08Host **)(s + 4);
    if ((host->config->flags & 1) && !fl) host->listener->s5(movie);
    if (k != -1) {
        swg08MovieEntry entry;
        entry.movie = movie;
        entry.owner = s;
        MovieCommandListRunFor(s + 44, &entry);
    }
    return movie;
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
void HandleVectorReserve(void *, int);
void HandleVectorInsertAux(void *, void *, void *);
void HandleRangeDestroy(void *, void *, int);
void HandleVectorDestruct(void *);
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
struct M60670 { int w[4]; ~M60670() { HandleVectorDestruct(this); } };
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
        HandleVectorReserve(&m, n);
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
void SwgStringCopy(void *, void *);
void SwgStringFromChars(void *, void *, void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
void HandleVectorReserve(void *, int);
void HandleVectorInsertAux(void *);
void *__dynamic_cast(void *, void *, void *, int) __asm__("__dynamic_cast");
int MoviePlayStream(int, void *, void *, void *, int);
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
extern char ASStringVtable[];
extern char ASUndefinedVtable[];
extern char ASVariableTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8VariableE");
extern char ASFunctionTypeInfo[] __asm__("_ZTIN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionE");
extern char kSwgStringTerminal[];
extern char kASTextEmpty[]; /* the empty-list name string */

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
int ASContextEnterFunction(void *, Rf, void *, int, int);
struct G2 { int w[4]; ~G2() {} };
struct Str {
    char *p;
    Str() {}
    Str(const char *c) { G2 g; SwgStringFromChars(this, (void *)c, &g); }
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
        SwgStringCopy(&s, (void *)&a);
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
void SwgHandleCopy(void *, const void *);
void SwgHandleAssign(void *, void *);
void *SwgObjectNew(unsigned);
void ASPropertyHandlerAttach(void *, void *);
void ASHookMapConstruct(void *, void *, void *);
void SwgNameSetEraseSubtree(void *, int);
void SwgClipMapEraseSubtree(void *, int);
void HandleListClear(void *);
K16 ASMemberKeyFromName(void *, const char *);
extern char ASSObjectVtable[];
extern char ASPropertyHandlerVtable[];
extern char ASMathHandlerVtable[];
extern char ASKeyHandlerVtable[];
extern char ASMovieClipHandlerVtable[];
extern char ASSoundObjectHandlerVtable[];
extern char kASNameMath[]; /* "Math" */
extern char kASNameKey[]; /* "Key" */
extern char *kASMemberKeyNames[];
#define I5(o, off) (*(int *)((char *)(o) + (off)))

struct Rg {
    char *p; int *rc;
    Rg(void *o) { SwgHandleInit(this, o); }
    Rg(const Rg &o) { SwgHandleCopy(this, &o); }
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

/* the machine and the objects it starts with */
void SwgObjectDelete(void *);
void Swg10SObjectDtor(void *) throw() __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void Swg10MakeKey(void *key, void *vm, const char *name) __asm__("ASMemberKeyFromName");
struct Swg10Machine;
struct Swg10Alloc { ~Swg10Alloc() {} };
struct Swg10HookAlloc { ~Swg10HookAlloc() {} };
struct Swg10Less { char unused; Swg10Less() {} };
struct Swg10Node { int color; Swg10Node *parent, *left, *right; };
/* a member key: the movie's id for a name, or an entry of the machine's own names */
struct Swg10Key {
    void *owner;
    int id;
    void *set;
    const void *entry;
    Swg10Key(Swg10Machine *vm, const char *name) { Swg10MakeKey(this, vm, name); }
    Swg10Key &operator=(const Swg10Key &o) { owner = o.owner; id = o.id; set = o.set; entry = o.entry; return *this; }
};
struct Swg10Value;
/* a counted handle; its copy is a call */
struct Swg10Ref {
    Swg10Value *object;
    int *refs;
    Swg10Ref(void *p) { SwgHandleInit(this, p); }
    Swg10Ref(const Swg10Ref &o) { SwgHandleCopy(this, &o); }
    ~Swg10Ref() { SwgHandleReset(this); }
    Swg10Value *operator->() const { return object; }
};
/* the handle of a new object: the object is finished before the handle's address is taken */
static inline Swg10Ref Swg10Own(void *made) { return Swg10Ref(made); }
/* a handle the machine holds */
struct Swg10Slot {
    Swg10Value *object;
    int *refs;
    void operator=(const Swg10Ref &o) { SwgHandleAssign(this, (void *)&o); }
    Swg10Value *operator->() const { return object; }
};
/* the virtual functions of a script value used here */
struct Swg10Value {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13();
    virtual int setMember(const Swg10Key &key, Swg10Ref value);     /* 14, says whether the member was taken */
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19(); virtual void v20();
    virtual void v21(); virtual void v22(); virtual void v23(); virtual void v24(); virtual void v25(); virtual void v26();
    virtual void v27(); virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31(); virtual void v32();
    virtual void v33(); virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37(); virtual void v38();
    virtual void v39(); virtual void v40(); virtual void v41();
    virtual void attach(Swg10Machine *vm);                          /* 42 */
};
struct Swg10Members {
    int alloc;
    Swg10Node *header;
    int count;
    int compare;
    Swg10Members(const Swg10Alloc &a = Swg10Alloc()) : header(0) {
        header = (Swg10Node *)SwgHeapAlloc(40);
        count = 0;
        header->color = 0;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
struct Swg10ValueBase {
    char *vtable;
    int tag;
    Swg10ValueBase(char *v) : vtable(v), tag(0) {}
    ~Swg10ValueBase() { SwgVariableBase_base_dtor(this); }
};
struct Swg10ObjectParts : Swg10ValueBase {
    Swg10Members members;
    Swg10ObjectParts() : Swg10ValueBase(ASSObjectVtable) {}
    static void *operator new(unsigned, void *place) { return place; }
};
/* an object with members (24 bytes); complete, it is destroyed by retail's own destructor */
struct Swg10Object {
    char *vtable;
    int w4[5];
    Swg10Object() { new (this) Swg10ObjectParts; }
    ~Swg10Object() { Swg10SObjectDtor(this); }
    static void *operator new(unsigned n) { return SwgObjectNew(n); }
    static void operator delete(void *p) { SwgObjectDelete(p); }
};
/* the tree under the map: the map takes the allocator and makes the comparison itself */
void Swg10HookTreeInit(void *tree, const Swg10Less &less, const Swg10HookAlloc &a) __asm__("ASHookMapConstruct");
struct Swg10HookMap {
    int w[4];
    Swg10HookMap(const Swg10HookAlloc &a = Swg10HookAlloc()) { Swg10HookTreeInit(this, Swg10Less(), a); }
};
/* an object with built-in methods (56 bytes) */
struct Swg10HandlerBase : Swg10Object { Swg10HandlerBase() { vtable = ASPropertyHandlerVtable; } };
struct Swg10Hooked : Swg10HandlerBase {
    Swg10HookMap hooks;
    void *owner;
    int w44[3];
};
struct Swg10MathObject : Swg10Hooked { Swg10MathObject() { vtable = ASMathHandlerVtable; } };
/* the same with the movie it acts on (60 bytes) */
struct Swg10MovieHooked : Swg10Hooked {
    void *movie;                    /* +56 */
    void start(Swg10Machine *vm, void *m) { ASPropertyHandlerAttach(this, vm); movie = m; }
};
struct Swg10KeyObject : Swg10MovieHooked { Swg10KeyObject() { vtable = ASKeyHandlerVtable; } };
struct Swg10ClipClass : Swg10MovieHooked { Swg10ClipClass() { vtable = ASMovieClipHandlerVtable; } };
struct Swg10SoundClass : Swg10MovieHooked { Swg10SoundClass() { vtable = ASSoundObjectHandlerVtable; } };
struct Swg10Tree {
    int alloc;
    Swg10Node *header;
    int count;
    int compare;
    void reset() {
        header->left = header;
        header->parent = 0;
        header->right = header;
        count = 0;
    }
};
struct Swg10NameTree : Swg10Tree { void clear() { if (count != 0) { SwgNameSetEraseSubtree(this, (int)header->parent); reset(); } } };
struct Swg10ClipTree : Swg10Tree { void clear() { if (count != 0) { SwgClipMapEraseSubtree(this, (int)header->parent); reset(); } } };
struct Swg10Machine {
    void *vtable;
    void *movie;                    /* +4 */
    Swg10NameTree names;            /* +8 */
    Swg10Key keys[15];              /* +24; [8] is __proto__ */
    Swg10Slot global;               /* +264 */
    Swg10Slot locals;               /* +272 */
    Swg10Slot root;                 /* +280 */
    Swg10Slot self;                 /* +288 */
    Swg10Slot registers[4];         /* +296 */
    int stack[2];                   /* +328 */
    void *frame;                    /* +336 */
    int scopes[2];                  /* +340 */
    Swg10ClipTree clips;            /* +348 */
    int links[2];                   /* +364 */
    Swg10Slot clipClass;            /* +372 */
    Swg10Slot soundClass;           /* +380 */
    void setGlobal(const Swg10Ref &object) { global = object; }
};

/* @implements 0x05e980 us ASContextStartMovie
   WHAT IT DOES: starts the script machine for a movie: forgets the names and clips of the last one, makes the fifteen built-in member keys, an empty root handle and the global object, enters the "Math" and "Key" objects into the global object (each as the __proto__ of an object of its own), makes the clip and sound classes, and empties the list at +364.
   HOW: every object is a new expression of its class, so a failing constructor destroys the finished part and frees the block; keys are temporaries built by ASMemberKeyFromName, handles are passed by value through SwgHandleCopy.
   WAITS: no
   entry: a0 = machine, a1 = movie; exit: none
   setGlobal() takes the finished handle before the global slot's address is made. */
void ASContextStartMovie(char *s, int a1) {
    Swg10Machine *vm = (Swg10Machine *)s;
    vm->movie = (void *)a1;
    vm->names.clear();
    for (int i = 0; i < 15; i++) vm->keys[i] = Swg10Key(vm, kASMemberKeyNames[i]);
    vm->clips.clear();
    {
        Swg10Ref none(0);
        vm->root = none;
    }
    vm->setGlobal(Swg10Ref(new Swg10Object));
    {
        Swg10MathObject *handler = new Swg10MathObject;
        ((Swg10Value *)handler)->attach(vm);
        Swg10Ref proto(handler);
        Swg10Ref object = Swg10Own(new Swg10Object);
        object->setMember(vm->keys[8], proto);
        vm->global->setMember(Swg10Key(vm, kASNameMath), object);
    }
    {
        Swg10KeyObject *handler = new Swg10KeyObject;
        handler->start(vm, vm->movie);
        Swg10Ref proto(handler);
        Swg10Ref object = Swg10Own(new Swg10Object);
        object->setMember(vm->keys[8], proto);
        vm->global->setMember(Swg10Key(vm, kASNameKey), object);
    }
    {
        Swg10ClipClass *handler = new Swg10ClipClass;
        handler->start(vm, vm->movie);
        Swg10Ref proto(handler);
        vm->clipClass = proto;
    }
    {
        Swg10SoundClass *handler = new Swg10SoundClass;
        handler->start(vm, vm->movie);
        Swg10Ref proto(handler);
        vm->soundClass = proto;
    }
    HandleListClear(vm->links);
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
void SwgClipMapLowerBound(void *, void *, void *);
void SwgHeapFreeNoThrow(void *s, void *tag) throw();
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
int MovieFindName(void *, int, void *) __asm__("_ZN3swg5Movie8FindNameEiPKc");
void SwgNameSetInsertUnique(void *, void *, void *);
void HandleListErase(void *, void *, void *);
extern char kSwgStringTerminal[];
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
void SwgClipMapInsertHint(void *, void *, void *, void *);
struct H2 : It4 { H2(const It4 &o) { p = o.p; } ~H2() {} };

int f_126e54x(const char *, ...) __asm__("iprintf");
extern char kASTraceFormat[];
struct Hn { Vs *p; int *c; Hn() {} ~Hn() { SwgHandleReset(this); } };

/* @implements 0x0552c4 us ASContextTrace
   WHAT IT DOES: takes the top node of the registry tree at +328, copies its counted handle (+8/+12), erases the node (HandleListErase), then asks the handle's object for an integer (virtual slot 7) and its name string (virtual slot 21), terminates the name and prints both with iprintf (kASTraceFormat); releases the name and the handle.
   The iterator argument is a temporary It4(nxp) (no named copy: retail's 128-byte frame), h is declared before it (retail h at 0, it at 16), and the top-node link is read as int so the first it.p store survives flow's dead-store pass (41 -> 1 word).
   The free of the string cannot throw. */
void f_05f64cv(void *, void *, It4) __asm__("HandleListErase");
void ASContextTrace(char *self) {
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
    s.p[*(int *)(s.p - 12)] = kSwgStringTerminal[0];
    f_126e54x(kASTraceFormat, n, s.p);
}
}}

/* ---- swg11c ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 117 wave 3, worker swg11c */
struct SwgTable; struct SwgFile; struct ItemOwner; struct ItemRecord;
extern "C" { extern char SwgButtonControllerVtable[]; extern char SwgControllerVtable[]; }
/* a range over records of the movie file, copied as a view: its destructor only walks it */
struct swg08Entry { int a, b; };                                            /* 8 bytes */
struct swg08EntryRange {
    swg08Entry *first, *last, *cap;
    swg08EntryRange() {}
    swg08EntryRange(const swg08EntryRange &o) : first(o.first), last(o.last), cap(o.cap) {}
    ~swg08EntryRange() { for (swg08Entry *e = last, *p = first; p != e; ++p) { } }
};
struct swg08Choice { int w[9]; };                                           /* 36 bytes */
struct swg08ChoiceRange {
    swg08Choice *first, *last, *cap;
    swg08ChoiceRange() {}
    swg08ChoiceRange(const swg08ChoiceRange &o) : first(o.first), last(o.last), cap(o.cap) {}
    ~swg08ChoiceRange() { for (swg08Choice *e = last, *p = first; p != e; ++p) { } }
};
/* the vtable pointer: a store through it may change any other object, as the compiler takes a real one */
typedef void *swg08Vtable __attribute__((may_alias));
namespace swg {
struct Controller {
    swg08Vtable vt;
    Controller() {}
    Controller(void *v) : vt(v) {}
    ~Controller() { vt = SwgControllerVtable; }
};
/* a button of the screen, made from its table in the movie file */
struct ButtonController : Controller {                                      /* 44 bytes */
    int w4, w8, w12;
    swg08EntryRange entries;    /* +16 */
    int w28, w32;
    ButtonController *prev, *next;   /* +36 */
    static void *operator new(unsigned, void *p) throw() { return p; }
    ButtonController(SwgTable *table);
    ButtonController(const ButtonController &o)
        : Controller(SwgButtonControllerVtable), w4(o.w4), w8(o.w8), w12(o.w12), entries(o.entries),
          w28(o.w28), w32(o.w32), prev(o.prev), next(o.next) {}
    ~ButtonController() { vt = SwgButtonControllerVtable; }
};
}
/* a list to choose an item from */
struct ItemSelector {                                                      /* 56 bytes */
    int w0, w4, w8;
    swg08ChoiceRange choices;   /* +12 */
    int w24, w28, w32, w36, w40, w44, w48, w52;
    static void *operator new(unsigned, void *p) throw() { return p; }
    ItemSelector(ItemOwner *owner, void *screen, SwgFile *file, int index, ItemRecord *record);
    ItemSelector(const ItemSelector &o)
        : w0(o.w0), w4(o.w4), w8(o.w8), choices(o.choices), w24(o.w24), w28(o.w28), w32(o.w32), w36(o.w36),
          w40(o.w40), w44(o.w44), w48(o.w48), w52(o.w52) {}
};
namespace swg11c {
extern "C" {
void *SwgHeapAlloc(unsigned);
void SwgHeapFree(void *);
extern char SwgButtonControllerVtable[];
extern char SwgControllerVtable[];
void ButtonVectorErase(void *, void *, void *);
void ButtonVectorReserve(void *, unsigned);
void ButtonController_ctor(void *, void *);
void SelectorVectorInsertAux(void *, void *, void *);
void ItemSelector_ctor(void *, void *, void *, void *, int, void *);
void SelectorVectorReserve(void *, unsigned);
void ReplayAttach(void *, void *);
void SelectorVectorErase(void *, void *, void *);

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
/* @implements 0x061ee0 us ButtonRangeCopyNewIter
   WHAT IT DOES: std::uninitialized_copy over vector iterators for button controllers (44 bytes): copy-constructs [first, last) at res and returns the end of the copies; the fourth argument is the library's empty type tag.
   HOW: as ButtonRangeCopyNew on a class iterator passed by value. A button's prev and next are pointers of the iterator's own pointer type, so the stores into the copy may change the cursor: it stays in its frame slot and is read again on every pass, unlike in SelectorRangeCopyNewIter.
   WAITS: no
   entry: a0 = first, a1 = last, a2 = res; exit: v0 = end of the copies */
extern "C" swgV::swg11Iter<swgV::swg11Button> ButtonRangeCopyNewIter(swgV::swg11Iter<swgV::swg11Button> first, swgV::swg11Iter<swgV::swg11Button> last, swgV::swg11Iter<swgV::swg11Button> result) {
    swgV::swg11Iter<swgV::swg11Button> cur(result);
    try {
        for (; first != last; ++first, ++cur) swgV::swg11Construct(&*cur, *first);
        return cur;
    } catch (...) { throw; }
}

/* the button controller as the library copies it: member by member, the vtable first */
struct swg09Condition { int w0, w1; };
struct swg09Conditions {
    swg09Condition *first, *last, *cap;
    swg09Conditions(const swg09Conditions &o) : first(o.first), last(o.last), cap(o.cap) {}
    swg09Conditions &operator=(const swg09Conditions &o) { first = o.first; last = o.last; cap = o.cap; return *this; }
    ~swg09Conditions() { for (swg09Condition *e = last, *p = first; p != e; ++p) { } }
};
/* the vtable pointer is of a type no other field has; each constructor stores its own class's. The command and the
   cursor belong to the base class: a copy sets them before the button's own vtable */
struct swg09ControllerTable;
struct swg09Command;
struct swg09Controller {
    swg09ControllerTable *vt;
    const swg09Command *command;
    int *cursor;
    swg09Controller(const swg09Controller &o)
        : vt((swg09ControllerTable *)SwgControllerVtable), command(o.command), cursor(o.cursor) {}
    ~swg09Controller() { vt = (swg09ControllerTable *)SwgControllerVtable; }
};
struct swg09ButtonBase : swg09Controller {
    swg09ButtonBase(const swg09ButtonBase &o) : swg09Controller(o) { vt = (swg09ControllerTable *)SwgButtonControllerVtable; }
};
struct swg09Button : swg09ButtonBase {
    void *table;
    swg09Conditions conditions;     /* +16 */
    int flag;
    void *parent;
    swg09Button *prev, *next;       /* pointers of the vector's own pointer type: a store may change its ends */
    static void *operator new(unsigned, void *p) throw() { return p; }
    swg09Button(const swg09Button &o)
        : swg09ButtonBase(o), table(o.table), conditions(o.conditions), flag(o.flag), parent(o.parent), prev(o.prev), next(o.next) {}
    swg09Button &operator=(const swg09Button &o) {
        command = o.command; cursor = o.cursor; table = o.table;
        conditions = o.conditions;
        flag = o.flag; parent = o.parent; prev = o.prev; next = o.next;
        return *this;
    }
    ~swg09Button() { vt = (swg09ControllerTable *)SwgButtonControllerVtable; }
    void destroy() { (*(void (**)(swg09Button *))vt)(this); }
};
struct swg09ButtonIter {
    swg09Button *at;
    swg09ButtonIter() {}
    explicit swg09ButtonIter(swg09Button *const &p) : at(p) {}
    swg09Button *const &base() const { return at; }
    swg09Button &operator*() const { return *at; }
    swg09ButtonIter &operator++() { ++at; return *this; }
    bool operator!=(const swg09ButtonIter &o) const { return base() != o.base(); }
};
struct swg09ButtonVector { int alloc; swg09Button *first, *last, *cap; };
swg09Button *swg09CopyButtons(swg09ButtonIter first, swg09ButtonIter last, swg09Button *to, int tag) __asm__("ButtonRangeCopyNewIter");
static inline swg09ButtonIter swg09At(swg09Button *p) { swg09ButtonIter i; i.at = p; return i; }
static inline void swg09DestroyIters(swg09ButtonIter first, swg09ButtonIter last) {
    for (; first != last; ++first) (*first).destroy();
}
/* the library's _M_deallocate: the block comes as a pointer parameter, so its null test keeps the free in line */
static inline void swg09Deallocate(void *p) { if (p) SwgHeapFree(p); }
static inline void swg09DestroyButtons(swg09Button *first, swg09Button *last) {
    for (;;) {
        if (first == last) break;
        first->destroy();
        first++;
    }
}

/* @implements 0x05c2b0 us ButtonVectorInsertAux
   WHAT IT DOES: puts a button controller into a vector at a position (the library's _M_insert_aux): with room left the elements from there on move up by one, else everything goes into a block of twice the size (one element when there was none) and the old block is destroyed and freed.
   HOW: the library's text, the position a pointer held in an iterator. The value is copied before the elements move, since it may be one of them; a failing copy destroys what was built, frees the new block and is thrown on.
   WAITS: no
   entry: a0 = vector, a1 = position, a2 = value; exit: none */
void swg09InsertButton(swg09ButtonVector *v, swg09ButtonIter where, const swg09Button &x) __asm__("ButtonVectorInsertAux");
void swg09InsertButton(swg09ButtonVector *v, swg09ButtonIter where, const swg09Button &x) {
    if (v->last != v->cap) {
        swgV::swg11Construct(v->last, *(v->last - 1));
        ++v->last;
        swg09Button copy(x);
        swgV::swg11CopyBack(swgV::swg11Iter<swg09Button>(where.base()), swgV::swg11Iter<swg09Button>(v->last - 2), swgV::swg11Iter<swg09Button>(v->last - 1));
        try { *where = copy; } catch (...) { throw; }
    } else {
        unsigned size = v->last - v->first;
        unsigned count = size != 0 ? 2 * size : 1;
        swg09Button *start = (swg09Button *)SwgHeapAlloc(count * sizeof(swg09Button));
        swg09Button *finish = start;
        try {
            finish = swg09CopyButtons(swg09At(v->first), where, start, 0);
            swgV::swg11Construct(finish, x);
            ++finish;
            finish = swg09CopyButtons(where, swg09At(v->last), finish, 0);
        } catch (...) {
            swg09DestroyIters(swg09At(start), swg09At(finish));
            swg09Deallocate(start);
            throw;
        }
        swg09Button *last = v->last;
        swg09DestroyButtons(v->first, last);
        swg09Deallocate(v->first);
        v->first = start;
        v->last = finish;
        v->cap = start + count;
    }
}

/* the vectors' iterators, made from the vector's own fields */
struct swg08ButtonIter { swg::ButtonController *at; explicit swg08ButtonIter(swg::ButtonController *const &p) : at(p) {} };
struct swg08SelectorIter { ItemSelector *at; explicit swg08SelectorIter(ItemSelector *const &p) : at(p) {} };
struct swg08Buttons {
    int alloc;
    swg::ButtonController *first, *last, *cap;
    swg08ButtonIter begin() { return swg08ButtonIter(first); }
    swg08ButtonIter end() { return swg08ButtonIter(last); }
    void erase(swg08ButtonIter from, swg08ButtonIter to) __asm__("ButtonVectorErase");
    void reserve(unsigned n) __asm__("ButtonVectorReserve");
    void grow(swg08ButtonIter pos, const swg::ButtonController &x) __asm__("ButtonVectorInsertAux");
    void clear() { erase(begin(), end()); }
    void push_back(const swg::ButtonController &x) { if (last == cap) grow(end(), x); else { new (last) swg::ButtonController(x); ++last; } }
};
struct swg08Selectors {
    int alloc;
    ItemSelector *first, *last, *cap;
    swg08SelectorIter begin() { return swg08SelectorIter(first); }
    swg08SelectorIter end() { return swg08SelectorIter(last); }
    unsigned size() const { return last - first; }
    void erase(swg08SelectorIter from, swg08SelectorIter to) __asm__("SelectorVectorErase");
    void reserve(unsigned n) __asm__("SelectorVectorReserve");
    void grow(swg08SelectorIter pos, const ItemSelector &x) __asm__("SelectorVectorInsertAux");
    void clear() { erase(begin(), end()); }
    void push_back(const ItemSelector &x) { if (last == cap) grow(end(), x); else { new (last) ItemSelector(x); ++last; } }
};
struct swg08Symbol { int kind; int offset; };
struct swg08Record { int a, b, c; };
struct swg08NumberRange { int *first, *last; int *begin() const { return first; } int *end() const { return last; } unsigned size() const { return last - first; } };
struct swg08RecordRange { swg08Record *first, *last; swg08Record *begin() const { return first; } swg08Record *end() const { return last; } unsigned size() const { return last - first; } };
struct swg08File {
    char *data;
    char pad4[52];
    swg08Symbol *symbols;       /* +56 */
    char pad60[8];
    swg08RecordRange records;   /* +68 */
    char pad76[4];
    swg08NumberRange buttons;   /* +80 */
    char *symbol(int i) const { const swg08Symbol *entry = symbols + i; return data + entry->offset; }
};
struct swg08Screen {
    int w0;
    void *owner;                /* +4 */
    swg08File *file;            /* +8 */
    swg08Buttons buttons;       /* +12 */
    swg08Selectors selectors;   /* +28 */
    char pad44[8];
    int player;                 /* +52 */
};
/* @implements 0x059cd4 us SwgMemorySetUpMovie
   WHAT IT DOES: sets a screen up from its movie file: one button controller for each entry of the file's button list, one item selector for each 12-byte record, then the member at +52 is told its owner.
   HOW: both vectors are emptied and given the room first; every element is built as a local and appended by copy. The ranges inside the elements are views: copying copies the three pointers, destroying only walks them.
   WAITS: no
   entry: a0 = screen, a1 = owner, a2 = file; exit: none */
void SwgMemorySetUpMovie(swg08Screen *screen, void *owner, swg08File *file) {
    screen->file = file;
    screen->owner = owner;
    const swg08NumberRange &numbers = file->buttons;
    screen->buttons.clear();
    screen->buttons.reserve(numbers.size());
    for (int *i = numbers.begin(), *e = numbers.end(); i != e; ++i) {
        swg::ButtonController button((SwgTable *)screen->file->symbol(*i));
        screen->buttons.push_back(button);
    }
    const swg08RecordRange &records = screen->file->records;
    screen->selectors.clear();
    screen->selectors.reserve(records.size());
    for (swg08Record *r = records.begin(), *e = records.end(); r != e; ++r) {
        ItemSelector selector((ItemOwner *)screen->owner, screen, (SwgFile *)screen->file, screen->selectors.size(), (ItemRecord *)r);
        screen->selectors.push_back(selector);
    }
    ReplayAttach(&screen->player, owner);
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
void SwgStringCopy(void *, void *);
void HandleListErase(void *, void *, void *);
void HandleListInsert(void *, void *, void *, void *);
extern char ASFloatVtable[];
extern char ASIntegerVtable[];
extern char ASStringVtable[];
extern int kASMethodDivideAdjust; /* constant member pointer, second word */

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
        SwgStringCopy(&s, (void *)&a);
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

/* @implements 0x05fce4 us ASContextBinaryOperator
   WHAT IT DOES: the script machine's binary operators: pops the right and the left operand, applies the operator to a copy of the left one and pushes the result.
   HOW: the copy has the type the operator needs: a left operand that is no string (kind 7) becomes one when the right one is; an integer (5) becomes a float (16-byte object) when the right one is a float (6) or when the operator is the one at slot 30 (kASDivideMethod); an undefined value (3) becomes the integer 0; anything else is cloned (slot 8). Each arm builds its own handle, runs the operator on it and pushes it.
   WAITS: no
   entry: a0 = machine, a1 = operator (a pointer to member function passed by value: its address); exit: none */
struct Variable05fce4 {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual int kind();                     /* 6 */
    virtual void v7();
    virtual Variable05fce4 *clone();        /* 8 */
    virtual void v9(); virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19(); virtual void v20();
    virtual swgE::swg12Text toString();          /* 21 */
    virtual void v22(); virtual void v23();
    virtual double toNumber();              /* 24 */
};
typedef void (Variable05fce4::*Operator05fce4)(Variable05fce4 *right);
struct OperatorWords05fce4 { int entry; int adjust; };
/* the counted handle, named by its out-of-line constructor (0x05daa4, SwgHandleInit): called directly, so that the
   handle's address is taken after the new object is built */
struct SwgHandle {
    Variable05fce4 *object;
    int *refs;
    explicit SwgHandle(void *o);
    SwgHandle(const SwgHandle &o) { object = o.object; refs = o.refs; if (refs) ++*refs; }
    ~SwgHandle() { SwgHandleReset(this); }
    Variable05fce4 *operator->() const { return object; }
    Variable05fce4 *get() const { return object; }
};
typedef SwgHandle Handle05fce4;
struct Links05fce4 { Links05fce4 *next, *prev; };
struct Node05fce4 : Links05fce4 { Handle05fce4 value; };
struct Iter05fce4 {
    Links05fce4 *node;
    Iter05fce4(Links05fce4 *n) : node(n) {}
    Iter05fce4(const Iter05fce4 &o) : node(o.node) {}
    Iter05fce4 &operator--() { node = node->prev; return *this; }
    Handle05fce4 &operator*() const { return ((Node05fce4 *)node)->value; }
};
struct Stack05fce4 {
    int alloc;
    Node05fce4 *head;
    Iter05fce4 erase(Iter05fce4 pos) __asm__("HandleListErase");
    Iter05fce4 insert(Iter05fce4 pos, const Handle05fce4 &x) __asm__("HandleListInsert");
    Iter05fce4 end() { return Iter05fce4(head); }
    Handle05fce4 &back() { Iter05fce4 tmp = end(); --tmp; return *tmp; }
    void pop_back() { Iter05fce4 tmp = end(); erase(--tmp); }
    void push_back(const Handle05fce4 &x) { insert(end(), x); }
};
struct Machine05fce4 { char pad0[328]; Stack05fce4 stack; };
/* the values built here: script value base, then the typed payload */
struct Value05fce4 {
    void *vt;
    int tag;
    Value05fce4(void *v) : vt(v), tag(0) {}
    ~Value05fce4() { SwgVariableBase_base_dtor(this); }
    static void *operator new(unsigned n) { return swgE::swg12ObjectNew(n); }
    static void operator delete(void *p) { swgE::swg12ObjectDelete(p); }
};
struct Integer05fce4 : Value05fce4 { int value; Integer05fce4(int v) : Value05fce4(ASIntegerVtable), value(v) {} };
struct Float05fce4 : Value05fce4 { double value; Float05fce4(double v) : Value05fce4(ASFloatVtable), value(v) {} };
void ASContextBinaryOperator(char *self, Operator05fce4 op) {
    Stack05fce4 &stack = ((Machine05fce4 *)self)->stack;
    Handle05fce4 right = stack.back(); stack.pop_back();
    Handle05fce4 left = stack.back(); stack.pop_back();
    int leftKind = left->kind();
    int rightKind = right->kind();
    if (leftKind != 7 && rightKind == 7) {
        Handle05fce4 value(new swgE::swg12StringValue(left->toString()));
        (value.get()->*op)(right.get());
        stack.push_back(value);
    } else if (leftKind == 5 && rightKind == 6) {
        Handle05fce4 value(new Float05fce4(left->toNumber()));
        (value.get()->*op)(right.get());
        stack.push_back(value);
    } else if (leftKind == 5 && rightKind == 5
               && ((OperatorWords05fce4 *)&op)->entry == 120 && ((OperatorWords05fce4 *)&op)->adjust == kASMethodDivideAdjust) {
        Handle05fce4 value(new Float05fce4(left->toNumber()));
        (value.get()->*op)(right.get());
        stack.push_back(value);
    } else if (leftKind == 3) {
        Handle05fce4 value(new Integer05fce4(0));
        (value.get()->*op)(right.get());
        stack.push_back(value);
    } else {
        Handle05fce4 value(left->clone());
        (value.get()->*op)(right.get());
        stack.push_back(value);
    }
}

}
}

/* ---- w60: functions written after the first pass ---- */
namespace swgW60 {
extern "C" {
extern char ASFunctionVtable[];
void WordVectorDestruct(void *);
void ASSObject_base_dtor(void *) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");

/* @implements 0x063068 us _ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD1Ev
   WHAT IT DOES: stores the vtable address ASFunctionVtable into the object, destroys the sub-object at +32 with WordVectorDestruct, then runs the base destructor ASSObject_base_dtor on the object.
   HOW: derived destructor that sets the vtable, a member whose destructor calls WordVectorDestruct and a base whose destructor calls ASSObject_base_dtor (the base gives the landing pad around the member destructor); same pattern as ASString_dtor.
   WAITS: no
   entry: a0 = object; exit: none */
struct Base063068 {
    void *vt; int pad[7];
    ~Base063068() { ASSObject_base_dtor(this); }
};
struct Mem063068 {
    int p;
    ~Mem063068() { WordVectorDestruct(this); }
};
struct Der063068 : Base063068 {
    Mem063068 m;
    ~Der063068() { vt = ASFunctionVtable; }
};
void ASFunction_dtor(char *s) __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE8FunctionD1Ev");
void ASFunction_dtor(char *s) {
    ((Der063068 *)s)->~Der063068();
}

extern const char *MovieGetString(void *, int, int) __asm__("_ZN3swg5Movie9GetStringEii");
void SwgStringFromChars(void *, const char *, void *);
void SwgStringCopy(void *, void *) throw();
struct EmptyAlloc064454 { ~EmptyAlloc064454() {} };
struct Str064454 {
    char *p;
    Str064454(const char *s, EmptyAlloc064454 &a) { SwgStringFromChars(this, s, &a); }
    Str064454(const Str064454 &o) { SwgStringCopy(this, (void *)&o); }
};
struct Owner064454 { int vtable, movie; };
struct Item064454 {
    int vtable, tag;
    unsigned char flag;
    Owner064454 *owner;
    int idx;
    int names;
    Str064454 *shared;
    Str064454 inl;
};
/* @implements 0x064454 us ASStringToString
   WHAT IT DOES: returns by value the name of an item: the embedded string at +28 when the item is flagged, the shared string at +24 when it has no table index, otherwise the string looked up in the owner's table at the index.
   HOW: three separate returns (cross-jumping merges the two copy constructions only after register allocation, which is what puts a1 = item + 28 in the jump's delay slot); the flag is an unsigned char (lbu); the lookup builds a string from the table's C string with an empty-destructor allocator at sp+0.
   WAITS: no
   entry: a0 = result string, a1 = item; exit: v0 = a0 */
Str064454 ASStringToString(Item064454 *o) {
    if (o->flag) {
        return Str064454(o->inl);
    }
    int idx = o->idx;
    if (idx == -1) {
        return Str064454(*o->shared);
    }
    EmptyAlloc064454 a;
    return Str064454(MovieGetString((void *)o->owner->movie, 7, idx), a);
}

extern char kSwgStringTerminal[];
int MovieControllerGetLabelFrame(void *, char *) __asm__("_ZN3swg15MovieController13GetLabelFrameEi");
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
/* @implements 0x06b624 us ASContextFrameFromValue
   WHAT IT DOES: for a value whose kind (slot 6) is 7 (string) and a non-null out, takes the value's text (slot 21, a string returned by value), writes the byte kSwgStringTerminal at the end of its data and hands the data to MovieControllerGetLabelFrame with out, returning that result; for any other kind returns the value's count (slot 23) minus one; -1 when out is null.
   HOW: the string temporary has a destructor (SwgStringRelease), which gives the landing pad; every virtual call re-reads the value through the pointer.
   WAITS: no
   entry: a1 = out, a2 = pointer to the value; exit: v0 = result */
int ASContextFrameFromValue(void *self, void *out, Val06b624 **pp) {
    int r = -1;
    if ((*pp)->kind() == 7) {
        if (out) {
            Str06b624 s = (*pp)->text();
            s.p[*(int *)(s.p - 12)] = kSwgStringTerminal[0];
            r = MovieControllerGetLabelFrame(out, s.p);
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
static inline void swg04DrawNumber(PictureTable *self, PictureTarget *target, const PictureItem *item, int index, int arg, DrawState *state) {
    PictureDraw draw;
    draw.id = ParseInt(self->items[index]->name);
    draw.colour = item->colour;
    draw.blend = item->blend;
    target->draw(&draw, arg, state);
}

/* @implements 0x04de10 us AnCSwgCallBackDrawPicture
   WHAT IT DOES: draws one picture item of a movie. When the table has a hook object it is told the item's blend and depth and offered the picture with its position and tinted colour (each byte over 255, times the state's tint); when there is none or it declines, a 24-byte draw record with the number the picture's name spells, its blend and colour goes to the target's slot 10.
   HOW: the record is written in both arms, with and without a hook; the compiler joins their tails.
   WAITS: no
   entry: a0 = picture table, a1 = target, a2 = unused, a3 = item, t0 = argument passed on, t1 = drawing state; exit: none */
void AnCSwgCallBackDrawPicture(PictureTable *self, PictureTarget *target, int unused, const PictureItem *item, int arg, DrawState *state) {
    unsigned hooked = (unsigned)self->hook;
    int index = item->index;
    if (hooked) {
        PictureHook *hook = (PictureHook *)hooked;
        hook->blend = item->blend;
        hook->depth = (int)state->m[3];
        if (hook->draw(self->items[index], state->x, state->y,
                       item->colour.r / 255.0f * state->tint[0], item->colour.g / 255.0f * state->tint[1],
                       item->colour.b / 255.0f * state->tint[2], item->colour.a / 255.0f * state->tint[3])) return;
        swg04DrawNumber(self, target, item, index, arg, state);
    } else {
        swg04DrawNumber(self, target, item, index, arg, state);
    }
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
void HandleCopy(void *, const void *) throw() __asm__("SwgHandleCopy");
void HandleDestroy(void *) __asm__("SwgHandleDestruct");
unsigned CpuSuspendIntr() __asm__("sceKernelCpuSuspendIntr");
void CpuResumeIntr(unsigned) __asm__("sceKernelCpuResumeIntr");
void VariableBaseDtor(void *) throw() __asm__("_ZN3swg12VariableBaseD2Ev");
void ThrowOutOfRange(const char *) __asm__("_ZSt20__throw_out_of_rangePKc");
void SObjectDtor(void *) throw() __asm__("_ZN3swg9ASContextIN3stx11lwallocatorIcLi0EEEE7SObjectD2Ev");
void IntVectorDtor(void *) throw() __asm__("WordVectorDestructUnwind");
void IntVectorBaseDtor(void *) throw() __asm__("WordVectorDestruct");
void ElementVectorBaseDtor(void *) throw() __asm__("HandleVectorDestruct");
void DestroyHandles(void *, void *, int) __asm__("HandleRangeDestroy");
void HookMapCtor(void *, const void *, const void *) __asm__("ASHookMapConstruct");
void ClipVectorDtor(void *) throw() __asm__("SwgClipVectorDestruct");
void LevelMapCtor(void *, const void *, const void *) __asm__("ASLevelMapConstruct");
void TreeNext(void *) throw() __asm__("RbTreeIteratorIncrement");
struct TreeNode;
TreeNode *RebalanceForErase(TreeNode *, TreeNode *&, TreeNode *&, TreeNode *&) __asm__("RbTreeRebalanceForErase");
void *DynamicCast(const void *, const void *, const void *, int) throw() __asm__("__dynamic_cast") __attribute__((pure));
extern "C" {
extern char ASNullVtable[], ASUndefinedVtable[], ASBooleanVtable[], ASIntegerVtable[], ASFloatVtable[], ASStringVtable[];
extern char ASSObjectVtable[], ASMovieClipVtable[], ASStackPosValueVtable[], ASFunctionVtable[], ASPropertyHandlerVtable[], ASSoundObjectVtable[], ASArrayVtable[];
extern char kSwgStringTerminal[], kSwgStringSubstrName[], kASNameSWG[], kASUnnamedClipFormat[], kASTextEmpty[], kASPathDot[], kASNewObjectWarning[], g_swgEmptyStringRep[];
extern const char *kASClipPropertyNames[];
extern unsigned char g_asComparableKinds[14][14];
extern char kASEqualMethod[], kASLessMethod[], kASGreaterMethod[];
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
void StrFromChars(Str *, const char *, const CharAllocator *) __asm__("SwgStringFromChars");
void StrCopy(Str *, const Str *) __asm__("SwgStringCopy");
void StrSubstring(Str *, const Str *, unsigned, unsigned) __asm__("SwgStringFromPart");
void StrRelease(void *) __asm__("SwgStringRelease");

/* the counted string: a pointer to the characters, with length at -12 and count at -4 */
struct Str {
    char *p;
    void unshare() __asm__("SwgStringLeakHard");
    char &operator[](unsigned i) { if (((int *)p)[-1] >= 0) unshare(); return p[i]; }
    Str() throw() {
        char *rep = g_swgEmptyStringRep;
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
    const char *c_str() const { p[length()] = kSwgStringTerminal[0]; return p; }
    Str substr(unsigned pos, unsigned n) const {
        if (pos > length()) ThrowOutOfRange(kSwgStringSubstrName);
        return Str(*this, pos, n);
    }
    Str &operator=(const Str &o) __asm__("SwgStringAssign");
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
enum HandleCounted { handleCounted };
struct VarHandle {
    Variable *object;
    int *refs;
    VarHandle() { CountAllocator g; object = 0; refs = 0; }
    VarHandle(void *p) {
        CountAllocator g;
        object = (Variable *)p;
        refs = 0;
        if (p) { refs = (int *)HeapAlloc(4); *refs = 1; }
    }
    VarHandle(HandleOutOfLine, void *p) { HandleInit(this, p); }
    /* the first handle of a new object: the count is written through the handle's own pointer */
    VarHandle(HandleCounted, void *p) {
        CountAllocator g;
        object = (Variable *)p;
        refs = 0;
        if (p) { refs = (int *)HeapAlloc(4); *refs = 1; }
    }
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
    NameInsert insertUnique(const Str &s) __asm__("SwgNameSetInsertUnique");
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
int FindName(void *movie, int kind, const char *name) __asm__("_ZN3swg5Movie8FindNameEiPKc");
int NameToId(void *movie, int name) __asm__("GetMovieNameId");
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
    bool equal(const PropertyKey &o) const __asm__("ASMemberKeyEqual");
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
    void reserve(int n) __asm__("HandleVectorReserve");
    void grow(VarHandle *pos, const VarHandle &x) __asm__("HandleVectorInsertAux");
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
    virtual int setMember(const PropertyKey &key, VarHandle value); /* 14, says whether the member was taken */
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
    MemberIter find(const PropertyKey &k) __asm__("ASMemberMapFind");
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
struct IntVectorBase;
struct IntVector {
    int alloc;
    int *first, *last, *cap;
    IntVector(const VectorAllocator &a = VectorAllocator()) : first(0), last(0), cap(0) {}
    ~IntVector() { IntVectorDtor(this); }
    bool empty() const { return first == last; }
    operator const IntVectorBase &() const { return *(const IntVectorBase *)this; }
    void reserve(int n) __asm__("WordVectorReserve");
    void grow(int *pos, const int &v) __asm__("WordVectorInsertAux");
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
    bool empty() const { return first == last; }
    ~IntVectorBase() { IntVectorBaseDtor(this); }
};
struct IntVectorCopy : IntVectorBase {
    IntVectorCopy(const IntVectorBase &o) { if (!o.empty()) assign(o); }
    void assign(const IntVectorBase &o) __asm__("WordVectorAssign");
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
    void reserve(int n) __asm__("HandleVectorReserve");
    void grow(VarHandle *pos, const VarHandle &x) __asm__("HandleVectorInsertAux");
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
struct swg06Key;
struct ClipEntry {
    PropertyKey key;
    VarHandle object;
    ClipEntry() : object(handleOutOfLine, 0) {}
    ClipEntry(PropertyKey k, VarHandle o) : key(k), object(o) {}
    ClipEntry(swg06Key k, VarHandle o);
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
    ClipIter lowerBound(Clip *const &k) __asm__("SwgClipMapLowerBound");
    ClipIter insertUnique(ClipIter pos, const ClipPair &v) __asm__("SwgClipMapInsertHint");
    ClipIter find(Clip *const &k) __asm__("SwgClipMapFind");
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
    LevelIter lowerBound(Clip *const &k) __asm__("ASLevelMapLowerBound");
    LevelIter insertUnique(LevelIter pos, const LevelPair &v) __asm__("ASLevelMapInsertHint");
    LevelIter find(Clip *const &k) __asm__("ASLevelMapFind");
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
    void resize(unsigned n, Clip *const &v = 0) __asm__("SwgClipVectorResize");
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

VarHandle LookupVariable(ASContext *vm, const PropertyKey &key) __asm__("ASContextFindVariable");
int CallFunction(ASContext *vm, VarHandle self, ASFunction *fn, int ret, bool pushSelf) __asm__("ASContextEnterFunction");
int CallObject(ASContext *vm, int arg, VarHandle fn, VarHandle self) __asm__("ASContextNewInternal");
void PlayClip(Clip *clip, int on) __asm__("_ZN3swg15MovieController7ReleaseEb");
int PrintTrace(const char *, ...) __asm__("iprintf");
typedef bool (Variable::*Compare)(Variable *);
Str operator+(const char *a, const Str &b) __asm__("SwgStringConcatChars");
Str operator+(const Str &a, const Str &b) __asm__("SwgStringConcat");
int FormatText(char *, const char *, ...) __asm__("sprintf");
void MakePropertyKey(PropertyKey *key, ASContext *vm, const char *name) __asm__("ASMemberKeyFromName");
void ContextStart(ASContext *vm) __asm__("ASContextStartMovie");
/* the key a value names in an object: a clip's numbered properties are looked up by their built-in names */
static inline PropertyKey memberKey(ASContext *vm, Variable *object, const VarHandle &name) {
    if (object->kind() == 10 && name->kind() != 7) {
        int i = name->toInteger();
        if ((unsigned)i < 20) return PropertyKey(vm, kASClipPropertyNames[i]);
    }
    return name->toKey(vm);
}
extern "C" {

/* the values the simplest pushes make: the word after the vtable is the object's prototype, a pointer */
struct swg04ValueBase {
    void *vt;
    void *prototype;
    swg04ValueBase(void *v) : vt(v), prototype(0) {}
    ~swg04ValueBase() { VariableBaseDtor(this); }
    static void *operator new(unsigned n) { CharAllocator g; unsigned *p = (unsigned *)HeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { CharAllocator g; HeapFree((char *)p - 4); }
};
struct swg04Null : swg04ValueBase { swg04Null() : swg04ValueBase(ASNullVtable) {} };
struct swg04Undefined : swg04ValueBase { swg04Undefined() : swg04ValueBase(ASUndefinedVtable) {} };
struct swg04Boolean : swg04ValueBase { bool value; swg04Boolean(bool v) : swg04ValueBase(ASBooleanVtable), value(v) {} };
struct swg04Integer : swg04ValueBase { int value; swg04Integer(int v) : swg04ValueBase(ASIntegerVtable), value(v) {} };
struct swg04Float : swg04ValueBase { double value; swg04Float(double v) : swg04ValueBase(ASFloatVtable), value(v) {} };
/* a handle around a new object; the count is written through the handle's own pointer */
struct swg04NewHandle {
    Variable *object;
    int *refs;
    swg04NewHandle(void *p) {
        CountAllocator g;
        object = (Variable *)p;
        refs = 0;
        if (p) { refs = (int *)HeapAlloc(4); *refs = 1; }
    }
    ~swg04NewHandle() { HandleReset(this); }
    const VarHandle &handle() const { return *(const VarHandle *)this; }
};

/* @implements 0x0529a4 us ASContextPushNull
   WHAT IT DOES: pushes a null value onto the machine's operand stack.
   HOW: push_back of a temporary handle around a new null value. The word after the vtable has the vtable word's type, void *, so its store waits for that one; the handle writes the count through its own pointer.
   entry: a0 = machine; exit: none */
void ASContextPushNull(ASContext *vm) { vm->stack.push_back(swg04NewHandle(new swg04Null).handle()); }

/* @implements 0x052a5c us ASContextPushUndefined
   WHAT IT DOES: pushes an undefined value onto the machine's operand stack.
   HOW: as ASContextPushNull with a new undefined value.
   entry: a0 = machine; exit: none */
void ASContextPushUndefined(ASContext *vm) { vm->stack.push_back(swg04NewHandle(new swg04Undefined).handle()); }

/* @implements 0x052b54 us ASContextPushBoolean
   WHAT IT DOES: pushes a boolean value onto the machine's operand stack.
   HOW: as ASContextPushNull with a new boolean.
   entry: a0 = machine, a1 = value; exit: none */
void ASContextPushBoolean(ASContext *vm, bool v) { vm->stack.push_back(swg04NewHandle(new swg04Boolean(v)).handle()); }

/* @implements 0x052c1c us ASContextPushNumber
   WHAT IT DOES: pushes a number onto the machine's operand stack.
   HOW: as ASContextPushNull with a new float (a double).
   entry: a0 = machine, a2/a3 = value; exit: none */
void ASContextPushNumber(ASContext *vm, double v) { vm->stack.push_back(swg04NewHandle(new swg04Float(v)).handle()); }

/* @implements 0x052cf4 us ASContextPushInteger
   WHAT IT DOES: pushes an integer onto the machine's operand stack.
   HOW: as ASContextPushNull with a new integer.
   entry: a0 = machine, a1 = value; exit: none */
void ASContextPushInteger(ASContext *vm, int v) { vm->stack.push_back(swg04NewHandle(new swg04Integer(v)).handle()); }

/* The values these actions push. The allocator's size word is set before the heap call and stored
   after it, so it lives across the call. */
static inline void *swg06NewValue(unsigned n) {
    CharAllocator g;
    unsigned size = n + 4;
    unsigned *block = (unsigned *)HeapAlloc(size);
    *block = size;
    return block + 1;
}
struct Swg06Boolean : ASBoolean {
    Swg06Boolean(bool v) : ASBoolean(v) {}
    static void *operator new(unsigned n) { return swg06NewValue(n); }
};
struct Swg06Integer : ASInteger {
    Swg06Integer(int v) : ASInteger(v) {}
    static void *operator new(unsigned n) { return swg06NewValue(n); }
};
/* undefined and string values: the word after the vtable is no int, since its store passes the int stores beside it */
struct swg06Value {
    void *vt;
    long tag;
    swg06Value(void *v) : vt(v), tag(0) {}
    ~swg06Value() { VariableBaseDtor(this); }
    static void *operator new(unsigned n) { return swg06NewValue(n); }
    static void operator delete(void *p) { CharAllocator g; HeapFree((char *)p - 4); }
};
struct swg06Undefined : swg06Value { swg06Undefined() : swg06Value(ASUndefinedVtable) {} };
struct swg06Text : swg06Value {
    bool hasText;
    PropertyKey key;
    Str text;
    swg06Text(const Str &s) : swg06Value(ASStringVtable), hasText(true), text(s) {}
    swg06Text(const PropertyKey &k) : swg06Value(ASStringVtable), hasText(false), key(k) {}
};
/* a member key made from a name whose temporary string is freed by a call that cannot throw */
void swg06FreeText(void *, void *) throw() __asm__("SwgHeapFreeNoThrow");
struct swg06Name {
    char *p;
    swg06Name(const char *s, const CharAllocator &a = CharAllocator()) { StrFromChars((Str *)this, s, &a); }
    ~swg06Name() {
        CharAllocator g;
        char *s0 = p;
        char *s2 = s0 - 12;
        unsigned intr = CpuSuspendIntr();
        volatile int *c = (volatile int *)(s0 - 4);
        int s1 = *c;
        *c += -1;
        CpuResumeIntr(intr);
        if (s1 <= 0) swg06FreeText(s2, &g);
    }
};
/* the reference to an entry of the machine's names, cleared where the key's constructor says so */
enum swg06NameLater { swg06Later };
struct swg06NameRef {
    NameSet *set;
    const Str *key;
    swg06NameRef() : set(0), key(0) {}
    swg06NameRef(swg06NameLater) {}
    swg06NameRef(const swg06NameRef &o) : set(o.set), key(o.key) {}
    swg06NameRef(NameSet *s, const Str &n) : set(s) {
        NameInsert r = s->insert(n);
        key = &((NameNode *)r.first.node)->value;
    }
    swg06NameRef &operator=(const swg06NameRef &o) { set = o.set; key = o.key; return *this; }
};
struct swg06Key {
    ASContext *owner;
    int id;
    swg06NameRef name;
    swg06Key() : owner(0), id(-1) {}
    swg06Key(ASContext *o, int i) : owner(o), id(i) {}
    swg06Key(ASContext *o, const char *s) : name(swg06Later) {
        owner = o;
        void *movie = o->movie;
        name.set = 0;
        name.key = 0;
        id = FindName(movie, 7, s);
        if (id == -1) name = swg06NameRef(&owner->names, (const Str &)swg06Name(s));
    }
    int equal(const PropertyKey &o) const __asm__("ASMemberKeyEqual");
    const PropertyKey &key() const { return *(const PropertyKey *)this; }
};
inline ClipEntry::ClipEntry(swg06Key k, VarHandle o) : key(k.key()), object(o) {}
/* a handle around a new value; the count is written through the handle's own pointer */
struct swg06NewHandle {
    Variable *object;
    int *refs;
    swg06NewHandle(void *p) {
        CountAllocator g;
        object = (Variable *)p;
        refs = 0;
        if (p) { refs = (int *)HeapAlloc(4); *refs = 1; }
    }
    ~swg06NewHandle() { HandleReset(this); }
    const VarHandle &handle() const { return *(const VarHandle *)this; }
};
/* the slots of a script value that take or give such a key */
struct swg06Object {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual int kind();                                             /* 6 */
    virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11(); virtual void v12();
    virtual VarHandle getMember(const swg06Key &key);               /* 13 */
    virtual int setMember(const swg06Key &key, VarHandle value);    /* 14 */
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual swg06Key toKey(ASContext *vm);                          /* 20 */
    virtual void v21(); virtual void v22();
    virtual int toInteger();                                        /* 23 */
};
static inline swg06Object *swg06View(const VarHandle &h) { return (swg06Object *)h.object; }
/* the key a value names in an object: a clip's numbered properties are looked up by their built-in names */
static inline swg06Key swg06MemberKey(ASContext *vm, swg06Object *object, const VarHandle &name) {
    if (object->kind() == 10 && swg06View(name)->kind() != 7) {
        int i = swg06View(name)->toInteger();
        if ((unsigned)i < 20) return swg06Key(vm, kASClipPropertyNames[i]);
    }
    return swg06View(name)->toKey(vm);
}

/* @implements 0x05280c us ASContextPushConstant
   WHAT IT DOES: pushes a string value that is given by the movie's id for it: the object keeps the key (machine, id) and an empty text.
   HOW: the key is a temporary copied into the new string value; the empty string shares the static empty rep, counted up with interrupts off inside a throw() constructor. The handle writes the count through its own pointer.
   WAITS: no
   entry: a0 = machine, a1 = name id; exit: none */
void ASContextPushConstant(ASContext *vm, int id) {
    vm->stack.push_back(swg06NewHandle(new swg06Text(PropertyKey(vm, id))).handle());
}

/* @implements 0x052dfc us ASContextStackSwap
   WHAT IT DOES: swaps the two values on top of the operand stack.
   HOW: pops both, pushes the first popped, then the second.
   entry: a0 = machine; exit: none */
void ASContextStackSwap(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(a);
    stack.push_back(b);
}

/* @implements 0x052f84 us ASContextGetVariable
   WHAT IT DOES: replaces the name on top of the operand stack with the value of the variable it names.
   HOW: pops the name, makes the member key from it (slot 20), looks it up with ASContextFindVariable and pushes the handle that returns.
   entry: a0 = machine; exit: none */
void ASContextGetVariable(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    stack.push_back(LookupVariable(vm, name->toKey(vm)));
}

/* @implements 0x0540a0 us ASContextEnumerate
   WHAT IT DOES: replaces the name on top of the operand stack with the member names of the object it refers to: resolves the variable (slot 25), pops it and has it enumerate itself onto the stack (slot 18).
   entry: a0 = machine; exit: none */
void ASContextEnumerate(ASContext *vm) {
    vm->getVariable();
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    h->enumerate(&stack);
}

/* @implements 0x05414c us ASContextEnumerate2
   WHAT IT DOES: like ASContextEnumerate with the object's slot 19.
   entry: a0 = machine; exit: none */
void ASContextEnumerate2(ASContext *vm) {
    vm->getVariable();
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    h->enumerateValues(&stack);
}

/* @implements 0x052720 us ASContextLeaveScope
   WHAT IT DOES: leaves the innermost scope and returns the clip of the scope that is current again (slot 9).
   entry: a0 = machine; exit: v0 = clip */
Clip *ASContextLeaveScope(ASContext *vm) {
    HandleList &scopes = vm->scopes;
    scopes.pop_back();
    return scopes.back()->clip();
}

/* the checked cast as a plain word: retail guesses nothing about the result, as it would about a pointer */
unsigned swg05DynamicCast(const void *, const void *, const void *, int) throw() __asm__("__dynamic_cast") __attribute__((pure));

/* @implements 0x051df8 us ASContextRemoveSprite
   WHAT IT DOES: pops a value and, when it is a movie clip, starts that clip playing (MovieControllerRelease with 1).
   HOW: the null test and the cast's result are joined in one condition; the result is a plain word, so the call is laid out of line.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextRemoveSprite(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    unsigned clip;
    if (h.object != 0 && (clip = swg05DynamicCast(h.object, VariableTypeInfo, MovieClipTypeInfo, 0)) != 0)
        PlayClip(((Variable *)clip)->clip(), 1);
}

/* @implements 0x0524dc us ASContextSetTarget2
   WHAT IT DOES: pops a name, looks the variable up, and when it stands for a movie clip makes that clip the current scope (slot 10); returns the clip.
   entry: a0 = machine; exit: v0 = clip or null */
Clip *ASContextSetTarget2(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle v = LookupVariable(vm, name->toKey(vm));
    Clip *c = v->clip();
    if (c) vm->enterClip(c);
    return c;
}

/* @implements 0x0525f4 us ASContextWith
   WHAT IT DOES: opens a "with" scope: pops a value and pushes it on the scope chain when it is an object with members, else pushes the current scope again; returns the value's clip (slot 9).
   HOW: the null test and the cast's result, a plain word, are joined in one condition as in ASContextRemoveSprite.
   WAITS: no
   entry: a0 = machine; exit: v0 = clip */
Clip *ASContextWith(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    if (h.object == 0 || swg05DynamicCast(h.object, VariableTypeInfo, SObjectTypeInfo, 0) == 0) vm->scopes.push_back(vm->scopes.back());
    else vm->scopes.push_back(h);
    return h->clip();
}

/* @implements 0x055bc0 us ASContextNewMethod
   WHAT IT DOES: pops a function value and an object and calls the one on the other through ASContextNewInternal, both handles passed by value; returns its result.
   entry: a0 = machine, a1 = argument for ASContextNewInternal; exit: v0 = result */
int ASContextNewMethod(ASContext *vm, int arg) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    return CallObject(vm, arg, a, b);
}

/* The objects these actions make. The word after the vtable is the object's prototype, a pointer like the vtable, so
   its store waits for that one. */
struct swg07Value {
    void *vt;
    void *prototype;
    swg07Value(void *v) : vt(v), prototype(0) {}
    ~swg07Value() { VariableBaseDtor(this); }
    static void *operator new(unsigned n) { CharAllocator g; unsigned *p = (unsigned *)HeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { CharAllocator g; HeapFree((char *)p - 4); }
};
struct swg07Undefined : swg07Value { swg07Undefined() : swg07Value(ASUndefinedVtable) {} };
struct swg07Integer : swg07Value { int value; swg07Integer(int v) : swg07Value(ASIntegerVtable), value(v) {} };
/* the same, its size word worked out before the block is asked for */
struct swg08Integer : swg07Integer {
    swg08Integer(int v) : swg07Integer(v) {}
    static void *operator new(unsigned n) { return swg06NewValue(n); }
};
/* a handle around a new object; the count is written through the handle's own pointer */
struct swg08NewHandle {
    Variable *object;
    int *refs;
    swg08NewHandle(void *p) {
        CountAllocator g;
        object = (Variable *)p;
        refs = 0;
        if (p) { refs = (int *)HeapAlloc(4); *refs = 1; }
    }
    ~swg08NewHandle() { HandleReset(this); }
    const VarHandle &handle() const { return *(const VarHandle *)this; }
};

/* the counted string as the library writes it: the record in front of the characters gives itself back, which cannot throw */
void swg07FreeText(void *record, void *allocator) throw() __asm__("SwgHeapFreeNoThrow");
static inline int swg07AddAtomic(volatile int *count, int change) {
    unsigned intr = CpuSuspendIntr();
    int old = *count;
    *count += change;
    CpuResumeIntr(intr);
    return old;
}
struct swg07TextRecord {
    unsigned length, capacity;
    int refs;
    bool isLeaked() const { return refs < 0; }
    void dispose(const CharAllocator &a) { if (swg07AddAtomic(&refs, -1) <= 0) swg07FreeText(this, (void *)&a); }
};
struct swg07Text {
    char *p;
    swg07Text(const char *s, const CharAllocator &a = CharAllocator()) { StrFromChars((Str *)this, s, &a); }
    swg07Text(const swg07Text &o) { StrCopy((Str *)this, (const Str *)&o); }
    swg07Text(const swg07Text &o, unsigned pos, unsigned n) { StrSubstring((Str *)this, (const Str *)&o, pos, n); }
    ~swg07Text() { CharAllocator g; record()->dispose(g); }
    swg07TextRecord *record() const { return (swg07TextRecord *)(p - 12); }
    unsigned length() const { return record()->length; }
    const char *c_str() const { p[length()] = kSwgStringTerminal[0]; return p; }
    swg07Text substr(unsigned pos, unsigned n) const {
        if (pos > length()) ThrowOutOfRange(kSwgStringSubstrName);
        return swg07Text(*this, pos, n);
    }
    const Str &str() const { return *(const Str *)this; }
    void leakHard() __asm__("SwgStringLeakHard");
    void leak() { if (!record()->isLeaked()) leakHard(); }
    char &operator[](unsigned i) { leak(); return p[i]; }
};
struct swg07String : swg07Value {
    bool hasText;
    PropertyKey key;
    swg07Text text;
    swg07String(const swg07Text &s) : swg07Value(ASStringVtable), hasText(true), text(s) {}
    static void *operator new(unsigned n) { return swg06NewValue(n); }
};
/* a value seen as the giver of its text (slot 21) */
struct swg07TextSource {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20();
    virtual swg07Text toString();               /* 21 */
};
static inline swg07TextSource *swg07TextOf(const VarHandle &h) { return (swg07TextSource *)h.object; }
/* a member name looked up for a call; its text, when the movie does not know it, goes into the machine's own names */
struct swg08NamedKey {
    ASContext *owner;
    int id;
    NameRef name;
    swg08NamedKey(ASContext *o, const char *s) : owner(o) {
        id = FindName(o->movie, 7, s);
        if (id == -1) name = NameRef(&owner->names, swg07Text(s).str());
    }
    const PropertyKey &key() const { return *(const PropertyKey *)this; }
};
/* the same key with the movie taken first */
struct swg08MovieKey {
    ASContext *owner;
    int id;
    NameRef name;
    swg08MovieKey(ASContext *o, const char *s) : owner(o) {
        void *movie = o->movie;
        id = FindName(movie, 7, s);
        if (id == -1) name = NameRef(&owner->names, swg07Text(s).str());
    }
    const PropertyKey &key() const { return *(const PropertyKey *)this; }
};

/* the machine's clip map with the library's plain iterator */
struct swg08ClipIter {
    TreeNode *node;
    swg08ClipIter(TreeNode *n) : node(n) {}
    swg08ClipIter(const swg08ClipIter &o) : node(o.node) {}
    ClipPair *operator->() const { return &((ClipNode *)node)->value; }
    bool operator==(const swg08ClipIter &o) const { return node == o.node; }
};
struct swg08ClipMap {
    int alloc;
    TreeNode *header;
    int count;
    swg08ClipIter lowerBound(Clip *const &k) __asm__("SwgClipMapLowerBound");
    swg08ClipIter insertUnique(swg08ClipIter pos, const ClipPair &v) __asm__("SwgClipMapInsertHint");
    swg08ClipIter insert(swg08ClipIter pos, const ClipPair &v) { return insertUnique(pos, v); }
    swg08ClipIter end() { return swg08ClipIter(header); }
    ClipEntry &operator[](Clip *const &k) {
        swg08ClipIter i = lowerBound(k);
        if (i == end() || clipLess(k, i->first)) i = insert(i, ClipPair(k, ClipEntry()));
        return i->second;
    }
};
static inline swg08ClipMap &swg08Clips(ASContext *vm) { return (swg08ClipMap &)vm->clips; }
int swg08SameKey(const PropertyKey &a, const PropertyKey &b) __asm__("ASMemberKeyEqual");

/* the iterators a full vector's end() makes from its own "last" field, and the growing insert that takes them */
struct swg07IntIter { int *current; explicit swg07IntIter(int *const &p) : current(p) {} };
struct swg07HandleIter { VarHandle *current; explicit swg07HandleIter(VarHandle *const &p) : current(p) {} };
void swg07GrowInts(void *vector, swg07IntIter pos, const int &x) __asm__("WordVectorInsertAux");
void swg07GrowHandles(void *vector, swg07HandleIter pos, const VarHandle &x) __asm__("HandleVectorInsertAux");
static inline void swg07PushInt(IntVector &v, const int &x) {
    if (v.last != v.cap) { new (v.last) int(x); ++v.last; }
    else swg07GrowInts(&v, swg07IntIter(v.last), x);
}
/* a script object's empty member map: the header's colour is an enumeration */
enum swg07Colour { swg07Red };
struct swg07Header { swg07Colour colour; swg07Header *parent, *left, *right; };
struct swg07Members {
    int alloc;
    swg07Header *header;
    int count;
    int compare;
    swg07Members() : header(0) {
        { NodeAllocator g; header = (swg07Header *)HeapAlloc(40); }
        count = 0;
        header->colour = swg07Red;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
/* the script object, named by its out-of-line destructor (0x04e8d8), which does the base's work too */
struct SwgObjectValue : swg07Value {
    swg07Members members;
    SwgObjectValue() : swg07Value(ASSObjectVtable) {}
    ~SwgObjectValue() throw();
    static void *operator new(unsigned n) { return swg06NewValue(n); }
};
typedef SwgObjectValue swg07Object;
static inline void swg07PushElement(ElementVector &v, const VarHandle &x) {
    if (v.last != v.cap) { new (v.last) VarHandle(x); ++v.last; }
    else swg07GrowHandles(&v, swg07HandleIter(v.last), x);
}
static inline void swg07ArrayAdd(ASArray *array, VarHandle v) { swg07PushElement(array->items, v); }
/* a parameter's name id: a little-endian word at any address */
static inline int swg07ReadWord(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24); }
/* a function and its prototype object: the vtable is set after the base has been built */
struct swg07FunctionBase : swg07Object { swg07FunctionBase() { vt = ASFunctionVtable; } };
struct swg07Function : swg07FunctionBase {
    ASContext *owner;       /* +24 */
    int entry;              /* +28 */
    IntVector params;       /* +32 */
    swg07Function(ASContext *vm, int at, int n, const unsigned char *names) : owner(vm), entry(at) {
        params.reserve(n);
        for (int i = 0; i < n; i++) {
            int name = swg07ReadWord(names);
            names += 4;
            swg07PushInt(params, name);
        }
    }
};
struct swg07FunctionCopy : swg07FunctionBase {
    ASContext *owner;
    int entry;
    IntVectorCopy params;
    swg07FunctionCopy(const swg07Function &o) : owner(o.owner), entry(o.entry), params(o.params) {}
};
struct swg07HookLess { char unused; swg07HookLess() {} };
struct swg07HookMap {
    int w[4];
    swg07HookMap(const swg07HookLess &c = swg07HookLess(), const MapAllocator &a = MapAllocator()) { HookMapCtor(this, &c, &a); }
};
struct swg07PrototypeBase : swg07Object { swg07PrototypeBase() { vt = ASPropertyHandlerVtable; } };
struct swg07Prototype : swg07PrototypeBase { swg07HookMap hooks; int w40[4]; swg07Prototype() {} };
/* the arguments of a call: made empty, room taken in a call of its own; the allocator under them has a destructor */
struct swg07ArgumentsBase {
    struct Allocator { int w; ~Allocator() {} } alloc;
    VarHandle *first, *last, *cap;
    void release(VarHandle *p, int n) { if (p) HeapFree(p); }
    swg07ArgumentsBase() : first(0), last(0), cap(0) {}
    ~swg07ArgumentsBase() { release(first, cap - first); }
};
struct swg07Arguments : swg07ArgumentsBase {
    swg07Arguments(const VectorAllocator &a = VectorAllocator()) {}
    ~swg07Arguments() { for (VarHandle *e = last, *p = first; p != e; ++p) HandleReset(p); }
    void reserve(int n) __asm__("HandleVectorReserve");
    swg07HandleIter end() { return swg07HandleIter(last); }
    void push_back(const VarHandle &x) { if (last != cap) { new (last) VarHandle(x); ++last; } else swg07GrowHandles(this, end(), x); }
    bool empty() const { return first == last; }
    const HandleVector &vector() const { return *(const HandleVector *)this; }
};

/* @implements 0x05687c us ASContextCallFunction
   WHAT IT DOES: the "call function" action: pops a name, looks the variable up and calls it as a script function with the machine's current "this" (ASContextEnterFunction); returns that function's result.
   HOW: a variable that is not a function is passed on as null, which only drops the arguments.
   WAITS: no
   entry: a0 = machine, a1 = return position; exit: v0 = position to go on at */
int ASContextCallFunction(ASContext *vm, int ret) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle value = LookupVariable(vm, name->toKey(vm));
    ASFunction *fn = (ASFunction *)castFunction(value.object);
    return CallFunction(vm, vm->self, fn, ret, false);
}

/* the counted handle, named by its out-of-line constructor (0x05daa4, SwgHandleInit): called directly, so that the
   handle's address is taken after the new object is built */
struct SwgHandle {
    Variable *object;
    int *refs;
    explicit SwgHandle(void *o);
    ~SwgHandle() { HandleReset(this); }
    const VarHandle &handle() const { return *(const VarHandle *)this; }
};
typedef SwgHandle swg06HeldValue;
static inline Variable *swg06Get(const VarHandle &h) { return h.object; }
/* pops two values and pushes what the member function says of the second popped and the first */
static inline void swg06PushCompared(ASContext *vm, Compare op) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(swg06HeldValue(new Swg06Boolean((swg06Get(b)->*op)(swg06Get(a)))).handle());
}

/* @implements 0x054358 us ASContextEquals2
   WHAT IT DOES: pops two values and pushes whether the second popped compares true against the first with slot 38 (equality).
   HOW: a member function pointer goes by value to a shared inline function; both values are reached through an inline accessor, and the pushed handle is built by a direct call of its constructor.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextEquals2(ASContext *vm) { swg06PushCompared(vm, &Variable::compare38); }

/* @implements 0x0547d0 us ASContextLess2
   WHAT IT DOES: as ASContextEquals2 with slot 39.
   HOW: as ASContextEquals2.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextLess2(ASContext *vm) { swg06PushCompared(vm, &Variable::compare39); }

/* @implements 0x0549ec us ASContextGreater
   WHAT IT DOES: as ASContextEquals2 with slot 40.
   HOW: as ASContextEquals2.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextGreater(ASContext *vm) { swg06PushCompared(vm, &Variable::compare40); }

/* the table says which pairs of kinds can be equal at all */
static inline bool swg06Equal(const VarHandle &a, const VarHandle &b) { return g_asComparableKinds[a->kind()][b->kind()] && swg06Get(a)->compare38(swg06Get(b)); }

/* @implements 0x054574 us ASContextStrictEquals
   WHAT IT DOES: the untyped equality action: pops two values and pushes whether they are equal, where the 14 by 14 table at g_asComparableKinds says which pairs of kinds can be equal at all and slot 38 of the second popped decides the rest.
   entry: a0 = machine; exit: none */
void ASContextStrictEquals(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new Swg06Boolean(swg06Equal(b, a))));
}

/* @implements 0x054c08 us ASContextAnd
   WHAT IT DOES: the logical "and" action: pops two values and pushes whether both are true (slot 22), asking the second popped first.
   HOW: the new value is allocated before the two are asked; its size word is stored between the load of the object and that of its vtable.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextAnd(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new Swg06Boolean(b->toBool() && a->toBool())));
}

/* @implements 0x054e28 us ASContextOr
   WHAT IT DOES: the logical "or" action: pops two values and pushes whether either is true (slot 22), asking the second popped first.
   HOW: as ASContextAnd.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextOr(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    VarHandle b = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new Swg06Boolean(b->toBool() || a->toBool())));
}

/* @implements 0x05508c us ASContextNot
   WHAT IT DOES: the logical "not" action: pops a value and pushes whether it is false (slot 22).
   HOW: as ASContextAnd.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextNot(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new Swg06Boolean(!a->toBool())));
}

/* @implements 0x055444 us ASContextToInteger
   WHAT IT DOES: the "to integer" action: pops a value and pushes its integer value (slot 23).
   HOW: as ASContextAnd.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextToInteger(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new Swg06Integer(a->toInteger())));
}

/* the string value "typeof" pushes. The size word in front of it and its key's id are not of the type of the other
   words, so their stores do not wait for each other. */
struct swg07KindRecord {
    unsigned length, capacity;
    int refs;
    void dispose(const CharAllocator &a) { if (swg07AddAtomic(&refs, -1) <= 0) HeapFreeNt(this, (void *)&a); }
};
/* named by its out-of-line constructor (0x05a3e8): called directly, so that the text's address is taken after its
   characters are known */
struct SwgKindText {
    char *p;
    SwgKindText(const char *s, const CharAllocator &a = CharAllocator());
    SwgKindText(const SwgKindText &o) { StrCopy((Str *)this, (const Str *)&o); }
    ~SwgKindText() { CharAllocator g; ((swg07KindRecord *)(p - 12))->dispose(g); }
};
typedef SwgKindText swg07KindText;
struct swg07KindKey { ASContext *owner; long id; NameRef name; swg07KindKey() : owner(0), id(-1) {} };
struct swg07KindString : ValueBase {
    bool hasText;
    swg07KindKey key;
    swg07KindText text;
    swg07KindString(const swg07KindText &s) : ValueBase(ASStringVtable), hasText(true), text(s) {}
    static void *operator new(unsigned n) {
        CharAllocator g;
        unsigned size = n + 4;
        long *block = (long *)HeapAlloc(size);
        *block = size;
        return block + 1;
    }
};

/* a value seen as the giver of such a text (slot 21) */
struct swg07KindSource {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20();
    virtual swg07KindText toString();           /* 21 */
};
static inline swg07KindSource *swg07KindOf(const VarHandle &h) { return (swg07KindSource *)h.object; }

/* @implements 0x0555d4 us ASContextToString
   WHAT IT DOES: the "to string" action: pops a value and pushes its text (slot 21).
   HOW: as ASContextAnd; the text is a temporary that the new value copies; its free is not declared throw().
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextToString(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new swg06Text((const Str &)swg07KindOf(a)->toString())));
}

/* @implements 0x05582c us ASContextTypeOf
   WHAT IT DOES: the "typeof" action: pops a value and pushes the name of its kind (slot 7) as a string.
   HOW: the name is asked for while the new string object is being built, by a direct call of the text's constructor, so a throw there frees the object's memory.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextTypeOf(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(VarHandle(new swg07KindString(swg07KindText(a->kindName()))));
}

/* @implements 0x05814c us ASContextStringExtract
   WHAT IT DOES: the "string extract" action: pops a count, a 1-based position and a string and pushes the part of the string from there; a position of 0 counts as the start, one past the end raises the string library's range error.
   HOW: the text and the part are temporaries of the new string object's constructor call.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextStringExtract(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle count = stack.back(); stack.pop_back();
    VarHandle start = stack.back(); stack.pop_back();
    VarHandle text = stack.back(); stack.pop_back();
    int first = start->toInteger();
    int pos = first == 0 ? 0 : first - 1;
    stack.push_back(VarHandle(new swg07String(swg07TextOf(text)->toString().substr(pos, count->toInteger()))));
}

/* @implements 0x055d80 us ASContextDelete
   WHAT IT DOES: the "delete" action: pops a member name and an object, removes that member and pushes whether it had been defined (its kind was other than 3, undefined).
   entry: a0 = machine; exit: none */
void ASContextDelete(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    PropertyKey key = name->toKey(vm);
    bool defined = object->getMember(key)->kind() != 3;
    object->deleteMember(key);
    stack.push_back(VarHandle(new swg04Boolean(defined)));
}

/* @implements 0x055fa4 us ASContextDelete2
   WHAT IT DOES: as ASContextDelete for a variable: pops a name, removes that member of the machine's current "this" object and pushes whether it had been defined.
   entry: a0 = machine; exit: none */
void ASContextDelete2(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    PropertyKey key = name->toKey(vm);
    bool defined = vm->self->getMember(key)->kind() != 3;
    vm->self->deleteMember(key);
    stack.push_back(VarHandle(new swg04Boolean(defined)));
}

/* @implements 0x056168 us ASContextInstanceOf
   WHAT IT DOES: the "instance of" action: pops a constructor and an object and pushes whether the object's __proto__.constructor is that constructor.
   entry: a0 = machine; exit: none */
void ASContextInstanceOf(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle ctor = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    VarHandle made = object->getMember(vm->keyProto)->getMember(vm->keyConstructor);
    stack.push_back(VarHandle(new swg04Boolean(ctor.object == made.object)));
}

/* @implements 0x053e2c us ASContextDefineLocal
   WHAT IT DOES: defines a local variable: takes the value from the operand stack when the flag is set, else a new undefined value; pops the name and sets that member of the machine's locals object.
   entry: a0 = machine, a1 = value is on the stack; exit: none */
void ASContextDefineLocal(ASContext *vm, bool hasValue) {
    VarHandle value;
    if (hasValue) { value = vm->stack.back(); vm->stack.pop_back(); }
    else value = VarHandle(handleCounted, new swg04Undefined);
    VarHandle name = vm->stack.back(); vm->stack.pop_back();
    vm->locals->setMember(name->toKey(vm), value);
}

/* @implements 0x0539dc us ASContextSetMember
   WHAT IT DOES: the "set member" action: pops a value, a member name and an object and sets the member. An object given as the empty string stands for the current scope; for a clip (kind 10) a number below 20 picks one of the built-in property names at kASClipPropertyNames.
   HOW: the key is a temporary of the call; the value goes by value, copied after the key is made. The key's constructor loads the movie before it clears the name.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextSetMember(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle value = stack.back(); stack.pop_back();
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    if (object->kind() == 7 && swg06View(object)->toKey(vm).equal(vm->keyEmpty)) object = vm->scopes.back();
    swg06Object *o = swg06View(object);
    o->setMember(swg06MemberKey(vm, o, name), value);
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
    virtual int setMember(const PropertyKey &key, Arg value);       /* 14 */
};
template <class Arg> static inline SetMemberOf<Arg> *swg05Members(Variable *v) { return (SetMemberOf<Arg> *)v; }
struct KeyOut { int w[4]; };
struct MemberKeyOut : KeyOut { MemberKeyOut(ASContext *vm, const char *s) { MakePropertyKey((PropertyKey *)this, vm, s); } };
extern "C" {

/* a member key under construction: the reference to the name set's entry is a small class of its own */
struct Swg10NameRef {
    NameSet *set;
    const Str *key;
    Swg10NameRef() {}
    void clear() { set = 0; key = 0; }
    Swg10NameRef(NameSet *s, const StrOut &n) : set(s) {
        NameInsert r = s->insert((const Str &)n);
        key = &((NameNode *)r.first.node)->value;
    }
    Swg10NameRef &operator=(const Swg10NameRef &o) { set = o.set; key = o.key; return *this; }
};
struct Swg10KeyInit {
    ASContext *owner;
    int id;
    Swg10NameRef name;
    Swg10KeyInit(ASContext *vm, const char *s) {
        owner = vm;
        void *movie = vm->movie;
        name.clear();
        id = FindName(movie, 7, s);
        if (id == -1) name = Swg10NameRef(&owner->names, StrOut(s));
    }
    static void *operator new(unsigned, PropertyKey *place) { return place; }
};

/* @implements 0x05e6cc us ASMemberKeyFromName
   WHAT IT DOES: builds a member key from a name: the movie's id for it, or, when the movie does not know it (-1), a reference to the entry of the machine's own name set, where it is added if missing.
   HOW: the constructor itself, built in place by a class operator new that is not throw() (no null test); ASContextSetMember and ASContextGetMember hold the same constructor inlined. Here retail calls the string destructor (SwgStringRelease).
   WAITS: no
   entry: a0 = key to build, a1 = machine, a2 = name; exit: none */
void ASMemberKeyFromName(PropertyKey *key, ASContext *vm, const char *s) {
    new (key) Swg10KeyInit(vm, s);
}

/* the counted string whose last release cannot throw */
void swg04FreeText(void *block, const void *allocator) throw() __asm__("SwgHeapFreeNoThrow");
static inline void swg04MakeText(void *text, const char *s, const CharAllocator *a) { StrFromChars((Str *)text, s, a); }
struct swg04Text {
    char *p;
    swg04Text(const char *s, const CharAllocator &a = CharAllocator()) { swg04MakeText(this, s, &a); }
    swg04Text(const swg04Text &o) { StrCopy((Str *)this, (const Str *)&o); }
    ~swg04Text() {
        CharAllocator g;
        char *text = p;
        char *block = text - 12;
        unsigned intr = CpuSuspendIntr();
        volatile int *c = (volatile int *)(text - 4);
        int before = *c;
        *c += -1;
        CpuResumeIntr(intr);
        if (before <= 0) swg04FreeText(block, &g);
    }
    const Str &str() const { return *(const Str *)this; }
};
struct swg04TextSource {
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5(); virtual void v6();
    virtual void v7(); virtual void v8(); virtual void v9(); virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19(); virtual void v20();
    virtual swg04Text toString();       /* 21 */
};
/* a member key made from a plain name */
struct swg04NameKey {
    ASContext *owner;
    int id;
    NameRef name;
    swg04NameKey(ASContext *o, const char *s) : owner(o) {
        id = FindName(o->movie, 7, s);
        if (id == -1) name = NameRef(&owner->names, swg04Text(s).str());
    }
    const PropertyKey &key() const { return *(const PropertyKey *)this; }
};

/* @implements 0x04fddc us ASVariableToKey
   WHAT IT DOES: the member key a value stands for: its text (slot 21) looked up as in ASMemberKeyFromName.
   HOW: the key is built in the result straight from the temporary text; a text the movie does not know is entered in the machine's own names.
   WAITS: no
   entry: a0 = result, a1 = value, a2 = machine; exit: v0 = result */
PropertyKey ASVariableToKey(Variable *self, ASContext *vm) { return PropertyKey(vm, ((swg04TextSource *)self)->toString().str()); }

/* @implements 0x04fc40 us ASSObjectEnumerateValues
   WHAT IT DOES: enumerates an object's members onto the operand stack: pushes a null as end mark, then the handle at +32 of every node of the member map.
   entry: a0 = object, a1 = operand stack; exit: none */
void ASSObjectEnumerateValues(SObject *self, HandleList *out) {
    out->push_back(swg04NewHandle(new swg04Null).handle());
    for (MemberIter i = self->begin(), e = self->end(); i != e; ++i) out->push_back(i->value);
}


/* a handle passed by value whose copy and destructor are both called; may_alias lets it take over the stack place of
   the handle passed before it */
struct __attribute__((may_alias)) swg05HandleArg {
    Variable *object;
    int *refs;
    swg05HandleArg(const VarHandle &o) { HandleCopy(this, &o); }
    ~swg05HandleArg() { HandleDestroy(this); }
};

/* @implements 0x050754 us AnCASContextStartMovie
   WHAT IT DOES: makes the host's extension object available to scripts, once: starts the machine (ASContextStartMovie), attaches the object at +388, wraps it in a handle and installs it as the __proto__ of a new object that becomes the member "SWG" of the global object.
   HOW: both handles passed by value are copied by the out-of-line copy constructor and share one stack place; the first is destroyed in line, the second by the out-of-line destructor. The first handle is held by reference before the second is made: that keeps the address of the second from being shared across its construction.
   WAITS: no
   entry: a0 = machine; exit: none */
void AnCASContextStartMovie(ASContext *vm) {
    if (vm->extension && !vm->extensionReady) {
        ContextStart(vm);
        vm->extension->attach(vm);
        {
            VarHandle proto(vm->extension);
            const VarHandle &prototype = proto;
            VarHandle object(new SObject);
            swg05Members<HandleArgA>(object.object)->setMember(vm->keyProto, prototype);
            swg05Members<swg05HandleArg>(vm->global.object)->setMember((const PropertyKey &)MemberKeyOut(vm, kASNameSWG), object);
        }
        vm->extensionReady = true;
    }
}

/* @implements 0x050af8 us ASContextBeginActions
   WHAT IT DOES: starts a run of actions for a clip: makes the clip the current scope (slot 10) and "this", pushes the return position -1 (slot 21), marks the bottom of the frame and gives the run a new empty locals object.
   entry: a0 = machine, a1 = clip; exit: none */
void ASContextBeginActions(ASContext *vm, Clip *clip) {
    vm->enterClip(clip);
    vm->self = vm->scopes.back();
    vm->pushInteger(-1);
    vm->frame = vm->stack.begin();
    vm->locals = VarHandle(new SObject);
}

/* @implements 0x0530a8 us ASContextSetVariable
   WHAT IT DOES: the "set variable" action: pops a value and a name and stores the value where the name is already a member, trying the locals, "this", each scope of the chain and the global object in turn; a new name goes into the current scope.
   HOW: one handle holds each lookup's result; the scope chain is taken by reference where its loop starts and used again for the last store; both iterators outlive the loop.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextSetVariable(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle value = stack.back(); stack.pop_back();
    VarHandle name = stack.back(); stack.pop_back();
    PropertyKey key = name->toKey(vm);
    VarHandle old;
    old = vm->locals->getMember(key);
    if (void *o = old.object) { vm->locals->setMember(key, value); return; }
    old = vm->self->getMember(key);
    if (void *o = old.object) { vm->self->setMember(key, value); return; }
    HandleList &scopes = vm->scopes;
    ListIter i = scopes.begin();
    ListIter e = scopes.end();
    for (; i != e; ++i) {
        old = (*i)->getMember(key);
        if (!old.isNull()) { (*i)->setMember(key, value); return; }
    }
    old = vm->global->getMember(key);
    if (void *o = old.object) { vm->global->setMember(key, value); return; }
    scopes.back()->setMember(key, value);
}

/* @implements 0x053534 us ASContextGetMember
   WHAT IT DOES: the "get member" action: pops a member name and an object and pushes the member's value, or undefined when there is none; the object and key rules are those of ASContextSetMember.
   HOW: the key is a temporary of the lookup's own statement (it takes the place of the first key at sp+80, and the result at sp+96 comes before the key's working objects).
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextGetMember(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    if (object->kind() == 7 && swg06View(object)->toKey(vm).equal(vm->keyEmpty)) object = vm->scopes.back();
    swg06Object *o = swg06View(object);
    VarHandle v = o->getMember(swg06MemberKey(vm, o, name));
    stack.push_back(!v.isNull() ? v : VarHandle(new swg06Undefined));
}

/* @implements 0x05a61c us ASContextFindVariable
   WHAT IT DOES: finds the value of a variable: the names the movie knows as "", this, _root, _level0, _parent and _global stand for the current scope, the "this" object, the root object, the parent clip's object (the root when there is none) and the global object; any other name is asked of the locals, "this", each scope of the chain and the global object in turn; an unknown name gives a new undefined value.
   HOW: the special names are compared only when the movie knows the key (id other than -1); every handle is returned by copy.
   WAITS: no
   entry: a0 = result, a1 = machine, a2 = key; exit: v0 = result */
VarHandle ASContextFindVariable(ASContext *vm, const PropertyKey &key) {
    if (key.known()) {
        if (swg08SameKey(key, vm->keyEmpty)) return vm->scopes.back();
        if (swg08SameKey(key, vm->keyThis)) return vm->self;
        if (swg08SameKey(key, vm->keyRoot)) return vm->root;
        if (swg08SameKey(key, vm->keyLevel0)) return vm->root;
        if (swg08SameKey(key, vm->keyParent)) {
            Clip *parent = toClip(vm->self.object)->parent;
            if (!parent) return vm->root;
            return swg08Clips(vm)[parent].object;
        }
        if (swg08SameKey(key, vm->keyGlobal)) return vm->global;
    }
    VarHandle v;
    v = vm->locals->getMember(key);
    if (!v.isNull()) return v;
    v = vm->self->getMember(key);
    if (!v.isNull()) return v;
    for (ListIter i(vm->scopes.head->next), e(vm->scopes.head); i != e; ++i) {
        v = (*i)->getMember(key);
        if (!v.isNull()) return v;
    }
    v = vm->global->getMember(key);
    if (!v.isNull()) return v;
    return VarHandle(new swg07Undefined);
}

/* a list position kept on the operand stack; its prototype word is the pointer of swg07Value */
struct swg07StackPos : swg07Value { ListIter pos; swg07StackPos(ListIter p) : swg07Value(ASStackPosValueVtable), pos(p) {} };

/* @implements 0x05b964 us ASContextEnterFunction
   WHAT IT DOES: enters a script function: makes its locals object, pops the argument count and that many arguments, binding each to its parameter's name; then saves the frame on the operand stack ("this" when asked for, the old frame position, the return position, the old locals and the old "this") and switches to the new ones. A null function only drops the arguments.
   HOW: the operand stack is reached through one reference taken after the locals are made; the counterpart is ASContextReturn.
   WAITS: no
   entry: a0 = machine, a1 = "this" handle (by value), a2 = function or null, a3 = return position, t0 = also push "this" for a constructor; exit: v0 = the function's first position, or a3 for a null function */
int ASContextEnterFunction(ASContext *vm, VarHandle self, ASFunction *fn, int ret, bool pushSelf) {
    VarHandle locals;
    int start = fn ? fn->entry : ret;
    if (fn) locals = VarHandle(new SObject);
    HandleList &stack = vm->stack;
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    for (int i = 0; i < n; i++) {
        if (fn) {
            const int *name = fn->params.first + i;
            locals->setMember(PropertyKey(vm, *name), stack.back());
        }
        stack.pop_back();
    }
    if (fn) {
        if (pushSelf) stack.push_back(self);
        stack.push_back(VarHandle(new swg07StackPos(vm->frame)));
        vm->frame = stack.end();
        --vm->frame;
        vm->pushInteger(ret);
        stack.push_back(vm->locals);
        vm->locals = locals;
        stack.push_back(vm->self);
        vm->self = self;
    }
    return start;
}

/* @implements 0x0591c0 us ASContextEnterClipFunction
   WHAT IT DOES: calls a script function of a clip by name with one string argument.
   HOW: finds the clip's object in the clip map (added when missing), reads the member, and when that is a function pushes the argument and the argument count 1 and enters it (ASContextEnterFunction) with return position -1.
   WAITS: no
   entry: a0 = machine, a1 = clip, a2 = function name, a3 = argument; exit: v0 = the function's first position, -1 when there is no such function */
int ASContextEnterClipFunction(ASContext *vm, Clip *clip, const char *name, const char *arg) {
    VarHandle object = swg08Clips(vm)[clip].object;
    VarHandle member = object->getMember(swg08MovieKey(vm, name).key());
    if (member.object == 0) return -1;
    ASFunction *fn = (ASFunction *)DynamicCast(member.object, VariableTypeInfo, FunctionTypeInfo, 0);
    if (fn == 0) return -1;
    HandleList &stack = vm->stack;
    stack.push_back(VarHandle(new swg07String(swg07Text(arg))));
    stack.push_back(VarHandle(new swg07Integer(1)));
    return CallFunction(vm, object, fn, -1, false);
}

/* the clip map as the library has it: the key inside an element is const, so a finished element's stack place is
   not taken over by the next one */
struct swg05ClipPair {
    Clip *const first;
    ClipEntry second;
    swg05ClipPair(Clip *const &f, const ClipEntry &s) : first(f), second(s) {}
};
struct swg05Text;
struct swg05ClipNode : TreeNode {
    swg05ClipPair value;
    swg05Text name() const;
};
struct swg05ClipIter {
    TreeNode *node;
    swg05ClipIter(TreeNode *n) : node(n) {}
    swg05ClipIter(const swg05ClipIter &o) : node(o.node) {}
    swg05ClipPair *operator->() const { return &((swg05ClipNode *)node)->value; }
    bool operator==(const swg05ClipIter &o) const { return node == o.node; }
    bool operator!=(const swg05ClipIter &o) const { return node != o.node; }
};
struct swg05ClipMap {
    int alloc;
    TreeNode *header;
    int count;
    swg05ClipIter lowerBound(Clip *const &k) throw() __asm__("SwgClipMapLowerBound");
    swg05ClipIter insertUnique(swg05ClipIter pos, const swg05ClipPair &v) __asm__("SwgClipMapInsertHint");
    swg05ClipIter find(Clip *const &k) __asm__("SwgClipMapFind");
    swg05ClipIter end() { return swg05ClipIter(header); }
    swg05ClipIter insert(swg05ClipIter pos, const swg05ClipPair &v) { return insertUnique(pos, v); }
    void eraseNode(swg05ClipIter pos) {
        TreeNode *n = RebalanceForErase(pos.node, header->parent, header->left, header->right);
        HandleReset(&((swg05ClipNode *)n)->value.second.object);
        HeapFree(n);
        --count;
    }
    void erase(swg05ClipIter pos) { eraseNode(pos); }
    ClipEntry &operator[](Clip *const &k) {
        swg05ClipIter i = lowerBound(k);
        if (i == end() || clipLess(k, i->first)) i = insert(i, swg05ClipPair(k, ClipEntry()));
        return i->second;
    }
    swg05ClipNode *nodeOf(Clip *const &k) {
        swg05ClipIter i = lowerBound(k);
        swg05ClipIter last = end();
        if (i == last || clipLess(k, i->first)) i = insert(i, swg05ClipPair(k, ClipEntry()));
        return (swg05ClipNode *)i.node;
    }
};
/* the map from a child clip to its level, in the same way; its header is a pointer to a whole node, an iterator holds
   one to its links */
struct swg05LevelPair { Clip *const first; int second; swg05LevelPair(Clip *const &f, const int &s) : first(f), second(s) {} };
struct swg05LevelNode : TreeNode { swg05LevelPair value; };
struct swg05LevelIter {
    TreeNode *node;
    swg05LevelIter(TreeNode *n) : node(n) {}
    swg05LevelIter(const swg05LevelIter &o) : node(o.node) {}
    swg05LevelPair *operator->() const { return &((swg05LevelNode *)node)->value; }
    bool operator==(const swg05LevelIter &o) const { return node == o.node; }
    bool operator!=(const swg05LevelIter &o) const { return node != o.node; }
};
struct swg05ClipLess { swg05ClipLess() {} };
struct swg05LevelMap {
    int alloc;
    swg05LevelNode *header;
    int count;
    int compare;
    swg05LevelMap(const swg05ClipLess &c = swg05ClipLess(), const MapAllocator &a = MapAllocator()) { LevelMapCtor(this, &c, &a); }
    swg05LevelIter lowerBound(Clip *const &k) __asm__("ASLevelMapLowerBound");
    swg05LevelIter insertUnique(swg05LevelIter pos, const swg05LevelPair &v) __asm__("ASLevelMapInsertHint");
    swg05LevelIter find(Clip *const &k) __asm__("ASLevelMapFind");
    swg05LevelIter end() { return swg05LevelIter(header); }
    swg05LevelIter insert(swg05LevelIter pos, const swg05LevelPair &v) { return insertUnique(pos, v); }
    int &operator[](Clip *const &k) {
        swg05LevelIter i = lowerBound(k);
        if (i == end() || clipLess(k, i->first)) i = insert(i, swg05LevelPair(k, int()));
        return i->second;
    }
    void eraseNode(swg05LevelIter pos) {
        TreeNode *n = RebalanceForErase(pos.node, header->parent, header->left, header->right);
        HeapFree(n);
        --count;
    }
    void erase(swg05LevelIter pos) { eraseNode(pos); }
};
struct swg05ClipSlot { Clip **pos; explicit swg05ClipSlot(Clip **const &p) : pos(p) {} };
struct swg05ClipVector {
    int alloc;
    Clip **first, **last, **cap;
    swg05ClipVector(const VectorAllocator &a = VectorAllocator()) : first(0), last(0), cap(0) {}
    ~swg05ClipVector() { ClipVectorDtor(this); }
    unsigned size() const { return last - first; }
    Clip *&operator[](unsigned n) { return first[n]; }
    swg05ClipSlot begin() { return swg05ClipSlot(first); }
    Clip *&at(unsigned n) { return *(begin().pos + n); }
    void resize(unsigned n, Clip *const &v = 0) __asm__("SwgClipVectorResize");
};
/* the member map of a clip object, whose nodes keep their colour as an enumeration */
enum swg05Colour { swg05Red, swg05Black };
struct swg05MemberNode { swg05Colour colour; swg05MemberNode *parent, *left, *right; };
struct swg05MemberMap {
    int alloc;
    swg05MemberNode *header;
    int count;
    int compare;
    swg05MemberMap() : header(0) {
        { NodeAllocator g; header = (swg05MemberNode *)HeapAlloc(40); }
        count = 0;
        header->colour = swg05Red;
        header->parent = 0;
        header->left = header;
        header->right = header;
    }
};
struct swg05ObjectPart : ValueBase {
    swg05MemberMap members;
    swg05ObjectPart() : ValueBase(ASSObjectVtable) {}
    static void *operator new(unsigned, void *place) { return place; }
};
/* the object part of a clip object: it gets the clip object's vtable once its member map stands; complete, it is
   destroyed by the script object's own destructor */
struct swg05ClipBase {
    void *vt;
    int words[5];
    swg05ClipBase() { new (this) swg05ObjectPart; vt = ASMovieClipVtable; }
    ~swg05ClipBase() { SObjectDtor(this); }
    static void *operator new(unsigned n) { CharAllocator g; unsigned *p = (unsigned *)HeapAlloc(n + 4); *p = n + 4; return p + 1; }
    static void operator delete(void *p) { CharAllocator g; HeapFree((char *)p - 4); }
};
/* an empty object of the level table's access; it takes over the stack place of the clip map entry made before */
struct swg05LevelGuard { ~swg05LevelGuard() {} };
struct swg05MovieClip : swg05ClipBase {
    Clip *instance;             /* +24 */
    bool flag;                  /* +28 */
    swg05ClipVector levels;     /* +32 */
    swg05LevelMap depths;       /* +48 */
    swg05MovieClip(Clip *c, bool f) : instance(c), flag(f) {}
    Clip *levelAt(unsigned n) {
        Clip *there;
        if (n < levels.size()) there = levels.at(n);
        else there = 0;
        return there;
    }
    void setLevel(unsigned n, Clip *c) {
        swg05LevelGuard g;
        if (!(n < levels.size())) levels.resize(n + 1);
        levels.at(n) = c;
        depths[c] = n;
    }
    void dropLevel(Clip *c) {
        swg05LevelIter i = depths.find(c);
        if (i != depths.end()) {
            if (levels[i->second] == c) levels[i->second] = 0;
            depths.erase(i);
        }
    }
    Variable *asVariable() { return (Variable *)this; }
};
/* the clip's link to its script object, a pointer of that object's own type */
struct swg05LinkedClip { char pad0[332]; swg05MovieClip *object; };
static inline void swg05Link(Clip *clip, Variable *object) { ((swg05LinkedClip *)clip)->object = (swg05MovieClip *)object; }

/* @implements 0x050e04 us ASContextRegisterClip
   WHAT IT DOES: gives a new clip its script object: a MovieClip object whose __proto__ is the clip class, linked from the clip (+332), entered in the clip map under its instance name (or "_mc<address>_" when it has none) and made a member of its parent's object under that name; a clip without parent becomes the root object.
   HOW: both map accesses go through one reference to the machine's clip map. The object part gets the clip object's vtable in a base constructor; the handle writes the count through its own pointer.
   WAITS: no
   entry: a0 = machine, a1 = clip; exit: none */
void ASContextRegisterClip(ASContext *vm, Clip *clip) {
    swg06NewHandle object(new swg05MovieClip(clip, false));
    swg05Link(clip, object.object);
    object.object->setMember(vm->keyProto, vm->clipClass);
    swg06Key key;
    char text[32];
    if (clip->name != -1) {
        key = swg06Key(vm, NameToId(vm->movie, clip->name));
    } else {
        FormatText(text, kASUnnamedClipFormat, clip);
        key = swg06Key(vm, text);
    }
    swg05ClipMap &clips = (swg05ClipMap &)vm->clips;
    clips[clip] = ClipEntry(key, object.handle());
    Clip *outer = clip->parent;
    Clip *parent = outer;
    if (outer) clips[parent].object->setMember(key.key(), object.handle());
    else vm->root = object.handle();
}

/* @implements 0x05099c us ASContextEnterClip
   WHAT IT DOES: makes a clip the current scope: pushes its object, looked up in the clip map (an empty entry is added when there is none), on the scope chain.
   WAITS: no
   entry: a0 = machine, a1 = clip; exit: none */
void ASContextEnterClip(ASContext *vm, Clip *clip) {
    vm->scopes.push_back(((swg05ClipMap &)vm->clips)[clip].object);
}

/* @implements 0x05152c us ASContextUnregisterClip
   WHAT IT DOES: forgets a clip that goes away: takes it out of its parent object's level tables, deletes the parent's member of its name when that still is this clip, and erases its entry from the clip map.
   HOW: the header of the clip map has the links' type, so a stored iterator may change it and it is read again for the erase.
   WAITS: no
   entry: a0 = machine, a1 = clip; exit: none */
void ASContextUnregisterClip(ASContext *vm, Clip *clip) {
    swg05ClipIter i = ((swg05ClipMap &)vm->clips).find(clip);
    if (i != ((swg05ClipMap &)vm->clips).end()) {
        Clip *parent = clip->parent;
        if (parent) {
            swg05MovieClip *p = (swg05MovieClip *)castClip(((swg05ClipMap &)vm->clips)[parent].object.object);
            p->dropLevel(clip);
            VarHandle v = p->asVariable()->getMember(i->second.key);
            if (v->clip() == clip) p->asVariable()->deleteMember(i->second.key);
        }
        ((swg05ClipMap &)vm->clips).erase(i);
    }
}

/* the counted string as this function uses it: made empty from the shared empty text (one use more of it) with an
   allocator of its own made after that; freed by a call that cannot throw; the other ways to make one are functions
   that return it */
static inline int swg05ExchangeAndAdd(volatile int *count, int change) {
    int state = CpuSuspendIntr();
    int old = *count;
    *count += change;
    CpuResumeIntr(state);
    return old;
}
struct swg05TextRecord {
    unsigned length, capacity;
    int refs;
    char *text() throw() { return (char *)(this + 1); }
    char *use() throw() { (void)swg05ExchangeAndAdd(&refs, 1); return text(); }
};
struct swg05TextPointer {
    char *p;
    swg05TextPointer(char *text, const CharAllocator &) : p(text) {}
};
/* the release: one use less, and the block goes when it was the last */
static inline void swg05DisposeText(char *text, const CharAllocator &a) {
    char *block = text - 12;
    unsigned intr = CpuSuspendIntr();
    volatile int *c = (volatile int *)(text - 4);
    int before = *c;
    *c += -1;
    CpuResumeIntr(intr);
    if (before <= 0) swg06FreeText(block, (void *)&a);
}
struct swg05Text {
    swg05TextPointer data;
    static swg05TextRecord &none() { return *(swg05TextRecord *)g_swgEmptyStringRep; }
    swg05Text() : data(none().use(), CharAllocator()) {}
    ~swg05Text() {
        CharAllocator g;
        swg05DisposeText(data.p, g);
    }
    void assign(const swg05Text &o) __asm__("SwgStringAssign");
};
swg05Text swg05TextFromChars(const char *s, const CharAllocator &a) __asm__("SwgStringFromChars");
swg05Text swg05CopyText(const Str &o) __asm__("SwgStringCopy");
swg05Text swg05Prefix(const char *front, const swg05Text &text) __asm__("SwgStringConcatChars");
swg05Text swg05Join(const swg05Text &front, const swg05Text &back) __asm__("SwgStringConcat");
inline swg05Text swg05ClipNode::name() const {
    if (value.second.key.id != -1) {
        const char *s = MovieGetString(value.second.key.owner->movie, 7, value.second.key.id);
        const CharAllocator &a = CharAllocator();
        return swg05TextFromChars(s, a);
    }
    return swg05CopyText(*value.second.key.name.key);
}

/* @implements 0x051ecc us ASContextTargetPath
   WHAT IT DOES: the "target path" action: pops a value and pushes the dotted path of its clip, built from the clip's name outwards through its parents; empty for a value that is no clip.
   HOW: each turn puts the name of one clip, with a dot ahead of it unless it is the outermost, before the path so far. The map lookup keeps the end of the map in an iterator of its own before it compares. The strings are freed by a call that cannot throw.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextTargetPath(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle h = stack.back(); stack.pop_back();
    swg05Text path;
    Clip *clip = h->clip();
    while (clip) {
        Clip *c = clip;
        clip = clip->parent;
        path.assign(swg05Join(swg05Prefix(clip == 0 ? kASTextEmpty : kASPathDot, ((swg05ClipMap &)vm->clips).nodeOf(c)->name()), path));
    }
    stack.push_back(VarHandle(new swg06Text((const Str &)path)));
}
}
/* the handle and the clip entry where retail calls their members out of line */
struct HandleOut { Variable *object; int *refs; HandleOut(void *p) { HandleInit(this, p); } ~HandleOut() { HandleDestroy(this); } };
struct HandleArgC { Variable *object; int *refs; HandleArgC(const void *o) { HandleCopy(this, o); } ~HandleArgC() { HandleDestroy(this); } };
void ClipEntryCtor(void *, const PropertyKey *, const void *) __asm__("SwgClipEntryConstruct");
void ClipEntryDtor(void *) __asm__("SwgClipEntryDestruct");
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
ClipEntryRef &ClipMapEntry(ClipMap *map, Clip *const &clip) __asm__("SwgClipMapGetOrAdd");
Clip *DuplicateClip(Clip *clip, Clip *into) __asm__("_ZN3swg15MovieController5CloneEPS0_");
void *ObjectNew(unsigned) __asm__("SwgObjectNew");
void ObjectDelete(void *) __asm__("SwgObjectDelete");
void MovieClipObjectCtor(void *, Clip *, int) __asm__("ASMovieClipConstruct");
struct MovieClipObjectOut {
    int w[16];
    static void *operator new(unsigned n) { return ObjectNew(n); }
    static void operator delete(void *p) { ObjectDelete(p); }
    MovieClipObjectOut(Clip *c, int flag) { MovieClipObjectCtor(this, c, flag); }
};

/* the cast's answer as a plain word */
unsigned swg09CastWord(const void *, const void *, const void *, int) throw() __asm__("__dynamic_cast") __attribute__((pure));

/* a value's text as the compiler's own <string> has it: one use more of the shared empty text, a pointer that carries
   the allocator; named by its out-of-line destructor (0x05db84) */
static inline int swg09ExchangeAndAdd(volatile int *count, int change) {
    int old;
    int state = CpuSuspendIntr();
    old = *count;
    *count += change;
    CpuResumeIntr(state);
    return old;
}
static inline void swg09AtomicAdd(volatile int *count, int change) { (void)swg09ExchangeAndAdd(count, change); }
struct swg09TextRecord {
    unsigned length, capacity;
    int refs;
    char *text() throw() { return (char *)(this + 1); }
    char *use() throw() { swg09AtomicAdd(&refs, 1); return text(); }
};
struct swg09TextPointer : CountAllocator {
    char *p;
    swg09TextPointer(char *text, const CountAllocator &a) : CountAllocator(a), p(text) {}
};
struct SwgCountedText {
    swg09TextPointer data;
    static swg09TextRecord &none() { return *(swg09TextRecord *)g_swgEmptyStringRep; }
    SwgCountedText() : data(none().use(), CountAllocator()) {}
    SwgCountedText(const SwgCountedText &o) : data(o.data) { StrCopy((Str *)this, (const Str *)&o); }
    ~SwgCountedText();
    operator const Str &() const { return *(const Str *)this; }
};
typedef SwgCountedText swg09Text;

/* a sound object: the vtable is set after the base has been built, its name starts empty */
struct swg08EmptyString : swg07Value {
    bool hasText;
    PropertyKey key;
    Str text;
    swg08EmptyString() : swg07Value(ASStringVtable), hasText(true) {}
};
struct swg08SoundBase : swg07Object { swg08SoundBase() { vt = ASSoundObjectVtable; } };
struct swg08Sound : swg08SoundBase { swg08EmptyString name; swg08Sound() {} };
/* "new Boolean(x)" and its like: replaces the constructor's arguments on the stack with one value object made from the first */
/* a new value's handle, destroyed by a call; may_alias lets it share a stack place with the other handles */
struct swg09Handle {
    Variable *object;
    int *refs;
    swg09Handle(HandleOutOfLine, void *p) { HandleInit(this, p); }
    ~swg09Handle() { HandleDestroy(this); }
    operator const VarHandle &() const { return *(const VarHandle *)this; }
} __attribute__((may_alias));
template <class Value, class T, class Handle> static inline void constructValue(HandleList &stack, T (Variable::*convert)()) {
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    Value *v = new Value(n > 0 ? (stack.back().object->*convert)() : T());
    for (int i = 0; i < n; i++) stack.pop_back();
    stack.push_back(Handle(handleOutOfLine, v));
}
typedef bool (Variable::*ToBool)();
typedef double (Variable::*ToNumber)();
struct StrTemp : Str { StrTemp() {} };
typedef swg09Text (Variable::*ToText)();
extern "C" {
extern const ToBool valueToBool = &Variable::toBool;
extern const ToNumber valueToNumber = &Variable::toNumber;
extern const ToText valueToText = (ToText)&Variable::toString;

static inline void swg05StoreEntry(ClipEntryRef &to, const ClipEntryRef &from) {
    to.key.owner = from.key.owner;
    to.key.id = from.key.id;
    to.key.set = from.key.set;
    to.key.key = from.key.key;
    HandleAssign(to.object, from.object);
}

/* the counted handle, named by its out-of-line constructor (0x05daa4, SwgHandleInit): called directly, so that the
   handle's address is taken after the new object is built */
namespace swg05Clone {
struct SwgHandle {
    Variable *object;
    int *refs;
    explicit SwgHandle(void *o);
    ~SwgHandle() { HandleDestroy(this); }
};
/* the clip map's entry, named by its constructor in the same way; may_alias lets it take over the stack place of the
   empty entry the map access before it made */
struct __attribute__((may_alias)) SwgClipEntry {
    KeyWords key;
    int object[2];
    SwgClipEntry(PropertyKey k, HandleArgC o);
    ~SwgClipEntry() { ClipEntryDtor(this); }
};
}

/* @implements 0x0517f8 us ASContextCloneSprite
   WHAT IT DOES: the "clone sprite" action: pops a level, a name and a clip, duplicates the clip (MovieControllerClone), stops the clip that already sat at that level of its parent, and gives the copy its script object: __proto__ from the clip class, an entry in the clip map under the new name, a member of the parent's object and the parent's level tables. Levels from 16384 up count from there.
   HOW: the first map access is in line, the second a call; from the new object on, the handles' copies, constructors and destructors are calls too. The key is held by reference, as the lookup returned it.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextCloneSprite(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle depth = stack.back(); stack.pop_back();
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle source = stack.back(); stack.pop_back();
    Clip *clip = source->clip();
    const PropertyKey &key = name->toKey(vm);
    int level = depth->toInteger();
    if (level >= 16384) level -= 16384;
    if (clip) {
        Clip *made = DuplicateClip(clip, vm->scopes.back()->clip());
        swg05MovieClip *into = 0;
        Clip *parent = made->parent;
        if (parent) {
            into = (swg05MovieClip *)castClip(((swg05ClipMap &)vm->clips)[parent].object.object);
            Clip *old = into->levelAt(level);
            if (old) PlayClip(old, 0);
        }
        swg05Clone::SwgHandle object(new MovieClipObjectOut(made, 1));
        swg05Link(made, object.object);
        swg05Members<HandleArgC>(object.object)->setMember(vm->keyProto, HandleArgC(&vm->clipClass));
        swg05StoreEntry(ClipMapEntry(&vm->clips, made), (const ClipEntryRef &)swg05Clone::SwgClipEntry(key, HandleArgC(&object)));
        if (parent) {
            swg05Members<HandleArgC>(into->asVariable())->setMember(key, HandleArgC(&object));
            into->setLevel(level, made);
        }
    }
}

/* @implements 0x056390 us ASContextDefineFunction
   WHAT IT DOES: the "define function" action: makes a function object for the code at the given position with its parameter names, and a prototype object whose constructor member is a copy of the function; the function goes into the current scope under its name, or onto the operand stack when it has none (-1).
   HOW: the parameter names are little-endian words in the action's data, added one by one to the function's list; the member handles are passed by value.
   WAITS: no
   entry: a0 = machine, a1 = code position, a2 = name id or -1, a3 = parameter count, t0 = parameter name ids; exit: none */
void ASContextDefineFunction(ASContext *vm, int entry, int name, int n, const unsigned char *p) {
    swg07Function *fn = new swg07Function(vm, entry, n, p);
    swg07Prototype *proto = new swg07Prototype;
    ((Variable *)proto)->attach(vm);
    ((Variable *)proto)->setMember(vm->keyConstructor, VarHandle(new swg07FunctionCopy(*fn)));
    const PropertyKey &prototypeKey = vm->keyPrototype;
    ((Variable *)fn)->setMember(prototypeKey, VarHandle(proto));
    if (name == -1) vm->stack.push_back(VarHandle(fn));
    else vm->scopes.back()->setMember(PropertyKey(vm, name), VarHandle(fn));
}

static inline bool swg09IsFunction(Variable *v, unsigned &fn) {
    fn = swg05DynamicCast(v, VariableTypeInfo, FunctionTypeInfo, 0);
    return fn != 0;
}
/* @implements 0x05aaf8 us ASContextNewInternal
   WHAT IT DOES: the "new object" action: with the argument count and arguments on the operand stack, makes the object for a constructor given by name: the built-in Array, Boolean, Number, Object, String and Sound directly, any other name through its script function, which is entered with a new object whose __proto__ is the function's prototype; an unknown constructor is reported and drops its arguments.
   entry: a0 = machine, a1 = return position, a2 = constructor name handle; exit: v0 = position to go on at */
int ASContextNewInternal(ASContext *vm, int ret, VarHandle ctor, VarHandle unused) {
    PropertyKey key = ctor->toKey(vm);
    if (key.equal(vm->keyArray)) {
        vm->makeArray();
        vm->pushUndefined();
        return ret;
    } else if (key.equal(vm->keyBoolean)) {
        constructValue<ASBoolean, bool, VarHandle>(vm->stack, valueToBool);
    } else if (key.equal(vm->keyNumber)) {
        constructValue<ASFloat, double, VarHandle>(vm->stack, valueToNumber);
    } else if (key.equal(vm->keyObject)) {
        vm->makeObject();
    } else if (key.equal(vm->keyString)) {
        constructValue<ASString, swg09Text, swg09Handle>(vm->stack, valueToText);
    } else if (key.equal(vm->keySound)) {
        HandleList &stack = vm->stack;
        int n = stack.back()->toInteger();
        stack.pop_back();
        for (int i = 0; i < n; i++) stack.pop_back();
        swg08Sound *sound = new swg08Sound;
        ((Variable *)sound)->setMember(vm->keyProto, vm->soundClass);
        stack.push_back(VarHandle(sound));
    } else {
        VarHandle member = LookupVariable(vm, key);
        unsigned fn;
        if (swg06Get(member) && swg09IsFunction(member.object, fn)) {
            VarHandle object(new SObject);
            object->setMember(vm->keyProto, ((Variable *)fn)->getMember(vm->keyPrototype));
            ret = CallFunction(vm, object, (ASFunction *)fn, ret, true);
        } else {
            PrintTrace(kASNewObjectWarning, key.c_str(), member->kindName());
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
int CallHost(void *host, const char *name, const char *arg, char *answer, int size) __asm__("_ZN3swg5Movie10PlayStreamEiiii");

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
    void eraseSubtree(TreeNode *n) __asm__("ASHookMapEraseSubtree");
    HookIter find(const PropertyKey &k) __asm__("ASHookMapFind");
    HookIter lowerBound(const PropertyKey &k) __asm__("ASHookMapLowerBound");
    HookIter insertUnique(HookIter pos, const HookPair &v) __asm__("ASHookMapInsertHint");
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
void CheckHookArgs(const HookName *hook, int count) __asm__("ASPropertyHookCheckArgNum");
VarHandle SObjectGetMember(SObject *self, const PropertyKey &key) __asm__("ASVariableGetMember");

/* a list of polymorphic entries and the filter that removes from it */
struct Entry { virtual void removed(); };
struct EntryReceiver { virtual void v0(); virtual void v1(); virtual void v2(); virtual void take(Entry *e); };
bool EntryMatches(Entry *e, void *what) __asm__("_ZN5Owned13SameOwnerIdleEPK4Item");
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
    EntryIter erase(EntryIter pos) __asm__("MovieCommandListErase");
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

/* a function's result, empty until it is set, and the end of a list whose header is kept as an element's node */
struct swg08Result {
    Variable *object;
    int *refs;
    ~swg08Result() { HandleReset(this); }
    VarHandle &handle() { return *(VarHandle *)this; }
};
static inline int *swg08NoCount() { CountAllocator g; return 0; }
struct swg08NodeList { int alloc; ListNode *head; };
static inline ListIter swg08ListEnd(HandleList &list) { return ListIter(((swg08NodeList &)list).head); }

/* @implements 0x0575c0 us ASContextReturn
   WHAT IT DOES: leaves a script function: keeps the value on top of the operand stack (or a new undefined value), reads back what ASContextEnterFunction saved at the frame position (the old frame, the return position, the locals and the "this"), drops the function's part of the stack and pushes the value.
   HOW: walks an iterator over the four saved entries; the return position is handed out only after the value has been pushed.
   WAITS: no
   entry: a0 = machine, a1 = a value is on the stack; exit: v0 = return position, -1 when no function is running */
int ASContextReturn(ASContext *vm, bool hasValue) {
    int ret = -1;
    if (vm->frame != vm->stack.begin()) {
        int position;
        {
            swg08Result result;
            result.object = 0;
            result.refs = swg08NoCount();
            if (hasValue) { result.handle() = vm->stack.back(); vm->stack.pop_back(); }
            else result.handle() = VarHandle(new swg07Undefined);
            ListIter mark = vm->frame;
            ListIter i = vm->frame;
            vm->frame.node = ((ASStackPos *)castStackPos((*i).object))->position().node;
            ++i;
            position = (*i)->toInteger();
            ++i;
            vm->locals = *i;
            ++i;
            vm->self = *i;
            vm->stack.eraseRange(mark, swg08ListEnd(vm->stack));
            vm->stack.push_back(result.handle());
        }
        ret = position;
    }
    return ret;
}

/* an array and its prototype object: the vtable is set after the base has been built */
static inline void swg08DestroyElements(VarHandle *first, VarHandle *last) { DestroyHandles(first, last, 0); }
struct swg08Elements : ElementVectorBase {
    swg08Elements(const VectorAllocator &a = VectorAllocator()) {}
    ~swg08Elements() { swg08DestroyElements(first, last); }
    void reserve(int n) __asm__("HandleVectorReserve");
};
struct swg08ArrayBase : swg07Object { swg08ArrayBase() { vt = ASArrayVtable; } };
struct swg08Array : swg08ArrayBase {
    swg08Elements items;    /* +24 */
    swg08Array(int n) { items.reserve(n); }
    void add(VarHandle v) { swg07PushElement((ElementVector &)items, v); }
};

/* @implements 0x0578dc us ASContextInitArray
   WHAT IT DOES: the "init array" action: pops a count and that many values and pushes a new array of them, first popped first.
   HOW: the vtable is set after the object under the array has been built; the array takes room for the count when it is made; each value is handed to it by value.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextInitArray(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    swg08Array *array = new swg08Array(n);
    for (int i = 0; i < n; i++) {
        VarHandle v = stack.back(); stack.pop_back();
        array->add(v);
    }
    stack.push_back(VarHandle(array));
}

/* @implements 0x057c08 us ASContextInitObject
   WHAT IT DOES: the "init object" action: pops a count and that many pairs of value and member name and pushes a new object with those members.
   entry: a0 = machine; exit: none */
void ASContextInitObject(ASContext *vm) {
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

/* @implements 0x057f2c us ASContextStringLength
   WHAT IT DOES: the "string length" action: pops a value and pushes the length of its text.
   entry: a0 = machine; exit: none */
void ASContextStringLength(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(swg08NewHandle(new swg08Integer(swg07TextOf(a)->toString().length())).handle());
}

/* @implements 0x05858c us ASContextCharToAscii
   WHAT IT DOES: the "character to code" action: pops a value and pushes the first character of its text as an integer.
   HOW: the new integer's block is allocated first, then the text is asked for; the text's non-const operator[] makes the characters its own (SwgStringLeakHard) when the count says they may be shared.
   WAITS: no
   entry: a0 = machine; exit: none */
void ASContextCharToAscii(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    stack.push_back(swg08NewHandle(new swg08Integer(swg07TextOf(a)->toString()[0])).handle());
}

/* @implements 0x0587d8 us ASContextAsciiToChar
   WHAT IT DOES: the "code to character" action: pops an integer and pushes a string of that one character.
   entry: a0 = machine; exit: none */
void ASContextAsciiToChar(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    char text[2];
    text[0] = a->toInteger();
    text[1] = 0;
    stack.push_back(VarHandle(new swg07String(swg07Text(text))));
}

/* @implements 0x058c10 us ASContextRandomNumber
   WHAT IT DOES: the "random number" action: pops a limit and pushes a random integer below it, 0 for a limit of 0.
   entry: a0 = machine; exit: none */
void ASContextRandomNumber(ASContext *vm) {
    HandleList &stack = vm->stack;
    VarHandle a = stack.back(); stack.pop_back();
    int limit = a->toInteger();
    stack.push_back(VarHandle(new ASInteger(randomBelow(limit))));
}

/* @implements 0x0569f0 us ASContextCallMethod
   WHAT IT DOES: the "call method" action: pops a member name and an object. When the member is a script function it is entered with the object as "this". Otherwise the argument count and arguments are popped into a vector; a clip with a host interface (+336) is offered the call as two strings (name and first argument) and its answer pushed when it takes it; else the object's own built-in method (slot 15) is called, with the machine's "this" set to the object meanwhile, and its result, or undefined, is pushed.
   HOW: the argument vector is made empty and then given room, so a throw while it takes the room runs its whole destructor.
   WAITS: no
   entry: a0 = machine, a1 = return position; exit: v0 = position to go on at */
int ASContextCallMethod(ASContext *vm, int ret) {
    HandleList &stack = vm->stack;
    VarHandle name = stack.back(); stack.pop_back();
    VarHandle object = stack.back(); stack.pop_back();
    VarHandle member = object->getMember(name->toKey(vm));
    ASFunction *fn;
    if (swg06Get(member) && (fn = (ASFunction *)DynamicCast(swg06Get(member), VariableTypeInfo, FunctionTypeInfo, 0))) {
        ret = CallFunction(vm, object, fn, ret, false);
    } else {
    VarHandle count = stack.back(); stack.pop_back();
    int n = count->toInteger();
    swg07Arguments args;
    args.reserve(n);
    for (int i = 0; i < n; i++) {
        args.push_back(stack.back());
        vm->stack.pop_back();
    }
    if (object->kind() == 10) {
        void *host = object->clip()->host;
        if (host) {
            char answer[256];
            VarHandle arg;
            if (args.empty()) arg = VarHandle(new swg07String(swg07Text(kASTextEmpty)));
            else arg = *args.first;
            int length = CallHost(host, swg07TextOf(name)->toString().c_str(), swg07TextOf(arg)->toString().c_str(), answer, 256);
            if (length >= 0) {
                stack.push_back(VarHandle(new swg07String(swg07Text(answer))));
                return ret;
            }
        }
    }
    VarHandle saved = vm->self;
    vm->self = object;
    VarHandle result = object->call(name->toKey(vm), args.vector());
    if (swg06Get(result)) stack.push_back(result);
    else stack.push_back(VarHandle(new swg07Undefined));
    vm->self = saved;
    }
    return ret;
}

/* the values the enumeration pushes; the allocator's size word is set before the heap call and stored after it */
static inline void *swg04NewValue(unsigned n) {
    CharAllocator g;
    unsigned size = n + 4;
    unsigned *block = (unsigned *)HeapAlloc(size);
    *block = size;
    return block + 1;
}
/* a string's release: one use less, and the block goes when it was the last */
static inline void swg04DisposeText(char *text, CharAllocator *a) {
    char *block = text - 12;
    unsigned intr = CpuSuspendIntr();
    volatile int *c = (volatile int *)(text - 4);
    int before = *c;
    *c += -1;
    CpuResumeIntr(intr);
    if (before <= 0) swg04FreeText(block, a);
}
struct swg04KeyText {
    char *p;
    swg04KeyText(const char *s, const CharAllocator &a = CharAllocator()) { swg04MakeText(this, s, &a); }
    swg04KeyText(const Str &o) { StrCopy((Str *)this, &o); }
    swg04KeyText(const swg04KeyText &o) { StrCopy((Str *)this, (const Str *)&o); }
    ~swg04KeyText() {
        CharAllocator g;
        swg04DisposeText(p, &g);
    }
};
static inline swg04KeyText swg04NodeText(MemberNode *n) {
    if (n->key.id != -1) {
        const char *name = MovieGetString(n->key.owner->movie, 7, n->key.id);
        const CharAllocator &a = CharAllocator();
        return swg04KeyText(name, a);
    }
    return swg04KeyText(*n->key.name.key);
}
struct swg04TextCopy { char *p; swg04TextCopy(const swg04KeyText &o) { StrCopy((Str *)this, (const Str *)&o); } };
struct swg04String : ValueBase {
    bool hasText;
    PropertyKey key;
    swg04TextCopy text;
    swg04String(const swg04KeyText &s) : ValueBase(ASStringVtable), hasText(true), text(s) {}
    static void *operator new(unsigned n) { return swg04NewValue(n); }
};

/* @implements 0x04f940 us ASSObjectEnumerateNames
   WHAT IT DOES: enumerates an object's member names onto the operand stack: pushes a null as end mark, then each key's text as a string value.
   HOW: walks the member map in key order; a key the movie knows takes its text from the movie, any other from the machine's own names.
   WAITS: no
   entry: a0 = object, a1 = operand stack; exit: none */
void ASSObjectEnumerateNames(SObject *self, HandleList *out) {
    out->push_back(swg04NewHandle(new swg04Null).handle());
    for (MemberIter i = self->begin(), e = self->end(); i != e; ++i)
        out->push_back(swg04NewHandle(new swg04String(swg04NodeText((MemberNode *)i.node))).handle());
}

/* the entry the hook map takes: its key is constant */
struct swg04HookPair { const PropertyKey key; const HookName *hook; swg04HookPair(const PropertyKey &k, const HookName *const &h) : key(k), hook(h) {} };
struct swg04HookOrder { bool operator()(const PropertyKey &a, const PropertyKey &b) const { return KeyLess(a, b); } };
/* an iterator that is copied by assignment as a whole, and the hook map that uses it */
struct swg04HookPos {
    TreeNode *node;
    swg04HookPos(TreeNode *n) : node(n) {}
    swg04HookPos(const swg04HookPos &o) : node(o.node) {}
    HookNode *operator->() const { return (HookNode *)node; }
    bool operator==(const swg04HookPos &o) const { return node == o.node; }
};
struct swg04HookTable {
    int alloc;
    TreeNode *header;
    int count;
    int compare;
    swg04HookPos lowerBound(const PropertyKey &k) __asm__("ASHookMapLowerBound");
    swg04HookPos insertUnique(swg04HookPos pos, const swg04HookPair &v) __asm__("ASHookMapInsertHint");
    swg04HookPos insert(swg04HookPos pos, const swg04HookPair &v) { return insertUnique(pos, v); }
    swg04HookPos end() { return swg04HookPos(header); }
    const HookName *&operator[](const PropertyKey &k) {
        swg04HookPos i = lowerBound(k);
        if (i == end() || swg04HookOrder()(k, i->key)) i = insert(i, swg04HookPair(k, 0));
        return i->hook;
    }
};
static inline void swg04ClearHooks(HookTable &t) {
    if (t.count) {
        t.eraseSubtree(t.header->parent);
        t.count = 0;
        t.header->left = t.header;
        t.header->parent = 0;
        t.header->right = t.header;
    }
}

/* @implements 0x050018 us ASPropertyHandlerAttach
   WHAT IT DOES: attaches an object with built-in methods to a machine: remembers the machine, empties the object's method map and enters each name of its table (slot 41, 16-byte entries ended by a null name) under the machine's key for it.
   HOW: the map's operator[] adds a missing key with a null entry, which is then set.
   WAITS: no
   entry: a0 = object, a1 = machine; exit: none */
void ASPropertyHandlerAttach(HookedObject *self, ASContext *vm) {
    self->owner = vm;
    swg04ClearHooks(self->hooks);
    for (const HookName *h = ((Variable *)self)->hooks(); h && h->name; ++h) {
        swg04NameKey key(vm, h->name);
        ((swg04HookTable &)self->hooks)[key.key()] = h;
    }
}



static inline bool swg04IsCall(const HookName *hook) { return hook->kind == 2; }

/* @implements 0x04f718 us ASPropertyHandlerCallMethod
   WHAT IT DOES: calls a built-in method by key: when the method map holds the key and the entry is a method (kind 2), the caller and the arguments are remembered, their count is checked (ASPropertyHookCheckArgNum) and the object runs it (slot 43, how = 2); an empty handle otherwise.
   WAITS: no
   entry: a0 = result handle, a1 = object, a2 = caller, a3 = key, t0 = argument count, t1 = arguments; exit: v0 = a0 */
VarHandle ASPropertyHandlerCallMethod(HookedObject *self, Variable *caller, const PropertyKey &key, int count, const VarHandle *args) {
    HookIter i = self->hooks.find(key);
    if (i == self->hooks.end() || !swg04IsCall(i->hook)) return VarHandle(0);
    self->caller = caller;
    self->args = args;
    self->count = count;
    CheckHookArgs(i->hook, count);
    return hooked(self)->invoke(2, i->hook);
}

}
}

/* ---- swgText: the text drawers ----
   A drawer keeps the last twenty laid-out texts. LayOutMessage lays a text out into a TextRecord: groups (lines) of glyphs, each
   with its place, its corner in the font texture and the texture's number in the thousands of the v coordinate. Every
   drawer walks the glyphs and hands two opposite corners to SwgDrawGlyph. */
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
void GuColor(unsigned);
void GuDrawArray(int, int, int, int, void *);
void SwgSetBlendMode(void *, int);
void SwgSendTexture(void *, int);
void SwgEndGlyphRun(void *);
int LayOutMessage(void *source, int key, TextRecord *rec, int width);

/* @implements 0x0455e8 us SwgDrawTexturedQuad
   WHAT IT DOES: draws a textured quad: unless the texture number is -1, sends the texture, fills four 10-byte vertices (texture coordinate and position as halfwords) in the frame buffer memory, sets the colour packed from four floats and draws them as a strip.
   HOW: packed halfword vertices, so every store is two byte stores; the vertices come in as corners 0, 1, 3, 2.
   entry: a1.. = x, y, z, u, v of each corner, then the texture number, $f12-$f15 = colour; exit: v0 = 0 */
int SwgDrawTexturedQuad(void *state, int x0, int y0, int z0, int u0, int v0, int x1, int y1, int z1, int u1, int v1, int x3, int y3, int z3, int u3, int v3, int x2, int y2, int z2, int u2, int v2, int texture, float r, float g, float b, float a) {
    if (texture != -1) {
        unsigned colour = (ChannelToByte(r) & 0xff) | (ChannelToByte(g) & 0xff) << 8 | (ChannelToByte(b) & 0xff) << 16 | ChannelToByte(a) << 24;
        SendTextureToGe(texture, 0);
        SpriteVertex *vertex = (SpriteVertex *)AllocFrameData(4 * sizeof(SpriteVertex));
        vertex[0].x = x0; vertex[1].x = x1; vertex[2].x = x2; vertex[3].x = x3;
        vertex[0].y = y0; vertex[1].y = y1; vertex[2].y = y2; vertex[3].y = y3;
        vertex[0].z = z0; vertex[1].z = z1; vertex[2].z = z2; vertex[3].z = z3;
        vertex[0].u = u0; vertex[1].u = u1; vertex[2].u = u2; vertex[3].u = u3;
        vertex[0].v = v0; vertex[1].v = v1; vertex[2].v = v2; vertex[3].v = v3;
        GuColor(colour);
        GuDrawArray(4, 0x800102, 4, 0, vertex);
    }
    return 0;
}

/* @implements 0x0463a4 us SwgDrawGlyph
   WHAT IT DOES: draws a glyph as a sprite of two corners: nothing when it lies right of the screen or ends left of it; otherwise packs the colour from four floats, fills two 10-byte vertices in the frame buffer memory, sets the colour and draws them.
   entry: a1.. = x, y, z, u, v of each corner, $f12-$f15 = colour; exit: v0 = 0 */
int SwgDrawGlyph(void *state, int x0, int y0, int z0, int u0, int v0, int x1, int y1, int z1, int u1, int v1, float r, float g, float b, float a) {
    if ((x0 > 480) | (x1 < 0)) return 0;
    unsigned colour = (ChannelToByte(r) & 0xff) | (ChannelToByte(g) & 0xff) << 8 | (ChannelToByte(b) & 0xff) << 16 | ChannelToByte(a) << 24;
    SpriteVertex *vertex = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
    vertex[0].x = x0; vertex[1].x = x1;
    vertex[0].y = y0; vertex[1].y = y1;
    vertex[0].z = z0; vertex[1].z = z1;
    vertex[0].u = u0; vertex[1].u = u1;
    vertex[0].v = v0; vertex[1].v = v1;
    GuColor(colour);
    GuDrawArray(6, 0x800102, 2, 0, vertex);
    return 0;
}

/* @implements 0x046de0 us SwgDrawTextCentred
   WHAT IT DOES: draws a text with each line centred on x: sums the line's glyph widths, starts half of that left of x and draws the glyphs; the next line starts one row below the lowest glyph so far (an empty line keeps the row before). Returns 1, or 0 when x is off the screen or the text cannot be laid out.
   HOW: the opening finds the text in the ring of kept ones or lays it out; the glyph's corners go through small arrays; a texture's place in the table is worked out before the old one is let go.
   WAITS: no
   entry: a0 = drawer, a1/a2 = x, y, a3 = text key, t0 = width, t1 = texture table, $f12-$f15 = colour; exit: v0 = 1 when drawn */
int SwgDrawTextCentred(TextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width, int *textures) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    int bottom = 0, previous = 0;
    SwgSendTexture(state, textures[self->page]);
    for (i = 0; i < rec->groups; i++) {
        int left = 0;
        for (j = 0; j < rec->group[i].count; j++) {
            u[0] = rec->group[i].glyph[j].u0;
            u[1] = rec->group[i].glyph[j].u1;
            left += u[1] - u[0];
        }
        left = x - left / 2;
        for (j = 0; j < rec->group[i].count; j++) {
            SWG01_GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + left;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + left;
            py[0] = rec->group[i].glyph[j].y + y;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = SWG01_LOWER(bottom, py[1]);
            SWG01_DRAW_GLYPH();
        }
        if (bottom == 0) bottom = previous;
        y = bottom + 1;
        previous = bottom;
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x047248 us SwgDrawTextScaled
   WHAT IT DOES: as SwgDrawTextCentred with the glyphs scaled by sx and sy: the running x advances by the scaled width plus the gap to the next glyph.
   HOW: the line's length and left edge are floats, and a glyph's x is cut to a whole pixel after the edge is added.
   WAITS: no
   entry: as SwgDrawTextCentred with $f12/$f13 = sx, sy and $f14-$f17 = colour; exit: v0 = 1 when drawn */
int SwgDrawTextScaled(TextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a, int key, int width, int *textures) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    int bottom = 0, previous = 0;
    SwgSendTexture(state, textures[self->page]);
    int top = rec->group[0].glyph[0].y;
    for (i = 0; i < rec->groups; i++) {
        float left = 0;
        int at = rec->group[i].glyph[0].x;
        for (j = 0; j < rec->group[i].count; j++) {
            u[0] = rec->group[i].glyph[j].u0;
            u[1] = rec->group[i].glyph[j].u1;
            left += (u[1] - u[0]) * sx;
        }
        left = x - left * 0.5f;
        for (j = 0; j < rec->group[i].count; j++) {
            SWG01_GLYPH_TEXTURE(rec->group[i].glyph[j]);
            SWG01_SCALED_CORNERS(SWG01_FROM_LEFT);
            bottom = SWG01_LOWER(bottom, py[1]);
            SWG01_DRAW_GLYPH();
        }
        if (bottom == 0) bottom = previous;
        y = bottom + 1;
        previous = bottom;
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x0477b0 us SwgDrawText
   WHAT IT DOES: draws a text at x, y: lays it out or takes it from the ring of kept ones, then draws each line's glyphs; the next line starts one row below the lowest glyph so far. Returns 1, or 0 when x is off the screen or the text cannot be laid out.
   HOW: as SwgDrawTextCentred without the measuring of each line.
   WAITS: no
   entry: a0 = drawer, a1/a2 = x, y, a3 = text key, t0 = width, t1 = texture table, $f12-$f15 = colour; exit: v0 = 1 when drawn */
int SwgDrawText(TextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width, int *textures) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    int bottom = 0;
    SwgSendTexture(state, textures[self->page]);
    for (i = 0; i < rec->groups; i++) {
        for (j = 0; j < rec->group[i].count; j++) {
            SWG01_GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + x;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x;
            py[0] = rec->group[i].glyph[j].y + y;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = SWG01_LOWER(bottom, py[1]);
            SWG01_DRAW_GLYPH();
        }
        y = bottom + 1;
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x047b84 us SwgDrawTextLineOffsets
   WHAT IT DOES: as SwgDrawText with an x offset for each line.
   entry: as SwgDrawText with t0 = offsets, t1 = width, t2 = texture table; exit: v0 = 1 when drawn */
int SwgDrawTextLineOffsets(TextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int *offsets, int width, int *textures) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    int bottom = 0;
    SwgSendTexture(state, textures[self->page]);
    for (i = 0; i < rec->groups; i++) {
        for (j = 0; j < rec->group[i].count; j++) {
            SWG01_GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + x + offsets[i];
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x + offsets[i];
            py[0] = rec->group[i].glyph[j].y + y;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = SWG01_LOWER(bottom, py[1]);
            SWG01_DRAW_GLYPH();
        }
        y = bottom + 1;
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x047f7c us SwgDrawTextScaledLeft
   WHAT IT DOES: as SwgDrawText with the glyphs scaled by sx and sy: the running x advances by the scaled width plus the gap to the next glyph.
   HOW: every line takes the height of the text's first glyph; the scaled sizes are cut to whole pixels one by one.
   WAITS: no
   entry: as SwgDrawText with $f12/$f13 = sx, sy and $f14-$f17 = colour; exit: v0 = 1 when drawn */
int SwgDrawTextScaledLeft(TextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a, int key, int width, int *textures) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    int bottom = 0;
    SwgSendTexture(state, textures[self->page]);
    int top = rec->group[0].glyph[0].y;
    for (i = 0; i < rec->groups; i++) {
        int at = rec->group[i].glyph[0].x;
        for (j = 0; j < rec->group[i].count; j++) {
            SWG01_GLYPH_TEXTURE(rec->group[i].glyph[j]);
            SWG01_SCALED_CORNERS(SWG01_FROM_X);
            bottom = SWG01_LOWER(bottom, py[1]);
            SWG01_DRAW_GLYPH();
        }
        y = bottom + 1;
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x048410 us SwgDrawTextFading
   WHAT IT DOES: as SwgDrawText with an alpha that fades along the text: each glyph multiplies it by (from - t), kept in 0..1, and t grows by step for every glyph.
   entry: as SwgDrawText with $f16 = from, $f17 = step; exit: v0 = 1 when drawn */
int SwgDrawTextFading(TextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width, int *textures, float from, float step) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    i = 0;
    float t = 0;
    int bottom = 0;
    SwgSendTexture(state, textures[self->page]);
    for (; i < rec->groups; i++) {
        for (j = 0; j < rec->group[i].count; j++) {
            SWG01_GLYPH_TEXTURE(rec->group[i].glyph[j]);
            px[0] = rec->group[i].glyph[j].x + x;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x;
            py[0] = rec->group[i].glyph[j].y + y;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = SWG01_LOWER(bottom, py[1]);
            float fade = from - t;
            if (fade < 0.0f) fade = 0.0f;
            if (fade > 1.0f) fade = 1.0f;
            a *= fade;
            SWG01_DRAW_GLYPH();
            t += step;
        }
        y = bottom + 1;
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x048838 us SwgDrawTextScaledFading
   WHAT IT DOES: draws a text scaled by sx and sy with the fading alpha of SwgDrawTextFading.
   HOW: a pen moves along each group by the scaled width of a glyph and the unscaled gap to the next one; the last glyph of a group has no gap after it.
   WAITS: no
   entry: a0-t1 as SwgDrawTextFading, $f12/$f13 = sx, sy, $f14-$f17 = colour, $f18 = from, $f19 = step; exit: v0 = 1 when drawn, else 0 */
int SwgDrawTextScaledFading(TextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a, int key, int width, int *textures, float from, float step) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    int bottom = 0;
    float t = 0;
    SwgSendTexture(state, textures[self->page]);
    int top = rec->group[0].glyph[0].y;
    for (i = 0; i < rec->groups; i++) {
        int at = rec->group[i].glyph[0].x;
        for (j = 0; j < rec->group[i].count; j++) {
            SWG01_GLYPH_TEXTURE(rec->group[i].glyph[j]);
            SWG01_SCALED_CORNERS(SWG01_FROM_X);
            bottom = SWG01_LOWER(bottom, py[1]);
            float fade = from - t;
            if (fade < 0.0f) fade = 0.0f;
            if (fade > 1.0f) fade = 1.0f;
            a *= fade;
            SWG01_DRAW_GLYPH();
            t += step;
        }
        y = bottom + 1;
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x048d1c us SwgDrawTextScrolling
   WHAT IT DOES: draws one line that scrolls round and round in a window whose left edge is x.
   HOW: the scroll is kept between minus the line's length (with a gap) and 0; each glyph is wrapped by that length and cut at the window's edges, and glyphs outside are left out.
   A glyph's place is written relative to the first glyph and the first glyph's place added back, as the
   scaled drawer (0x049600) needs it; here the two cancel, but the registers show the same form.
   WAITS: no
   entry: a0 = drawer, a1/a2 = x, y, a3 = text key, t0 = window width, t1 = gap, t2 = texture table, t3 = scroll (kept by the caller), $f12-$f15 = colour; exit: v0 = 1 when drawn, 0 when x is off the screen or the text cannot be laid out */
int SwgDrawTextScrolling(TextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width, int gap, int *textures, float *scroll) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    float shift = *scroll;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    SwgSendTexture(state, textures[self->page]);
    int count = rec->group->count;
    int length = (rec->group->glyph[count - 1].x - rec->group->glyph[0].x)
        + (rec->group->glyph[count - 1].u1 - rec->group->glyph[count - 1].u0);
    length += gap;
    int top = rec->group->glyph[0].y;
    if (shift > 0) {
        shift -= length;
        *scroll = shift;
    }
    if (shift < -length) {
        shift += length;
        *scroll = shift;
    }
    for (int j = 0; j < rec->group->count; j++) {
        SWG01_GLYPH_TEXTURE(rec->group->glyph[j]);
        int across = (rec->group->glyph[j].x - rec->group->glyph[0].x) + rec->group->glyph[0].x;
        px[0] = (int)(across + x + shift);
        if (px[0] < x - (u[1] - u[0])) px[0] += length;
        else if (px[0] > x + length) px[0] -= length;
        py[0] = top + y;
        across = u[1] - u[0];
        px[1] = across + px[0];
        py[1] = top + (v[1] - v[0]) + y;
        if (px[1] < x) continue;
        if (px[0] > x + width) continue;
        if (px[0] < x) {
            u[0] += x - px[0];
            px[0] = x;
        }
        if (px[1] > x + width) {
            u[1] -= px[1] - x - width;
            px[1] = x + width;
        }
        SWG01_DRAW_GLYPH();
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x049188 us SwgDrawTextScrollingLine
   WHAT IT DOES: as SwgDrawTextScrolling with a window whose left edge is given apart from the text's x.
   HOW: glyphs are wrapped about x and cut at left and left + width.
   A glyph's place is written relative to the first glyph and the first glyph's place added back, as the
   scaled drawer (0x049600) needs it; here the two cancel, but the registers show the same form.
   WAITS: no
   entry: a0-a3 as SwgDrawTextScrolling, t0 = window left, t1 = window width, t2 = gap, t3 = texture table, stack = scroll, $f12-$f15 = colour; exit: v0 = 1 when drawn, else 0 */
int SwgDrawTextScrollingLine(TextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int left, int width, int gap, int *textures, float *scroll) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    float shift = *scroll;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    SwgSendTexture(state, textures[self->page]);
    int count = rec->group->count;
    int length = (rec->group->glyph[count - 1].x - rec->group->glyph[0].x)
        + (rec->group->glyph[count - 1].u1 - rec->group->glyph[count - 1].u0);
    length += gap;
    int top = rec->group->glyph[0].y;
    if (shift > 0) {
        shift -= length;
        *scroll = shift;
    }
    if (shift < -length) {
        shift += length;
        *scroll = shift;
    }
    for (int j = 0; j < rec->group->count; j++) {
        SWG01_GLYPH_TEXTURE(rec->group->glyph[j]);
        int across = (rec->group->glyph[j].x - rec->group->glyph[0].x) + rec->group->glyph[0].x;
        px[0] = (int)(across + x + shift);
        if (px[0] < x - (u[1] - u[0])) px[0] += length;
        else if (px[0] > x + length) px[0] -= length;
        py[0] = top + y;
        across = u[1] - u[0];
        px[1] = across + px[0];
        py[1] = top + (v[1] - v[0]) + y;
        if (px[1] < left) continue;
        if (px[0] > left + width) continue;
        if (px[0] < left) {
            u[0] += left - px[0];
            px[0] = left;
        }
        if (px[1] > left + width) {
            u[1] -= px[1] - left - width;
            px[1] = left + width;
        }
        SWG01_DRAW_GLYPH();
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x049600 us SwgDrawTextScaledScrolling
   WHAT IT DOES: as SwgDrawTextScrolling with the glyphs scaled by sx and sy.
   HOW: the parts cut off at the window's edges are divided by sx to go back to texture units.
   WAITS: no
   entry: a0-t3 as SwgDrawTextScrolling, $f12/$f13 = sx, sy, $f14-$f17 = colour; exit: v0 = 1 when drawn, else 0 */
int SwgDrawTextScaledScrolling(TextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a, int key, int width, int gap, int *textures, float *scroll) {
    SWG01_TEXT_RECORD(rec, width);
    int px[2], py[2], u[2], v[2];
    int state[4];
    float shift = *scroll;
    int current = self->page;
    SwgSetBlendMode(state, -1);
    SwgSendTexture(state, textures[self->page]);
    int count = rec->group->count;
    int length = (rec->group->glyph[count - 1].x - rec->group->glyph[0].x)
        + (rec->group->glyph[count - 1].u1 - rec->group->glyph[count - 1].u0);
    length = (int)(length * sx);
    length += gap;
    int top = rec->group->glyph[0].y;
    if (shift > 0) {
        shift -= length;
        *scroll = shift;
    }
    if (shift < -length) {
        shift += length;
        *scroll = shift;
    }
    for (int j = 0; j < rec->group->count; j++) {
        SWG01_GLYPH_TEXTURE(rec->group->glyph[j]);
        int across = (int)((rec->group->glyph[j].x - rec->group->glyph[0].x) * sx + rec->group->glyph[0].x);
        px[0] = (int)(across + x + shift);
        if (px[0] < x - (u[1] - u[0]) * sx) px[0] += length;
        else if (px[0] > x + length) px[0] -= length;
        across = (int)((u[1] - u[0]) * sx);
        px[1] = across + px[0];
        py[0] = top + y;
        py[1] = top + (int)((v[1] - v[0]) * sy) + y;
        if (px[1] < x) continue;
        if (px[0] > x + width) continue;
        if (px[0] < x) {
            u[0] += (int)((x - px[0]) / sx);
            px[0] = x;
        }
        if (px[1] > x + width) {
            u[1] -= (int)((px[1] - x - width) / sx);
            px[1] = x + width;
        }
        SWG01_DRAW_GLYPH();
    }
    SwgEndGlyphRun(state);
    return 1;
}

/* @implements 0x04699c us SwgDrawLaidOutText
   WHAT IT DOES: draws a text that is already laid out, as SwgDrawText does once it has the record.
   entry: a0 = unused, a1/a2 = x, y, a3 = record, t0 = first texture, t1 = texture table, $f12-$f15 = colour; exit: v0 = 1 */
int SwgDrawLaidOutText(void *unused, int x, int y, TextRecord *rec, int page, int *textures, float r, float g, float b, float a) {
    int px[2], py[2], u[2], v[2];
    int state[4];
    int i, j;
    int bottom = 0;
    SwgSetBlendMode(state, -1);
    SwgSendTexture(state, textures[page]);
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
                int offset = number * 10;
                SwgEndGlyphRun(state);
                SwgSendTexture(state, textures[page + offset]);
            }
            v[0] %= 1000;
            v[1] %= 1000;
            px[0] = rec->group[i].glyph[j].x + x;
            px[1] = rec->group[i].glyph[j].x + (u[1] - u[0]) + x;
            py[0] = rec->group[i].glyph[j].y + y;
            py[1] = rec->group[i].glyph[j].y + (v[1] - v[0]) + y;
            bottom = SWG01_LOWER(bottom, py[1]);
            SwgDrawGlyph(state, px[0], py[0], -1, u[0], v[0], px[1], py[1], -1, u[1], v[1], r, g, b, a);
        }
        y = bottom + 1;
    }
    SwgEndGlyphRun(state);
    return 1;
}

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
extern const float kSwgRenderer2ColumnRoundUp;    /* 63.0f, read as a variable: retail keeps the sum apart from the scale by 1/64 */

/* @implements 0x049fcc us AnCSwgRenderer2DrawSprite
   WHAT IT DOES: adds a sprite to the list of quads: with no list it only counts; otherwise it places the sprite's four corners by the matrix, fills the four vertices with place, texture corner and the colour of the state, notes the 64-pixel columns the quad covers and clears the clip and effect fields.
   HOW: every field is written through quads[count]: the type of each field decides when retail reads count and quads again (the pointer at +156 and the bools at +136/+137 leave the int count alone, the byte at +164 does not).
   entry: a0 = list, a1 = sprite item, a2 = drawing state (matrix, then colour at +64); exit: none */
void AnCSwgRenderer2DrawSprite(QuadList *self, SpriteItem *item, float *m) {
    if (!self->quads) {
        self->count++;
        return;
    }
    SpriteMovie *movie = self->movie;
    SpriteSize *sprite = &movie->sprites[item->index];
    int *textures = movie->textures;
    float xx = m[0], xy = m[1], yx = m[4], yy = m[5];
    float tx = m[12], ty = m[13];
    int width = sprite->width, height = sprite->height;
    float fw = (float)width, fh = (float)height;
    float x[4], y[4];
    int u[4], v[4];
    float colour[4];
    x[0] = tx;
    y[0] = ty;
    x[1] = fw * xx + tx;
    y[1] = fw * xy + ty;
    x[2] = fw * xx + fh * yx + tx;
    y[2] = fw * xy + fh * yy + ty;
    x[3] = fh * yx + tx;
    y[3] = fh * yy + ty;
    u[0] = 0; v[0] = 0; u[1] = width; v[1] = 0; u[2] = width; v[2] = height; u[3] = 0; v[3] = height;
    colour[0] = m[16]; colour[1] = m[17]; colour[2] = m[18]; colour[3] = m[19];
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
    QUAD.lastColumn = (int)((edge + kSwgRenderer2ColumnRoundUp) * (1.0f / 64.0f));
    QUAD.vertex[0].z = -1.0f; QUAD.vertex[1].z = -1.0f; QUAD.vertex[2].z = -1.0f; QUAD.vertex[3].z = -1.0f;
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
struct TextureCalls { char pad0[220]; unsigned *list, *palette; };
unsigned *WriteDiscMask(unsigned *list, Quad *quad);
unsigned *EndDiscMask(unsigned *list, Quad *quad);
unsigned *WriteClutRamp(void *effect, int argument, TextureCalls *texture, unsigned *list);
TextureCalls *FindTextureInfo(int);
void *memcpy(void *, const void *, unsigned);
extern unsigned g_swgQuadPrimCommand, g_swgQuadVertexTypeCommand;

/* @implements 0x045f8c us SwgWriteQuad
   WHAT IT DOES: writes one quad's drawing commands into a display list: the effect kinds 1 and 2 first add their own words, a changed blend mode its three words, a changed texture its palette and texture list calls, then the vertices are copied to frame memory and drawn, once inside the quad's clip rectangle or once for each 64-pixel column it covers.
   HOW: each word is stored through *list++, so the pointer moves after every store; the list calls hold their address in a variable; the vertices go to a void pointer, whose alignment is not known, so the built-in copy tests it at run time.
   WAITS: no
   entry: a0 = the texture and blend in force, a1 = quad, a2 = texture table, a3 = list; exit: v0 = end of the list */
unsigned *SwgWriteQuad(ListState *state, Quad *quad, int *textures, unsigned *list) {
    if (quad->kind == 1) list = WriteDiscMask(list, quad);
    else if (quad->kind == 2) list = EndDiscMask(list, quad);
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
        unsigned *call;
        if (quad->palette) {
            texture = FindTextureInfo(textures[quad->palette]);
            if (quad->effect) list = WriteClutRamp(quad->effect, quad->effectArgument, texture, list);
            SWG01_CALL_LIST(texture->list);
            texture = (TextureCalls *)quad->texture;
        } else {
            if (quad->effect) list = WriteClutRamp(quad->effect, quad->effectArgument, texture, list);
            SWG01_CALL_LIST(texture->list);
        }
        SWG01_CALL_LIST(texture->palette);
        state->texture = quad->texture;
    }
    void *vertex = AllocFrameData(sizeof(quad->vertex));
    __builtin_memcpy(vertex, quad->vertex, sizeof(quad->vertex));
    *list++ = g_swgQuadVertexTypeCommand;
    *list++ = ((unsigned)vertex >> 24 & 0xf) << 16 | 0x10000000;
    unsigned vertexWord = ((unsigned)vertex & 0xffffff) | 0x01000000;
    if (quad->clipped) {
        *list++ = quad->clip[0] | quad->clip[1] << 10 | 0xd4000000;
        *list++ = quad->clip[2] | quad->clip[3] << 10 | 0xd5000000;
        *list++ = vertexWord;
        *list++ = g_swgQuadPrimCommand;
    } else {
        for (int column = quad->firstColumn; column < quad->lastColumn; column++) {
            *list++ = column * 64 | 0xd4000000;
            *list++ = (column * 64 + 63) | 0xd5043c00;
            *list++ = vertexWord;
            *list++ = g_swgQuadPrimCommand;
        }
    }
    *list++ = 0xd4000000;
    *list++ = 0xd5043ddf;
    return list;
}
}
}
