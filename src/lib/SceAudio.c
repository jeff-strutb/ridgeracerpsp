/* @cflags: -frename-registers */
/* The SDK's sceAudio and sceSas wrapper library (retail 0x119130 to 0x11b4ec), linked between
   the GU library and newlib. Every function here is built with register renaming (-frename-registers):
   the %hi parts of addresses and of the 0x8044xxxx / 0x8042xxxx error constants sit in registers of
   their own instead of sharing the destination's. */

extern int D_28bcc0;
extern char D_28bd00[];
extern int D_28bca8[4];
int sceAudioChangeChannelConfig(int ch, int cfg);
int sceAudioGetChannelRestLen(int ch);
int __sceSasSetKeyOn(void *core, int voice);
int __sceSasSetKeyOff(void *core, int voice);
int __sceSasGetEnvelopeHeight(void *core, int voice);
int __sceSasRevType(void *core, int type);
int __sceSasGetEndFlag(void *core);
int __sceSasSetNoise(void *core, int voice, int v);

/* One 76 byte record of the table at D_28b7d4. */
struct GuRec76 {
    int m0[7];
    unsigned int m28;
    int m32[11];
};
extern struct GuRec76 D_28b7d4[8];

/* @implements 0x11954c us f_11954c
   WHAT IT DOES: Reads field +28 of entry i of a table of eight 76 byte records, or the error code 0x80440005 when i is out of range.
   HOW: bounds check then index.
   WAITS: no
   entry: see the signature; exit: see the signature */
unsigned int f_11954c(unsigned int i)
{
    unsigned int v = 0x80440005;
    if (i < 8)
        v = D_28b7d4[i].m28;
    return v;
}

/* @implements 0x119ea0 us f_119ea0
   WHAT IT DOES: Changes the configuration of audio channel ch (0 to 3) through its reserved hardware channel.
   HOW: error code 0x80440010 for a channel number out of range.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_119ea0(unsigned int ch, int cfg)
{
    if (ch < 4)
        return sceAudioChangeChannelConfig(D_28bca8[ch], cfg);
    return 0x80440010;
}

/* @implements 0x119edc us f_119edc
   WHAT IT DOES: Returns how many samples audio channel ch (0 to 3) still has queued.
   HOW: error code 0x80440010 for a channel number out of range.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_119edc(unsigned int ch)
{
    if (ch < 4)
        return sceAudioGetChannelRestLen(D_28bca8[ch]);
    return 0x80440010;
}

/* @implements 0x11aeb0 us f_11aeb0
   WHAT IT DOES: Starts a SAS voice (key on).
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11aeb0(int voice)
{
    if (D_28bcc0)
        return __sceSasSetKeyOn(&D_28bd00, voice);
    return 0x80420100;
}

/* @implements 0x11aeec us f_11aeec
   WHAT IT DOES: Releases a SAS voice (key off).
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11aeec(int voice)
{
    if (D_28bcc0)
        return __sceSasSetKeyOff(&D_28bd00, voice);
    return 0x80420100;
}

/* @implements 0x11b038 us f_11b038
   WHAT IT DOES: Sets the noise parameter of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b038(int voice, int v)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetNoise(&D_28bd00, voice, v);
}

/* @implements 0x11b1fc us f_11b1fc
   WHAT IT DOES: Returns the SAS end flag mask (which voices have finished), 0 until the SAS core is set up.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b1fc(void)
{
    if (D_28bcc0)
        return __sceSasGetEndFlag(&D_28bd00);
    return 0;
}

/* @implements 0x11b238 us f_11b238
   WHAT IT DOES: Returns the current envelope height of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b238(int voice)
{
    if (D_28bcc0)
        return __sceSasGetEnvelopeHeight(&D_28bd00, voice);
    return 0x80420100;
}

/* @implements 0x11b30c us f_11b30c
   WHAT IT DOES: Sets the SAS reverb type.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b30c(int type)
{
    if (D_28bcc0)
        return __sceSasRevType(&D_28bd00, type);
    return 0x80420100;
}

/* @implements 0x11b4ec us f_11b4ec
   WHAT IT DOES: Takes the "busy" flag: returns 0 and clears it if it was 1, else the error code 0x80420100.
   HOW: compare with 1, clear on a match.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b4ec(void)
{
    if (D_28bcc0 != 1)
        return 0x80420100;
    D_28bcc0 = 0;
    return 0;
}

int f_117fb4(int a, int b, int c);

/* @implements 0x119cfc us f_119cfc
   WHAT IT DOES: Claims record i of the eight record table at D_28b7d4: sets its flag at +28.
   HOW: returns 0x80440005 for a bad index, else 0 (a record already claimed stays claimed).
   WAITS: no
   entry: i = record index; exit: 0 or the error code */
int f_119cfc(unsigned int i)
{
    int r = 0x80440005;
    if (i < 8) {
        r = 0;
        if (D_28b7d4[i].m28 == 0)
            D_28b7d4[i].m28 = 1;
    }
    return r;
}

