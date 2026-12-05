/* libsupc++ eh_personality.cc (GCC 3.3.3) with the unwind-pe.h routines it includes: the
   C++ exception personality's LSDA reader, as linked at retail 0x1526ec to 0x153138 (object
   411). The unwind-pe.h helpers are plain static functions here, so each keeps an out-of-line
   copy (size_of_encoded_value is the library's own, in the object before this one). */

typedef unsigned int _Unwind_Word;
typedef int _Unwind_Sword;
typedef unsigned int _Unwind_Ptr;

struct _Unwind_Context;

extern "C" {
void abort(void);
unsigned int size_of_encoded_value(unsigned char encoding) __asm__("f_15267c");
_Unwind_Ptr _Unwind_GetRegionStart(struct _Unwind_Context *);
_Unwind_Ptr _Unwind_GetTextRelBase(struct _Unwind_Context *);
_Unwind_Ptr _Unwind_GetDataRelBase(struct _Unwind_Context *);
}

#define DW_EH_PE_omit 0xff
#define DW_EH_PE_absptr 0x00
#define DW_EH_PE_pcrel 0x10
#define DW_EH_PE_textrel 0x20
#define DW_EH_PE_datarel 0x30
#define DW_EH_PE_funcrel 0x40
#define DW_EH_PE_aligned 0x50

namespace std {
class type_info {
public:
    virtual ~type_info();
    virtual bool __is_pointer_p() const;
    virtual bool __is_function_p() const;
    virtual bool __do_catch(const type_info *thr_type, void **thr_obj, unsigned outer) const;
};
}

/* @implements 0x1526ec us _Z21base_of_encoded_valuehP15_Unwind_Context
   WHAT IT DOES: the base address an encoded exception-table pointer is relative to: none for
   omitted, absolute, pc relative and aligned encodings, else the text, data or function base of
   the frame.
   HOW: a switch on the base bits of the encoding byte; an unknown base aborts.
   WAITS: no
   entry: a0 = encoding, a1 = context; exit: the base */
static _Unwind_Ptr base_of_encoded_value(unsigned char encoding, struct _Unwind_Context *context)
{
    if (encoding == DW_EH_PE_omit)
        return 0;

    switch (encoding & 0x70) {
    case DW_EH_PE_absptr:
    case DW_EH_PE_pcrel:
    case DW_EH_PE_aligned:
        return 0;

    case DW_EH_PE_textrel:
        return _Unwind_GetTextRelBase(context);
    case DW_EH_PE_datarel:
        return _Unwind_GetDataRelBase(context);
    case DW_EH_PE_funcrel:
        return _Unwind_GetRegionStart(context);
    }
    abort();
}

/* @implements 0x152794 us _Z12read_uleb128PKhPj
   WHAT IT DOES: reads an unsigned LEB128 number.
   HOW: seven bits per byte, low group first, until a byte without the high bit.
   WAITS: no
   entry: a0 = cursor, a1 = result; exit: the cursor past the number, *a1 = the value */
static const unsigned char *read_uleb128(const unsigned char *p, _Unwind_Word *val)
{
    unsigned int shift = 0;
    unsigned char byte;
    _Unwind_Word result = 0;

    do {
        byte = *p++;
        result |= (byte & 0x7f) << shift;
        shift += 7;
    } while (byte & 0x80);

    *val = result;
    return p;
}

/* @implements 0x1527c8 us _Z12read_sleb128PKhPi
   WHAT IT DOES: reads a signed LEB128 number.
   HOW: like read_uleb128, then sign extends when bit 6 of the last byte is set.
   WAITS: no
   entry: a0 = cursor, a1 = result; exit: the cursor past the number, *a1 = the value */
static const unsigned char *read_sleb128(const unsigned char *p, _Unwind_Sword *val)
{
    unsigned int shift = 0;
    unsigned char byte;
    _Unwind_Word result = 0;

    do {
        byte = *p++;
        result |= (byte & 0x7f) << shift;
        shift += 7;
    } while (byte & 0x80);

    if (shift < 8 * sizeof(result) && (byte & 0x40) != 0)
        result |= -1 << shift;

    *val = (_Unwind_Sword)result;
    return p;
}

union unaligned {
    void *ptr;
    unsigned u2 __attribute__((mode(HI)));
    unsigned u4 __attribute__((mode(SI)));
    unsigned u8 __attribute__((mode(DI)));
    signed s2 __attribute__((mode(HI)));
    signed s4 __attribute__((mode(SI)));
    signed s8 __attribute__((mode(DI)));
} __attribute__((__packed__));

/* @implements 0x152820 us _Z28read_encoded_value_with_basehjPKhPj
   WHAT IT DOES: reads one DWARF encoded pointer: the format in the low nibble, the base in
   the next, a flag in bit 7 for one more indirection.
   HOW: aligned (0x50) rounds up to 4; otherwise a 13 way switch on the format reads 4, 2 or 8
   byte values or LEB128 numbers (8 byte values are cut to 32 bits); a non zero result gets the
   base (or the cursor position for pc relative) added and, when bit 7 is set, is loaded through.
   WAITS: no
   entry: a0 = encoding, a1 = base, a2 = cursor, a3 = result; exit: cursor past the value */
static const unsigned char *read_encoded_value_with_base(unsigned char encoding, _Unwind_Ptr base,
                                                         const unsigned char *p, _Unwind_Ptr *val)
{
    union unaligned *u = (union unaligned *)p;
    _Unwind_Ptr result;

    if (encoding == DW_EH_PE_aligned) {
        _Unwind_Ptr a = (_Unwind_Ptr)p;
        a = (a + sizeof(void *) - 1) & -sizeof(void *);
        result = *(_Unwind_Ptr *)a;
        p = (const unsigned char *)(a + sizeof(void *));
    } else {
        switch (encoding & 0x0f) {
        case 0x00:
            result = (_Unwind_Ptr)u->ptr;
            p += sizeof(void *);
            break;
        case 0x01: {
            _Unwind_Word tmp;
            p = read_uleb128(p, &tmp);
            result = (_Unwind_Ptr)tmp;
        } break;
        case 0x09: {
            _Unwind_Sword tmp;
            p = read_sleb128(p, &tmp);
            result = (_Unwind_Ptr)tmp;
        } break;
        case 0x02:
            result = u->u2;
            p += 2;
            break;
        case 0x03:
            result = u->u4;
            p += 4;
            break;
        case 0x04:
            result = u->u8;
            p += 8;
            break;
        case 0x0a:
            result = u->s2;
            p += 2;
            break;
        case 0x0b:
            result = u->s4;
            p += 4;
            break;
        case 0x0c:
            result = u->s8;
            p += 8;
            break;
        default:
            abort();
        }

        if (result != 0) {
            result += ((encoding & 0x70) == DW_EH_PE_pcrel ? (_Unwind_Ptr)u : base);
            if (encoding & 0x80)
                result = *(_Unwind_Ptr *)result;
        }
    }

    *val = result;
    return p;
}

static inline const unsigned char *read_encoded_value(struct _Unwind_Context *context, unsigned char encoding,
                                               const unsigned char *p, _Unwind_Ptr *val)
{
    return read_encoded_value_with_base(encoding, base_of_encoded_value(encoding, context), p, val);
}

struct lsda_header_info {
    _Unwind_Ptr Start;
    _Unwind_Ptr LPStart;
    _Unwind_Ptr ttype_base;
    const unsigned char *TType;
    const unsigned char *action_table;
    unsigned char ttype_encoding;
    unsigned char call_site_encoding;
};

/* @implements 0x1529a8 us _Z17parse_lsda_headerP15_Unwind_ContextPKhP16lsda_header_info
   WHAT IT DOES: reads the header of a language specific data area: the landing pad base, the
   type table's encoding and end, and the call-site table's encoding and length.
   HOW: libsupc++ eh_personality.cc parse_lsda_header.
   WAITS: no
   entry: a0 = context, a1 = LSDA, a2 = info; exit: the start of the call-site table */
static const unsigned char *parse_lsda_header(struct _Unwind_Context *context, const unsigned char *p,
                                              lsda_header_info *info)
{
    _Unwind_Word tmp;
    unsigned char lpstart_encoding;

    info->Start = (context ? _Unwind_GetRegionStart(context) : 0);

    lpstart_encoding = *p++;
    if (lpstart_encoding != DW_EH_PE_omit)
        p = read_encoded_value(context, lpstart_encoding, p, &info->LPStart);
    else
        info->LPStart = info->Start;

    info->ttype_encoding = *p++;
    if (info->ttype_encoding != DW_EH_PE_omit) {
        p = read_uleb128(p, &tmp);
        info->TType = p + tmp;
    } else
        info->TType = 0;

    info->call_site_encoding = *p++;
    p = read_uleb128(p, &tmp);
    info->action_table = p + tmp;

    return p;
}

/* @implements 0x152aa8 us _Z15get_ttype_entryP16lsda_header_infoj
   WHAT IT DOES: the i'th entry of an LSDA's type table, counted backwards from the table's end.
   HOW: libsupc++ eh_personality.cc get_ttype_entry.
   WAITS: no
   entry: a0 = info, a1 = index; exit: the type_info pointer */
static const std::type_info *get_ttype_entry(lsda_header_info *info, _Unwind_Word i)
{
    _Unwind_Ptr ptr;

    i *= size_of_encoded_value(info->ttype_encoding);
    read_encoded_value_with_base(info->ttype_encoding, info->ttype_base, info->TType - i, &ptr);

    return reinterpret_cast<const std::type_info *>(ptr);
}

/* @implements 0x152b00 us _Z16get_adjusted_ptrPKSt9type_infoS1_PPv
   WHAT IT DOES: asks the catch type whether it catches the thrown type, adjusting the object
   pointer for base classes; a thrown pointer is passed by value.
   HOW: libsupc++ eh_personality.cc get_adjusted_ptr.
   WAITS: no
   entry: a0 = catch type, a1 = thrown type, a2 = pointer to the object pointer; exit: caught */
static bool get_adjusted_ptr(const std::type_info *catch_type, const std::type_info *throw_type,
                             void **thrown_ptr_p)
{
    void *thrown_ptr = *thrown_ptr_p;

    if (throw_type->__is_pointer_p())
        thrown_ptr = *(void **)thrown_ptr;

    if (catch_type->__do_catch(throw_type, &thrown_ptr, 1)) {
        *thrown_ptr_p = thrown_ptr;
        return true;
    }

    return false;
}

/* @implements 0x152b98 us _Z20check_exception_specP16lsda_header_infoPKSt9type_infoPvi
   WHAT IT DOES: walks an exception specification's list of allowed types and tells whether
   the thrown type is one of them.
   HOW: libsupc++ eh_personality.cc check_exception_spec.
   WAITS: no
   entry: a0 = info, a1 = thrown type, a2 = object, a3 = filter value; exit: allowed */
static bool check_exception_spec(lsda_header_info *info, const std::type_info *throw_type,
                                 void *thrown_ptr, _Unwind_Sword filter_value)
{
    const unsigned char *e = info->TType - filter_value - 1;

    while (1) {
        const std::type_info *catch_type;
        _Unwind_Word tmp;

        e = read_uleb128(e, &tmp);

        if (tmp == 0)
            return false;

        catch_type = get_ttype_entry(info, tmp);

        if (get_adjusted_ptr(catch_type, throw_type, &thrown_ptr))
            return true;
    }
}

/* @implements 0x152c28 us _Z20empty_exception_specP16lsda_header_infoi
   WHAT IT DOES: tells whether an exception specification lists no types at all (throw()).
   HOW: libsupc++ eh_personality.cc empty_exception_spec.
   WAITS: no
   entry: a0 = info, a1 = filter value; exit: true when the list is empty */
static bool empty_exception_spec(lsda_header_info *info, _Unwind_Sword filter_value)
{
    const unsigned char *e = info->TType - filter_value - 1;
    _Unwind_Word tmp;

    e = read_uleb128(e, &tmp);
    return tmp == 0;
}
