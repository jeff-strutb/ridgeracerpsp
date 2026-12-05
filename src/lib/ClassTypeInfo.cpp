/* The run time type information classes of the C++ support library (libsupc++ 3.3's
   class_type_info.cc, si_class_type_info.cc, vmi_class_type_info.cc and dyncast.cc; retail
   0x1538dc to 0x154598, 0x153718 to 0x153868 belong to other objects). The compiler emits
   one of these objects for every class: a plain class (__class_type_info), a class with one
   non virtual base (__si_class_type_info) or with several or virtual bases
   (__vmi_class_type_info). Their virtual functions answer the questions of exception
   catching (can this type be converted to that one: __do_catch, __do_upcast) and of
   dynamic_cast (__do_dyncast, __do_find_public_src, __dynamic_cast).

   The classes are declared here as the library's cxxabi.h declares them: the vtable slot
   order (type_info's slots, then __do_upcast with a result, __do_dyncast and
   __do_find_public_src) is what retail's vtables at 0x1b7148, 0x1b7178 and 0x1b71a8 hold. */

typedef int ptrdiff_t;
typedef unsigned int size_t;

namespace __cxxabiv1 {
class __class_type_info;
}

namespace std {
class type_info {
public:
    virtual ~type_info();
    virtual bool __is_pointer_p() const;
    virtual bool __is_function_p() const;
    virtual bool __do_catch(const type_info *__thr_type, void **__thr_obj, unsigned __outer) const;
    virtual bool __do_upcast(const __cxxabiv1::__class_type_info *__target, void **__obj_ptr) const;
    const char *__name;
    bool operator==(const type_info &__arg) const
    {
        return __name == __arg.__name;
    }
};
} // namespace std

namespace __cxxabiv1 {

struct __base_class_type_info {
    const __class_type_info *__base_type;
    long __offset_flags;

    enum __offset_flags_masks {
        __virtual_mask = 0x1,
        __public_mask = 0x2,
        __hwm_bit = 2,
        __offset_shift = 8
    };

    bool __is_virtual_p() const
    {
        return __offset_flags & __virtual_mask;
    }
    bool __is_public_p() const
    {
        return __offset_flags & __public_mask;
    }
    ptrdiff_t __offset() const
    {
        return static_cast<ptrdiff_t>(__offset_flags) >> __offset_shift;
    }
};

class __class_type_info : public std::type_info {
public:
    virtual ~__class_type_info();

    enum __sub_kind {
        __unknown = 0,
        __not_contained,
        __contained_ambig,
        __contained_virtual_mask = __base_class_type_info::__virtual_mask,
        __contained_public_mask = __base_class_type_info::__public_mask,
        __contained_mask = 1 << __base_class_type_info::__hwm_bit,
        __contained_private = __contained_mask,
        __contained_public = __contained_mask | __contained_public_mask
    };

    struct __upcast_result;
    struct __dyncast_result;

    virtual bool __do_upcast(const __class_type_info *__dst, void **__obj_ptr) const;
    virtual bool __do_catch(const type_info *__thr_type, void **__thr_obj, unsigned __outer) const;
    virtual bool __do_upcast(const __class_type_info *__dst, const void *__obj, __upcast_result &__result) const;
    virtual bool __do_dyncast(ptrdiff_t __src2dst, __sub_kind __access_path, const __class_type_info *__dst_type,
                              const void *__obj_ptr, const __class_type_info *__src_type, const void *__src_ptr,
                              __dyncast_result &__result) const;
    virtual __sub_kind __do_find_public_src(ptrdiff_t __src2dst, const void *__obj_ptr,
                                            const __class_type_info *__src_type, const void *__src_ptr) const;
    inline __sub_kind __find_public_src(ptrdiff_t __src2dst, const void *__obj_ptr,
                                        const __class_type_info *__src_type, const void *__src_ptr) const;
};

/* Where __do_upcast found the target: the pointer, how it is reached, the hints about the
   source hierarchy, and the base class in which it was found (nonvirtual_base_type for a
   non virtual one). */
struct __class_type_info::__upcast_result {
    const void *dst_ptr;
    __sub_kind part2dst;
    int src_details;
    const __class_type_info *base_type;

    __upcast_result(int d) : dst_ptr(0), part2dst(__unknown), src_details(d), base_type(0)
    {
    }
};

struct __class_type_info::__dyncast_result {
    const void *dst_ptr;
    __sub_kind whole2dst;
    __sub_kind whole2src;
    __sub_kind dst2src;
    int whole_details;

    __dyncast_result(int details_ = 0x10)
        : dst_ptr(0), whole2dst(__unknown), whole2src(__unknown), dst2src(__unknown), whole_details(details_)
    {
    }
};

class __si_class_type_info : public __class_type_info {
public:
    const __class_type_info *__base_type;
    virtual ~__si_class_type_info();
    virtual bool __do_upcast(const __class_type_info *__dst, const void *__obj, __upcast_result &__result) const;
    virtual bool __do_dyncast(ptrdiff_t __src2dst, __sub_kind __access_path, const __class_type_info *__dst_type,
                              const void *__obj_ptr, const __class_type_info *__src_type, const void *__src_ptr,
                              __dyncast_result &__result) const;
    virtual __sub_kind __do_find_public_src(ptrdiff_t __src2dst, const void *__obj_ptr,
                                            const __class_type_info *__src_type, const void *__src_ptr) const;
};

class __vmi_class_type_info : public __class_type_info {
public:
    unsigned int __flags;
    unsigned int __base_count;
    __base_class_type_info __base_info[1];

    enum __flags_masks {
        __non_diamond_repeat_mask = 0x1,
        __diamond_shaped_mask = 0x2,
        __flags_unknown_mask = 0x10
    };

    virtual ~__vmi_class_type_info();
    virtual bool __do_upcast(const __class_type_info *__dst, const void *__obj, __upcast_result &__result) const;
    virtual bool __do_dyncast(ptrdiff_t __src2dst, __sub_kind __access_path, const __class_type_info *__dst_type,
                              const void *__obj_ptr, const __class_type_info *__src_type, const void *__src_ptr,
                              __dyncast_result &__result) const;
    virtual __sub_kind __do_find_public_src(ptrdiff_t __src2dst, const void *__obj_ptr,
                                            const __class_type_info *__src_type, const void *__src_ptr) const;
};

/* The pointer value standing for "found in a non virtual base" in a result's base_type. */
static const __class_type_info *const nonvirtual_base_type = static_cast<const __class_type_info *>(0) + 1;

template <typename T>
inline const T *adjust_pointer(const void *base, ptrdiff_t offset)
{
    return reinterpret_cast<const T *>(reinterpret_cast<const char *>(base) + offset);
}

inline bool contained_p(__class_type_info::__sub_kind access_path)
{
    return access_path >= __class_type_info::__contained_mask;
}
inline bool contained_public_p(__class_type_info::__sub_kind access_path)
{
    return ((access_path & __class_type_info::__contained_public) == __class_type_info::__contained_public);
}
inline bool contained_virtual_p(__class_type_info::__sub_kind access_path)
{
    return (access_path & __class_type_info::__contained_virtual_mask) != 0;
}
inline bool contained_nonvirtual_p(__class_type_info::__sub_kind access_path)
{
    return ((access_path & (__class_type_info::__contained_mask | __class_type_info::__contained_virtual_mask)) ==
            __class_type_info::__contained_mask);
}

/* Where SRC_PTR is within the object at OBJ_PTR of this (the destination) type: from SRC2DST
   when it is known (>= 0 the offset, -2 not a base), else by asking the type. */
inline __class_type_info::__sub_kind __class_type_info::__find_public_src(ptrdiff_t __src2dst, const void *__obj_ptr,
                                                                          const __class_type_info *__src_type,
                                                                          const void *__src_ptr) const
{
    if (__src2dst >= 0)
        return adjust_pointer<void>(__obj_ptr, __src2dst) == __src_ptr ? __contained_public : __not_contained;
    if (__src2dst == -2)
        return __not_contained;
    return __do_find_public_src(__src2dst, __obj_ptr, __src_type, __src_ptr);
}

/* @implements 0x1538dc us _ZNK10__cxxabiv117__class_type_info10__do_catchEPKSt9type_infoPPvj
   WHAT IT DOES: Whether an exception object of the thrown type can be caught by a handler of
   this type: the same type, or (when the thrown type is a plain class or a pointer to one:
   outer under 4) the thrown type converts to this one.
   HOW: compares the names, then asks the thrown type's own __do_upcast.
   WAITS: no
   entry: this, the thrown type, the thrown object pointer (adjusted on success), the
   pointer nesting depth; exit: true when catchable */
bool __class_type_info::__do_catch(const type_info *__thr_type, void **__thr_obj, unsigned __outer) const
{
    if (*this == *__thr_type)
        return true;
    if (__outer >= 4)
        return false;
    return __thr_type->__do_upcast(this, __thr_obj);
}

/* @implements 0x153934 us _ZNK10__cxxabiv117__class_type_info11__do_upcastEPKS0_PPv
   WHAT IT DOES: Converts the object pointer to this type's base of the destination type, when
   that is a unique public base (or the type itself); returns whether it did, and then
   replaces *obj_ptr.
   HOW: runs the three argument __do_upcast with a fresh result (source hierarchy hints
   unknown) and tests that the path found is public.
   WAITS: no
   entry: this, the destination type, the object pointer; exit: true on success */
bool __class_type_info::__do_upcast(const __class_type_info *__dst, void **__obj_ptr) const
{
    __upcast_result __result(__vmi_class_type_info::__flags_unknown_mask);

    __do_upcast(__dst, *__obj_ptr, __result);
    if (contained_public_p(__result.part2dst)) {
        *__obj_ptr = const_cast<void *>(__result.dst_ptr);
        return true;
    }
    return false;
}

/* @implements 0x1539a0 us _ZNK10__cxxabiv117__class_type_info20__do_find_public_srcEiPKvPKS0_S2_
   WHAT IT DOES: Where a source object is within an object of this plain class: contained
   publicly when its address is this very object's, else not contained.
   HOW: compares the two pointers.
   WAITS: no
   entry: this, src2dst (unused), the object pointer, the source type (unused), the source pointer;
   exit: contained_public (6) or not_contained (1) */
__class_type_info::__sub_kind __class_type_info::__do_find_public_src(ptrdiff_t, const void *__obj_ptr,
                                                                      const __class_type_info *,
                                                                      const void *__src_ptr) const
{
    if (__src_ptr == __obj_ptr)
        return __contained_public;
    return __not_contained;
}

/* @implements 0x1539bc us _ZNK10__cxxabiv120__si_class_type_info20__do_find_public_srcEiPKvPKNS_17__class_type_infoES2_
   WHAT IT DOES: The same question for a class with one base: this very object when the pointers
   and types match, else wherever the base finds it.
   HOW: compares pointer and name, then asks the base type.
   WAITS: no
   entry: this, src2dst, the object pointer, the source type, the source pointer;
   exit: the sub kind found */
__class_type_info::__sub_kind __si_class_type_info::__do_find_public_src(ptrdiff_t __src2dst, const void *__obj_ptr,
                                                                         const __class_type_info *__src_type,
                                                                         const void *__src_ptr) const
{
    if (__src_ptr == __obj_ptr && *this == *__src_type)
        return __contained_public;
    return __base_type->__do_find_public_src(__src2dst, __obj_ptr, __src_type, __src_ptr);
}

/* The base of the object at ADDR that is at OFFSET: for a virtual base OFFSET is where in the
   vtable the real offset is kept. */
static inline const void *convert_to_base(const void *addr, bool is_virtual, ptrdiff_t offset)
{
    if (is_virtual) {
        const void *vtable = *static_cast<const void *const *>(addr);

        offset = *adjust_pointer<ptrdiff_t>(vtable, offset);
    }
    return adjust_pointer<void>(addr, offset);
}

/* @implements 0x153a0c us _ZNK10__cxxabiv121__vmi_class_type_info20__do_find_public_srcEiPKvPKNS_17__class_type_infoES2_
   WHAT IT DOES: The same question for a class with several bases: this very object when the
   pointers and types match, else the first public base that contains it.
   HOW: walks the bases last to first, skipping non public ones (and virtual ones when src2dst
   is -3), converts the pointer to the base and asks it; a hit keeps the virtual flag.
   WAITS: no
   entry: this, src2dst, the object pointer, the source type, the source pointer;
   exit: the sub kind found, or not_contained */
__class_type_info::__sub_kind __vmi_class_type_info::__do_find_public_src(ptrdiff_t __src2dst, const void *__obj_ptr,
                                                                          const __class_type_info *__src_type,
                                                                          const void *__src_ptr) const
{
    if (__obj_ptr == __src_ptr && *this == *__src_type)
        return __contained_public;
    for (size_t i = __base_count; i--;) {
        if (!__base_info[i].__is_public_p())
            continue;
        const void *base = __obj_ptr;
        ptrdiff_t offset = __base_info[i].__offset();
        bool is_virtual = __base_info[i].__is_virtual_p();

        if (is_virtual) {
            if (__src2dst == -3)
                continue;
        }
        base = convert_to_base(base, is_virtual, offset);

        __sub_kind base_kind = __base_info[i].__base_type->__do_find_public_src(__src2dst, base, __src_type, __src_ptr);

        if (contained_p(base_kind)) {
            if (is_virtual)
                base_kind = __sub_kind(base_kind | __contained_virtual_mask);
            return base_kind;
        }
    }
    return __not_contained;
}

/* @implements 0x153b50 us _ZNK10__cxxabiv117__class_type_info12__do_dyncastEiNS0_10__sub_kindEPKS0_PKvS3_S5_RNS0_16__dyncast_resultE
   WHAT IT DOES: The dynamic cast search at a plain class: when this is the source object the
   cast started from, records how it is reached from the whole object; when this is the
   destination type, records the pointer and its access path and that the source is not
   contained in it.
   HOW: compares pointer and name for the source, then name for the destination.
   WAITS: no
   entry: this, src2dst (unused), the access path, the destination type, the object pointer, the
   source type, the source pointer, the result; exit: false (never ambiguous) */
bool __class_type_info::__do_dyncast(ptrdiff_t, __sub_kind __access_path, const __class_type_info *__dst_type,
                                     const void *__obj_ptr, const __class_type_info *__src_type,
                                     const void *__src_ptr, __dyncast_result &__result) const
{
    if (__obj_ptr == __src_ptr && *this == *__src_type) {
        __result.whole2src = __access_path;
        return false;
    }
    if (*this == *__dst_type) {
        __result.dst_ptr = __obj_ptr;
        __result.whole2dst = __access_path;
        __result.dst2src = __not_contained;
        return false;
    }
    return false;
}

/* @implements 0x153b90 us _ZNK10__cxxabiv120__si_class_type_info12__do_dyncastEiNS_17__class_type_info10__sub_kindEPKS1_PKvS4_S6_RNS1_16__dyncast_resultE
   WHAT IT DOES: The dynamic cast search at a class with one base: when this is the destination
   type, records the pointer, the access path and (from src2dst) whether the source is inside
   it; when it is the source object, records its path; otherwise searches the base.
   HOW: compares names and pointers, then calls the base's __do_dyncast.
   WAITS: no
   entry: this, src2dst, the access path, the destination type, the object pointer, the source
   type, the source pointer, the result; exit: whether the search is ambiguous */
bool __si_class_type_info::__do_dyncast(ptrdiff_t __src2dst, __sub_kind __access_path,
                                        const __class_type_info *__dst_type, const void *__obj_ptr,
                                        const __class_type_info *__src_type, const void *__src_ptr,
                                        __dyncast_result &__result) const
{
    if (*this == *__dst_type) {
        __result.dst_ptr = __obj_ptr;
        __result.whole2dst = __access_path;
        if (__src2dst >= 0)
            __result.dst2src = adjust_pointer<void>(__obj_ptr, __src2dst) == __src_ptr ? __contained_public : __not_contained;
        else if (__src2dst == -2)
            __result.dst2src = __not_contained;
        return false;
    }
    if (__obj_ptr == __src_ptr && *this == *__src_type) {
        __result.whole2src = __access_path;
        return false;
    }
    return __base_type->__do_dyncast(__src2dst, __access_path, __dst_type, __obj_ptr, __src_type, __src_ptr, __result);
}

/* @draft 0x153c30 us _ZNK10__cxxabiv121__vmi_class_type_info12__do_dyncastEiNS_17__class_type_info10__sub_kindEPKS1_PKvS4_S6_RNS1_16__dyncast_resultE
   WHAT IT DOES: The dynamic cast search at a class with several bases: records the source
   object's path or the destination type's pointer and path when this type is one of them;
   otherwise searches every base (last to first), merging what they find, and decides between
   several destination subobjects by whether the source lies inside each.
   HOW: each base gets its own result; a destination found with the source public inside it
   (or found ambiguous) ends the search at once; two different destinations are told apart by
   asking each destination subobject whether it holds the source (__find_public_src), and
   both holding it makes the cast ambiguous.
   WAITS: no
   DRAFT: structure and data flow as retail (the same stores, loads and calls in the same order),
   but retail evaluates "(result.dst_ptr && (result2.dst_ptr || result2_ambig)) || (result2.dst_ptr
   && result_ambig)" as flags (sltu/or/and) with one branch per clause, where this source
   short circuits every term (4 bytes longer). Locals, "!= 0" on every term and regrouping
   were tried in a scratch file: only a clause of two plain comparisons ever becomes flags.
   entry: this, src2dst, the access path, the destination type, the object pointer, the source
   type, the source pointer, the result; exit: whether the search is ambiguous */
bool __vmi_class_type_info::__do_dyncast(ptrdiff_t __src2dst, __sub_kind __access_path,
                                         const __class_type_info *__dst_type, const void *__obj_ptr,
                                         const __class_type_info *__src_type, const void *__src_ptr,
                                         __dyncast_result &__result) const
{
    if (__result.whole_details & __flags_unknown_mask)
        __result.whole_details = __flags;

    if (__obj_ptr == __src_ptr && *this == *__src_type) {
        __result.whole2src = __access_path;
        return false;
    }
    if (*this == *__dst_type) {
        __result.dst_ptr = __obj_ptr;
        __result.whole2dst = __access_path;
        if (__src2dst >= 0)
            __result.dst2src = adjust_pointer<void>(__obj_ptr, __src2dst) == __src_ptr ? __contained_public : __not_contained;
        else if (__src2dst == -2)
            __result.dst2src = __not_contained;
        return false;
    }

    bool result_ambig = false;

    for (size_t i = __base_count; i--;) {
        __dyncast_result result2(__result.whole_details);
        const void *base = __obj_ptr;
        __sub_kind base_access = __access_path;
        ptrdiff_t offset = __base_info[i].__offset();
        bool is_virtual = __base_info[i].__is_virtual_p();

        if (is_virtual)
            base_access = __sub_kind(base_access | __contained_virtual_mask);
        base = convert_to_base(base, is_virtual, offset);

        if (!__base_info[i].__is_public_p()) {
            if (__src2dst == -2 && !(__result.whole_details & (__non_diamond_repeat_mask | __diamond_shaped_mask)))
                continue;
            base_access = __sub_kind(base_access & ~__contained_public_mask);
        }

        bool result2_ambig = __base_info[i].__base_type->__do_dyncast(__src2dst, base_access, __dst_type, base,
                                                                      __src_type, __src_ptr, result2);

        __result.whole2src = __sub_kind(__result.whole2src | result2.whole2src);

        if (result2.dst2src == __contained_public || result2.dst2src == __contained_ambig) {
            __result.dst_ptr = result2.dst_ptr;
            __result.whole2dst = result2.whole2dst;
            __result.dst2src = result2.dst2src;
            return result2_ambig;
        }

        if (!result_ambig && !__result.dst_ptr) {
            __result.dst_ptr = result2.dst_ptr;
            __result.whole2dst = result2.whole2dst;
            result_ambig = result2_ambig;
            if (__result.dst_ptr && __result.whole2src != __unknown && !(__flags & __non_diamond_repeat_mask))
                return result_ambig;
        } else if (__result.dst_ptr && __result.dst_ptr == result2.dst_ptr) {
            __result.whole2dst = __sub_kind(__result.whole2dst | result2.whole2dst);
        } else if ((__result.dst_ptr && (result2.dst_ptr || result2_ambig)) || (result2.dst_ptr && result_ambig)) {
            __sub_kind new_sub_kind = result2.dst2src;
            __sub_kind old_sub_kind = __result.dst2src;

            if (contained_p(__result.whole2src) &&
                (!contained_virtual_p(__result.whole2src) || !(__result.whole_details & __diamond_shaped_mask))) {
                if (old_sub_kind == __unknown)
                    old_sub_kind = __not_contained;
                if (new_sub_kind == __unknown)
                    new_sub_kind = __not_contained;
            } else {
                if (old_sub_kind >= __not_contained)
                    ;
                else if (contained_p(new_sub_kind) &&
                         (!contained_virtual_p(new_sub_kind) || !(__flags & __diamond_shaped_mask)))
                    old_sub_kind = __not_contained;
                else
                    old_sub_kind = __dst_type->__find_public_src(__src2dst, __result.dst_ptr, __src_type, __src_ptr);

                if (new_sub_kind >= __not_contained)
                    ;
                else if (contained_p(old_sub_kind) &&
                         (!contained_virtual_p(old_sub_kind) || !(__flags & __diamond_shaped_mask)))
                    new_sub_kind = __not_contained;
                else
                    new_sub_kind = __dst_type->__find_public_src(__src2dst, result2.dst_ptr, __src_type, __src_ptr);
            }

            if (contained_p(__sub_kind(new_sub_kind ^ old_sub_kind))) {
                if (contained_p(new_sub_kind)) {
                    __result.dst_ptr = result2.dst_ptr;
                    __result.whole2dst = result2.whole2dst;
                    result_ambig = false;
                    old_sub_kind = new_sub_kind;
                }
                __result.dst2src = old_sub_kind;
                if (contained_public_p(old_sub_kind))
                    return false;
                else if (!contained_virtual_p(old_sub_kind))
                    return false;
            } else if (contained_p(__sub_kind(new_sub_kind & old_sub_kind))) {
                __result.dst2src = __contained_ambig;
                return true;
            } else {
                __result.dst2src = __not_contained;
                result_ambig = true;
                __result.dst_ptr = 0;
            }
        }

        if (__result.whole2src == __contained_private)
            return result_ambig;
    }
    return result_ambig;
}

/* @implements 0x15411c us _ZNK10__cxxabiv117__class_type_info11__do_upcastEPKS0_PKvRNS0_15__upcast_resultE
   WHAT IT DOES: The upcast search at a plain class: when this is the destination type, records the
   object pointer, a public path and that it was found in a non virtual base.
   HOW: compares the names.
   WAITS: no
   entry: this, the destination type, the object pointer, the result; exit: whether found */
bool __class_type_info::__do_upcast(const __class_type_info *__dst, const void *__obj_ptr,
                                    __upcast_result &__result) const
{
    if (*this == *__dst) {
        __result.dst_ptr = __obj_ptr;
        __result.base_type = nonvirtual_base_type;
        __result.part2dst = __contained_public;
        return true;
    }
    return false;
}

/* @implements 0x15414c us _ZNK10__cxxabiv120__si_class_type_info11__do_upcastEPKNS_17__class_type_infoEPKvRNS1_15__upcast_resultE
   WHAT IT DOES: The upcast search at a class with one base: this type, else its base.
   HOW: the plain class search, then the base's __do_upcast.
   WAITS: no
   entry: this, the destination type, the object pointer, the result; exit: whether found */
bool __si_class_type_info::__do_upcast(const __class_type_info *__dst, const void *__obj_ptr,
                                       __upcast_result &__result) const
{
    if (__class_type_info::__do_upcast(__dst, __obj_ptr, __result))
        return true;
    return __base_type->__do_upcast(__dst, __obj_ptr, __result);
}

/* @implements 0x1541cc us _ZNK10__cxxabiv121__vmi_class_type_info11__do_upcastEPKNS_17__class_type_infoEPKvRNS1_15__upcast_resultE
   WHAT IT DOES: The upcast search at a class with several bases: this type, else every base in
   turn (last to first), keeping the first path found and noting when a second, different one
   makes the conversion ambiguous.
   HOW: the plain class search first; then for each base (private ones only matter when the
   hierarchy can repeat a base) the object pointer is converted to the base and the base's
   __do_upcast run into a fresh result; a hit in a virtual base records that base; hits are
   merged by path rank, with a different address giving an ambiguous result.
   WAITS: no
   entry: this, the destination type, the object pointer, the result; exit: whether found */
bool __vmi_class_type_info::__do_upcast(const __class_type_info *__dst, const void *__obj_ptr,
                                        __upcast_result &__result) const
{
    if (__class_type_info::__do_upcast(__dst, __obj_ptr, __result))
        return true;

    int src_details = __result.src_details;

    if (src_details & __flags_unknown_mask)
        src_details = __flags;

    for (size_t i = __base_count; i--;) {
        __upcast_result result2(src_details);
        const void *base = __obj_ptr;
        ptrdiff_t offset = __base_info[i].__offset();
        bool is_virtual = __base_info[i].__is_virtual_p();
        bool is_public = __base_info[i].__is_public_p();

        if (!is_public && !(src_details & __non_diamond_repeat_mask))
            continue;

        if (base)
            base = convert_to_base(base, is_virtual, offset);

        if (__base_info[i].__base_type->__do_upcast(__dst, base, result2)) {
            if (result2.base_type == nonvirtual_base_type && is_virtual)
                result2.base_type = __base_info[i].__base_type;
            if (contained_p(result2.part2dst) && !is_public)
                result2.part2dst = __sub_kind(result2.part2dst & ~__contained_public_mask);

            if (!__result.base_type) {
                __result = result2;
                if (!contained_p(__result.part2dst))
                    return true;

                if (__result.part2dst & __contained_public_mask) {
                    if (!(__flags & __non_diamond_repeat_mask))
                        return true;
                } else {
                    if (!contained_virtual_p(__result.part2dst))
                        return true;
                    if (!(__flags & __diamond_shaped_mask))
                        return true;
                }
            } else if (__result.dst_ptr != result2.dst_ptr) {
                __result.dst_ptr = 0;
                __result.part2dst = __contained_ambig;
                return true;
            } else if (__result.dst_ptr) {
                __result.part2dst = __sub_kind(__result.part2dst | result2.part2dst);
            } else {
                if (result2.base_type == nonvirtual_base_type || __result.base_type == nonvirtual_base_type ||
                    !(*result2.base_type == *__result.base_type)) {
                    __result.part2dst = __contained_ambig;
                    return true;
                }
                __result.part2dst = __sub_kind(__result.part2dst | result2.part2dst);
            }
        }
    }
    return __result.part2dst != __unknown;
}

/* The vtable's prefix as the compiler lays it out: the offset to the whole object and the whole
   object's type come just before the first virtual function slot. */
struct vtable_prefix {
    ptrdiff_t whole_object;
    const __class_type_info *whole_type;
    const void *origin;
};

/* @implements 0x154448 us __dynamic_cast
   WHAT IT DOES: The run time part of dynamic_cast: converts the pointer to an object of the
   source type to a pointer to the destination type, or returns null when that is not a valid
   down, cross or up cast.
   HOW: finds the whole object and its real type from the vtable prefix, has the whole type
   search its bases for the destination and the source (__do_dyncast), then judges the result:
   the source a public base of the destination (a down cast), both public bases of the whole
   (a cross cast), or the source a plain non public base (refused).
   WAITS: no
   entry: the source pointer, the source type, the destination type, src2dst (how the source
   lies in the destination: >= 0 offset, -1 unknown, -2 not a base, -3 virtual base);
   exit: the destination pointer or null */
extern "C" void *__dynamic_cast(const void *__src_ptr, const __class_type_info *__src_type,
                                const __class_type_info *__dst_type, ptrdiff_t __src2dst)
{
    const void *vtable = *static_cast<const void *const *>(__src_ptr);
    const vtable_prefix *prefix = adjust_pointer<vtable_prefix>(vtable, -ptrdiff_t(8));
    const void *whole_ptr = adjust_pointer<void>(__src_ptr, prefix->whole_object);
    const __class_type_info *whole_type = prefix->whole_type;
    __class_type_info::__dyncast_result result;

    whole_type->__do_dyncast(__src2dst, __class_type_info::__contained_public, __dst_type, whole_ptr, __src_type,
                             __src_ptr, result);
    if (!result.dst_ptr)
        return 0;
    if (contained_public_p(result.dst2src))
        return const_cast<void *>(result.dst_ptr);
    if (contained_public_p(__class_type_info::__sub_kind(result.whole2src & result.whole2dst)))
        return const_cast<void *>(result.dst_ptr);
    if (contained_nonvirtual_p(result.whole2src))
        return 0;
    if (result.dst2src == __class_type_info::__unknown)
        result.dst2src = __dst_type->__find_public_src(__src2dst, result.dst_ptr, __src_type, __src_ptr);
    if (contained_public_p(result.dst2src))
        return const_cast<void *>(result.dst_ptr);
    return 0;
}

} // namespace __cxxabiv1
