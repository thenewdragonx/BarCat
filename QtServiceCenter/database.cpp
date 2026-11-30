#include <QCoreApplication>
#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
const QStringList Database::fields = {"last_name","first_name","middle_name","equipment","serial_number","malfunction","acceptance_date","primary_diagnostics","full_diagnostics","repair_materials","money_spent","repair_date","customer_wishes","money_received","issue_date","comment"};
bool Database::open(QString &error) {
 const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
 if (!QDir().mkpath(dir)) { error = QCoreApplication::translate("Database", "Could not create the data directory"); return false; }
 db = QSqlDatabase::addDatabase("QSQLITE"); db.setDatabaseName(dir + "/servicecenter.sqlite");
 if (!db.open()) { error=db.lastError().text(); return false; }
 QSqlQuery q(db);
 if (!q.exec("PRAGMA foreign_keys=ON") || !q.exec("PRAGMA busy_timeout=5000")) {error=q.lastError().text();return false;}
 if (!db.transaction()) {error=db.lastError().text();return false;}
 QStringList statements = {"CREATE TABLE IF NOT EXISTS clients (id INTEGER PRIMARY KEY AUTOINCREMENT)", "CREATE TABLE IF NOT EXISTS warehouse (id INTEGER PRIMARY KEY AUTOINCREMENT)", "CREATE TABLE IF NOT EXISTS timesheet (id INTEGER PRIMARY KEY AUTOINCREMENT)"};
 QString sql="CREATE TABLE IF NOT EXISTS service (id INTEGER PRIMARY KEY AUTOINCREMENT, client_id INTEGER REFERENCES clients(id) ON DELETE SET NULL";
 for (const auto &f:fields) sql += ", "+f+((f=="money_spent"||f=="money_received")?" INTEGER NOT NULL DEFAULT 0":" TEXT");
 statements << sql+")";
 for (const auto &s:statements) if (!q.exec(s)) {error=q.lastError().text();db.rollback();return false;}
 // Миграция существующей базы без удаления записей.
 if (!q.exec("PRAGMA table_info(service)")) {error=q.lastError().text();db.rollback();return false;}
 QStringList existing; while(q.next()) existing << q.value(1).toString(); q.finish();
 for(const auto &f: {QString("money_spent"),QString("money_received")}) {
  if(!existing.contains(f) && !q.exec("ALTER TABLE service ADD COLUMN "+f+" INTEGER NOT NULL DEFAULT 0")) {error=q.lastError().text();db.rollback();return false;}
 }
 // Добавление складских полей без удаления старых записей.
 if (!q.exec("PRAGMA table_info(warehouse)")) {error=q.lastError().text();db.rollback();return false;}
 existing.clear(); while(q.next()) existing << q.value(1).toString(); q.finish();
 for(const auto &f: {QString("name"),QString("article"),QString("model"),QString("specifications"),QString("serial_number"),QString("quantity"),QString("price")}) {
  const QString type=(f=="quantity"||f=="price")?" INTEGER NOT NULL DEFAULT 0 CHECK("+f+">=0)":" TEXT NOT NULL DEFAULT ''";
  if(!existing.contains(f)&&!q.exec("ALTER TABLE warehouse ADD COLUMN "+f+type)){error=q.lastError().text();db.rollback();return false;}
 }
 for(const auto &sql:QStringList{
 "CREATE TABLE IF NOT EXISTS warehouse_movements(id INTEGER PRIMARY KEY, item_id INTEGER NOT NULL REFERENCES warehouse(id), delta INTEGER NOT NULL, unit_cost INTEGER NOT NULL, sale_price INTEGER NOT NULL DEFAULT 0, order_id INTEGER, kind TEXT NOT NULL, created_at TEXT DEFAULT CURRENT_TIMESTAMP)",
 "CREATE TABLE IF NOT EXISTS repair_materials(order_id INTEGER NOT NULL REFERENCES service(id) ON DELETE CASCADE,item_id INTEGER NOT NULL REFERENCES warehouse(id),planned INTEGER NOT NULL,used INTEGER NOT NULL,unit_cost INTEGER NOT NULL,PRIMARY KEY(order_id,item_id))"}) if(!q.exec(sql)){error=q.lastError().text();db.rollback();return false;}
 // Новые поля журнала; старые операции сохраняются без вымышленных остатков.
 if(!q.exec("PRAGMA table_info(warehouse_movements)")){error=q.lastError().text();db.rollback();return false;}
 existing.clear();while(q.next())existing<<q.value(1).toString();q.finish();
 for(const auto &f:QStringList{"item_name TEXT","article TEXT","serial_number TEXT","stock_before INTEGER","stock_after INTEGER","comment TEXT"}){
  if(!existing.contains(f.section(' ',0,0))&&!q.exec("ALTER TABLE warehouse_movements ADD COLUMN "+f)){error=q.lastError().text();db.rollback();return false;}
 }
 if(!q.exec("CREATE INDEX IF NOT EXISTS movements_date ON warehouse_movements(created_at,id)")){error=q.lastError().text();db.rollback();return false;}
 {
 if(!q.exec("PRAGMA table_info(service)")){error=q.lastError().text();db.rollback();return false;}
 bool hasExtra=false;while(q.next())hasExtra|=q.value(1).toString()=="extra_cost";q.finish();
 if(!hasExtra && (!q.exec("ALTER TABLE service ADD COLUMN extra_cost INTEGER NOT NULL DEFAULT 0") || !q.exec("UPDATE service SET extra_cost=max(0,money_spent-coalesce((SELECT sum(used*unit_cost) FROM repair_materials WHERE order_id=service.id),0))"))){error=q.lastError().text();db.rollback();return false;}
 }
 if(!q.exec("CREATE TABLE IF NOT EXISTS warehouse_barcats(code INTEGER PRIMARY KEY CHECK(code BETWEEN 0 AND 4294967295), item_id INTEGER NOT NULL REFERENCES warehouse(id) ON DELETE RESTRICT, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, last_scan TEXT)") || !q.exec("CREATE INDEX IF NOT EXISTS barcats_item ON warehouse_barcats(item_id)")){error=q.lastError().text();db.rollback();return false;}
 if (!db.commit()) {error=db.lastError().text();db.rollback();return false;} return true;
}
