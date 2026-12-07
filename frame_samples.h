#pragma once
#include "sample_ring.h"
struct FrameSamples {
 PenSample latest{}; bool held=false, down=false, up=false, discontinuity=false;
 void begin(){down=up=discontinuity=false;}
 void gap(){discontinuity=true;up |= held;held=false;latest={};}
 void consume(const PenSample& s){
  bool next=s.valid && s.contact;
  down |= next && !held; up |= !next && held;
  held=next; latest=s;
 }
};
