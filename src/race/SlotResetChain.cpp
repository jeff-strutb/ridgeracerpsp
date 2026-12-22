/* Object file at retail 0x0bd328 to 0x0bd400 (the eh object TU 224 and its gap TU 225): a
   chain of small reset calls on one record. The first function resets a global block when its
   two arguments match a fixed pair; the record reset calls two sub-reset helpers, one of which
   is an empty stub; the last function is the fixed-pair call with arguments 1 and 0xffff. */

extern "C" {
void BodyRecordPartConstruct(void *p);
void BodyContactConstruct(void *p);
void BodyRecordConstruct(void *p);
void BodyRecordConstructBase(void *p);
void __static_initialization_and_destruction_0(int a, int b);
}

extern char g_bodyRecordStorage[];

/* @implements 0x0bd328 us __static_initialization_and_destruction_0
   WHAT IT DOES: The static initialiser of this object file (the compiler's test: initialise when a is 1
   and the priority b is 0xffff): constructs the block at g_bodyRecordStorage through BodyRecordConstruct. */
extern "C" void __static_initialization_and_destruction_0(int a, int b)
{
    if (b == 0xffff && a == 1) {
        BodyRecordConstruct(g_bodyRecordStorage);
    }
}

/* @implements 0x0bd36c us BodyRecordConstruct
   WHAT IT DOES: resets the record at p+1632 and calls the sub-reset helper on the record. */
extern "C" void BodyRecordConstruct(void *p)
{
    BodyRecordConstructBase(p);
    BodyRecordPartConstruct((char *)p + 1632);
}

/* @implements 0x0bd39c us BodyRecordPartConstruct
   WHAT IT DOES: empty stub. */
extern "C" void BodyRecordPartConstruct(void *p)
{
}

/* @implements 0x0bd3a4 us BodyRecordConstructBase
   WHAT IT DOES: calls the reset helper on p+576, then on the record at p+1056. */
extern "C" void BodyRecordConstructBase(void *p)
{
    BodyRecordPartConstruct((char *)p + 576);
    BodyContactConstruct((char *)p + 1056);
}

/* @implements 0x0bd3d8 us BodyContactConstruct
   WHAT IT DOES: empty stub. */
extern "C" void BodyContactConstruct(void *p)
{
}

/* @implements 0x0bd3e0 us _GLOBAL__I_
   WHAT IT DOES: The startup entry of this object file: runs the static initialiser (1, 0xffff). */
extern "C" void _GLOBAL__I_(void)
{
    __static_initialization_and_destruction_0(1, 0xffff);
}
