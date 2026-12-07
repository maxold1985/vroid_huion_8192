#pragma once
#include <windows.h>
#include <cwchar>
#include <string>
#include "pressure_config.h"
inline std::wstring ConfigPath(HMODULE module=nullptr){wchar_t p[32768]{};DWORD n=GetModuleFileNameW(module,p,32768);if(!n||n>=32768)return {};std::wstring s(p,n);return s.substr(0,s.find_last_of(L"\\/")+1)+L"HuionInkBridge.ini";}
inline PressureConfig LoadConfig(const std::wstring& path){PressureConfig c; if(path.empty())return c; auto read=[&](const wchar_t* key,float fallback){wchar_t b[64]{};GetPrivateProfileStringW(L"Pressure",key,L"",b,64,path.c_str());wchar_t* end{};float v=wcstof(b,&end);return end!=b&&!*end?v:fallback;};c.minimum=read(L"Minimum",0);c.maximum=read(L"Maximum",1);c.gamma=read(L"Gamma",1);c.smoothing=read(L"Smoothing",0);c.deadzone=read(L"Deadzone",0);c.tipMask=GetPrivateProfileIntW(L"Pressure",L"TipMask",1,path.c_str());return c.valid()?c:PressureConfig{};}
