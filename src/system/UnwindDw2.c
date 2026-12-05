/* @cflags: -fexceptions */
/* The DWARF 2 stack unwinder of the C++ runtime (libgcc unwind-dw2.c and unwind-pe.h, GCC 3.3
   family), as linked at retail 0x165068 to 0x167270 (object 450). Evidence: the encoded value
   reader has the 13 way switch of read_encoded_value_with_base, extract_cie_info reads the
   "eh", 'z', 'L', 'R' and 'P' augmentation letters, 0x166df8 is _Unwind_Resume (symbols.csv),
   and the context is 736 bytes: 177 register slots, cfa, ra, lsda, three base words, args. */

typedef unsigned int _Unwind_Word;
typedef int _Unwind_Sword;
typedef unsigned int _Unwind_Ptr;

struct dwarf_eh_bases {
    void *tbase;
    void *dbase;
    void *func;
};

struct _Unwind_Context {
    void *reg[177];
    void *cfa;
    void *ra;
    void *lsda;
    struct dwarf_eh_bases bases;
    _Unwind_Word args_size;
};

struct dwarf_cie {
    unsigned length;
    int CIE_id;
    unsigned char version;
    unsigned char augmentation[1];
};

typedef struct {
    struct frame_state_reg_info {
        struct {
            union {
                _Unwind_Word reg;
                _Unwind_Sword offset;
                const unsigned char *exp;
            } loc;
            enum { REG_UNSAVED, REG_SAVED_OFFSET, REG_SAVED_REG, REG_SAVED_EXP } how;
        } reg[177];
        struct frame_state_reg_info *prev;
    } regs;

    _Unwind_Sword cfa_offset;
    _Unwind_Word cfa_reg;
    const unsigned char *cfa_exp;
    enum { CFA_UNSET, CFA_REG_OFFSET, CFA_EXP } cfa_how;

    void *pc;
    _Unwind_Ptr personality;
    _Unwind_Sword data_align;
    _Unwind_Word code_align;
    unsigned char retaddr_column;
    unsigned char fde_encoding;
    unsigned char lsda_encoding;
    unsigned char saw_z;
    void *eh_ptr;
} _Unwind_FrameState;

struct dwarf_fde {
    unsigned length;
    int CIE_delta;
    unsigned char pc_begin[];
};

/* The old (pre GCC 3) frame description __frame_state_for fills in. */
struct frame_state {
    void *cfa;
    void *eh_ptr;
    long cfa_offset;
    long args_size;
    long reg_or_offset[177];
    unsigned short cfa_reg;
    unsigned short retaddr_column;
    char saved[177];
};

typedef unsigned long long _Unwind_Exception_Class;
struct _Unwind_Exception;
typedef void (*_Unwind_Exception_Cleanup_Fn)(int reason, struct _Unwind_Exception *exc);
struct _Unwind_Exception {
    _Unwind_Exception_Class exception_class;
    _Unwind_Exception_Cleanup_Fn exception_cleanup;
    _Unwind_Word private_1;
    _Unwind_Word private_2;
};
typedef int (*_Unwind_Personality_Fn)(int version, int actions, _Unwind_Exception_Class cls,
                                      struct _Unwind_Exception *exc,
                                      struct _Unwind_Context *context);
typedef int (*_Unwind_Stop_Fn)(int version, int actions, _Unwind_Exception_Class cls,
                               struct _Unwind_Exception *exc, struct _Unwind_Context *context,
                               void *stop_parameter);
typedef int (*_Unwind_Trace_Fn)(struct _Unwind_Context *, void *);

extern void abort(void);
extern void *memset(void *, int, unsigned int);
extern void *memcpy(void *, const void *, unsigned int);
extern unsigned int size_of_encoded_value(unsigned char encoding);
extern unsigned char dwarf_reg_size_table[176];
extern void init_dwarf_reg_size_table(void);
extern void execute_cfa_program(const unsigned char *insn_ptr, const unsigned char *insn_end,
                                struct _Unwind_Context *context, _Unwind_FrameState *fs);
extern _Unwind_Ptr execute_stack_op(const unsigned char *op_ptr, const unsigned char *op_end,
                                    struct _Unwind_Context *context, _Unwind_Ptr initial);
extern unsigned int strlen(const char *);
#define CFA_REG_OFFSET_VALUE 1
extern void *_Unwind_Find_FDE(void *pc, struct dwarf_eh_bases *bases);

/* @implements 0x16532c us _Unwind_GetLanguageSpecificData
   WHAT IT DOES: the language specific data area of the frame the context describes.
   HOW: returns the context's lsda field (+716).
   WAITS: no
   entry: a0 = context; exit: the lsda pointer
   (unreached: no caller in the static map) */
void *_Unwind_GetLanguageSpecificData(struct _Unwind_Context *context)
{
    return context->lsda;
}

/* @implements 0x165334 us _Unwind_GetRegionStart
   WHAT IT DOES: the start address of the function whose frame the context describes.
   HOW: returns bases.func (+728).
   WAITS: no
   entry: a0 = context; exit: the function start */
_Unwind_Ptr _Unwind_GetRegionStart(struct _Unwind_Context *context)
{
    return (_Unwind_Ptr)context->bases.func;
}

/* @implements 0x16536c us _Unwind_GetDataRelBase
   WHAT IT DOES: the base for data relative encodings of the frame.
   HOW: returns bases.dbase (+724).
   WAITS: no
   entry: a0 = context; exit: the data base */
_Unwind_Ptr _Unwind_GetDataRelBase(struct _Unwind_Context *context)
{
    return (_Unwind_Ptr)context->bases.dbase;
}

/* @implements 0x165374 us _Unwind_GetTextRelBase
   WHAT IT DOES: the base for text relative encodings of the frame.
   HOW: returns bases.tbase (+720).
   WAITS: no
   entry: a0 = context; exit: the text base */
_Unwind_Ptr _Unwind_GetTextRelBase(struct _Unwind_Context *context)
{
    return (_Unwind_Ptr)context->bases.tbase;
}

/* @implements 0x165068 us base_from_object
   WHAT IT DOES: the base address a DWARF pointer encoding is relative to.
   HOW: 0xff means no value (0); the high nibble selects text, data or function relative;
   an unknown form aborts.
   WAITS: no
   entry: a0 = encoding byte, a1 = context; exit: the base */
_Unwind_Ptr base_from_object(unsigned char encoding, struct _Unwind_Context *context)
{
    if (encoding == 0xff)
        return 0;

    switch (encoding & 0x70) {
    case 0x00:
    case 0x10:
    case 0x50:
        return 0;
    case 0x20:
        return _Unwind_GetTextRelBase(context);
    case 0x30:
        return _Unwind_GetDataRelBase(context);
    case 0x40:
        return _Unwind_GetRegionStart(context);
    }
    abort();
}

/* @implements 0x165110 us read_uleb128
   WHAT IT DOES: reads an unsigned LEB128 number.
   HOW: seven bits per byte, low group first, until a byte without the high bit.
   WAITS: no
   entry: a0 = cursor, a1 = result; exit: the cursor past the number, *a1 = the value */
const unsigned char *read_uleb128(const unsigned char *p, _Unwind_Word *val)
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

/* @implements 0x165144 us read_sleb128
   WHAT IT DOES: reads a signed LEB128 number.
   HOW: like read_uleb128, then sign extends when bit 6 of the last byte is set.
   WAITS: no
   entry: a0 = cursor, a1 = result; exit: the cursor past the number, *a1 = the value */
const unsigned char *read_sleb128(const unsigned char *p, _Unwind_Sword *val)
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

/* @implements 0x16533c us _Unwind_FindEnclosingFunction
   WHAT IT DOES: the start of the function that contains a code address.
   HOW: looks the address minus one up with _Unwind_Find_FDE and returns bases.func, or 0.
   WAITS: no
   entry: a0 = pc; exit: the function start or 0 */
void *_Unwind_FindEnclosingFunction(void *pc)
{
    struct dwarf_eh_bases bases;
    void *ent = _Unwind_Find_FDE((char *)pc - 1, &bases);
    if (ent)
        return bases.func;
    else
        return 0;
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

/* @draft 0x16519c us read_encoded_value_with_base
   WHAT IT DOES: reads one DWARF encoded pointer: the format in the low nibble, the base in
   the next, a flag in bit 7 for one more indirection.
   HOW: aligned (0x50) rounds up to 4; otherwise a 13 way switch on the format reads 4, 2 or 8
   byte values or LEB128 numbers (8 byte values are cut to 32 bits); a non zero result gets the
   base (or the cursor position for pc relative) added and, when bit 7 is set, is loaded through.
   WAITS: no
   entry: a0 = encoding, a1 = base, a2 = cursor, a3 = result; exit: cursor past the value
   Retail's 400 bytes include the 8 byte _Unwind_GetCFA at 0x165324 (lw v0,708(a0)), which the
   function map does not list separately, so the size can never match until the map splits it. */
const unsigned char *read_encoded_value_with_base(unsigned char encoding, _Unwind_Ptr base,
                                                  const unsigned char *p, _Unwind_Ptr *val)
{
    union unaligned *u = (union unaligned *)p;
    _Unwind_Ptr result;

    if (encoding == 0x50) {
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
            result += ((encoding & 0x70) == 0x10 ? (_Unwind_Ptr)u : base);
            if (encoding & 0x80)
                result = *(_Unwind_Ptr *)result;
        }
    }

    *val = result;
    return p;
}

/* @draft 0x16537c us extract_cie_info
   WHAT IT DOES: reads a common information entry's augmentation and fixed fields into a frame
   state: alignments, return address column, LSDA and FDE encodings, personality routine.
   HOW: the old "eh" augmentation puts a pointer first; then code and data alignment and the
   return column, an optional 'z' length, and the letters L, R and P in a loop; an unknown letter
   ends it.
   WAITS: no
   entry: a0 = CIE, a1 = context, a2 = frame state; exit: the end of the augmentation data or 0 */
static inline const unsigned char *read_encoded_value(struct _Unwind_Context *context,
                                               unsigned char encoding, const unsigned char *p,
                                               _Unwind_Ptr *val)
{
    return read_encoded_value_with_base(encoding, base_from_object(encoding, context), p, val);
}

const unsigned char *extract_cie_info(struct dwarf_cie *cie, struct _Unwind_Context *context,
                                      _Unwind_FrameState *fs)
{
    const unsigned char *aug = cie->augmentation;
    const unsigned char *p = aug + strlen((const char *)aug) + 1;
    const unsigned char *ret = 0;
    _Unwind_Word utmp;

    if (aug[0] == 'e' && aug[1] == 'h') {
        fs->eh_ptr = ((union unaligned *)p)->ptr;
        p += sizeof(void *);
        aug += 2;
    }

    p = read_uleb128(p, &fs->code_align);
    p = read_sleb128(p, &fs->data_align);
    fs->retaddr_column = *p++;
    fs->lsda_encoding = 0xff;

    if (*aug == 'z') {
        p = read_uleb128(p, &utmp);
        ret = p + utmp;
        fs->saw_z = 1;
        ++aug;
    }

    while (*aug != '\0') {
        if (aug[0] == 'L') {
            fs->lsda_encoding = *p++;
            aug += 1;
        } else if (aug[0] == 'R') {
            fs->fde_encoding = *p++;
            aug += 1;
        } else if (aug[0] == 'P') {
            p = read_encoded_value(context, *p, p + 1, &fs->personality);
            aug += 1;
        } else
            return ret;
    }

    return ret ? ret : p;
}

static inline _Unwind_Word _Unwind_GetGR(struct _Unwind_Context *context, int index)
{
    return *(_Unwind_Word *)context->reg[index];
}

/* @implements 0x165558 us execute_stack_op
   WHAT IT DOES: evaluates a DWARF expression (a location or CFA given as stack machine code)
   and returns its value.
   HOW: a 64 entry stack starts with the initial value; each opcode pushes a constant, a register
   value or a register plus offset, or works on the top entries (dup, drop, pick, over, rot,
   unary and binary arithmetic, comparisons, skip and branch); a stack under or overflow or an
   unknown opcode aborts; the result is the top entry.
   WAITS: no
   entry: a0 = code start, a1 = code end, a2 = context, a3 = initial value; exit: the value */
_Unwind_Ptr execute_stack_op(const unsigned char *op_ptr, const unsigned char *op_end,
                             struct _Unwind_Context *context, _Unwind_Ptr initial)
{
    _Unwind_Word stack[64];
    int stack_elt;

    stack[0] = initial;
    stack_elt = 1;

    while (op_ptr < op_end) {
        unsigned op = *op_ptr++;
        _Unwind_Word result, reg, utmp;
        _Unwind_Sword offset, stmp;

        switch (op) {
        case 0x30 ... 0x4f:
            result = op - 0x30;
            break;

        case 0x03:
            result = (_Unwind_Word)(_Unwind_Ptr)((union unaligned *)op_ptr)->ptr;
            op_ptr += sizeof(void *);
            break;

        case 0x08:
            result = *(unsigned char *)op_ptr;
            op_ptr += 1;
            break;
        case 0x09:
            result = *(signed char *)op_ptr;
            op_ptr += 1;
            break;
        case 0x0a:
            result = ((union unaligned *)op_ptr)->u2;
            op_ptr += 2;
            break;
        case 0x0b:
            result = ((union unaligned *)op_ptr)->s2;
            op_ptr += 2;
            break;
        case 0x0c:
            result = ((union unaligned *)op_ptr)->u4;
            op_ptr += 4;
            break;
        case 0x0d:
            result = ((union unaligned *)op_ptr)->s4;
            op_ptr += 4;
            break;
        case 0x0e:
            result = ((union unaligned *)op_ptr)->u8;
            op_ptr += 8;
            break;
        case 0x0f:
            result = ((union unaligned *)op_ptr)->s8;
            op_ptr += 8;
            break;
        case 0x10:
            op_ptr = read_uleb128(op_ptr, &result);
            break;
        case 0x11:
            op_ptr = read_sleb128(op_ptr, &stmp);
            result = stmp;
            break;

        case 0x50 ... 0x6f:
            result = _Unwind_GetGR(context, op - 0x50);
            break;
        case 0x90:
            op_ptr = read_uleb128(op_ptr, &reg);
            result = _Unwind_GetGR(context, reg);
            break;

        case 0x70 ... 0x8f:
            op_ptr = read_sleb128(op_ptr, &offset);
            result = _Unwind_GetGR(context, op - 0x70) + offset;
            break;
        case 0x92:
            op_ptr = read_uleb128(op_ptr, &reg);
            op_ptr = read_sleb128(op_ptr, &offset);
            result = _Unwind_GetGR(context, reg) + offset;
            break;

        case 0x12:
            if (stack_elt < 1)
                abort();
            result = stack[stack_elt - 1];
            break;

        case 0x13:
            if (--stack_elt < 0)
                abort();
            goto no_push;

        case 0x15:
            offset = *op_ptr++;
            if (offset >= stack_elt - 1)
                abort();
            result = stack[stack_elt - 1 - offset];
            break;

        case 0x14:
            if (stack_elt < 2)
                abort();
            result = stack[stack_elt - 2];
            break;

        case 0x17: {
            _Unwind_Word t1, t2, t3;

            if (stack_elt < 3)
                abort();
            t1 = stack[stack_elt - 1];
            t2 = stack[stack_elt - 2];
            t3 = stack[stack_elt - 3];
            stack[stack_elt - 1] = t2;
            stack[stack_elt - 2] = t3;
            stack[stack_elt - 3] = t1;
            goto no_push;
        }

        case 0x06:
        case 0x94:
        case 0x19:
        case 0x1f:
        case 0x20:
        case 0x23:
            if (--stack_elt < 0)
                abort();
            result = stack[stack_elt];

            switch (op) {
            case 0x06: {
                void *ptr = (void *)(_Unwind_Ptr)result;
                result = (_Unwind_Ptr)((union unaligned *)ptr)->ptr;
            } break;

            case 0x94: {
                void *ptr = (void *)(_Unwind_Ptr)result;
                switch (*op_ptr++) {
                case 1:
                    result = *(unsigned char *)ptr;
                    break;
                case 2:
                    result = ((union unaligned *)ptr)->u2;
                    break;
                case 4:
                    result = ((union unaligned *)ptr)->u4;
                    break;
                case 8:
                    result = ((union unaligned *)ptr)->u8;
                    break;
                default:
                    abort();
                }
            } break;

            case 0x19:
                if ((_Unwind_Sword)result < 0)
                    result = -result;
                break;
            case 0x1f:
                result = -result;
                break;
            case 0x20:
                result = ~result;
                break;
            case 0x23:
                op_ptr = read_uleb128(op_ptr, &utmp);
                result += utmp;
                break;
            default:
                abort();
            }
            break;

        case 0x1a:
        case 0x1b:
        case 0x1c:
        case 0x1d:
        case 0x1e:
        case 0x21:
        case 0x22:
        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:
        case 0x2c:
        case 0x2a:
        case 0x29:
        case 0x2d:
        case 0x2b:
        case 0x2e: {
            _Unwind_Word first, second;
            if ((stack_elt -= 2) < 0)
                abort();
            second = stack[stack_elt];
            first = stack[stack_elt + 1];

            switch (op) {
            case 0x1a:
                result = second & first;
                break;
            case 0x1b:
                result = (_Unwind_Sword)second / (_Unwind_Sword)first;
                break;
            case 0x1c:
                result = second - first;
                break;
            case 0x1d:
                result = (_Unwind_Sword)second % (_Unwind_Sword)first;
                break;
            case 0x1e:
                result = second * first;
                break;
            case 0x21:
                result = second | first;
                break;
            case 0x22:
                result = second + first;
                break;
            case 0x24:
                result = second << first;
                break;
            case 0x25:
                result = second >> first;
                break;
            case 0x26:
                result = (_Unwind_Sword)second >> first;
                break;
            case 0x27:
                result = second ^ first;
                break;
            case 0x2c:
                result = (_Unwind_Sword)first <= (_Unwind_Sword)second;
                break;
            case 0x2a:
                result = (_Unwind_Sword)first >= (_Unwind_Sword)second;
                break;
            case 0x29:
                result = (_Unwind_Sword)first == (_Unwind_Sword)second;
                break;
            case 0x2d:
                result = (_Unwind_Sword)first < (_Unwind_Sword)second;
                break;
            case 0x2b:
                result = (_Unwind_Sword)first > (_Unwind_Sword)second;
                break;
            case 0x2e:
                result = (_Unwind_Sword)first != (_Unwind_Sword)second;
                break;
            default:
                abort();
            }
        } break;

        case 0x2f:
            offset = ((union unaligned *)op_ptr)->s2;
            op_ptr += 2;
            op_ptr += offset;
            goto no_push;

        case 0x28:
            if (--stack_elt < 0)
                abort();
            offset = ((union unaligned *)op_ptr)->s2;
            op_ptr += 2;
            if (stack[stack_elt] != 0)
                op_ptr += offset;
            goto no_push;

        case 0x96:
            goto no_push;

        default:
            abort();
        }

        if ((unsigned)stack_elt >= sizeof(stack) / sizeof(*stack))
            abort();
        stack[stack_elt++] = result;
    no_push:;
    }

    if (--stack_elt < 0)
        abort();
    return stack[stack_elt];
}

/* @implements 0x165aa0 us execute_cfa_program
   WHAT IT DOES: plays a DWARF call frame program (the instructions of a CIE or an FDE) on a frame
   state, up to the context's return address.
   HOW: a loop while the program has bytes and the state's pc is below the return address; the top
   two bits of an opcode select advance_loc, offset and restore, the rest a switch over the
   DW_CFA_ opcodes (set_loc, advance_loc1/2/4, the register save and restore forms, remember and
   restore of the register state through a stack of states, the CFA definitions, expressions,
   the GNU args size); an unknown opcode aborts.
   WAITS: no
   entry: a0 = program start, a1 = program end, a2 = context, a3 = frame state; exit: frame state updated */
void execute_cfa_program(const unsigned char *insn_ptr, const unsigned char *insn_end,
                         struct _Unwind_Context *context, _Unwind_FrameState *fs)
{
    struct frame_state_reg_info *unused_rs = 0;

    fs->regs.prev = 0;

    while (insn_ptr < insn_end && (_Unwind_Ptr)fs->pc < (_Unwind_Ptr)context->ra) {
        unsigned char insn = *insn_ptr++;
        _Unwind_Word reg, utmp;
        _Unwind_Sword offset, stmp;

        if ((insn & 0xc0) == 0x40)
            fs->pc += (insn & 0x3f) * fs->code_align;
        else if ((insn & 0xc0) == 0x80) {
            reg = insn & 0x3f;
            insn_ptr = read_uleb128(insn_ptr, &utmp);
            offset = (_Unwind_Sword)utmp * fs->data_align;
            fs->regs.reg[reg].how = REG_SAVED_OFFSET;
            fs->regs.reg[reg].loc.offset = offset;
        } else if ((insn & 0xc0) == 0xc0) {
            reg = insn & 0x3f;
            fs->regs.reg[reg].how = REG_UNSAVED;
        } else
            switch (insn) {
            case 0x01:
                insn_ptr = read_encoded_value(context, fs->fde_encoding, insn_ptr,
                                              (_Unwind_Ptr *)&fs->pc);
                break;

            case 0x02:
                fs->pc += *(unsigned char *)insn_ptr * fs->code_align;
                insn_ptr += 1;
                break;
            case 0x03:
                fs->pc += ((union unaligned *)insn_ptr)->u2 * fs->code_align;
                insn_ptr += 2;
                break;
            case 0x04:
                fs->pc += ((union unaligned *)insn_ptr)->u4 * fs->code_align;
                insn_ptr += 4;
                break;

            case 0x05:
                insn_ptr = read_uleb128(insn_ptr, &reg);
                insn_ptr = read_uleb128(insn_ptr, &utmp);
                offset = (_Unwind_Sword)utmp * fs->data_align;
                fs->regs.reg[reg].how = REG_SAVED_OFFSET;
                fs->regs.reg[reg].loc.offset = offset;
                break;

            case 0x06:
                insn_ptr = read_uleb128(insn_ptr, &reg);
                fs->regs.reg[reg].how = REG_UNSAVED;
                break;

            case 0x07:
            case 0x08:
                insn_ptr = read_uleb128(insn_ptr, &reg);
                break;

            case 0x00:
                break;

            case 0x09: {
                _Unwind_Word reg2;
                insn_ptr = read_uleb128(insn_ptr, &reg);
                insn_ptr = read_uleb128(insn_ptr, &reg2);
                fs->regs.reg[reg].how = REG_SAVED_REG;
                fs->regs.reg[reg].loc.reg = reg2;
            } break;

            case 0x0a: {
                struct frame_state_reg_info *new_rs;
                if (unused_rs) {
                    new_rs = unused_rs;
                    unused_rs = unused_rs->prev;
                } else
                    new_rs = __builtin_alloca(sizeof(struct frame_state_reg_info));

                *new_rs = fs->regs;
                fs->regs.prev = new_rs;
            } break;

            case 0x0b: {
                struct frame_state_reg_info *old_rs = fs->regs.prev;
                fs->regs = *old_rs;
                old_rs->prev = unused_rs;
                unused_rs = old_rs;
            } break;

            case 0x0c:
                insn_ptr = read_uleb128(insn_ptr, &fs->cfa_reg);
                insn_ptr = read_uleb128(insn_ptr, &utmp);
                fs->cfa_offset = utmp;
                fs->cfa_how = CFA_REG_OFFSET;
                break;

            case 0x0d:
                insn_ptr = read_uleb128(insn_ptr, &fs->cfa_reg);
                fs->cfa_how = CFA_REG_OFFSET;
                break;

            case 0x0e:
                insn_ptr = read_uleb128(insn_ptr, &utmp);
                fs->cfa_offset = utmp;
                break;

            case 0x0f:
                fs->cfa_exp = insn_ptr;
                fs->cfa_how = CFA_EXP;
                insn_ptr = read_uleb128(insn_ptr, &utmp);
                insn_ptr += utmp;
                break;

            case 0x10:
                insn_ptr = read_uleb128(insn_ptr, &reg);
                fs->regs.reg[reg].how = REG_SAVED_EXP;
                fs->regs.reg[reg].loc.exp = insn_ptr;
                insn_ptr = read_uleb128(insn_ptr, &utmp);
                insn_ptr += utmp;
                break;

            case 0x11:
                insn_ptr = read_uleb128(insn_ptr, &reg);
                insn_ptr = read_sleb128(insn_ptr, &stmp);
                offset = stmp * fs->data_align;
                fs->regs.reg[reg].how = REG_SAVED_OFFSET;
                fs->regs.reg[reg].loc.offset = offset;
                break;

            case 0x12:
                insn_ptr = read_uleb128(insn_ptr, &fs->cfa_reg);
                insn_ptr = read_sleb128(insn_ptr, &fs->cfa_offset);
                fs->cfa_how = CFA_REG_OFFSET;
                break;

            case 0x13:
                insn_ptr = read_sleb128(insn_ptr, &fs->cfa_offset);
                break;

            case 0x2d:
                for (reg = 16; reg < 32; ++reg) {
                    fs->regs.reg[reg].how = REG_SAVED_OFFSET;
                    fs->regs.reg[reg].loc.offset = (reg - 16) * sizeof(void *);
                }
                break;

            case 0x2e:
                insn_ptr = read_uleb128(insn_ptr, &context->args_size);
                break;

            case 0x2f:
                insn_ptr = read_uleb128(insn_ptr, &reg);
                insn_ptr = read_uleb128(insn_ptr, &utmp);
                offset = (_Unwind_Word)utmp * fs->data_align;
                fs->regs.reg[reg].how = REG_SAVED_OFFSET;
                fs->regs.reg[reg].loc.offset = -offset;
                break;

            default:
                abort();
            }
    }
}

/* @implements 0x165fd0 us uw_frame_state_for
   WHAT IT DOES: finds the frame description entry for the context's return address and plays
   its call frame program, giving the frame state at that address.
   HOW: clears the state; no return address ends the stack (5); looks the entry up, takes its CIE
   (the entry's address minus the delta), reads the CIE with extract_cie_info (unknown
   augmentation is 3), runs the CIE's program then the FDE's up to the address, reading the
   augmentation (length, LSDA pointer) between them.
   WAITS: no
   entry: a0 = context, a1 = frame state; exit: 0 on success, 5 end of stack, 3 error */
int uw_frame_state_for(struct _Unwind_Context *context, _Unwind_FrameState *fs)
{
    const struct dwarf_fde *fde;
    const struct dwarf_cie *cie;
    const unsigned char *aug, *insn, *end;

    memset(fs, 0, sizeof(*fs));
    context->args_size = 0;
    context->lsda = 0;

    if (context->ra == 0)
        return 5;

    fde = (const struct dwarf_fde *)_Unwind_Find_FDE((char *)context->ra - 1, &context->bases);
    if (fde == 0)
        return 5;

    fs->pc = context->bases.func;

    cie = (const struct dwarf_cie *)((const char *)&fde->CIE_delta - fde->CIE_delta);
    insn = extract_cie_info((struct dwarf_cie *)cie, context, fs);
    if (insn == 0)
        return 3;

    end = (const unsigned char *)cie + cie->length + sizeof(cie->length);
    execute_cfa_program(insn, end, context, fs);

    aug = (const unsigned char *)fde + sizeof(*fde);
    aug += 2 * size_of_encoded_value(fs->fde_encoding);
    insn = 0;
    if (fs->saw_z) {
        _Unwind_Word i;
        aug = read_uleb128(aug, &i);
        insn = aug + i;
    }
    if (fs->lsda_encoding != 0xff)
        aug = read_encoded_value(context, fs->lsda_encoding, aug, (_Unwind_Ptr *)&context->lsda);

    if (insn == 0)
        insn = aug;
    end = (const unsigned char *)fde + fde->length + sizeof(fde->length);
    execute_cfa_program(insn, end, context, fs);

    return 0;
}

/* @implements 0x166144 us __frame_state_for
   WHAT IT DOES: the pre GCC 3 interface: the frame state at a code address in the old layout.
   HOW: builds a context whose return address is pc + 1, gets the new style state with
   uw_frame_state_for, refuses a CFA given by an expression, and converts every register slot
   (how it is saved, and its register or offset) into the old arrays.
   WAITS: no
   entry: a0 = code address, a1 = old frame state; exit: a1, or 0 when unwinding fails
   (unreached: only external callers) */
struct frame_state *__frame_state_for(void *pc_target, struct frame_state *state_in)
{
    struct _Unwind_Context context;
    _Unwind_FrameState fs;
    int reg;

    memset(&context, 0, sizeof(struct _Unwind_Context));
    context.ra = (char *)pc_target + 1;

    if (uw_frame_state_for(&context, &fs) != 0)
        return 0;

    if (fs.cfa_how == CFA_EXP)
        return 0;

    for (reg = 0; reg < 177; reg++) {
        state_in->saved[reg] = fs.regs.reg[reg].how;
        switch (state_in->saved[reg]) {
        case REG_SAVED_REG:
            state_in->reg_or_offset[reg] = fs.regs.reg[reg].loc.reg;
            break;
        case REG_SAVED_OFFSET:
            state_in->reg_or_offset[reg] = fs.regs.reg[reg].loc.offset;
            break;
        default:
            state_in->reg_or_offset[reg] = 0;
            break;
        }
    }

    state_in->cfa_offset = fs.cfa_offset;
    state_in->cfa_reg = fs.cfa_reg;
    state_in->retaddr_column = fs.retaddr_column;
    state_in->args_size = context.args_size;
    state_in->eh_ptr = fs.eh_ptr;

    return state_in;
}

/* @implements 0x16622c us uw_update_context_1
   WHAT IT DOES: moves a context from a frame to its caller using the frame state: computes the
   caller's CFA and where each saved register now lives.
   HOW: works from a copy of the old context; with no saved stack pointer the old CFA stands in
   for it; the CFA is a register plus an offset or an expression (anything else aborts); each
   register slot is then left alone, set to the CFA plus an offset, to another register's slot,
   or to the result of a stack expression.
   WAITS: no
   entry: a0 = context, a1 = frame state; exit: the context describes the caller */
void uw_update_context_1(struct _Unwind_Context *context, _Unwind_FrameState *fs)
{
    struct _Unwind_Context orig_context = *context;
    void *cfa;
    void *tmp_sp;
    long i;

    if (orig_context.reg[29] == 0) {
        tmp_sp = context->cfa;
        orig_context.reg[29] = &tmp_sp;
    }
    context->reg[29] = 0;

    switch (fs->cfa_how) {
    case CFA_REG_OFFSET:
        cfa = *(void **)orig_context.reg[fs->cfa_reg];
        cfa = (char *)cfa + fs->cfa_offset;
        break;
    case CFA_EXP: {
        const unsigned char *exp = fs->cfa_exp;
        _Unwind_Word len;
        exp = read_uleb128(exp, &len);
        cfa = (void *)execute_stack_op(exp, exp + len, &orig_context, 0);
    } break;
    default:
        abort();
    }
    context->cfa = cfa;

    for (i = 0; i < 177; ++i)
        switch (fs->regs.reg[i].how) {
        case REG_UNSAVED:
            break;
        case REG_SAVED_OFFSET:
            context->reg[i] = (char *)cfa + fs->regs.reg[i].loc.offset;
            break;
        case REG_SAVED_REG:
            context->reg[i] = orig_context.reg[fs->regs.reg[i].loc.reg];
            break;
        case REG_SAVED_EXP: {
            const unsigned char *exp = fs->regs.reg[i].loc.exp;
            _Unwind_Word len;
            _Unwind_Ptr val;
            exp = read_uleb128(exp, &len);
            val = execute_stack_op(exp, exp + len, &orig_context, (_Unwind_Ptr)cfa);
            context->reg[i] = (void *)val;
        } break;
        }
}

/* @implements 0x1663d8 us uw_update_context
   WHAT IT DOES: moves a context to the caller's frame and refreshes its return address.
   HOW: uw_update_context_1, then the return address is the word the return address column's
   slot points at, with bit 0 (the MIPS16 mark) cleared.
   WAITS: no
   entry: a0 = context, a1 = frame state; exit: context->ra updated */
void uw_update_context(struct _Unwind_Context *context, _Unwind_FrameState *fs)
{
    uw_update_context_1(context, fs);

    context->ra = (void *)((_Unwind_Ptr) * (void **)context->reg[fs->retaddr_column] & -2);
}

/* @implements 0x166428 us uw_init_context_1
   WHAT IT DOES: builds the context of the function that called the unwinder entry point.
   HOW: starts from the caller's return address (bit 0 cleared), gets its frame state, forces
   the stack pointer slot to the given outer CFA with offset 0, moves the context one frame and
   takes the given outer return address.
   WAITS: no
   entry: a0 = context, a1 = outer CFA, a2 = outer return address; exit: context filled */
void uw_init_context_1(struct _Unwind_Context *context, void *outer_cfa, void *outer_ra)
{
    void *ra = __builtin_extract_return_addr(__builtin_return_address(0));
    _Unwind_FrameState fs;
    void *cfa_slot;

    memset(context, 0, sizeof(struct _Unwind_Context));
    context->ra = ra;

    if (uw_frame_state_for(context, &fs) != 0)
        abort();

    cfa_slot = outer_cfa;
    context->reg[29] = &cfa_slot;
    fs.cfa_how = CFA_REG_OFFSET;
    fs.cfa_reg = 29;
    fs.cfa_offset = 0;

    uw_update_context_1(context, &fs);

    context->ra = __builtin_extract_return_addr(outer_ra);
}

/* @draft 0x1664d4 us uw_install_context_1
   WHAT IT DOES: copies the saved registers of a target context into the places the current
   context saved them, and returns the stack adjustment.
   HOW: makes sure the register size table exists, then for each register slot in both contexts
   that differs copies as many bytes as the table says; the result is the target's CFA (its
   stack pointer slot if saved) minus the current CFA plus the target's argument size.
   WAITS: no
   entry: a0 = current context, a1 = target context; exit: the stack adjustment */
long uw_install_context_1(struct _Unwind_Context *current, struct _Unwind_Context *target)
{
    long i;
    void *target_cfa;

    init_dwarf_reg_size_table();
    if (dwarf_reg_size_table[0] == 0)
        __builtin_init_dwarf_reg_size_table(dwarf_reg_size_table);

    for (i = 0; i < 176; ++i) {
        void *c = current->reg[i];
        void *t = target->reg[i];
        if (t && c && t != c)
            memcpy(c, t, dwarf_reg_size_table[i]);
    }

    if (target->reg[29])
        target_cfa = *(void **)target->reg[29];
    else
        target_cfa = target->cfa;

    return (char *)target_cfa - (char *)current->cfa + current->args_size;
}

/* @implements 0x166860 us _Unwind_RaiseException_Phase2
   WHAT IT DOES: second phase of a throw: unwinds again, this time running the cleanups, until
   the frame the search phase chose is reached.
   HOW: for each frame gets its state; the frame is the handler frame when its return address is
   the one phase 1 saved in private_2; a failure is 2; a personality routine is called with the
   cleanup flag (and the handler flag on the handler frame): 7 stops the walk (install), 8
   goes on, anything else is 2; walking past the handler frame aborts.
   WAITS: no
   entry: a0 = exception, a1 = context; exit: 7 (install the context) or an error code */
int _Unwind_RaiseException_Phase2(struct _Unwind_Exception *exc, struct _Unwind_Context *context)
{
    int code;

    while (1) {
        _Unwind_FrameState fs;
        int match_handler;

        code = uw_frame_state_for(context, &fs);

        match_handler = ((_Unwind_Ptr)context->ra == exc->private_2 ? 4 : 0);

        if (code != 0)
            return 2;

        if (fs.personality) {
            code = (*(_Unwind_Personality_Fn)fs.personality)(1, 2 | match_handler,
                                                             exc->exception_class, exc, context);
            if (code == 7)
                break;
            if (code != 8)
                return 2;
        }

        if (match_handler)
            abort();

        uw_update_context(context, &fs);
    }

    return code;
}

/* @implements 0x166934 us _Unwind_RaiseException
   WHAT IT DOES: throws an exception: searches the stack for a handler, then unwinds to it.
   HOW: describes its own frame (saving every register first), then phase 1 walks a copy of that
   context calling each personality routine with the search flag until one reports a handler (6);
   the end of the stack is 5, other failures 3; private_1 = 0 and private_2 = the handler's
   return address are stored; phase 2 then unwinds and the context is installed.
   WAITS: no
   entry: a0 = exception; exit: does not return on success; else an error code */
int _Unwind_RaiseException(struct _Unwind_Exception *exc)
{
    struct _Unwind_Context this_context, cur_context;
    int code;

    __builtin_unwind_init();
    uw_init_context_1(&this_context, __builtin_dwarf_cfa(), __builtin_return_address(0));
    cur_context = this_context;

    while (1) {
        _Unwind_FrameState fs;

        code = uw_frame_state_for(&cur_context, &fs);

        if (code == 5)
            return 5;

        if (code != 0)
            return 3;

        if (fs.personality) {
            code = (*(_Unwind_Personality_Fn)fs.personality)(1, 1, exc->exception_class, exc,
                                                             &cur_context);
            if (code == 6)
                break;
            else if (code != 8)
                return 3;
        }

        uw_update_context(&cur_context, &fs);
    }

    exc->private_1 = 0;
    exc->private_2 = (_Unwind_Ptr)cur_context.ra;

    cur_context = this_context;
    code = _Unwind_RaiseException_Phase2(exc, &cur_context);
    if (code != 7)
        return code;

    {
        long offset = uw_install_context_1(&this_context, &cur_context);
        void *handler = __builtin_frob_return_addr(cur_context.ra);
        __builtin_eh_return(offset, handler);
    }
}

/* @implements 0x166b54 us _Unwind_ForcedUnwind_Phase2
   WHAT IT DOES: unwinds frame by frame for a forced unwind (a thread exit, a longjmp past
   frames), asking the caller's stop function about each frame before running its cleanups.
   HOW: the stop function and its argument are in private_1 and private_2; each frame's state
   is found (end of stack is allowed), the stop function is called with the force and cleanup
   flags (plus 16 at the end of the stack) and must return 0; the personality routine is then
   called with the force and cleanup flags: 7 stops the walk, 8 goes on, anything else is 2.
   WAITS: no
   entry: a0 = exception, a1 = context; exit: 7 or an error code */
int _Unwind_ForcedUnwind_Phase2(struct _Unwind_Exception *exc, struct _Unwind_Context *context)
{
    _Unwind_Stop_Fn stop = (_Unwind_Stop_Fn)(_Unwind_Ptr)exc->private_1;
    void *stop_argument = (void *)(_Unwind_Ptr)exc->private_2;
    int code, stop_code;

    while (1) {
        _Unwind_FrameState fs;
        int action;

        code = uw_frame_state_for(context, &fs);
        if (code != 0 && code != 5)
            return 2;

        action = 10;
        if (code == 5)
            action |= 16;
        stop_code = (*stop)(1, action, exc->exception_class, exc, context, stop_argument);
        if (stop_code != 0)
            return 2;

        if (code == 5)
            break;

        if (fs.personality) {
            code = (*(_Unwind_Personality_Fn)fs.personality)(1, 10, exc->exception_class, exc,
                                                             context);
            if (code == 7)
                break;
            if (code != 8)
                return 2;
        }

        uw_update_context(context, &fs);
    }

    return code;
}

/* @implements 0x166c7c us _Unwind_ForcedUnwind
   WHAT IT DOES: unwinds the stack by force, calling a stop function at every frame.
   HOW: describes its own frame, remembers the stop function and its argument in the
   exception, runs the forced phase 2 and, when it asks for it, installs the context it found.
   WAITS: no
   entry: a0 = exception, a1 = stop function, a2 = its argument; exit: an error code */
int _Unwind_ForcedUnwind(struct _Unwind_Exception *exc, _Unwind_Stop_Fn stop, void *stop_argument)
{
    struct _Unwind_Context this_context, cur_context;
    int code;

    __builtin_unwind_init();
    uw_init_context_1(&this_context, __builtin_dwarf_cfa(), __builtin_return_address(0));
    cur_context = this_context;

    exc->private_1 = (_Unwind_Ptr)stop;
    exc->private_2 = (_Unwind_Ptr)stop_argument;

    code = _Unwind_ForcedUnwind_Phase2(exc, &cur_context);
    if (code != 7)
        return code;

    {
        long offset = uw_install_context_1(&this_context, &cur_context);
        void *handler = __builtin_frob_return_addr(cur_context.ra);
        __builtin_eh_return(offset, handler);
    }
}

/* @implements 0x166df8 us _Unwind_Resume
   WHAT IT DOES: continues an exception's unwinding after a cleanup landing pad has run.
   HOW: describes its own frame, then runs phase 2 of the throw (private_1 == 0) or the forced
   phase 2, and installs the context found; anything but 7 aborts.
   WAITS: no
   entry: a0 = exception; exit: does not return */
void _Unwind_Resume(struct _Unwind_Exception *exc)
{
    struct _Unwind_Context this_context, cur_context;
    int code;

    __builtin_unwind_init();
    uw_init_context_1(&this_context, __builtin_dwarf_cfa(), __builtin_return_address(0));
    cur_context = this_context;

    if (exc->private_1 == 0)
        code = _Unwind_RaiseException_Phase2(exc, &cur_context);
    else
        code = _Unwind_ForcedUnwind_Phase2(exc, &cur_context);

    if (code != 7)
        abort();

    {
        long offset = uw_install_context_1(&this_context, &cur_context);
        void *handler = __builtin_frob_return_addr(cur_context.ra);
        __builtin_eh_return(offset, handler);
    }
}

/* @implements 0x166f7c us _Unwind_Resume_or_Rethrow
   WHAT IT DOES: continues unwinding for a rethrown exception: a fresh throw when it was not a
   forced unwind, else the forced unwind continues.
   HOW: private_1 == 0 gives _Unwind_RaiseException; otherwise like _Unwind_Resume with the
   forced phase 2.
   WAITS: no
   entry: a0 = exception; exit: an error code, or does not return */
int _Unwind_Resume_or_Rethrow(struct _Unwind_Exception *exc)
{
    struct _Unwind_Context this_context, cur_context;
    int code;

    __builtin_unwind_init();
    if (exc->private_1 == 0)
        return _Unwind_RaiseException(exc);

    uw_init_context_1(&this_context, __builtin_dwarf_cfa(), __builtin_return_address(0));
    cur_context = this_context;

    code = _Unwind_ForcedUnwind_Phase2(exc, &cur_context);
    if (code != 7)
        abort();

    {
        long offset = uw_install_context_1(&this_context, &cur_context);
        void *handler = __builtin_frob_return_addr(cur_context.ra);
        __builtin_eh_return(offset, handler);
    }
}

/* @implements 0x1670f4 us _Unwind_DeleteException
   WHAT IT DOES: releases an exception object through its own cleanup function.
   HOW: calls exception_cleanup (when set) with reason 1 (foreign exception caught).
   WAITS: no
   entry: a0 = exception; exit: none */
void _Unwind_DeleteException(struct _Unwind_Exception *exc)
{
    if (exc->exception_cleanup)
        (*exc->exception_cleanup)(1, exc);
}

/* @implements 0x167128 us _Unwind_Backtrace
   WHAT IT DOES: walks the stack from the caller outwards, calling a function for each frame.
   HOW: describes its own frame, then for each frame gets the state (end of stack is allowed),
   calls the trace function (it must return 0, else 3) and moves one frame up.
   WAITS: no
   entry: a0 = trace function, a1 = its argument; exit: 5 at the end of the stack, or 3 */
int _Unwind_Backtrace(_Unwind_Trace_Fn trace, void *trace_argument)
{
    struct _Unwind_Context context;
    int code;

    __builtin_unwind_init();
    uw_init_context_1(&context, __builtin_dwarf_cfa(), __builtin_return_address(0));

    while (1) {
        _Unwind_FrameState fs;

        code = uw_frame_state_for(&context, &fs);
        if (code != 0 && code != 5)
            return 3;

        if ((*trace)(&context, trace_argument) != 0)
            return 3;

        if (code == 5)
            break;

        uw_update_context(&context, &fs);
    }

    return code;
}
