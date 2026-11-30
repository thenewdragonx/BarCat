#include "warehousehistorywindow.h"
#include "ui_warehousehistorywindow.h"
#include "tableprinter.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QLocale>
#include <QVariant>
#include <QDateTime>
#include <QHeaderView>
WarehouseHistoryWindow::WarehouseHistoryWindow(QSqlDatabase database,QWidget *parent):QDialog(parent),ui(new Ui::WarehouseHistoryWindow),db(database){
 ui->setupUi(this);
 ui->table->setColumnCount(13);
 ui->table->setHorizontalHeaderLabels({tr("#"),tr("Date and time"),tr("Operation type"),tr("Item name"),tr("Part number"),tr("Serial number"),tr("Quantity"),tr("Previous stock"),tr("Remaining stock"),tr("Unit price"),tr("Total cost"),tr("Order number"),tr("Comment")});
 ui->table->setEditTriggers(QAbstractItemView::NoEditTriggers);
 ui->table->setSelectionBehavior(QAbstractItemView::SelectRows);
 ui->table->horizontalHeader()->setSectionsMovable(true);
 connect(ui->refresh,&QPushButton::clicked,this,&WarehouseHistoryWindow::reload);
 connect(ui->search,&QLineEdit::textChanged,this,&WarehouseHistoryWindow::filter);
 connect(ui->print,&QPushButton::clicked,this,[this]{TablePrinter::print(ui->table,windowTitle(),this);});
 reload();
}
WarehouseHistoryWindow::~WarehouseHistoryWindow(){delete ui;}
void WarehouseHistoryWindow::reload(){
 // Старые записи не содержат снимков: неизвестные значения оставляем пустыми.
 QSqlQuery q(db);
 if(!q.exec("SELECT id,created_at,kind,item_name,article,serial_number,delta,stock_before,stock_after,unit_cost,order_id,comment,sale_price FROM warehouse_movements ORDER BY id DESC")){QMessageBox::critical(this,"SQLite",q.lastError().text());return;}
 ui->table->setSortingEnabled(false);ui->table->setRowCount(0);
 while(q.next()){
  int r=ui->table->rowCount();ui->table->insertRow(r);
  auto put=[&](int c,const QVariant &v){auto *i=new QTableWidgetItem;i->setData(Qt::DisplayRole,v);ui->table->setItem(r,c,i);};
  auto delta=q.value(6).toLongLong();auto kind=q.value(2).toString();
  QString label=kind;
  if(kind=="repair")label=delta<0?tr("Repair consumption"):tr("Repair return");
  else if(kind=="sale")label=tr("Sale");
  else if(kind=="adjustment")label=delta>0?tr("Stock increase"):tr("Stock decrease");
  else if(kind=="receipt")label=tr("Receipt");
  else if(kind=="manual")label=tr("Manual write-off");
  put(0,q.value(0));put(1,q.value(1));put(2,label);
  for(int c=3;c<=8;++c)put(c,q.value(c));
  // Цена и стоимость отражают себестоимость; выручка продажи указана в комментарии.
  put(9,q.value(9).toDouble()/100.0);put(10,qAbs(double(delta))*q.value(9).toDouble()/100.0);put(11,q.value(10));
  QString comment=q.value(11).toString();if(kind=="sale")comment+=tr("Sale revenue: %1").arg(QLocale().toString(qAbs(double(delta))*q.value(12).toDouble()/100.0,'f',2));
  put(12,comment);
 }
 ui->table->setSortingEnabled(true);ui->table->sortItems(0,Qt::DescendingOrder);filter();
}
void WarehouseHistoryWindow::filter(){
 int visible=0;for(int r=0;r<ui->table->rowCount();++r){bool match=false;for(int c=0;c<13;++c)match|=ui->table->item(r,c)->text().contains(ui->search->text(),Qt::CaseInsensitive);ui->table->setRowHidden(r,!match);if(match)++visible;}
 ui->summary->setText(tr("Operations: %1").arg(visible));
}
