#include "barcat.h"
#include <QGuiApplication>
#include <QPainter>
#include <QPolygonF>
#include <QTransform>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QDebug>
#include <algorithm>
#include <array>
#include <vector>
#include <QFile>
#include <QTextStream>
int main(int argc,char **argv){
 QGuiApplication app(argc,argv);
 QRandomGenerator rng(91827);
 const int count=argc>1?QString::fromLocal8Bit(argv[1]).toInt():10000;
 if(count<10 || count>100000)return 2;
 std::array<int,10> total{},correct{},wrong{},miss{};
 QElapsedTimer timer; timer.start(); qint64 ns=0; std::vector<qint64> timings; timings.reserve(count);
 for(int i=0;i<count;++i){
  int mode=i%10; ++total[mode]; quint32 id=rng.generate();
  QImage label=BarCat::encode(id,600), img=label;
  if(mode==1 || mode==2){
   img=QImage(1000,1000,QImage::Format_RGB32);img.fill(Qt::white);
   QPainter p(&img);p.translate(500,500);p.rotate(mode==1?double(rng.bounded(360)):90.0);p.drawImage(QPoint(-label.width()/2,-label.height()/2),label);
  }else if(mode==3){
   img=QImage(1000,600,QImage::Format_RGB32);img.fill(Qt::white);
   QPolygonF a{QPointF(0,0),QPointF(label.width(),0),QPointF(label.width(),label.height()),QPointF(0,label.height())};
   QPolygonF b{QPointF(70,80),QPointF(910,110),QPointF(850,490),QPointF(110,520)};
   QTransform t;if(!QTransform::quadToQuad(a,b,t))return 3;QPainter p(&img);p.setTransform(t);p.drawImage(0,0,label);
  }else if(mode==4){img=label.scaled(label.width()/3,label.height()/3,Qt::IgnoreAspectRatio,Qt::SmoothTransformation).scaled(label.size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation);}
  else if(mode==5 || mode==6 || mode==7){
   img=label.convertToFormat(QImage::Format_Grayscale8);
   for(int y=0;y<img.height();++y){auto *p=img.scanLine(y);for(int x=0;x<img.width();++x){int v=p[x];if(mode==5)v+=rng.bounded(61)-30;else if(mode==6)v=int(v*(0.45+0.55*x/img.width()));else if(x>img.width()/2 && x<img.width()*3/5)v=(v+255)/2;p[x]=std::clamp(v,0,255);}}
  }else if(mode==8){QPainter p(&img);p.fillRect(QRect(img.width()*45/100,img.height()*38/100, img.width()/50,img.height()/3),Qt::white);}
  else if(mode==9){img.fill(Qt::white);QPainter p(&img);for(int k=0;k<30;++k)p.fillRect(rng.bounded(img.width()),rng.bounded(img.height()),rng.bounded(20)+1,rng.bounded(20)+1,Qt::black);}
  QElapsedTimer one;one.start();auto result=BarCat::decode(img);const auto elapsed=one.nsecsElapsed(); ns+=elapsed; timings.push_back(elapsed);
  if(mode==9){if(result)++wrong[mode];else ++correct[mode];}else if(!result)++miss[mode];else if(*result==id)++correct[mode];else ++wrong[mode];
 }
 const char *names[]={"clean","rotation","90deg","perspective","blur","noise","shadow","glare","damage","negative"};
 bool ok=true;for(int j=0;j<10;++j){qInfo()<<names[j]<<total[j]<<correct[j]<<miss[j]<<wrong[j];if(wrong[j] || (j==0 && miss[j]))ok=false;}
 std::sort(timings.begin(),timings.end());
 QFile report(argc>2?QString::fromLocal8Bit(argv[2]):QStringLiteral("optical.csv"));
 if(!report.open(QIODevice::WriteOnly|QIODevice::Text))return 4;
 QTextStream out(&report); out<<"mode,total,correct,miss,wrong\n";
 for(int j=0;j<10;++j)out<<names[j]<<','<<total[j]<<','<<correct[j]<<','<<miss[j]<<','<<wrong[j]<<'\n';
 out.flush(); if(out.status()!=QTextStream::Ok)return 4;
 qInfo()<<"p50 ms"<<timings[(count-1)/2]/1e6<<"p95 ms"<<timings[(count-1)*95/100]/1e6;
 qInfo()<<"mean decode ms"<<double(ns)/count/1e6<<"total ms"<<timer.elapsed();return ok?0:1;
}
