#include "barcat.h"
#include <QGuiApplication>
#include <QSvgRenderer>
#include <QPainter>
namespace legacy1 {
// CRC-12: полином 0x80F, начальное значение 0, MSB-first.
quint16 checksum(quint64 data) {
    quint16 crc=0;
    for(int i=35;i>=0;--i) {
        const bool feedback=((crc>>11)&1)^((data>>i)&1);
        crc=(crc<<1)&0xfff;
        if(feedback) crc^=0x80f;
    }
    return crc;
}
quint64 word(quint32 id) {
    const quint64 data=(quint64(1)<<32)|id;
    return (data<<12)|checksum(data);
}
// Координаты в десятых долях миллиметра. 24 пары полос.
constexpr int x0=95, pitch=9;
QByteArray encodeSvg(quint32 id) {
    const quint64 w=word(id);
    QByteArray s=R"(<svg xmlns="http://www.w3.org/2000/svg" width="35mm" height="15mm" viewBox="0 0 350 150"><rect width="350" height="150" fill="white"/><g fill="black"><path d="M18 67 L18 19 L39 34 L65 34 L86 19 L86 68 Q86 92 52 92 Q18 92 18 67Z"/><path d="M95 48 Q190 23 311 48 L311 56 L95 56Z"/><path d="M95 106 H311 V113 H95Z"/><path d="M310 55 Q340 53 329 23 L337 20 Q350 65 310 66Z"/>)";
    // Два бита в каждой полосе: четыре различимые ширины.
    for(int i=0;i<24;++i) {
        int v=int((w>>(46-2*i))&3);
        s+="<rect x=\""+QByteArray::number(x0+i*pitch)+"\" y=\"56\" width=\""+QByteArray::number(2+2*v)+"\" height=\"50\"/>";
    }
    // Лапы дублируют четыре младших бита идентификатора.
    for(int i=0;i<4;++i) {
        int x=110+i*58, d=((id>>i)&1)?8:-8;
        s+="<path d=\"M"+QByteArray::number(x)+" 112 v18 h"+QByteArray::number(d)+" v6 h"+QByteArray::number(-d-9)+" v-24 Z\"/>";
    }
    s+=R"(</g><g fill="white"><circle cx="37" cy="59" r="5"/><circle cx="67" cy="59" r="5"/></g></svg>)";
    return s;
}

}
namespace legacy2 {
// CRC-12: полином 0x80F, начальное значение 0, MSB-first.
quint16 checksum(quint64 data) {
    quint16 crc=0;
    for(int i=35;i>=0;--i) {
        const bool feedback=((crc>>11)&1)^((data>>i)&1);
        crc=(crc<<1)&0xfff;
        if(feedback) crc^=0x80f;
    }
    return crc;
}
quint64 word(quint32 id, int version) {
    const quint64 data=(quint64(version)<<32)|id;
    return (data<<12)|checksum(data);
}
// Координаты в десятых долях миллиметра. 24 пары полос.
constexpr int x0=95, pitch=9;
QByteArray encodeSvg(quint32 id) {
    const quint64 w=word(id,2);
    QByteArray s=R"(<svg xmlns="http://www.w3.org/2000/svg" width="35mm" height="15mm" viewBox="0 0 350 150"><rect width="350" height="150" fill="white"/><g fill="black">)";
    // Голова и уши меняются независимо, не перекрывая область данных.
    const int tilt=int((id>>4)&3)*3-4;
    s+="<g transform=\"rotate("+QByteArray::number(tilt)+" 52 65)\">";
    s+=(id&256)?R"(<path d="M18 67 L12 23 L40 36 L64 36 L88 15 L86 68 Q86 92 52 92 Q18 92 18 67Z"/>)":R"(<path d="M18 67 L20 15 L40 34 L64 34 L90 23 L86 68 Q86 92 52 92 Q18 92 18 67Z"/>)";
    s+=R"(<g fill="white"><circle cx="37" cy="59" r="5"/><circle cx="67" cy="59" r="5"/><path d="M47 73 H57 L52 78Z"/></g></g><path d="M95 48 Q190 23 311 48 L311 56 L95 56Z"/><path d="M95 106 H311 V113 H95Z"/>)";
    // Хвост: четыре формы, вне зоны полос.
    static const char *tails[]={"M312 51 Q339 48 329 19", "M312 51 Q345 35 320 15", "M312 51 Q341 65 340 34", "M312 51 Q329 30 341 23"};
    s+="<path fill=\"none\" stroke=\"black\" stroke-width=\"6\" stroke-linecap=\"round\" d=\""+QByteArray(tails[(id>>6)&3])+"\"/>";
    // Четыре фиксированные метки; верхняя левая отличается размером.
    s+=R"(<rect x="92" y="12" width="8" height="8"/><rect x="306" y="13" width="6" height="6"/><rect x="93" y="136" width="6" height="6"/><rect x="306" y="136" width="6" height="6"/>)";
    // Два бита в каждой полосе: четыре различимые ширины.
    for(int i=0;i<24;++i) {
        int v=int((w>>(46-2*i))&3);
        s+="<rect x=\""+QByteArray::number(x0+i*pitch)+"\" y=\"56\" width=\""+QByteArray::number(2+2*v)+"\" height=\"50\"/>";
    }
    // Лапы дублируют четыре младших бита идентификатора.
    for(int i=0;i<4;++i) {
        int x=110+i*58, d=((id>>i)&1)?8:-8;
        s+="<path d=\"M"+QByteArray::number(x)+" 112 v18 h"+QByteArray::number(d)+" v6 h"+QByteArray::number(-d-9)+" v-24 Z\"/>";
    }
    s+="</g></svg>";
    return s;
}

}
int main(int argc,char **argv){
 QGuiApplication app(argc,argv);
 for(quint32 id:{0u,1u,173u,123456u,0xffffffffu})for(int version:{1,2,3}){
  auto svg=version==1?legacy1::encodeSvg(id):version==2?legacy2::encodeSvg(id):BarCat::encodeSvg(id);
  QImage image(1050,450,QImage::Format_RGB32);image.fill(Qt::white);
  QSvgRenderer renderer(svg);if(!renderer.isValid())return 1;
  QPainter painter(&image);renderer.render(&painter,QRectF(image.rect()));painter.end();
  auto result=BarCat::decodeDetailed(image);
  if(!result||result->id!=id||result->formatVersion!=version)return 2;
 }
 return 0;
}
