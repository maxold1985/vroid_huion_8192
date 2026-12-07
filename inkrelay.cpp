#include <windows.h>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <vector>
#include "penstate.h"
extern "C" __declspec(dllimport) BOOL BridgePosition(double*,double*);
extern "C" __declspec(dllimport) void BridgeSetRelayMode(BOOL);
static std::vector<RECT> monitors; static RECT area{}; static bool flipY=false;
static BOOL CALLBACK enumMonitor(HMONITOR m,HDC,LPRECT,LPARAM){MONITORINFO i{};i.cbSize=sizeof(i);if(GetMonitorInfoW(m,&i))monitors.push_back(i.rcMonitor);return TRUE;}
extern "C" __declspec(dllimport) BOOL BridgeStart(HWND);
extern "C" __declspec(dllimport) void BridgeStop();
extern "C" __declspec(dllimport) BOOL BridgeMessage(UINT,WPARAM,LPARAM);
extern "C" __declspec(dllimport) float BridgePressure();
extern "C" __declspec(dllimport) BOOL BridgeContact();
extern "C" __declspec(dllimport) BOOL BridgeValid();
using Create=HSYNTHETICPOINTERDEVICE(WINAPI*)(POINTER_INPUT_TYPE,ULONG,POINTER_FEEDBACK_MODE);
using Inject=BOOL(WINAPI*)(HSYNTHETICPOINTERDEVICE,const POINTER_TYPE_INFO*,UINT32);
using Destroy=VOID(WINAPI*)(HSYNTHETICPOINTERDEVICE);
static HSYNTHETICPOINTERDEVICE device{};
static Inject inject{}; static Destroy destroy{};
static PenState state;
static bool down=false, armed=false, waitRelease=true; static POINT last{}; static HWND target{};
static bool send(POINT p, POINTER_FLAGS flags, UINT32 pressure){
 POINTER_TYPE_INFO s{}; s.type=PT_PEN; auto& pen=s.penInfo;
 pen.pointerInfo.pointerType=PT_PEN; pen.pointerInfo.pointerId=1;
 pen.pointerInfo.ptPixelLocation=p; pen.pointerInfo.pointerFlags=flags;
 pen.penMask=PEN_MASK_PRESSURE; pen.pressure=pressure;
 if(!inject(device,&s,1)){printf("Injection error: %lu\n",GetLastError());return false;}return true;
}
static void release(){state.update(false);if(down){if(send(last,POINTER_FLAG_INRANGE|POINTER_FLAG_UP,0))down=false;else armed=false;}}
static void update(){
 if(!armed || !IsWindow(target) || GetForegroundWindow()!=target){release();waitRelease=true;return;}
 if(!BridgeValid() || !BridgeContact()){release();waitRelease=down;return;}
 if(waitRelease)return;
 double u{},v{}; if(!BridgePosition(&u,&v))return; if(flipY)v=1-v;
 POINT p{area.left+LONG(std::lround(u*(area.right-area.left-1))),area.top+LONG(std::lround(v*(area.bottom-area.top-1)))};
 if(WindowFromPoint(p)==nullptr || GetAncestor(WindowFromPoint(p),GA_ROOT)!=target){release();waitRelease=true;return;}
 auto phase=state.update(true);
 auto flags=POINTER_FLAG_INRANGE|POINTER_FLAG_INCONTACT|(down?POINTER_FLAG_UPDATE:POINTER_FLAG_DOWN);
 if(phase==PenPhase::TipDown) puts("TipDown");
 if(send(p,flags,static_cast<UINT32>(std::lround(BridgePressure()*1024)))){down=true;last=p;}else{release();armed=false;}
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(BridgeMessage(m,w,l)){update();return 0;}
 if(m==WM_HOTKEY){if(w==1){release();armed=!armed;if(armed){target=GetForegroundWindow();waitRelease=true;}printf("Relay %s\n",armed?"ON":"OFF");}else DestroyWindow(h);return 0;}
 if(m==WM_TIMER){if(!armed || !IsWindow(target) || GetForegroundWindow()!=target){release();waitRelease=true;}return 0;}
 if(m==WM_DESTROY){release();BridgeStop();PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,m,w,l);
}
int main(int argc,char** argv){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 EnumDisplayMonitors(nullptr,nullptr,enumMonitor,0);
 for(size_t i=0;i<monitors.size();++i){auto r=monitors[i];printf("Monitor %zu: (%ld,%ld) %ld x %ld\n",i,r.left,r.top,r.right-r.left,r.bottom-r.top);}
 if(argc<2){puts("Usage: InkRelay <monitor index> [flipY]");return 0;}
 char* end{};long idx=strtol(argv[1],&end,10);if(*end||idx<0||size_t(idx)>=monitors.size())return 5;area=monitors[idx];flipY=argc>2;
 auto u=GetModuleHandleW(L"user32.dll"); auto create=reinterpret_cast<Create>(GetProcAddress(u,"CreateSyntheticPointerDevice"));
 inject=reinterpret_cast<Inject>(GetProcAddress(u,"InjectSyntheticPointerInput"));destroy=reinterpret_cast<Destroy>(GetProcAddress(u,"DestroySyntheticPointerDevice"));
 if(!create||!inject||!destroy)return 1; device=create(PT_PEN,1,POINTER_FEEDBACK_DEFAULT);if(!device)return 2;
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"InkRelay10";RegisterClassW(&wc);
 HWND h=CreateWindowW(wc.lpszClassName,L"InkRelay",WS_OVERLAPPEDWINDOW,0,0,100,100,nullptr,nullptr,wc.hInstance,nullptr);
 BridgeSetRelayMode(TRUE);
 if(!h||!BridgeStart(h)){puts("WinTab init failed");destroy(device);return 3;}
 if(!RegisterHotKey(h,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F8)||!RegisterHotKey(h,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F9)){DestroyWindow(h);destroy(device);return 4;}
 SetTimer(h,1,50,nullptr);puts("Focus target canvas. Ctrl+Alt+F8 toggles relay; Ctrl+Alt+F9 exits.");
 MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}destroy(device);return 0;
}
