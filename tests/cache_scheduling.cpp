// SPDX-License-Identifier: GPL-3.0-only
#include "prelink_pool.hpp"
#include "name_refill_wait.hpp"
#include <cassert>
#include <cstdio>
#include <thread>
#include <vector>
int main() {
    roboqa::PrelinkPool p;
    assert(p.add(7,"vertex-A","fragment",11));
    assert(p.add(7,"vertex-B","fragment",12));
    assert(!p.add(7,"vertex-A","fragment",99));
    assert(!p.take(7,"vertex-X","fragment"));
    assert(p.take(7,"vertex-B","fragment")==12);
    assert(!p.take(7,"vertex-B","fragment"));
    std::vector<unsigned> deleted;
    p.clear([&](unsigned n){ deleted.push_back(n); });
    assert(deleted.size()==1 && deleted[0]==11 && p.size()==0 && p.bytes()==0);
    for(unsigned i=0;i<160;++i) assert(p.add(i,std::to_string(i),"frag",i+1));
    assert(!p.add(100,"x","y",100));
    p.clear([&](unsigned n){ deleted.push_back(n); });
    assert(deleted.size()==161 && !p.size());
    assert(!p.can_add(std::string(8*1024*1024,'x'),"y"));
    std::mutex mutex; std::condition_variable changed; bool ready=false;
    std::unique_lock<std::mutex> lock(mutex);
    assert(!pk_name_refill::wait_existing(changed,lock,[&]{return ready;},std::chrono::milliseconds(1)));
    std::thread worker([&]{ std::lock_guard<std::mutex> guard(mutex); ready=true; changed.notify_all(); });
    assert(pk_name_refill::wait_existing(changed,lock,[&]{return ready;},std::chrono::seconds(1)));
    lock.unlock(); worker.join();
    std::puts("exact source collision, transfer, size bounds, cleanup and bounded name wait: PASS");
}
