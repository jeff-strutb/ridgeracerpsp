/* Small methods of the file stream classes (retail 0x15572c to 0x158bf8, object 429). The
   stream classes hold a basic_filebuf at +12 and reach their virtual base basic_ios through
   the offset stored 12 bytes before the vtable's address point. */

extern "C" {
void *f_155bcc(void *filebuf, const char *name, int mode);
void *f_155d08(void *filebuf);
void f_158d08(void *ios, int state);
int f_15a338(void *file);
void f_15a4a0(void *obj, int arg);
}

/* @implements 0x155710 us f_155710
   WHAT IT DOES: returns the file descriptor of the filebuf's file.
   HOW: calls __basic_file<char>::fd on the file member at +100.
   WAITS: no
   entry: a0 = filebuf; exit: the descriptor */
extern "C" int f_155710(char *self)
{
    return f_15a338(self + 100);
}

/* @implements 0x156040 us f_156040
   WHAT IT DOES: calls f_15a4a0 on the object with the second argument 0.
   HOW: forwards this and 0.
   WAITS: no
   entry: a0 = object; exit: none */
extern "C" void f_156040(void *self)
{
    f_15a4a0(self, 0);
}

/* @implements 0x158190 us _ZNSt13basic_fstreamIcSt11char_traitsIcEE4openEPKcSt13_Ios_Openmode
   WHAT IT DOES: basic_fstream<char>::open: opens the file on the stream's filebuf and sets
   failbit in the stream state when that fails.
   HOW: calls basic_filebuf::open on the member at +12; on a null result reaches the virtual
   base ios and calls clear(rdstate() | failbit).
   WAITS: no
   entry: a0 = stream, a1 = file name, a2 = open mode; exit: none */
extern "C" void fstream_open(char *self, const char *name, int mode)
    __asm__("_ZNSt13basic_fstreamIcSt11char_traitsIcEE4openEPKcSt13_Ios_Openmode");
extern "C" void fstream_open(char *self, const char *name, int mode)
{
    if (!f_155bcc(self + 12, name, mode)) {
        char *ios = self + (*(int **)self)[-3];
        f_158d08(ios, *(int *)(ios + 20) | 4);
    }
}

/* @implements 0x158a0c us _ZNSt13basic_fstreamIcSt11char_traitsIcEE5closeEv
   WHAT IT DOES: basic_fstream<char>::close: closes the stream's filebuf and sets failbit in
   the stream state when that fails.
   HOW: calls basic_filebuf::close on the member at +12; on a null result reaches the virtual
   base ios and calls clear(rdstate() | failbit).
   WAITS: no
   entry: a0 = stream; exit: none */
extern "C" void fstream_close(char *self)
    __asm__("_ZNSt13basic_fstreamIcSt11char_traitsIcEE5closeEv");
extern "C" void fstream_close(char *self)
{
    if (!f_155d08(self + 12)) {
        char *ios = self + (*(int **)self)[-3];
        f_158d08(ios, *(int *)(ios + 20) | 4);
    }
}
