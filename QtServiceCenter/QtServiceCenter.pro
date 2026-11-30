QT += widgets sql
CONFIG += c++20
TEMPLATE = app
TARGET = QtServiceCenter
SOURCES += main.cpp mainwindow.cpp database.cpp tableprinter.cpp
HEADERS += mainwindow.h database.h tableprinter.h
FORMS += mainwindow.ui
!android:!ios {
 QT += printsupport
 DEFINES += SC_PRINT
}

SOURCES += language.cpp aboutdialog.cpp
HEADERS += language.h aboutdialog.h
FORMS += aboutdialog.ui
TRANSLATIONS += translations/qtservicecenter_ru.ts
CONFIG += lrelease embed_translations
QM_FILES_RESOURCE_PREFIX = /i18n

SOURCES += settingsdialog.cpp appsettings.cpp
HEADERS += settingsdialog.h appsettings.h
FORMS += settingsdialog.ui

SOURCES += statisticsdialog.cpp
HEADERS += statisticsdialog.h
FORMS += statisticsdialog.ui

SOURCES += warehousewindow.cpp
HEADERS += warehousewindow.h
FORMS += warehousewindow.ui

SOURCES += warehousemanager.cpp
HEADERS += warehousemanager.h

SOURCES += warehousehistorywindow.cpp
HEADERS += warehousehistorywindow.h
FORMS += warehousehistorywindow.ui

SOURCES += barcatintegration.cpp
HEADERS += barcatintegration.h
contains(CONFIG, barcat) {
 QT += multimedia
 DEFINES += SC_BARCAT
 INCLUDEPATH += ../BarCat/include
 LIBS += -L$$BARCAT_LIBDIR -lBarCat
}
