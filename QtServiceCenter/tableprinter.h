#pragma once
#include <QString>
class QTableWidget; class QWidget;
class TablePrinter {public: static void print(QTableWidget *table,const QString &title,QWidget *parent);};
