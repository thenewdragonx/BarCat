#include "../src/rs.h"
#include <iostream>
int main(){
 unsigned count=0;
 auto w=bc::encode(0x3123456789abULL);
 for(int a=0;a<16;++a)for(int b=a+1;b<16;++b)for(int c=b+1;c<16;++c)for(int d=c+1;d<16;++d){auto v=w;v[a]^=1;v[b]^=2;v[c]^=4;v[d]^=8;if(!bc::decode(v,{a,b,c,d})||v!=w)return 1;++count;}
 for(int a=0;a<16;++a)for(int b=a+1;b<16;++b)for(int x=1;x<16;++x)for(int y=1;y<16;++y){auto v=w;v[a]^=x;v[b]^=y;if(!bc::decode(v,{})||v!=w)return 2;++count;}
 for(auto p: {std::vector<int>{-1}, {16}, {1,1}, {0,1,2,3,4}}){auto v=w;if(bc::fix(v,p)||v!=w)return 3;}
 std::cout<<count<<" correction cases passed; 4 invalid inputs rejected\n";
}
