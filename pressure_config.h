#pragma once
#include <algorithm>
#include <cmath>
struct PressureConfig {
 float minimum=0, maximum=1, gamma=1, smoothing=0, deadzone=0;
 unsigned tipMask=1;
 bool valid() const {return std::isfinite(minimum)&&std::isfinite(maximum)&&std::isfinite(gamma)&&std::isfinite(smoothing)&&std::isfinite(deadzone)&&minimum>=0&&maximum<=1&&maximum>minimum&&gamma>=0.1f&&gamma<=5&&smoothing>=0&&smoothing<1&&deadzone>=0&&deadzone<1&&tipMask!=0;}
};
struct PressureFilter {
 float previous=0; bool active=false;
 float update(float raw,bool contact,const PressureConfig& c){
  if(!contact){active=false;previous=0;return 0;}
  float p=std::clamp((raw-c.minimum)/(c.maximum-c.minimum),0.f,1.f);
  p=std::pow(std::clamp((p-c.deadzone)/(1-c.deadzone),0.f,1.f),c.gamma);
  previous=active?previous*c.smoothing+p*(1-c.smoothing):p;active=true;return previous;
 }
};
