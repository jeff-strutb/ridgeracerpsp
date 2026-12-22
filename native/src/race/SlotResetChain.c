/* SlotResetChain.c: the body record, the working values that the steps of a car's physics hand to one
 * another. */
#include "race/SlotResetChain.h"

BodyRecordStorage g_bodyRecordStorage;
BodyRecord *g_bodyRecord;

/* @from 0x0bd39c
   A part of the record has nothing to construct. */
void BodyRecordPartConstruct(void *p)
{
    (void)p;
}

/* @from 0x0bd3d8
   Nor has a contact. */
void BodyContactConstruct(BodyContact *p)
{
    (void)p;
}

/* @from 0x0bd3a4
   Constructs the record's two parts. */
void BodyRecordConstructBase(BodyRecord *p)
{
    BodyRecordPartConstruct(&p->work);
    BodyContactConstruct(&p->contact);
}

/* @from 0x0bd36c
   Constructs the record and the contact that follows it. */
void BodyRecordConstruct(BodyRecordStorage *p)
{
    BodyRecordConstructBase(&p->rec);
    BodyRecordPartConstruct(&p->unusedContact);
}
