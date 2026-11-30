#pragma once
#include <cstdint>
namespace bc {
// CRC-12, 36 бит данных, MSB-first, полином 0x80F.
constexpr std::uint16_t checksum(std::uint64_t data) noexcept {
    std::uint16_t crc=0;
    for(int i=35;i>=0;--i){
        const bool feedback=((crc>>11)&1)^((data>>i)&1);
        crc=(crc<<1)&0xfff;
        if(feedback)crc^=0x80f;
    }
    return crc;
}
}
