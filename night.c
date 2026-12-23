// Windows x64, Unicode. No CRT.
typedef void *H;
typedef unsigned int U;
typedef long long L;
typedef unsigned short W;
typedef struct {int x,y;} Point;
typedef struct {int l,t,r,b;} Rect;
typedef struct {H window; U id; L key,param; U time; Point pt; U reserved;} Msg;
#define API __declspec(dllimport)
API H GetForegroundWindow(void);
API U GetWindowThreadProcessId(H,U*);
API int CloseHandle(H);
API H CreateMutexW(H,int,const W*);
API U GetLastError(void);
API void ExitProcess(U);
API H GetModuleHandleW(const W*);
API int SetProcessDpiAwarenessContext(H);
API H CreateWindowExW(U,const W*,const W*,U,int,int,int,int,H,H,H,H);
API int ShowWindow(H,int);
API int GetClientRect(H,Rect*);
API int ClientToScreen(H,Point*);
API int IsIconic(H);
API L SetTimer(H,L,U,H);
API int GetMessageW(Msg*,H,U,U);
API L DispatchMessageW(Msg*);
API int MessageBoxW(H,const W*,const W*,U);
#include "filter.h"
API H GetDC(H);
API int ReleaseDC(H,H);
API H CreateCompatibleDC(H);
API H CreateDIBSection(H,void*,U,void**,H,U);
API H SelectObject(H,H);
API int DeleteObject(H);
API int BitBlt(H,int,int,int,int,H,int,int,U);
API int GdiFlush(void);
API int SetWindowDisplayAffinity(H,U);
API int UpdateLayeredWindow(H,H,Point*,Point*,H,Point*,U,U*,U);
API U GetModuleFileNameW(H,W*,U);
API int CreateProcessW(W*,W*,H,H,int,U,H,W*,H,H);
API U WaitForSingleObject(H,U);
static W path[32768];
static L si[13]={104};
static struct {H proc,thread;U pid,tid;} child;
static H layer,dc[2],bmp[2];
static Pixel *pixels[2];
static Point size;
static int draw(void){
 H win=GetForegroundWindow();
 U pid=0;
 if(!win || !GetWindowThreadProcessId(win,&pid))return 0;
 if(pid!=child.pid||IsIconic(win))return 0;
 Rect r;
 Point pos={0,0},zero={0,0};
 if(!GetClientRect(win,&r)||!ClientToScreen(win,&pos))return 0;
 int w=r.r,h=r.b;
 if(w<300||h<200||w>8192||h>4320)return 0;
 if(w!=size.x||h!=size.y){
  int info[12]={40,w,-h,0x200001};
  for(int i=0;i<2;i++){
   H b=CreateDIBSection(dc[i],info,0,(void**)&pixels[i],0,0);
   if(!b)ExitProcess(2);
   SelectObject(dc[i],b);
   if(bmp[i])DeleteObject(bmp[i]);
   bmp[i]=b;
  }
  size=(Point){w,h};
 }
 H screen=GetDC(0);
 int ok=BitBlt(dc[0],0,0,w,h,screen,pos.x,pos.y,0xcc0020);
 GdiFlush();
 ReleaseDC(0,screen);
 if(!ok||!filter(pixels[0],pixels[1],w,h)||GetForegroundWindow()!=win)return 0;
 U blend=0x01ff0000;
 return UpdateLayeredWindow(layer,0,&pos,&size,dc[1],&zero,0,&blend,2);
}
void start(void){
 SetProcessDpiAwarenessContext((H)-4);
 U n=GetModuleFileNameW(0,path,32768);
 while(n&&path[n-1]!=92)n--;
 if(!n||n>32755)ExitProcess(1);
 for(int i=0;i<11;i++)path[n+i]=L"WB_PVZ.exe"[i];
 if(!CreateProcessW(path,0,0,0,0,0,0,0,si,&child)){
  MessageBoxW(0,L"Cannot start WB_PVZ.exe",L"WB Night",16);
  ExitProcess(1);
 }
 CloseHandle(child.thread);
 layer=CreateWindowExW(0x080800a8,L"STATIC",L"",0x80000000,0,0,1,1,0,0,GetModuleHandleW(0),0);
 dc[0]=CreateCompatibleDC(0);dc[1]=CreateCompatibleDC(0);
 if(!layer||!dc[0]||!dc[1]||!SetTimer(0,0,100,0)){
  MessageBoxW(0,L"Screen correction unavailable",L"WB Night",48);
  ExitProcess(2);
 }
 if(!SetWindowDisplayAffinity(layer,0x11)) {
  MessageBoxW(0,L"Overlay capture exclusion unavailable. Screen correction disabled.",L"WB Night",48);
  ExitProcess(2);
 }
 Msg msg;
 while(GetMessageW(&msg,0,0,0)>0){
  if(msg.id==275){
   if(WaitForSingleObject(child.proc,0)!=258)break;
   ShowWindow(layer,draw()?8:0);
  }else DispatchMessageW(&msg);
 }
 ExitProcess(0);
}
