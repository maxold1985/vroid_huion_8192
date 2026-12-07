#pragma once
#include "drawing.h"
#include "sample_ring.h"
struct StrokeStream {
 bool previous=false; double x=0,y=0; float p=0;
 void gap(Drawing& d){previous=false;d.gap();}
 void add(Drawing& d,const PenSample& s,double ox,double oy,double ex,double ey){
 if(!s.valid||!s.contact||!ex||!ey){gap(d);return;}
 double u=std::clamp((s.x-ox)/ex,0.,1.),v=1-std::clamp((s.y-oy)/ey,0.,1.);
 float q=std::clamp(s.pressure,0.f,1.f);
 int n=previous?std::clamp(int(std::ceil(std::hypot(u-x,v-y)*256)),1,64):1;
 for(int i=1;i<=n;++i){double t=double(i)/n;d.add(previous?x+(u-x)*t:u,previous?y+(v-y)*t:v,previous?float(p+(q-p)*t):q,true);}
 previous=true;x=u;y=v;p=q;
 }
};
