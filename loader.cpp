#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <string>
int wmain(int argc,wchar_t** argv){
 if(argc!=2){fwprintf(stderr,L"Usage: BridgeLoader.exe <exact VRoid window title>\n");return 1;}
 HWND h=FindWindowW(nullptr,argv[1]); DWORD pid=0;
 DWORD tid=h?GetWindowThreadProcessId(h,&pid):0;
 if(!tid){fwprintf(stderr,L"Window not found\n");return 2;}
 wchar_t path[MAX_PATH]; DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
 if(!n||n>=MAX_PATH)return 3;
 std::wstring dll(path);dll.resize(dll.find_last_of(L"\\/")+1);dll+=L"HuionInkBridge.dll";
 HMODULE mod=LoadLibraryW(dll.c_str());if(!mod){fwprintf(stderr,L"DLL error %lu\n",GetLastError());return 4;}
 auto proc=reinterpret_cast<HOOKPROC>(GetProcAddress(mod,"BridgeBootstrap"));
 if(!proc){FreeLibrary(mod);return 5;}
 HHOOK hook=SetWindowsHookExW(WH_CALLWNDPROC,proc,mod,tid);
 if(!hook){fwprintf(stderr,L"Hook error %lu\n",GetLastError());FreeLibrary(mod);return 6;}
 UINT msg=RegisterWindowMessageW(L"HuionInkBridge.v06.Attach");
 DWORD_PTR result=0;
 BOOL sent=SendMessageTimeoutW(h,msg,0,0,SMTO_ABORTIFHUNG,5000,&result);
 if(!sent)fwprintf(stderr,L"Bootstrap message failed: %lu\n",GetLastError());
 else wprintf(L"Bootstrap requested for PID %lu. Check DebugView or debugger for result.\n",pid);
 wprintf(L"Press Enter to detach and exit.\n");getwchar();
 SendMessageTimeoutW(h,RegisterWindowMessageW(L"HuionInkBridge.v06.Detach"),0,0,SMTO_ABORTIFHUNG,5000,&result);
 UnhookWindowsHookEx(hook);FreeLibrary(mod);return sent?0:7;
}
