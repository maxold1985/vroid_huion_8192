#pragma once
#include "frame_samples.h"
// One consumer per update thread. Repeated calls with the same token are idempotent.
struct FrameLatch {
 FrameSamples frame{}; std::uint64_t cursor=0, token=0; bool active=false;
 template<class Consume> bool begin(std::uint64_t id, Consume consume){
  if(active && token==id)return true;
  if(!consume(&cursor,&frame)){active=false;return false;}
  token=id;active=true;return true;
 }
 void reset(){*this=FrameLatch{};}
};
