// ALWAYS ON - switching the sleeping screen on and off, shared by the settings app and the
// restore tool that runs on uninstall. Plain Symbian C++ (no Qt).
//
// The only thing the plugin needs is which of its implementations the screensaver loads
// (repository 0x101F8770, key 1). Before ALWAYS ON is switched on, the previous values of keys
// 1 and 2 are written to our settings file; switching off puts exactly those values back.
//
// Settings file: E:\private\e6c10a50\alwayson.ini (C: only when there is no E: drive).
//
// Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#ifndef AOSETTINGS_H
#define AOSETTINGS_H

#include <e32base.h>

struct TAoState
    {
    TInt iActiveSkin;       // skin the screensaver uses now, 0 = not ours
    TInt iChosenSkin;       // last skin picked in the app (1..KAoSkinCount)
    TBool iHaveSaved;       // old values are stored
    TBuf<128> iOldPlugin;    // saved key 1
    TInt iOldType;          // saved key 2
    };

// Reads the screensaver settings and our file. Never leaves; on errors fields keep defaults.
void AoReadState(TAoState& aState);

// Selects skin aSkin (1..KAoSkinCount). Saves the old values first if ALWAYS ON was not active.
TInt AoTurnOn(TInt aSkin);

// Puts the saved values back if ALWAYS ON is active (the phone's own default if nothing was saved),
// then forgets them. Does nothing to another screensaver chosen meanwhile in Themes.
TInt AoTurnOff();

// Stores the skin picked in the app while ALWAYS ON is off.
TInt AoSaveChosenSkin(TInt aSkin);

#endif
