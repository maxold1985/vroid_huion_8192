#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
struct PenSample { std::uint64_t sequence; std::int64_t ticks; std::uint32_t raw, buttons; std::int32_t x,y; float pressure; std::uint32_t valid, contact; };
// Caller serializes access. Each reader owns its cursor (initially zero).
template<std::size_t N> class SampleRing {
 static_assert(N>0); std::array<PenSample,N> data{}; std::uint64_t next=1, first=1;
public:
 void push(PenSample s){s.sequence=next;data[(next-1)%N]=s;++next;if(next-first>N)first=next-N;}
 void clear(){first=next;}
 std::size_t read(std::uint64_t& cursor, PenSample* out,std::size_t capacity,std::uint64_t& lost) const {
  lost=0; if(cursor>=next)cursor=next-1; if(cursor<first-1){lost=first-1-cursor;cursor=first-1;}
  std::size_t n=0;while(n<capacity && cursor<next-1){out[n++]=data[cursor%N];++cursor;}return n;
 }
};
