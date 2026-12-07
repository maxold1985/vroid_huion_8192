#include <windows.h>
#include <MinHook.h>
#include <cstring>
extern "C" BOOL BridgeHookSample(BOOL*,float*);
void SyncAutoFrame();
static BOOL ReadFrameSample(BOOL* tip,float* pressure){SyncAutoFrame();return BridgeHookSample(tip,pressure);}
extern "C" BOOL BridgeContact();
extern "C" float BridgePressure();
// IL2CPP static method: hidden MethodInfo argument on Windows x64.
using PressureFn = float(*)(const void*);
static PressureFn originalPressure{};
static void* target{};
static DWORD owner{};
static bool enabled{};
static float ReadPressure(const void* method){
    BOOL tip{}; float pressure{};
    if(GetCurrentThreadId()==owner && ReadFrameSample(&tip,&pressure))
        return tip?pressure:0.f;
    return originalPressure(method);
}
BOOL AttachFloatPressure(){
    if(target){ if(enabled)return TRUE; owner=GetCurrentThreadId(); enabled=MH_EnableHook(target)==MH_OK; return enabled; }
    auto base=reinterpret_cast<unsigned char*>(GetModuleHandleW(L"GameAssembly.dll"));
    if(!base)return FALSE;
    constexpr SIZE_T rva=0x392FE10;
    constexpr unsigned char signature[]={0x48,0x83,0xec,0x28,0x80,0x3d,0xae,0x8c,0x2d,0x02,0x00,0x75,0x18,0x48,0x8d,0x0d,0xb4,0xed,0xf5,0x01,0xe8,0xe7,0x61,0xa7,0xfc,0xf0,0x83,0x0c,0x24,0x00,0xc6,0x05};
    unsigned char actual[sizeof(signature)]{}; SIZE_T n{};
    auto address=base+rva;
    if(!ReadProcessMemory(GetCurrentProcess(),address,actual,sizeof(actual),&n)||n!=sizeof(actual)||memcmp(actual,signature,sizeof(actual)))return FALSE;
    auto status=MH_Initialize();
    if(status!=MH_OK && status!=MH_ERROR_ALREADY_INITIALIZED)return FALSE;
    void* trampoline=nullptr;
    if(MH_CreateHook(address,reinterpret_cast<void*>(&ReadPressure),&trampoline)!=MH_OK)return FALSE;
    originalPressure=reinterpret_cast<PressureFn>(trampoline);
    owner=GetCurrentThreadId();
    if(MH_EnableHook(address)!=MH_OK){MH_RemoveHook(address);return FALSE;}
    target=address;enabled=true;return TRUE;
}
BOOL DetachFloatPressure(){
    if(!target||!enabled)return TRUE;
    if(MH_DisableHook(target)!=MH_OK)return FALSE;
    // Keep trampoline allocated until process exit to avoid racing callbacks.
    enabled=false;return TRUE;
}

// Independent IL2CPP contact hook, same owner-thread restriction.
using ContactFn = bool(*)(const void*);
static ContactFn originalContact{};
static void* contactTarget{};
static bool contactEnabled{};
static DWORD contactOwner{};
static bool ReadContact(const void* method){
    BOOL tip{}; float pressure{};
    if(GetCurrentThreadId()==contactOwner && ReadFrameSample(&tip,&pressure))
        return tip!=FALSE;
    return originalContact(method);
}
BOOL AttachStylusContact(){
    if(contactTarget){if(contactEnabled)return TRUE; contactOwner=GetCurrentThreadId(); contactEnabled=MH_EnableHook(contactTarget)==MH_OK;return contactEnabled;}
    auto base=reinterpret_cast<unsigned char*>(GetModuleHandleW(L"GameAssembly.dll"));
    if(!base)return FALSE;
    constexpr unsigned char signature[]={0x48,0x83,0xec,0x28,0x80,0x3d,0x0d,0x8c,0x2d,0x02,0x00,0x75,0x29,0x48,0x8d,0x0d,0x4c,0x8b,0xfa,0x01,0xe8,0x47,0x61,0xa7,0xfc,0xf0,0x83,0x0c,0x24,0x00,0x48,0x8d};
    auto address=base+0x392FEB0;
    unsigned char actual[sizeof(signature)]{}; SIZE_T n{};
    if(!ReadProcessMemory(GetCurrentProcess(),address,actual,sizeof(actual),&n)||n!=sizeof(actual)||memcmp(actual,signature,sizeof(actual)))return FALSE;
    auto status=MH_Initialize();
    if(status!=MH_OK && status!=MH_ERROR_ALREADY_INITIALIZED)return FALSE;
    void* trampoline=nullptr;
    if(MH_CreateHook(address,reinterpret_cast<void*>(&ReadContact),&trampoline)!=MH_OK)return FALSE;
    originalContact=reinterpret_cast<ContactFn>(trampoline);
    contactOwner=GetCurrentThreadId();
    if(MH_EnableHook(address)!=MH_OK){MH_RemoveHook(address);return FALSE;}
    contactTarget=address;contactEnabled=true;return TRUE;
}
BOOL DetachStylusContact(){
    if(!contactTarget||!contactEnabled)return TRUE;
    if(MH_DisableHook(contactTarget)!=MH_OK)return FALSE;
    contactEnabled=false;return TRUE;
}

// Experimental IL2CPP tip-state hook, same owner-thread restriction.
using TipFn = bool(*)(const void*);
static TipFn originalTip{};
static void* tipTarget{};
static bool tipEnabled{};
static DWORD tipOwner{};
static bool ReadTip(const void* method){
    BOOL tip{}; float pressure{};
    if(GetCurrentThreadId()==tipOwner && ReadFrameSample(&tip,&pressure))
        return tip!=FALSE; // level, not a consumable rising edge
    return originalTip(method);
}
BOOL AttachTipDown(){
    if(tipTarget){if(tipEnabled)return TRUE; tipOwner=GetCurrentThreadId(); tipEnabled=MH_EnableHook(tipTarget)==MH_OK;return tipEnabled;}
    auto base=reinterpret_cast<unsigned char*>(GetModuleHandleW(L"GameAssembly.dll"));
    if(!base)return FALSE;
    constexpr unsigned char signature[]={0x48,0x83,0xec,0x28,0x80,0x3d,0x72,0x83,0x2d,0x02,0x00,0x75,0x18,0x48,0x8d,0x0d,0x44,0xcb,0x00,0x02,0xe8,0xa7,0x58,0xa7,0xfc,0xf0,0x83,0x0c,0x24,0x00,0xc6,0x05};
    auto address=base+0x3930750;
    unsigned char actual[sizeof(signature)]{}; SIZE_T n{};
    if(!ReadProcessMemory(GetCurrentProcess(),address,actual,sizeof(actual),&n)||n!=sizeof(actual)||memcmp(actual,signature,sizeof(actual)))return FALSE;
    auto status=MH_Initialize();
    if(status!=MH_OK && status!=MH_ERROR_ALREADY_INITIALIZED)return FALSE;
    void* trampoline=nullptr;
    if(MH_CreateHook(address,reinterpret_cast<void*>(&ReadTip),&trampoline)!=MH_OK)return FALSE;
    originalTip=reinterpret_cast<TipFn>(trampoline);
    tipOwner=GetCurrentThreadId();
    if(MH_EnableHook(address)!=MH_OK){MH_RemoveHook(address);return FALSE;}
    tipTarget=address;tipEnabled=true;return TRUE;
}
BOOL DetachTipDown(){
    if(!tipTarget||!tipEnabled)return TRUE;
    if(MH_DisableHook(tipTarget)!=MH_OK)return FALSE;
    tipEnabled=false;return TRUE;
}

// Experimental opt-in: bypasses original brush scaling.
// IL2CPP static method: hidden MethodInfo argument on Windows x64.
using CalcFn = float(*)(const void*);
static CalcFn originalCalc{};
static void* calcTarget{};
static DWORD calcOwner{};
static bool calcEnabled{};
static float ReadCalc(const void* method){
    BOOL tip{}; float pressure{};
    if(GetCurrentThreadId()==calcOwner && ReadFrameSample(&tip,&pressure))
        return tip?pressure:0.f;
    return originalCalc(method);
}
BOOL AttachCalcPressure(){
    wchar_t opt[8]{};
    if(GetEnvironmentVariableW(L"HUION_BRIDGE_CALC",opt,8)!=1 || opt[0]!=L'1')return FALSE;
    if(calcTarget){ if(calcEnabled)return TRUE; calcOwner=GetCurrentThreadId(); calcEnabled=MH_EnableHook(calcTarget)==MH_OK; return calcEnabled; }
    auto base=reinterpret_cast<unsigned char*>(GetModuleHandleW(L"GameAssembly.dll"));
    if(!base)return FALSE;
    constexpr SIZE_T rva=0x3930410;
    constexpr unsigned char signature[]={0x48,0x83,0xec,0x48,0x0f,0x29,0x74,0x24,0x30,0x33,0xc9,0x0f,0x29,0x7c,0x24,0x20,0xe8,0xfb,0x8e,0x0f,0x00,0x48,0x85,0xc0,0x0f,0x84,0x97,0x01,0x00,0x00,0x48,0x8b};
    unsigned char actual[sizeof(signature)]{}; SIZE_T n{};
    auto address=base+rva;
    if(!ReadProcessMemory(GetCurrentProcess(),address,actual,sizeof(actual),&n)||n!=sizeof(actual)||memcmp(actual,signature,sizeof(actual)))return FALSE;
    auto status=MH_Initialize();
    if(status!=MH_OK && status!=MH_ERROR_ALREADY_INITIALIZED)return FALSE;
    void* trampoline=nullptr;
    if(MH_CreateHook(address,reinterpret_cast<void*>(&ReadCalc),&trampoline)!=MH_OK)return FALSE;
    originalCalc=reinterpret_cast<CalcFn>(trampoline);
    calcOwner=GetCurrentThreadId();
    if(MH_EnableHook(address)!=MH_OK){MH_RemoveHook(address);return FALSE;}
    calcTarget=address;calcEnabled=true;return TRUE;
}
BOOL DetachCalcPressure(){
    if(!calcTarget||!calcEnabled)return TRUE;
    if(MH_DisableHook(calcTarget)!=MH_OK)return FALSE;
    // Keep trampoline allocated until process exit to avoid racing callbacks.
    calcEnabled=false;return TRUE;
}

