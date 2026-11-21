// Wall-clock host services in their own translation unit: windows.h and the
// Arduino headers disagree about the 'boolean' typedef on this toolchain,
// so the two never meet in the same source file.
#include <windows.h>

// api/Common.h declares these with C linkage.
extern "C" {

// GetTickCount wraps after ~49 days; irrelevant for a simulator session.
// (GetTickCount64 needs a newer MinGW headers set than this toolchain.)
unsigned long millis(void)
{
    static const DWORD bootTick = GetTickCount();
    return (unsigned long) (GetTickCount() - bootTick);
}

void delay(unsigned long ms)
{
    Sleep(ms);
}

void yield(void)
{
    // Nothing to yield to on the host.
}

}  // extern "C"
