#pragma once
#include <algorithm>
#include <deque>
#include <cmath>
struct StrokePoint { double x,y; float pressure; bool start; };
struct Drawing { std::deque<StrokePoint> points; bool active=false; void gap(){active=false;} void clear(){points.clear();gap();} void add(double x,double y,float p,bool contact){if(!contact){gap();return;} points.push_back({std::clamp(x,0.,1.),std::clamp(y,0.,1.),std::clamp(p,0.f,1.f),!active});active=true;if(points.size()>8192){points.pop_front();points.front().start=true;}} };
