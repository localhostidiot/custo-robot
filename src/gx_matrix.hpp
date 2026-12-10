// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "gcrt/runtime.hpp"
#include <arm_neon.h>
#include <cstring>

// Exact GXCE01 routines GXLoadPosMtxImm and GXLoadNrmMtxImm. For the
// originally generated AArch64 ABI r4, f1 and f2 are their visible outputs.
// The original PPC path remains available for unusual matrices and any store
// that could flush the gather pipe while the matrix is being read.
template<bool normal>
inline bool try_gx_matrix(gc_ctx* c) {
    constexpr unsigned payload = normal ? 36 : 48;
    constexpr unsigned packet = 5 + payload;
    const std::uint32_t source = c->r[3];
    if (c->mem != gc_mem || c->gqr[0] != 0 ||
        source < 0x80000000u || source > 0x81800000u - 48 ||
        (source & 3) || gc_gp.fill >= GC_GATHER_BATCH - packet)
        return false;
    const auto* src = c->mem + source;
    const auto a = vld1q_u8(src);
    const auto b = vld1q_u8(src + 16);
    const auto d = vld1q_u8(src + 32);
    // Keep signaling NaNs, subnormal conversions, and any FPCR-dependent
    // behavior in the original routine. Signed zeros have exact round trips.
    const auto exceptional = [](uint8x16_t raw) {
        const auto words=vreinterpretq_u32_u8(vrev32q_u8(raw));
        const auto magnitude=vandq_u32(words,vdupq_n_u32(0x7fffffffu));
        const auto large=vcgeq_u32(magnitude,vdupq_n_u32(0x7f800000u));
        const auto tiny=vcltq_u32(vsubq_u32(magnitude,vdupq_n_u32(1)),vdupq_n_u32(0x007fffffu));
        return vorrq_u32(large,tiny);
    };
    if(vmaxvq_u32(vorrq_u32(exceptional(a),vorrq_u32(exceptional(b),exceptional(d))))) return false;
    auto* bytes=gc_gp.bytes + gc_gp.fill;
    const std::uint32_t id = c->r[4];
    const std::uint32_t header = normal ? ((id*3u + 0x400u) | 0x80000u) : ((id << 2) | 0xb0000u);
    const auto be=__builtin_bswap32(header);
    bytes[0]=0x10;
    std::memcpy(bytes+1,&be,sizeof(be));
    if constexpr(normal) {
        for(unsigned row=0; row<3; ++row)
            std::memcpy(bytes+5+row*12,src+row*16,12);
    } else {
        vst1q_u8(bytes+5,a);
        vst1q_u8(bytes+21,b);
        vst1q_u8(bytes+37,d);
    }
    const auto lane=[](const std::uint8_t* address) {
        std::uint32_t bits;
        std::memcpy(&bits,address,sizeof(bits));
        bits=__builtin_bswap32(bits);
        float value;
        std::memcpy(&value,&bits,sizeof(value));
        return double(value);
    };
    c->f[1]=lane(src+32);
    c->ps1[1]=lane(src+36);
    c->f[2]=lane(src+24);
    c->ps1[2]=normal ? c->f[2] : lane(src+28);
    c->r[4]=0xcc008000;
    gc_gp.fill+=packet;
    return true;
}
