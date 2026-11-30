#pragma once
#include <QString>
#include <QVariant>
class AppSettings {
public:
 static QVariant value(const QString &key,const QVariant &fallback={});
 static bool setValue(const QString &key,const QVariant &value);
};
