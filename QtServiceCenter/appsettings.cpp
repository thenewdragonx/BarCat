#include "appsettings.h"
#include <QSettings>
#include <QDir>
// Все параметры хранятся в текстовом INI-файле в домашней папке.
QVariant AppSettings::value(const QString &key,const QVariant &fallback){
 QSettings s(QDir::home().filePath("settings.txt"),QSettings::IniFormat);
 return s.value(key,fallback);
}
bool AppSettings::setValue(const QString &key,const QVariant &value){
 QSettings s(QDir::home().filePath("settings.txt"),QSettings::IniFormat);
 s.setAtomicSyncRequired(true); s.setValue(key,value); s.sync();
 return s.status()==QSettings::NoError;
}
