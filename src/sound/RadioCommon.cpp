/* The DJ radio's shared helpers (retail 0x10ab7c to 0x10ac24): the stream channel each of the
   four speakers plays on, and the check that no speaker holds a channel. */

void SoundDebugPrint(const char *fmt, ...);

/* The speakers' stream channels. */
static const int s_speakerStreamCh[4] = {0, 0, 0, 0};

/* @draft 0x10ab7c us _Z9GetPlayChi
   WHAT IT DOES: Returns a speaker's stream channel, or -1 for an invalid speaker.
   DRAFT: one word short: retail sign-extends into v1 and copies it to a1 for the print;
   here the sign extension lands in a1 directly. */
int GetPlayCh(int n)
{
    signed char speaker = n;

    if (speaker < 0 || speaker >= 4) {
        SoundDebugPrint("RadioCommon: GetPlayCh Failed! Invalid Speaker:%d\n", speaker);
        return -1;
    }
    return s_speakerStreamCh[speaker];
}

/* @implements 0x10abd0 us _Z11CheckPlayChv
   WHAT IT DOES: Returns 0 when no speaker holds a stream channel, else -1. */
int CheckPlayCh(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (s_speakerStreamCh[i] != 0) {
            SoundDebugPrint("RadioCommon: CheckPlayCh Failed! Invalid StreamCh:%d Speaker:%d\n", s_speakerStreamCh[i], i);
            return -1;
        }
    }
    return 0;
}
