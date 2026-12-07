#include "drawing.h"
#include <cassert>
int main(){Drawing d;d.add(0,0,.2f,true);d.add(1,1,.8f,true);assert(d.points.front().start&&!d.points.back().start);d.gap();d.add(2,-1,2,true);assert(d.points.back().start&&d.points.back().x==1&&d.points.back().y==0&&d.points.back().pressure==1);for(int i=0;i<9000;++i)d.add(0,0,1,true);assert(d.points.size()==8192&&d.points.front().start);d.clear();assert(d.points.empty()&&!d.active);}
