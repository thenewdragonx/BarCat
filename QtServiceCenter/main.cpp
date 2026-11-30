#include <QApplication>
#include "appsettings.h"
#include "language.h"
#include <QMessageBox>
#include "database.h"
#include "mainwindow.h"
int main(int argc, char **argv) {
 QApplication app(argc, argv);
 app.setOrganizationName("QtServiceCenter"); app.setApplicationName("QtServiceCenter");
 app.setApplicationVersion("0.2.4"); Language::set(AppSettings::value("language","ru").toString());
 Database db; QString error;
 if (!db.open(error)) { QMessageBox::critical(nullptr, "SQLite", error); return 1; }
 MainWindow window(db); window.show(); return app.exec();
}
