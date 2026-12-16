# ALWΔYS ON - settings app. Qt 4.7 SDK for Symbian^3 (Anna / Belle).
TEMPLATE = app
TARGET = ALWAYSON
VERSION = 0.9.0
QT += core gui
CONFIG += release

HEADERS += aorender.h aosettings.h aouids.h
SOURCES += main.cpp aosettings.cpp

symbian {
    TARGET.UID3 = 0xE6C10A50
    # ReadDeviceData and WriteDeviceData are needed to read and change the sleeping screen
    # setting (repository 0x101F8770). They are not user grantable: see README.
    TARGET.CAPABILITY = ReadDeviceData WriteDeviceData
    TARGET.EPOCSTACKSIZE = 0x8000
    TARGET.EPOCHEAPSIZE = 0x20000 0x800000
    QMAKE_ELF2E32_FLAGS -= --compressionmethod bytepair
    QMAKE_ELF2E32_FLAGS += --compressionmethod inflate
    DEPLOYMENT.display_name = ALWΔYS ON
    INCLUDEPATH += $$MW_LAYER_SYSTEMINCLUDE
    LIBS += -lefsrv -lcentralrepository
}
