// SPDX-License-Identifier: GPL-3.0-only
// Alternate-frame rendering for the validated station scene in the original GXCE01 image.
#include "gcbe/loader.h"
#include "gcrt/runtime.hpp"
#include "room_geometry.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" bool cr_story_guest_alternate(const gc_ctx*);
extern "C" bool cr_battle_guest_alternate(const gc_ctx*);
bool auto_model_shadows_off();
namespace {
gc_func original_scene,original_joint,original_polygon;
std::uint64_t worlds,shadows;
std::uint64_t hidden_shadows;
std::uint64_t omitted_battle_polygons;
std::uint64_t omitted_battle_objects;
bool trace;
bool hide_shadows;
bool automatic_shadows;
bool skip_battle_prep;

bool story(const gc_ctx* c) {
    return c->r[13]==0x804543c0 && gcrt::read32(0x80321d88)==8 &&
           gcrt::read32(0x80321d98)==3 && cr_story_guest_alternate(c);
}

bool known_room() { return room_geometry::matches(gcrt::phys(0),gcrt::kRamSize); }

bool known_shadow_frame(const gc_ctx* c) {
    // Reuse only during this exact guest update. The visible camera separately
    // reads its current original model descriptors if actor code swaps rooms.
    static const gc_ctx* last_owner;
    static std::uint32_t last_tick,last_thread;
    static bool valid;
    const auto tick=gcrt::read32(0x8044f2a0),thread=gcrt::read32(0x800000e4);
    if(c!=last_owner || tick!=last_tick || thread!=last_thread) {
        valid=known_room();last_owner=c;last_tick=tick;last_thread=thread;
    }
    return valid;
}

bool shadow_stack(std::uint32_t sp) {
    bool model_pass=false,game_shadow=false;
    for(unsigned i=0;i<20 && sp>=0x80000000 && sp<=0x817ffff8 && !(sp&3u);++i) {
        const auto lr=gcrt::read32(sp+4);
        if(lr==0x801a47d8) model_pass=true;
        if(lr==0x8006eec8 && model_pass) game_shadow=true;
        if(lr==0x800056a4 || lr==0x800056ac) return game_shadow;
        const auto next=gcrt::read32(sp);
        if(next<=sp)break;
        sp=next;
    }
    return false;
}

bool battle_world_stack(std::uint32_t sp) {
    bool model = false;
    for (unsigned depth = 0; depth < 16 && sp >= 0x80000000 && sp <= 0x817ffff8 && !(sp & 3); ++depth) {
        const auto return_to = gcrt::read32(sp + 4);
        if (return_to == 0x800960d0 || return_to == 0x8009620c || return_to == 0x8009631c) model = true;
        if (return_to >= 0x80039080 && return_to <= 0x80039288) return model;
        const auto next = gcrt::read32(sp);
        if (next <= sp) break;
        sp = next;
    }
    return false;
}

void polygon(gc_ctx* c) {
    // The VS arena model's visible PObj display method emits GX state and
    // polygons. Leave the earlier EFB effects pass, HUD and game updates alone.
    if (c->lr != 0x801869d4 || c->r[13] != 0x804543c0 ||
        !cr_battle_guest_alternate(c) || !battle_world_stack(c->r[1])) {
        original_polygon(c);
        return;
    }
    ++omitted_battle_polygons;
    if (trace && (omitted_battle_polygons == 1 || omitted_battle_polygons % 12000 == 0))
        std::fprintf(stderr, "frame-skip guest: omitted %llu arena polygon draws\n",
                     static_cast<unsigned long long>(omitted_battle_polygons));
}

void joint(gc_ctx* c) {
    // On a repeat, bypass the visible arena's JObj display method before
    // material and matrix preparation. Keep the caller's tree traversal and
    // all unmarked frames on the original path.
    if (skip_battle_prep && c->lr == 0x8019c418 && c->r[13] == 0x804543c0 &&
        cr_battle_guest_alternate(c) && battle_world_stack(c->r[1])) {
        ++omitted_battle_objects;
        if (trace && (omitted_battle_objects == 1 || omitted_battle_objects % 6000 == 0))
            std::fprintf(stderr, "frame-skip guest: omitted preparation for %llu arena objects\n",
                         static_cast<unsigned long long>(omitted_battle_objects));
        return;
    }
    // Only the HSD draw method below the shadow-model pass. The owning
    // simulation, camera setup, EFB copy and its clear run normally.
    const bool hide = (hide_shadows || (automatic_shadows && auto_model_shadows_off())) &&
                      c->r[13] == 0x804543c0 && c == gcrt::current_context();
    if(c->lr==0x8019c418 && (hide || story(c)) && shadow_stack(c->r[1]) &&
       (hide || known_shadow_frame(c))) {
        ++shadows;
        if (hide && (++hidden_shadows == 1 || (trace && hidden_shadows % 6000 == 0)))
            std::fprintf(stderr, "graphics: model shadow draws disabled (%llu omitted)\n",
                         static_cast<unsigned long long>(hidden_shadows));
        return;
    }
    original_joint(c);
}
void scene(gc_ctx* c) {
    if(c->lr!=0x800056dc || !story(c) || !known_room()) return original_scene(c);
    ++worlds;
    if(trace && (worlds==1 || worlds%120==0))
        std::fprintf(stderr,"frame-skip guest: station world=%llu shadow JObjs=%llu\n",
            (unsigned long long)worlds,(unsigned long long)shadows);
}
}
extern "C" const gc_func_entry* __real_gcbe_functions(const gcbe_program*);
extern "C" const gc_func_entry* __wrap_gcbe_functions(const gcbe_program* program) {
    const auto* stock=__real_gcbe_functions(program);
    const char* mode=std::getenv("GCRT_FRAME_SKIP");
    const char* host=std::getenv("GCRT_STATION_FRAME_SKIP");
    const char* combat = std::getenv("GCRT_BATTLE_FRAME_SKIP");
    const auto* model_shadows = std::getenv("GCRT_MODEL_SHADOWS");
    hide_shadows = model_shadows && std::strcmp(model_shadows, "0") == 0;
    automatic_shadows = model_shadows && std::strcmp(model_shadows, "auto") == 0;
    const bool station_skip = mode && !std::strcmp(mode, "2") && host && !std::strcmp(host, "1");
    const bool battle_skip = mode && !std::strcmp(mode, "2") && combat && !std::strcmp(combat, "1");
    const auto* early_discard = std::getenv("GCRT_BATTLE_EARLY_DISCARD");
    const auto* prep = std::getenv("GCRT_BATTLE_PREP_SKIP");
    const bool discard_polygons = battle_skip && (!early_discard || std::strcmp(early_discard, "0"));
    skip_battle_prep = discard_polygons && (!prep || std::strcmp(prep, "0"));
    if (!station_skip && !hide_shadows && !automatic_shadows && !battle_skip) return stock;
    static constexpr std::uint8_t expected[]={0x6a,0x73,0xcd,0x11,0x1e,0xf3,0x49,0xb2,0x0b,0xe2,0x94,0x51,0x1b,0x8c,0x51,0xa8,0xad,0xdf,0xb5,0x0b};
    std::uint8_t digest[20];
    gcbe_dol_sha1(program,digest);
    if(std::memcmp(digest,expected,sizeof expected))return stock;
    const unsigned count=gcbe_function_count(program);
    unsigned world=count,j=count,p=count;
    for(unsigned i=0;i<count;++i) {
        if(stock[i].start==0x800129f8) world=i;
        if(stock[i].start==0x8019c270) j=i;
        if(stock[i].start==0x80195ee4) p=i;
    }
    static std::vector<gc_func_entry> wrapped;
    wrapped.assign(stock,stock+count);
    if ((station_skip || hide_shadows || automatic_shadows || skip_battle_prep) && j < count && stock[j].func) {
        original_joint = stock[j].func;
        wrapped[j].func = joint;
    }
    if (station_skip && world < count && stock[world].func) {
        original_scene = stock[world].func;
        wrapped[world].func = scene;
    }
    if (discard_polygons && p < count && stock[p].func) {
        original_polygon = stock[p].func;
        wrapped[p].func = polygon;
    }
    const auto* setting=std::getenv("GCRT_LOGIC_TRACE");
    trace=setting && !std::strcmp(setting,"1");
    if (trace && station_skip) std::fprintf(stderr,"frame-skip guest: GXCE01 station geometry guard enabled\n");
    return wrapped.data();
}
