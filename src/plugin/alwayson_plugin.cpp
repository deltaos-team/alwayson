// ALWAYS ON - always-on screen for the Nokia 808 / Symbian Belle.
// A classic S60 screensaver ECom plugin: interface 0x101F87F8 (CScreensaverPluginInterfaceDefinition),
// loaded by screensaver.exe and by Themes (for Name()). One implementation per skin, so a skin is
// chosen by selecting its implementation in the screensaver settings (Themes or the ALWAYS ON app).
//
// Fail-safe rules: nothing here may leave or panic into the host. Only NewL may leave (the host traps
// it); Draw traps everything and leaves the screen black when it cannot draw. The plugin reads and writes no files.
//
// Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#include <e32base.h>
#include <e32std.h>
#include <e32property.h>
#include <w32std.h>
#include <fbs.h>
#include <ecom/implementationproxy.h>
#include <hwrmpowerstatesdkpskeys.h>
#include <screensaverpluginintdef.h>
#include "aouids.h"
#include "aorender.h"

static const TInt KAoRefreshSeconds = 15;   // the minute changes at most this late

class CAlwaysOn : public CScreensaverPluginInterfaceDefinition
    {
public:
    static CAlwaysOn* NewL(TInt aSkin);
    ~CAlwaysOn();
    TInt InitializeL(MScreensaverPluginHost* aHost);
    TInt Draw(CWindowGc& aGc);
    const TDesC16& Name() const;
    TInt HandleScreensaverEventL(TScreensaverEvent aEvent, TAny* aData);
private:
    explicit CAlwaysOn(TInt aSkin);
    void DoDrawL(CWindowGc& aGc);
    void SetupHost();
private:
    MScreensaverPluginHost* iHost;
    CFbsBitmap* iBmp;
    TSize iBmpSize;
    TInt iSkin;
    TBuf<40> iName;
    };

CAlwaysOn::CAlwaysOn(TInt aSkin) : iHost(NULL), iBmp(NULL), iSkin(aSkin)
    {
    // "ALWΔYS ON · Minimal": the name Themes shows
    iName.Append(_L("ALW\x0394YS ON \x00B7 "));
    TPtrC8 n8((const TUint8*)aoSkinName(aSkin));
    TBuf<12> n;
    n.Copy(n8.Left(12));
    if (n.Length() > 1)
        {
        TPtr tail = n.MidTPtr(1);
        tail.LowerCase();
        }
    iName.Append(n);
    }

CAlwaysOn* CAlwaysOn::NewL(TInt aSkin)
    {
    return new (ELeave) CAlwaysOn(aSkin);
    }

CAlwaysOn::~CAlwaysOn()
    {
    delete iBmp;
    }

void CAlwaysOn::SetupHost()
    {
    if (!iHost) return;
    iHost->OverrideStandardIndicators();
    iHost->SetRefreshTimerValue(KAoRefreshSeconds * 1000000);
    }

TInt CAlwaysOn::InitializeL(MScreensaverPluginHost* aHost)
    {
    iHost = aHost;
    SetupHost();
    return KErrNone;
    }

const TDesC16& CAlwaysOn::Name() const
    {
    return iName;
    }

TInt CAlwaysOn::HandleScreensaverEventL(TScreensaverEvent aEvent, TAny* /*aData*/)
    {
    if (aEvent == EScreensaverEventStarting)
        {
        SetupHost();
        }
    else if (aEvent == EScreensaverEventDisplayChanged)
        {
        delete iBmp;            // re-created at the new size by the next Draw
        iBmp = NULL;
        }
    return KErrNone;
    }

TInt CAlwaysOn::Draw(CWindowGc& aGc)
    {
    TRAPD(err, DoDrawL(aGc));
    if (err != KErrNone)
        {
        // cannot draw: black screen, never an error into the host
        aGc.SetBrushColor(TRgb(0, 0, 0));
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.Clear();
        }
    return KErrNone;
    }

void CAlwaysOn::DoDrawL(CWindowGc& aGc)
    {
    TRect rect;
    TBool have = EFalse;
    if (iHost)
        {
        TScreensaverDisplayInfo di;
        di.iSize = sizeof(TScreensaverDisplayInfo);
        di.iParent = NULL;
        if (iHost->DisplayInfo(&di) == KErrNone && !di.iRect.IsEmpty()) { rect = di.iRect; have = ETrue; }
        }
    if (!have)
        {
        CGraphicsDevice* dev = aGc.Device();
        if (!dev) User::Leave(KErrNotReady);
        rect = TRect(dev->SizeInPixels());
        }
    const TSize sz = rect.Size();
    if (sz.iWidth < 64 || sz.iHeight < 64 || sz.iWidth > 2048 || sz.iHeight > 2048) User::Leave(KErrArgument);

    if (!iBmp || iBmpSize != sz)
        {
        delete iBmp; iBmp = NULL;
        CFbsBitmap* b = new (ELeave) CFbsBitmap;
        CleanupStack::PushL(b);
        User::LeaveIfError(b->Create(sz, EColor64K));
        CleanupStack::Pop(b);
        iBmp = b; iBmpSize = sz;
        }

    AoState st;
    Mem::FillZ(&st, sizeof(st));
    TTime now; now.HomeTime();
    const TDateTime dt = now.DateTime();
    st.hh = dt.Hour(); st.mm = dt.Minute();
    st.day = dt.Day() + 1; st.month = dt.Month() + 1;
    st.wday = now.DayNoInWeek();                    // 0 = Monday
    st.dayOfYear = now.DayNoInYear();
    st.minuteOfDay = st.hh * 60 + st.mm;
    st.skin = iSkin;
    TInt level = -1, chg = -1;
    const TInt e1 = RProperty::Get(KPSUidHWRMPowerState, KHWRMBatteryLevel, level);
    const TInt e2 = RProperty::Get(KPSUidHWRMPowerState, KHWRMChargingStatus, chg);
    st.battPct = (e1 == KErrNone && level >= 0 && level <= 7) ? level * 100 / 7 : -1;     // same 7 steps as the home screen
    st.charging = (e2 == KErrNone && (chg == EChargingStatusCharging || chg == EChargingStatusAlmostComplete
                                      || chg == EChargingStatusChargingContinued)) ? 1 : 0;

    iBmp->BeginDataAccess();
    ao_u16* px = (ao_u16*)iBmp->DataAddress();
    const TInt stride = CFbsBitmap::ScanLineLength(sz.iWidth, EColor64K) / 2;
    if (px) aoRender(px, sz.iWidth, sz.iHeight, stride, AoOrAuto, st, NULL);
    iBmp->EndDataAccess(EFalse);
    if (!px) User::Leave(KErrBadHandle);

    aGc.BitBlt(rect.iTl, iBmp);

    if (iHost)
        {
        // low-power display mode: the host snapshots the screen after this draw and keeps the whole
        // screen in its most power-saving mode (few colours: every skin is 1-bit-per-channel safe).
        // A refusal just leaves the normal mode: nothing to do.
        TScreensaverPartialMode pm;
        Mem::FillZ(&pm, sizeof(pm));
        pm.iType = EPartialModeTypeMostPowerSaving;
        pm.iBpp = 0;
        iHost->SetActiveDisplayArea(rect, pm);
        }
    }

// ---- ECom: one implementation per skin
static CScreensaverPluginInterfaceDefinition* NewSkin1L() { return CAlwaysOn::NewL(1); }
static CScreensaverPluginInterfaceDefinition* NewSkin2L() { return CAlwaysOn::NewL(2); }
static CScreensaverPluginInterfaceDefinition* NewSkin3L() { return CAlwaysOn::NewL(3); }
static CScreensaverPluginInterfaceDefinition* NewSkin4L() { return CAlwaysOn::NewL(4); }
static CScreensaverPluginInterfaceDefinition* NewSkin5L() { return CAlwaysOn::NewL(5); }
static CScreensaverPluginInterfaceDefinition* NewSkin6L() { return CAlwaysOn::NewL(6); }
static CScreensaverPluginInterfaceDefinition* NewSkin7L() { return CAlwaysOn::NewL(7); }

const TImplementationProxy KAoImplementationTable[] =
    {
    IMPLEMENTATION_PROXY_ENTRY(KAoImplBase + 1, NewSkin1L),
    IMPLEMENTATION_PROXY_ENTRY(KAoImplBase + 2, NewSkin2L),
    IMPLEMENTATION_PROXY_ENTRY(KAoImplBase + 3, NewSkin3L),
    IMPLEMENTATION_PROXY_ENTRY(KAoImplBase + 4, NewSkin4L),
    IMPLEMENTATION_PROXY_ENTRY(KAoImplBase + 5, NewSkin5L),
    IMPLEMENTATION_PROXY_ENTRY(KAoImplBase + 6, NewSkin6L),
    IMPLEMENTATION_PROXY_ENTRY(KAoImplBase + 7, NewSkin7L)
    };

EXPORT_C const TImplementationProxy* ImplementationGroupProxy(TInt& aTableCount)
    {
    aTableCount = sizeof(KAoImplementationTable) / sizeof(TImplementationProxy);
    return KAoImplementationTable;
    }
