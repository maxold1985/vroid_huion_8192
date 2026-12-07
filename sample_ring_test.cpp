#include "sample_ring.h"
int main(){SampleRing<3> r; PenSample s{},out[3]{};std::uint64_t c=0,lost=0; for(int i=0;i<5;++i){s.raw=i;r.push(s);} if(r.read(c,out,2,lost)!=2||lost!=2||out[0].raw!=2||out[1].raw!=3)return 1; if(r.read(c,out,3,lost)!=1||lost||out[0].raw!=4)return 2; r.clear();r.push(s);if(r.read(c,out,3,lost)!=1||out[0].sequence!=6)return 3;return 0;}
