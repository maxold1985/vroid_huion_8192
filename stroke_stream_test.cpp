#include "stroke_stream.h"
#include <cassert>
int main(){Drawing d;StrokeStream t;PenSample s{};s.valid=s.contact=1;s.pressure=.2f;t.add(d,s,0,0,100,100);assert(d.points.size()==1);s.x=100;s.pressure=1;t.add(d,s,0,0,100,100);assert(d.points.size()==65);assert(d.points.back().pressure==1);s.contact=0;t.add(d,s,0,0,100,100);s.contact=1;t.add(d,s,0,0,100,100);assert(d.points.back().start);t.gap(d);t.add(d,s,0,0,100,100);assert(d.points.back().start);}
