// SPDX-License-Identifier: GPL-3.0-only
#include "vi_credit.hpp"
#include <cstdio>
#include <cstdlib>
using vi_credit::Ledger;
static void expect(bool ok) { if (!ok) std::abort(); }
int main() {
    Ledger state;
    constexpr auto t = Ledger::period;
    expect(!state.available(100, 2*t));
    state.finish(100, 2*t);
    expect(!state.available(101, 3*t-1));
    expect(!state.available(100, 3*t));
    expect(state.available(101, 3*t));
    expect(state.available(104, 4*t));
    state.finish(104, 4*t);
    expect(!state.available(104, 4*t) && !state.available(104, 5*t));
    expect(!state.available(105, 4*t-1));
    expect(!state.available(106, 13*t));
    expect(!state.available(120, 6*t));
    state.finish(0xffffffffu, 25*t);
    expect(state.available(0, 26*t));
    // Simulated irregular render completions: even with surplus field credit
    // every pair of affirmative decisions stays at least one full field apart.
    state.finish(5, t);
    unsigned n = 0;
    std::uint64_t last = t;
    for (unsigned i=1; i<50000; ++i) {
        const auto wall = i*73799ull;
        const auto vi = unsigned(wall/t) + 5;
        if (state.available(vi, wall)) {
            expect(wall-last >= t);
            state.finish(vi,wall);
            last=wall;
            ++n;
        }
    }
    expect(n > 200);
    puts("PASS real-field, 59.94 ceiling, no banking, reset/stall and wrap guards");
}
