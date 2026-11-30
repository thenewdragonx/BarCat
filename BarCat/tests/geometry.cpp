#include "barcat.h"
#include <QCoreApplication>
#include <QPainter>
#include <iostream>
int main(int argc,char **argv){
 QCoreApplication app(argc,argv);
 for(quint32 id=0;id<512;++id){
  auto img=BarCat::encode(id,600);
  auto r=BarCat::decodeDetailed(img);
  if(!r||r->id!=id||r->confidence<0||r->confidence>100||r->geometryChecked<1||r->geometryMatches!=r->geometryChecked)return 1;
  if(BarCat::decodeDetailed(img,101))return 2;
  QPainter painter(&img); painter.fillRect(QRect(0,0,img.width()*90/350,img.height()*95/150),Qt::white); painter.end();
  auto damaged=BarCat::decodeDetailed(img);
  if(damaged && (damaged->id!=id || damaged->confidence>r->confidence))return 3;
 }
 std::cout<<"512 geometry cases passed\n";
}
