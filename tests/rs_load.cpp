#include "../src/rs.h"
#include <random>
#include <iostream>
int main(){
 std::mt19937 rng(2026);
 for(unsigned i=0;i<100000;++i){
  uint64_t data=(3ULL<<32)|rng();
  auto w=bc::encode(data), v=w;
  int a=rng()%16,b=(a+1+rng()%15)%16;
  v[a]^=1+rng()%15; v[b]^=1+rng()%15;
  if(!bc::decode(v,{})||v!=w)return 1;
  v=w; v[a]=16; auto invalid=v;
  if(bc::decode(v,{})||v!=invalid)return 2;
 }
 std::cout<<"100000 correction and 100000 invalid-symbol cases passed\n";
}
