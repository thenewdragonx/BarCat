#include "../src/rs.h"
#include <random>
int main(){std::mt19937_64 rng(42);for(int k=0;k<100;++k){auto w=bc::encode(rng()&0xffffffffffffULL);for(int i=0;i<16;++i)for(int j=i+1;j<16;++j){auto v=w;v[i]^=1+rng()%15;v[j]^=1+rng()%15;if(!bc::decode(v,{})||v!=w)return 1;}auto v=w;for(int i:{0,3,9,15})v[i]^=7;if(!bc::decode(v,{0,3,9,15})||v!=w)return 2;}return 0;}
