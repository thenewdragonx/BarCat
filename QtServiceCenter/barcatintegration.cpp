#include "barcatintegration.h"
#include <QCoreApplication>
#include <QApplication>
#include <QLineEdit>
#include <QPixmap>
#include <QTableWidget>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDialog>
#include <QVBoxLayout>
#include <QLabel>
#include <QFileDialog>
#include <QSet>
#include <QRandomGenerator>
#ifdef SC_BARCAT
#include "barcat.h"
#include "barcatprinter.h"
#include "barcatscanner.h"
#include <QVideoSink>
#include <QVideoFrame>
#include <QCoreApplication>
#include <QPermissions>
#endif
namespace {
QString t(const char *s){return QCoreApplication::translate("BarCatIntegration",s);}
void error(QWidget *p,const QSqlQuery &q){QMessageBox::warning(p,"BarCat",q.lastError().text());}
}
void installBarCatMenu(QTableWidget *table,QSqlDatabase db,QWidget *parent){
#ifndef SC_BARCAT
 Q_UNUSED(table); Q_UNUSED(db); Q_UNUSED(parent);
#else
 table->setContextMenuPolicy(Qt::CustomContextMenu);
 QObject::connect(table,&QWidget::customContextMenuRequested,parent,[=](const QPoint &pos){
 auto *cell=table->itemAt(pos); if(cell)table->setCurrentCell(cell->row(),cell->column());
 auto *first=table->item(table->currentRow(),0); qlonglong item=first?first->text().toLongLong():0;
 QMenu menu(parent); auto *assign=menu.addAction(t("Assign BarCat")); auto *labels=menu.addAction(t("View or print labels")); auto *search=menu.addAction(t("Find by BarCat")); auto *scan=menu.addAction(t("Camera inventory")); assign->setEnabled(item>0);labels->setEnabled(item>0);
 auto *action=menu.exec(table->viewport()->mapToGlobal(pos)); if(!action)return;
 // Поиск и регистрация сканирования не изменяют складской остаток.
 auto lookup=[=](quint32 id)->bool{QSqlQuery q(db);q.prepare("SELECT item_id FROM warehouse_barcats WHERE code=?");q.addBindValue(qulonglong(id));if(!q.exec()){error(parent,q);return false;}if(!q.next())return false;auto found=q.value(0).toLongLong();q.finish();q.prepare("UPDATE warehouse_barcats SET last_scan=CURRENT_TIMESTAMP WHERE code=?");q.addBindValue(qulonglong(id));if(!q.exec()){error(parent,q);return false;}for(int r=0;r<table->rowCount();++r)if(table->item(r,0)->text().toLongLong()==found){table->setRowHidden(r,false);table->setCurrentCell(r,1);table->scrollToItem(table->item(r,1));break;}return true;};
 if(action==assign){bool ok=false;auto s=QInputDialog::getText(parent,t("Assign BarCat"),t("Unsigned 32-bit identifier"),QLineEdit::Normal,QString::number(QRandomGenerator::global()->generate()),&ok);if(!ok)return;auto id=s.toULongLong(&ok);if(!ok||id>0xffffffffULL){QMessageBox::warning(parent,"BarCat",t("Invalid identifier"));return;}QSqlQuery q(db);q.prepare("INSERT INTO warehouse_barcats(code,item_id) SELECT ?,id FROM warehouse WHERE id=? AND quantity>(SELECT count(*) FROM warehouse_barcats WHERE item_id=warehouse.id)");q.addBindValue(id);q.addBindValue(item);if(!q.exec()){error(parent,q);return;}if(q.numRowsAffected()!=1)QMessageBox::warning(parent,"BarCat",t("No unlabelled stock"));}
 if(action==search){bool ok;auto s=QInputDialog::getText(parent,"BarCat",t("Identifier"),QLineEdit::Normal,{},&ok);if(!ok)return;auto id=s.toULongLong(&ok);if(!ok||id>0xffffffffULL||!lookup(quint32(id)))QMessageBox::warning(parent,"BarCat",t("Identifier not found"));}
 if(action==labels){QSqlQuery q(db);q.prepare("SELECT code FROM warehouse_barcats WHERE item_id=? ORDER BY code");q.addBindValue(item);if(!q.exec()){error(parent,q);return;}QStringList ids;while(q.next())ids<<q.value(0).toString();if(ids.isEmpty())return;bool ok;auto s=QInputDialog::getItem(parent,"BarCat",t("Identifier"),ids,0,false,&ok);if(!ok)return;auto id=s.toUInt();QDialog d(parent);auto *l=new QVBoxLayout(&d);auto *image=new QLabel(&d);image->setPixmap(QPixmap::fromImage(BarCat::encode(id,300)));l->addWidget(image);d.exec();if(QMessageBox::question(parent,"BarCat",t("Print label?"))==QMessageBox::Yes)BarCatPrinter::printDialog({id},{},parent);}
 if(action==scan){QCameraPermission permission;if(qApp->checkPermission(permission)!=Qt::PermissionStatus::Granted){QMessageBox::information(parent,"BarCat",t("Camera permission required. Grant permission and reopen scanner."));qApp->requestPermission(permission,parent,[](const QPermission &){});return;}QDialog d(parent);auto *l=new QVBoxLayout(&d);auto *video=new QLabel(&d);auto *status=new QLabel(&d);l->addWidget(video);l->addWidget(status);BarCatScanner scanner;QSet<quint32> seen;int unknown=0,duplicates=0;QObject::connect(scanner.videoSink(),&QVideoSink::videoFrameChanged,&d,[=](const QVideoFrame &f){video->setPixmap(QPixmap::fromImage(f.toImage()).scaled(640,360,Qt::KeepAspectRatio));});QObject::connect(&scanner,&BarCatScanner::barCatDetected,&d,[&](quint32 id){if(seen.contains(id))++duplicates;else {seen.insert(id);if(!lookup(id))++unknown;}status->setText(t("Unique: %1 | Unknown: %2 | Repeated: %3").arg(seen.size()).arg(unknown).arg(duplicates));});QObject::connect(&scanner,&BarCatScanner::errorOccurred,&d,[=](const QString &s){status->setText(s);});if(scanner.start())d.exec();scanner.stop();}
 });
#endif
}
