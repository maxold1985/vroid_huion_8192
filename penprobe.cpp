#include <windows.h>
#include <cstdio>
// Explicit, user-triggered synthetic stroke at the current cursor position.
int main(){
 auto user=GetModuleHandleW(L"user32.dll");
 using Create=HSYNTHETICPOINTERDEVICE(WINAPI*)(POINTER_INPUT_TYPE,ULONG,POINTER_FEEDBACK_MODE);
 using Inject=BOOL(WINAPI*)(HSYNTHETICPOINTERDEVICE,const POINTER_TYPE_INFO*,UINT32);
 using Destroy=VOID(WINAPI*)(HSYNTHETICPOINTERDEVICE);
 auto create=reinterpret_cast<Create>(GetProcAddress(user,"CreateSyntheticPointerDevice"));
 auto inject=reinterpret_cast<Inject>(GetProcAddress(user,"InjectSyntheticPointerInput"));
 auto destroy=reinterpret_cast<Destroy>(GetProcAddress(user,"DestroySyntheticPointerDevice"));
 if(!create||!inject||!destroy){puts("Synthetic pointer API unavailable");return 1;}
 auto device=create(PT_PEN,1,POINTER_FEEDBACK_DEFAULT);
 if(!device){printf("Create failed: %lu\n",GetLastError());return 2;}
 puts("Place mouse cursor on a blank drawing canvas within 5 seconds. Do not touch the pen.");
 Sleep(5000); POINT start{}; if(!GetCursorPos(&start)){destroy(device);return 3;}
 auto send=[&](POINT pos, POINTER_FLAGS flags, UINT32 pressure){
  POINTER_TYPE_INFO sample{};sample.type=PT_PEN;
  auto& pen=sample.penInfo;pen.pointerInfo.pointerType=PT_PEN;pen.pointerInfo.pointerId=1;
  pen.pointerInfo.ptPixelLocation=pos;pen.pointerInfo.pointerFlags=flags;
  pen.penMask=PEN_MASK_PRESSURE;pen.pressure=pressure;
  if(!inject(device,&sample,1)){printf("Inject failed: %lu, flags=%lx\n",GetLastError(),(unsigned long)flags);return false;}return true;
 };
 constexpr POINTER_FLAGS range=POINTER_FLAG_INRANGE;
 constexpr POINTER_FLAGS contact=range|POINTER_FLAG_INCONTACT;
 bool ok=send(start,contact|POINTER_FLAG_DOWN,128); POINT last=start;
 if(ok){for(int i=1;i<=60;++i){POINT next{start.x+i,start.y}; if(!send(next,contact|POINTER_FLAG_UPDATE,128+i*14)){ok=false;break;}last=next;Sleep(16);} if(!send(last,range|POINTER_FLAG_UP,0))ok=false;}
 destroy(device);puts(ok?"Stroke injected; inspect target canvas.":"Stroke failed.");return ok?0:4;
}
