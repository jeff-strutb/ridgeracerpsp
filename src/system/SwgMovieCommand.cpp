/* The swg movie command classes (part of the object file retail 0x15af2c to 0x15d99c).
   A movie command is a queued call of one member function of the movie controller with its
   arguments stored by value: MovieCommand0 has none, MovieCommand1<T> one, MovieCommand2<float,float>
   two. Executing a command calls the stored pointer-to-member on the target object, passing the
   stored arguments by reference. The dtors only set the base vtable; the deleting dtors then free. */

namespace swg {

struct Cxform {
    float m[8];
};
struct Matrix {
    float m[16];
};

struct MovieController {
    void Dummy();
};

struct MovieCommandBase {
    int m4;
    char m8;
    virtual ~MovieCommandBase() {}
    virtual void Execute(MovieController *target) = 0;
};

struct MovieCommand0 : MovieCommandBase {
    void (MovieController::*fn)();
    void Execute(MovieController *target);
};

template <class T>
struct MovieCommand1 : MovieCommandBase {
    T arg;
    void (MovieController::*fn)(const T &);
    void Execute(MovieController *target);
};

template <class A, class B>
struct MovieCommand2 : MovieCommandBase {
    A a;
    B b;
    void (MovieController::*fn)(const A &, const B &);
    void Execute(MovieController *target);
};

void MovieCommand0::Execute(MovieController *target)
{
    (target->*fn)();
}

template <class T>
void MovieCommand1<T>::Execute(MovieController *target)
{
    (target->*fn)(arg);
}

template <class A, class B>
void MovieCommand2<A, B>::Execute(MovieController *target)
{
    (target->*fn)(a, b);
}

template struct MovieCommand1<bool>;
template struct MovieCommand1<int>;
template struct MovieCommand1<Cxform>;
template struct MovieCommand1<Matrix>;
template struct MovieCommand1<float>;
template struct MovieCommand2<float, float>;

/* The compiler generates the destructors and Execute of each instance; their retail copies
   are described here, in address order. */

/* @implements 0x15d564 us _ZN3swg13MovieCommand0D1Ev
   WHAT IT DOES: Complete-object destructor of MovieCommand0: sets the vtable pointer back to the
   MovieCommandBase vtable (the base destructor is empty and inlined).
   HOW: one store of the base vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d574 us _ZN3swg13MovieCommand0D0Ev
   WHAT IT DOES: Deleting destructor of MovieCommand0: sets the base vtable pointer, then frees the
   command with operator delete.
   HOW: store the base vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d59c us _ZN3swg13MovieCommand07ExecuteEPNS_15MovieControllerE
   WHAT IT DOES: Runs the queued call of MovieCommand0: calls the stored member function pointer on the
   target movie controller, passing the stored arguments by reference.
   HOW: unpacks the pointer-to-member (low bit of the adjustment set = virtual: looks the function
   up in the target's vtable at the stored offset), adds the adjustment (>> 1) to the target, calls.
   WAITS: no
   entry: a0 this, a1 target controller; exit: none */

/* @implements 0x15d5f0 us _ZN3swg13MovieCommand2IffED1Ev
   WHAT IT DOES: Complete-object destructor of MovieCommand2<float,float>: sets the vtable pointer back to the
   MovieCommandBase vtable (the base destructor is empty and inlined).
   HOW: one store of the base vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d600 us _ZN3swg13MovieCommand2IffED0Ev
   WHAT IT DOES: Deleting destructor of MovieCommand2<float,float>: sets the base vtable pointer, then frees the
   command with operator delete.
   HOW: store the base vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d628 us _ZN3swg13MovieCommand1IfED1Ev
   WHAT IT DOES: Complete-object destructor of MovieCommand1<float>: sets the vtable pointer back to the
   MovieCommandBase vtable (the base destructor is empty and inlined).
   HOW: one store of the base vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d638 us _ZN3swg13MovieCommand1IfED0Ev
   WHAT IT DOES: Deleting destructor of MovieCommand1<float>: sets the base vtable pointer, then frees the
   command with operator delete.
   HOW: store the base vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d660 us _ZN3swg13MovieCommand1INS_6MatrixEED1Ev
   WHAT IT DOES: Complete-object destructor of MovieCommand1<Matrix>: sets the vtable pointer back to the
   MovieCommandBase vtable (the base destructor is empty and inlined).
   HOW: one store of the base vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d670 us _ZN3swg13MovieCommand1INS_6MatrixEED0Ev
   WHAT IT DOES: Deleting destructor of MovieCommand1<Matrix>: sets the base vtable pointer, then frees the
   command with operator delete.
   HOW: store the base vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d698 us _ZN3swg13MovieCommand1INS_6CxformEED1Ev
   WHAT IT DOES: Complete-object destructor of MovieCommand1<Cxform>: sets the vtable pointer back to the
   MovieCommandBase vtable (the base destructor is empty and inlined).
   HOW: one store of the base vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d6a8 us _ZN3swg13MovieCommand1INS_6CxformEED0Ev
   WHAT IT DOES: Deleting destructor of MovieCommand1<Cxform>: sets the base vtable pointer, then frees the
   command with operator delete.
   HOW: store the base vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d6d0 us _ZN3swg13MovieCommand1IiED1Ev
   WHAT IT DOES: Complete-object destructor of MovieCommand1<int>: sets the vtable pointer back to the
   MovieCommandBase vtable (the base destructor is empty and inlined).
   HOW: one store of the base vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d6e0 us _ZN3swg13MovieCommand1IiED0Ev
   WHAT IT DOES: Deleting destructor of MovieCommand1<int>: sets the base vtable pointer, then frees the
   command with operator delete.
   HOW: store the base vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d708 us _ZN3swg13MovieCommand1IbED1Ev
   WHAT IT DOES: Complete-object destructor of MovieCommand1<bool>: sets the vtable pointer back to the
   MovieCommandBase vtable (the base destructor is empty and inlined).
   HOW: one store of the base vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d718 us _ZN3swg13MovieCommand1IbED0Ev
   WHAT IT DOES: Deleting destructor of MovieCommand1<bool>: sets the base vtable pointer, then frees the
   command with operator delete.
   HOW: store the base vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d740 us _ZN3swg13MovieCommand1IbE7ExecuteEPNS_15MovieControllerE
   WHAT IT DOES: Runs the queued call of MovieCommand1<bool>: calls the stored member function pointer on the
   target movie controller, passing the stored arguments by reference.
   HOW: unpacks the pointer-to-member (low bit of the adjustment set = virtual: looks the function
   up in the target's vtable at the stored offset), adds the adjustment (>> 1) to the target, calls.
   WAITS: no
   entry: a0 this, a1 target controller; exit: none */

/* @implements 0x15d7a4 us _ZN3swg13MovieCommand1IiE7ExecuteEPNS_15MovieControllerE
   WHAT IT DOES: Runs the queued call of MovieCommand1<int>: calls the stored member function pointer on the
   target movie controller, passing the stored arguments by reference.
   HOW: unpacks the pointer-to-member (low bit of the adjustment set = virtual: looks the function
   up in the target's vtable at the stored offset), adds the adjustment (>> 1) to the target, calls.
   WAITS: no
   entry: a0 this, a1 target controller; exit: none */

/* @implements 0x15d808 us _ZN3swg13MovieCommand1INS_6CxformEE7ExecuteEPNS_15MovieControllerE
   WHAT IT DOES: Runs the queued call of MovieCommand1<Cxform>: calls the stored member function pointer on the
   target movie controller, passing the stored arguments by reference.
   HOW: unpacks the pointer-to-member (low bit of the adjustment set = virtual: looks the function
   up in the target's vtable at the stored offset), adds the adjustment (>> 1) to the target, calls.
   WAITS: no
   entry: a0 this, a1 target controller; exit: none */

/* @implements 0x15d86c us _ZN3swg13MovieCommand1INS_6MatrixEE7ExecuteEPNS_15MovieControllerE
   WHAT IT DOES: Runs the queued call of MovieCommand1<Matrix>: calls the stored member function pointer on the
   target movie controller, passing the stored arguments by reference.
   HOW: unpacks the pointer-to-member (low bit of the adjustment set = virtual: looks the function
   up in the target's vtable at the stored offset), adds the adjustment (>> 1) to the target, calls.
   WAITS: no
   entry: a0 this, a1 target controller; exit: none */

/* @implements 0x15d8d0 us _ZN3swg13MovieCommand1IfE7ExecuteEPNS_15MovieControllerE
   WHAT IT DOES: Runs the queued call of MovieCommand1<float>: calls the stored member function pointer on the
   target movie controller, passing the stored arguments by reference.
   HOW: unpacks the pointer-to-member (low bit of the adjustment set = virtual: looks the function
   up in the target's vtable at the stored offset), adds the adjustment (>> 1) to the target, calls.
   WAITS: no
   entry: a0 this, a1 target controller; exit: none */

/* @implements 0x15d934 us _ZN3swg13MovieCommand2IffE7ExecuteEPNS_15MovieControllerE
   WHAT IT DOES: Runs the queued call of MovieCommand2<float,float>: calls the stored member function pointer on the
   target movie controller, passing the stored arguments by reference.
   HOW: unpacks the pointer-to-member (low bit of the adjustment set = virtual: looks the function
   up in the target's vtable at the stored offset), adds the adjustment (>> 1) to the target, calls.
   WAITS: no
   entry: a0 this, a1 target controller; exit: none */

}
