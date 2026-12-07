#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <mutex>
#include "sample_ring.h"
#include "config_win.h"
static PressureConfig config; static PressureFilter filter; static float processed=0;
static SampleRing<1024> samples;
static std::recursive_mutex stateMutex;
// WinTab ABI: LOGCONTEXTA and AXIS, with a pressure-only PACKET.
struct Axis { LONG min,max; UINT units; DWORD resolution; };
struct Context { char name[40]; UINT options,status,locks,msgBase,device,rate; DWORD data,mode,moveMask; DWORD btnDown,btnUp; LONG inOrgX,inOrgY,inOrgZ,inExtX,inExtY,inExtZ,outOrgX,outOrgY,outOrgZ,outExtX,outExtY,outExtZ; DWORD sensX,sensY,sensZ; BOOL sysMode; int sysOrgX,sysOrgY,sysExtX,sysExtY; DWORD sysSensX,sysSensY; };
using Info=UINT(WINAPI*)(UINT,UINT,LPVOID);
using Open=HANDLE(WINAPI*)(HWND,Context*,BOOL);
using Close=BOOL(WINAPI*)(HANDLE);
using Packet=BOOL(WINAPI*)(HANDLE,UINT,LPVOID);
static HMODULE module{}; static HANDLE context{}; static Close closeFn{}; static Packet packetFn{}; static Axis axis{}; static UINT raw{}; static bool valid{}; static UINT message{}; static bool contact{}; static DWORD buttons{}; struct PenPacket { DWORD buttons; LONG x,y; UINT pressure; };
static bool relayMode=false;

static LONG x{},y{},ox{},oy{},ex{},ey{};
static void recordSample(){
 LARGE_INTEGER now{}; QueryPerformanceCounter(&now);
 float f=valid?processed:0.f;
 samples.push({0,now.QuadPart,raw,buttons,x,y,f,valid?1u:0u,contact?1u:0u});
}
#define API extern "C" __declspec(dllexport)
API void BridgeSetRelayMode(BOOL enabled){ std::lock_guard<std::recursive_mutex> lock(stateMutex);relayMode=enabled!=FALSE;}
API void BridgeStop(){ std::lock_guard<std::recursive_mutex> lock(stateMutex); if(context&&closeFn) closeFn(context); context=nullptr; if(module) FreeLibrary(module); module=nullptr; valid=false; raw=0; message=0; contact=false; buttons=0; filter={}; processed=0; samples.clear(); recordSample(); }
API BOOL BridgeStart(HWND hwnd){ std::lock_guard<std::recursive_mutex> lock(stateMutex); BridgeStop(); HMODULE self{}; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&BridgeStart),&self); config=LoadConfig(ConfigPath(self)); module=LoadLibraryExW(L"wintab32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32); if(!module)return FALSE;
 auto info=reinterpret_cast<Info>(GetProcAddress(module,"WTInfoA")); auto open=reinterpret_cast<Open>(GetProcAddress(module,"WTOpenA")); closeFn=reinterpret_cast<Close>(GetProcAddress(module,"WTClose")); packetFn=reinterpret_cast<Packet>(GetProcAddress(module,"WTPacket")); Context lc{};
 if(!info||!open||!closeFn||!packetFn||info(4,0,&lc)!=sizeof(lc)||info(100+lc.device,15,&axis)!=sizeof(axis)||axis.max<=axis.min){BridgeStop();return FALSE;}
 if(relayMode){lc.options &= ~1u; lc.sysMode=FALSE;} // CXO_SYSTEM off
 lc.options|=4; // CXO_MESSAGES
 lc.data=0x05C0; // PK_BUTTONS | PK_X | PK_Y | PK_NORMAL_PRESSURE
 ox=lc.outOrgX; oy=lc.outOrgY; ex=lc.outExtX; ey=lc.outExtY;
 if(!ex||!ey){BridgeStop();return FALSE;}
 lc.mode=0; lc.moveMask=lc.data; lc.btnDown=0xffffffff; lc.btnUp=0xffffffff; lc.msgBase=0xA800; message=lc.msgBase; context=open(hwnd,&lc,TRUE); if(!context){BridgeStop();return FALSE;} return TRUE; }
API BOOL BridgeMessage(UINT msg,WPARAM w,LPARAM l){ std::lock_guard<std::recursive_mutex> lock(stateMutex);
 if(!context)return FALSE;
 // WT_PROXIMITY: low word indicates entering/leaving context.
 if(msg==message+5 && reinterpret_cast<HANDLE>(w)==context){
  if(!LOWORD(l)){valid=false;raw=0;buttons=0;contact=false;filter={};processed=0;recordSample();}
  return TRUE;
 }
 if(msg!=message || reinterpret_cast<HANDLE>(l)!=context)return FALSE;
 PenPacket p{}; if(!packetFn(context,static_cast<UINT>(w),&p))return FALSE;
 x=p.x; y=p.y; raw=p.pressure; buttons=p.buttons; valid=true;
 // Absolute button mask: logical button zero is normally the tip.
 contact=(buttons&config.tipMask)!=0;
 processed=filter.update(std::clamp((float(raw)-float(axis.min))/(float(axis.max)-float(axis.min)),0.f,1.f),contact,config);
 recordSample();
 return TRUE;
}
API BOOL BridgeContact(){ std::lock_guard<std::recursive_mutex> lock(stateMutex);return valid && contact;}
API DWORD BridgeButtons(){ std::lock_guard<std::recursive_mutex> lock(stateMutex);return buttons;}
API BOOL BridgeValid(){ std::lock_guard<std::recursive_mutex> lock(stateMutex);return valid;}
API float BridgePressure(){ std::lock_guard<std::recursive_mutex> lock(stateMutex);if(!valid)return 0;return processed;}
API UINT BridgeRaw(){ std::lock_guard<std::recursive_mutex> lock(stateMutex);return raw;}
API LONG BridgeMaximum(){ std::lock_guard<std::recursive_mutex> lock(stateMutex);return axis.max;}

API BOOL BridgePosition(double* u,double* v){ std::lock_guard<std::recursive_mutex> lock(stateMutex);if(!valid||!u||!v||!ex||!ey)return FALSE; *u=std::clamp((double(x)-ox)/ex,0.0,1.0); *v=1.0-std::clamp((double(y)-oy)/ey,0.0,1.0); return TRUE;}

// High precision snapshot; call on the WinTab context owner thread.
API LONG BridgeMinimum(){ std::lock_guard<std::recursive_mutex> lock(stateMutex);return axis.min;}
API BOOL BridgePressureSnapshot(UINT* value,LONG* minimum,LONG* maximum,float* normalized){ std::lock_guard<std::recursive_mutex> lock(stateMutex);
 if(!valid||!value||!minimum||!maximum||!normalized)return FALSE;
 *value=raw; *minimum=axis.min; *maximum=axis.max; *normalized=BridgePressure();
 return TRUE;
}

API BOOL BridgeSample(BOOL* tip,float* pressure){ std::lock_guard<std::recursive_mutex> lock(stateMutex); if(!valid||!tip||!pressure)return FALSE; *tip=contact?TRUE:FALSE; *pressure=BridgePressure(); return TRUE; }

API UINT BridgeReadSamples(std::uint64_t* cursor,PenSample* out,UINT capacity,std::uint64_t* lost){
 std::lock_guard<std::recursive_mutex> lock(stateMutex);
 if(!cursor||!out||!lost||!capacity)return 0;
 return static_cast<UINT>(samples.read(*cursor,out,capacity,*lost));
}
API std::int64_t BridgeSampleFrequency(){ LARGE_INTEGER f{}; return QueryPerformanceFrequency(&f)?f.QuadPart:0; }

#include "frame_samples.h"
// Explicit consumer boundary; caller must invoke once per actual frame.
API BOOL BridgeConsumeFrame(std::uint64_t* cursor, FrameSamples* frame){
 std::lock_guard<std::recursive_mutex> lock(stateMutex);
 if(!cursor||!frame)return FALSE;
 frame->begin(); PenSample batch[64]; std::uint64_t lost=0; std::size_t n;
 do {
  n=samples.read(*cursor,batch,64,lost);
  if(lost)frame->gap();
  for(std::size_t i=0;i<n;++i)frame->consume(batch[i]);
 }while(n==64);
 return TRUE;
}

#include "frame_latch.h"
static thread_local FrameLatch frameLatch;
// Call from a verified Unity update callback on the hook owner thread.
API BOOL BridgeBeginUnityFrame(std::uint64_t token){
 return frameLatch.begin(token,[](auto* cursor,auto* frame){return BridgeConsumeFrame(cursor,frame)!=FALSE;})?TRUE:FALSE;
}
API void BridgeEndUnityFrame(){frameLatch.active=false;}
API void BridgeResetUnityFrame(){frameLatch.reset();}
API BOOL BridgeUnityFrameSnapshot(FrameSamples* out){
 if(!out||!frameLatch.active)return FALSE;
 *out=frameLatch.frame;return TRUE;
}
API BOOL BridgeHookSample(BOOL* tip,float* pressure){
 if(!tip||!pressure)return FALSE;
 if(!frameLatch.active)return BridgeSample(tip,pressure);
 const auto& f=frameLatch.frame;
 if(!f.latest.valid)return BridgeSample(tip,pressure);
 *tip=f.held?TRUE:FALSE;*pressure=f.held?f.latest.pressure:0.f;return TRUE;
}

API BOOL BridgeFrameDiagnostics(std::uint64_t* sequence, double* ageMs, BOOL* gap){
 if(!sequence||!ageMs||!gap||!frameLatch.active||!frameLatch.frame.latest.valid)return FALSE;
 LARGE_INTEGER now{},freq{}; if(!QueryPerformanceCounter(&now)||!QueryPerformanceFrequency(&freq)||freq.QuadPart<=0)return FALSE;
 const auto& f=frameLatch.frame; *sequence=f.latest.sequence; *gap=f.discontinuity;
 *ageMs=1000.0*double(now.QuadPart-f.latest.ticks)/double(freq.QuadPart);return TRUE;
}

API BOOL BridgeCoordinateRange(double* a,double* b,double* c,double* d){std::lock_guard<std::recursive_mutex> lock(stateMutex);if(!context||!a||!b||!c||!d||!ex||!ey)return FALSE;*a=ox;*b=oy;*c=ex;*d=ey;return TRUE;}
