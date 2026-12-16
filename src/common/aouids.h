// ALWAYS ON - UIDs and the screensaver settings shared by the plugin, the app and the restore tool.
// Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#ifndef AOUIDS_H
#define AOUIDS_H

#define KAoAppUid        0xE6C10A50   // settings app = SIS package UID (owns the private folder)
#define KAoPluginDllUid  0xE6C10A51   // screensaver plugin DLL
#define KAoRestoreUid    0xE6C10A52   // runs on uninstall, puts the old sleeping screen back
#define KAoImplBase      0xE6C10A60   // implementation UID of skin N = KAoImplBase + N (N = 1..KAoSkinCount)
#define KAoSkinCount     7            // must match AoSkinCount in aorender.h and alwayson.rss

// screensaver.exe settings (central repository owned by the screensaver)
#define KAoSsRepository  0x101F8770
#define KAoSsKeyPlugin   0x1          // string "[<implementation uid hex>]"
#define KAoSsKeyType     0x2          // 3 = plugin
#define KAoSsTypePlugin  3

#endif
