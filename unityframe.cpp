#include <windows.h>
#include <cstdint>
using Resolve=void*(*)(const char*);
using FrameCount=int(*)();
extern "C" BOOL BridgeBeginUnityFrame(std::uint64_t);
extern "C" void BridgeResetUnityFrame();
static thread_local FrameCount count{};
static thread_local bool attempted=false;
static thread_local bool busy=false;
void ResetAutoFrame(){count=nullptr;attempted=false;BridgeResetUnityFrame();}
void SyncAutoFrame(){
 if(busy)return;
 if(!attempted){
  attempted=true;
  wchar_t opt[8]{};
  if(GetEnvironmentVariableW(L"HUION_BRIDGE_FRAME",opt,8)!=1||opt[0]!=L'1')return;
  auto module=GetModuleHandleW(L"GameAssembly.dll");
  if(!module)return;
  auto resolve=reinterpret_cast<Resolve>(GetProcAddress(module,"il2cpp_resolve_icall"));
  if(!resolve)return;
  count=reinterpret_cast<FrameCount>(resolve("UnityEngine.Time::get_frameCount()"));
  if(!count)count=reinterpret_cast<FrameCount>(resolve("UnityEngine.Time::get_frameCount"));
  MEMORY_BASIC_INFORMATION mbi{};
  if(!count||!VirtualQuery(reinterpret_cast<void*>(count),&mbi,sizeof(mbi))||mbi.State!=MEM_COMMIT||!(mbi.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))||(mbi.Protect&PAGE_GUARD))count=nullptr;
  OutputDebugStringW(count?L"HuionInkBridge: experimental frame counter resolved\n":L"HuionInkBridge: frame counter unavailable\n");
 }
 if(!count)return;
 busy=true;
 auto token=static_cast<std::uint32_t>(count());
 BridgeBeginUnityFrame(token);
 busy=false;
}
