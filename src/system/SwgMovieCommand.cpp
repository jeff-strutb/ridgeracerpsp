/* The swg movie command classes (part of the object file retail 0x15af2c to 0x15d99c).
   A movie command is a queued call of one member function of the movie controller with its
   arguments stored by value: MovieCommand0 has none, MovieCommand1<T> one, MovieCommand2<float,float>
   two. Executing a command calls the stored pointer-to-member on the target object, passing the
   stored arguments by reference. The dtors only set the base vtable; the deleting dtors then free. */

inline void *operator new(unsigned, void *p) throw() { return p; }
inline void operator delete(void *, void *) throw() {}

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
    int commandId;
    bool immediate;
    MovieCommandBase(int id, bool imm)
    {
        commandId = id;
        immediate = imm;
    }
    virtual ~MovieCommandBase() {}
    virtual void Execute(MovieController *target) = 0;
};

struct MovieCommand0 : MovieCommandBase {
    void (MovieController::*fn)();
    MovieCommand0(int id, bool imm, void (MovieController::*f)()) : MovieCommandBase(id, imm) { fn = f; }
    void Execute(MovieController *target);
};

template <class T>
struct MovieCommand1 : MovieCommandBase {
    const T arg;
    void (MovieController::*fn)(const T &);
    MovieCommand1(int id, bool imm, void (MovieController::*f)(const T &), const T &a)
        : MovieCommandBase(id, imm), arg(a), fn(f)
    {
    }
    void Execute(MovieController *target);
};

template <class A, class B>
struct MovieCommand2 : MovieCommandBase {
    const A a;
    const B b;
    void (MovieController::*fn)(const A &, const B &);
    MovieCommand2(int id, bool imm, void (MovieController::*f)(const A &, const B &), const A &x, const B &y)
        : MovieCommandBase(id, imm), a(x), b(y), fn(f)
    {
    }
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

/* @implements 0x15d99c us _ZN3swg16MovieCommandBaseD1Ev
   WHAT IT DOES: Complete-object destructor of the command base class: sets its own vtable pointer.
   HOW: one store of the vtable address.
   WAITS: no
   entry: a0 this; exit: none */

/* @implements 0x15d9ac us _ZN3swg16MovieCommandBaseD0Ev
   WHAT IT DOES: Deleting destructor of the command base class: sets its vtable pointer, then frees the
   command with operator delete.
   HOW: store the vtable address, call operator delete (0x1521a8) on this.
   WAITS: no
   entry: a0 this; exit: none */


/* The renderer the movie queues its commands on: slot 2 hands out memory for a command, slot 9
   takes the finished command. */
struct Renderer {
    virtual void s0();
    virtual void s1();
    virtual void *Alloc(int n);
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void Submit(MovieCommandBase *c);
};

/* The movie, as far as the command queue sees it (the full class is in SwgMovie.cpp). */
struct Movie {
    char pad[220];
    Renderer *renderer;
    MovieController *FindController(int id);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)());
    template <class A>
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const A &), const A &a);
    template <class A, class B>
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const A &, const B &), const A &a, const B &b);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const Matrix &), const Matrix &m);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const Cxform &), const Cxform &c);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const int &), const int &v);
    bool ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const bool &), const bool &v);
};

/* @implements 0x15c520 us _ZN3swg5Movie13ApplyAndQueueEibMNS_15MovieControllerEFvvE
   WHAT IT DOES: Calls a no-argument controller function now on the display object of id (when it
   exists) and queues the same call as a MovieCommand0 (always when there is no object, otherwise only
   when imm is set); returns whether the call ran now.
   HOW: the new expression is one statement with the Submit call, so its unwind region covers both.
   WAITS: no
   entry: a0 this, a1 id, a2 imm, a3 function pointer; exit: v0 ran now */
bool Movie::ApplyAndQueue(int id, bool imm, void (MovieController::*fn)())
{
    bool done = false;
    MovieController *c = FindController(id);
    if (c) {
        (c->*fn)();
        done = true;
    }
    if (!c || imm) {
        Renderer *r = renderer;
        r->Submit(new (r->Alloc(20)) MovieCommand0(id, imm, fn));
    }
    return done;
}


/* @implements 0x15c8a4 us _ZN3swg5Movie13ApplyAndQueueIfEEbibMNS_15MovieControllerEFvRKT_ES5_
   WHAT IT DOES: Calls a one-argument controller function now on the display object of id (when it
   exists) and queues the same call as a MovieCommand1 holding the argument by value (always when
   there is no object, otherwise only when imm is set); returns whether the call ran now.
   HOW: as ApplyAndQueue; the command is 24 bytes.
   The command's argument is a const member, so its store may move above the stores of the
   pointer-to-member temp, as in retail.
   WAITS: no
   entry: a0 this, a1 id, a2 imm, a3 function pointer, t0 argument; exit: v0 ran now */
template <class A>
bool Movie::ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const A &), const A &a)
{
    bool done = false;
    MovieController *c = FindController(id);
    if (c) {
        (c->*fn)(a);
        done = true;
    }
    if (!c || imm) {
        Renderer *r = renderer;
        r->Submit(new (r->Alloc(24)) MovieCommand1<A>(id, imm, fn, a));
    }
    return done;
}

template bool Movie::ApplyAndQueue<float>(int, bool, void (MovieController::*)(const float &), const float &);

/* @implements 0x15c698 us _ZN3swg5Movie13ApplyAndQueueIffEEbibMNS_15MovieControllerEFvRKT_RKT0_ES5_S8_
   WHAT IT DOES: Calls a controller function taking two floats now on the display object of id (when it
   exists) and queues the same call as a MovieCommand holding the argument by value (always when
   there is no object, otherwise only when imm is set); returns whether the call ran now.
   HOW: as ApplyAndQueue (two floats (28 byte command)).
   Both arguments are const members, as in the one-argument command.
   WAITS: no
   entry: a0 this, a1 id, a2 imm, a3 function pointer, t0.. arguments; exit: v0 ran now */
template <class A, class B>
bool Movie::ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const A &, const B &), const A &a, const B &b)
{
    bool done = false;
    MovieController *c = FindController(id);
    if (c) {
        (c->*fn)(a, b);
        done = true;
    }
    if (!c || imm) {
        Renderer *r = renderer;
        r->Submit(new (r->Alloc(28)) MovieCommand2<A, B>(id, imm, fn, a, b));
    }
    return done;
}

/* @implements 0x15cac8 us _ZN3swg5Movie13ApplyAndQueueEibMNS_15MovieControllerEFvRKNS_6MatrixEES4_
   WHAT IT DOES: Calls a controller function taking a matrix now on the display object of id (when it
   exists) and queues the same call as a MovieCommand holding the argument by value (always when
   there is no object, otherwise only when imm is set); returns whether the call ran now.
   HOW: as ApplyAndQueue (a 64 byte matrix (84 byte command)).
   WAITS: no
   entry: a0 this, a1 id, a2 imm, a3 function pointer, t0.. arguments; exit: v0 ran now */
bool Movie::ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const Matrix &), const Matrix &m)
{
    bool done = false;
    MovieController *c = FindController(id);
    if (c) {
        (c->*fn)(m);
        done = true;
    }
    if (!c || imm) {
        Renderer *r = renderer;
        r->Submit(new (r->Alloc(84)) MovieCommand1<Matrix>(id, imm, fn, m));
    }
    return done;
}

/* @implements 0x15cce0 us _ZN3swg5Movie13ApplyAndQueueEibMNS_15MovieControllerEFvRKNS_6CxformEES4_
   WHAT IT DOES: Calls a controller function taking a colour transform now on the display object of id (when it
   exists) and queues the same call as a MovieCommand holding the argument by value (always when
   there is no object, otherwise only when imm is set); returns whether the call ran now.
   HOW: as ApplyAndQueue (a 32 byte colour transform (52 byte command)).
   WAITS: no
   entry: a0 this, a1 id, a2 imm, a3 function pointer, t0.. arguments; exit: v0 ran now */
bool Movie::ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const Cxform &), const Cxform &c2)
{
    bool done = false;
    MovieController *c = FindController(id);
    if (c) {
        (c->*fn)(c2);
        done = true;
    }
    if (!c || imm) {
        Renderer *r = renderer;
        r->Submit(new (r->Alloc(52)) MovieCommand1<Cxform>(id, imm, fn, c2));
    }
    return done;
}

/* @implements 0x15cf1c us _ZN3swg5Movie13ApplyAndQueueEibMNS_15MovieControllerEFvRKiES3_
   WHAT IT DOES: Calls a controller function taking an int now on the display object of id (when it
   exists) and queues the same call as a MovieCommand holding the argument by value (always when
   there is no object, otherwise only when imm is set); returns whether the call ran now.
   HOW: as ApplyAndQueue (an int (24 byte command)).
   WAITS: no
   entry: a0 this, a1 id, a2 imm, a3 function pointer, t0.. arguments; exit: v0 ran now */
bool Movie::ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const int &), const int &v)
{
    bool done = false;
    MovieController *c = FindController(id);
    if (c) {
        (c->*fn)(v);
        done = true;
    }
    if (!c || imm) {
        Renderer *r = renderer;
        r->Submit(new (r->Alloc(24)) MovieCommand1<int>(id, imm, fn, v));
    }
    return done;
}

/* @implements 0x15d154 us _ZN3swg5Movie13ApplyAndQueueEibMNS_15MovieControllerEFvRKbES3_
   WHAT IT DOES: Calls a controller function taking a bool now on the display object of id (when it
   exists) and queues the same call as a MovieCommand holding the argument by value (always when
   there is no object, otherwise only when imm is set); returns whether the call ran now.
   HOW: as ApplyAndQueue (a bool (20 byte command)).
   WAITS: no
   entry: a0 this, a1 id, a2 imm, a3 function pointer, t0.. arguments; exit: v0 ran now */
bool Movie::ApplyAndQueue(int id, bool imm, void (MovieController::*fn)(const bool &), const bool &v)
{
    bool done = false;
    MovieController *c = FindController(id);
    if (c) {
        (c->*fn)(v);
        done = true;
    }
    if (!c || imm) {
        Renderer *r = renderer;
        r->Submit(new (r->Alloc(20)) MovieCommand1<bool>(id, imm, fn, v));
    }
    return done;
}

template bool Movie::ApplyAndQueue<float, float>(int, bool, void (MovieController::*)(const float &, const float &), const float &, const float &);

template struct MovieCommand1<bool>;
template struct MovieCommand1<int>;
template struct MovieCommand1<Cxform>;
template struct MovieCommand1<Matrix>;
template struct MovieCommand1<float>;
template struct MovieCommand2<float, float>;

}
