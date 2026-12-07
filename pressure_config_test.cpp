#include "pressure_config.h"
#include <cassert>
int main(){PressureConfig c;PressureFilter f;assert(c.valid());assert(f.update(.5f,true,c)==.5f);c.gamma=2;assert(f.update(.5f,true,c)==.25f);c.smoothing=.5f;assert(f.update(1,true,c)==.625f);assert(f.update(1,false,c)==0);assert(f.update(1,true,c)==1);c.maximum=0;assert(!c.valid());}
