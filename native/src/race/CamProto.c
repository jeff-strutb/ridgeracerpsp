/* The base of every driving and replay camera: it keeps its parameters and does nothing else. */
#include "race/CamProto.h"

#include <stdlib.h>

const CCamProtoVtbl CCamProto_vtbl = {
    .Fini = CCamProto_Fini,
    .Delete = CCamProto_Delete,
    .Set = CCamProto_Set,
    .Reset = CCamProto_Reset,
    .Start = CCamProto_Start,
    .ApplyToView = CCamProto_ApplyToView,
    .Step = CCamProto_Step,
    .Stop = CCamProto_Stop,
};

/* @from 0x07f5a8 */
void CCamProto_Fini(CCamProto *self)
{
    self->vt = &CCamProto_vtbl;
}

/* @from 0x07f5b8 */
void CCamProto_Delete(CCamProto *self)
{
    self->vt->Fini(self);
    free(self);
}

/* @from 0x07f564
   Copies the parameters. */
void CCamProto_Set(CCamProto *self, const CamParam *p)
{
    self->param = *p;
}

/* @from 0x07f598
   Clears the view, the car and the kind of replay. */
void CCamProto_Reset(CCamProto *self)
{
    self->param.view = NULL;
    self->param.car = NULL;
    self->param.kind = 0;
}

/* @from 0x07f5e0 */
void CCamProto_Start(CCamProto *self, int32_t *arg)
{
    (void)self;
    (void)arg;
}

/* @from 0x07f5e8 */
void CCamProto_ApplyToView(CCamProto *self)
{
    (void)self;
}

/* @from 0x07f5f0 */
void CCamProto_Step(CCamProto *self)
{
    (void)self;
}

/* @from 0x07f5f8 */
void CCamProto_Stop(CCamProto *self)
{
    (void)self;
}
