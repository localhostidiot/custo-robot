// SPDX-License-Identifier: GPL-3.0-only
#include "field_budget.hpp"
#include "frame_policy.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr std::uint32_t retrace_count = 0x8044fa4c;
vi_credit::Ledger ledger;
frame_skip::Deadline deadline;
const gc_ctx* owner = nullptr;
std::uint32_t owner_thread = 0;
std::uint64_t epoch = 0;
bool awaiting_original = false;
std::uint64_t eligible = 0, granted = 0, waited = 0, completed = 0, pending = 0, changed = 0;

std::uint64_t monotonic() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
bool setting(const char* name) {
    const char* value = std::getenv(name);
    return value && std::strcmp(value,"1") == 0;
}
bool in_story(const gc_ctx* c) {
    return frame_skip::owns_update(c) && frame_skip::station();
}
bool irq_pending(const gc_ctx* c) {
    return gc_attn || c->attn || gcrt::decrementer_pending() || (gcrt::pi_cause() & gcrt::pi_mask());
}
void reset(const gc_ctx* c = nullptr, std::uint32_t thread = 0) {
    ++epoch;
    owner = c;
    owner_thread = thread;
    awaiting_original = false;
    ledger = {};
    deadline = {};
}
void record() {
    static const bool report = setting("GCRT_LOGIC_TRACE");
    if (report && ((eligible % 120) == 0 || eligible == 1))
        std::fprintf(stderr,"vi-credit: eligible=%llu waited=%llu completed=%llu granted=%llu pending=%llu changed=%llu\n",
            (unsigned long long)eligible,(unsigned long long)waited,(unsigned long long)completed,
            (unsigned long long)granted,(unsigned long long)pending,(unsigned long long)changed);
}
int original(bool anchor) {
    awaiting_original = anchor;
    ++waited;
    record();
    return 0;
}
}

extern "C" __attribute__((visibility("default"))) int cr_vi_credit_begin(gc_ctx* c) {
    const auto scene = frame_skip::alternating_scene();
    const bool alternating = scene != frame_skip::Scene::none;
    frame_skip::mark_frame(c, scene);
    if (alternating && c->lr != frame_skip::outer_lr) return 0;
    // The translator additionally gates this hook on the exact GXCE01 DOL/revision.
    if (!frame_skip::owns_update(c) || (!alternating && !frame_skip::station()) || gcrt::virtual_time) {
        if (owner) reset();
        return 0;
    }
    const auto thread = gcrt::read32(frame_skip::guest_thread);
    if (!thread) { reset(); return 0; }
    if (owner != c || owner_thread != thread || awaiting_original) reset(c,thread);
    ++eligible;
    const auto msr = gc_msr;
    if (!(msr & gcrt::MSR_EE)) {
        reset(c,thread);
        return original(false);
    }
    static const bool enabled = setting("GCRT_VI_CREDIT");
    if (!alternating) deadline = {};
    if (enabled && alternating) {
        const auto tick = gcrt::read32(frame_skip::game_tick);
        const auto target = deadline.for_update(tick, monotonic());
        const auto before = epoch;
        for (;;) {
            gc_mtmsr(c, msr & ~gcrt::MSR_EE);
            gc_mtmsr(c, msr);
            if (epoch != before || gc_msr != msr || !frame_skip::owns_update(c) ||
                gcrt::read32(frame_skip::guest_thread) != thread ||
                gcrt::read32(frame_skip::game_tick) != tick || frame_skip::alternating_scene() != scene) {
                ++changed;
                reset();
                return original(false);
            }
            const auto now = monotonic();
            if (now >= target) break;
            gcrt::wait_for_event(target - now);
        }
        ++granted;
        record();
        return 1;
    }
    const auto field = gcrt::read32(retrace_count);
    if (!enabled || !ledger.available(field, monotonic())) return original(true);
    if (irq_pending(c)) { ++pending; return original(true); }

    // VIWaitForRetrace disables interrupts and restores EE before returning.
    // Preserve the runtime's normal due-event/IRQ service at that restoration:
    // a timer or PE completion may become ready after the initial pending check.
    const auto before = epoch;
    gc_mtmsr(c,msr & ~gcrt::MSR_EE);
    gc_mtmsr(c,msr);
    if (epoch != before || gc_msr != msr || !in_story(c) ||
        gcrt::read32(frame_skip::guest_thread) != thread ||
        gcrt::read32(retrace_count) != field || irq_pending(c)) {
        ++changed;
        reset();
        return original(false);
    }
    const auto now = monotonic();
    if (!ledger.available(field, now)) return original(true);
    ledger.finish(field, now);
    ++granted;
    record();
    return 1;
}

extern "C" __attribute__((visibility("default"))) void cr_vi_credit_end(gc_ctx* c) {
    if (!awaiting_original) return;
    if (c->lr != frame_skip::outer_lr && frame_skip::alternating_scene() != frame_skip::Scene::none) return;
    const bool same = owner == c && in_story(c) && gcrt::read32(frame_skip::guest_thread) == owner_thread &&
                      (gc_msr & gcrt::MSR_EE);
    if (!same) { reset(); return; }
    awaiting_original = false;
    ++epoch;
    ++completed;
    ledger.finish(gcrt::read32(retrace_count),monotonic());
}
