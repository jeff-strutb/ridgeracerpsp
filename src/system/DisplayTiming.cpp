/* The display timing settings' object file (retail 0x0992fc to 0x09936c): the base part's
   constructors, which set the default frame layout, and three empty methods. The whole
   object lives in the main loop's file (g_displayTiming). */

struct DisplayTimingSettings {
    DisplayTimingSettings();
    int settings[15];
};

struct CDisplayTiming : DisplayTimingSettings {
    void DisplayTimingSetStub(int a, int b);
    void DisplayTimingEmptyHook();
    void DisplayTimingSecondEmptyHook();
    int resetValue60;
};

/* @implements 0x0992fc us _ZN21DisplayTimingSettingsC2Ev
   WHAT IT DOES: Sets the default settings (base object constructor). */
/* @implements 0x099328 us _ZN21DisplayTimingSettingsC1Ev
   WHAT IT DOES: Same as the base object constructor (complete object constructor). */
DisplayTimingSettings::DisplayTimingSettings()
{
    settings[1] = 248;
    settings[2] = 4;
    settings[3] = 480;
    settings[5] = 128;
    settings[12] = 5;
}

/* @implements 0x099354 us DisplayTimingSetStub
   WHAT IT DOES: Nothing (the setting it takes is not used). */
void CDisplayTiming::DisplayTimingSetStub(int a, int b)
{
}

/* @implements 0x09935c us DisplayTimingEmptyHook
   WHAT IT DOES: Nothing. */
void CDisplayTiming::DisplayTimingEmptyHook()
{
}

/* @implements 0x099364 us DisplayTimingSecondEmptyHook
   WHAT IT DOES: Nothing. */
void CDisplayTiming::DisplayTimingSecondEmptyHook()
{
}
