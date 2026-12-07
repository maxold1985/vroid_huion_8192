#pragma once
#include "pressure_config.h"
#include <cstddef>
struct Calibration {
 float lo=1,hi=0; std::size_t count=0;
 void add(float p,bool contact){if(contact&&std::isfinite(p)&&p>=0&&p<=1){lo=std::min(lo,p);hi=std::max(hi,p);++count;}}
 bool apply(PressureConfig& c) const {if(count<16||hi-lo<0.1f)return false;auto next=c;next.minimum=lo;next.maximum=hi;if(!next.valid())return false;c=next;return true;}
};
inline float previewPressure(float p,const PressureConfig& c){PressureFilter f;return c.valid()?f.update(p,true,c):0;}
