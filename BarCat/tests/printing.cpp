#include "barcatprinter.h"
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QFileInfo>
int main(int argc,char **argv){QGuiApplication app(argc,argv);QTemporaryDir dir;if(!dir.isValid())return 1;BarCatPrintOptions o;o.paperMm={35,15};o.marginsMm={0,0,0,0};o.gapMm={0,0};auto path=dir.filePath("label.pdf");if(!BarCatPrinter::savePdf({123},path,o)||QFileInfo(path).size()<100)return 2;if(!BarCatPrinter::savePng(123,dir.filePath("label.png")))return 3;if(!BarCatPrinter::saveSvg(123,dir.filePath("label.svg")))return 4;return 0;}
