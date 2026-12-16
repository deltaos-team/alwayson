# ALWΔYS ON

An always-on clock for the Nokia 808 PureView and other Symbian Belle phones.
When the phone sleeps, the screen shows the time, the date and the battery in
thin lines on black. The clock moves a little every minute, so nothing burns
into the screen.

Version 0.9. The package is on the Releases page.

## What it does

* Seven skins in the release package, among them Minimal, Analog and Nixie.
* Works in the phone's low-power display mode.
* A small settings app: pick a skin, turn it on or off. Exit is on the screen.
* Turn it off, or remove the package, and your old sleeping screen comes back.
* Settings are kept on E:.

## Which phones

| Phone | State |
|---|---|
| Nokia 808 PureView, Belle FP2 | tested |
| Other Belle phones | should work, not tested |

You need a phone with an open installer (custom firmware, or a RomPatcher
"Open4All / Install Server" patch): the screensaver part asks for capabilities
that a self-signed package does not get otherwise.

## Install

1. Copy `alwayson_0.9.sis` to the phone and open it.
2. Open ALWΔYS ON from the menu, choose a skin, press TURN ON.

To remove: Settings, Application manager, ALWΔYS ON, Uninstall.

## Build

See the top of `build_sis.sh`. You need a Symbian Qt 4.7 SDK with GCCE and
your own signing certificate. This source has a plain skin set (one dot-font
layout); the skins of the release package are not part of this repository.
`SKIN_DIR` points the build at your own `aoskins.h`.

## License

GPLv3 covers the source code only. The DeltaGrid font and the ΔN1 design © ΔN1. All rights reserved.

ΔN1 team

---
<sub>Nokia, N-Gage and Symbian are trademarks of their respective owners. ΔN1 is not affiliated with them. But we dream about it.</sub>
