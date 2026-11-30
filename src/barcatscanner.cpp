#include "barcatscanner.h"
#include <QCamera>
#include <QMediaDevices>
#include <QMediaCaptureSession>
#include <QVideoSink>
#include <QThread>
#include <QtConcurrent/QtConcurrentRun>
#include <QCoreApplication>
#include <QPermissions>
BarCatScanner::BarCatScanner(QObject *parent) : QObject(parent),
    session_(new QMediaCaptureSession(this)), sink_(new QVideoSink(this)) {
    clock_.start();
    session_->setVideoSink(sink_);
    connect(sink_, &QVideoSink::videoFrameChanged, this, &BarCatScanner::processFrame);
    connect(&watcher_, &QFutureWatcherBase::finished, this, [this] {
        busy_ = false;
        if (!running_ || jobGeneration_ != generation_) return;
        if (adaptive_) adaptiveMs_ = int(qBound<qint64>(0LL, clock_.elapsed() - lastFrame_, 10000LL));
        const auto result = watcher_.result();
        if (!result) return;
        const auto now = clock_.elapsed();
        // Ограничиваем размер истории повторных распознаваний.
        for (auto it = seen_.begin(); it != seen_.end();) {
            if (now - it.value() >= repeatDelay_) it = seen_.erase(it); else ++it;
        }
        if (seen_.contains(*result)) return;
        seen_.insert(*result, now);
        emit barCatDetected(*result);
    });
}
BarCatScanner::~BarCatScanner() { stop(); watcher_.waitForFinished(); }
QList<QCameraDevice> BarCatScanner::cameras() { return QMediaDevices::videoInputs(); }
QVideoSink *BarCatScanner::videoSink() const { return sink_; }
void BarCatScanner::setInterval(int ms) { interval_ = qBound(30, ms, 10000); }
void BarCatScanner::setAdaptiveInterval(bool enabled) { adaptive_ = enabled; adaptiveMs_ = 0; }
void BarCatScanner::setRepeatDelay(int ms) { repeatDelay_ = qBound(0, ms, 600000); }
bool BarCatScanner::start(const QCameraDevice &device) {
    stop();
    if (!QCoreApplication::instance() || QCoreApplication::instance()->checkPermission(QCameraPermission{}) != Qt::PermissionStatus::Granted) {
        emit errorOccurred(tr("Camera permission required")); return false;
    }
    auto selected = device.isNull() ? QMediaDevices::defaultVideoInput() : device;
    if (selected.isNull()) { emit errorOccurred(tr("No camera available")); return false; }
    camera_ = new QCamera(selected, this);
    connect(camera_, &QCamera::errorOccurred, this, [this](QCamera::Error, const QString &s){ emit errorOccurred(s); });
    session_->setCamera(camera_);
    running_ = true; lastFrame_ = -100000; adaptiveMs_ = 0;
    camera_->start(); setAutoFocus(); return true;
}
void BarCatScanner::stop() {
    running_ = false; ++generation_; seen_.clear();
    if (camera_) { camera_->stop(); session_->setCamera(nullptr); delete camera_; camera_ = nullptr; }
}
void BarCatScanner::processFrame(const QVideoFrame &frame) {
    // Не накапливаем очередь: новый кадр пропускается, пока занят декодер.
    if (!running_ || !frame.isValid() || busy_) return;
    const auto now = clock_.elapsed();
    if (now - lastFrame_ < qMax(interval_, adaptiveMs_)) return;
    lastFrame_ = now;
    const QImage image = frame.toImage();
    if (image.isNull()) return;
    jobGeneration_ = generation_;
    busy_ = true;
    watcher_.setFuture(QtConcurrent::run([image]{ return BarCat::decode(image); }));
}

// Возможности зависят от оборудования и мультимедийного backend.
bool BarCatScanner::setTorch(bool enabled) {
    if (!camera_) return false;
    const auto mode = enabled ? QCamera::TorchOn : QCamera::TorchOff;
    if (!camera_->isTorchModeSupported(mode)) return false;
    camera_->setTorchMode(mode); return true;
}
bool BarCatScanner::setAutoFocus() {
    if (!camera_ || !camera_->isFocusModeSupported(QCamera::FocusModeAuto)) return false;
    camera_->setFocusMode(QCamera::FocusModeAuto); return true;
}
