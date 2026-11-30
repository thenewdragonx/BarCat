#pragma once
#include <QDialog>
#include <QSqlDatabase>
namespace Ui { class WarehouseWindow; }
class WarehouseWindow : public QDialog {
 Q_OBJECT
public:
 explicit WarehouseWindow(QSqlDatabase db, QWidget *parent=nullptr);
 ~WarehouseWindow() override;
private:
 Ui::WarehouseWindow *ui;
 QSqlDatabase db;
 bool eventFilter(QObject *,QEvent *) override;
 void reload(); void filter(); void remove(); void sale(); void append(); void nextRow(); void saveRow(int); void summary();
 qlonglong selectedId() const;
};
