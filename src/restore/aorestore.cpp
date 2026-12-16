// ALWAYS ON - restore tool. The installer runs it when ALWAYS ON is removed (and waits for it):
// if ALWAYS ON is the active sleeping screen, the one that was there before is put back.
// No window, no files of its own. Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#include <e32base.h>
#include "aosettings.h"

GLDEF_C TInt E32Main()
    {
    CTrapCleanup* cleanup = CTrapCleanup::New();
    if (!cleanup) return KErrNoMemory;
    AoTurnOff();                // errors are not reported: a failing tool must not block the removal
    // give screensaver.exe a moment to switch plugins, so it lets go of our DLL before the files go
    User::After(3000000);
    delete cleanup;
    return KErrNone;
    }
