// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "gcrt/runtime.hpp"
#include <cstdint>
#include <cstring>

extern "C" void hle_PSMTXConcat(gc_ctx*);

// This specialization is valid only for the tested GXCE01 concat (51 words,
// FNV1a 665c5ff491e110fa). The caller must enter the original body on false.
inline bool try_custom_robo_concat(gc_ctx* c) {
    constexpr std::uint32_t unit = 0x8044ed88, first = 0x80000000, end = 0x81800000;
    const std::uint32_t sp = c->r[1];
    if (c->gqr[0] || sp < first + 64 || sp > end || (sp & 7)) return false;
    if (c->mem != gc_mem || (sp > unit && sp - 64 < unit + 8)) return false;
    for (unsigned i = 3; i <= 5; ++i) {
        const auto address = c->r[i];
        if (address < first || address > end - 48 || (address & 3)) return false;
        if (address < sp && address + 48 > sp - 64) return false;
        if (address < unit + 8 && address + 48 > unit) return false;
    }
    if (gcrt::read32(unit) != 0 || gcrt::read32(unit + 4) != 0x3f800000) return false;
    // The guest restores these registers but leaves its stack frame bytes.
    // Use the runtime's memory interface to preserve tracking/protections.
    gcrt::write32(sp - 64, sp);
    auto save = [&](unsigned offset, unsigned reg) {
        std::uint64_t bits;
        std::memcpy(&bits, &c->f[reg], sizeof bits);
        gcrt::write32(sp - offset, static_cast<std::uint32_t>(bits >> 32));
        gcrt::write32(sp - offset + 4, static_cast<std::uint32_t>(bits));
    };
    save(56, 14);
    save(48, 15);
    save(24, 31);
    hle_PSMTXConcat(c);
    return true;
}
