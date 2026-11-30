#pragma once
#include "barcat.h"
#include <QObject>
#include <QCameraDevice>
#include <QVideoFrame>
#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QHash>
#include <QList>
class QCamera;
class QMediaCaptureSession;
class QVideoSink;
// Все методы экземпляра вызываются только из потока владельца QObject.
class BARCAT_API BarCatScanner final : public QObject {
    Q_OBJECT
public:
    explicit BarCatScanner(QObject *parent = nullptr);
    ~BarCatScanner() override;
    static QList<QCameraDevice> cameras();
    bool start(const QCameraDevice &device = {});
    void stop();
    bool setTorch(bool enabled);
    bool setAutoFocus();
    void setInterval(int milliseconds);
    void setRepeatDelay(int milliseconds);
    void setAdaptiveInterval(bool enabled);
    QVideoSink *videoSink() const;
signals:
    void barCatDetected(quint32 id);
    void errorOccurred(const QString &message);
private:
    void processFrame(const QVideoFrame &frame);
    QCamera *camera_ = nullptr;
    QMediaCaptureSession *session_;
    QVideoSink *sink_;
    QFutureWatcher<std::optional<quint32>> watcher_;
    QElapsedTimer clock_;
    QHash<quint32,qint64> seen_;
    qint64 lastFrame_ = -100000;
    int interval_ = 120, repeatDelay_ = 2000;
    bool running_ = false, busy_ = false;
    bool adaptive_ = false;
    int adaptiveMs_ = 0;
    quint64 generation_ = 0, jobGeneration_ = 0;
};
