#include "barcat.h"
#include <QCoreApplication>
#include <QRandomGenerator>
#include <QTransform>
#include <QPainter>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QRandomGenerator rng(12345);
    for(int dpi: {203,300,600}) {
        for(int i=0;i<1000;++i) {
            quint32 id=i==0?0:i==1?0xffffffffu:rng.generate();
            auto result=BarCat::decode(BarCat::encode(id,dpi));
            if(!result || *result!=id) return 1;
        }
    }
    for(int angle: {0,30,90,135,180,270,315}) {
        QImage canvas(900,900,QImage::Format_RGB32); canvas.fill(Qt::white);
        QPainter p(&canvas); p.translate(450,450); p.rotate(angle);
        auto label=BarCat::encode(123456,600); p.drawImage(QPoint(-label.width()/2,-label.height()/2),label); p.end();
        auto id=BarCat::decode(canvas); if(!id || *id!=123456) return 3;
    }
    QImage blank(413,177,QImage::Format_RGB32); blank.fill(Qt::white);
    return BarCat::validate(blank)?2:0;
}
