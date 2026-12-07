#include <windows.h>
#include "compatibility.h"
#include "native_ink.h"
static bool nativeInk=false; static NativeInkConfig nativeConfig;
#include <commctrl.h>
#include <algorithm>
#include <cmath>
extern "C" BOOL BridgeStart(HWND);
extern "C" void BridgeStop();
extern "C" BOOL BridgeMessage(UINT,WPARAM,LPARAM);
extern "C" BOOL BridgeSample(BOOL*,float*);
extern "C" BOOL BridgeContact();
extern "C" float BridgePressure();
void ResetAutoFrame();
BOOL AttachFloatPressure();
BOOL DetachFloatPressure();
BOOL AttachStylusContact();
BOOL DetachStylusContact();
BOOL AttachTipDown();
BOOL AttachCalcPressure();
BOOL DetachCalcPressure();
BOOL DetachTipDown();
using PenFn=BOOL(WINAPI*)(UINT32,POINTER_PEN_INFO*);
using HistoryFn=BOOL(WINAPI*)(UINT32,UINT32*,POINTER_PEN_INFO*);
static HistoryFn originalHistory{};
static void** historySlot{};
static PenFn original{};
static void** slot{};
static HWND window{};
static constexpr UINT_PTR subclassId=0x484942;
// Only consume WinTab state on its owning thread. Preserve native event
// boundaries; an UPDATE cannot replace a missing WM_POINTERDOWN/UP.
static DWORD ownerThread{};
static void MergeSample(POINTER_PEN_INFO& info){
 if(nativeInk){if(info.pointerInfo.pointerType==PT_PEN && (info.penMask&PEN_MASK_PRESSURE)){UINT raw=info.pressure;info.pressure=nativeConfig.map(raw);static thread_local unsigned counter=0;if((++counter%120)==1){wchar_t b[128]{};swprintf_s(b,L"HuionInkBridge Ink raw=%u corrected=%u\n",raw,info.pressure);OutputDebugStringW(b);}}return;}
 BOOL sampleTip{}; float pressure{};
 if(GetCurrentThreadId()!=ownerThread || !BridgeSample(&sampleTip,&pressure))return;
 auto& flags=info.pointerInfo.pointerFlags;
 if(info.pointerInfo.pointerType!=PT_PEN || !(flags&POINTER_FLAG_INRANGE))return;
 const bool tip=sampleTip!=FALSE;
 const bool nativeTip=(flags&POINTER_FLAG_INCONTACT)!=0;
 if(tip!=nativeTip)OutputDebugStringW(L"HuionInkBridge: WinTab/native contact mismatch\n");
 info.penMask |= PEN_MASK_PRESSURE;
 info.pressure=tip?static_cast<UINT32>(std::lround(std::clamp(pressure,0.f,1.f)*1024.f)):0;
 // Repair contact only on updates, never rewrite DOWN/UP/CANCELED.
 if((flags&POINTER_FLAG_UPDATE) && !(flags&(POINTER_FLAG_DOWN|POINTER_FLAG_UP|POINTER_FLAG_CANCELED))){
  if(tip) flags |= POINTER_FLAG_INCONTACT;
  else flags &= ~POINTER_FLAG_INCONTACT;
 }
}
static BOOL WINAPI ReadPen(UINT32 id, POINTER_PEN_INFO* info){
 if(!original || !original(id,info))return FALSE;
 if(info)MergeSample(*info);
 return TRUE;
}
static BOOL WINAPI ReadHistory(UINT32 id, UINT32* count, POINTER_PEN_INFO* info){
 if(!originalHistory || !originalHistory(id,count,info))return FALSE;
 if(count && *count && info){if(nativeInk){for(UINT32 i=0;i<*count;++i)MergeSample(info[i]);}else MergeSample(info[0]);}
 return TRUE;
}
static LRESULT CALLBACK WindowProc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
 if(!nativeInk)BridgeMessage(m,w,l);
 return DefSubclassProc(h,m,w,l);
}
// Must be called on the target window thread, with a verified writable
// function-pointer slot for GetPointerPenInfo in the current process.
extern "C" __declspec(dllexport) BOOL BridgeAttach(HWND h,void** target){
 if(slot||!h||!target||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return FALSE;
 auto expected=reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetPointerPenInfo"));
 MEMORY_BASIC_INFORMATION mbi{};
 if(!expected||!VirtualQuery(target,&mbi,sizeof(mbi))||mbi.State!=MEM_COMMIT||mbi.Protect!=PAGE_READWRITE||reinterpret_cast<ULONG_PTR>(target)%sizeof(void*)||*target!=expected)return FALSE;
 if(!nativeInk&&!BridgeStart(h))return FALSE;
 if(!SetWindowSubclass(h,WindowProc,subclassId,0)){BridgeStop();return FALSE;}
 ownerThread=GetCurrentThreadId();
 original=reinterpret_cast<PenFn>(expected);
 if(InterlockedCompareExchangePointer(target,reinterpret_cast<void*>(&ReadPen),expected)!=expected){RemoveWindowSubclass(h,WindowProc,subclassId);BridgeStop();return FALSE;}
 slot=target;window=h;return TRUE;
}
extern "C" __declspec(dllexport) BOOL BridgeDetach(){
 if(!slot||GetWindowThreadProcessId(window,nullptr)!=GetCurrentThreadId())return FALSE;
 if(!DetachCalcPressure())return FALSE;
 if(!DetachTipDown())return FALSE;
 if(!DetachStylusContact())return FALSE;
 if(!DetachFloatPressure())return FALSE;
 ResetAutoFrame();
 if(historySlot){
  if(InterlockedCompareExchangePointer(historySlot,reinterpret_cast<void*>(originalHistory),reinterpret_cast<void*>(&ReadHistory))!=reinterpret_cast<void*>(&ReadHistory))return FALSE;
  historySlot=nullptr;
 }
 if(InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(original),reinterpret_cast<void*>(&ReadPen))!=reinterpret_cast<void*>(&ReadPen))return FALSE;
 RemoveWindowSubclass(window,WindowProc,subclassId);BridgeStop();slot=nullptr;window=nullptr;return TRUE;
}

extern "C" __declspec(dllexport) BOOL BridgeAttachPair(HWND h,void** penTarget,void** histTarget){
 if(!histTarget || histTarget==penTarget)return FALSE;
 auto expected=reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetPointerPenInfoHistory"));
 MEMORY_BASIC_INFORMATION mbi{};
 if(!expected||!VirtualQuery(histTarget,&mbi,sizeof(mbi))||mbi.State!=MEM_COMMIT||mbi.Protect!=PAGE_READWRITE||reinterpret_cast<ULONG_PTR>(histTarget)%sizeof(void*)||*histTarget!=expected)return FALSE;
 if(!BridgeAttach(h,penTarget))return FALSE;
 originalHistory=reinterpret_cast<HistoryFn>(expected);
 if(InterlockedCompareExchangePointer(histTarget,reinterpret_cast<void*>(&ReadHistory),expected)!=expected){BridgeDetach();return FALSE;}
 historySlot=histTarget;return TRUE;
}
// Find a unique pair of adjacent resolved API pointers in writable PE sections.
// Refuse ambiguous layouts rather than relying on version-specific RVAs.
extern "C" __declspec(dllexport) BOOL BridgeAttachUnity(HWND h){
 if(slot || !h || GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return FALSE;
 auto base=reinterpret_cast<BYTE*>(GetModuleHandleW(L"UnityPlayer.dll"));
 auto user=GetModuleHandleW(L"user32.dll");
 if(!base||!user)return FALSE;
 auto pen=reinterpret_cast<void*>(GetProcAddress(user,"GetPointerPenInfo"));
 auto hist=reinterpret_cast<void*>(GetProcAddress(user,"GetPointerPenInfoHistory"));
 if(!pen||!hist)return FALSE;
 auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);
 if(dos->e_magic!=IMAGE_DOS_SIGNATURE)return FALSE;
 auto nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
 if(nt->Signature!=IMAGE_NT_SIGNATURE)return FALSE;
 void** found=nullptr;
 auto sec=IMAGE_FIRST_SECTION(nt);
 for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){
  if(!(sec[i].Characteristics&IMAGE_SCN_MEM_WRITE))continue;
  size_t start=sec[i].VirtualAddress, len=sec[i].Misc.VirtualSize;
  if(start>=nt->OptionalHeader.SizeOfImage || len>nt->OptionalHeader.SizeOfImage-start)continue;
  for(size_t j=0;j+2*sizeof(void*)<=len;j+=sizeof(void*)){
   auto p=reinterpret_cast<void**>(base+start+j);
   MEMORY_BASIC_INFORMATION mbi{};
   if(!VirtualQuery(p,&mbi,sizeof(mbi))||mbi.State!=MEM_COMMIT||mbi.Protect!=PAGE_READWRITE)continue;
   if(reinterpret_cast<BYTE*>(p)+2*sizeof(void*)>reinterpret_cast<BYTE*>(mbi.BaseAddress)+mbi.RegionSize)continue;
   if(p[0]==hist && p[1]==pen){if(found)return FALSE;found=p;}
  }
 }
 // Some Unity builds allocate the API table on the heap. This scanner
 // deliberately does not scan arbitrary heap memory; use explicit slots then.
 if(!found)return FALSE;
 return BridgeAttachPair(h,found+1,found);
}

// Resolve the heap-backed table observed in the supplied UnityPlayer build.
// Exact API addresses are checked before any write.
static BOOL AttachObservedTable(HWND h){
 auto base=reinterpret_cast<BYTE*>(GetModuleHandleW(L"UnityPlayer.dll"));
 auto user=GetModuleHandleW(L"user32.dll");
 if(!base||!user)return FALSE;
 auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);
 if(dos->e_magic!=IMAGE_DOS_SIGNATURE)return FALSE;
 auto nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
 constexpr size_t rva=0x1eae280;
 if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->OptionalHeader.SizeOfImage<rva+sizeof(void*))return FALSE;
 void** table=nullptr; SIZE_T read=0;
 if(!ReadProcessMemory(GetCurrentProcess(),base+rva,&table,sizeof(table),&read)||read!=sizeof(table)||!table)return FALSE;
 void* entries[2]{};
 auto addr=reinterpret_cast<ULONG_PTR>(table);
 if(addr>~ULONG_PTR(0)-0x20)return FALSE;
 auto history=reinterpret_cast<void**>(addr+0x10);
 if(!ReadProcessMemory(GetCurrentProcess(),history,entries,sizeof(entries),&read)||read!=sizeof(entries))return FALSE;
 if(entries[0]!=reinterpret_cast<void*>(GetProcAddress(user,"GetPointerPenInfoHistory"))||
    entries[1]!=reinterpret_cast<void*>(GetProcAddress(user,"GetPointerPenInfo")))return FALSE;
 return BridgeAttachPair(h,history+1,history);
}
extern "C" __declspec(dllexport) LRESULT CALLBACK BridgeBootstrap(int code,WPARAM w,LPARAM l){
 if(code>=0 && l){
  auto m=reinterpret_cast<CWPSTRUCT*>(l);
  if(m->message==RegisterWindowMessageW(L"HuionInkBridge.v06.Attach") || m->message==RegisterWindowMessageW(L"HuionInkBridge.v102.NativeAttach")){
   if(!slot && !CompatibleModules()){OutputDebugStringW(L"HuionInkBridge: incompatible module hashes; attach blocked\n");return CallNextHookEx(nullptr,code,w,l);}
   // Keep module resident until process exit, including outstanding callbacks.
   HMODULE self{};
   if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
      reinterpret_cast<LPCWSTR>(&BridgeBootstrap),&self)){
    if(!slot){nativeInk=m->message==RegisterWindowMessageW(L"HuionInkBridge.v102.NativeAttach");nativeConfig=LoadNativeInk(ConfigPath(self));}
    BOOL ok=slot?TRUE:AttachObservedTable(m->hwnd);
    if(!ok)ok=BridgeAttachUnity(m->hwnd);
    if(ok)ResetAutoFrame();
    if(ok&&!nativeInk)OutputDebugStringW(AttachFloatPressure()?L"HuionInkBridge: float pressure enabled\n":L"HuionInkBridge: float pressure unavailable\n");
    if(ok&&!nativeInk)OutputDebugStringW(AttachStylusContact()?L"HuionInkBridge: stylus contact enabled\n":L"HuionInkBridge: stylus contact unavailable\n");
    if(ok&&!nativeInk)OutputDebugStringW(AttachCalcPressure()?L"HuionInkBridge: calculated pressure override enabled\n":L"HuionInkBridge: calculated pressure override inactive\n");
    if(ok&&!nativeInk)OutputDebugStringW(AttachTipDown()?L"HuionInkBridge: tip state enabled\n":L"HuionInkBridge: tip state unavailable\n");
    OutputDebugStringW(ok?L"HuionInkBridge: attached\n":L"HuionInkBridge: attach failed (table or WinTab unavailable)\n");
   }
  }else if(m->message==RegisterWindowMessageW(L"HuionInkBridge.v06.Detach")){
   OutputDebugStringW(BridgeDetach()?L"HuionInkBridge: detached\n":L"HuionInkBridge: detach failed or inactive\n");
  }
 }
 return CallNextHookEx(nullptr,code,w,l);
}
