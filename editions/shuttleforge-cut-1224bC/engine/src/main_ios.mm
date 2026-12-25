// Shuttleforge-cut-1224bC - iOS 入口(UIKit + OpenGL ES 3,触屏摇杆)
#import <UIKit/UIKit.h>
#import <GLKit/GLKit.h>
#include "engine.h"
#include "gl.h"
#include "audio.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <ctime>

static double now_s(){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);
  return ts.tv_sec+ts.tv_nsec*1e-9;}

@interface GameVC : GLKViewController
@end
@implementation GameVC {
  Input input;
  double last,t0;
  UITouch* joyTouch; CGPoint joyBase;
  UITouch* lookTouch; CGPoint lookLast;
}
- (void)viewDidLoad{
  [super viewDidLoad];
  EAGLContext* ctx=[[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
  GLKView* v=(GLKView*)self.view;
  v.context=ctx;v.drawableDepthFormat=GLKViewDrawableDepthFormat24;
  [EAGLContext setCurrentContext:ctx];
  self.preferredFramesPerSecond=60;
  NSString* res=[[NSBundle mainBundle] resourcePath];
  [[NSFileManager defaultManager] changeCurrentDirectoryPath:res];
  gl_load_all([](const char* n)->void*{return dlsym(RTLD_DEFAULT,n);});
  engine_init();
  engine_start_update_check();
  CGFloat s=[UIScreen mainScreen].nativeScale;
  engine_resize((int)(self.view.bounds.size.width*s),
                (int)(self.view.bounds.size.height*s));
  last=t0=now_s();
  self.view.multipleTouchEnabled=YES;
}
- (void)update{
  double t=now_s();float dt=(float)(t-last);last=t;
  engine_update(dt,input);
  input.mouse_dx=input.mouse_dy=0;input.look_dx=input.look_dy=0;
  input.swing=false;input.swing_heavy=false;input.click=false;input.typed_len=0;
}
- (void)glkView:(GLKView*)view drawInRect:(CGRect)rect{
  engine_render((float)(now_s()-t0));
}
// 触屏:左40%摇杆,右半屏滑动转向,轻点攻击/进入,双指跳,三指互动
- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)e{
  input.touch_active=true;
  CGSize sz=self.view.bounds.size;
  for(UITouch* tc in touches){
    CGPoint p=[tc locationInView:self.view];
    input.mx=(float)(p.x/sz.width*2-1);input.my=(float)(1-p.y/sz.height*2);
    input.click=true;input.mouse_down=true;
    if(p.x<sz.width*0.4&&!joyTouch){joyTouch=tc;joyBase=p;}
    else if(!lookTouch){lookTouch=tc;lookLast=p;
      if(tc.tapCount==1)input.swing=true;}
  }
  if(e.allTouches.count==2)input.btn_jump=true;
  if(e.allTouches.count>=3)input.btn_act=true;
}
- (void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)e{
  CGSize sz=self.view.bounds.size;
  for(UITouch* tc in touches){
    CGPoint p=[tc locationInView:self.view];
    input.mx=(float)(p.x/sz.width*2-1);input.my=(float)(1-p.y/sz.height*2);
    if(tc==joyTouch){
      float dx=(p.x-joyBase.x)/55.0f,dy=(p.y-joyBase.y)/55.0f;
      float m=sqrtf(dx*dx+dy*dy);
      if(m>1){dx/=m;dy/=m;}
      input.joy_x=dx;input.joy_y=dy; // 推满=跑(引擎判定)
    }else if(tc==lookTouch){
      input.look_dx+=(p.x-lookLast.x)*2.4f;
      input.look_dy+=(p.y-lookLast.y)*2.4f;
      lookLast=p;
    }
  }
}
- (void)endTouches:(NSSet<UITouch*>*)touches{
  for(UITouch* tc in touches){
    if(tc==joyTouch){joyTouch=nil;input.joy_x=input.joy_y=0;}
    if(tc==lookTouch)lookTouch=nil;
  }
  input.mouse_down=false;input.btn_jump=false;input.btn_act=false;
}
- (void)touchesEnded:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{[self endTouches:t];}
- (void)touchesCancelled:(NSSet<UITouch*>*)t withEvent:(UIEvent*)e{[self endTouches:t];}
- (BOOL)prefersStatusBarHidden{return YES;}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations{
  return UIInterfaceOrientationMaskLandscape;}
@end

@interface SceneDelegate : UIResponder <UIWindowSceneDelegate>
@property (strong,nonatomic) UIWindow* window;
@end
@implementation SceneDelegate
- (void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session
      options:(UISceneConnectionOptions*)opts{
  UIWindowScene* ws=(UIWindowScene*)scene;
  self.window=[[UIWindow alloc] initWithWindowScene:ws];
  self.window.rootViewController=[[GameVC alloc] init];
  [self.window makeKeyAndVisible];
}
@end
@interface AppDelegate : UIResponder <UIApplicationDelegate>
@end
@implementation AppDelegate
- (UISceneConfiguration*)application:(UIApplication*)app
    configurationForConnectingSceneSession:(UISceneSession*)session
    options:(UISceneConnectionOptions*)opts{
  UISceneConfiguration* c=[[UISceneConfiguration alloc]
    initWithName:@"Default" sessionRole:session.role];
  c.delegateClass=[SceneDelegate class];
  return c;
}
@end
int main(int argc,char** argv){
  @autoreleasepool{
    return UIApplicationMain(argc,argv,nil,NSStringFromClass([AppDelegate class]));
  }
}
