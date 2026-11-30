QT += core gui svg widgets multimedia concurrent
TEMPLATE = lib
TARGET = BarCat
VERSION = 1.0.0
CONFIG += c++20 shared
DEFINES += BARCAT_BUILD
INCLUDEPATH += include
HEADERS += include/barcat.h include/barcatprinter.h src/rs.h src/crc.h include/barcatscanner.h
SOURCES += src/barcat.cpp src/barcatscanner.cpp
android|ios: SOURCES += src/barcatprinter_mobile.cpp
else {
 QT += printsupport
 SOURCES += src/barcatprinter.cpp
}

ios {
 CONFIG -= shared
 CONFIG += staticlib
 DEFINES -= BARCAT_BUILD
 DEFINES += BARCAT_STATIC
}

# Optional SDK output directory for CI and external consumers.
!isEmpty(BARCAT_OUTPUT_DIR): DESTDIR = $$BARCAT_OUTPUT_DIR
