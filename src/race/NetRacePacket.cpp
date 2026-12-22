/* The race packet object file (retail 0x083edc to 0x085344): the messages consoles exchange
   during a wireless race. A car's state is packed into a 28-byte channel packet (position
   and speed as fixed point bit fields, the heading as 16-bit angles, the input flags, and
   a checksum) and unpacked on the other side; the starting grid travels as a type 1 packet,
   timing as types 2 and 3. Packets are sent through the network session (g_netSession) and read
   back from the game packet processor's queues (g_gamePacketProc). After them come the car state
   copies between the race and the packets, and the smoothing of a remote car towards the
   last state received. */

extern "C" {
void QuatToEulerDup(float *out, const void *rot, int n);
void WrapAngleSplitTurn(void *a);
void EulerToQuatDup(void *q, const void *e);
}

/* An angle in radians, wrapped into range by WrapAngleSplitTurn when made. */
union Angle {
    float a;
    Angle() : a(0) {}
    Angle(float r) : a(r) { WrapAngleSplitTurn(this); }
};

/* Three Euler angles and their axis order code, for EulerToQuatDup. */
struct Euler {
    Angle a[3];
    int order;
    Euler()
    {
        a[0] = Angle(0.0f);
        a[1] = Angle(0.0f);
        a[2] = Angle(0.0f);
        order = 0;
    }
    void Set(Angle x, Angle y, Angle z, int o)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        order = o;
    }
};

/* A packet's data type: its queue, the channel and its size (see GamePacketProc.cpp). */
struct PacketInfo {
    int type;
    int ch;
    int size;
};

/* A packet as sent: the header word (the data type in bits 8 to 15, the channel in the
   low byte) and the data. */
struct Packet {
    int header;
    char data[28];
};

extern "C" void DecodePacketHeader(int header, PacketInfo *info);

/* The game packet processor (g_gamePacketProc) and its Get and GetLast. */
struct GamePacketProc;
extern GamePacketProc g_gamePacketProc;
extern "C" int GetPacket(GamePacketProc *p, PacketInfo info, int *id, void *dst)
    __asm__("_ZN14GamePacketProc3GetE10PacketInfoPiPv");
extern "C" int GetLastPacket(GamePacketProc *p, PacketInfo info, int *id, void *dst)
    __asm__("_ZN14GamePacketProc7GetLastE10PacketInfoPiPv");

/* The network session (g_netSession): sends a packet to an address. */
struct CNetSession {
    char pad0[96];
    char self[8];
    int SendGamePacket(const char *to, int header, void *data, int size);
};
extern CNetSession g_netSession;

/* The broadcast address. */
extern char g_broadcastMac[];

struct GridMsg;
class CStartingGridManager {
public:
    int WriteMessage(GridMsg *d);
    void ReadMessage(GridMsg *s);
};

/* A position or velocity vector, and an orientation (a type of its own, so copies of the
   two kinds may be interleaved). */
struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));
struct Rot4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* Vector arithmetic on positions; the results are points (w = 1). */
static inline Vec4 operator*(float t, const Vec4 &v)
{
    Vec4 r;
    r.x = t * v.x;
    r.y = t * v.y;
    r.z = t * v.z;
    r.w = 1.0f;
    return r;
}
static inline Vec4 operator/(const Vec4 &v, float d)
{
    Vec4 r;
    r.x = v.x / d;
    r.y = v.y / d;
    r.z = v.z / d;
    r.w = 1.0f;
    return r;
}
static inline Vec4 operator+(const Vec4 &p, const Vec4 &v)
{
    Vec4 r;
    r.x = p.x + v.x;
    r.y = p.y + v.y;
    r.z = p.z + v.z;
    r.w = 1.0f;
    return r;
}

/* Four bytes copied as one block. */
struct Bytes4 {
    char b[4];
};

/* The parts of a race car read and written here. */
struct CCar {
    char p0[144];
    Vec4 pos;
    Vec4 vel;
    char p176[32];
    Rot4 rot;
    char p224[1520];
    float brake;
    float throttle;
    char p1752[84];
    float boostGauge;
    char p1840[256];
    float rearBottomed;
    int groundClearance;
    int skidState;
    int boostState;
    int lamp;
    int wheelTurn;
    int shiftState;
};

/* A car's state as exchanged between consoles. */
struct CarState {
    float speed;
    float rate;
    float maxSpeed;
    float minSpeed;
    char p16[16];
    int frames;
    bool boosting;
    bool rearBottomed;
    bool skidding;
    bool brake;
    bool throttle;
    bool shifting;
    bool catchUpFast;
    Vec4 pos;
    Vec4 vel;
    Rot4 rot;

    void Set(const Vec4 &p, const Vec4 &v, const Rot4 &r)
    {
        pos = p;
        rot = r;
        vel = v;
    }
    void Get(Vec4 &p, Vec4 &v, Rot4 &r)
    {
        p = pos;
        r = rot;
        v = vel;
    }
    /* A point one velocity step on from p. */
    Vec4 Step(const Vec4 &p)
    {
        Vec4 r;
        r.x = p.x + vel.x;
        r.y = p.y + vel.y;
        r.z = p.z + vel.z;
        r.w = 1.0f;
        return r;
    }
    void FromCar(CCar *car);
    void ApplyToCar(CCar *car);
    void Extrapolate(int t);
    void StepPosition();
};

class CNetRacePacket {
public:
    void SendTimingRequest(int t);
    int TakeTimingReply(int *a, int *b, int *c);
    void SendCarState(unsigned int ch, CarState *car, char *b);
    int ReceiveCarState(unsigned int ch, CarState *car, char *b);
    void SendStartingGrid(CStartingGridManager *g);
    int TakeStartingGrid(CStartingGridManager *g);
    void PackCarState(CarState *st, char *id, char *out);
    int UnpackCarState(char *in, CarState *car, char *b);
    int WriteStartingGrid(CStartingGridManager *g, char *out);
    void ReadStartingGrid(char *in, CStartingGridManager *g);
};

/* @implements 0x083edc us _ZN14CNetRacePacket17SendTimingRequestEi
   WHAT IT DOES: Sends a type 2 (timing request) packet carrying t to this console's own
   session address. */
void CNetRacePacket::SendTimingRequest(int t)
{
    PacketInfo info;
    DecodePacketHeader(0x200, &info);
    g_netSession.SendGamePacket(g_netSession.self, 0x200, &t, info.size);
}

/* @implements 0x083f1c us _ZN14CNetRacePacket15TakeTimingReplyEPiS0_S0_
   WHAT IT DOES: Takes the oldest type 3 (timing reply) packet: its three words go to a, b
   and c. Returns -1 when there is none. */
int CNetRacePacket::TakeTimingReply(int *a, int *b, int *c)
{
    PacketInfo info;
    struct {
        int id;
        int d[3];
    } rec;
    DecodePacketHeader(0x300, &info);
    int r = GetPacket(&g_gamePacketProc, info, &rec.id, rec.d);
    if (r == -1)
        return -1;
    *a = rec.d[0];
    *b = rec.d[1];
    *c = rec.d[2];
    return r;
}

/* @implements 0x083fa8 us _ZN14CNetRacePacket12SendCarStateEjP8CarStatePc
   WHAT IT DOES: Packs a car's state and broadcasts it on channel ch (0 to 7). */
void CNetRacePacket::SendCarState(unsigned int ch, CarState *car, char *b)
{
    Packet pkt;
    PacketInfo info;
    if (ch < 8) {
        pkt.header = ch & 0xff;
        DecodePacketHeader(pkt.header, &info);
        PackCarState(car, b, pkt.data);
        g_netSession.SendGamePacket(g_broadcastMac, pkt.header, pkt.data, sizeof pkt.data);
    }
}

/* @implements 0x084048 us _ZN14CNetRacePacket15ReceiveCarStateEjP8CarStatePc
   WHAT IT DOES: Unpacks the newest car state received on channel ch. Returns the unpack's
   result (0 when the checksum agrees), or -1 when there is no packet. */
int CNetRacePacket::ReceiveCarState(unsigned int ch, CarState *car, char *b)
{
    PacketInfo info;
    struct {
        int id;
        char d[28];
    } rec;
    if (ch >= 8)
        return -1;
    DecodePacketHeader(ch & 0xff, &info);
    if (GetLastPacket(&g_gamePacketProc, info, &rec.id, rec.d) == -1)
        return -1;
    return UnpackCarState(rec.d, car, b);
}

/* @implements 0x0840f4 us _ZN14CNetRacePacket16SendStartingGridEP20CStartingGridManager
   WHAT IT DOES: Broadcasts the starting grid as a type 1 packet. */
void CNetRacePacket::SendStartingGrid(CStartingGridManager *g)
{
    Packet pkt;
    PacketInfo info;
    pkt.header = 0x100;
    WriteStartingGrid(g, pkt.data);
    DecodePacketHeader(pkt.header, &info);
    g_netSession.SendGamePacket(g_broadcastMac, pkt.header, pkt.data, info.size);
}

/* @implements 0x084150 us _ZN14CNetRacePacket16TakeStartingGridEP20CStartingGridManager
   WHAT IT DOES: Takes the oldest starting grid packet into g. Returns -1 when there is
   none. */
int CNetRacePacket::TakeStartingGrid(CStartingGridManager *g)
{
    PacketInfo info;
    struct {
        int id;
        char d[28];
    } rec;
    DecodePacketHeader(0x100, &info);
    int r = GetPacket(&g_gamePacketProc, info, &rec.id, rec.d);
    if (r == -1)
        return -1;
    ReadStartingGrid(rec.d, g);
    return r;
}

/* @implements 0x0841e0 us _ZN14CNetRacePacket12PackCarStateEP8CarStatePcS2_
   WHAT IT DOES: Packs a car state into a 28-byte packet: the sender id (4 bytes); the
   position (x and z offset by 2^21 in 22 bits each, y offset by 120000 and halved in 18
   bits) with two flags (8 bytes); the velocity (x and z times 16 offset by 32768 in 16 bits,
   y times 16 offset by 2048 in 12 bits) with four flags (6 bytes); the orientation as three
   16-bit angles (6 bytes); and the sum of the first 24 bytes as words (4 bytes).
   HOW: the position's flags and the drive flags are variables of their own. The checksum's bound
   is the length written so far in words, p less the start (retail holds the 6 in a register). */
void CNetRacePacket::PackCarState(CarState *st, char *id, char *out)
{
    char *p = out;
    *(Bytes4 *)p = *(Bytes4 *)id;
    p += 4;
    int posFlags = (st->boosting << 1) | st->rearBottomed;
    unsigned int x = (unsigned int)(st->pos.x + 2097152.0f);
    unsigned int z = (unsigned int)(st->pos.z + 2097152.0f);
    unsigned int y = (unsigned int)((st->pos.y + 120000.0f) * 0.5f);
    p[0] = x;
    p[1] = x >> 8;
    p[2] = ((x >> 16) & 0x3f) | ((z & 3) << 6);
    p[3] = z >> 2;
    p[4] = z >> 10;
    p[5] = ((z >> 18) & 0xf) | ((y & 0xf) << 4);
    p[6] = y >> 4;
    p[7] = ((y >> 12) & 0x3f) | ((posFlags & 3) << 6);

    p = out + 12;
    int driveFlags = (st->skidding << 3) | (st->brake << 2) | (st->throttle << 1) | st->shifting;
    unsigned int vx = (unsigned int)(st->vel.x * 16.0f + 32768.0f);
    unsigned int vz = (unsigned int)(st->vel.z * 16.0f + 32768.0f);
    unsigned int vy = (unsigned int)(st->vel.y * 16.0f + 2048.0f);
    p[0] = vx;
    p[1] = vx >> 8;
    p[2] = vz;
    p[3] = vz >> 8;
    p[4] = vy;
    p[5] = ((vy & 0xf00) >> 8) | ((driveFlags & 0xf) << 4);

    p = out + 18;
    float a[3];
    QuatToEulerDup(a, &st->rot, 4);
    unsigned int ax = (short)(a[0] * 10430.378f);
    unsigned int ay = (short)(a[1] * 10430.378f);
    unsigned int az = (short)(a[2] * 10430.378f);
    p[0] = ax;
    p[1] = ax >> 8;
    p[2] = ay;
    p[3] = ay >> 8;
    p[4] = az;
    p[5] = az >> 8;

    p = out + 24;
    int sum = 0;
    unsigned int i = 0;
    do {
        sum += ((int *)out)[i];
        i++;
    } while (i < (p - out) / sizeof(int));
    *(Bytes4 *)p = *(Bytes4 *)&sum;
}

/* Unpacks one velocity component: a biased value in sixteenths. */
template <int Bias> static inline void nrp01UnpackSpeed(float &out, unsigned int v)
{
    out = ((float)v - (float)Bias) * 0.0625f;
}

/* Sums size bytes of data as words, at least one. */
static inline int SumWords(char *data, unsigned int size)
{
    int sum = 0;
    unsigned int i = 0;
    do {
        sum += ((int *)data)[i];
        i++;
    } while (i < size / sizeof(int));
    return sum;
}

/* @implements 0x084580 us _ZN14CNetRacePacket14UnpackCarStateEPcP8CarStateS0_
   WHAT IT DOES: Unpacks a 28-byte car state packet from another console (the inverse of
   PackCarState): the sender id to b; the position (x and z less 2^21, y doubled less 120000)
   and two flags; the velocity (x and z less 32768, y less 2048, all over 16) and four flags;
   the orientation from three 16-bit angles (pi/32768 per step, axis order 4) as a quaternion.
   HOW: the packet is read as plain (signed) chars. A byte used whole is cast to unsigned; a byte
   used in parts is only masked, and its high part keeps its mask and its shift apart (andi, sra)
   because the sign of the byte is still open there. The velocity components are written through
   references (retail holds each address in a register over the conversion). The two middle flags
   go through ints (andi, sltu); the packed flags are unsigned, so their second shift stays a srl of
   its own. The checksum is worked out by a helper given the size in bytes.
   entry: in: 28 bytes as received; b: room for the 4-byte id; exit: car and b filled whatever the
   checksum says; returns 0 when the sum of the first six words agrees with the seventh, else -1 */
int CNetRacePacket::UnpackCarState(char *in, CarState *car, char *b)
{
    char *p = in;
    *(Bytes4 *)b = *(Bytes4 *)p;

    p += 4;
    int x = ((unsigned char)p[0] | ((unsigned char)p[1] << 8) | ((p[2] & 0x3f) << 16)) - 0x200000;
    int z = (((p[2] & 0xc0) >> 6) | ((unsigned char)p[3] << 2) | ((unsigned char)p[4] << 10)
             | ((p[5] & 0xf) << 18)) - 0x200000;
    int y = ((p[5] & 0xf0) >> 4) | ((unsigned char)p[6] << 4) | ((p[7] & 0x3f) << 12);
    unsigned int posFlags = (p[7] & 0xc0) >> 6;
    car->boosting = posFlags >> 1;
    car->rearBottomed = posFlags & 1;
    car->pos.x = (float)x;
    car->pos.z = (float)z;
    car->pos.y = (float)y * 2.0f - 120000.0f;

    p = in + 12;
    unsigned int vx = (unsigned char)p[0] | ((unsigned char)p[1] << 8);
    unsigned int vz = (unsigned char)p[2] | ((unsigned char)p[3] << 8);
    unsigned int vy = (unsigned char)p[4] | ((p[5] & 0xf) << 8);
    unsigned int driveFlags = (p[5] & 0xf0) >> 4;
    car->skidding = driveFlags >> 3;
    int brake = driveFlags & 4;
    int throttle = driveFlags & 2;
    car->brake = brake != 0;
    car->throttle = throttle != 0;
    car->shifting = driveFlags & 1;
    nrp01UnpackSpeed<32768>(car->vel.x, vx);
    nrp01UnpackSpeed<32768>(car->vel.z, vz);
    nrp01UnpackSpeed<2048>(car->vel.y, vy);

    p = in + 18;
    float ax = (short)((unsigned char)p[0] | ((unsigned char)p[1] << 8)) * 9.58738019e-05f;
    float ay = (short)((unsigned char)p[2] | ((unsigned char)p[3] << 8)) * 9.58738019e-05f;
    float az = (short)((unsigned char)p[4] | ((unsigned char)p[5] << 8)) * 9.58738019e-05f;
    Euler e;
    Rot4 q;
    e.Set(Angle(ax), Angle(ay), Angle(az), 4);
    EulerToQuatDup(&q, &e);
    car->rot = q;

    p = in + 24;
    int sum = SumWords(in, p - in);
    return sum == *(int *)p ? 0 : -1;
}

/* @implements 0x084968 us _ZN14CNetRacePacket17WriteStartingGridEP20CStartingGridManagerPc
   WHAT IT DOES: Writes the starting grid's message. (Declared here as returning the copy's
   int, which the caller ignores; the void spelling changes the caller's schedule.) */
int CNetRacePacket::WriteStartingGrid(CStartingGridManager *g, char *out)
{
    return g->WriteMessage((GridMsg *)out);
}

/* @implements 0x084988 us _ZN14CNetRacePacket16ReadStartingGridEPcP20CStartingGridManager
   WHAT IT DOES: Reads a starting grid message into g. */
void CNetRacePacket::ReadStartingGrid(char *in, CStartingGridManager *g)
{
    g->ReadMessage((GridMsg *)in);
}

/* @implements 0x0849a4 us _ZN8CarState7FromCarEP4CCar
   WHAT IT DOES: Takes a car's state for sending: position, velocity, orientation, and six
   flags from its controls (whether each is engaged). */
void CarState::FromCar(CCar *car)
{
    Set(car->pos, car->vel, car->rot);
    if (car->boostState == 1)
        boosting = 1;
    else
        boosting = 0;
    if (car->rearBottomed < 0.01f)
        rearBottomed = 0;
    else
        rearBottomed = 1;
    if (car->skidState)
        skidding = 1;
    else
        skidding = 0;
    if (car->brake < 0.01f)
        brake = 0;
    else
        brake = 1;
    if (car->throttle < 0.01f)
        throttle = 0;
    else
        throttle = 1;
    if (car->shiftState)
        shifting = 1;
    else
        shifting = 0;
}

/* @implements 0x084ad0 us _ZN8CarState10ApplyToCarEP4CCar
   WHAT IT DOES: Applies a received state to a car: position, velocity, orientation, and the
   controls from the six flags. */
void CarState::ApplyToCar(CCar *car)
{
    Get(car->pos, car->vel, car->rot);
    if (boosting)
        car->boostGauge = 100.0f;
    else
        car->boostGauge = 0;
    if (rearBottomed)
        car->rearBottomed = 1.0f;
    else
        car->rearBottomed = 0;
    if (skidding)
        car->skidState = 1;
    else
        car->skidState = 0;
    if (brake)
        car->brake = 1.0f;
    else
        car->brake = 0;
    if (throttle)
        car->throttle = 1.0f;
    else
        car->throttle = 0;
    if (shifting)
        car->shiftState = 1;
    else
        car->shiftState = 0;
}

/* @implements 0x084bd8 us _ZN8CarState11ExtrapolateEi
   WHAT IT DOES: Moves the state's position ahead by the velocity over n frames (the velocity
   is per 16 units of time, 50 frames to the unit; a negative n counts as 0), and clears the
   frame counter. */
void CarState::Extrapolate(int n)
{
    if (n < 0)
        n = 0;
    float t = n / 50.0f;
    frames = 0;
    Vec4 p;
    p = pos + t * vel / 16.0f;
    pos = p;
}

/* @implements 0x084c88 us _ZN8CarState12StepPositionEv
   WHAT IT DOES: Moves the state's position on by one step of its velocity. */
void CarState::StepPosition()
{
    pos = Step(pos);
}

/* @implements 0x085320 us NetRacePacketEmptyName1
   WHAT IT DOES: Returns an empty name (debug text compiled out). */
const char *NetRacePacketEmptyName1()
{
    return "";
}

/* @implements 0x08532c us NetRacePacketEmptyName2
   WHAT IT DOES: Returns an empty name (debug text compiled out). */
const char *NetRacePacketEmptyName2()
{
    return "";
}

/* @implements 0x085338 us NetRacePacketEmptyName3
   WHAT IT DOES: Returns an empty name (debug text compiled out). */
const char *NetRacePacketEmptyName3()
{
    return "";
}
