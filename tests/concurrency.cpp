#include "barcat.h"
#include <QCoreApplication>
#include <array>
#include <atomic>
#include <thread>
int main(int argc,char **argv){
 QCoreApplication app(argc,argv);
 std::atomic<bool> ok{true};
 std::array<std::jthread,4> threads;
 for(unsigned t=0;t<threads.size();++t) threads[t]=std::jthread([t,&ok]{
  for(unsigned i=0;i<128;++i){quint32 id=512*i+t*128+i;auto image=BarCat::encode(id,600);auto result=BarCat::decodeDetailed(image);if(!result||result->id!=id)ok=false;}
 });
 for(auto &thread:threads)thread.join();
 return ok?0:1;
}
