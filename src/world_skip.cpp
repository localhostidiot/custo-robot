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
namespace {
gc_func original_scene,original_joint;
std::uint64_t worlds,shadows;
bool trace;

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

void joint(gc_ctx* c) {
    // Only the HSD draw method below the shadow-model pass. The owning
    // simulation, camera setup, EFB copy and its clear run normally.
    if(c->lr==0x8019c418 && story(c) && shadow_stack(c->r[1]) && known_shadow_frame(c)) {
        ++shadows;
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
    if(!mode || std::strcmp(mode,"2") || !host || std::strcmp(host,"1"))return stock;
    static constexpr std::uint8_t expected[]={0x6a,0x73,0xcd,0x11,0x1e,0xf3,0x49,0xb2,0x0b,0xe2,0x94,0x51,0x1b,0x8c,0x51,0xa8,0xad,0xdf,0xb5,0x0b};
    std::uint8_t digest[20];
    gcbe_dol_sha1(program,digest);
    if(std::memcmp(digest,expected,sizeof expected))return stock;
    const unsigned count=gcbe_function_count(program);
    unsigned world=count,j=count;
    for(unsigned i=0;i<count;++i) {
        if(stock[i].start==0x800129f8) world=i;
        if(stock[i].start==0x8019c270) j=i;
    }
    if(world==count || j==count || !stock[world].func || !stock[j].func)return stock;
    static std::vector<gc_func_entry> wrapped;
    wrapped.assign(stock,stock+count);
    original_scene=stock[world].func; original_joint=stock[j].func;
    wrapped[world].func=scene; wrapped[j].func=joint;
    const auto* setting=std::getenv("GCRT_LOGIC_TRACE");
    trace=setting && !std::strcmp(setting,"1");
    if(trace)std::fprintf(stderr,"frame-skip guest: GXCE01 station geometry guard enabled\n");
    return wrapped.data();
}
