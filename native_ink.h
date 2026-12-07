#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include "config_win.h"
struct NativeInkConfig {
 UINT input=1024, output=1024; float gamma=2.f,gain=.75f;
 bool custom=false; float points[5]={0,.0625f,.25f,.5625f,1};
 double curve(double x) const {x=std::clamp(x,0.,1.);if(!custom)return std::pow(x,gamma);int i=std::min(3,int(x*4));double t=x*4-i;return points[i]+(points[i+1]-points[i])*t;}
 UINT map(UINT raw) const {return UINT(std::lround(output*gain*curve(double(raw)/input)));}
};
inline NativeInkConfig LoadNativeInk(const std::wstring& path){
 NativeInkConfig c; auto read=[&](const wchar_t* key,float fallback){wchar_t b[64]{};GetPrivateProfileStringW(L"WindowsInk",key,L"",b,64,path.c_str());wchar_t* e{};float v=wcstof(b,&e);return e!=b&&!*e&&std::isfinite(v)?v:fallback;};
 c.input=read(L"InputMax",1024)==8192?8192:1024;
 c.output=UINT(std::clamp(read(L"OutputMax",1024),1.f,1024.f));
 c.gamma=std::clamp(read(L"Gamma",2),.1f,5.f);
 c.gain=std::clamp(read(L"Gain",.75f),0.f,1.f);c.custom=read(L"CustomCurve",0)!=0;for(int i=1;i<4;++i){auto key=L"Point"+std::to_wstring(i);c.points[i]=std::clamp(read(key.c_str(),c.points[i]),c.points[i-1],1.f);}return c;
}
