#pragma once
#include <QDialog>
#include "database.h"
namespace Ui { class StatisticsDialog; }
class StatisticsDialog : public QDialog {
 Q_OBJECT
 Database &db; Ui::StatisticsDialog *ui;
 void refresh();
 void setPeriod(int index);
 QString reportTitle;
public:
 explicit StatisticsDialog(Database &database,QWidget *parent=nullptr);
 ~StatisticsDialog() override;
};
