QT += core gui widgets multimedia concurrent
CONFIG += c++20
TEMPLATE = app
TARGET = barcat_scanner
INCLUDEPATH += ../include
SOURCES += main.cpp
FORMS += scanner.ui
# Укажите каталог собранной библиотеки при вызове qmake: BARCAT_LIBDIR=...
isEmpty(BARCAT_LIBDIR): BARCAT_LIBDIR = $$PWD/..
LIBS += -L$$BARCAT_LIBDIR -lBarCat

ios {
 DEFINES += BARCAT_STATIC
 QT += svg
 QMAKE_INFO_PLIST = $$PWD/Info.plist
}
