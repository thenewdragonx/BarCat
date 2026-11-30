#pragma once
#include <QMainWindow>
#include "database.h"
namespace Ui { class MainWindow; }
class MainWindow : public QMainWindow {
 Q_OBJECT
 Database &db; Ui::MainWindow *ui;
 void reload(); void edit(bool existing); void remove(); void placeholder(const QString &name,int columns);
 qlonglong selectedId() const;
protected:
 void changeEvent(QEvent *event) override;
private:
 void updateLanguage();
public:
 explicit MainWindow(Database &database); ~MainWindow() override;
};
