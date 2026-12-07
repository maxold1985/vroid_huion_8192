#include "diagnostics.h"
#include <cassert>
int main(){Diagnostics d;PenSample s{};s.valid=1;s.raw=8191;s.ticks=100;for(int i=0;i<600;++i)d.add(s,110,1000);assert(d.count==600&&d.levels.size()==1&&d.history.size()==512&&d.age==10);}
