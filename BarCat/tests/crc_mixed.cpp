#include "../src/crc.h"
#include "../src/rs.h"
#include <iostream>
#include <random>
// Независимое полиномиальное деление 48-битного слова.
static unsigned reference(uint64_t data){
    uint64_t v=data<<12;
    for(int i=47;i>=12;--i)if(v&(1ULL<<i))v^=0x180fULL<<(i-12);
    return unsigned(v);
}
int main(){
    std::mt19937 rng(20261129);
    for(int i=0;i<100000;++i){
        uint64_t data=(uint64_t(1+i%3)<<32)|rng();
        auto crc=bc::checksum(data);
        if(crc!=reference(data))return 1;
        auto packet=(data<<12)|crc;
        for(int bit=0;bit<48;++bit){auto bad=packet^(1ULL<<bit);if(bc::checksum(bad>>12)==(bad&4095))return 2;}
        auto w=bc::encode(packet),v=w;
        std::array<int,16> pos{};for(int j=0;j<16;++j)pos[j]=j;
        std::shuffle(pos.begin(),pos.end(),rng);
        int e=i%3+1, errors=(4-e)/2;
        std::vector<int> er(pos.begin(),pos.begin()+e);
        for(int j=0;j<e+errors;++j)v[pos[j]]^=1+rng()%15;
        if(!bc::decode(v,er)||v!=w)return 3;
    }
    std::cout<<"100000 CRC reference, 4800000 single-bit CRC, 100000 mixed RS cases passed\n";
}
