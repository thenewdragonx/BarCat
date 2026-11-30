#include "mainwindow.h"
#include "warehousewindow.h"
#include "warehousemanager.h"
#include <QSpinBox>
#include <limits>
#include "ui_mainwindow.h"
#include "tableprinter.h"
#include "language.h"
#include "aboutdialog.h"
#include "settingsdialog.h"
#include "statisticsdialog.h"
#include <QDoubleSpinBox>
#include <QtMath>
#include <QEvent>
#include <QActionGroup>
#include <QAction>
#include <QSqlQuery>
#include <QSqlError>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QScrollArea>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QDateEdit>
#include <QCheckBox>
#include <QMessageBox>
#include "appsettings.h"
#include <QHeaderView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QDate>
#include <QVariant>
#include <QStyledItemDelegate>
#include <QLocale>
class DateDelegate : public QStyledItemDelegate { public: using QStyledItemDelegate::QStyledItemDelegate; QString displayText(const QVariant &v,const QLocale &l) const override { if(v.metaType().id()==QMetaType::Double)return l.toString(v.toDouble(),'f',2); return v.metaType().id()==QMetaType::QDate ? v.toDate().toString("dd.MM.yyyy") : QStyledItemDelegate::displayText(v,l); } };
static QStringList labels(){ return {MainWindow::tr("#"),MainWindow::tr("Last name"),MainWindow::tr("First name"),MainWindow::tr("Patronymic"),MainWindow::tr("Equipment"),MainWindow::tr("Serial number"),MainWindow::tr("Malfunction"),MainWindow::tr("Acceptance date"),MainWindow::tr("Initial diagnostics"),MainWindow::tr("Full diagnostics"),MainWindow::tr("Materials used for repair"),MainWindow::tr("Money spent"),MainWindow::tr("Repair date"),MainWindow::tr("Customer requests"),MainWindow::tr("Money received"),MainWindow::tr("Return date"),MainWindow::tr("Comment")}; }
MainWindow::MainWindow(Database &database):db(database),ui(new Ui::MainWindow) {
 ui->setupUi(this);
 // Переключение языка и сохранение настройки.
 auto *group=new QActionGroup(this); group->setExclusive(true); group->addAction(ui->actionRussian); group->addAction(ui->actionEnglish);
 connect(ui->actionRussian,&QAction::triggered,this,[this]{if(!Language::set("ru")) QMessageBox::warning(this,tr("Settings"),tr("Could not change or save the language.")); updateLanguage();});
 connect(ui->actionEnglish,&QAction::triggered,this,[this]{if(!Language::set("en")) QMessageBox::warning(this,tr("Settings"),tr("Could not change or save the language.")); updateLanguage();});
 connect(ui->actionSettings,&QAction::triggered,this,[this]{SettingsDialog dlg(this); dlg.exec();});
 connect(ui->actionAbout,&QAction::triggered,this,[this]{AboutDialog dlg(this); dlg.exec();});
 connect(ui->actionStatistics,&QAction::triggered,this,[this]{StatisticsDialog dlg(db,this);dlg.exec();});
 updateLanguage(); ui->table->setColumnCount(labels().size()); ui->table->setHorizontalHeaderLabels(labels());
 ui->table->setItemDelegate(new DateDelegate(ui->table));
 ui->table->setSelectionBehavior(QAbstractItemView::SelectRows); ui->table->setSelectionMode(QAbstractItemView::SingleSelection); ui->table->setEditTriggers(QAbstractItemView::NoEditTriggers);
 connect(ui->add,&QPushButton::clicked,this,[this]{edit(false);}); connect(ui->edit,&QPushButton::clicked,this,[this]{edit(true);}); connect(ui->remove,&QPushButton::clicked,this,&MainWindow::remove);
 connect(ui->print,&QPushButton::clicked,this,[this]{TablePrinter::print(ui->table,windowTitle(),this);});
 connect(ui->warehouse,&QPushButton::clicked,this,[this]{WarehouseWindow dlg(db.connection(),this);dlg.exec();}); connect(ui->timesheet,&QPushButton::clicked,this,[this]{placeholder(tr("Timesheet"),3);}); connect(ui->clients,&QPushButton::clicked,this,[this]{placeholder(tr("Clients"),0);});
 connect(ui->search,&QLineEdit::textChanged,this,[this](const QString &s){for(int r=0;r<ui->table->rowCount();++r){bool found=s.isEmpty();for(int c=0;c<ui->table->columnCount();++c) if(ui->table->item(r,c)->text().contains(s,Qt::CaseInsensitive)) found=true;ui->table->setRowHidden(r,!found);}});
 connect(ui->table,&QTableWidget::cellDoubleClicked,this,[this](int,int){edit(true);});
 restoreGeometry(AppSettings::value("main/geometry").toByteArray()); ui->table->horizontalHeader()->restoreState(AppSettings::value("main/header").toByteArray()); reload();
}
MainWindow::~MainWindow(){AppSettings::setValue("main/geometry",saveGeometry());AppSettings::setValue("main/header",ui->table->horizontalHeader()->saveState());delete ui;}
void MainWindow::reload(){
 QSqlQuery q(db.connection()); if(!q.exec("SELECT id,"+Database::fields.join(',')+" FROM service ORDER BY id")){QMessageBox::critical(this,"SQLite",q.lastError().text());return;}
 ui->table->setSortingEnabled(false);ui->table->setRowCount(0);
 while(q.next()){int r=ui->table->rowCount();ui->table->insertRow(r);for(int c=0;c<labels().size();++c){auto *item=new QTableWidgetItem; if(c==0)item->setData(Qt::DisplayRole,q.value(c).toLongLong());else if(c==7||c==12||c==15){auto date=QDate::fromString(q.value(c).toString(),Qt::ISODate);item->setData(Qt::DisplayRole,date.isValid()?QVariant(date):QVariant());}else if(c==11||c==14)item->setData(Qt::DisplayRole,q.value(c).toLongLong()/100.0);else item->setText(q.value(c).toString());ui->table->setItem(r,c,item);}}
 ui->table->setSortingEnabled(true);const auto filter=ui->search->text();for(int r=0;r<ui->table->rowCount();++r){bool found=filter.isEmpty();for(int c=0;c<labels().size();++c)found|=ui->table->item(r,c)->text().contains(filter,Qt::CaseInsensitive);ui->table->setRowHidden(r,!found);}
}
qlonglong MainWindow::selectedId() const {int r=ui->table->currentRow();return r<0||ui->table->isRowHidden(r)?0:ui->table->item(r,0)->data(Qt::DisplayRole).toLongLong();}
void MainWindow::edit(bool existing){
 const auto id=selectedId();if(existing&&!id)return;
 QStringList values;for(int i=0;i<Database::fields.size();++i)values<<QString();
 if(existing){QSqlQuery q(db.connection());q.prepare("SELECT "+Database::fields.join(',')+" FROM service WHERE id=?");q.addBindValue(id);if(!q.exec()||!q.next()){QMessageBox::warning(this,"SQLite",tr("Record unavailable: ")+q.lastError().text());return;}for(int i=0;i<Database::fields.size();++i)values[i]=q.value(i).toString();}
 QDialog dlg(this);dlg.setWindowTitle(existing?tr("Edit order"):tr("New order"));auto *outer=new QVBoxLayout(&dlg);auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);auto *body=new QWidget;auto *form=new QFormLayout(body);scroll->setWidget(body);outer->addWidget(scroll);QList<QWidget*> editors;QList<QCheckBox*> checks;
 for(int i=0;i<Database::fields.size();++i){int c=i+1;QWidget *w=nullptr;QCheckBox *check=nullptr;if(c==7||c==12||c==15){auto *container=new QWidget;auto *layout=new QVBoxLayout(container);check=new QCheckBox(tr("Specified"));auto *date=new QDateEdit;date->setCalendarPopup(true);date->setDisplayFormat("dd.MM.yyyy");auto d=QDate::fromString(values[i],Qt::ISODate);date->setDate(d.isValid()?d:QDate::currentDate());check->setChecked(d.isValid()||(!existing&&c==7));date->setEnabled(check->isChecked());connect(check,&QCheckBox::toggled,date,&QWidget::setEnabled);layout->addWidget(check);layout->addWidget(date);form->addRow(labels().at(c),container);w=date;}else if(c==11||c==14){auto *e=new QDoubleSpinBox;e->setDecimals(2);e->setRange(0,999999999999.99);e->setValue(values[i].toLongLong()/100.0);form->addRow(labels().at(c),e);w=e;}else if(c>=6){auto *e=new QPlainTextEdit(values[i]);e->setMaximumHeight(90);form->addRow(labels().at(c),e);w=e;}else{auto *e=new QLineEdit(values[i]);form->addRow(labels().at(c),e);w=e;}editors<<w;checks<<check;}
 // Дополнительные расходы хранятся отдельно от себестоимости запчастей.
 auto *extra=qobject_cast<QDoubleSpinBox*>(editors[10]);
 if(existing){QSqlQuery e(db.connection());e.prepare("SELECT extra_cost FROM service WHERE id=?");e.addBindValue(id);if(!e.exec()||!e.next()){QMessageBox::critical(this,"SQLite",e.lastError().text());return;}extra->setValue(e.value(0).toLongLong()/100.0);}
 if(auto *label=qobject_cast<QLabel*>(form->labelForField(extra)))label->setText(tr("Additional repair expenses"));
 // Выбор материалов по идентификаторам склада, а не по свободному тексту.
 QMap<qlonglong,qlonglong> desired; QMap<qlonglong,QString> names;
 QSqlQuery materials(db.connection());materials.prepare("SELECT item_id,planned FROM repair_materials WHERE order_id=?");materials.addBindValue(existing?id:0);if(!materials.exec()){QMessageBox::critical(this,"SQLite",materials.lastError().text());return;}while(materials.next())desired[materials.value(0).toLongLong()]=materials.value(1).toLongLong();materials.finish();
 auto *pick=new QPushButton(tr("Select stock materials"));form->addRow(pick);
 connect(pick,&QPushButton::clicked,&dlg,[&]{QDialog chooser(&dlg);chooser.setWindowTitle(tr("Select stock materials"));QVBoxLayout layout(&chooser);QTableWidget table(0,4);table.setHorizontalHeaderLabels({tr("#"),tr("Item name"),tr("Available"),tr("Quantity")});layout.addWidget(&table);QSqlQuery q(db.connection());if(!q.exec(QString("SELECT id,name||' / '||article||' / '||serial_number,quantity-(SELECT coalesce(sum(planned-used),0) FROM repair_materials WHERE item_id=warehouse.id AND order_id<>%1)+coalesce((SELECT used FROM repair_materials WHERE item_id=warehouse.id AND order_id=%1),0) FROM warehouse ORDER BY id").arg(existing?id:0))){QMessageBox::critical(&chooser,"SQLite",q.lastError().text());return;}while(q.next()){int r=table.rowCount();table.insertRow(r);auto key=q.value(0).toLongLong();names[key]=q.value(1).toString();for(int c=0;c<3;++c){auto *item=new QTableWidgetItem(q.value(c).toString());item->setFlags(item->flags()&~Qt::ItemIsEditable);table.setItem(r,c,item);}
        auto *spin = new QSpinBox;
        // Получаем доступное количество запчастей.
        const qlonglong available = q.value(2).toLongLong();
        // Ограничиваем допустимое количество.
        const qlonglong maximum = qBound<qlonglong>(
            0LL,
            available,
            1000000000LL
        );
        // Устанавливаем диапазон выбора количества.
        spin->setRange(0, static_cast<int>(maximum));
        spin->setValue(desired.value(key));
        table.setCellWidget(r, 3, spin);
    }QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);layout.addWidget(&buttons);connect(&buttons,&QDialogButtonBox::accepted,&chooser,&QDialog::accept);connect(&buttons,&QDialogButtonBox::rejected,&chooser,&QDialog::reject);chooser.resize(650,400);if(chooser.exec()!=QDialog::Accepted)return;desired.clear();QStringList descriptions;for(int r=0;r<table.rowCount();++r){auto key=table.item(r,0)->text().toLongLong();auto n=qobject_cast<QSpinBox*>(table.cellWidget(r,3))->value();if(n){desired[key]=n;descriptions<<names[key]+" × "+QString::number(n);}}qobject_cast<QPlainTextEdit*>(editors[9])->setPlainText(descriptions.join("\n"));});
 if(existing){auto *history=new QPushButton(tr("Material history"));form->addRow(history);connect(history,&QPushButton::clicked,&dlg,[&]{QDialog h(&dlg);h.setWindowTitle(tr("Material history"));QVBoxLayout l(&h);QTableWidget t(0,5);t.setHorizontalHeaderLabels({tr("Date and time"),tr("Item name"),tr("Quantity"),tr("Unit price"),tr("Operation type")});t.setEditTriggers(QAbstractItemView::NoEditTriggers);l.addWidget(&t);QSqlQuery q(db.connection());q.prepare("SELECT created_at,item_name,delta,unit_cost,kind FROM warehouse_movements WHERE order_id=? ORDER BY id DESC");q.addBindValue(id);if(!q.exec()){QMessageBox::critical(&h,"SQLite",q.lastError().text());return;}while(q.next()){int r=t.rowCount();t.insertRow(r);for(int c=0;c<5;++c)t.setItem(r,c,new QTableWidgetItem(c==3?QLocale().toString(q.value(c).toDouble()/100,'f',2):c==4? (q.value(2).toLongLong()<0?tr("Repair consumption"):tr("Repair return")):q.value(c).toString()));}h.resize(750,400);h.exec();});}
 auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);outer->addWidget(buttons);connect(buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
 connect(buttons,&QDialogButtonBox::accepted,&dlg,[&]{auto connection=db.connection();if(!connection.transaction()){QMessageBox::critical(&dlg,"SQLite",connection.lastError().text());return;}QSqlQuery q(connection);QStringList parts;for(const auto &f:Database::fields)parts<<(existing?f+"=?":"?");q.prepare(existing?"UPDATE service SET "+parts.join(',')+" WHERE id=?":"INSERT INTO service ("+Database::fields.join(',')+") VALUES ("+parts.join(',')+")");for(int i=0;i<editors.size();++i){auto *w=editors[i];if(auto *e=qobject_cast<QLineEdit*>(w))q.addBindValue(e->text());else if(auto *e=qobject_cast<QPlainTextEdit*>(w))q.addBindValue(e->toPlainText());else if(auto *e=qobject_cast<QDoubleSpinBox*>(w))q.addBindValue(qRound64(e->value()*100));else if(auto *e=qobject_cast<QDateEdit*>(w))q.addBindValue(checks[i]->isChecked()?QVariant(e->date().toString(Qt::ISODate)):QVariant());}if(existing)q.addBindValue(id);if(!q.exec()){connection.rollback();QMessageBox::critical(&dlg,"SQLite",q.lastError().text());return;}auto order=existing?id:q.lastInsertId().toLongLong();QString error;qlonglong cost=0;bool had=false;QSqlQuery old(connection);old.prepare("SELECT 1 FROM repair_materials WHERE order_id=? LIMIT 1");old.addBindValue(order);if(!old.exec()){connection.rollback();QMessageBox::critical(&dlg,"SQLite",old.lastError().text());return;}had=old.next();old.finish();if(!WarehouseManager::apply(connection,order,desired,checks[11]->isChecked(),error,cost)){connection.rollback();QMessageBox::critical(&dlg,"SQLite",error);return;}{q.prepare("UPDATE service SET money_spent=?,extra_cost=? WHERE id=?");auto additional=qRound64(extra->value()*100);if(cost>std::numeric_limits<qlonglong>::max()-additional){connection.rollback();return;}q.addBindValue(cost+additional);q.addBindValue(additional);q.addBindValue(order);if(!q.exec()){connection.rollback();QMessageBox::critical(&dlg,"SQLite",q.lastError().text());return;}}if(!connection.commit()){connection.rollback();QMessageBox::critical(&dlg,"SQLite",connection.lastError().text());return;}dlg.accept();});dlg.resize(720,650);if(dlg.exec()==QDialog::Accepted)reload();
}
void MainWindow::remove(){auto id=selectedId();if(!id)return;if(QMessageBox::question(this,tr("Delete"),tr("Delete the selected order?"))!=QMessageBox::Yes)return;auto connection=db.connection();if(!connection.transaction())return;QString error;qlonglong cost;if(!WarehouseManager::apply(connection,id,{},false,error,cost)){connection.rollback();QMessageBox::critical(this,"SQLite",error);return;}QSqlQuery q(connection);q.prepare("DELETE FROM service WHERE id=?");q.addBindValue(id);if(!q.exec()||!connection.commit()){connection.rollback();QMessageBox::critical(this,"SQLite",q.lastError().text());}else reload();}
void MainWindow::placeholder(const QString &name,int columns){QDialog dlg(this);dlg.setWindowTitle(name);auto *layout=new QVBoxLayout(&dlg);layout->addWidget(new QLabel(tr("Fields and operations will be defined in the next stage.")));auto *table=new QTableWidget(0,columns);QStringList headers;for(int i=1;i<=columns;++i)headers<<tr("Field %1").arg(i);table->setHorizontalHeaderLabels(headers);layout->addWidget(table);auto *print=new QPushButton(tr("Print"));layout->addWidget(print);connect(print,&QPushButton::clicked,&dlg,[&]{TablePrinter::print(table,name,&dlg);});dlg.resize(700,400);dlg.exec();}

void MainWindow::updateLanguage(){ ui->retranslateUi(this); ui->table->setHorizontalHeaderLabels(labels()); ui->actionRussian->setChecked(Language::current()=="ru"); ui->actionEnglish->setChecked(Language::current()=="en"); }
void MainWindow::changeEvent(QEvent *event){ QMainWindow::changeEvent(event); if(event->type()==QEvent::LanguageChange) updateLanguage(); }
