// Shuttleforge-cut-1224bC - Windows 入口（Win32 + WGL OpenGL 3.3 Core）
// 与 main_linux.cpp 参数/键位对齐：--shot/--cam/--tod/--season/--knifeidx/
// --skin/--knife/--cook/--paintdemo/--chatdemo/--backpack/--touch/--host/--join/--official
// 资产相对路径加载（assets/），exe 须放在 engine 目录下运行（或同目录带 assets/）。
// 音频：winmm waveOut 拉取 audio_mix（48k 立体声 float->s16）。
// 对讲麦克风（Y）Windows 版未接（Linux arecord / Mac CoreAudio 已有），talk 键照常传给引擎。
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "engine.h"
#include "gl.h"
#include "audio.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include <thread>
#include <atomic>

typedef HGLRC (WINAPI *PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC,HGLRC,const int*);
static double now_s(){
  static LARGE_INTEGER freq={0};
  if(!freq.QuadPart)QueryPerformanceFrequency(&freq);
  LARGE_INTEGER t;QueryPerformanceCounter(&t);
  return (double)t.QuadPart/(double)freq.QuadPart;
}

// ---- waveOut 音频线程 ----
static std::atomic<bool> g_audio_run{false};
static void audio_thread(){
  WAVEFORMATEX fmt={};
  fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=2;fmt.nSamplesPerSec=48000;
  fmt.wBitsPerSample=16;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=48000*4;
  HWAVEOUT hwo=nullptr;
  if(waveOutOpen(&hwo,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){
    fprintf(stderr,"[win] waveOutOpen failed, no audio\n");return;
  }
  const int FRAMES=1024,NBUF=4;
  static short bufs[NBUF][FRAMES*2];
  static WAVEHDR hdrs[NBUF];
  static float mixbuf[FRAMES*2];
  for(int i=0;i<NBUF;i++){
    memset(&hdrs[i],0,sizeof(WAVEHDR));
    hdrs[i].lpData=(LPSTR)bufs[i];
    hdrs[i].dwBufferLength=FRAMES*4;
    waveOutPrepareHeader(hwo,&hdrs[i],sizeof(WAVEHDR));
    hdrs[i].dwFlags|=WHDR_DONE;
  }
  int idx=0;
  while(g_audio_run){
    WAVEHDR& h=hdrs[idx];
    if(h.dwFlags&WHDR_DONE){
      audio_mix(mixbuf,FRAMES);
      for(int i=0;i<FRAMES*2;i++){
        float v=mixbuf[i];
        if(v>1)v=1;if(v<-1)v=-1;
        bufs[idx][i]=(short)(v*32767.0f);
      }
      h.dwFlags&=~WHDR_DONE;
      waveOutWrite(hwo,&h,sizeof(WAVEHDR));
      idx=(idx+1)%NBUF;
    }else Sleep(2);
  }
  waveOutReset(hwo);
  for(int i=0;i<NBUF;i++)waveOutUnprepareHeader(hwo,&hdrs[i],sizeof(WAVEHDR));
  waveOutClose(hwo);
}

// ---- 窗口/输入 ----
static Input g_in;
static bool g_keys[256]={};
static bool g_running=true,g_dragging=false;
static int g_lx=0,g_ly=0,g_W=1280,g_H=720;
static LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
  switch(msg){
    case WM_CLOSE:case WM_DESTROY:g_running=false;PostQuitMessage(0);return 0;
    case WM_KEYDOWN:case WM_SYSKEYDOWN:
      if(wp<256)g_keys[wp]=true;
      return 0;
    case WM_KEYUP:case WM_SYSKEYUP:
      if(wp<256)g_keys[wp]=false;
      return 0;
    case WM_CHAR:
      if(wp>=32&&wp<127&&g_in.typed_len<15) // typed供聊天与起名,引擎按状态消费
        g_in.typed[g_in.typed_len++]=(char)wp;
      return 0;
    case WM_LBUTTONDOWN:
      g_dragging=true;g_lx=(short)LOWORD(lp);g_ly=(short)HIWORD(lp);
      g_in.swing=true;g_in.click=true;SetCapture(hwnd);return 0;
    case WM_LBUTTONUP:g_dragging=false;ReleaseCapture();return 0;
    case WM_MOUSEMOVE:
      if(g_dragging){
        int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
        g_in.mouse_dx+=(float)(x-g_lx);g_in.mouse_dy+=(float)(y-g_ly);
        g_lx=x;g_ly=y;
      }
      return 0;
    case WM_SIZE:
      g_W=LOWORD(lp);g_H=HIWORD(lp);
      if(g_W>0&&g_H>0)engine_resize(g_W,g_H);
      return 0;
  }
  return DefWindowProcA(hwnd,msg,wp,lp);
}

int main(int argc,char**argv){
  const char* shot=nullptr;
  float cam[5]={0,0,0,0,0};bool have_cam=false;float season=-1;bool touch=false;
  bool host=false;bool official=false;bool paintdemo=false;bool chatdemo=false;
  int knife_mode=0;bool bp_demo=false;int knife_idx=-1;int cook_stage=-1;
  float cook_amt=0;const char* join_ip=nullptr;float tod=-1;
  for(int i=1;i<argc;i++){
    if(!strcmp(argv[i],"--shot")&&i+1<argc)shot=argv[++i];
    if(!strcmp(argv[i],"--touch"))touch=true;
    if(!strcmp(argv[i],"--host"))host=true;
    if(!strcmp(argv[i],"--official"))official=true;
    if(!strcmp(argv[i],"--paintdemo"))paintdemo=true;
    if(!strcmp(argv[i],"--chatdemo"))chatdemo=true;
    if(!strcmp(argv[i],"--backpack"))bp_demo=true;
    if(!strcmp(argv[i],"--knifeidx")&&i+1<argc)knife_idx=atoi(argv[++i]);
    if(!strcmp(argv[i],"--skin")&&i+1<argc)engine_debug_skin(atoi(argv[++i]));
    if(!strcmp(argv[i],"--knife")&&i+1<argc)knife_mode=atoi(argv[++i]);
    if(!strcmp(argv[i],"--cook")&&i+2<argc){cook_stage=atoi(argv[++i]);cook_amt=atof(argv[++i]);}
    if(!strcmp(argv[i],"--join")&&i+1<argc)join_ip=argv[++i];
    if(!strcmp(argv[i],"--tod")&&i+1<argc)tod=atof(argv[++i]);
    if(!strcmp(argv[i],"--season")&&i+1<argc)season=atof(argv[++i]);
    if(!strcmp(argv[i],"--cam")&&i+5<argc){have_cam=true;
      for(int k=0;k<5;k++)cam[k]=atof(argv[++i]);}
  }
  HINSTANCE hinst=GetModuleHandleA(nullptr);
  WNDCLASSA wc={};
  wc.style=CS_OWNDC;wc.lpfnWndProc=WndProc;wc.hInstance=hinst;
  wc.hCursor=LoadCursorA(nullptr,IDC_ARROW);
  wc.lpszClassName="ShuttleforgeCutNaturalLife";
  if(!RegisterClassA(&wc)){fprintf(stderr,"RegisterClass failed\n");return 1;}
  RECT rc={0,0,g_W,g_H};
  AdjustWindowRect(&rc,WS_OVERLAPPEDWINDOW,FALSE);
  HWND hwnd=CreateWindowExA(0,wc.lpszClassName,
    "Shuttleforge Cut",
    WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,
    rc.right-rc.left,rc.bottom-rc.top,nullptr,nullptr,hinst,nullptr);
  if(!hwnd){fprintf(stderr,"CreateWindow failed\n");return 1;}
  HDC hdc=GetDC(hwnd);
  PIXELFORMATDESCRIPTOR pfd={};
  pfd.nSize=sizeof(pfd);pfd.nVersion=1;
  pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
  pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;
  int pf=ChoosePixelFormat(hdc,&pfd);
  if(!pf||!SetPixelFormat(hdc,pf,&pfd)){
    fprintf(stderr,"SetPixelFormat failed\n");return 1;}
  HGLRC legacy=wglCreateContext(hdc);
  if(!legacy||!wglMakeCurrent(hdc,legacy)){
    fprintf(stderr,"legacy GL context failed\n");return 1;}
  // 升级到 3.3 core（失败则退回 legacy 上下文，驱动多半仍给 3.3+ compat）
  PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB=
    (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
  HGLRC ctx=legacy;
  if(wglCreateContextAttribsARB){
    const int attrs[]={0x2091,3,0x2092,3,0x9126,0x00000001,0}; // MAJOR/MINOR/PROFILE=CORE
    HGLRC core=wglCreateContextAttribsARB(hdc,nullptr,attrs);
    if(core){
      wglMakeCurrent(hdc,core);wglDeleteContext(legacy);ctx=core;
      fprintf(stderr,"[win] GL 3.3 core context ok\n");
    }else fprintf(stderr,"[win] 3.3 core failed, using legacy context\n");
  }
  HMODULE glmod=GetModuleHandleA("opengl32.dll");
  if(!gl_load_all([](const char* n)->void*{
       void* p=(void*)wglGetProcAddress(n);
       // GL 1.1 函数 wglGetProcAddress 可能返回 NULL/哑指针，回退 opengl32.dll 导出
       if(!p||p==(void*)1||p==(void*)2||p==(void*)3||p==(void*)-1){
         HMODULE m=GetModuleHandleA("opengl32.dll");
         p=m?(void*)GetProcAddress(m,n):nullptr;
       }
       return p;})){
    fprintf(stderr,"gl load failed\n");return 1;}
  (void)glmod;
  ShowWindow(hwnd,SW_SHOW);
  engine_resize(g_W,g_H);
  engine_init();
  if(host)engine_net_host(27015);
  if(join_ip)engine_net_join(join_ip,27015);
  if(official)engine_net_join("127.0.0.1",27015);
  if(have_cam)engine_set_camera(cam[0],cam[1],cam[2],cam[3],cam[4]);
  if(season>=0)engine_set_season(season);
  if(touch)engine_set_touch_mode(true);
  if(tod>=0)engine_set_time_of_day(tod);
  if(cook_stage>=0)engine_set_cook(cook_stage,cook_amt);
  if(paintdemo)engine_paint_demo();
  if(chatdemo)engine_debug_chat();
  if(knife_mode)engine_debug_knife(knife_mode);
  if(bp_demo)engine_debug_backpack();
  if(knife_idx>=0)engine_debug_knife_idx(knife_idx);
  if(shot){
    engine_render(12.0f);glFinish();
    std::vector<unsigned char> px(g_W*g_H*3);
    glReadPixels(0,0,g_W,g_H,GL_RGB,GL_UNSIGNED_BYTE,px.data());
    FILE* f=fopen(shot,"wb");
    if(!f){fprintf(stderr,"cannot write %s\n",shot);return 1;}
    fprintf(f,"P6\n%d %d\n255\n",g_W,g_H);
    for(int y=g_H-1;y>=0;y--)fwrite(&px[y*g_W*3],1,g_W*3,f);
    fclose(f);
    fprintf(stderr,"shot saved %s gl_error=%u\n",shot,glGetError());
    return 0;
  }
  g_audio_run=true;
  std::thread ath(audio_thread);
  double last=now_s(),t0=last;
  while(g_running){
    MSG msg;
    while(PeekMessageA(&msg,nullptr,0,0,PM_REMOVE)){
      if(msg.message==WM_QUIT)g_running=false;
      TranslateMessage(&msg);DispatchMessageA(&msg);
    }
    if(!g_running)break;
    Input& in=g_in;
    in.fwd=g_keys['W'];in.back=g_keys['S'];
    in.left=g_keys['A'];in.right=g_keys['D'];
    in.run=g_keys[VK_SHIFT];in.jump=g_keys[VK_SPACE];
    in.act=g_keys['F'];in.dig=g_keys['G'];in.sit=g_keys['C'];in.lie=g_keys['X'];
    in.knife=g_keys['Q'];in.inspect=g_keys['V'];in.chat_key=g_keys['T'];
    in.cycle_knife=g_keys['Z'];in.backpack=g_keys['B'];in.talk=g_keys['Y'];
    in.skin=g_keys['N'];in.sticker=g_keys['M'];in.character=g_keys['K'];in.update_key=g_keys['U'];in.enter=g_keys[VK_RETURN];
    in.backspace=g_keys[VK_BACK];in.esc=g_keys[VK_ESCAPE];
    in.interact=g_keys['E'];in.paint=g_keys['P'];
    for(int ci=0;ci<9;ci++)if(g_keys['1'+ci]){in.paint_color=ci;in.hotbar=ci;}
    double t=now_s();float dt=(float)(t-last);last=t;
    engine_update(dt,in);
    in.mouse_dx=in.mouse_dy=0;in.swing=false;in.click=false;in.typed_len=0;
    in.hotbar=-1;in.paint_color=-1;
    if(engine_quit_requested())break;
    engine_render((float)(t-t0));
    SwapBuffers(hdc);
  }
  g_audio_run=false;
  if(ath.joinable())ath.join();
  wglMakeCurrent(nullptr,nullptr);
  wglDeleteContext(ctx);
  ReleaseDC(hwnd,hdc);
  DestroyWindow(hwnd);
  return 0;
}
