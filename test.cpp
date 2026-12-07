#include <windows.h>
#include <cwchar>
#include <set>
static std::set<UINT> levels;
extern "C" __declspec(dllimport) BOOL BridgePressureSnapshot(UINT*,LONG*,LONG*,float*);
extern "C" __declspec(dllimport) BOOL BridgeStart(HWND);
extern "C" __declspec(dllimport) void BridgeStop();
extern "C" __declspec(dllimport) BOOL BridgeMessage(UINT,WPARAM,LPARAM);
extern "C" __declspec(dllimport) float BridgePressure();
extern "C" __declspec(dllimport) UINT BridgeRaw();
extern "C" __declspec(dllimport) LONG BridgeMaximum();
extern "C" __declspec(dllimport) BOOL BridgeContact();
extern "C" __declspec(dllimport) DWORD BridgeButtons();
LRESULT CALLBACK Proc(HWND h,UINT m,WPARAM w,LPARAM l){if(BridgeMessage(m,w,l)){UINT r; LONG lo,hi; float f; if(BridgePressureSnapshot(&r,&lo,&hi,&f))levels.insert(r); InvalidateRect(h,nullptr,TRUE);return 0;}switch(m){case WM_PAINT:{PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);wchar_t s[160];swprintf_s(s,L"WinTab: %u / %ld | %.6f | tip=%d | buttons=%08lX",BridgeRaw(),BridgeMaximum(),BridgePressure(),BridgeContact(),BridgeButtons());TextOutW(dc,20,20,s,lstrlenW(s));swprintf_s(s,L"Distinct raw pressure values observed: %zu (F5 resets)",levels.size());TextOutW(dc,20,50,s,lstrlenW(s));EndPaint(h,&ps);return 0;}case WM_KEYDOWN:if(w==VK_F5){levels.clear();InvalidateRect(h,nullptr,TRUE);}return 0;case WM_DESTROY:BridgeStop();PostQuitMessage(0);return 0;}return DefWindowProcW(h,m,w,l);}
int main(){auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=Proc;wc.hInstance=inst;wc.lpszClassName=L"InkBridgeTest";wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassW(&wc);auto h=CreateWindowW(wc.lpszClassName,L"Huion WinTab test",WS_OVERLAPPEDWINDOW|WS_VISIBLE,100,100,600,350,nullptr,nullptr,inst,nullptr);if(!h||!BridgeStart(h)){MessageBoxW(h,L"WinTab initialization failed",L"Error",MB_OK);return 1;}MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;}
