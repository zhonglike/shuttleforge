// Shuttleforge-cut-1224bC - macOS 入口（Cocoa + OpenGL 3.3 Core）
#import <Cocoa/Cocoa.h>
#include "engine.h"
#include "gl.h"
#include "audio.h"
#import <AudioToolbox/AudioToolbox.h>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cstdlib>
#include <vector>

// CoreAudio 输出：拉取引擎自然音频混音
static void audio_cb(void* ud,AudioQueueRef q,AudioQueueBufferRef buf){
  int frames=buf->mAudioDataBytesCapacity/8;
  audio_mix((float*)buf->mAudioData,frames);
  buf->mAudioDataByteSize=frames*8;
  AudioQueueEnqueueBuffer(q,buf,0,nullptr);
}
static void audio_start(){
  AudioStreamBasicDescription fmt{};
  fmt.mSampleRate=48000;fmt.mFormatID=kAudioFormatLinearPCM;
  fmt.mFormatFlags=kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked;
  fmt.mBytesPerPacket=8;fmt.mFramesPerPacket=1;fmt.mBytesPerFrame=8;
  fmt.mChannelsPerFrame=2;fmt.mBitsPerChannel=32;
  AudioQueueRef q=nullptr;
  if(AudioQueueNewOutput(&fmt,audio_cb,nullptr,nullptr,nullptr,0,&q)!=noErr)return;
  for(int i=0;i<3;i++){AudioQueueBufferRef b=nullptr;
    AudioQueueAllocateBuffer(q,4096*8,&b);audio_cb(nullptr,q,b);}
  AudioQueueStart(q,nullptr);
}
// 对讲麦克风：16k单声道，按住Y才启动采集（松开即停，不常开）
static AudioQueueRef g_mic_q=nullptr;
static void mic_cb(void* ud,AudioQueueRef q,AudioQueueBufferRef buf,
                   const AudioTimeStamp* ts,UInt32 np,
                   const AudioStreamPacketDescription* pd){
  int n=buf->mAudioDataByteSize/2;
  if(n>0)engine_voice_input((const short*)buf->mAudioData,n);
  AudioQueueEnqueueBuffer(q,buf,0,nullptr);
}
static void mic_set(bool on){
  if(on&&!g_mic_q){
    AudioStreamBasicDescription fmt{};
    fmt.mSampleRate=16000;fmt.mFormatID=kAudioFormatLinearPCM;
    fmt.mFormatFlags=kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked;
    fmt.mBytesPerPacket=2;fmt.mFramesPerPacket=1;fmt.mBytesPerFrame=2;
    fmt.mChannelsPerFrame=1;fmt.mBitsPerChannel=16;
    if(AudioQueueNewInput(&fmt,mic_cb,nullptr,nullptr,nullptr,0,&g_mic_q)!=noErr){
      g_mic_q=nullptr;return;}
    for(int i=0;i<3;i++){AudioQueueBufferRef b=nullptr;
      AudioQueueAllocateBuffer(g_mic_q,640,&b);
      AudioQueueEnqueueBuffer(g_mic_q,b,0,nullptr);}
    AudioQueueStart(g_mic_q,nullptr);
  }else if(!on&&g_mic_q){
    AudioQueueStop(g_mic_q,true);AudioQueueDispose(g_mic_q,true);
    g_mic_q=nullptr;
  }
}
static double now_s(){timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);
 return ts.tv_sec+ts.tv_nsec*1e-9;}

@interface GameView : NSOpenGLView {
 @public Input input; bool keys[256]; double last; double t0; NSTimer* timer;
}
@end
@implementation GameView
- (instancetype)initWithFrame:(NSRect)frame {
 NSOpenGLPixelFormatAttribute attrs[]={
  NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersion3_2Core,
  NSOpenGLPFAColorSize,24, NSOpenGLPFAAlphaSize,8,
  NSOpenGLPFADepthSize,24, NSOpenGLPFADoubleBuffer, 0};
 NSOpenGLPixelFormat* pf=[[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
 self=[super initWithFrame:frame pixelFormat:pf];
 if(self){memset(keys,0,sizeof(keys));last=now_s();t0=last;}
 return self;
}
- (BOOL)acceptsFirstResponder{return YES;}
- (void)prepareOpenGL{
 [super prepareOpenGL];
 [[self openGLContext] makeCurrentContext];
 if(!gl_load_all([](const char* n)->void*{
   CFBundleRef b=CFBundleGetBundleWithIdentifier(
     CFSTR("com.apple.opengl"));
   return CFBundleGetFunctionPointerForName(b,
     CFStringCreateWithCString(nullptr,n,kCFStringEncodingASCII));})){
  fprintf(stderr,"gl load failed\n");}
 NSRect r=[self bounds];
 engine_resize((int)(r.size.width*2),(int)(r.size.height*2));
 engine_init();
 { // 调试截图模式:--shot <path.ppm> [--cam x y z yaw pitch] [--tod h] [--season s]
   // [--knifeidx n] [--equipframe t] [--sheatheframe t] [--swingframe t] [--inspectframe t]
   // [--noknife] [--bloom k] [--sharp k]  离屏渲染一帧写PPM后退出,不抢键鼠不发声
   NSArray* args=[[NSProcessInfo processInfo] arguments];
   NSString* shot=nil; float bloom=0.50f,sharp=0.35f; BOOL post=NO;
   for(NSUInteger i=1;i<[args count];i++){
     NSString* a=args[i];
     auto num=[&](NSUInteger j){return j<[args count]?(float)[args[j] doubleValue]:0.0f;};
     if([a isEqualToString:@"--shot"]&&i+1<[args count])shot=args[++i];
     else if([a isEqualToString:@"--cam"]&&i+5<[args count]){
       engine_set_camera(num(i+1),num(i+2),num(i+3),num(i+4),num(i+5));i+=5;}
     else if([a isEqualToString:@"--tod"]&&i+1<[args count])engine_set_time_of_day(num(++i));
     else if([a isEqualToString:@"--season"]&&i+1<[args count])engine_set_season(num(++i));
     else if([a isEqualToString:@"--knifeidx"]&&i+1<[args count])engine_debug_knife_idx((int)num(++i));
     else if([a isEqualToString:@"--equipframe"]&&i+1<[args count])engine_debug_equip(num(++i));
     else if([a isEqualToString:@"--sheatheframe"]&&i+1<[args count])engine_debug_sheathe(num(++i));
     else if([a isEqualToString:@"--swingframe"]&&i+1<[args count])engine_debug_swing(num(++i));
     else if([a isEqualToString:@"--inspectframe"]&&i+1<[args count])engine_debug_inspect(num(++i));
     else if([a isEqualToString:@"--noknife"])engine_debug_knife_out(false);
     else if([a isEqualToString:@"--bloom"]&&i+1<[args count]){bloom=num(++i);post=YES;}
     else if([a isEqualToString:@"--sharp"]&&i+1<[args count]){sharp=num(++i);post=YES;}
   }
   if(post)engine_debug_post(bloom,sharp);
   if(shot){
     int W=(int)(r.size.width*2),H=(int)(r.size.height*2);
     for(int f=0;f<3;f++)engine_render(10.0f);
     glFinish();
     std::vector<unsigned char> px((size_t)W*H*3);
     glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,px.data());
     FILE* fo=fopen([shot UTF8String],"wb");
     if(fo){fprintf(fo,"P6\n%d %d\n255\n",W,H);
       for(int y=H-1;y>=0;y--)fwrite(px.data()+(size_t)y*W*3,1,(size_t)W*3,fo);
       fclose(fo);fprintf(stderr,"shot wrote %s %dx%d\n",[shot UTF8String],W,H);}
     else fprintf(stderr,"shot fopen failed %s\n",[shot UTF8String]);
     exit(fo?0:2);
   }
 }
 { // 自动连拍:~/Desktop/muse/shuttleforge-cut/shots103/REQUEST 存在时
   // 同机位离屏连拍掏刀/切刀/收刀/挥砍/检视+后期对照,写PPM后删REQUEST回菜单
   NSString* dir=[NSHomeDirectory() stringByAppendingPathComponent:
     @"Desktop/muse/shuttleforge-cut/shots103"];
   NSString* req=[dir stringByAppendingPathComponent:@"REQUEST"];
   if([[NSFileManager defaultManager] fileExistsAtPath:req]){
     int W=(int)(r.size.width*2),H=(int)(r.size.height*2);
     auto writeppm=[&](const char* name){
       for(int f=0;f<3;f++)engine_render(10.0f);
       glFinish();
       std::vector<unsigned char> px((size_t)W*H*3);
       glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,px.data());
       NSString* path=[dir stringByAppendingPathComponent:
         [NSString stringWithUTF8String:name]];
       FILE* fo=fopen([path UTF8String],"wb");
       if(fo){fprintf(fo,"P6\n%d %d\n255\n",W,H);
         for(int y=H-1;y>=0;y--)fwrite(px.data()+(size_t)y*W*3,1,(size_t)W*3,fo);
         fclose(fo);}
       fprintf(stderr,"autoshot %s %s\n",name,fo?"ok":"FAIL");};
     engine_set_camera(0,3,-32,180,-5);engine_set_time_of_day(10.5f);
     engine_set_season(1.0f);engine_debug_post(0.50f,0.35f);
     engine_debug_knife_out(false);            writeppm("noknife.ppm");
     engine_debug_knife_idx(0);engine_debug_equip(0.05f); writeppm("equip005.ppm");
     engine_debug_knife_idx(0);engine_debug_equip(0.22f); writeppm("equip022.ppm");
     engine_debug_knife_idx(0);                writeppm("knifeout.ppm");
     engine_debug_knife_idx(1);                writeppm("knifeidx1.ppm");
     engine_debug_knife_idx(8);engine_debug_equip(0.40f); writeppm("bflyequip.ppm");
     engine_debug_knife_idx(0);engine_debug_sheathe(0.16f);writeppm("sheathe016.ppm");
     engine_debug_knife_idx(0);engine_debug_swing(0.18f);  writeppm("swing018.ppm");
     engine_debug_knife_idx(0);engine_debug_swing(0.45f);  writeppm("swing045.ppm");
     engine_debug_knife_idx(0);engine_debug_inspect(1.6f); writeppm("inspect16.ppm");
     engine_debug_knife_idx(0);engine_debug_post(0,0);     writeppm("post_off.ppm");
     engine_debug_post(0.50f,0);               writeppm("bloom_only.ppm");
     engine_debug_post(0,0.35f);               writeppm("sharp_only.ppm");
     engine_debug_post(0.50f,0.35f);
     { // V检视真实输入模拟(所有者连按v疑似没反应):触发/连按收回/挥砍打断/Q收刀/收刀态按V
       Input in; auto frames=[&](int n){for(int i=0;i<n;i++)engine_update(1.0f/60,in);};
       engine_set_camera(0,3,-32,180,-5);engine_debug_knife_idx(0);frames(2);
       in.inspect=true;frames(2);in.inspect=false;frames(50);
       writeppm("vinspect_key.ppm"); // 按V后约0.87s:应在检视中段
       in.inspect=true;frames(2);in.inspect=false;frames(20);
       writeppm("vinspect_again.ppm"); // 连按V:跳收回段
       frames(90); // 检视结束
       in.inspect=true;frames(2);in.inspect=false;frames(30);
       in.swing=true;frames(2);in.swing=false;frames(10);
       writeppm("vswing_interrupt.ppm"); // 检视中挥砍打断
       frames(60);
       in.knife=true;frames(2);in.knife=false;frames(10);
       writeppm("qsheathe_key.ppm"); // Q收刀中
       frames(30); // 收刀完成,刀已收
       in.inspect=true;frames(2);in.inspect=false;frames(90);
       writeppm("vdraw_inspect.ppm"); // 收刀态按V:自动掏刀+排队检视,应在检视中
       char info[1024];engine_debug_info(info,sizeof(info));
       fprintf(stderr,"autoshot final %s\n",info);
       [[NSString stringWithUTF8String:info] writeToFile:
         [dir stringByAppendingPathComponent:@"INFO.txt"]
         atomically:YES encoding:NSUTF8StringEncoding error:nil];
     }
     [[NSFileManager defaultManager] removeItemAtPath:req error:nil];
     [@"done" writeToFile:[dir stringByAppendingPathComponent:@"DONE.txt"]
       atomically:YES encoding:NSUTF8StringEncoding error:nil];
     engine_debug_splash(); // 回全屏菜单停住
   }
 }
 audio_start();
 { // 联机参数：--official 官方房间 / --host 开房 / --join <IP> 手填
   NSArray* args=[[NSProcessInfo processInfo] arguments];
   BOOL joined=NO;
   for(NSUInteger i=1;i<[args count];i++){
     NSString* a=args[i];
     if([a isEqualToString:@"--host"]){engine_net_host(27015);joined=YES;}
     else if([a isEqualToString:@"--join"]&&i+1<[args count]){
       engine_net_join([args[++i] UTF8String],27015);joined=YES;}
     else if([a isEqualToString:@"--official"]){
       engine_net_join("127.0.0.1",27015);joined=YES;}
   }
   (void)joined;
 }
 timer=[NSTimer scheduledTimerWithTimeInterval:1.0/120.0 target:self
   selector:@selector(tick) userInfo:nil repeats:YES];
}
- (void)reshape{
 NSRect r=[self bounds];
 engine_resize((int)(r.size.width*2),(int)(r.size.height*2));
}
- (void)tick{
 [[self openGLContext] makeCurrentContext];
 double t=now_s();float dt=(float)(t-last);last=t;
 input.fwd=keys['w'];input.back=keys['s'];
 input.left=keys['a'];input.right=keys['d'];
 input.run=keys[0];input.crouch=keys[1];input.jump=keys[' '];input.act=keys['f'];input.dig=keys['g'];input.sit=keys['c'];input.lie=keys['x'];input.knife=keys['q'];input.inspect=keys['v'];input.chat_key=keys['t'];input.cycle_knife=keys['z'];input.backpack=keys['b'];input.talk=keys['y'];input.skin=keys['n']||keys['N'];input.sticker=keys['m']||keys['M'];input.character=keys['k']||keys['K'];input.update_key=keys['u'];input.enter=keys[13];input.backspace=keys[127];input.esc=keys[27];input.interact=keys['e']||keys['E'];input.paint=keys['p']||keys['P'];for(int ci=0;ci<9;ci++)if(keys['1'+ci]){input.paint_color=ci;input.hotbar=ci;}if(keys['0'])input.hotbar=9;
 mic_set(keys['y']);
 engine_update(dt,input);
 input.mouse_dx=input.mouse_dy=0;input.swing=false;input.swing_heavy=false;input.click=false;input.typed_len=0;
 if(engine_quit_requested())[NSApp terminate:nil];
 engine_render((float)(t-t0));
 [[self openGLContext] flushBuffer];
}
- (void)keyDown:(NSEvent*)e{
 NSString* s=[e charactersIgnoringModifiers];
 if([s length]){unichar c=[s characterAtIndex:0];
  
  if(c>=32&&c<127&&input.typed_len<15) // typed供聊天与起名,引擎按状态消费
    input.typed[input.typed_len++]=(char)c;
  if(c<256)keys[tolower(c)]=true;
  if(c==13)keys[13]=true;if(c==127)keys[127]=true;if(c==27)keys[27]=true;}
 keys[0]=([e modifierFlags]&NSEventModifierFlagShift)!=0;
  keys[1]=([e modifierFlags]&NSEventModifierFlagControl)!=0;
}
- (void)keyUp:(NSEvent*)e{
 NSString* s=[e charactersIgnoringModifiers];
 if([s length]){unichar c=[s characterAtIndex:0];
  if(c<256)keys[tolower(c)]=false;
  if(c==13)keys[13]=false;if(c==127)keys[127]=false;if(c==27)keys[27]=false;}
 keys[0]=([e modifierFlags]&NSEventModifierFlagShift)!=0;
  keys[1]=([e modifierFlags]&NSEventModifierFlagControl)!=0;
}
- (void)flagsChanged:(NSEvent*)e{
  keys[0]=([e modifierFlags]&NSEventModifierFlagShift)!=0;
  keys[1]=([e modifierFlags]&NSEventModifierFlagControl)!=0;
}
- (void)mouseDown:(NSEvent*)e{input.swing=true;input.click=true;input.mouse_down=true;
  NSPoint p=[self convertPoint:[e locationInWindow] fromView:nil];
  NSRect b=[self bounds];
  input.mx=(float)(p.x/b.size.width*2-1);input.my=(float)(p.y/b.size.height*2-1);}
- (void)rightMouseDown:(NSEvent*)e{input.swing_heavy=true;input.click=true;}
- (void)mouseUp:(NSEvent*)e{input.mouse_down=false;
  NSPoint p=[self convertPoint:[e locationInWindow] fromView:nil];
  NSRect b=[self bounds];
  input.mx=(float)(p.x/b.size.width*2-1);input.my=(float)(p.y/b.size.height*2-1);}
- (void)mouseMoved:(NSEvent*)e{
  NSPoint p=[self convertPoint:[e locationInWindow] fromView:nil];
  NSRect b=[self bounds];
  input.mx=(float)(p.x/b.size.width*2-1);input.my=(float)(p.y/b.size.height*2-1);}
- (void)mouseDragged:(NSEvent*)e{
 input.mouse_dx+=[e deltaX]*2.2f;
 input.mouse_dy+=[e deltaY]*2.2f;
 NSPoint p=[self convertPoint:[e locationInWindow] fromView:nil];
 NSRect b=[self bounds];
 input.mx=(float)(p.x/b.size.width*2-1);input.my=(float)(p.y/b.size.height*2-1);
}
@end

int main(int argc,char** argv){
 bool shot_mode=false; for(int i=1;i<argc;i++) if(!strcmp(argv[i],"--shot")) shot_mode=true;
 @autoreleasepool{
  NSString* res=[[NSBundle mainBundle] resourcePath];
  if(res&&[[NSFileManager defaultManager] fileExistsAtPath:
      [res stringByAppendingPathComponent:@"assets"]])
    [[NSFileManager defaultManager] changeCurrentDirectoryPath:res];
  if(!shot_mode)engine_start_update_check();
  NSApplication* app=[NSApplication sharedApplication];
  [app setActivationPolicy:NSApplicationActivationPolicyRegular];
  NSRect frame=NSMakeRect(0,0,1280,720);
  NSWindow* win=[[NSWindow alloc]
   initWithContentRect:frame
   styleMask:(NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|
              NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable)
   backing:NSBackingStoreBuffered defer:NO];
  [win setTitle:@"Shuttleforge Cut"];
  GameView* view=[[GameView alloc] initWithFrame:frame];
  [win setContentView:view];
  if(!shot_mode){ // 截图模式不抢前台/键鼠
    [win makeKeyAndOrderFront:nil];
    [win makeFirstResponder:view];
    [win center];
    [app activateIgnoringOtherApps:YES];
  }
  [app run];
 }
 return 0;
}
