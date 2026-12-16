#!/bin/bash
# Build alwayson_0.9.sis from source for Symbian^3 / Anna / Belle.
#
# Requirements (Linux):
#   - a Symbian Qt 4.7 SDK (folder with mkspecs/ and epoc32/) with the GCCE compiler
#     (arm-none-symbianelf-*), elf2e32, rcomp, makesis and signsis on PATH;
#   - your own signing certificate and RSA key (self-signed is fine, but the phone needs an open
#     installer: the binaries ask for PowerMgmt, ReadDeviceData, WriteDeviceData, SwEvent, AllFiles):
#       openssl genrsa -traditional -out mykey.key 2048
#       openssl req -x509 -sha1 -new -key mykey.key -days 3650 -subj "/CN=My Name" -out mycert.cer
#
# Usage:
#   SYMBIAN_SDK=/path/to/sdk GCCE=/path/to/arm-2012.03 SIGN_CERT=mycert.cer SIGN_KEY=mykey.key ./build_sis.sh
# Optional: SYMBIAN_ENV=/path/to/env.sh  BUILD_DIR=./build
#   SKIN_DIR=/path/to/dir  your own skins (aoskins.h) and icon.svg in place of the plain ones
#   QMAKE_ARGS="QMAKE_LINK=/path/to/linker-wrapper"  if your SDK needs one
set -euo pipefail
cd "$(dirname "$0")"
: "${SYMBIAN_SDK:?set SYMBIAN_SDK to the SDK root (the folder with mkspecs/ and epoc32/)}"
: "${GCCE:?set GCCE to the GCCE root (the folder with lib/gcc/arm-none-symbianelf)}"
: "${SIGN_CERT:?set SIGN_CERT to your signing certificate}"
: "${SIGN_KEY:?set SIGN_KEY to your RSA private key}"
SIGN_CERT=$(realpath "$SIGN_CERT"); SIGN_KEY=$(realpath "$SIGN_KEY")
[ -n "${SYMBIAN_ENV:-}" ] && . "$SYMBIAN_ENV"
VER=0,9,0
OUT=$PWD/sis
B=${BUILD_DIR:-$PWD/build}
SDK=$SYMBIAN_SDK
mkdir -p "$B/plugin" "$B/restore" "$B/app" "$OUT"
cp src/common/* src/plugin/* "$B/plugin/"
cp src/common/* src/restore/* "$B/restore/"
cp src/common/* src/app/* "$B/app/"
# SKIN_DIR: a folder with your own aoskins.h (and icon.svg) in place of the plain ones
if [ -n "${SKIN_DIR:-}" ]; then for d in plugin app; do cp "$SKIN_DIR"/aoskins.h "$B/$d/"; done; [ -f "$SKIN_DIR/icon.svg" ] && cp "$SKIN_DIR/icon.svg" "$B/app/"; fi

DEFS="-DUNICODE -D__QT_PRODUCT_INCLUDE_IS_LOWERCASE__ -D__SYMBIAN_STDCPP_SUPPORT__ -D_UNICODE -D__SYMBIAN32__ -D__MARM_INTERWORK__ -D__S60_50__ -D__S60_3X__ -D__SERIES60_3X__ -D__EPOC32__ -D__MARM__ -D__EABI__ -D__MARM_ARMV5__ -D__SUPPORT_CPP_EXCEPTIONS__ -D__GCCE__ -DNDEBUG"
INC="-I. -I$SDK/epoc32/include -I$SDK/epoc32/include/variant -I$SDK/epoc32/include/stdapis -I$SDK/epoc32/include/gcce -I$SDK/epoc32/include/platform -I$SDK/epoc32/include/mw -I$SDK/epoc32/include/platform/mw"
CXX="arm-none-symbianelf-g++ -include $SDK/mkspecs/common/symbian/symbianincludes.h -pipe --include=$SDK/epoc32/include/gcce/gcce.h -march=armv6 -mapcs -mthumb-interwork -nostdinc -c -msoft-float -x c++ -fexceptions -fno-unit-at-a-time -fvisibility-inlines-hidden -Os -Wall -W -Wno-unused-parameter -Wno-unused-function"
LP="-L$SDK/epoc32/release/armv5/udeb/ -L$GCCE/lib/gcc/arm-none-symbianelf/4.6.3/ -L$GCCE/lib/gcc/ -L$GCCE/arm-none-symbianelf/lib/ -L$SDK/epoc32/release/armv5/lib -L$SDK/epoc32/release/armv5/urel"
LIBPATHS="--libpath=$SDK/epoc32/release/armv5/udeb/ --libpath=$GCCE/lib/gcc/arm-none-symbianelf/4.6.3/ --libpath=$SDK/epoc32/release/armv5/lib --libpath=$SDK/epoc32/release/armv5/urel"
# the plugin needs the capabilities of the processes that load it (screensaver.exe, Themes)
PLUGIN_CAPS="PowerMgmt+ReadDeviceData+WriteDeviceData+SwEvent+NetworkServices+LocalServices+ReadUserData+WriteUserData+Location+UserEnvironment"
# the restore tool reads the app's settings file (AllFiles) and writes the screensaver setting
RESTORE_CAPS="ReadDeviceData+WriteDeviceData+AllFiles"

echo "== plugin"
cd "$B/plugin"
$CXX -D__DLL__ $DEFS $INC -o alwayson_plugin.o alwayson_plugin.cpp
LINKAS="alwayson{000a0000}[e6c10a51].dll"
arm-none-symbianelf-ld --target1-abs --no-undefined --nostdlib -Ttext 0x8000 -Tdata 0x400000 --shared --soname "$LINKAS" \
  --entry=_E32Dll -u _E32Dll -o alwayson.sym alwayson_plugin.o $LP \
  -l:edllstub.lib -l:edll.lib -l:usrt2_2.lib -l:dfpaeabi.dso -l:drtaeabi.dso -l:scppnwdl.dso \
  -l:euser.dso -l:ecom.dso -l:ws32.dso -l:fbscli.dso -l:gdi.dso -lsupc++ -lgcc -lgcc_eh
elf2e32 --version=10.0 --sid=0xE6C10A51 --uid1=0x10000079 --uid2=0x10009D8D --uid3=0xE6C10A51 --vid=0 --targettype=PLUGIN \
  --elfinput=./alwayson.sym --output=./alwayson.dll --linkas="$LINKAS" $LIBPATHS --capability=$PLUGIN_CAPS \
  --fpu=softvfp --unfrozen --unpaged --compressionmethod inflate >/dev/null
cpp -nostdinc -undef -I$SDK/epoc32/include -I$SDK/epoc32/include/mw -I$SDK/epoc32/include/platform -I$SDK/epoc32/include/platform/mw alwayson.rss > alwayson.rpp
rcomp -u -s./alwayson.rpp -o./alwayson.rsc >/dev/null
test -s alwayson.dll && test -s alwayson.rsc

echo "== restore tool"
cd "$B/restore"
$CXX $DEFS $INC -o aorestore.o aorestore.cpp
$CXX $DEFS $INC -o aosettings.o aosettings.cpp
LINKAS="aorestore{000a0000}[e6c10a52].exe"
arm-none-symbianelf-ld --target1-abs --no-undefined --nostdlib -Ttext 0x8000 -Tdata 0x400000 --shared --soname "$LINKAS" \
  --entry=_E32Startup -u _E32Startup -o aorestore.sym aorestore.o aosettings.o $LP \
  -l:eexe.lib -l:usrt2_2.lib -l:dfpaeabi.dso -l:drtaeabi.dso -l:scppnwdl.dso \
  -l:euser.dso -l:efsrv.dso -l:centralrepository.dso -lsupc++ -lgcc -lgcc_eh
elf2e32 --version=10.0 --sid=0xE6C10A52 --uid1=0x1000007A --uid2=0x00000000 --uid3=0xE6C10A52 --vid=0 --targettype=EXE \
  --elfinput=./aorestore.sym --output=./aorestore.exe --linkas="$LINKAS" $LIBPATHS --capability=$RESTORE_CAPS \
  --fpu=softvfp --unfrozen --unpaged --heap=0x1000,0x40000 --stack=0x3000 --compressionmethod inflate >/dev/null
test -s aorestore.exe

echo "== app"
cd "$B/app"
qmake -spec "$SDK/mkspecs/symbian-gcce" ICON=ALWAYSON_icon.svg ${QMAKE_ARGS:-} alwayson.pro
cp icon.svg ALWAYSON_icon.svg
# Symbian caches application icons by file name, so a new icon needs a new name.
sed -i 's/ALWAYSON\.mif/ALWAYSON_09.mif/g' Makefile ALWAYSON.rss
rm -f ALWAYSON.exe ALWAYSON.rsc
make >/dev/null
test -f ALWAYSON.exe

echo "== sis"
cd "$B"
cp plugin/alwayson.dll plugin/alwayson.rsc restore/aorestore.exe app/ALWAYSON.exe app/ALWAYSON.rsc \
   app/ALWAYSON_09.mif app/ALWAYSON_reg.rsc .
{
  echo '; ALWΔYS ON. The restore tool runs on removal and puts the old sleeping screen back.'
  echo '&EN'
  echo "#{\"ALWΔYS ON\"},(0xE6C10A50),$VER"
  echo '%{"ΔN1 team"}'
  echo ':"ΔN1 team"'
  echo '[0x20022E6D],0,0,0,{"Symbian^3"}'
  echo '(0x2001E61C),4,7,3,{"Qt"}'
  echo '"alwayson.dll"-"c:\sys\bin\alwayson.dll"'
  echo '"alwayson.rsc"-"c:\resource\plugins\alwayson.rsc"'
  echo '"aorestore.exe"-"c:\sys\bin\aorestore.exe", FR, RR, RW'
  echo '"ALWAYSON.exe"-"c:\sys\bin\ALWAYSON.exe"'
  echo '"ALWAYSON.rsc"-"c:\resource\apps\ALWAYSON.rsc"'
  echo '"ALWAYSON_09.mif"-"c:\resource\apps\ALWAYSON_09.mif"'
  echo '"ALWAYSON_reg.rsc"-"c:\private\10003a3f\import\apps\ALWAYSON_reg.rsc"'
  echo '""-"e:\private\e6c10a50\alwayson.ini", FN'
  echo '""-"e:\private\e6c10a50\alwayson.tmp", FN'
  echo '""-"c:\private\e6c10a50\alwayson.ini", FN'
  echo '""-"c:\private\e6c10a50\alwayson.tmp", FN'
} > alwayson_utf8.pkg
iconv -f UTF-8 -t UTF-16 alwayson_utf8.pkg > alwayson.pkg
makesis alwayson.pkg unsigned.sis >/dev/null
signsis unsigned.sis "$OUT/alwayson_0.9.sis" "$SIGN_CERT" "$SIGN_KEY"
sha256sum "$OUT/alwayson_0.9.sis"
