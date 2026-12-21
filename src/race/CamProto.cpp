/* The replay camera base class, CamCtrl::CCamProto (retail 0x07f564 to 0x07f600): the
   parameter copy and reset that are its out of line virtual methods (so its vtable is
   emitted here), then the inline virtual destructor and the empty start, step, show and
   stop methods, emitted after them in vtable order. */

namespace CamCtrl {

struct View;
struct Car;

/* A camera's parameter block: the view it drives, the previous camera's view, the followed
   car, the cars and their count, and the replay's kind. */
struct CamParam {
    View *view;
    View *prev;
    Car *car;
    Car **cars;
    int carCount;
    int kind;
};

class CCamProto {
public:
    virtual ~CCamProto() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    /* @implements 0x07f5e0 us _ZN7CamCtrl9CCamProto5StartEPi
       WHAT IT DOES: Starts the camera: nothing for the base camera. */
    virtual void Start(int *arg) {}
    /* @implements 0x07f5e8 us _ZN7CamCtrl9CCamProto11ApplyToViewEv
       WHAT IT DOES: Steps the camera: nothing for the base camera. */
    virtual void ApplyToView() {}
    /* @implements 0x07f5f0 us _ZN7CamCtrl9CCamProto4StepEv
       WHAT IT DOES: Shows the camera: nothing for the base camera. */
    virtual void Step() {}
    /* @implements 0x07f5f8 us _ZN7CamCtrl9CCamProto4StopEv
       WHAT IT DOES: Stops the camera: nothing for the base camera. */
    virtual void Stop() {}

    CamParam param;
};

/* @draft 0x07f564 us _ZN7CamCtrl9CCamProto3SetEPKNS_8CamParamE
   WHAT IT DOES: Copies a parameter block into the camera.
   HOW: member by member in declaration order. The two views are of one pointer type, the
   car and the car list of others, the count and the kind ints: only a store and a load of
   one type are kept in order, which gives retail's loads 0, 4, 2 before the first store.
   REMAINING DIFFERENCE: 12 of 13 words: with typed members all six loads come before the stores,
   since fields of one struct type never conflict; retail's first two stores come before the last
   three loads. */
void CCamProto::Set(const CamParam *p)
{
    param.view = p->view;
    param.prev = p->prev;
    param.car = p->car;
    param.cars = p->cars;
    param.carCount = p->carCount;
    param.kind = p->kind;
}

/* @implements 0x07f598 us _ZN7CamCtrl9CCamProto5ResetEv
   WHAT IT DOES: Clears the view, the car and the replay's kind. */
void CCamProto::Reset()
{
    param.view = 0;
    param.car = 0;
    param.kind = 0;
}

/* @implements 0x07f5a8 us _ZN7CamCtrl9CCamProtoD1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   vtable. */
/* @implements 0x07f5b8 us _ZN7CamCtrl9CCamProtoD0Ev
   WHAT IT DOES: Deleting destructor: restores the vtable and frees the object. */

}
