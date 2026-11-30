#include <QApplication>
#include <QSignalBlocker>
#include <QMainWindow>
#include <QPermissions>
#include <QMediaDevices>
#include <QVideoSink>
#include <QVideoFrame>
#include "barcatscanner.h"
#include "ui_scanner.h"
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QMainWindow window;
    Ui::Scanner ui; ui.setupUi(&window);
    BarCatScanner scanner;
    QList<QCameraDevice> devices;
    QMediaDevices media;
    auto refresh = [&]{ scanner.stop(); devices = scanner.cameras(); ui.cameras->clear(); for (const auto &d : devices) ui.cameras->addItem(d.description()); };
    QObject::connect(&media, &QMediaDevices::videoInputsChanged, &window, refresh);
    refresh();
    auto start = [&]{ int i = ui.cameras->currentIndex(); if (i >= 0 && i < devices.size()) scanner.start(devices.at(i)); };
    QObject::connect(ui.start, &QPushButton::clicked, &window, [&]{
        QCameraPermission permission;
        if (app.checkPermission(permission) == Qt::PermissionStatus::Undetermined)
            app.requestPermission(permission, &window, [&](const QPermission &p){ if (p.status() == Qt::PermissionStatus::Granted) start(); else ui.result->setText(QObject::tr("Camera permission denied")); });
        else if (app.checkPermission(permission) == Qt::PermissionStatus::Granted) start();
        else ui.result->setText(QObject::tr("Camera permission denied"));
    });
    QObject::connect(ui.stop, &QPushButton::clicked, &scanner, &BarCatScanner::stop);
    QObject::connect(&scanner, &BarCatScanner::barCatDetected, &window, [&](quint32 id){ui.result->setText(QString::number(id));});
    QObject::connect(&scanner, &BarCatScanner::errorOccurred, &window, [&](const QString &s){ui.result->setText(s);});
    QObject::connect(scanner.videoSink(), &QVideoSink::videoFrameChanged, &window, [&](const QVideoFrame &f){
        const auto image = f.toImage(); if (!image.isNull()) ui.preview->setPixmap(QPixmap::fromImage(image).scaled(ui.preview->size(), Qt::KeepAspectRatio, Qt::FastTransformation));
    });
    QObject::connect(ui.torch, &QPushButton::toggled, &window, [&](bool on){
        if (!scanner.setTorch(on)) { ui.result->setText(QObject::tr("Torch unavailable")); QSignalBlocker blocker(ui.torch); ui.torch->setChecked(false); }
    });
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &window, [&](Qt::ApplicationState state){
        if (state != Qt::ApplicationActive) { scanner.stop(); QSignalBlocker blocker(ui.torch); ui.torch->setChecked(false); }
    });
    window.show(); return app.exec();
}
