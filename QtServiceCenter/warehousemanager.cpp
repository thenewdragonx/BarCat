#include "warehousemanager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QCoreApplication>
#include <QSet>
#include <limits>
static bool run(QSqlQuery &q,const QString &sql,const QVariantList &args,QString &error){q.prepare(sql);for(const auto &v:args)q.addBindValue(v);if(q.exec())return true;error=q.lastError().text();return false;}
bool WarehouseManager::movement(QSqlDatabase db,qlonglong item,qlonglong delta,qlonglong price,qlonglong sale,qlonglong order,const QString &kind,QString &error){
 QSqlQuery q(db);if(!run(q,"UPDATE warehouse SET quantity=quantity+? WHERE id=? AND quantity+? BETWEEN 0 AND 1000000000 AND quantity+? >= (SELECT coalesce(sum(planned-used),0) FROM repair_materials WHERE item_id=warehouse.id AND order_id<>?)",{delta,item,delta,delta,order},error))return false;
 if(q.numRowsAffected()!=1){error=QCoreApplication::translate("WarehouseManager","Insufficient stock or invalid quantity.");return false;}
 return run(q,"INSERT INTO warehouse_movements(item_id,delta,unit_cost,sale_price,order_id,kind,item_name,article,serial_number,stock_before,stock_after) SELECT id,?,?,?,?,?,name,article,serial_number,quantity-?,quantity FROM warehouse WHERE id=?",{delta,price,sale,order?QVariant(order):QVariant(),kind,delta,item},error);
}
bool WarehouseManager::apply(QSqlDatabase db,qlonglong order,const QMap<qlonglong,qlonglong>& desired,bool completed,QString &error,qlonglong &cost){
 QSqlQuery q(db);if(!run(q,"SELECT item_id,used,unit_cost FROM repair_materials WHERE order_id=?",{order},error))return false;
 QMap<qlonglong,qlonglong> old,prices;QSet<qlonglong> ids;while(q.next()){auto i=q.value(0).toLongLong();ids.insert(i);old[i]=q.value(1).toLongLong();prices[i]=q.value(2).toLongLong();}q.finish();for(auto i:desired.keys())ids.insert(i);cost=0;
 for(auto i:ids){auto want=desired.value(i),used=completed?want:0,prev=old.value(i);auto price=prices.value(i);if(!prev){if(!run(q,"SELECT price FROM warehouse WHERE id=?",{i},error)||!q.next()){if(error.isEmpty())error=QCoreApplication::translate("WarehouseManager","Item unavailable.");return false;}price=q.value(0).toLongLong();q.finish();}
 // Для уже списанной позиции сохраняем исходную себестоимость.
 // Проверяем свободный остаток с учетом возврата ранее списанного количества.
 if(!run(q,"SELECT quantity-(SELECT coalesce(sum(planned-used),0) FROM repair_materials WHERE item_id=warehouse.id AND order_id<>?) FROM warehouse WHERE id=?",{order,i},error)||!q.next())return false;
 auto available=q.value(0).toLongLong()+prev;q.finish();
 if(want<0||want>available){error=QCoreApplication::translate("WarehouseManager","Insufficient free stock.");return false;}
 if(used!=prev&&!movement(db,i,prev-used,price,0,order,"repair",error))return false;
 if(!run(q,"DELETE FROM repair_materials WHERE order_id=? AND item_id=?",{order,i},error))return false;
 if(want&&!run(q,"INSERT INTO repair_materials(order_id,item_id,planned,used,unit_cost) VALUES(?,?,?,?,?)",{order,i,want,used,price},error))return false;
 if(used && (price<0 || price>(std::numeric_limits<qlonglong>::max()-cost)/used)){error=QCoreApplication::translate("WarehouseManager","Amount too large.");return false;}cost+=used*price;
 }return true;
}
