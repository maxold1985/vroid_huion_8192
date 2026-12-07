#pragma once
#include "sample_ring.h"
#include <set>
#include <deque>
#include <algorithm>
struct Diagnostics {
 std::set<uint32_t> levels; std::deque<PenSample> history; uint64_t lost=0,count=0; double age=0;
 void add(const PenSample& s,int64_t now,int64_t freq){++count;if(s.valid){levels.insert(s.raw);if(freq>0)age=std::max(0.0,1000.0*double(now-s.ticks)/freq);}history.push_back(s);if(history.size()>512)history.pop_front();}
};
