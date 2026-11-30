#include "barcat.h"
#include <QCoreApplication>
#include <QImage>
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);
 if(BarCat::version()!=QByteArray("1.0.0-rc4")||BarCat::formatVersion()!=3)return 1;
 if(!BarCat::encode(0,202).isNull()||!BarCat::encode(0,2401).isNull())return 2;
 if(BarCat::decode(QImage{})||BarCat::validate(QImage{}))return 3;
 for(quint32 id:{0u,1u,0xffffffffu}){
  auto img=BarCat::encode(id,600);
  if(img.isNull()||BarCat::encodeSvg(id).isEmpty())return 4;
  if(BarCat::decodeDetailed(img,-1)||BarCat::decodeDetailed(img,101))return 5;
  auto r=BarCat::decodeDetailed(img);
  if(!r||r->id!=id||r->formatVersion!=3||r->confidence<0||r->confidence>100)return 6;
 }
 return 0;
}
