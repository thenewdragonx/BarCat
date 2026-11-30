#include "barcat.h"
#include "rs.h"
#include "crc.h"
#include <QPainter>
#include <QSvgRenderer>
#include <QtMath>
#include <QTransform>
#include <QPolygonF>
#include <algorithm>
#include <vector>
#include <array>
#include <cmath>
#include <mutex>
namespace {
quint64 word(quint32 id, int version) {
    const quint64 data=(quint64(version)<<32)|id;
    return (data<<12)|bc::checksum(data);
}
// Координаты в десятых долях миллиметра. 24 пары полос.
constexpr int x0=95, pitch=9;
}
QByteArray BarCat::encodeSvg(quint32 id) {
    const auto w=bc::encode(word(id,3));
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
    for(int i=0;i<32;++i) {
        int v=(w[i/2]>>(i%2?0:2))&3;
        s+="<rect x=\""+QByteArray::number(x0+i*6.75)+"\" y=\"56\" width=\""+QByteArray::number(1.5+1.5*v)+"\" height=\"50\"/>";
    }
    // Лапы дублируют четыре младших бита идентификатора.
    for(int i=0;i<4;++i) {
        int x=110+i*58, d=((id>>i)&1)?8:-8;
        s+="<path d=\"M"+QByteArray::number(x)+" 112 v18 h"+QByteArray::number(d)+" v6 h"+QByteArray::number(-d-9)+" v-24 Z\"/>";
    }
    s+="</g></svg>";
    return s;
}
QImage BarCat::encode(quint32 id,int dpi) {
    if(dpi<203 || dpi>2400) return {};
    QImage img(qRound(35*dpi/25.4),qRound(15*dpi/25.4),QImage::Format_RGB32);
    if(img.isNull()) return {};
    img.fill(Qt::white);
    QSvgRenderer renderer(encodeSvg(id));
    QPainter p(&img); renderer.render(&p,QRectF(img.rect())); p.end();
    img.setDotsPerMeterX(qRound(dpi/0.0254)); img.setDotsPerMeterY(qRound(dpi/0.0254));
    return img;
}
namespace {
// Считывание в координатах исходной геометрии без создания выпрямленного кадра.
std::optional<BarCatDecodeResult> readWord(const QImage &g, const QTransform &t, bool modern=false) {
    auto sample=[&](double x,double y)->int {
        QPointF p=t.map(QPointF(x,y));
        if(!std::isfinite(p.x()) || !std::isfinite(p.y()) || p.x()<0 || p.y()<0 || p.x()>=g.width() || p.y()>=g.height()) return -1;
        return g.constScanLine(int(p.y()))[int(p.x())];
    };
    int corrected=0, voteSum=0;
    quint64 w=0; bc::Word symbols{}; std::vector<int> er;
    const double scale=modern?0.75:1.0;
    for(int i=0;i<(modern?32:24);++i) {
        int votes[4]={};
        for(int y: {65,72,80,88,95}) {
            const double x=x0+i*pitch*scale;
            int dark=sample(x+scale,y), light=sample(x+8.5*scale,y);
            if(dark<0 || light-dark<35) continue;
            int v=0; bool valid=true, white=false;
            for(int k=0;k<3;++k) {
                int p=sample(x+(3+2*k)*scale,y);
                if(p<0) {valid=false;break;}
                if(p<(dark+light)/2) {if(white) valid=false; ++v;} else white=true;
            }
            if(valid) ++votes[v];
        }
        int best=0; for(int j=1;j<4;++j) if(votes[j]>votes[best]) best=j;
        voteSum+=votes[best];
        if(votes[best]<3) { if(!modern)return {}; if(er.empty()||er.back()!=i/2)er.push_back(i/2); if(er.size()>4)return {}; }
        if(modern) symbols[i/2]|=best<<(i%2?0:2); else w=(w<<2)|quint64(best);
    }
    if(modern){const auto original=symbols; if(er.size()>4 || !bc::decode(symbols,er))return {}; for(int i=0;i<16;++i) corrected+=original[i]!=symbols[i];for(int i=0;i<12;++i)w=(w<<4)|symbols[i];}
    const quint64 data=w>>12;
    if((modern ? (data>>32)!=3 : ((data>>32)!=1 && (data>>32)!=2)) || bc::checksum(data)!=(w&0xfff)) return {};
    BarCatDecodeResult result;
    result.id=quint32(data); result.formatVersion=int(data>>32);
    result.correctedSymbols=corrected; result.erasedSymbols=int(er.size());
    result.confidence=std::clamp(60+25*voteSum/((modern?32:24)*5)-5*corrected-3*int(er.size()),0,85);
    return result;
}
// Сравнение только различающихся пикселей шаблонов; общие контуры не дают голосов.
void geometry(const QImage &g,const QTransform &t,BarCatDecodeResult &r) {
    if(r.formatVersion==1) return; // Для старого формата геометрия не гарантирована.
    const auto render=[](quint32 id){
        QImage img(350,150,QImage::Format_RGB32); img.fill(Qt::white);
        QSvgRenderer svg(BarCat::encodeSvg(id)); QPainter p(&img);
        svg.render(&p,QRectF(0,0,350,150)); p.end();
        return img.convertToFormat(QImage::Format_Grayscale8);
    };
    // Геометрия зависит только от младших 9 бит. Потокобезопасный ленивый кэш.
    struct Cache { std::array<QImage,64> images; std::array<quint32,64> keys{}; std::mutex mutex; };
    static Cache cache;
    const auto get=[&](quint32 id){
        const auto key=id&511u;
        std::lock_guard lock(cache.mutex);
        const auto slot=(key^(key>>6))%cache.images.size();
        auto &img=cache.images[slot];
        if(img.isNull() || cache.keys[slot]!=key) { img=render(key); cache.keys[slot]=key; }
        return img; // QImage использует неявное разделение данных.
    };
    const auto expected=get(r.id);
    if(expected.isNull()) return;
    struct Region {int shift,bits,x,y,w,h;};
    const Region regions[]={{0,1,96,114,26,24},{1,1,154,114,26,24},
        {2,1,212,114,26,24},{3,1,270,114,26,24},
        {4,2,5,8,88,86},{6,2,312,8,38,62},{8,1,5,8,88,86}};
    for(const auto &a:regions){
        const quint32 mask=((1u<<a.bits)-1)<<a.shift;
        bool reliable=true, match=true;
        for(unsigned v=0;v<(1u<<a.bits);++v){
            const quint32 other=(r.id&~mask)|(v<<a.shift);
            if(other==r.id) continue;
            const auto alternative=get(other);
            if(alternative.isNull()) { reliable=false; continue; }
            int count=0, sum=0;
            for(int y=a.y;y<a.y+a.h;++y)for(int x=a.x;x<a.x+a.w;++x){
                const int e=expected.constScanLine(y)[x], b=alternative.constScanLine(y)[x];
                if(std::abs(e-b)<180)continue;
                const auto p=t.map(QPointF(x+0.5,y+0.5));
                if(!std::isfinite(p.x())||!std::isfinite(p.y())||p.x()<0||p.y()<0||p.x()>=g.width()||p.y()>=g.height())continue;
                const int observed=g.constScanLine(int(p.y()))[int(p.x())];
                sum+=std::abs(observed-b)-std::abs(observed-e); ++count;
            }
            if(count<8 || std::abs(sum)<count*25) reliable=false;
            else if(sum<0) match=false;
        }
        if(reliable){++r.geometryChecked; if(match)++r.geometryMatches;}
    }
    r.confidence=std::clamp(r.confidence+15*r.geometryMatches/7-15*(r.geometryChecked-r.geometryMatches),0,100);
}
struct Mark { QPointF center; int area; };
// Поиск компактных тёмных компонент. Ограничение размера кадра и числа кандидатов.
std::vector<Mark> marks(const QImage &g,int threshold) {
    const int w=g.width(),h=g.height();
    std::vector<unsigned char> seen(size_t(w)*h,0);
    std::vector<int> queue; std::vector<Mark> out;
    out.reserve(16);
    for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
        int start=y*w+x;
        if(seen[start] || g.constScanLine(y)[x]>=threshold) continue;
        seen[start]=1; queue.clear(); queue.push_back(start);
        int l=x,r=x,u=y,d=y; double sx=0,sy=0;
        for(size_t k=0;k<queue.size();++k) {
            int p=queue[k], px=p%w,py=p/w; sx+=px;sy+=py;
            l=std::min(l,px);r=std::max(r,px);u=std::min(u,py);d=std::max(d,py);
            for(auto delta: {QPoint(-1,0),QPoint(1,0),QPoint(0,-1),QPoint(0,1)}) {
                int nx=px+delta.x(),ny=py+delta.y();
                if(nx<0||ny<0||nx>=w||ny>=h) continue;
                int q=ny*w+nx;
                if(!seen[q] && g.constScanLine(ny)[nx]<threshold) {seen[q]=1;queue.push_back(q);}
            }
        }
        int a=int(queue.size()),bw=r-l+1,bh=d-u+1;
        if(a>=9 && a<=w*h/100 && bw<=3*bh && bh<=3*bw && double(a)/(bw*bh)>0.43)
            {
            Mark candidate{QPointF(sx/a+0.5,sy/a+0.5),a};
            if(out.size()<16)out.push_back(candidate);
            else { auto smallest=std::min_element(out.begin(),out.end(),[](const Mark &a,const Mark &b){return a.area<b.area;}); if(a>smallest->area)*smallest=candidate; }
        }
    }
    const auto larger=[](const Mark&a,const Mark&b){return a.area>b.area;};
    const auto limit=std::min<size_t>(16,out.size());
    std::partial_sort(out.begin(),out.begin()+limit,out.end(),larger);
    out.resize(limit);
    return out;
}
}
std::optional<BarCatDecodeResult> BarCat::decodeDetailed(const QImage &image,int minimumConfidence) {
    if(minimumConfidence<0 || minimumConfidence>100)return {};
    auto accept=[&](const QImage &g,const QTransform &t,BarCatDecodeResult r)->std::optional<BarCatDecodeResult>{geometry(g,t,r); if(r.confidence<minimumConfidence)return {}; return r;};
    if(image.isNull() || image.width()<100 || image.height()<60) return {};
    QImage g=image;
    if(std::max(g.width(),g.height())>1600) g=g.scaled(1600,1600,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    if(g.format()!=QImage::Format_Grayscale8) g=g.convertToFormat(QImage::Format_Grayscale8);
    if(g.isNull() || g.width()<100 || g.height()<60) return {};
    if(qAbs(double(g.width())/g.height()-35.0/15)<0.04) {
        QTransform t; t.scale(g.width()/350.0,g.height()/150.0);
        if(auto id=readWord(g,t,true)) if(auto accepted=accept(g,t,*id))return accepted;
        if(auto id=readWord(g,t)) if(auto accepted=accept(g,t,*id))return accepted;
    }
    const QPolygonF src{QPointF(96,16),QPointF(309,16),QPointF(309,139),QPointF(96,139)};
    std::optional<BarCatDecodeResult> result;
    for(int threshold: {128,80,180}) {
        auto m=marks(g,threshold); int n=int(m.size());
        // Каждое выпуклое четырёхугольное множество имеет только четыре
        // циклических ориентации; исключаем обратный порядок до преобразования.
        for(int a=0;a<n;++a) for(int b=0;b<n;++b) {
          if(a==b)continue;
          for(int c=0;c<n;++c) {
            if(c==a||c==b)continue;
            for(int d=0;d<n;++d) {
            if(d==a||d==b||d==c)continue;
            // Перспектива может изменить относительную площадь меток.
            QPolygonF dst{m[a].center,m[b].center,m[c].center,m[d].center};
            double sign=0; bool convex=true;
            for(int i=0;i<4;++i) {
                QPointF v=dst[(i+1)%4]-dst[i], z=dst[(i+2)%4]-dst[(i+1)%4];
                double cross=v.x()*z.y()-v.y()*z.x();
                if(std::hypot(v.x(),v.y())<25 || std::abs(cross)<100 || (i && cross*sign<=0)) {convex=false;break;}
                sign=cross;
            }
            if(!convex || sign<0) continue;
            QTransform t; if(!QTransform::quadToQuad(src,dst,t)) continue;
            auto id=readWord(g,t,true); if(!id)id=readWord(g,t);
            if(id) {
                if(auto candidate=accept(g,t,*id)){
                    if(result && result->id!=candidate->id) return {};
                    if(!result || candidate->confidence>result->confidence)result=candidate;
                }
            }
        }
          }
        }
        if(result) return result;
    }
    return {};
}
std::optional<quint32> BarCat::decode(const QImage &image) {
    if(auto r=decodeDetailed(image))return r->id;
    return {};
}
bool BarCat::validate(const QImage &image) { return decode(image).has_value(); }

QByteArray BarCat::version() { return "1.0.0-rc3"; }
int BarCat::formatVersion() noexcept { return 3; }
