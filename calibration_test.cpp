#include "calibration.h"
#include <cassert>
int main(){Calibration a;PressureConfig c;assert(!a.apply(c));for(int i=0;i<20;++i)a.add(.2f+i*.03f,true);a.add(0,false);assert(a.apply(c));assert(c.minimum==.2f);assert(previewPressure(c.minimum,c)==0);assert(previewPressure(c.maximum,c)==1);c.gamma=2;assert(std::abs(previewPressure((c.minimum+c.maximum)/2,c)-.25f)<.001f);}
