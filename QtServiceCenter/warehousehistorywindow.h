#pragma once
#include <QDialog>
#include <QSqlDatabase>
namespace Ui { class WarehouseHistoryWindow; }
class WarehouseHistoryWindow : public QDialog {
 Q_OBJECT
public:
 explicit WarehouseHistoryWindow(QSqlDatabase db,QWidget *parent=nullptr);
 ~WarehouseHistoryWindow() override;
private:
 Ui::WarehouseHistoryWindow *ui;
 QSqlDatabase db;
 void reload();
 void filter();
};
