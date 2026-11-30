#include <barcat.h>
#include <QCoreApplication>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    auto result=BarCat::decode(BarCat::encode(123456,600));
    return result && *result==123456 ? 0 : 1;
}
