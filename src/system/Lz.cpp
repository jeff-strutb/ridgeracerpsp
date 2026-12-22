/* Retail 0x002fe8 to 0x00322c: one step of the decoder for the packed format of RRP.DAT, and
   the accessors of the sequence manager's request record (CSequence, the object g_sequence):
   the sequence number to run, the course, and the tables of rival and player cars, each held as a
   pair (name, second value). */

#include <string.h>

/* The decoder of the packed format; it keeps no state of its own. */
struct Lz {
    void DecodeStep(unsigned char **dst, unsigned char **src);
};

/* Two values kept together. */
struct Pair {
    int a;
    int b;
    Pair() { a = 0; }
};

/* The sequence manager (its full definition is in src/sequence/SequenceManager.cpp): the request
   record the sequence is started from. */
struct CSequence {
    int m0;
    int requestValue1;
    int sequenceNumber;
    Pair course;
    unsigned char requestFlag;
    Pair rivals[16];
    int m152;
    Pair rememberedRivals[16];
    int m284;
    int requestValue3;
    int m292;
    Pair playerCars[16];

    void SetSequenceRequestValue1(int v);
    void SetSequenceNumber(int v);
    void SetCourse(Pair p);
    void SetSequenceRequestFlag(unsigned char v);
    void ClearRivals();
    void SetRival(int i, Pair p);
    void SetPlayerCar(int i, Pair p);
    void SetSequenceRequestValue3(int v);
    int GetSequenceRequestValue1();
    int GetSequenceNumber();
    Pair GetCourse();
    unsigned char GetSequenceRequestFlag();
    Pair GetRival(int i);
    Pair GetPlayerCar(int i);
    int GetSequenceRequestValue3();
};

/* @implements 0x002fe8 us _ZN2Lz10DecodeStepEPPhS1_
   WHAT IT DOES: Decodes one token of the packed format. A 16 bit code above 0xfeff is a run of
   1 to 256 literal bytes copied from the input; any other code copies 3 to 34 bytes from 1 to
   2048 bytes back in the output. Both pointers are advanced. */
void Lz::DecodeStep(unsigned char **dst, unsigned char **src)
{
    int code;

    code = *(*src)++;
    code |= *(*src)++ << 8;
    if (code > 0xfeff) {
        int n = (code & 0xff) + 1;
        memmove(*dst, *src, n);
        *src += n;
        *dst += n;
    } else {
        int len = (code & 0x1f) + 3;
        int dist = (code >> 5) + 1;
        int i;
        for (i = 0; i < len; i++)
            (*dst)[i] = (*dst)[i - dist];
        *dst += len;
    }
}

/* @implements 0x0030c0 us SetSequenceRequestValue1
   WHAT IT DOES: Sets the first single value (kept as it was: nothing reads it by name). */
void CSequence::SetSequenceRequestValue1(int v)
{
    requestValue1 = v;
}

/* @implements 0x0030c8 us _ZN9CSequence17SetSequenceNumberEi
   WHAT IT DOES: Sets the number of the sequence to run (the menus, the demo, the race ...). */
void CSequence::SetSequenceNumber(int v)
{
    sequenceNumber = v;
}

/* @implements 0x0030d0 us _ZN9CSequence9SetCourseE4Pair
   WHAT IT DOES: Sets the course (name and second value) the sequence will load. */
void CSequence::SetCourse(Pair p)
{
    course = p;
}

/* @implements 0x0030ec us SetSequenceRequestFlag
   WHAT IT DOES: Sets the flag. */
void CSequence::SetSequenceRequestFlag(unsigned char v)
{
    requestFlag = v;
}

/* @implements 0x0030f4 us _ZN9CSequence11ClearRivalsEv
   WHAT IT DOES: Clears the first value of every rival car and of the remembered copy of the
   rivals (the sequence manager copies the rivals to it when it remembers a race's settings). */
void CSequence::ClearRivals()
{
    int i, j;

    for (j = 0; j < 2; j++) {
        rivals[j] = Pair();
        rememberedRivals[j] = Pair();
    }
    for (i = 0; i < 15; i++) {
        rivals[i] = Pair();
        rememberedRivals[i] = Pair();
    }
}

/* @implements 0x003150 us _ZN9CSequence8SetRivalEi4Pair
   WHAT IT DOES: Sets rival car i (a computer car's record and its name). */
void CSequence::SetRival(int i, Pair p)
{
    rivals[i] = p;
}

/* @implements 0x00317c us _ZN9CSequence12SetPlayerCarEi4Pair
   WHAT IT DOES: Sets player car i (a player's car record and its name). */
void CSequence::SetPlayerCar(int i, Pair p)
{
    playerCars[i] = p;
}

/* @implements 0x0031a8 us SetSequenceRequestValue3
   WHAT IT DOES: Sets the third single value. */
void CSequence::SetSequenceRequestValue3(int v)
{
    requestValue3 = v;
}

/* @implements 0x0031b0 us GetSequenceRequestValue1
   WHAT IT DOES: Returns the first single value. */
int CSequence::GetSequenceRequestValue1()
{
    return requestValue1;
}

/* @implements 0x0031b8 us _ZN9CSequence17GetSequenceNumberEv
   WHAT IT DOES: Returns the number of the sequence to run. */
int CSequence::GetSequenceNumber()
{
    return sequenceNumber;
}

/* @implements 0x0031c0 us _ZN9CSequence9GetCourseEv
   WHAT IT DOES: Returns the course (name and second value). */
Pair CSequence::GetCourse()
{
    return course;
}

/* @implements 0x0031d4 us GetSequenceRequestFlag
   WHAT IT DOES: Returns the flag. */
unsigned char CSequence::GetSequenceRequestFlag()
{
    return requestFlag;
}

/* @implements 0x0031dc us _ZN9CSequence8GetRivalEi
   WHAT IT DOES: Returns rival car i. */
Pair CSequence::GetRival(int i)
{
    return rivals[i];
}

/* @implements 0x003200 us _ZN9CSequence12GetPlayerCarEi
   WHAT IT DOES: Returns player car i. */
Pair CSequence::GetPlayerCar(int i)
{
    return playerCars[i];
}

/* @implements 0x003224 us GetSequenceRequestValue3
   WHAT IT DOES: Returns the third single value. */
int CSequence::GetSequenceRequestValue3()
{
    return requestValue3;
}
