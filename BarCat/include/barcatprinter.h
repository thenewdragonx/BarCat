#pragma once
#include "barcat.h"
#include <QList>
#include <QSizeF>
#include <QMarginsF>
#include <QString>
class QPrinter;
class QWidget;
class QPagedPaintDevice;
struct BarCatPrintOptions {
    QSizeF paperMm{210,297};
    QMarginsF marginsMm{10,10,10,10};
    QSizeF gapMm{2,2};
    QSizeF calibration{1,1};
    int copies=1;
    bool showId=false; // Подпись вне этикетки, дополнительные 4 мм.
};
class BARCAT_API BarCatPrinter final {
public:
    static bool saveSvg(quint32 id,const QString &path);
    static bool savePng(quint32 id,const QString &path,int dpi=600);
    static bool savePdf(const QList<quint32>& ids,const QString &path,const BarCatPrintOptions &options={});
    static bool print(QPrinter &printer,const QList<quint32>& ids,const BarCatPrintOptions &options={});
    static bool printDialog(const QList<quint32>& ids,const BarCatPrintOptions &options={},QWidget *parent=nullptr);
    static bool preview(const QList<quint32>& ids,const BarCatPrintOptions &options={},QWidget *parent=nullptr);
};
