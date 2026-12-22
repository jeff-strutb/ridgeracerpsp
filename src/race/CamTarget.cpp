/* The replay camera target (retail 0x0828e4 to 0x082970): an out of line constructor and
   the one global target's static construction. */

/* The camera target, the replay display record of ReplayControl.cpp: all view flags on (-1), no
   start view. */
class CCamTarget {
public:
    CCamTarget();
    int clearedAtStart0;
    int flags;
    int startView;
};

/* @implements 0x0828e4 us _ZN10CCamTargetC2Ev
   WHAT IT DOES: Base object constructor: all view flags on, clears the other two words. */
/* @implements 0x0828f8 us _ZN10CCamTargetC1Ev
   WHAT IT DOES: Complete object constructor: the same. */
CCamTarget::CCamTarget()
{
    flags = -1;
    clearedAtStart0 = 0;
    startView = 0;
}

CCamTarget g_replayDisplay;

/* @implements 0x08290c us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global camera target at start up. */
/* @implements 0x082950 us _GLOBAL__I
   WHAT IT DOES: Runs the above. */
