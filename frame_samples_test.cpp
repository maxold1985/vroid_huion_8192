#include "frame_samples.h"
#include <cassert>
int main(){FrameSamples f; PenSample s{}; s.valid=1; s.contact=1; f.begin(); f.consume(s); s.contact=0; f.consume(s); assert(f.down&&f.up&&!f.held); f.begin(); assert(!f.down&&!f.up); f.gap(); assert(f.discontinuity&&!f.latest.valid);}
