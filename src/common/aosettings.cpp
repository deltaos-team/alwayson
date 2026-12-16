// ALWAYS ON - see aosettings.h. Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#include "aosettings.h"
#include "aouids.h"
#include <f32file.h>
#include <centralrepository.h>

_LIT(KAoDirE, "E:\\private\\e6c10a50\\");
_LIT(KAoDirC, "C:\\private\\e6c10a50\\");
_LIT(KAoIniName, "alwayson.ini");
_LIT(KAoTmpName, "alwayson.tmp");

// ---------------------------------------------------------------- screensaver repository

// "[E6C10A63]" -> 3, anything else -> 0
static TInt AoSkinOf(const TDesC& aPlugin)
    {
    TInt s = aPlugin.Locate('[');
    if (s < 0) return 0;
    TPtrC hex = aPlugin.Mid(s + 1);
    const TInt e = hex.Locate(']');
    if (e > 0) hex.Set(hex.Left(e));
    TLex lx(hex);
    TUint32 uid = 0;
    if (lx.Val(uid, EHex) != KErrNone || !lx.Eos()) return 0;
    if (uid > KAoImplBase && uid <= KAoImplBase + KAoSkinCount) return (TInt)(uid - KAoImplBase);
    return 0;
    }

static TInt AoReadSs(TDes& aPlugin, TInt& aType)
    {
    aPlugin.Zero();
    aType = KAoSsTypePlugin;
    CRepository* rep = NULL;
    TRAPD(err, rep = CRepository::NewL(TUid::Uid(KAoSsRepository)));
    if (err != KErrNone) return err;
    err = rep->Get(KAoSsKeyPlugin, aPlugin);
    if (err == KErrNone) err = rep->Get(KAoSsKeyType, aType);
    delete rep;
    return err;
    }

static TInt AoWriteSs(const TDesC& aPlugin, TInt aType)
    {
    CRepository* rep = NULL;
    TRAPD(err, rep = CRepository::NewL(TUid::Uid(KAoSsRepository)));
    if (err != KErrNone) return err;
    TBuf<128> oldPlugin;
    const TInt rerr = rep->Get(KAoSsKeyPlugin, oldPlugin);
    err = rep->Set(KAoSsKeyPlugin, aPlugin);
    if (err == KErrNone)
        {
        err = rep->Set(KAoSsKeyType, aType);
        if (err != KErrNone && rerr == KErrNone) rep->Set(KAoSsKeyPlugin, oldPlugin);   // never half-switched
        }
    delete rep;
    return err;
    }

// back to the phone's own defaults (the stock sleeping screen) when nothing was saved
static TInt AoResetSs()
    {
    CRepository* rep = NULL;
    TRAPD(err, rep = CRepository::NewL(TUid::Uid(KAoSsRepository)));
    if (err != KErrNone) return err;
    err = rep->Reset(KAoSsKeyPlugin);
    if (err == KErrNone) err = rep->Reset(KAoSsKeyType);
    delete rep;
    return err;
    }

// ---------------------------------------------------------------- our settings file

static TBool AoHasDriveE(RFs& aFs)
    {
    TDriveInfo di;
    return aFs.Drive(di, EDriveE) == KErrNone && di.iType != EMediaNotPresent && di.iType != EMediaUnknown;
    }

struct TAoFile
    {
    TInt iSkin;
    TBool iSaved;
    TBuf<128> iOldPlugin;
    TInt iOldType;
    };

static void AoDefaults(TAoFile& aF)
    {
    aF.iSkin = 1; aF.iSaved = EFalse; aF.iOldPlugin.Zero(); aF.iOldType = KAoSsTypePlugin;
    }

// value of "key=" on its own line, empty if missing
static TPtrC8 AoValue(const TDesC8& aBuf, const TDesC8& aKey)
    {
    TInt pos = 0;
    while (pos < aBuf.Length())
        {
        TPtrC8 rest = aBuf.Mid(pos);
        const TInt nl = rest.Locate('\n');
        TPtrC8 line = nl >= 0 ? rest.Left(nl) : rest;
        pos += nl >= 0 ? nl + 1 : rest.Length();
        if (line.Length() > 0 && line[line.Length() - 1] == '\r') line.Set(line.Left(line.Length() - 1));
        if (line.Length() > aKey.Length() && line.Left(aKey.Length()) == aKey && line[aKey.Length()] == '=')
            return line.Mid(aKey.Length() + 1);
        }
    return TPtrC8();
    }

static TInt AoInt(const TDesC8& aVal, TInt aDefault)
    {
    TLex8 lx(aVal);
    TInt v = 0;
    return (aVal.Length() && lx.Val(v) == KErrNone) ? v : aDefault;
    }

static void AoLoad(RFs& aFs, TAoFile& aF)
    {
    AoDefaults(aF);
    TFileName path;
    TBuf8<256> buf;
    const TDesC* dirs[2] = { &KAoDirE, &KAoDirC };
    for (TInt i = 0; i < 2; i++)
        {
        path = *dirs[i]; path.Append(KAoIniName);
        RFile f;
        if (f.Open(aFs, path, EFileRead | EFileShareReadersOnly) != KErrNone) continue;
        const TInt err = f.Read(buf);
        f.Close();
        if (err == KErrNone) break;
        buf.Zero();
        }
    const TInt skin = AoInt(AoValue(buf, _L8("skin")), 1);
    aF.iSkin = (skin >= 1 && skin <= KAoSkinCount) ? skin : 1;
    aF.iSaved = AoInt(AoValue(buf, _L8("saved")), 0) == 1;
    aF.iOldPlugin.Copy(AoValue(buf, _L8("old_plugin")).Left(128));
    aF.iOldType = AoInt(AoValue(buf, _L8("old_type")), KAoSsTypePlugin);
    }

static TInt AoStoreIn(RFs& aFs, const TAoFile& aF, const TDesC& dir, const TDesC& aOther);

// written to a temporary file first, then renamed: never a half-written settings file
static TInt AoStore(RFs& aFs, const TAoFile& aF)
    {
    TInt err = KErrNotReady;
    if (AoHasDriveE(aFs)) err = AoStoreIn(aFs, aF, KAoDirE, KAoDirC);
    if (err != KErrNone) err = AoStoreIn(aFs, aF, KAoDirC, KAoDirE);    // E: missing or busy (USB mass storage)
    return err;
    }

static TInt AoStoreIn(RFs& aFs, const TAoFile& aF, const TDesC& dir, const TDesC& aOther)
    {
    TInt err = aFs.MkDirAll(dir);
    if (err != KErrNone && err != KErrAlreadyExists) return err;
    TBuf8<256> buf;
    TBuf8<128> old8; old8.Copy(aF.iOldPlugin);
    buf.Format(_L8("skin=%d\r\nsaved=%d\r\nold_plugin=%S\r\nold_type=%d\r\n"), aF.iSkin, aF.iSaved ? 1 : 0, &old8, aF.iOldType);
    TFileName tmp(dir); tmp.Append(KAoTmpName);
    TFileName ini(dir); ini.Append(KAoIniName);
    RFile f;
    err = f.Replace(aFs, tmp, EFileWrite);
    if (err != KErrNone) return err;
    err = f.Write(buf);
    if (err == KErrNone) err = f.Flush();
    f.Close();
    if (err == KErrNone) err = aFs.Replace(tmp, ini);
    if (err != KErrNone) { aFs.Delete(tmp); return err; }
    TFileName other(aOther); other.Append(KAoIniName);
    aFs.Delete(other);                          // only one copy, never a stale one on the other drive
    return KErrNone;
    }

// ---------------------------------------------------------------- public

void AoReadState(TAoState& aState)
    {
    aState.iActiveSkin = 0;
    aState.iChosenSkin = 1;
    aState.iHaveSaved = EFalse;
    aState.iOldPlugin.Zero();
    aState.iOldType = KAoSsTypePlugin;
    TBuf<128> plugin;
    TInt type = 0;
    if (AoReadSs(plugin, type) == KErrNone && type == KAoSsTypePlugin) aState.iActiveSkin = AoSkinOf(plugin);
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    TAoFile f;
    AoLoad(fs, f);
    fs.Close();
    aState.iChosenSkin = aState.iActiveSkin ? aState.iActiveSkin : f.iSkin;
    aState.iHaveSaved = f.iSaved;
    aState.iOldPlugin = f.iOldPlugin;
    aState.iOldType = f.iOldType;
    }

TInt AoTurnOn(TInt aSkin)
    {
    if (aSkin < 1 || aSkin > KAoSkinCount) return KErrArgument;
    RFs fs;
    TInt err = fs.Connect();
    if (err != KErrNone) return err;
    TAoFile f;
    AoLoad(fs, f);
    TBuf<128> plugin;
    TInt type = KAoSsTypePlugin;
    err = AoReadSs(plugin, type);
    if (err == KErrNone && !AoSkinOf(plugin))
        {
        // not ours now: remember what to go back to (written before anything is changed)
        f.iSaved = ETrue;
        f.iOldPlugin = plugin;
        f.iOldType = type;
        }
    f.iSkin = aSkin;
    if (err == KErrNone) err = AoStore(fs, f);
    fs.Close();
    if (err != KErrNone) return err;
    TBuf<16> mine;
    mine.Format(_L("[%08X]"), KAoImplBase + aSkin);
    return AoWriteSs(mine, KAoSsTypePlugin);
    }

TInt AoTurnOff()
    {
    RFs fs;
    TInt err = fs.Connect();
    if (err != KErrNone) return err;
    TAoFile f;
    AoLoad(fs, f);
    TBuf<128> plugin;
    TInt type = KAoSsTypePlugin;
    err = AoReadSs(plugin, type);
    if (err == KErrNone && AoSkinOf(plugin))
        {
        if (f.iSaved && !AoSkinOf(f.iOldPlugin)) err = AoWriteSs(f.iOldPlugin, f.iOldType);
        else err = AoResetSs();
        }
    if (err == KErrNone && f.iSaved)
        {
        f.iSaved = EFalse;
        f.iOldPlugin.Zero();
        f.iOldType = KAoSsTypePlugin;
        err = AoStore(fs, f);
        }
    fs.Close();
    return err;
    }

TInt AoSaveChosenSkin(TInt aSkin)
    {
    if (aSkin < 1 || aSkin > KAoSkinCount) return KErrArgument;
    RFs fs;
    TInt err = fs.Connect();
    if (err != KErrNone) return err;
    TAoFile f;
    AoLoad(fs, f);
    f.iSkin = aSkin;
    err = AoStore(fs, f);
    fs.Close();
    return err;
    }
