/* Destructor thunks of the file stream classes (retail 0x15572c to 0x158bf8, object 429). A
   class with virtual bases is destroyed through a thunk when the destructor is called from a
   base subobject: the non-virtual thunks (_ZThn8_) subtract 8 from this, the virtual thunks
   (_ZTv0_n12_) add the virtual base offset stored 12 bytes before the vtable's address
   point. Each then calls the real destructor, which has its own source (the callee is named
   by its address here). */

extern "C" void f_15741c(void *self);
extern "C" void f_157504(void *self);
extern "C" void f_157bb8(void *self);
extern "C" void f_157c98(void *self);
extern "C" void f_1586c8(void *self);
extern "C" void f_158844(void *self);
extern "C" void f_158a58(void *self);
extern "C" void f_158b20(void *self);


/* @implements 0x1574e0 us _ZTv0_n12_NSt14basic_ifstreamIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: virtual thunk: runs the complete object destructor of basic_ifstream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x15741c.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_1574e0(char *self) __asm__("_ZTv0_n12_NSt14basic_ifstreamIcSt11char_traitsIcEED1Ev");
extern "C" void thunk_1574e0(char *self)
{
    f_15741c(self + (*(int **)self)[-3]);
}

/* @implements 0x1575d0 us _ZTv0_n12_NSt14basic_ifstreamIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: virtual thunk: runs the deleting destructor of basic_ifstream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x157504.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_1575d0(char *self) __asm__("_ZTv0_n12_NSt14basic_ifstreamIcSt11char_traitsIcEED0Ev");
extern "C" void thunk_1575d0(char *self)
{
    f_157504(self + (*(int **)self)[-3]);
}

/* @implements 0x157c74 us _ZTv0_n12_NSt14basic_ofstreamIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: virtual thunk: runs the complete object destructor of basic_ofstream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x157bb8.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_157c74(char *self) __asm__("_ZTv0_n12_NSt14basic_ofstreamIcSt11char_traitsIcEED1Ev");
extern "C" void thunk_157c74(char *self)
{
    f_157bb8(self + (*(int **)self)[-3]);
}

/* @implements 0x157d5c us _ZTv0_n12_NSt14basic_ofstreamIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: virtual thunk: runs the deleting destructor of basic_ofstream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x157c98.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_157d5c(char *self) __asm__("_ZTv0_n12_NSt14basic_ofstreamIcSt11char_traitsIcEED0Ev");
extern "C" void thunk_157d5c(char *self)
{
    f_157c98(self + (*(int **)self)[-3]);
}

/* @implements 0x158804 us _ZTv0_n12_NSt13basic_fstreamIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: virtual thunk: runs the complete object destructor of basic_fstream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x1586c8.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_158804(char *self) __asm__("_ZTv0_n12_NSt13basic_fstreamIcSt11char_traitsIcEED1Ev");
extern "C" void thunk_158804(char *self)
{
    f_1586c8(self + (*(int **)self)[-3]);
}

/* @implements 0x158828 us _ZThn8_NSt13basic_fstreamIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: non-virtual thunk: runs the complete object destructor of basic_fstream<char> on the object that contains this subobject.
   HOW: subtracts 8 from this and calls the destructor at 0x1586c8.
   WAITS: no
   entry: a0 = the subobject; exit: none */
extern "C" void thunk_158828(char *self) __asm__("_ZThn8_NSt13basic_fstreamIcSt11char_traitsIcEED1Ev");
extern "C" void thunk_158828(char *self)
{
    f_1586c8(self - 8);
}

/* @implements 0x158988 us _ZTv0_n12_NSt13basic_fstreamIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: virtual thunk: runs the deleting destructor of basic_fstream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x158844.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_158988(char *self) __asm__("_ZTv0_n12_NSt13basic_fstreamIcSt11char_traitsIcEED0Ev");
extern "C" void thunk_158988(char *self)
{
    f_158844(self + (*(int **)self)[-3]);
}

/* @implements 0x1589ac us _ZThn8_NSt13basic_fstreamIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: non-virtual thunk: runs the deleting destructor of basic_fstream<char> on the object that contains this subobject.
   HOW: subtracts 8 from this and calls the destructor at 0x158844.
   WAITS: no
   entry: a0 = the subobject; exit: none */
extern "C" void thunk_1589ac(char *self) __asm__("_ZThn8_NSt13basic_fstreamIcSt11char_traitsIcEED0Ev");
extern "C" void thunk_1589ac(char *self)
{
    f_158844(self - 8);
}

/* @implements 0x158ae0 us _ZTv0_n12_NSdD1Ev
   WHAT IT DOES: virtual thunk: runs the complete object destructor of basic_iostream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x158a58.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_158ae0(char *self) __asm__("_ZTv0_n12_NSdD1Ev");
extern "C" void thunk_158ae0(char *self)
{
    f_158a58(self + (*(int **)self)[-3]);
}

/* @implements 0x158b04 us _ZThn8_NSdD1Ev
   WHAT IT DOES: non-virtual thunk: runs the complete object destructor of basic_iostream<char> on the object that contains this subobject.
   HOW: subtracts 8 from this and calls the destructor at 0x158a58.
   WAITS: no
   entry: a0 = the subobject; exit: none */
extern "C" void thunk_158b04(char *self) __asm__("_ZThn8_NSdD1Ev");
extern "C" void thunk_158b04(char *self)
{
    f_158a58(self - 8);
}

/* @implements 0x158bb8 us _ZTv0_n12_NSdD0Ev
   WHAT IT DOES: virtual thunk: runs the deleting destructor of basic_iostream<char> on the complete object.
   HOW: reads the virtual base offset at vtable[-3], adds it to this and calls the destructor
   at 0x158b20.
   WAITS: no
   entry: a0 = the virtual base subobject; exit: none */
extern "C" void thunk_158bb8(char *self) __asm__("_ZTv0_n12_NSdD0Ev");
extern "C" void thunk_158bb8(char *self)
{
    f_158b20(self + (*(int **)self)[-3]);
}

/* @implements 0x158bdc us _ZThn8_NSdD0Ev
   WHAT IT DOES: non-virtual thunk: runs the deleting destructor of basic_iostream<char> on the object that contains this subobject.
   HOW: subtracts 8 from this and calls the destructor at 0x158b20.
   WAITS: no
   entry: a0 = the subobject; exit: none */
extern "C" void thunk_158bdc(char *self) __asm__("_ZThn8_NSdD0Ev");
extern "C" void thunk_158bdc(char *self)
{
    f_158b20(self - 8);
}
