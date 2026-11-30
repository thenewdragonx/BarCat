#include "warehousewindow.h"
#include "barcatintegration.h"
#include "warehousehistorywindow.h"
#include "ui_warehousewindow.h"
#include "tableprinter.h"
#include "warehousemanager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QInputDialog>
#include <QKeyEvent>
#include <QTimer>
#include <QSignalBlocker>
#include <QLocale>
#include <QtMath>
#include <QVariant>
#include <QStyledItemDelegate>
#include <functional>
class EnterDelegate : public QStyledItemDelegate { public: using QStyledItemDelegate::QStyledItemDelegate; std::function<void()> after; bool eventFilter(QObject *o,QEvent *e) override { bool enter=e->type()==QEvent::KeyPress && (static_cast<QKeyEvent*>(e)->key()==Qt::Key_Return||static_cast<QKeyEvent*>(e)->key()==Qt::Key_Enter); bool result=QStyledItemDelegate::eventFilter(o,e); if(enter) QTimer::singleShot(0,this,[this]{after();}); return result; }};
WarehouseWindow::WarehouseWindow(QSqlDatabase database,QWidget *parent):QDialog(parent),ui(new Ui::WarehouseWindow),db(database){
 ui->setupUi(this);installBarCatMenu(ui->table,db,this);ui->table->setColumnCount(9);ui->table->setHorizontalHeaderLabels({tr("#"),tr("Item name"),tr("Part number"),tr("Model"),tr("Specifications"),tr("Serial number"),tr("Quantity"),tr("Price"),tr("Total cost")});
 auto *delegate=new EnterDelegate(ui->table);delegate->after=[this]{nextRow();};ui->table->setItemDelegate(delegate);ui->table->setSortingEnabled(false);ui->table->installEventFilter(this);ui->table->viewport()->installEventFilter(this);
 connect(ui->table,&QTableWidget::itemChanged,this,[this](QTableWidgetItem *i){saveRow(i->row());});
 connect(ui->add,&QPushButton::clicked,this,[this]{nextRow();});connect(ui->edit,&QPushButton::clicked,this,[this]{if(auto *i=ui->table->currentItem())ui->table->editItem(i);});
 connect(ui->remove,&QPushButton::clicked,this,&WarehouseWindow::remove);connect(ui->sale,&QPushButton::clicked,this,&WarehouseWindow::sale);
 connect(ui->search,&QLineEdit::textChanged,this,&WarehouseWindow::filter);connect(ui->print,&QPushButton::clicked,this,[this]{TablePrinter::print(ui->table,windowTitle(),this);});connect(ui->history,&QPushButton::clicked,this,[this]{WarehouseHistoryWindow dlg(db,this);dlg.exec();});connect(ui->table,&QTableWidget::currentCellChanged,this,[this]{summary();});reload();
}
WarehouseWindow::~WarehouseWindow(){delete ui;}
bool WarehouseWindow::eventFilter(QObject *o,QEvent *e){if(e->type()==QEvent::KeyPress){auto *k=static_cast<QKeyEvent*>(e);if(k->key()==Qt::Key_Return||k->key()==Qt::Key_Enter){nextRow();return true;}}return QDialog::eventFilter(o,e);}
void WarehouseWindow::append(){QSignalBlocker b(ui->table);int r=ui->table->rowCount();ui->table->insertRow(r);for(int c=0;c<9;++c){auto *i=new QTableWidgetItem(c>=6?QString("0"):QString());if(c==0||c==8)i->setFlags(i->flags()&~Qt::ItemIsEditable);ui->table->setItem(r,c,i);}}
void WarehouseWindow::nextRow(){int r=ui->table->rowCount()-1;if(r>=0&&!ui->table->item(r,1)->text().trimmed().isEmpty()){append();ui->table->setCurrentCell(r+1,1);}}
void WarehouseWindow::reload(){QSignalBlocker b(ui->table);ui->table->setRowCount(0);QSqlQuery q(db);if(!q.exec("SELECT id,name,article,model,specifications,serial_number,quantity,price,quantity*price FROM warehouse ORDER BY id")){QMessageBox::critical(this,"SQLite",q.lastError().text());return;}while(q.next()){append();int r=ui->table->rowCount()-1;for(int c=0;c<9;++c)ui->table->item(r,c)->setText(c>=7?QLocale().toString(q.value(c).toLongLong()/100.0,'f',2):q.value(c).toString());}append();filter();summary();}
void WarehouseWindow::summary(){QSqlQuery q(db);if(q.exec("SELECT count(*),coalesce(sum(quantity),0),coalesce(sum(quantity*price),0) FROM warehouse")&&q.next())ui->summary->setText(tr("Items: %1 | Quantity: %2 | Total cost: %3").arg(q.value(0).toString(),q.value(1).toString(),QLocale().toString(q.value(2).toDouble()/100,'f',2))); QSqlQuery r(db);r.prepare("SELECT quantity,coalesce((SELECT sum(planned-used) FROM repair_materials WHERE item_id=warehouse.id),0) FROM warehouse WHERE id=?");r.addBindValue(selectedId());if(r.exec()&&r.next())ui->reserveSummary->setText(tr("Stock: %1 | Reserved: %2 | Free: %3").arg(r.value(0).toLongLong()).arg(r.value(1).toLongLong()).arg(r.value(0).toLongLong()-r.value(1).toLongLong()));else ui->reserveSummary->clear();}
void WarehouseWindow::saveRow(int r){QSignalBlocker b(ui->table);auto text=[&](int c){return ui->table->item(r,c)->text();};auto id=text(0).toLongLong();if(text(1).trimmed().isEmpty()){if(id)reload();return;}bool a,bok;auto qty=text(6).toLongLong(&a);auto p=QLocale().toDouble(text(7),&bok);if(!a||!bok||qty<0||qty>1000000000||p<0||p>10000000){QMessageBox::warning(this,tr("Warehouse"),tr("Invalid quantity or price."));if(id)reload();return;}auto price=qRound64(p*100);QString error;QSqlQuery q(db);if(!db.transaction()){QMessageBox::critical(this,"SQLite",db.lastError().text());return;}auto fail=[&]{db.rollback();QMessageBox::critical(this,"SQLite",error.isEmpty()?q.lastError().text():error);reload();};qlonglong old=0;if(id){q.prepare("SELECT quantity FROM warehouse WHERE id=?");q.addBindValue(id);if(!q.exec()||!q.next()){fail();return;}old=q.value(0).toLongLong();q.finish();}q.prepare(id?"UPDATE warehouse SET name=?,article=?,model=?,specifications=?,serial_number=?,price=? WHERE id=?":"INSERT INTO warehouse(name,article,model,specifications,serial_number,price) VALUES(?,?,?,?,?,?)");for(int c=1;c<=5;++c)q.addBindValue(text(c));q.addBindValue(price);if(id)q.addBindValue(id);if(!q.exec()){fail();return;}if(!id)id=q.lastInsertId().toLongLong();if(qty!=old&&!WarehouseManager::movement(db,id,qty-old,price,0,0,"adjustment",error)){fail();return;}if(!db.commit()){error=db.lastError().text();fail();return;}ui->table->item(r,0)->setText(QString::number(id));ui->table->item(r,8)->setText(QLocale().toString(qty*price/100.0,'f',2));summary();}
void WarehouseWindow::filter(){for(int r=0;r<ui->table->rowCount();++r){bool found=ui->table->item(r,0)->text().isEmpty();for(int c=0;c<9;++c)found|=ui->table->item(r,c)->text().contains(ui->search->text(),Qt::CaseInsensitive);ui->table->setRowHidden(r,!found);}}
qlonglong WarehouseWindow::selectedId() const {int r=ui->table->currentRow();return r<0?0:ui->table->item(r,0)->text().toLongLong();}
void WarehouseWindow::remove(){auto id=selectedId();if(!id||QMessageBox::question(this,tr("Delete"),tr("Delete the selected item?"))!=QMessageBox::Yes)return;QSqlQuery q(db);q.prepare("DELETE FROM warehouse WHERE id=? AND quantity=0");q.addBindValue(id);if(!q.exec()||q.numRowsAffected()!=1)QMessageBox::warning(this,"SQLite",tr("Only unused items with zero stock can be deleted."));reload();}
void WarehouseWindow::sale(){auto id=selectedId();if(!id)return;QSqlQuery q(db);q.prepare("SELECT quantity-(SELECT coalesce(sum(planned-used),0) FROM repair_materials WHERE item_id=warehouse.id),price FROM warehouse WHERE id=?");q.addBindValue(id);if(!q.exec()||!q.next())return;int stock=q.value(0).toInt();auto price=q.value(1).toLongLong();q.finish();if(stock<=0)return;bool ok;int qty=QInputDialog::getInt(this,tr("Sale"),tr("Quantity"),1,1,stock,1,&ok);if(!ok)return;double p=QInputDialog::getDouble(this,tr("Sale"),tr("Sale price"),price/100.0,0,10000000,2,&ok);if(!ok)return;QString error;if(!db.transaction()){QMessageBox::critical(this,"SQLite",db.lastError().text());return;}if(!WarehouseManager::movement(db,id,-qty,price,qRound64(p*100),0,"sale",error)||!db.commit()){db.rollback();QMessageBox::critical(this,"SQLite",error.isEmpty()?db.lastError().text():error);}reload();}
