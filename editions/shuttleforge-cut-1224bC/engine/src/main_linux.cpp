// Shuttleforge 阉割阉割版 - Linux/X11 入口（VM 验证用；Mac 入口 main_mac.mm）
#include "engine.h"
#include "gl.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
typedef struct __GLXcontextRec* GLXContext;
typedef XID GLXDrawable;
typedef struct __GLXFBConfigRec* GLXFBConfig;
extern "C" {
GLXFBConfig* glXChooseFBConfig(Display*,int,const int*,int*);
void* glXGetProcAddress(const unsigned char*);
GLXContext glXCreateNewContext(Display*,GLXFBConfig,int,GLXContext,int);
int glXMakeCurrent(Display*,GLXDrawable,GLXContext);
void glXSwapBuffers(Display*,GLXDrawable);
XVisualInfo* glXGetVisualFromFBConfig(Display*,GLXFBConfig);
}
static double now_s(){timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);
 return ts.tv_sec+ts.tv_nsec*1e-9;}
int main(int argc,char**argv){
 const char* shot=nullptr;
 float cam[5]={0,0,0,0,0};bool have_cam=false;float season=-1;bool touch=false;bool host=false;bool official=false;bool paintdemo=false;bool chatdemo=false;bool chatlong=false;int knife_mode=0;bool bp_demo=false;bool menu_demo=false;bool char_demo=false;bool load_demo=false;bool bigupd_demo=false;bool updating_demo=false;bool place_demo=false;bool skate_demo=false;bool selftest=false;int knife_idx=-1;int tool_idx=-1;float equip_frame=-1;float swing_frame=-1;float swing_heavy_frame=-1;float inspect_frame=-1;int hand_sel=-1;float sway_x=0,sway_y=0;bool have_sway=false;float bob_phase=0,bob_env=0;bool have_bob=false;int cook_stage=-1;float cook_amt=0;const char* join_ip=nullptr;const char* announce_arg=nullptr;const char* toast_arg=nullptr;const char* label_arg=nullptr;int talk_mode=0;int fish_mode=0;float sleep_t=-1;float tod=-1;float rain=-1;
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--shot")&&i+1<argc)shot=argv[++i];
  if(!strcmp(argv[i],"--touch"))touch=true;
  if(!strcmp(argv[i],"--host"))host=true;
  if(!strcmp(argv[i],"--official"))official=true;
  if(!strcmp(argv[i],"--paintdemo"))paintdemo=true;
  if(!strcmp(argv[i],"--chatdemo"))chatdemo=true;
  if(!strcmp(argv[i],"--chatlong"))chatlong=true;
  if(!strcmp(argv[i],"--backpack"))bp_demo=true;
  if(!strcmp(argv[i],"--escmenu"))menu_demo=true;
  if(!strcmp(argv[i],"--charselect"))char_demo=true;
  if(!strcmp(argv[i],"--loading"))load_demo=true;
  if(!strcmp(argv[i],"--bigupdate"))bigupd_demo=true;
  if(!strcmp(argv[i],"--updating"))updating_demo=true;
  if(!strcmp(argv[i],"--placedemo"))place_demo=true;
  if(!strcmp(argv[i],"--skatedemo"))skate_demo=true;
  if(!strcmp(argv[i],"--announce")&&i+1<argc)announce_arg=argv[++i];
  if(!strcmp(argv[i],"--toast")&&i+1<argc)toast_arg=argv[++i];
  if(!strcmp(argv[i],"--label")&&i+1<argc)label_arg=argv[++i];
  if(!strcmp(argv[i],"--talk")&&i+1<argc)talk_mode=atoi(argv[++i]);
  if(!strcmp(argv[i],"--fish")&&i+1<argc)fish_mode=atoi(argv[++i]);
  if(!strcmp(argv[i],"--sleep")&&i+1<argc)sleep_t=atof(argv[++i]);
  if(!strcmp(argv[i],"--selftest"))selftest=true;
  if(!strcmp(argv[i],"--knifeidx")&&i+1<argc)knife_idx=atoi(argv[++i]);
  if(!strcmp(argv[i],"--toolidx")&&i+1<argc)tool_idx=atoi(argv[++i]);
  if(!strcmp(argv[i],"--swingframe")&&i+1<argc)swing_frame=atof(argv[++i]);
  if(!strcmp(argv[i],"--swingheavy")&&i+1<argc)swing_heavy_frame=atof(argv[++i]);
  if(!strcmp(argv[i],"--inspectframe")&&i+1<argc)inspect_frame=atof(argv[++i]);
  if(!strcmp(argv[i],"--equipframe")&&i+1<argc)equip_frame=atof(argv[++i]);
  if(!strcmp(argv[i],"--hand")&&i+1<argc)hand_sel=atoi(argv[++i]);
  if(!strcmp(argv[i],"--sway")&&i+2<argc){have_sway=true;sway_x=atof(argv[++i]);sway_y=atof(argv[++i]);}
  if(!strcmp(argv[i],"--bobphase")&&i+2<argc){have_bob=true;bob_phase=atof(argv[++i]);bob_env=atof(argv[++i]);}
    if(!strcmp(argv[i],"--skin")&&i+1<argc)engine_debug_skin(atoi(argv[++i]));
    if(!strcmp(argv[i],"--sticker")&&i+1<argc)engine_debug_sticker(atoi(argv[++i]));
  if(!strcmp(argv[i],"--knife")&&i+1<argc)knife_mode=atoi(argv[++i]);
  if(!strcmp(argv[i],"--cook")&&i+2<argc){cook_stage=atoi(argv[++i]);cook_amt=atof(argv[++i]);}
  if(!strcmp(argv[i],"--join")&&i+1<argc)join_ip=argv[++i];
  if(!strcmp(argv[i],"--tod")&&i+1<argc)tod=atof(argv[++i]);
  if(!strcmp(argv[i],"--rain")&&i+1<argc)rain=atof(argv[++i]);
  if(!strcmp(argv[i],"--season")&&i+1<argc)season=atof(argv[++i]);
  if(!strcmp(argv[i],"--cam")&&i+5<argc){have_cam=true;
   for(int k=0;k<5;k++)cam[k]=atof(argv[++i]);}
 }
 Display* dpy=XOpenDisplay(nullptr);
 if(!dpy){fprintf(stderr,"no display\n");return 1;}
 int attrs[]={0x8010,0x0001,0x8011,0x0001,8,8,9,8,10,8,11,8,12,24,
  5,1,0x22,0x8002,0}; // GLX window/rgba/RGBA8/depth24/double/truecolor
 int ncfg=0;GLXFBConfig* cfg=glXChooseFBConfig(dpy,DefaultScreen(dpy),attrs,&ncfg);
 if(!cfg||!ncfg){fprintf(stderr,"no fbconfig\n");return 1;}
 XVisualInfo* vi=glXGetVisualFromFBConfig(dpy,cfg[0]);
 Colormap cmap=XCreateColormap(dpy,RootWindow(dpy,vi->screen),vi->visual,AllocNone);
 XSetWindowAttributes swa{};swa.colormap=cmap;
 swa.event_mask=ExposureMask|KeyPressMask|KeyReleaseMask|ButtonPressMask|
  ButtonReleaseMask|PointerMotionMask|StructureNotifyMask;
 int W=1280,H=720;
 Window win=XCreateWindow(dpy,RootWindow(dpy,vi->screen),0,0,W,H,0,vi->depth,
  InputOutput,vi->visual,CWColormap|CWEventMask,&swa);
 XStoreName(dpy,win,"Shuttleforge Cut");
 XMapWindow(dpy,win);
 typedef GLXContext (*CreateCtx)(Display*,GLXFBConfig,GLXContext,int,const int*);
 CreateCtx create=(CreateCtx)glXGetProcAddress(
  (const unsigned char*)"glXCreateContextAttribsARB");
 GLXContext ctx=nullptr;
 if(create){int cattrs[]={0x2091,3,0x2092,3,0x9126,0x00000001,0};
  ctx=create(dpy,cfg[0],nullptr,True,cattrs);}
 if(!ctx)ctx=glXCreateNewContext(dpy,cfg[0],0x8014,nullptr,True);
 glXMakeCurrent(dpy,win,ctx);
 if(!gl_load_all([](const char* n)->void*{
   return (void*)glXGetProcAddress((const unsigned char*)n);})){
  fprintf(stderr,"gl load failed\n");return 1;}
 if(selftest&&!getenv("SHUTTLEFORGE_CUT_SAVE")){setenv("SHUTTLEFORGE_CUT_SAVE","/tmp/shuttleforge-cut-selftest-save.txt",1);unlink("/tmp/shuttleforge-cut-selftest-save.txt");}
 engine_resize(W,H);
 engine_init();
 if(host)engine_net_host(27015);
 if(join_ip)engine_net_join(join_ip,27015);
 if(official)engine_net_join("127.0.0.1",27015); // 官方房间(所有者Ubuntu服务器)
 if(have_cam)engine_set_camera(cam[0],cam[1],cam[2],cam[3],cam[4]);
 if(season>=0)engine_set_season(season);
 if(touch)engine_set_touch_mode(true);
 if(tod>=0)engine_set_time_of_day(tod);
 if(rain>=0)engine_debug_rain(rain);
 if(cook_stage>=0)engine_set_cook(cook_stage,cook_amt);
 if(paintdemo)engine_paint_demo();
 if(chatdemo)engine_debug_chat();
 if(chatlong)engine_debug_chat_long();
 if(toast_arg)engine_debug_toast(toast_arg);
 if(label_arg)engine_debug_label(label_arg);
 if(talk_mode)engine_debug_talk(talk_mode);
 if(sleep_t>=0)engine_debug_sleep(sleep_t);
 if(knife_mode)engine_debug_knife(knife_mode);
 if(bp_demo)engine_debug_backpack();
 if(menu_demo)engine_debug_menu();
 if(char_demo)engine_debug_character_select();
 if(load_demo)engine_debug_loading();
 if(bigupd_demo)engine_debug_big_update();
 if(updating_demo)engine_debug_updating();
 if(place_demo)engine_debug_place_demo();
 if(skate_demo)engine_debug_skate_demo();
 if(announce_arg){engine_set_update_info("",announce_arg);engine_debug_splash_ready();} // 截图验证公告卡(不联网)
 if(knife_idx>=0)engine_debug_knife_idx(knife_idx);
 if(tool_idx>=0)engine_debug_tool_idx(tool_idx);
 if(fish_mode)engine_debug_fishing(fish_mode);
 if(swing_frame>=0)engine_debug_swing(swing_frame);
 if(swing_heavy_frame>=0)engine_debug_swing_heavy(swing_heavy_frame);
 if(inspect_frame>=0)engine_debug_inspect(inspect_frame);
 if(hand_sel>=0)engine_debug_hand(hand_sel);
 if(have_sway)engine_debug_sway(sway_x,sway_y);
 if(have_bob)engine_debug_bob(bob_phase,bob_env);
 if(equip_frame>=0)engine_debug_equip(equip_frame);
 if(selftest){
  char info[1024];int pass=0,fail=0;
  auto check=[&](const char* name,bool ok){
    printf("[selftest] %s %s\n",ok?"PASS":"FAIL",name);fflush(stdout);
    ok?pass++:fail++;};
  auto frames=[&](Input& in,int n){for(int i=0;i<n;i++)engine_update(1.0f/60,in);};
  Input in;
  engine_debug_info(info,sizeof(info));printf("[selftest] start %s\n",info);
  engine_debug_splash_ready();frames(in,90); // 启动页门禁:更新就绪+>1s且松开后点击才进入(自测不联网)
  in.click=true;frames(in,1);in.click=false;frames(in,5); // 点击进入->选择角色页
  engine_debug_info(info,sizeof(info));
  check("splash click to character select",strstr(info,"state=3"));
  check("menu bg texture loaded",strstr(info,"menubg=1"));
  in.mx=0.32f;in.my=0.16f;in.click=true;frames(in,1);in.click=false;frames(in,3);
  engine_debug_info(info,sizeof(info));
  check("click male card selects",strstr(info,"player=1"));
  in.mx=-0.32f;in.my=0.16f;in.click=true;frames(in,1);in.click=false;frames(in,3);
  engine_debug_info(info,sizeof(info));
  check("click female card selects",strstr(info,"player=0"));
  in.hotbar=1;frames(in,1);in.hotbar=-1; // 按2选男生
  in.typed[0]='L';in.typed[1]='i';in.typed[2]='n';in.typed_len=3;frames(in,1);in.typed_len=0;
  in.enter=true;frames(in,1);in.enter=false;frames(in,180); // 确认->加载世界进度条6阶段
  engine_debug_info(info,sizeof(info));printf("[selftest] enter %s\n",info);
  check("character+name then enter game, hand+knife visible",strstr(info,"state=1")&&strstr(info,"player=1")&&strstr(info,"pname=Lin")&&strstr(info,"knife_out=1"));
  engine_debug_reload_save();engine_debug_info(info,sizeof(info));
  check("save reload restores player+name",strstr(info,"player=1")&&strstr(info,"pname=Lin"));
  in.backpack=true;frames(in,1);in.backpack=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("backpack open",strstr(info,"bp=1"));
  check("backpack counts start zero, no fake stock",strstr(info,"inv=0,0,0,0,0,0"));
  // click axe item (index9: col3,row1) then slot0
  in.mx=-0.72f+3*0.24f+0.1f;in.my=0.48f-0.17f-0.02f;in.click=true;frames(in,1);
  in.click=false;frames(in,2);
  in.mx=-0.63f+0.05f;in.my=-0.90f;in.click=true;frames(in,1);
  in.click=false;frames(in,2);
  engine_debug_info(info,sizeof(info));printf("[selftest] drag %s\n",info);
  check("drag axe to slot1",strstr(info,"hotbar0=9"));
  in.backpack=true;frames(in,1);in.backpack=false;frames(in,2);
  in.hotbar=0;frames(in,1);in.hotbar=-1;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("number1 equip axe",strstr(info,"equip=9")&&strstr(info,"knife_out=0"));
  engine_set_camera(60.0f,3.0f,-52.0f,0,-4.0f);frames(in,40); // 等equip落定,远离演示树
  in.swing=true;frames(in,1);in.swing=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  { float sw=-9;sscanf(strstr(info,"swing="),"swing=%f",&sw);
    check("axe left-click swings",sw>=0&&strstr(info,"equip=9")); }
  frames(in,40);
  // put kitchen knife back via backpack
  in.backpack=true;frames(in,1);in.backpack=false;frames(in,2);
  in.mx=-0.72f+0.1f;in.my=0.46f;in.click=true;frames(in,1);in.click=false;frames(in,2);
  in.mx=-0.58f;in.my=-0.90f;in.click=true;frames(in,1);in.click=false;frames(in,2);
  in.backpack=true;frames(in,1);in.backpack=false;frames(in,2);
  in.hotbar=0;frames(in,1);in.hotbar=-1;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("knife back equip",strstr(info,"equip=0")&&strstr(info,"knife_out=1"));
  // knife chop demo tree at (-3.5,-33): stand south facing -z (yaw=pi)
  engine_set_camera(-3.5f,3.0f,-29.8f,180.0f,-4.0f);frames(in,90);
  int hits=0;bool felled=false;
  for(int i=0;i<12;i++){
    in.swing=true;frames(in,1);in.swing=false;frames(in,30);hits++;
    engine_debug_info(info,sizeof(info));
    if(strstr(info,"tree_state=1")||strstr(info,"tree_state=2")){felled=true;break;}
  }
  printf("[selftest] knife chop hits=%d %s\n",hits,info);
  check("knife fells tree in 8 hits",felled&&hits==8);
  // tent sleep
  engine_set_camera(-6.2f,3.0f,-31.4f,180.0f,-4.0f);frames(in,10);
  engine_debug_info(info,sizeof(info));
  float season0=0,camx0=0,camy0=0,camz0=0;
  sscanf(strstr(info,"season="),"season=%f",&season0);
  int day0=0;sscanf(strstr(info,"day="),"day=%d",&day0);
  sscanf(strstr(info,"cam="),"cam=%f,%f,%f",&camx0,&camy0,&camz0);
  in.interact=true;frames(in,1);in.interact=false;
  in.fwd=true;frames(in,60);in.fwd=false; // 黑屏期间按W不许移动
  engine_debug_info(info,sizeof(info));
  float camx1=0,camy1=0,camz1=0;
  sscanf(strstr(info,"cam="),"cam=%f,%f,%f",&camx1,&camy1,&camz1);
  check("sleep locks movement",camx1==camx0&&camz1==camz0);
  frames(in,120); // 黑屏睡觉共2.4s:跳到下一个清晨,不进帐篷躺穿模
  engine_debug_info(info,sizeof(info));printf("[selftest] tent %s\n",info);
  check("tent sleep to morning",strstr(info,"tod=6.50"));
  check("sleep ends not in tent",strstr(info,"in_tent=0"));
  float season1=0;sscanf(strstr(info,"season="),"season=%f",&season1);
  float sadv=season1-season0;if(sadv<0)sadv+=4.0f; // 季节环绕
  printf("[selftest] sleep season %.4f -> %.4f (adv %.4f)\n",season0,season1,sadv);
  check("sleep advances season/day",sadv>0.0f&&sadv<=1.0f/15.0f+0.001f);
  int day1=0;sscanf(strstr(info,"day="),"day=%d",&day1);
  printf("[selftest] sleep day %d -> %d\n",day0,day1);
  check("sleep crosses midnight day+1",day0>=1&&day1==day0+1);
  // crouch
  engine_set_camera(0,3.0f,-52.0f,0,-4.0f);frames(in,240); // 等躺姿 blend 衰减完再测眼高
  float y0=0;{char* p=strstr(info,"cam=");}
  engine_debug_info(info,sizeof(info));
  float cx,cy,cz;sscanf(strstr(info,"cam="),"cam=%f,%f,%f",&cx,&cy,&cz);y0=cy;
  in.crouch=true;frames(in,40);
  engine_debug_info(info,sizeof(info));
  sscanf(strstr(info,"cam="),"cam=%f,%f,%f",&cx,&cy,&cz);
  printf("[selftest] crouch y %.2f -> %.2f\n",y0,cy);
  check("ctrl crouch lowers eye",cy<y0-0.4f&&cy>y0-0.85f); // 下限防 blend 无界增长穿地
  in.crouch=false;
  in.sticker=true;frames(in,1);in.sticker=false;frames(in,2);
  in.sticker=true;frames(in,1);in.sticker=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  { // 贴纸是单独DLC包(所有者定版不预装):装了包M循环到Heart,没装保持0
   FILE* pf=fopen("dlc/stickers.pack","rb");
   if(!pf)pf=fopen("assets/dlc/stickers.pack","rb");
   if(pf){fclose(pf);check("M cycles sticker to Heart (DLC installed)",strstr(info,"sticker=2"));}
   else check("M sticker gated without DLC pack",strstr(info,"sticker=0")); }
  in.skin=true;frames(in,1);in.skin=false;frames(in,2);
  in.skin=true;frames(in,1);in.skin=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  { // 刀皮同为单独DLC包:装了包N循环到Sapphire,没装保持0
   FILE* pf=fopen("dlc/skins.pack","rb");
   if(!pf)pf=fopen("assets/dlc/skins.pack","rb");
   if(pf){fclose(pf);check("N cycles skin to Sapphire (DLC installed)",strstr(info,"skin=2"));}
   else check("N skin gated without DLC pack",strstr(info,"skin=0")); }
  in.character=true;frames(in,1);in.character=false;frames(in,2);
  in.character=true;frames(in,1);in.character=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  { // 角色皮同为单独DLC包:装了包K循环槽位,没装保持0(本体无内容)
   FILE* pf=fopen("dlc/character.pack","rb");
   if(!pf)pf=fopen("assets/dlc/character.pack","rb");
   if(pf){fclose(pf);check("K cycles character slot (DLC installed)",strstr(info,"char=2"));}
   else check("K character gated without DLC pack",strstr(info,"char=0")); }
  engine_debug_skin(99);engine_debug_sticker(99); // 调试入口不许绕过DLC门禁,下标钳制防越界
  engine_debug_info(info,sizeof(info));
  { FILE* pf=fopen("dlc/skins.pack","rb"); if(!pf)pf=fopen("assets/dlc/skins.pack","rb");
    if(pf){fclose(pf);check("debug skin clamped (DLC installed)",strstr(info,"skin=1"));}
    else check("debug skin gated without DLC pack",strstr(info,"skin=0")); }
  // butterfly slot: equip animation runs (grips unfold), real 3-part model loaded
  in.hotbar=8;frames(in,1);in.hotbar=-1;frames(in,2);
  engine_debug_info(info,sizeof(info));printf("[selftest] bfly equip %s\n",info);
  { float et=-9,bf=9;sscanf(strstr(info,"equip_t="),"equip_t=%f",&et);
    sscanf(strstr(info,"bfly="),"bfly=%f",&bf);
    check("butterfly switch starts equip anim, grips still folded",
      strstr(info,"equip=8")&&strstr(info,"knife=8")&&et>=0&&bf<0.5f); }
  frames(in,70); // 0.85s equip 落定
  engine_debug_info(info,sizeof(info));printf("[selftest] bfly settled %s\n",info);
  { FILE* pf=fopen("assets/models/butterfly_blade.cfm","rb");
    if(!pf)pf=fopen("../assets/models/butterfly_blade.cfm","rb");
    float bf=0;sscanf(strstr(info,"bfly="),"bfly=%f",&bf);
    if(pf){fclose(pf);check("butterfly equip settled, grips open, real model",
      strstr(info,"bfly_model=1")&&strstr(info,"equip_t=-1.00")&&bf>0.99f);}
    else check("butterfly equip settled, model honestly pending",
      strstr(info,"bfly_model=0")&&strstr(info,"equip_t=-1.00")); }
  // Q sheathe: knife lowers first (still out), then gone; Q again draws with equip anim
  in.knife=true;frames(in,1);in.knife=false;frames(in,3);
  engine_debug_info(info,sizeof(info));
  { float sh=-9;sscanf(strstr(info,"sheathe="),"sheathe=%f",&sh);
    check("Q sheathe animates before hiding",sh>=0&&strstr(info,"knife_out=1")); }
  frames(in,30);
  engine_debug_info(info,sizeof(info));
  check("Q sheathe completes hidden",strstr(info,"knife_out=0"));
  in.knife=true;frames(in,1);in.knife=false;frames(in,3);
  engine_debug_info(info,sizeof(info));
  { float et=-9;sscanf(strstr(info,"equip_t="),"equip_t=%f",&et);
    check("Q draw starts equip anim",et>=0&&strstr(info,"knife_out=1")); }
  frames(in,70);
  // rain: forced amount sticks (weather cycle must not override), then clears
  engine_debug_rain(0.9f);frames(in,30);
  engine_debug_info(info,sizeof(info));
  check("rain forced 0.90",strstr(info,"rain=0.90"));
  engine_debug_rain(0.0f);frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("rain cleared",strstr(info,"rain=0.00"));
  // 地面/刀解耦(12:34所有者:地面跟随刀):行走起伏只在viewmodel,
  // 世界相机眼高恒=物理眼高(eyelag恒0),地面不随刀晃;停步刀起伏衰减
  in.fwd=true;frames(in,90);in.fwd=false;
  engine_debug_info(info,sizeof(info));
  { float bob=0,lag=9;sscanf(strstr(info,"bob="),"bob=%f",&bob);
    sscanf(strstr(info,"eyelag="),"eyelag=%f",&lag);
    printf("[selftest] walk %s\n",info);
    check("knife bob while walking, camera eye lag zero",bob>0.3f&&lag>-0.001f&&lag<0.001f); }
  frames(in,60);
  engine_debug_info(info,sizeof(info));
  { float bob=9;sscanf(strstr(info,"bob="),"bob=%f",&bob);
    check("knife bob decays on stop",bob<0.1f); }
  in.mouse_dx=40;frames(in,8);in.mouse_dx=0;frames(in,2);
  engine_debug_info(info,sizeof(info));
  { float sx=0,sy=0;sscanf(strstr(info,"sway="),"sway=%f,%f",&sx,&sy);
    printf("[selftest] turn %s\n",info);
    check("knife sway lags on turn",sx<-0.005f); }
  frames(in,90);
  engine_debug_info(info,sizeof(info));
  { float sx=9,sy=9;sscanf(strstr(info,"sway="),"sway=%f,%f",&sx,&sy);
    check("knife sway settles after turn",(sx<0?-sx:sx)<0.005f&&(sy<0?-sy:sy)<0.005f); }
  // 收刀动作:劈后0.5s仍在收刀(不弹回),收刀后段连点缓冲接下一刀,最后落定结束
  in.swing=true;frames(in,1);in.swing=false;frames(in,29); // t=0.50s 收刀中
  engine_debug_info(info,sizeof(info));
  { float sw=-9;sscanf(strstr(info,"swing="),"swing=%f",&sw);
    check("swing recovery still playing at 0.5s",sw>0.4f); }
  in.swing=true;frames(in,1);in.swing=false;frames(in,20); // 缓冲:第一刀收完接第二刀
  engine_debug_info(info,sizeof(info));
  { float sw=-9;sscanf(strstr(info,"swing="),"swing=%f",&sw);
    check("swing input buffer chains next swing",sw>=0&&sw<0.45f); }
  frames(in,60);
  engine_debug_info(info,sizeof(info));
  { float sw=9;sscanf(strstr(info,"swing="),"swing=%f",&sw);
    check("swing settles after recovery",sw<0); }
  // 碰撞审计实测:直走撞南瓜/木段必须被挡住(旧版穿模)
  engine_set_camera(3.2f,1.75f,-37.4f,180.0f,-4.0f);
  in.fwd=true;frames(in,70);in.fwd=false;
  engine_debug_info(info,sizeof(info));
  { float cx=0,cy=0,cz=0;sscanf(strstr(info,"cam="),"cam=%f,%f,%f",&cx,&cy,&cz);
    check("pumpkin is solid (walk-into blocked)",cz>-39.05f&&cz<-38.2f); }
  engine_set_camera(2.6f,1.75f,-32.6f,180.0f,-4.0f);
  in.fwd=true;frames(in,24);in.fwd=false; // 接触后只滑绕不穿心
  engine_debug_info(info,sizeof(info));
  { float cx=0,cy=0,cz=0;sscanf(strstr(info,"cam="),"cam=%f,%f,%f",&cx,&cy,&cz);
    printf("[selftest] logwalk cam=%.2f,%.2f,%.2f\n",cx,cy,cz);check("log is solid (walk-into blocked)",(cx-2.6f)*(cx-2.6f)+(cz+34.6f)*(cz+34.6f)>0.36f&&cz<-33.5f); }
  // 检视打断:检视中挥砍干净取消检视;再按V跳收回段
  in.inspect=true;frames(in,1);in.inspect=false;frames(in,20);
  engine_debug_info(info,sizeof(info));
  { float ip=-9;sscanf(strstr(info,"insp="),"insp=%f",&ip);
    check("inspect running",ip>0.2f); }
  in.swing=true;frames(in,1);in.swing=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  { float ip=9,sw=-9;sscanf(strstr(info,"insp="),"insp=%f",&ip);
    sscanf(strstr(info,"swing="),"swing=%f",&sw);
    check("swing interrupts inspect cleanly",ip<0&&sw>=0); }
  frames(in,60);
  // 真实库存:木箱采集+1苹果/藤条/铁,落盘后清内存读档仍在
  engine_set_camera(-4.6f,2.0f,-36.9f,0,-4.0f);frames(in,3);
  engine_debug_info(info,sizeof(info));
  check("interact label chinese at crate",strstr(info,"label=[E] 开木箱"));
  in.interact=true;frames(in,1);in.interact=false;frames(in,2);
  engine_debug_info(info,sizeof(info));printf("[selftest] crate %s\n",info);
  check("crate pickup adds apple/wicker/iron",strstr(info,"inv=1,0,1,1,0,0"));
  engine_debug_reload_save();engine_debug_info(info,sizeof(info));
  check("inventory persists through save reload",strstr(info,"inv=1,0,1,1,0,0"));
  // toast中文化:N刀皮肤(装没装包都是中文)/0空手
  in.skin=true;frames(in,1);in.skin=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("skin toast chinese",strstr(info,"toast=刀皮肤"));
  in.hotbar=9;frames(in,1);in.hotbar=-1;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("empty hand toast chinese",strstr(info,"toast=空手"));
  // esc menu
  in.esc=true;frames(in,1);in.esc=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("esc menu",strstr(info,"menu=1"));
  in.backpack=true;frames(in,1);in.backpack=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("B does not open backpack inside esc menu",strstr(info,"menu=1")&&strstr(info,"bp=0"));
  in.esc=true;frames(in,1);in.esc=false;frames(in,2);
  engine_debug_info(info,sizeof(info));
  check("esc closes menu",strstr(info,"menu=0"));
  { // 放置系统:10件非刀工具逐件实测能放(旧版只有帐篷/床,其余点了没反应)
    static const float roadz[10]={-85.62f,-83.43f,-81.56f,-80.06f,-78.93f,-78.18f,-77.80f,-77.77f,-78.07f,-78.65f}; // 公路边树木禁区,落点不被随机树挡
    engine_set_camera(30.0f,3.0f,roadz[0],0,-4.0f);frames(in,5);
    int placed0=0;sscanf(strstr(info,"placed="),"placed=%d",&placed0);
    bool all_ok=true;
    for(int it=9;it<=18;it++){
      engine_set_camera(30.0f+(it-9)*6.0f,3.0f,roadz[it-9],0,-4.0f);frames(in,3);
      engine_debug_tool_idx(it);
      if(it<=11){in.click=true;in.swing_heavy=true;}else{in.click=true;in.swing=true;}
      frames(in,1);in.click=false;in.swing=false;in.swing_heavy=false;frames(in,2);
      engine_debug_info(info,sizeof(info));
      int pn=0;sscanf(strstr(info,"placed="),"placed=%d",&pn);
      if(pn!=placed0+(it-8)){all_ok=false;printf("[selftest] place item %d placed=%d expect %d toast in %s\n",it,pn,placed0+(it-8),info);}
    }
    check("all 10 tools placeable (axe..bed)",all_ok);
    // 水里拒绝:站河边朝河心放滑板应被拒且有原因
    engine_set_camera(0,2.0f,-8.0f,0,-4.0f);frames(in,3);
    engine_debug_tool_idx(14);in.click=true;in.swing=true;frames(in,1);
    in.click=false;in.swing=false;frames(in,2);
    engine_debug_info(info,sizeof(info));
    {int pn=0;sscanf(strstr(info,"placed="),"placed=%d",&pn);
     check("placement rejected in river with reason",pn==placed0+10&&strstr(info,"toast=")&&!strstr(info,"toast=放好"));}
    // 滑板:走近放下的滑板按E上板,W蹬加速,S刹车,E下板落地
    engine_set_camera(60.0f,3.0f,-77.3f,0,-4.0f);frames(in,3); // 滑板在(60,-76.28)附近
    in.interact=true;frames(in,1);in.interact=false;frames(in,2);
    engine_debug_info(info,sizeof(info));
    check("E mounts placed skateboard",strstr(info,"skate=1"));
    in.fwd=true;frames(in,90);in.fwd=false;
    engine_debug_info(info,sizeof(info));
    {float spd=0;sscanf(strstr(info,"skate="),"skate=%*d,%f",&spd);
     printf("[selftest] skate speed %.2f %s\n",spd,info);
     check("skate push accelerates",spd>2.0f);}
    in.back=true;frames(in,90);in.back=false;
    engine_debug_info(info,sizeof(info));
    {float spd=9;sscanf(strstr(info,"skate="),"skate=%*d,%f",&spd);
     check("skate brake stops",spd<0.6f);}
    in.left=true;in.fwd=true;frames(in,60);in.left=false;in.fwd=false;
    engine_debug_info(info,sizeof(info));
    check("skate turn+push still riding",strstr(info,"skate=1"));
    int pb=0;sscanf(strstr(info,"placed="),"placed=%d",&pb);
    in.interact=true;frames(in,1);in.interact=false;frames(in,2);
    engine_debug_info(info,sizeof(info));
    {int pa=0;sscanf(strstr(info,"placed="),"placed=%d",&pa);
     check("E dismounts, board placed at feet",strstr(info,"skate=0")&&pa==pb+1);}
    // 收回:走近放下的水瓶(17在x=78,z=-75.87)按E收回
    engine_set_camera(78.0f,3.0f,-77.2f,0,-4.0f);frames(in,3);
    int pr0=0;engine_debug_info(info,sizeof(info));sscanf(strstr(info,"placed="),"placed=%d",&pr0);
    in.interact=true;frames(in,1);in.interact=false;frames(in,2);
    engine_debug_info(info,sizeof(info));
    {int pr1=0;sscanf(strstr(info,"placed="),"placed=%d",&pr1);
     check("E retrieves placed bottle",pr1==pr0-1);}
    // 放置物进存档:清内存读档后数量一致
    int ps0=0;sscanf(strstr(info,"placed="),"placed=%d",&ps0);
    engine_debug_reload_save();engine_debug_info(info,sizeof(info));
    {int ps1=0;sscanf(strstr(info,"placed="),"placed=%d",&ps1);
     check("placed items persist in save v2",ps1==ps0&&ps0>0);}
  }
  { // 背包双击直接装备
    in.backpack=true;frames(in,1);in.backpack=false;frames(in,2);
    in.mx=-0.72f+3*0.24f+0.1f;in.my=0.48f-0.17f-0.02f; // 斧头格
    in.click=true;frames(in,1);in.click=false;frames(in,2);
    in.click=true;frames(in,1);in.click=false;frames(in,2);
    engine_debug_info(info,sizeof(info));
    check("backpack double-click equips and closes",strstr(info,"equip=9")&&strstr(info,"bp=0"));
  }
  { // 游泳:传送河心应进入游泳态
    engine_set_camera(0,0.4f,0,0,-4.0f);frames(in,30);
    engine_debug_info(info,sizeof(info));
    check("river center swimming",strstr(info,"swim=1"));
    engine_set_camera(0,3.0f,-52.0f,0,-4.0f);frames(in,10);
  }
  { // ESC重置存档:U一次只确认不重置,U第二次重置(第1天/空库存/无放置)
    in.esc=true;frames(in,1);in.esc=false;frames(in,2);
    in.update_key=true;frames(in,1);in.update_key=false;frames(in,2);
    engine_debug_info(info,sizeof(info));
    {int pn=0;sscanf(strstr(info,"placed="),"placed=%d",&pn);
     check("reset first U only arms confirm",strstr(info,"menu=1")&&pn>0);}
    in.update_key=true;frames(in,1);in.update_key=false;frames(in,2);
    engine_debug_info(info,sizeof(info));
    printf("[selftest] after reset %s\n",info);
    check("reset second U clears progress",strstr(info,"menu=0")&&strstr(info,"day=1")&&
      strstr(info,"inv=0,0,0,0,0,0")&&strstr(info,"placed=0"));
  }
  { // 旧版v1存档:自动备份并新开,旧库存不污染
    const char* sp=getenv("SHUTTLEFORGE_CUT_SAVE");
    FILE* f=fopen(sp,"wb");
    fprintf(f,"shuttleforge-cut-save=1\nplayer=1\nname=Old\nday=9\ninv=5,5,5,5,5,5\n");fclose(f);
    engine_debug_reload_save();engine_debug_info(info,sizeof(info));
    check("old v1 save backed up and restarted clean",
      strstr(info,"day=1")&&strstr(info,"inv=0,0,0,0,0,0"));
    char bak[512];snprintf(bak,sizeof(bak),"ls %s.bak-oldver-* >/dev/null 2>&1",sp);
    check("old save backup file exists",system(bak)==0);
  }
  // 公告前缀:服务器带 Announcement:/公告： 或不带,卡上都只显示正文
  engine_set_update_info("","Announcement: 欢迎来到山谷");
  engine_debug_info(info,sizeof(info));
  check("announce strips Announcement prefix",
        strstr(info,"ann=欢迎来到山谷")&&!strstr(info,"Announcement"));
  engine_set_update_info("","公告：慢慢待着");
  engine_debug_info(info,sizeof(info));
  check("announce strips chinese prefix",strstr(info,"ann=慢慢待着"));
  engine_set_update_info("","  砍树钓鱼  ");
  engine_debug_info(info,sizeof(info));
  check("announce plain text kept trimmed",strstr(info,"ann=砍树钓鱼"));
  { // 公告折行:标点后断行不拆词、开括号不落行尾、显式换行照排
    char wrap[1024];
    engine_set_update_info("","欢迎来到山谷。砍树、钓鱼、做饭、画画，什么都不做，就慢慢待着吧。");
    engine_debug_announce_wrap(wrap,sizeof(wrap));
    printf("[selftest] annwrap=%s\n",wrap);
    check("announce wrap breaks after punctuation not mid-word",
          strstr(wrap,"什么都不做，/就慢慢待着吧。")&&!strstr(wrap,"待/着"));
    engine_set_update_info("","欢迎来到山谷慢慢（待着钓鱼做饭画画");
    engine_debug_announce_wrap(wrap,sizeof(wrap));
    printf("[selftest] annwrap=%s\n",wrap);
    check("announce wrap opening bracket not at line end",
          strstr(wrap,"欢迎来到山谷慢慢/（待着"));
    engine_set_update_info("","欢迎来到山谷\n慢慢待着");
    engine_debug_announce_wrap(wrap,sizeof(wrap));
    check("announce wrap honours explicit newline",
          strstr(wrap,"欢迎来到山谷/慢慢待着"));
    engine_set_update_info("","欢迎来到山谷。砍树、钓鱼、做饭、画画，什么都不做，就慢慢待着。河边有鱼，林子里有鹿，晚上看星星。");
    engine_debug_announce_wrap(wrap,sizeof(wrap));
    printf("[selftest] annwrap=%s\n",wrap);
    {int slashes=0;for(char* q=wrap;*q;q++)if(*q=='/')slashes++;
     check("announce wrap truncates with ellipsis at 4 lines",
           slashes==3&&strstr(wrap,"…")&&!strstr(wrap,"星星"));}
  }
  { // 聊天长行折行+输入框尾随:长行不再画出屏幕外,截断处有…
    engine_debug_chat_long();
    char cw[2048];engine_debug_chat_wrap(cw,sizeof(cw));
    printf("[selftest] chatwrap=%s\n",cw);
    check("chat long line wraps inside screen",
          strstr(cw,"bring the tent")&&strstr(cw,"/")&&strstr(cw,"|"));
    const char* inp=strchr(cw,'|');
    check("chat input tail-scrolls with ellipsis",
          inp&&strstr(inp,"> …")&&strstr(inp,"with me ok_")&&
          !strstr(inp,"the river is very quiet tonight, come"));
  }
  { // toast居中底板:长文案不溢屏,超宽自动缩字号,短文案保持大字
    char tl[64];float tpx=0,tw=9;
    engine_debug_toast("木箱：苹果、藤条、铁各+1（看背包）");
    engine_debug_toast_layout(tl,sizeof(tl));sscanf(tl,"px=%f w=%f",&tpx,&tw);
    printf("[selftest] toastlong %s\n",tl);
    check("toast longest real line fits screen",tw<=1.66f&&tpx<=1.5f&&tpx>1.2f);
    engine_debug_toast("空手");
    engine_debug_toast_layout(tl,sizeof(tl));sscanf(tl,"px=%f w=%f",&tpx,&tw);
    check("toast short keeps full size",tpx==1.5f&&tw<0.3f);
    engine_debug_toast("欢迎来到山谷，慢慢待着，河边有鱼林子里有鹿晚上看星星一起做饭画画钓鱼砍树");
    engine_debug_toast_layout(tl,sizeof(tl));sscanf(tl,"px=%f w=%f",&tpx,&tw);
    check("toast overwide shrinks to fit",tw<=1.67f&&tpx<1.5f);
  }
  { // 互动标签调试入口:--shot不跑update,标签靠此注入截图验收底板/居中
    engine_debug_label("[E] 开木箱");
    engine_debug_info(info,sizeof(info));
    check("debug label injected",strstr(info,"label=[E] 开木箱"));
    engine_debug_label("");
  }
  { // 对讲指示中文化:自己按住Y="对讲中",收到语音="有人在说",清掉为空(旧版英文[TALK]/[VOICE])
    char tb[64];
    engine_debug_talk(1);engine_debug_talk_label(tb,sizeof(tb));
    check("talk indicator chinese held",!strcmp(tb,"对讲中"));
    engine_debug_talk(2);engine_debug_talk_label(tb,sizeof(tb));
    check("talk indicator chinese rx",!strcmp(tb,"有人在说"));
    engine_debug_talk(0);engine_debug_talk_label(tb,sizeof(tb));
    check("talk indicator clears",tb[0]==0);
  }
  { // 缺字回退:全角标点/字母映射半角,未知字画?占位,不留空白格
    check("font fallback fullwidth question mark",engine_debug_font_cp(0xFF1F)==63);
    check("font fallback fullwidth semicolon",engine_debug_font_cp(0xFF1B)==59);
    check("font fallback fullwidth letter",engine_debug_font_cp(0xFF21)==65);
    check("font fallback ideographic space",engine_debug_font_cp(0x3000)==32);
    check("font fallback unknown cjk placeholder",engine_debug_font_cp(0x9F98)==63);
    check("font known glyph unchanged",engine_debug_font_cp(0x5C71)==0x5C71);
  }
  { // 睡觉黑屏:淡入半程/全黑/淡出半程/醒后不透明度,文字与触屏层按同一值淡出(旧版全黑仍浮白字)
    engine_debug_sleep(0.55f);float a1=engine_debug_sleep_alpha();
    engine_debug_sleep(1.3f);float a2=engine_debug_sleep_alpha();
    engine_debug_sleep(2.0f);float a3=engine_debug_sleep_alpha();
    engine_debug_sleep(-1.0f);float a4=engine_debug_sleep_alpha();
    check("sleep fade-in half alpha",a1>0.49f&&a1<0.51f);
    check("sleep full black alpha",a2==1.0f);
    check("sleep fade-out half alpha",a3>0.49f&&a3<0.51f);
    check("sleep awake no black",a4==0.0f);
  }
  { // 兔子实体+逃跑AI:旧版渲染绕圈、玩家可穿身且不躲人
    Input idle;
    engine_debug_sleep(-1.0f);
    engine_set_camera(24.0f,-10.0f,-60.0f,0,0); // y压地形下:贴地判定,同帧吸附回眼高
    engine_debug_rabbit_place(24.0f,-60.3f); // 贴身0.3m:一帧后应被推出实体半径
    engine_update(1.0f/60,idle);
    float d1=engine_debug_rabbit_dist();
    printf("[selftest] rabbit solid dist=%.3f\n",d1);
    check("rabbit is solid, no walk-through",d1>=0.50f);
    engine_set_camera(24.0f,-10.0f,-60.0f,0,0); // y压地形下:贴地判定,同帧吸附回眼高
    engine_debug_rabbit_place(24.0f,-61.5f); // 玩家1.5m外:1秒内应逃远
    for(int i=0;i<60;i++)engine_update(1.0f/60,idle);
    float d2=engine_debug_rabbit_dist();
    printf("[selftest] rabbit flee dist 1.50 -> %.3f\n",d2);
    check("rabbit flees player",d2>2.6f);
    engine_debug_rabbit_place(9.0f,-36.0f); // 放回营地,别污染后续截图
    engine_set_camera(0.0f,3.0f,-52.0f,0,0);
  }
  { // 钓鱼:河岸右键抛竿落水等鱼->咬钩窗口右键收线入包;落岸收回不入包
    Input idle;engine_debug_sleep(-1.0f);
    idle.chat_key=true;frames(idle,1); // 关掉聊天长行自测留下的聊天框(开着时右键不抛竿)
    idle.chat_key=false;frames(idle,2);
    engine_set_camera(0.0f,0.5f,8.5f,180,0); // 河心z=0,面朝-z抛向河面
    engine_debug_tool_idx(12);
    int fish0=engine_debug_fish_inv();
    Input rc;rc.swing_heavy=true;rc.click=true;
    frames(rc,1);frames(idle,50); // 浮漂飞行0.65s后落水
    printf("[selftest] cast state=%d\n",engine_debug_fish_state());
    check("cast lands in water waiting",engine_debug_fish_state()==2);
    engine_debug_fishing(2); // 定格咬钩窗口(真咬钩等3-8秒,自测不真等)
    frames(rc,1);frames(idle,3);
    printf("[selftest] catch state=%d fish %d->%d\n",
      engine_debug_fish_state(),fish0,engine_debug_fish_inv());
    check("reel in bite window catches fish",
      engine_debug_fish_state()==0&&engine_debug_fish_inv()==fish0+1);
    engine_set_camera(0.0f,0.5f,8.5f,0,0); // 背对河面朝岸上抛
    engine_debug_tool_idx(12);
    frames(rc,1);frames(idle,50);
    check("cast on bank waits for retrieve",engine_debug_fish_state()==2);
    frames(rc,1);frames(idle,3);
    check("retrieve from bank no fish",
      engine_debug_fish_state()==0&&engine_debug_fish_inv()==fish0+1);
    engine_debug_fishing(0);
    engine_set_camera(0.0f,3.0f,-52.0f,0,0);
  }
  { // 相机:右键拍照真落盘PPM(拍照帧藏HUD),连拍计数递增不覆盖
    setenv("SHUTTLEFORGE_CUT_PHOTO_DIR","/tmp/shuttleforge-cut-selftest-photos",1);
    engine_set_camera(0.0f,3.0f,-32.0f,180,0);
    engine_debug_tool_idx(13);
    int pc0=engine_debug_photo_count();
    Input idle2;Input rc2;rc2.swing_heavy=true;rc2.click=true;
    frames(rc2,1);frames(idle2,2);engine_render(12.0f); // 落盘在render尾
    char pp[1024]={0};engine_debug_photo_path(pp,sizeof(pp));
    long psz=-1;char hdr[16]={0};
    FILE* pf=fopen(pp,"rb");
    if(pf){size_t rd=fread(hdr,1,15,pf);(void)rd;
      fseek(pf,0,SEEK_END);psz=ftell(pf);fclose(pf);}
    printf("[selftest] photo count=%d path=%s size=%ld hdr=%.2s\n",
      engine_debug_photo_count(),pp,psz,hdr);
    check("camera right-click saves photo file",
      engine_debug_photo_count()==pc0+1&&psz>100000&&hdr[0]=='P'&&hdr[1]=='6');
    frames(rc2,1);frames(idle2,2);engine_render(12.0f);
    check("second photo increments count",
      engine_debug_photo_count()==pc0+2);
    engine_set_camera(0.0f,3.0f,-52.0f,0,0);
  }
  printf("[selftest] DONE pass=%d fail=%d\n",pass,fail);
  engine_render(12.0f);
  return fail?2:0;
 }
 if(shot){
  if(!have_cam&&knife_idx<0&&tool_idx<0&&!bp_demo&&!menu_demo&&!char_demo&&!load_demo&&!bigupd_demo&&!updating_demo&&!announce_arg){ // 启动页截图:真查更新+等进度走完
    engine_start_update_check();
    Input sin;for(int i=0;i<300;i++)engine_update(1.0f/60,sin);
    struct timespec ts{2,0};nanosleep(&ts,nullptr);
    for(int i=0;i<30;i++)engine_update(1.0f/60,sin);
  }
  engine_render(12.0f);glFinish();
  std::vector<unsigned char> px(W*H*3);
  glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,px.data());
  FILE* f=fopen(shot,"wb");
  fprintf(f,"P6\n%d %d\n255\n",W,H);
  for(int y=H-1;y>=0;y--)fwrite(&px[y*W*3],1,W*3,f);
  fclose(f);
  fprintf(stderr,"shot saved %s gl_error=%u\n",shot,glGetError());
  return 0;
 }
 Input in;bool keys[65536]={};bool dragging=false;int lx=0,ly=0;
 double last=now_s(),t0=last;bool running=true;
 while(running){
  while(XPending(dpy)){XEvent ev;XNextEvent(dpy,&ev);
   if(ev.type==KeyPress||ev.type==KeyRelease){
    KeySym ks=XLookupKeysym(&ev.xkey,0);
    if(ks<65536)keys[ks]=(ev.type==KeyPress);
    if(ev.type==KeyPress){ // typed供聊天与选择角色起名,引擎按状态消费
      char buf[8];int n=XLookupString(&ev.xkey,buf,sizeof(buf),nullptr,nullptr);
      for(int i=0;i<n&&in.typed_len<15;i++)
        if(buf[i]>=32&&buf[i]<127)in.typed[in.typed_len++]=buf[i];
    }
    
   }else if(ev.type==ButtonPress){dragging=true;lx=ev.xbutton.x;ly=ev.xbutton.y;in.mx=ev.xbutton.x/(float)W*2-1;in.my=1-ev.xbutton.y/(float)H*2;in.mouse_down=true;
    if(ev.xbutton.button==1){in.swing=true;in.click=true;}if(ev.xbutton.button==3){in.swing_heavy=true;in.click=true;}}
   else if(ev.type==ButtonRelease){dragging=false;in.mouse_down=false;in.mx=ev.xbutton.x/(float)W*2-1;in.my=1-ev.xbutton.y/(float)H*2;}
   else if(ev.type==MotionNotify&&dragging){
    in.mouse_dx+=ev.xmotion.x-lx;in.mouse_dy+=ev.xmotion.y-ly;
    lx=ev.xmotion.x;ly=ev.xmotion.y;
   }else if(ev.type==ConfigureNotify){
    W=ev.xconfigure.width;H=ev.xconfigure.height;engine_resize(W,H);}
  }
  in.fwd=keys[XK_w]||keys[XK_W];in.back=keys[XK_s]||keys[XK_S];
  in.left=keys[XK_a]||keys[XK_A];in.right=keys[XK_d]||keys[XK_D];
  in.run=keys[XK_Shift_L];in.crouch=keys[XK_Control_L]||keys[XK_Control_R];in.jump=keys[XK_space];in.act=keys[XK_f]||keys[XK_F];in.dig=keys[XK_g]||keys[XK_G];in.sit=keys[XK_c]||keys[XK_C];in.lie=keys[XK_x]||keys[XK_X];in.knife=keys[XK_q]||keys[XK_Q];in.inspect=keys[XK_v]||keys[XK_V];in.chat_key=keys[XK_t]||keys[XK_T];in.cycle_knife=keys[XK_z]||keys[XK_Z];in.backpack=keys[XK_b]||keys[XK_B];in.talk=keys[XK_y]||keys[XK_Y];in.skin=keys[XK_n]||keys[XK_N];in.sticker=keys[XK_m]||keys[XK_M];in.character=keys[XK_k]||keys[XK_K];in.update_key=keys[XK_u]||keys[XK_U];in.enter=keys[XK_Return];in.backspace=keys[XK_BackSpace];in.esc=keys[XK_Escape];in.interact=keys[XK_e]||keys[XK_E];in.paint=keys[XK_p]||keys[XK_P];for(int ci=0;ci<9;ci++)if(keys[XK_1+ci]){in.paint_color=ci;in.hotbar=ci;}if(keys[XK_0])in.hotbar=9;
  { // 对讲麦克风：按住Y启动arecord 16k单声道，松开停
    static FILE* mic=nullptr;
    if(in.talk&&!mic){
      mic=popen("arecord -q -f S16_LE -r 16000 -c 1 -t raw 2>/dev/null","r");
      if(mic)fcntl(fileno(mic),F_SETFL,O_NONBLOCK);
    }else if(!in.talk&&mic){pclose(mic);mic=nullptr;}
    if(mic){short buf[1024];ssize_t n=read(fileno(mic),buf,sizeof(buf));
      if(n>1)engine_voice_input(buf,(int)(n/2));}
  }
  double t=now_s();float dt=(float)(t-last);last=t;
  engine_update(dt,in);in.mouse_dx=in.mouse_dy=0;in.swing=false;in.swing_heavy=false;in.click=false;in.typed_len=0;if(engine_quit_requested())running=false;
  engine_render((float)(t-t0));
  glXSwapBuffers(dpy,win);
 }
 return 0;
}
