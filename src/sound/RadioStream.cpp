/* The radio DJ's stream player object file (retail 0x0f970c to 0x0f99c8). The 8 byte object
   pairs two voice channels (the primary, whose end ends the stream, and the secondary) (AvPlayerManager.cpp's CVoice) that play a script's sound file
   together; most of its stream controls are empty in the retail build and report success. */

/* The voice channel and the voice manager (src/sound/Voice.cpp). */
class CVoice {
public:
    CVoice();
    int KeyOnHandle(unsigned short bank, unsigned short tone);
    int KeyOff();
    int IsFinished();
    char data[36];
};
struct CVoiceMgr {
    static int SetPauseOn();
    static int SetPauseOff();
};

extern char g_radioInterface[];

namespace Radio {

/* The DJ interface (RadioInterface.cpp). */
class CInterface {
public:
    int GetVoiceBank();
};

class CStream {
public:
    CStream();
    ~CStream();
    int LoadFile(int table, int file);
    int Start();
    void Stop();
    int Pause();
    int Resume();
    int SetupChannel(int ch, int b);
    int SelectChannel(int ch);
    int IsFinished();
    int IsReady();
    int TakePreload(int file, int r);
    int HasPreload();
    int GetPreload(int file);

    CVoice *primary;
    CVoice *secondary;
};

/* @implements 0x0f970c us _ZN5Radio7CStreamC2Ev
   WHAT IT DOES: Creates the two voice channels (base object constructor). */
/* @implements 0x0f9778 us _ZN5Radio7CStreamC1Ev
   WHAT IT DOES: The same, complete object constructor. */
CStream::CStream()
{
    primary = new CVoice;
    secondary = new CVoice;
}

/* @implements 0x0f97e4 us _ZN5Radio7CStreamD2Ev
   WHAT IT DOES: Deletes the two voice channels (base object destructor). */
/* @implements 0x0f9844 us _ZN5Radio7CStreamD1Ev
   WHAT IT DOES: The same, complete object destructor. */
CStream::~CStream()
{
    if (primary)
        delete primary;
    primary = 0;
    if (secondary)
        delete secondary;
    secondary = 0;
}

/* @implements 0x0f98a4 us _ZN5Radio7CStream8LoadFileEii
   WHAT IT DOES: Loads a sound file of the voice bank in use into both voice channels. */
int CStream::LoadFile(int table, int file)
{
    unsigned short bank = ((CInterface *)g_radioInterface)->GetVoiceBank();
    secondary->KeyOnHandle(bank, file);
    return primary->KeyOnHandle(bank, file);
}

/* @implements 0x0f990c us _ZN5Radio7CStream5StartEv
   WHAT IT DOES: Starting the stream: nothing to do, returns 0. */
int CStream::Start()
{
    return 0;
}

/* @implements 0x0f9914 us _ZN5Radio7CStream4StopEv
   WHAT IT DOES: Stops both voice channels. */
void CStream::Stop()
{
    secondary->KeyOff();
    primary->KeyOff();
}

/* @implements 0x0f9944 us _ZN5Radio7CStream5PauseEv
   WHAT IT DOES: Pauses the voice output. */
int CStream::Pause()
{
    return CVoiceMgr::SetPauseOn();
}

/* @implements 0x0f9960 us _ZN5Radio7CStream6ResumeEv
   WHAT IT DOES: Resumes the voice output. */
int CStream::Resume()
{
    return CVoiceMgr::SetPauseOff();
}

/* @implements 0x0f997c us _ZN5Radio7CStream12SetupChannelEii
   WHAT IT DOES: Setting up a stream channel: nothing to do, returns 0. */
int CStream::SetupChannel(int ch, int b)
{
    return 0;
}

/* @implements 0x0f9984 us _ZN5Radio7CStream13SelectChannelEi
   WHAT IT DOES: Choosing a stream channel: nothing to do, returns 0. */
int CStream::SelectChannel(int ch)
{
    return 0;
}

/* @implements 0x0f998c us _ZN5Radio7CStream10IsFinishedEv
   WHAT IT DOES: Tells whether the first voice channel has finished. */
int CStream::IsFinished()
{
    return primary->IsFinished();
}

/* @implements 0x0f99a8 us _ZN5Radio7CStream7IsReadyEv
   WHAT IT DOES: Tells whether the stream is ready: always 1. */
int CStream::IsReady()
{
    return 1;
}

/* @implements 0x0f99b0 us _ZN5Radio7CStream11TakePreloadEii
   WHAT IT DOES: Taking a preloaded file: nothing to do, returns 0. */
int CStream::TakePreload(int file, int r)
{
    return 0;
}

/* @implements 0x0f99b8 us _ZN5Radio7CStream10HasPreloadEv
   WHAT IT DOES: Tells whether files are preloaded: always 0. */
int CStream::HasPreload()
{
    return 0;
}

/* @implements 0x0f99c0 us _ZN5Radio7CStream10GetPreloadEi
   WHAT IT DOES: The preloaded copy of a file: always 0 (none). */
int CStream::GetPreload(int file)
{
    return 0;
}

}
