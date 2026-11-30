#pragma once
#include <QSqlDatabase>
#include <QMap>
#include <QString>
class WarehouseManager {
public:
 // Вызывается внутри транзакции сохранения заказа.
 static bool apply(QSqlDatabase db, qlonglong order, const QMap<qlonglong,qlonglong>& desired, bool completed, QString &error, qlonglong &cost);
 static bool movement(QSqlDatabase db, qlonglong item, qlonglong delta, qlonglong price, qlonglong sale, qlonglong order, const QString &kind, QString &error);
};
