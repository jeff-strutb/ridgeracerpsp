/* Two readers of the screen fade's state words (retail 0x0ea894 to 0x0ea8b4), with an empty
   hook at the start. The fade words live in the bss next to the fade colour (FadeColourState.c). */

extern int g_secondViewInUse;            /* a fade state word, read by SecondViewInUse */
extern int g_fadeUnusedState;            /* a fade state word, read by GetFadeUnusedState */

/* @implements 0x0ea894 us PictureFadeUpdate
   WHAT IT DOES: An empty hook that does nothing. */
void PictureFadeUpdate(void)
{
}

/* @implements 0x0ea89c us GetFadeUnusedState
   WHAT IT DOES: Returns the fade state word g_fadeUnusedState. */
int GetFadeUnusedState(void)
{
    return g_fadeUnusedState;
}

/* @implements 0x0ea8a8 us SecondViewInUse
   WHAT IT DOES: Returns the fade state word g_secondViewInUse. */
int SecondViewInUse(void)
{
    return g_secondViewInUse;
}
