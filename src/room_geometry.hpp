// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
namespace room_geometry {
inline bool matches(const std::uint8_t* ram,std::size_t bytes) {
    constexpr std::uint32_t base=0x80000000u;
    const auto valid=[&](std::uint32_t at,std::size_t n){
        return at>=base && !(at&3u) && std::size_t(at-base)<=bytes && n<=bytes-std::size_t(at-base);
    };
    const auto word=[&](std::uint32_t at)->std::uint32_t {
        if(!valid(at,4)) return 0;
        const auto* p=ram+(at-base);
        return std::uint32_t(p[0])<<24 | std::uint32_t(p[1])<<16 |
               std::uint32_t(p[2])<<8 | p[3];
    };
    const auto object=[&](std::uint32_t at,unsigned offset){
        return valid(at,offset+4)?word(at+offset):0u;
    };
    // Three immutable static-scene display lists, using the HAL JObj/DObj/PObj
    // hierarchy which the original visible-camera routine itself traverses.
    const auto root=word(0x803bfe40);
    const auto peer=object(object(root,16),8);
    const auto first=object(root,24),second=object(peer,24),third=object(second,4);
    const std::uint32_t polygons[]={object(first,12),object(second,12),object(third,12)};
    constexpr std::uint32_t sizes[]={47872,116480,12576};
    constexpr std::uint32_t signatures[]={0x9b742ac3,0x77e38044,0x68f58ad8};
    for(unsigned i=0;i<3;++i){
        const auto p=polygons[i],size=sizes[i],dl=object(p,16);
        if(object(p,0)!=0x8024c328 || object(p,12)!=(0x80000000u|(size>>5)) || !valid(dl,size))return false;
        std::uint32_t hash=2166136261u;
        const unsigned offsets[]={0,size/2,size-64};
        for(auto offset:offsets) for(unsigned j=0;j<64;++j)
            hash=(hash^ram[dl-base+offset+j])*16777619u;
        if(hash!=signatures[i])return false;
    }
    return true;
}
}
