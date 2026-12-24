// SPDX-License-Identifier: GPL-3.0-only
// The verified GXCE01 SDK VI wait wrapper calls cr_story_mark_frame at entry.
// Its main-loop caller follows GX_COPY/DONE and precedes drawing the next frame.
#include "gcrt/gx.hpp"
#include "gcrt/gx_starlet.hpp"
#include "field_budget.hpp"
#include "frame_policy.hpp"
#include <cstdlib>
#include <cstdio>
#include <cstring>

bool battle_skip_can_escalate();

namespace {
// The GX queue owner applies markers and makes both the display-copy and VI
// presentation decisions. With inline GX, the guest thread does all three.
bool discard_xfb = false;
// Read/written only on the guest thread.
const gc_ctx* source = nullptr;
std::uint32_t thread_id = 0, last_tick = 0;
frame_skip::Scene last_scene = frame_skip::Scene::none;
frame_skip::BattleCadence battle;
bool armed = false;
unsigned long long outer_fields,marked_fields,foreign_waits,foreign_armed,owner_changes,tick_gaps;
std::uint32_t last_foreign;
bool trace() {
    static const bool report=[] {
        const char* value=std::getenv("GCRT_LOGIC_TRACE");
        return value && !std::strcmp(value,"1");
    }();
    return report;
}

void marker(bool discard) {
    // Allow a pending true marker to reach the FIFO owner before clearing it.
    // Do not post repeated false markers during unmarked boot/loading waits.
    if (discard || armed) gcrt::gx_post([discard] { discard_xfb = discard; });
    armed = discard;
}
}

void frame_skip::mark_frame(gc_ctx* c, Scene scene) {
    // VIWaitForRetrace also serves callers that do not open a game frame.
    // They neither own the pending XFB nor break adjacent game update numbers.
    if (c->lr != outer_lr) {
        if (!source) return;
        ++foreign_waits;
        if (armed) {
            ++foreign_armed;
            if (trace() && (foreign_armed==1 || last_foreign!=c->lr))
                std::fprintf(stderr,"frame-marker: foreign VI while marked lr=%08x total=%llu\n",c->lr,foreign_armed);
            last_foreign=c->lr;
        }
        return;
    }
    if (scene == Scene::none || !owns_update(c)) {
        marker(false);
        source = nullptr;
        last_scene = Scene::none;
        battle = {};
        return;
    }
    const auto thread = gcrt::read32(guest_thread);
    const auto tick = gcrt::read32(game_tick);
    const bool contiguous = thread != 0 && source == c && thread_id == thread &&
                            scene == last_scene && tick-last_tick == 1;
    if (scene != last_scene && trace())
        std::fprintf(stderr, "frame-marker: alternating %s at tick %u\n",
                     scene == Scene::combat ? "combat" : "station", tick);
    if (scene != last_scene) battle = {};
    if (!contiguous) gcrt::request_draw_pass();
    const bool draw = gcrt::begin_draw_pass();
    const bool discard = contiguous && !draw;
    if(source && (source!=c || thread_id!=thread)) ++owner_changes;
    else if(source && tick-last_tick!=1) ++tick_gaps;
    marker(discard);
    marked_fields+=discard;
    if(++outer_fields%120==0 && trace())
        std::fprintf(stderr,"frame-marker: outer=%llu marked=%llu foreign=%llu while-marked=%llu owner-changes=%llu gaps=%llu\n",
            outer_fields,marked_fields,foreign_waits,foreign_armed,owner_changes,tick_gaps);
    source = thread ? c : nullptr;
    thread_id = thread;
    last_tick = tick;
    last_scene = scene;
}

extern "C" bool cr_story_discard_xfb() { return discard_xfb; }
extern "C" void cr_story_complete_xfb() { discard_xfb = false; }
// Guest thread only. A polygon can be omitted only on the exact source update
// whose full XFB is designated for replacement on the GX thread.
extern "C" bool cr_story_guest_alternate(const gc_ctx* c) {
    return armed && source==c && c==gcrt::current_context() &&
           thread_id==gcrt::read32(frame_skip::guest_thread) && last_tick==gcrt::read32(frame_skip::game_tick);
}

extern "C" bool cr_battle_guest_alternate(const gc_ctx* c) {
    return last_scene == frame_skip::Scene::combat && cr_story_guest_alternate(c);
}
