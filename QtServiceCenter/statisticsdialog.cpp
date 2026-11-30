#include "statisticsdialog.h"
#include "ui_statisticsdialog.h"
#include "tableprinter.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QHeaderView>
#include <QLocale>
#include <QDateTime>
#include <QSignalBlocker>
#include <QVariant>
StatisticsDialog::StatisticsDialog(Database &database,QWidget *parent):QDialog(parent),db(database),ui(new Ui::StatisticsDialog){
 ui->setupUi(this);ui->table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);ui->table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
 ui->period->addItems({tr("Today"),tr("Yesterday"),tr("This week"),tr("This month"),tr("This quarter"),tr("This year"),tr("All time"),tr("Custom period")});
 connect(ui->period,&QComboBox::currentIndexChanged,this,&StatisticsDialog::setPeriod);
 connect(ui->from,&QDateEdit::dateChanged,this,[this]{refresh();});connect(ui->to,&QDateEdit::dateChanged,this,[this]{refresh();});
 connect(ui->refresh,&QPushButton::clicked,this,[this]{setPeriod(ui->period->currentIndex());});
 connect(ui->print,&QPushButton::clicked,this,[this]{TablePrinter::print(ui->table,reportTitle,this);});ui->period->setCurrentIndex(6);resize(850,650);
}
StatisticsDialog::~StatisticsDialog(){delete ui;}
void StatisticsDialog::setPeriod(int index){
 const QDate today=QDate::currentDate();QDate a=today,b=today;
 switch(index){case 1:a=b=today.addDays(-1);break;case 2:a=today.addDays(1-today.dayOfWeek());b=a.addDays(6);break;case 3:a=QDate(today.year(),today.month(),1);b=a.addMonths(1).addDays(-1);break;case 4:a=QDate(today.year(),1+3*((today.month()-1)/3),1);b=a.addMonths(3).addDays(-1);break;case 5:a=QDate(today.year(),1,1);b=a.addYears(1).addDays(-1);break;default:break;}
 ui->from->setEnabled(index==7);ui->to->setEnabled(index==7);
 if(index!=7){QSignalBlocker x(ui->from),y(ui->to);ui->from->setDate(a);ui->to->setDate(b);}refresh();
}
void StatisticsDialog::refresh(){
 // Остатки на текущий момент; операции за локальные календарные даты, хранящиеся в UTC.
 ui->table->setRowCount(0);ui->print->setEnabled(false);
 const bool all=ui->period->currentIndex()==6;const QDate a=ui->from->date(),b=ui->to->date();
 if(!all&&a>b){ui->scope->setText(tr("Invalid date range"));return;}
 ui->scope->setText(tr("Current stock; movements by selected period; orders by acceptance date."));
 reportTitle=windowTitle()+" — "+(all?tr("All time"):a.toString(Qt::ISODate)+" — "+b.toString(Qt::ISODate));
 const QString orderFilter=all?QString():QString(" WHERE acceptance_date>=? AND acceptance_date<=?");
 const QString movementFilter=all?QString():QString(" WHERE created_at>=? AND created_at<?");
 QVariantList dates,utc;if(!all){dates={a.toString(Qt::ISODate),b.toString(Qt::ISODate)};utc={a.startOfDay().toUTC().toString("yyyy-MM-dd HH:mm:ss"),b.addDays(1).startOfDay().toUTC().toString("yyyy-MM-dd HH:mm:ss")};}
 QSqlQuery q(db.connection());
 auto run=[&](const QString &sql,const QVariantList &args=QVariantList{}){q.finish();q.prepare(sql);for(const auto &v:args)q.addBindValue(v);if(q.exec()&&q.next())return true;ui->table->setRowCount(0);QMessageBox::critical(this,"SQLite",q.lastError().text());return false;};
 const QLocale locale;auto num=[&](qlonglong v){return locale.toString(v);};
 auto money=[&](qlonglong v){return (v<0?QString("-"):QString())+locale.toString(qAbs(v/100))+locale.decimalPoint()+QString::number(qAbs(v%100)).rightJustified(2,'0');};
 auto add=[&](const QString &name,const QString &value){int r=ui->table->rowCount();ui->table->insertRow(r);ui->table->setItem(r,0,new QTableWidgetItem(name));auto *item=new QTableWidgetItem(value);item->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);ui->table->setItem(r,1,item);};
 auto n=[&](int i){return q.value(i).toLongLong();};
 if(!run("SELECT COUNT(*),coalesce(sum(CASE WHEN trim(coalesce(repair_date,''))<>'' THEN 1 ELSE 0 END),0),coalesce(sum(money_spent),0),coalesce(sum(money_received),0) FROM service"+orderFilter,dates))return;
 auto total=n(0),repaired=n(1),spent=n(2),received=n(3);
 if(!run("SELECT count(*) FROM (SELECT DISTINCT trim(coalesce(last_name,'')),trim(coalesce(first_name,'')),trim(coalesce(middle_name,'')) FROM service"+orderFilter+(all?" WHERE ":" AND ")+"trim(coalesce(last_name,'')||coalesce(first_name,'')||coalesce(middle_name,''))<>'')",dates))return;
 add(tr("Number of clients"),num(n(0)));add(tr("Number of orders"),num(total));add(tr("Number of repairs"),num(repaired));add(tr("Unfinished orders"),num(total-repaired));add(tr("Money spent"),money(spent));add(tr("Money received"),money(received));add(tr("Income minus expenses"),money(received-spent));add(tr("Repair percentage"),locale.toString(total?100.0*repaired/total:0.0,'f',2)+" %");
 if(!run("WITH stock AS (SELECT quantity,price,coalesce((SELECT sum(planned-used) FROM repair_materials WHERE item_id=warehouse.id),0) AS reserved FROM warehouse) SELECT count(*),coalesce(sum(quantity),0),coalesce(sum(quantity*price),0),coalesce(sum(reserved),0),coalesce(sum(reserved*price),0),coalesce(sum(max(0,quantity-reserved)),0),coalesce(sum(max(0,quantity-reserved)*price),0),coalesce(sum(max(0,reserved-quantity)),0) FROM stock"))return;
 add(tr("Stock items"),num(n(0)));add(tr("Stock quantity"),num(n(1)));add(tr("Total stock value"),money(n(2)));add(tr("Reserved quantity"),num(n(3)));add(tr("Reserved stock value"),money(n(4)));add(tr("Available quantity"),num(n(5)));add(tr("Available stock value"),money(n(6)));add(tr("Reservation shortage"),num(n(7)));
 // Положительные корректировки считаются поступлениями, отрицательные показываются отдельно.
 if(!run("SELECT coalesce(sum(CASE WHEN kind IN ('adjustment','receipt') AND delta>0 THEN delta ELSE 0 END),0),coalesce(sum(CASE WHEN kind IN ('adjustment','receipt') AND delta>0 THEN delta*unit_cost ELSE 0 END),0),coalesce(sum(CASE WHEN kind='repair' AND delta<0 THEN -delta ELSE 0 END),0),coalesce(sum(CASE WHEN kind='repair' AND delta<0 THEN -delta*unit_cost ELSE 0 END),0),coalesce(sum(CASE WHEN kind='sale' THEN -delta ELSE 0 END),0),coalesce(sum(CASE WHEN kind='sale' THEN -delta*unit_cost ELSE 0 END),0),coalesce(sum(CASE WHEN kind='sale' THEN -delta*sale_price ELSE 0 END),0),coalesce(sum(CASE WHEN kind='repair' AND delta>0 THEN delta ELSE 0 END),0),count(*),coalesce(sum(CASE WHEN kind='adjustment' AND delta<0 THEN -delta ELSE 0 END),0),coalesce(sum(CASE WHEN kind='repair' AND delta>0 THEN delta*unit_cost ELSE 0 END),0) FROM warehouse_movements"+movementFilter,utc))return;
 add(tr("Received quantity"),num(n(0)));add(tr("Received stock value"),money(n(1)));add(tr("Repair materials quantity"),num(n(2)));add(tr("Repair materials cost"),money(n(3)));add(tr("Parts sold"),num(n(4)));add(tr("Cost of goods sold"),money(n(5)));add(tr("Sales revenue"),money(n(6)));add(tr("Gross sales profit"),money(n(6)-n(5)));add(tr("Sales margin"),n(6)?locale.toString(100.0*(n(6)-n(5))/n(6),'f',2)+" %":tr("Not applicable"));add(tr("Returned quantity"),num(n(7)));add(tr("Stock movements"),num(n(8)));add(tr("Negative adjustments"),num(n(9)));add(tr("Net repair materials cost"),money(n(3)-n(10)));ui->print->setEnabled(true);
}
