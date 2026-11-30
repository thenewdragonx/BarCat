#pragma once
#include <QSqlDatabase>
#include <QStringList>
class Database {
 QSqlDatabase db;
public:
 static const QStringList fields;
 bool open(QString &error);
 QSqlDatabase connection() const { return db; }
};
