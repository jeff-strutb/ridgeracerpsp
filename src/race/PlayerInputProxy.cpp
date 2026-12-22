/* The player input proxy object file (retail 0x037b78 to 0x038734, "CPlayerInputProxy::Do").
   It stands between a controller and the car. In write mode it reads the controller's gas,
   brake, steering, shift and side brake each frame and packs the change since the last frame
   into a replay stream; in read mode it unpacks the stream and rebuilds the same inputs, so a
   recorded run (a ghost) drives exactly as it was driven. */

extern "C" {
void Huffman_ctor(void *) __asm__("_ZN2Is8CHuffmanC1Ev");
void Huffman_dtor(void *) __asm__("_ZN2Is8CHuffmanD1Ev");
void Printf(void *log, int level, const char *fmt, ...);
}
extern char g_logBuffer[];
extern signed char g_portTable[];

/* The controller (made elsewhere). */
struct CCustomController {
    int m0;
    signed char port;
    signed char mode;
    char m6[114];
    int AssignmentKindWord(int ch) __asm__("_ZN10Controller17CCustomController18AssignmentKindWordEi");
    int AssignmentKind(int ch) __asm__("_ZN10Controller17CCustomController14AssignmentKindEi");
    int GasLevel() __asm__("_ZN10Controller17CCustomController8GasLevelEv");
    int ActionHeld(int ch) __asm__("_ZN10Controller17CCustomController10ActionHeldEi");
    int BrakeLevel() __asm__("_ZN10Controller17CCustomController10BrakeLevelEv");
    int HeldHandle() __asm__("_ZN10Controller17CCustomController10HeldHandleEv");
    int HandleAnalog() __asm__("_ZN10Controller17CCustomController12HandleAnalogEv");
    int ActionDirectionPressed(int ch) __asm__("_ZN10Controller17CCustomController22ActionDirectionPressedEi");
    int ActionPressed(int ch) __asm__("_ZN10Controller17CCustomController13ActionPressedEi");
};
extern CCustomController g_pad[];

/* The packer's dictionary (made and destroyed by the packer code). */
struct CodecDict {
    char m0[16];
    CodecDict() { Huffman_ctor(this); }
    ~CodecDict() { Huffman_dtor(this); }
};

/* Three counters of a packer channel. */
struct CodecCount {
    int a;
    int b;
    int c;
    void Clear()
    {
        a = 0;
        b = 0;
        c = 0;
    }
};

/* One channel of the packer. */
struct CodecChannel {
    int mode;
    int firstBlock;
    CodecCount in;
    CodecCount out;
    int size;
    int putCount;
    int getCount;
    int frameOpen;
    char m48;
    int zeroRun;
    int m56;
    int ahead;
    CodecChannel()
    {
        mode = 0;
        firstBlock = 0;
        size = 1;
        putCount = 0;
        getCount = 0;
        frameOpen = 0;
        m48 = 0;
        zeroRun = 0;
        in.Clear();
        out.Clear();
        ahead = 0;
    }
};

/* The packer: 16 channels of bytes packed into one stream. */
struct Codec {
    char m0[2056];
    CodecChannel ch[16];
    CodecDict dict;

    void PutByte(int i, int byte) __asm__("_ZN6CCodec7PutByteEih");
    void EndFrame(int i) __asm__("_ZN6CCodec8EndFrameEi");
    int GetByte(int i) __asm__("_ZN6CCodec7GetByteEi");
    void SetUp(void *work, int n) __asm__("_ZN6CCodec5SetUpEPhi");
    void OpenChannel(int i, int a) __asm__("_ZN6CCodec11OpenChannelEii");
    void CloseChannel(int i) __asm__("_ZN6CCodec12CloseChannelEi");
    void RewindChannel(int i) __asm__("_ZN6CCodec13RewindChannelEi");
};

/* The inputs of one frame. */
struct InputFrame {
    int gas;
    int brake;
    int handle;
    int shift;
    int sideBrake;
    int rawGas;
    int rawBrake;
    int rawHandle;
    int gear;
    int buttons;
};

class CPlayerInputProxy {
public:
    int mode;   /* 0 records, 1 plays back */
    int mirror; /* steering is mirrored */
    CCustomController *pad;
    Codec codec;
    InputFrame last;
    char work[0x20000];

    CPlayerInputProxy();
    ~CPlayerInputProxy();
    void SetController(CCustomController *p);
    void SetControllerNumber(int n, int a);
    void FinishRecording();
    void Open(int m, int mirrored);
    void Do();
    void PlayerInputProxyEndFrame();
    void ResetChannels();
    void SetLastFrame(const InputFrame &f);
};

/* What a controller channel says of its device: 255 is no device, else the low four bits are
   its kind. */
enum { NO_DEVICE = 255 };

/* @implements 0x037b78 us _ZN17CPlayerInputProxyC2Ev
   WHAT IT DOES: Makes an input proxy: clears the packer's channels, makes its dictionary and
   hands the packer the proxy's work buffer. */
CPlayerInputProxy::CPlayerInputProxy()
{
    codec.SetUp(work, 512);
}

/* @implements 0x037c34 us _ZN17CPlayerInputProxyC1Ev
   WHAT IT DOES: The same constructor, for a complete object. */

/* @implements 0x037cf0 us _ZN17CPlayerInputProxyD2Ev
   WHAT IT DOES: Destroys an input proxy (its packer's dictionary). */
CPlayerInputProxy::~CPlayerInputProxy()
{
}

/* @implements 0x037d0c us _ZN17CPlayerInputProxyD1Ev
   WHAT IT DOES: The same destructor, for a complete object. */

/* @implements 0x037d28 us _ZN17CPlayerInputProxy13SetControllerEP17CCustomController
   WHAT IT DOES: Sets the controller the proxy reads. */
void CPlayerInputProxy::SetController(CCustomController *p)
{
    pad = p;
}

/* @implements 0x037d30 us _ZN17CPlayerInputProxy19SetControllerNumberEii
   WHAT IT DOES: Sets the controller the proxy reads to the numbered one. */
void CPlayerInputProxy::SetControllerNumber(int n, int a)
{
    pad = &g_pad[n];
}

/* @implements 0x037d50 us FinishRecording
   WHAT IT DOES: Finishes a recording (see PlayerInputProxyEndFrame). */
void CPlayerInputProxy::FinishRecording()
{
    PlayerInputProxyEndFrame();
}

/* @implements 0x037d6c us Open
   WHAT IT DOES: Starts recording (mode 0) or playing back (mode 1): opens the nine packer
   channels for writing or reading and clears the last frame's inputs. */
void CPlayerInputProxy::Open(int m, int mirrored)
{
    mirror = mirrored;
    mode = m;
    switch (m) {
    case 0:
        codec.CloseChannel(0);
        codec.CloseChannel(1);
        codec.CloseChannel(2);
        codec.CloseChannel(3);
        codec.CloseChannel(4);
        codec.CloseChannel(5);
        codec.CloseChannel(6);
        codec.CloseChannel(7);
        codec.CloseChannel(8);
        codec.OpenChannel(0, 1);
        codec.OpenChannel(1, 1);
        codec.OpenChannel(2, 1);
        codec.OpenChannel(3, 1);
        codec.OpenChannel(4, 1);
        codec.OpenChannel(5, 1);
        codec.OpenChannel(6, 1);
        codec.OpenChannel(7, 1);
        codec.OpenChannel(8, 1);
        last.gas = 0;
        last.brake = 0;
        last.handle = 0;
        last.shift = 0;
        last.sideBrake = 0;
        last.rawGas = 0;
        last.rawBrake = 0;
        last.rawHandle = 0;
        last.gear = 0;
        last.buttons = 0;
        break;
    case 1:
        codec.RewindChannel(0);
        codec.RewindChannel(1);
        codec.RewindChannel(2);
        codec.RewindChannel(3);
        codec.RewindChannel(4);
        codec.RewindChannel(5);
        codec.RewindChannel(6);
        codec.RewindChannel(7);
        codec.RewindChannel(8);
        last.gas = 0;
        last.brake = 0;
        last.handle = 0;
        last.shift = 0;
        last.sideBrake = 0;
        last.rawGas = 0;
        last.rawBrake = 0;
        last.rawHandle = 0;
        last.gear = 0;
        last.buttons = 0;
        break;
    }
}

/* @implements 0x037f48 us _ZN17CPlayerInputProxy2DoEv
   WHAT IT DOES: Runs one frame. Recording, it reads the controller's gas, brake and steering
   (analogue or digital, by the kind of each control; an unknown kind logs a warning and reads
   as 0), the shift and side brake, the current gear and the button bits, and packs each
   input's change since the last frame into its channel (steering as two bytes). Playing back,
   it unpacks the changes, adds them to the last frame's inputs and splits the button bits
   back into the shift and side brake.
   HOW: a control's word is NO_DEVICE, tested first, or has the control's kind in its low four
   bits, and a switch on the kind reads it. The changes are taken modulo 256 (65536 for the
   steering), so a byte each is enough; button bits 0 and 1 are the shift (3 is down), bit 2 the
   side brake.
   WAITS: no
   entry: this; exit: nothing, the frame's inputs are in last */
void CPlayerInputProxy::Do()
{
    int d, e;

    switch (mode) {
    case 0: {
        InputFrame s;

        s.rawGas = pad->AssignmentKindWord(2);
        if (s.rawGas == NO_DEVICE)
            s.gas = 0;
        else switch (s.rawGas & 15) {
        case 2:
            s.gas = pad->GasLevel();
            break;
        case 0:
            s.gas = pad->ActionHeld(2) * 255;
            break;
        case NO_DEVICE:
            s.gas = 0;
            break;
        default:
            s.gas = 0;
            Printf(g_logBuffer, 16, "Warning(%s): %s = 0x%x\n", "CPlayerInputProxy::Do write-mode", "DeviceGas", s.rawGas);
            break;
        }

        s.rawBrake = pad->AssignmentKindWord(3);
        if (s.rawBrake == NO_DEVICE)
            s.brake = 0;
        else switch (s.rawBrake & 15) {
        case 2:
            s.brake = pad->BrakeLevel();
            break;
        case 0:
            s.brake = pad->ActionHeld(3) * 255;
            break;
        case NO_DEVICE:
            s.brake = 0;
            break;
        default:
            s.brake = 0;
            Printf(g_logBuffer, 16, "Warning(%s): %s = 0x%x\n", "CPlayerInputProxy::Do write-mode", "DeviceBrake", s.rawBrake);
            break;
        }

        s.rawHandle = pad->AssignmentKindWord(0);
        if (s.rawHandle == NO_DEVICE)
            s.handle = 0;
        else switch (s.rawHandle & 15) {
        case 1: {
            int turn = pad->HeldHandle();
            if (mirror)
                turn = -turn;
            s.handle = turn;
            break;
        }
        case 3:
            s.handle = pad->HandleAnalog();
            break;
        case NO_DEVICE:
            s.handle = 0;
            break;
        case 4:
        case 5:
        default:
            s.handle = 0;
            Printf(g_logBuffer, 16, "Warning(%s): %s = 0x%x\n", "CPlayerInputProxy::Do write-mode", "DeviceHandle", s.rawHandle);
            break;
        }

        int shiftKind = pad->AssignmentKind(4);
        switch (shiftKind) {
        case 1:
            s.shift = pad->ActionDirectionPressed(4);
            break;
        case NO_DEVICE:
            s.shift = 0;
            break;
        default:
            s.shift = 0;
            Printf(g_logBuffer, 16, "Warning(%s): %s = %d\n", "CPlayerInputProxy::Do write-mode", "DeviceShift", shiftKind);
            break;
        }

        int sideKind = pad->AssignmentKind(6);
        switch (sideKind) {
        case 0:
            s.sideBrake = pad->ActionPressed(6);
            break;
        case NO_DEVICE:
            s.sideBrake = 0;
            break;
        default:
            s.sideBrake = 0;
            Printf(g_logBuffer, 16, "Warning(%s): %s = %d\n", "CPlayerInputProxy::Do write-mode", "DeviceSideBrake", sideKind);
            break;
        }

        CCustomController *c = pad;
        s.gear = g_portTable[c->port] != -1 ? c->mode : 3;
        int shift = 3;
        if (s.shift >= 0)
            shift = s.shift;
        s.buttons = (s.sideBrake << 2) | shift;

        d = s.gas - last.gas;
        if (d < 0)
            d += 256;
        codec.PutByte(0, d & 0xff);
        e = s.brake - last.brake;
        if (e < 0)
            e += 256;
        codec.PutByte(1, e & 0xff);
        d = s.handle - last.handle;
        if (d < 0)
            d += 0x10000;
        e = d / 256;
        codec.PutByte(2, d & 0xff);
        codec.PutByte(3, e & 0xff);
        e = s.rawGas - last.rawGas;
        if (e < 0)
            e += 256;
        codec.PutByte(4, e & 0xff);
        d = s.rawBrake - last.rawBrake;
        if (d < 0)
            d += 256;
        codec.PutByte(5, d & 0xff);
        e = s.rawHandle - last.rawHandle;
        if (e < 0)
            e += 256;
        codec.PutByte(6, e & 0xff);
        d = s.gear - last.gear;
        if (d < 0)
            d += 256;
        codec.PutByte(7, d & 0xff);
        d = s.buttons - last.buttons;
        if (d < 0)
            d += 256;
        codec.PutByte(8, d & 0xff);
        last = s;
        break;
    }
    case 1: {
        d = codec.GetByte(0) + last.gas;
        last.gas = d % 256;
        e = codec.GetByte(1) + last.brake;
        last.brake = e % 256;
        d = codec.GetByte(2);
        e = codec.GetByte(3);
        d += e << 8;
        if (d > 32767)
            d -= 0x10000;
        last.handle += d;
        e = codec.GetByte(4) + last.rawGas;
        last.rawGas = e % 256;
        d = codec.GetByte(5) + last.rawBrake;
        last.rawBrake = d % 256;
        e = codec.GetByte(6) + last.rawHandle;
        last.rawHandle = e % 256;
        d = codec.GetByte(7) + last.gear;
        last.gear = d % 256;
        e = codec.GetByte(8) + last.buttons;
        last.buttons = e % 256;
        int shift = last.buttons & 3;
        if (shift == 3)
            last.shift = -1;
        else
            last.shift = shift;
        last.sideBrake = (last.buttons >> 2) & 1;
        break;
    }
    }
}

/* @implements 0x038604 us PlayerInputProxyEndFrame
   WHAT IT DOES: When recording, flushes the nine packer channels. */
void CPlayerInputProxy::PlayerInputProxyEndFrame()
{
    if (mode == 0) {
        codec.EndFrame(0);
        codec.EndFrame(1);
        codec.EndFrame(2);
        codec.EndFrame(3);
        codec.EndFrame(4);
        codec.EndFrame(5);
        codec.EndFrame(6);
        codec.EndFrame(7);
        codec.EndFrame(8);
    }
}

/* @implements 0x0386a8 us ResetChannels
   WHAT IT DOES: Resets the nine packer channels. */
void CPlayerInputProxy::ResetChannels()
{
    codec.CloseChannel(0);
    codec.CloseChannel(1);
    codec.CloseChannel(2);
    codec.CloseChannel(3);
    codec.CloseChannel(4);
    codec.CloseChannel(5);
    codec.CloseChannel(6);
    codec.CloseChannel(7);
    codec.CloseChannel(8);
}

/* @implements 0x038734 us _ZN17CPlayerInputProxy12SetLastFrameERK10InputFrame
   WHAT IT DOES: Sets the inputs of the last frame (not called in this build). */
void CPlayerInputProxy::SetLastFrame(const InputFrame &f)
{
    last = f;
}
