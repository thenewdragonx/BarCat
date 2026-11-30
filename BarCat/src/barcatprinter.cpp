#include "barcatprinter.h"
#include <QSaveFile>
#include <QPdfWriter>
#include <QPrinter>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QPainter>
#include <QFont>
#include <QSvgRenderer>
#include <QPageLayout>
#include <QPageSize>
#include <cmath>
namespace {
bool setup(QPagedPaintDevice &d,const BarCatPrintOptions &o) {
    auto valid=[](double v){return std::isfinite(v)&&v>=0&&v<=10000;};
    if(!valid(o.paperMm.width())||!valid(o.paperMm.height())||o.paperMm.isEmpty()||!valid(o.gapMm.width())||!valid(o.gapMm.height())||!valid(o.marginsMm.left())||!valid(o.marginsMm.right())||!valid(o.marginsMm.top())||!valid(o.marginsMm.bottom())||!(o.calibration.width()>=0.9&&o.calibration.width()<=1.1&&o.calibration.height()>=0.9&&o.calibration.height()<=1.1)||o.copies<1||o.copies>10000)return false;
    return d.setPageLayout(QPageLayout(QPageSize(o.paperMm,QPageSize::Millimeter,QString(),QPageSize::ExactMatch),QPageLayout::Portrait,o.marginsMm,QPageLayout::Millimeter));
}
// Координаты в миллиметрах; учитываем фактическую печатную область драйвера.
bool render(QPagedPaintDevice &d,const QList<quint32>& ids,const BarCatPrintOptions &o){
    if(ids.isEmpty()||o.copies<1||o.copies>10000||ids.size()>1000000/o.copies)return false;
    const auto area=d.pageLayout().paintRect(QPageLayout::Millimeter);
    const double w=35*o.calibration.width(),h=15*o.calibration.height(),cellH=h+(o.showId?4:0);
    const double sx=w+o.gapMm.width(),sy=cellH+o.gapMm.height();
    const int cols=int(std::floor((area.width()+o.gapMm.width()+1e-7)/sx)),rows=int(std::floor((area.height()+o.gapMm.height()+1e-7)/sy));
    if(cols<1||rows<1)return false;
    QPainter p;if(!p.begin(&d))return false;
    const int capacity=cols*rows; qsizetype index=0;
    for(auto id:ids){QSvgRenderer svg(BarCat::encodeSvg(id));if(!svg.isValid()){p.end();return false;}
        for(int c=0;c<o.copies;++c,++index){
            if(index&&index%capacity==0&&!d.newPage()){p.end();return false;}
            p.resetTransform();p.scale(d.logicalDpiX()/25.4,d.logicalDpiY()/25.4);
            const int slot=int(index%capacity);const double x=(slot%cols)*sx,y=(slot/cols)*sy;
            svg.render(&p,QRectF(x,y,w,h));
            if(o.showId){p.save();p.resetTransform();const double dx=d.logicalDpiX()/25.4,dy=d.logicalDpiY()/25.4;QFont f=p.font();f.setPointSizeF(7);p.setFont(f);p.drawText(QRectF(x*dx,(y+h)*dy,w*dx,4*dy),Qt::AlignCenter,QString::number(id));p.restore();}
        }
    }
    return p.end();
}
}
bool BarCatPrinter::saveSvg(quint32 id,const QString &path){QSaveFile f(path);auto data=BarCat::encodeSvg(id);return f.open(QIODevice::WriteOnly)&&f.write(data)==data.size()&&f.commit();}
bool BarCatPrinter::savePng(quint32 id,const QString &path,int dpi){QSaveFile f(path);auto image=BarCat::encode(id,dpi);return !image.isNull()&&f.open(QIODevice::WriteOnly)&&image.save(&f,"PNG")&&f.commit();}
bool BarCatPrinter::savePdf(const QList<quint32>& ids,const QString &path,const BarCatPrintOptions &o){QSaveFile f(path);if(!f.open(QIODevice::WriteOnly))return false;{QPdfWriter d(&f);d.setResolution(600);if(!setup(d,o)||!render(d,ids,o))return false;}return f.commit();}
bool BarCatPrinter::print(QPrinter &d,const QList<quint32>& ids,const BarCatPrintOptions &o){d.setFullPage(false);return setup(d,o)&&render(d,ids,o);}
bool BarCatPrinter::printDialog(const QList<quint32>& ids,const BarCatPrintOptions &o,QWidget *parent){QPrinter d(QPrinter::HighResolution);d.setFullPage(false);if(!setup(d,o))return false;QPrintDialog dialog(&d,parent);return dialog.exec()==QDialog::Accepted&&render(d,ids,o);}
bool BarCatPrinter::preview(const QList<quint32>& ids,const BarCatPrintOptions &o,QWidget *parent){QPrinter d(QPrinter::HighResolution);d.setFullPage(false);if(!setup(d,o))return false;QPrintPreviewDialog dialog(&d,parent);bool ok=false;QObject::connect(&dialog,&QPrintPreviewDialog::paintRequested,&dialog,[&](QPrinter *p){ok=render(*p,ids,o);});dialog.exec();return ok;}
