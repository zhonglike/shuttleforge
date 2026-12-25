// Shuttleforge-cut-1224bC - 《Shuttleforge Cut / Shuttleforge Cut》阉割阉割版 - 核心
#include "engine.h"
#include "scripting.h"
#include "net.h"
#include "audio.h"
#include "gl.h"
#include "font_atlas2.h" // MiSans高清字库
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#ifdef _WIN32
#include <direct.h>
#define CF_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define CF_MKDIR(p) mkdir(p,0755)
#endif
using std::vector;

// 基础层直接套 Shuttleforge M6 前已完成模块：core/math（wf::Vec3/Mat4）
#include "shuttleforge/math.h"
#include "shuttleforge/rng.h"
#include "shuttleforge/time.h"
using V3 = wf::Vec3;
using Mat = wf::Mat4;
static V3 v3(float x,float y,float z){return V3{x,y,z};}
static float dot(V3 a,V3 b){return a.dot(b);}
static V3 cross(V3 a,V3 b){return a.cross(b);}
static V3 norm(V3 a){V3 n=a.normalized();return dot(n,n)>0?n:V3{0,1,0};}
static Mat mat_identity(){return Mat::identity();}
static Mat mat_mul(const Mat&A,const Mat&B){return A*B;}
static Mat mat_persp(float fov,float asp,float n,float f){Mat r{};for(float&v:r.m)v=0;float t=1/tanf(fov*0.5f);r.m[0]=t/asp;r.m[5]=t;r.m[10]=(f+n)/(n-f);r.m[11]=-1;r.m[14]=2*f*n/(n-f);return r;}
static Mat mat_ortho(float l,float rgt,float b,float t,float n,float f){Mat r=mat_identity();r.m[0]=2/(rgt-l);r.m[5]=2/(t-b);r.m[10]=-2/(f-n);r.m[12]=-(rgt+l)/(rgt-l);r.m[13]=-(t+b)/(t-b);r.m[14]=-(f+n)/(f-n);return r;}
static Mat mat_look(V3 eye,V3 at,V3 up){return Mat::look_at(eye,at,up);}

// deterministic rng + value noise
static uint32_t rng_s=1234567;
static float fract_sinf(float x){float v=sinf(x)*43758.5453f;return v-floorf(v);}
static float rnd(){rng_s=rng_s*1664525+1013904223;return (rng_s>>8)/16777216.0f;}
static float hash2(int x,int y){uint32_t h=x*374761393u+y*668265263u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&0xffffff)/16777216.0f;}
static float vnoise(float x,float y){int xi=floorf(x),yi=floorf(y);float xf=x-xi,yf=y-yi;
 float u=xf*xf*(3-2*xf),v=yf*yf*(3-2*yf);
 return hash2(xi,yi)*(1-u)*(1-v)+hash2(xi+1,yi)*u*(1-v)+hash2(xi,yi+1)*(1-u)*v+hash2(xi+1,yi+1)*u*v;}
static float fbm(float x,float y){float s=0,a=0.5f;for(int i=0;i<4;i++){s+=a*vnoise(x,y);x*=2.03f;y*=2.03f;a*=0.5f;}return s;}
// 可平铺版:格子坐标按周期取模,detail贴图重复时无接缝行列(旧版fbm不周期,地面每2.86m一道缝)
static float vnoise_p(float x,float y,int period){int xi=floorf(x),yi=floorf(y);float xf=x-xi,yf=y-yi;
 float u=xf*xf*(3-2*xf),v=yf*yf*(3-2*yf);
 auto H=[&](int a,int b){a=((a%period)+period)%period;b=((b%period)+period)%period;return hash2(a,b);};
 return H(xi,yi)*(1-u)*(1-v)+H(xi+1,yi)*u*(1-v)+H(xi,yi+1)*(1-u)*v+H(xi+1,yi+1)*u*v;}
static float fbm_p(float x,float y,int period){float s=0,a=0.5f;for(int i=0;i<4;i++){s+=a*vnoise_p(x,y,period);x*=2;y*=2;period*=2;a*=0.5f;}return s;}
static float sstep(float a,float b,float x){float t=std::max(0.f,std::min(1.f,(x-a)/(b-a)));return t*t*(3-2*t);}

// ---- world layout (same skeleton as design: river bend / camp / forest / road)
static float river_z(float x){return 55.0f*sinf(x/90.0f);}
static float road_z(float x){return -100.0f+20.0f*sinf(x/75.0f)+8.0f*sinf(x/31.0f);}
// 挖土高度偏移场：0.5m 网格，双线性采样，铲子真实改变地形
static const int DIG_N=501;
static float g_dig[DIG_N*DIG_N]={0};
static float dig_offset(float x,float z){
 float fx=(x+125.0f)/0.5f,fz=(z+125.0f)/0.5f;
 int i=(int)fx,j=(int)fz;
 if(i<0||j<0||i>=DIG_N-1||j>=DIG_N-1)return 0;
 float tx=fx-i,tz=fz-j;
 float a=g_dig[j*DIG_N+i],b=g_dig[j*DIG_N+i+1];
 float c=g_dig[(j+1)*DIG_N+i],d=g_dig[(j+1)*DIG_N+i+1];
 return a*(1-tx)*(1-tz)+b*tx*(1-tz)+c*(1-tx)*tz+d*tx*tz;
}
static void dig_at(float cx,float cz,float radius,float depth){
 int r=(int)(radius/0.5f)+1;
 int ci=(int)((cx+125.0f)/0.5f),cj=(int)((cz+125.0f)/0.5f);
 for(int j=cj-r;j<=cj+r;j++)for(int i=ci-r;i<=ci+r;i++){
  if(i<0||j<0||i>=DIG_N||j>=DIG_N)continue;
  float wx=-125.0f+i*0.5f,wz=-125.0f+j*0.5f;
  float d=hypotf(wx-cx,wz-cz)/radius;
  if(d<1.0f)g_dig[j*DIG_N+i]+=depth*(cosf(d*3.14159f)*0.5f+0.5f);
 }
}
static float terrain_h(float x,float z){
 float h=3.0f*sinf(x/47.0f)*cosf(z/53.0f)+1.8f*sinf((x+z)/29.0f)
        +0.8f*sinf(x/13.0f)*sinf(z/17.0f)+0.35f*sinf(x/5.1f)*cosf(z/6.3f);
 h+=(fbm(x*0.02f+9,z*0.02f+3)-0.5f)*3.2f;
 float edge=std::max(fabsf(x),fabsf(z));
 h+=9.0f*powf(sstep(115,230,edge),1.6f)*(1.0f-sstep(340,560,edge));
 h+=85.0f*powf(sstep(800,1000,edge),1.7f); // 2x2km外圈雪山边界
 float dr=fabsf(z-river_z(x)); float rt=sstep(7,20,dr);
 h=-2.4f*(1-rt)+h*rt;
 float droad=fabsf(z-road_z(x)); h*=sstep(6.5f,13,droad);
 h*=sstep(9,17,hypotf(x,z+38));
 h*=sstep(6,12,hypotf(x,z+70));
 return h+dig_offset(x,z);
}
// 长条道具(枯树干/木段)沿轴采样取最低地形落座:只按中心点高放置时
// 坡面上两端悬空(2026-12-24 出生视角截图实证),高处端埋入一点好过悬空。
// 轴向与 rotation_y 一致:本地+x -> (cos,-sin);采样对称,符号无关。
static float ground_min_along(float x,float z,float rot,float half_len){
 float dx=cosf(rot),dz=-sinf(rot),m=terrain_h(x,z);
 for(float t=-1.0f;t<=1.01f;t+=0.5f){
  float h=terrain_h(x+dx*half_len*t,z+dz*half_len*t);
  if(h<m)m=h;}
 return m;
}
// 圆盘形道具(岩石)沿足迹圆周采样取最低地形:只按中心点高放置时
// 河岸坡面下坡侧悬空(2026-12-25 岸边截图实证),宁可上坡侧埋入。
static float ground_min_disc(float x,float z,float r){
 float m=terrain_h(x,z);
 for(int i=0;i<8;i++){float a=i*0.785398f;
  float h=terrain_h(x+cosf(a)*r,z+sinf(a)*r);
  if(h<m)m=h;}
 return m;
}

// ---- shaders
static const char* VS_LIT=R"(#version 330 core
layout(location=0) in vec3 pos; layout(location=1) in vec3 nrm;
layout(location=2) in vec3 col; layout(location=3) in vec2 uv;
uniform mat4 vp; uniform mat4 light_vp;
uniform float time; uniform float sway; uniform vec3 model_off; uniform mat4 model;
out vec3 wp; out vec3 wn; out vec3 vc; out vec2 vuv; out vec4 lp; out vec3 lpos;
void main(){lpos=pos;vec3 p=(model*vec4(pos,1.0)).xyz+model_off;
 if(sway>0.5){
   float ph=pos.x*0.35+pos.z*0.27;
   float amp=0.05+0.035*sin(time*0.7+ph);
   p.x+=sin(time*1.6+ph)*amp*uv.y;
   p.z+=cos(time*1.25+ph*1.3)*amp*0.7*uv.y;
 }
 wp=p;wn=mat3(model)*nrm;vc=col;vuv=uv;lp=light_vp*vec4(p,1.0);
gl_Position=vp*vec4(p,1.0);})";
static const char* FS_LIT=R"(#version 330 core
in vec3 wp; in vec3 wn; in vec3 vc; in vec2 vuv; in vec4 lp; in vec3 lpos;
uniform sampler2D detail; uniform sampler2D shadowmap;
uniform vec3 sun_dir; uniform vec3 sun_col; uniform vec3 cam; uniform float day_f; uniform vec3 fire_pos; uniform float fire_flicker;
uniform vec3 fog_col; uniform float fog_den; uniform float alpha_mode; uniform float time;
uniform sampler2D card;
uniform sampler2D t_grass; uniform sampler2D t_ground;
uniform sampler2D t_sand; uniform sampler2D t_rock;
uniform sampler2D t_asphalt; uniform sampler2D t_bark;
uniform float tex_mode;
uniform float season; uniform float rain;
uniform float clip_y;
uniform float notch_h; uniform float notch_depth; uniform float notch_ang;
uniform float meat_seed; uniform float meat_quality; uniform float meat_cut;
uniform float meat_cook; uniform float meat_salt;
uniform float ghost;
uniform vec3 skin_tint;uniform float skin_on;uniform float sticker;uniform vec3 sticker_c;uniform float sticker_plane;
uniform sampler2D t_grass_n; uniform sampler2D t_bark_n; uniform sampler2D t_rock_n;
uniform sampler2D t_litter;
out vec4 frag;
float sstep(float a,float b,float x){float t=clamp((x-a)/(b-a),0.0,1.0);return t*t*(3.0-2.0*t);}
float shadow(){
 vec3 p=lp.xyz/lp.w*0.5+0.5;
 if(p.z>1.0||p.x<0.0||p.x>1.0||p.y<0.0||p.y>1.0) return 0.0;
 float bias=0.0012; float s=0.0; vec2 tx=1.0/vec2(textureSize(shadowmap,0));
 for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++){
   float d=texture(shadowmap,p.xy+vec2(x,y)*tx).r;
   s+= (p.z-bias>d)?1.0:0.0; }
 return s/9.0;
}
vec3 aces(vec3 x){return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0);}
// 岩石收尾:近水线湿痕(压暗偏冷,噪声破边)+朝上苔藓斑;水面y=-0.55,溅水带到0.25
vec3 rock_finish(vec3 base,vec3 p,vec3 nrm){
 float rband=sstep(13.0,9.0,abs(p.z-55.0*sin(p.x/90.0)));
 float nz=texture(detail,p.xz*0.35+p.yy*0.21).g;
 float wet=rband*sstep(0.55,-0.55,p.y)*(0.70+0.50*nz);
 wet=max(wet,rain*(0.35+0.65*sstep(-0.2,0.8,normalize(nrm).y))*(0.75+0.45*nz)); // 雨天全岩湿:朝上最湿,侧面次之
 base=mix(base,base*vec3(0.36,0.43,0.48),clamp(wet,0.0,1.0)*0.85);
 float up=sstep(0.45,0.85,normalize(nrm).y);
 float patch=sstep(0.45,0.70,texture(detail,p.xz*0.18).r);
 float moss=up*patch*(0.25+0.75*rband)*sstep(-0.75,-0.35,p.y);
 moss*=1.0-sstep(2.55,3.0,season)*0.8; // 冬天苔藓退
 base=mix(base,vec3(0.11,0.23,0.07)*(0.7+0.6*nz),moss*0.75);
 return base;
}
void main(){
 if(clip_y>0.0&&lpos.y>clip_y) discard; // 锯段：切点以外消失（变成木段实体）
 // 砍口：任意高度/角度/深度，楔形挖除实心树干
 if(notch_depth>0.01&&tex_mode>1.5&&tex_mode<2.5){
   vec2 dir=vec2(cos(notch_ang),sin(notch_ang));
   float proj=dot(lpos.xz,dir);
   float dy=abs(lpos.y-notch_h);
   float wedge=0.17*(1.0-notch_depth*0.35);
   if(dy<wedge&&proj>0.34*(1.0-notch_depth*1.75)+dy*0.55) discard;
 }
 vec3 base=vc;
 float g_hfade=1.0; // 地面高频细节保留系数(远处淡出防摩尔纹行列)
 if(alpha_mode>0.5){
   vec4 c=texture(card,vuv);
   float hash=fract(sin(dot(floor(wp.xz*2.0),vec2(127.1,311.7)))*43758.5453);
   float winter=sstep(2.6,3.0,season)+sstep(0.4,0.0,season)*0.0;
   if(c.a<0.45+winter*0.38) discard; // 冬天树叶稀疏
   base=pow(c.rgb,vec3(1.2))*1.55*vec3(0.78,1.0,0.72);
   // 四季染色：春嫩绿/夏深绿/秋橙红(按位置变化)/冬灰白
   vec3 spring=vec3(0.82,1.06,0.66);
   vec3 summer=vec3(0.78,0.98,0.76);
   vec3 autumn=mix(vec3(1.25,0.55,0.16),vec3(1.05,0.78,0.22),hash);
   vec3 winterc=vec3(0.72,0.74,0.78);
   vec3 tint=spring;
   tint=mix(tint,summer,sstep(0.5,1.0,season));
   tint=mix(tint,autumn,sstep(1.5,2.0,season));
   tint=mix(tint,winterc,sstep(2.5,3.0,season));
   tint=mix(tint,spring,sstep(3.5,4.0,season));
   base*=tint;
   float autumnf=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   float lum=base.g*1.6;
   base=mix(base,autumn*lum,autumnf*0.88);
   // 春天花瓣点缀
   float blossom=step(0.97,hash)*(1.0-sstep(0.3,0.7,season));
   base=mix(base,vec3(0.95,0.72,0.80),blossom*0.4);
   // 冬天叶面/草尖积雪
   base=mix(base,vec3(0.92,0.94,0.97),winter*sstep(0.55,0.95,vuv.y)*0.8);
   base*=mix(vec3(1.0),vec3(0.55,0.63,0.58),rain*0.85); // 雨天叶卡湿暗偏冷,旧版雨中仍晴日亮绿与湿地面脱节(2026-12-25)
 } else if(tex_mode>0.5&&tex_mode<1.5){
   // terrain splat by world rules (river/road/slope/height)
   vec2 tuv=wp.xz*0.14;
   // 无各向异性时掠射角高频贴图出规则行列摩尔纹:8-30m把贴图细节混向各自均色,
   // 大尺度斑块(mixg/litm低频)保留,近景细节不变
   g_hfade=1.0-sstep(6.0,22.0,length(cam-wp));
   float texkeep=0.15+0.85*g_hfade;
   vec3 cgrass=mix(vec3(0.592,0.515,0.350),texture(t_grass,tuv).rgb,texkeep);
   vec3 cground=mix(vec3(0.417,0.352,0.265),texture(t_ground,tuv*0.8).rgb,texkeep);
   float mixg=sstep(0.35,0.65,texture(detail,wp.xz*0.012).g);
   vec3 col=mix(cgrass*vec3(0.34,0.52,0.28),cground*vec3(0.45,0.52,0.38),mixg*0.55);
   // 林地落叶层:大尺度噪声斑块,破地面平铺条纹;秋天更浓,冬天被雪盖(雪在后面混)
   float litm=sstep(0.40,0.62,texture(detail,wp.xz*0.008+vec2(0.37,0.71)).g);
   float lit_aut=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   vec3 clitter=mix(vec3(0.249,0.224,0.050),texture(t_litter,tuv*2.2).rgb,texkeep)*vec3(0.85,0.92,1.15); // 3.25m/格,落叶尺度对
   col=mix(col,clitter,litm*(0.58+0.22*lit_aut));
   float dr=abs(wp.z-55.0*sin(wp.x/90.0));
   col=mix(col,mix(vec3(0.509,0.449,0.359),texture(t_sand,tuv*1.3).rgb,texkeep),sstep(11.0,7.5,dr));
   float wet=sstep(11.0,8.0,dr)*sstep(0.35,-0.55,wp.y); // 湿沙带:近水线压暗偏冷,防干沙直切水面
   col=mix(col,col*vec3(0.45,0.48,0.55),wet*0.75);
   float droad=abs(wp.z-(-100.0+20.0*sin(wp.x/75.0)+8.0*sin(wp.x/31.0)));
   col=mix(col,mix(vec3(0.401,0.384,0.405),texture(t_asphalt,tuv*1.1).rgb,texkeep),sstep(5.2,4.4,droad));
   float slope=1.0-normalize(wn).y;
   col=mix(col,mix(vec3(0.506,0.420,0.334),texture(t_rock,tuv*0.9).rgb,texkeep)*vec3(0.42,0.44,0.48),sstep(0.14,0.38,slope));
   col=mix(col,vec3(0.88,0.90,0.94),sstep(20.0,27.0,wp.y)*(1.0-sstep(0.10,0.30,slope)));
   float d1=mix(0.5,texture(detail,vuv).r,g_hfade); // detail白噪远处归均值,防白点阵
   base=col*(0.82+0.36*d1);
   float autumn=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   base=mix(base,base*vec3(1.18,0.92,0.55),autumn*0.55);
   base*=mix(vec3(1.0),vec3(0.52,0.58,0.62),rain*0.85); // 雨天地面湿暗偏冷,旧版雨中地面仍干亮
   float winter=sstep(2.55,3.0,season);
   float snowcov=winter*sstep(0.35,0.75,normalize(wn).y);
   base=mix(base,vec3(0.90,0.92,0.96)*(0.85+0.3*d1),snowcov*0.92);
   // 硬钳制(2026-12-25 Mac实机:夏天地面整片白,同源码Linux绿,贴图哈希一致):
   // 非冬季地形基色封顶,采样/驱动异常不得把地面吹白;冬季雪色在上方已混,不受此钳
   if(season<2.5)base=min(base,vec3(0.40,0.46,0.28));
   float campd=length(wp.xz-vec2(0.0,-38.0));
   float charf=1.0-sstep(0.52,0.95,campd+(texture(detail,wp.xz*0.9).g-0.5)*0.28);
   vec3 charcol=vec3(0.040,0.034,0.030)*(0.65+0.7*texture(detail,wp.xz*2.7).r);
   base=mix(base,charcol,charf*0.96);
 } else if(tex_mode>1.5&&tex_mode<2.5){
   base=texture(t_bark,vuv*vec2(2.0,3.0)).rgb*0.78;
   base*=mix(vec3(1.0),vec3(0.46,0.50,0.54),rain*0.90); // 湿树皮大幅压暗偏冷(真树干/木段/陷阱/篮同走mode2)
 } else if(tex_mode>15.5){ // 真花小簇(勋章菊/长春花/野草):旧走mode8通用PBR无季节无雨湿,秋冬雪地仍夏日绿与已染色树冠/蕨脱节(2026-12-25冬图左缘实证);只染绿占优叶面,花色(r/b占优)不动
   vec3 pc=pow(texture(card,vuv).rgb,vec3(1.7))*1.75; // 与mode8同基色,夏天零变化
   float veg16=step(pc.r,pc.g)*step(pc.b,pc.g);
   float lum16=dot(pc,vec3(0.35,0.45,0.2));
   float aut16=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   float patch16=texture(detail,wp.xz*0.07).g;
   vec3 autcol16=mix(vec3(1.05,0.55,0.20),vec3(0.92,0.68,0.28),patch16);
   pc=mix(pc,autcol16*lum16*1.35,aut16*0.62*veg16); // 秋天叶转锈黄斑驳
   float win16=sstep(2.55,3.0,season);
   pc=mix(pc,vec3(lum16)*vec3(0.88,0.82,0.68),win16*0.80*veg16); // 冬天枯褐灰
   pc=mix(pc,vec3(0.88,0.90,0.94),win16*sstep(0.35,0.85,normalize(wn).y)*0.30*veg16); // 朝上叶面薄积雪
   pc*=mix(vec3(1.0),vec3(0.52,0.61,0.56),rain*0.85); // 雨天湿暗与真树叶同口径
   base=pc;
 } else if(tex_mode>14.5){ // 蕨:贴图均值(97,114,25)蓝通道极低,与树叶共用mode11的1.45x绿增益成荧光绿团(2026-12-25量化);降饱和向亮度+橄榄压暗对齐地面/树冠
   vec3 lc=texture(card,vuv).rgb;
   float win15=sstep(2.55,3.0,season);
   if(max(lc.r,max(lc.g,lc.b))<0.10+win15*0.08) discard; // 冬天蕨叶稀疏些,枯羽保留不全秃
   vec3 fc=pow(lc,vec3(1.15))*vec3(0.74,0.96,0.64); // 首版0.62/0.82/0.55近景偏暗平,回调一档
   float fl=dot(fc,vec3(0.35,0.45,0.2));
   base=mix(fc,vec3(fl)*vec3(0.92,1.0,0.72),0.32);
   float aut15=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   float patch15=texture(detail,wp.xz*0.05).g; // 低频斑块:同丛蕨秋色深浅不一,不整片一色
   vec3 autcol15=mix(vec3(1.02,0.52,0.20),vec3(0.88,0.64,0.26),patch15);
   base=mix(base,autcol15*fl*1.55,aut15*(0.45+0.35*patch15)); // 秋天转锈褐,旧版雪地/秋地仍夏日绿(2026-12-25同机位实证)
   base=mix(base,vec3(fl)*vec3(0.95,0.82,0.62),win15*0.78); // 冬天枯褐灰,不再雪地亮绿团
   base*=mix(vec3(1.0),vec3(0.52,0.61,0.56),rain*0.85); // 雨天蕨叶湿暗,与真树叶同口径
 } else if(tex_mode>13.5){ // 鱼:顶点色银绿,uv恒0;旧与草共用mode7吃0.45系数,拆分后保原色防雨暗误伤水下鱼(2026-12-25)
   base=vc*0.45;
 } else if(tex_mode>12.5){ // 真岩石(boulder/苔藓石/河底卵石):基色对齐地形岩石坡(~0.19),旧1.55远景惨白(2026-12-25实证)
   base=rock_finish(pow(texture(card,vuv).rgb,vec3(1.7))*vec3(0.74,0.77,0.84),wp,wn);
 } else if(tex_mode>11.5){ // Kenney卡通占位:平色须先线性化(pow2.2)再降饱和15%,旧pow1.15+降饱和38%经日光/ACES/gamma把棕木橙瓜全洗成浅粉(2026-12-25实证:柴堆224,203,179)
   vec3 kc=pow(texture(card,vuv).rgb,vec3(2.2))*0.75;
   float kg=dot(kc,vec3(0.35,0.45,0.2));
   base=mix(kc,vec3(kg),0.15);
   base*=0.90+0.20*texture(detail,vec2(wp.x+wp.y,wp.z-wp.y)*1.8).r; // 平色加细微颗粒,防塑料感
   base*=mix(vec3(1.0),vec3(0.54,0.57,0.61),rain*0.80); // 雨天木件湿暗,旧版篱笆/路牌雨中仍橙红抢眼
 } else if(tex_mode>10.5){ // 真树叶:贴图黑底=透明区,暗像素丢弃防黑碎片
   vec3 lc=texture(card,vuv).rgb;
   float win11=sstep(2.55,3.0,season);
   if(max(lc.r,max(lc.g,lc.b))<0.10+win11*0.20) discard; // 冬天落叶稀疏(抬暗像素门槛,如叶卡抬alpha门槛)
   base=pow(lc,vec3(1.15))*1.45*vec3(0.72,1.05,0.68);
   float lum11=dot(base,vec3(0.35,0.45,0.2));
   float aut11=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   float patch11=texture(detail,vec2(wp.x+wp.y*0.6,wp.z-wp.y*0.4)*0.035).g; // 低频斑块渐变,防整冠一色橙/格子拼布
   vec3 autcol11=mix(vec3(1.25,0.45,0.12),vec3(1.08,0.66,0.16),patch11);
   base=mix(base,autcol11*lum11*1.18,aut11*(0.68+0.28*patch11)); // 秋天橙黄斑驳;首版0.42+0.45patch只到橄榄黄不够橙,回调加强(2026-12-25同机位实证)
   base=mix(base,vec3(lum11)*vec3(0.84,0.79,0.70),win11*0.82); // 冬天残叶灰褐,不再雪地夏日绿冠
   base=mix(base,vec3(0.88,0.90,0.94),win11*sstep(0.35,0.85,normalize(wn).y)*0.35); // 朝上叶面薄积雪
   base*=mix(vec3(1.0),vec3(0.52,0.61,0.56),rain*0.85); // 雨天真树叶/蕨叶湿暗,与叶卡同口径
 } else if(tex_mode>9.5){
   base=pow(texture(card,vuv).rgb,vec3(1.35))*1.65; // 画布提亮
 } else if(tex_mode>8.5){ // 草丛/荨麻alpha卡(仅grass_medium_02/nettle两张.rgba):旧pow1.6x1.9成亮黄绿竖条且无雨湿/季节,雪地仍荧光绿(2026-12-25量化:草均值140,139,96/荨麻87,89,50)
   vec4 c=texture(card,vuv);
   float winter9=sstep(2.55,3.0,season);
   if(c.a<0.42+winter9*0.22) discard; // 冬天草丛稀疏,如叶卡
   base=pow(c.rgb,vec3(1.35))*vec3(1.02,1.18,0.82);
   float gl9=dot(base,vec3(0.35,0.45,0.2));
   base=mix(base,vec3(gl9)*vec3(0.92,1.0,0.72),0.18); // 向橄榄亮度降饱和
   float autumn9=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   base*=mix(vec3(1.0),vec3(1.18,0.82,0.42),autumn9*0.65); // 秋天转枯黄
   base=mix(base,vec3(gl9)*vec3(0.75,0.78,0.72),winter9*0.75); // 冬天灰橄榄枯草,不再雪地亮绿
   base*=mix(vec3(1.0),vec3(0.52,0.61,0.56),rain*0.85); // 雨天湿暗,与真树叶同口径
 } else if(tex_mode>7.5){
   // 第一视角刀/手走8.4/8.3:旧mode8 pow1.7x1.75把刃面洗成惨白、手惨白塑料(2026-12-25所有者实机裁决)
   float vm_knife=step(8.35,tex_mode)*step(tex_mode,8.45);
   float vm_hand=step(8.25,tex_mode)*step(tex_mode,8.35);
   float vm_dark=step(8.42,tex_mode)*step(tex_mode,8.45); // 8.44厨师刀刃面纹理近白,再压一档
   base=pow(texture(card,vuv).rgb,vec3(1.7-0.30*vm_knife-0.25*vm_hand))
        *mix(1.75,1.00,vm_knife)*mix(1.0,0.62,vm_hand);
   base*=mix(vec3(1.0),vec3(1.06,0.86,0.72),vm_hand); // 肤色压暗偏暖去塑料
   base*=mix(vec3(1.0),vec3(0.94,0.97,1.02),vm_knife); // 刃面冷钢,保留纹理明暗
   base*=mix(1.0,0.68,vm_dark);
   if(skin_on>0.5){ // DLC刀皮:宝石/金属涂装,保留原纹理明暗+闪点
     float lum=dot(base,vec3(0.35,0.45,0.2));
     float spark=step(0.985,texture(detail,vuv*14.0).g);
     base=mix(base,skin_tint*(0.35+1.5*lum),0.85)+spark*0.6;
   }
   if(sticker>0.5&&sticker_c.z>0.0){ // 贴纸:刃面本地坐标白底圆贴+图案(星/心/叶/太阳/浪)
     vec2 lp2=sticker_plane>0.5?lpos.zy:lpos.xy;
     vec2 sp=(lp2-sticker_c.xy)/max(sticker_c.z,0.001); float sr=length(sp);
     if(sr<1.0){
       vec3 scol=sticker<1.5?vec3(1.0,0.78,0.15):sticker<2.5?vec3(0.92,0.25,0.35)
                :sticker<3.5?vec3(0.25,0.75,0.35):sticker<4.5?vec3(1.0,0.55,0.15):vec3(0.20,0.55,0.95);
       float m=0.0; float a=atan(sp.y,sp.x);
       if(sticker<1.5) m=step(sr,0.55+0.35*cos(a*5.0));
       else if(sticker<2.5){vec2 hp=sp*vec2(1.15,1.25); hp.y+=0.15;
         float q=hp.x*hp.x+hp.y*hp.y-0.45; m=step(q*q*q-hp.x*hp.x*hp.y*hp.y*hp.y,0.0);}
       else if(sticker<3.5) m=step(abs(sp.x*0.8+sp.y*0.6),0.45)*step(abs(sp.y-sp.x*0.75),0.55);
       else if(sticker<4.5) m=max(step(sr,0.45),step(0.62,sr)*step(sr,0.95)*step(0.55,cos(a*8.0)));
       else m=step(abs(sp.y-0.35*sin(sp.x*4.0)),0.18)*step(abs(sp.x),0.85);
       base=mix(vec3(0.96,0.95,0.92),scol,m);
       base=mix(base,vec3(0.25),smoothstep(0.92,1.0,sr)*0.6);
     }
   }
 } else if(tex_mode>6.5){ // 程序草叶:顶点色绿草尖(0.30,0.48-0.70,0.14)G/R近2且无季节,荧光绿+雪地绿条主力(mode9仅约1k像素,2026-12-25同机位差分实证)
   base=vc*(0.42+0.62*vuv.y); // 草叶根暗尖亮(野花头同网格一并湿暗)
   float veg7=step(vc.r,vc.g)*step(vc.b,vc.g); // 绿草/三叶草/花茎;枯草r>g、野花头r或b占优
   float flower7=step(0.78,max(vc.r,max(vc.g,vc.b))); // 野花头vc max>=0.85,草叶<=0.70
   float lum7=dot(base,vec3(0.35,0.45,0.2));
   base=mix(base,vec3(lum7)*vec3(0.95,1.02,0.78),0.25*veg7); // 向橄榄亮度降饱和,抬蓝通道
   base*=mix(1.0,1.15,flower7); // 野花头补回尖部系数下调,夏日花色不变
   float autumn7=sstep(1.5,2.0,season)*(1.0-sstep(2.5,3.0,season));
   base*=mix(vec3(1.0),vec3(1.20,0.85,0.45),autumn7*0.60*veg7); // 秋天绿草转枯黄,枯草/花不动
   float winter7=sstep(2.55,3.0,season);
   base=mix(base,vec3(lum7)*vec3(0.80,0.82,0.76),winter7*mix(0.80,0.65,flower7)); // 冬天枯草灰橄榄、花头褪色,不再雪地绿条
   base*=mix(vec3(1.0),vec3(0.52,0.61,0.56),rain*0.85); // 雨天草叶湿暗偏冷,与真树叶同口径,旧版雨中草尖仍亮黄绿
 } else if(tex_mode>5.5){
   float rings=0.5+0.5*sin(lpos.x*90.0+lpos.z*14.0);
   base=mix(vec3(0.80,0.64,0.42),vec3(0.60,0.44,0.27),rings*0.65);
   base*=0.88+0.24*texture(detail,lpos.xz*10.0).r;
 } else if(tex_mode>4.5){
   // 年轮切面
   float r=length(lpos.xz);
   float rings=0.5+0.5*sin(r*160.0+sin(atan(lpos.z,lpos.x)*3.0)*1.5);
   base=mix(vec3(0.76,0.60,0.38),vec3(0.55,0.40,0.24),rings*0.7);
   base*=0.9+0.2*texture(detail,lpos.xz*8.0).r;
   if(r>0.30) base=mix(base,vec3(0.35,0.26,0.18),smoothstep(0.30,0.34,r)); // 树皮边
 } else if(tex_mode>3.5){
   // 肉：整块肌肉——大面积平滑瘦肉，几条宽脂肪纹，绝不细碎
   vec2 mp=(lpos.xz)*vec2(2.6,3.4)+meat_seed*17.0;
   // 低频大块起伏（两层平滑噪声，无细粒）
   float n1=texture(detail,mp*0.16).r;
   float n2=texture(detail,mp*0.055+3.7).g;
   float n3=texture(detail,vec2(mp.x*0.10,mp.y*0.028)+meat_seed).b; // 长纤维走向
   vec3 lean=mix(vec3(0.20,0.038,0.034),vec3(0.30,0.062,0.052),meat_quality);
   lean*=0.90+0.20*n2;                 // 大块明暗，不碎
   lean*=0.96+0.08*n3;                 // 纤维走向微光
   // 雪花：宽而稀的脂肪脉，好牛多几条、差牛几乎没有
   float vein=sin((mp.x*7.0+n1*5.0+meat_seed*9.0));
   float vein2=sin((mp.y*4.5-mp.x*2.5+n2*5.0+2.1));
   float marble=smoothstep(0.78-meat_quality*0.28,1.0-meat_quality*0.28,vein*0.6+vein2*0.4);
   marble*=0.35+0.65*meat_quality;
   vec3 fat=vec3(0.80,0.68,0.56);
   base=mix(lean,fat,marble*0.88);
   // 脂肪边：一侧一条完整的脂肪带（不是碎边）
   float side=smoothstep(0.10,0.30,lpos.x+ (n2-0.5)*0.05);
   base=mix(base,fat,side*(0.35+0.45*meat_quality));
   // 煎制：表面焦化（美拉德）+ 油光，cook 0生..1焦香
   float topf=smoothstep(0.2,0.9,normalize(wn).y);
   vec3 seared=mix(vec3(0.16,0.07,0.04),vec3(0.09,0.045,0.03),n2);
   base=mix(base,seared,meat_cook*topf*0.92);
   base=mix(base,seared*0.8,meat_cook*(1.0-topf)*0.45);
   // 盐粒：稀疏、粒径大小不一（撒盐后才有）
   if(normalize(wn).y>0.55&&meat_salt>0.01){
     vec2 cell=floor(wp.xz*150.0);
     float h=fract(sin(dot(cell+meat_seed,vec2(127.1,311.7)))*43758.5453);
     vec2 f=fract(wp.xz*150.0)-0.5;
     float grain_r=mix(0.10,0.42,fract(h*7.31));
     float salt=step(length(f),grain_r)*step(1.0-0.035*meat_salt,h);
     base=mix(base,vec3(0.98,0.97,0.94),salt*0.92);
   }
   if(meat_cut>0.5&&abs(normalize(wn).x)>0.7){
     base=mix(base*1.10,fat,marble*0.35); // 切面
   }
 } else if(tex_mode>2.5){
   base=rock_finish(texture(t_rock,wp.xz*0.22+wp.yy*0.13).rgb*vec3(0.44,0.46,0.50),wp,wn); // 程序石基色对齐地形岩石坡0.44口径,旧0.68远景偏白(2026-12-25量化:雾100m仅2%,真凶是基色)
 } else {
   float d1=texture(detail,vuv).r;
   float d2=texture(detail,vuv*0.23).g;
   base*=0.72+0.55*d1;
   base*=0.85+0.3*d2;
 }
 vec3 n=normalize(wn);
 if(((tex_mode>10.5&&tex_mode<13.5)||(tex_mode>14.5&&tex_mode<15.5))&&!gl_FrontFacing)n=-n; // 蕨15同叶卡翻面,鱼14不入 // 上界防鱼mode14误入叶/岩旧分支
 if(tex_mode>0.5&&tex_mode<1.5){
   vec3 tn=texture(t_grass_n,wp.xz*0.14).rgb*2.0-1.0;
   n=normalize(n+vec3(tn.x,0.0,tn.y)*0.20*g_hfade); // 法线强度0.55时mip模糊成大块柔光斑按瓦片重复(2026-12-25截图实证),压到0.20并随距离淡出
 } else if(tex_mode>1.5&&tex_mode<2.5){
   vec3 tn=texture(t_bark_n,vuv*vec2(2.0,3.0)).rgb*2.0-1.0;
   n=normalize(n+vec3(tn.x,tn.y*0.4,tn.x*0.6)*0.5);
 } else if((tex_mode>2.5&&tex_mode<3.5)||(tex_mode>12.5&&tex_mode<13.5)){ // 岩石法线只给程序石/真岩石,旧写法>2.5误伤树叶/工具/Kenney;程序石弱扰动保棱面
   vec3 tn=texture(t_rock_n,wp.xz*0.22+wp.yy*0.13).rgb*2.0-1.0;
   n=normalize(n+vec3(tn.x,0.0,tn.y)*((tex_mode>12.5&&tex_mode<13.5)?0.6:0.25));
 }
 float ndl=max(dot(n,-sun_dir),0.0);
 if(alpha_mode>0.5||(tex_mode>10.5&&tex_mode<13.5)||(tex_mode>14.5&&tex_mode<15.5)){
   vec3 vv=normalize(cam-wp);
   float back=pow(max(dot(vv,sun_dir),0.0),3.0);
   ndl+=back*0.85; // 阳光透过树叶
 }
 float sh=shadow();
 vec3 hemi=mix(vec3(0.07,0.06,0.045),vec3(0.16,0.20,0.26),n.y*0.5+0.5)*mix(0.13,1.0,day_f);
 if(alpha_mode>0.5||(tex_mode>10.5&&tex_mode<13.5)||(tex_mode>14.5&&tex_mode<15.5)){ // 树叶:包裹光+弱自阴影,防黑碎片(岩13沿用旧观感,鱼14不入)
   ndl=0.35+0.65*ndl; sh*=0.35; hemi*=1.35;
 }
 vec3 col=base*(hemi+sun_col*ndl*(1.0-sh*0.85));
 vec3 v=normalize(cam-wp);
 float spec=pow(max(dot(reflect(sun_dir,n),v),0.0),42.0)*0.10*(1.0-sh)*mix(1.0,0.10+0.25*g_hfade,step(0.5,tex_mode)*step(tex_mode,1.5)); // 草地近无高光,防法线高光斑
 if((tex_mode>12.5&&tex_mode<13.5)||(tex_mode>2.5&&tex_mode<3.5)) // 干岩粗糙面高光压到0.3(远处小石白点),湿岩面近水线反光保留抬升
   spec*=0.30+2.2*sstep(0.55,-0.55,wp.y)*sstep(13.0,9.0,abs(wp.z-55.0*sin(wp.x/90.0)));
 spec*=1.0+rain*2.6*sstep(0.2,0.9,n.y)*step(0.5,tex_mode)*(1.0-step(1.5,tex_mode)+step(2.5,tex_mode)*step(tex_mode,3.5)+step(12.5,tex_mode)*(1.0-step(13.5,tex_mode))); // 雨天湿面反光(地面/岩石朝上面,鱼14不入)
 if(alpha_mode>0.5||(tex_mode>10.5&&tex_mode<11.5)||(tex_mode>14.5&&tex_mode<15.5))spec*=1.0+rain*2.0; // 湿叶面反光
 if(tex_mode>6.5&&tex_mode<7.5)spec*=1.0+rain*1.6; // 湿草叶微反光(鱼已拆mode14不受影响)
 if(tex_mode>1.5&&tex_mode<2.5)spec*=1.0+rain*1.2; // 湿树皮微反光
 col+=sun_col*spec;
 // 营火点光源（闪烁）
 vec3 fd=fire_pos-wp; float fdist=length(fd);
 float fatt=fire_flicker/(0.90+fdist*fdist*0.22);
 float fwrap=clamp((dot(n,fd/max(fdist,0.001))+0.35)/1.35,0.0,1.0);
 col+=base*vec3(1.0,0.52,0.20)*fwrap*fatt*1.8;
 if(tex_mode>0.5&&tex_mode<1.5){
   float ember_r=length(wp.xz-fire_pos.xz);
   float esp=texture(detail,wp.xz*3.1).r;
   float ember=(1.0-sstep(0.12,0.60,ember_r))*smoothstep(0.60,0.92,esp);
   col+=vec3(1.0,0.30,0.045)*ember*(0.30+0.40*fire_flicker);
 }
 float riverband=sstep(11.0,7.5,abs(wp.z-55.0*sin(wp.x/90.0))); // 只认河道带:干地洼地(y<-0.45)曾被误染青+焦散网格斑(2026-12-25实证)
 if(wp.y<-0.45&&riverband>0.01){ // 河底焦散光斑+水深染色
   vec2 cp=wp.xz*3.1;
   float ca=sin(cp.x+time*1.4)*sin(cp.y-time*1.1)
           +sin((cp.x+cp.y)*0.7+time*0.9);
   ca=pow(clamp(ca*0.34+0.5,0.0,1.0),3.0);
   float depth=clamp((-0.55-wp.y)/1.9,0.0,1.0);
   col=mix(col,vec3(0.05,0.20,0.20)*mix(0.08,1.0,day_f),depth*0.55*riverband); // 河床染色随昼夜,防夜里亮青
   col+=vec3(0.55,0.75,0.70)*ca*0.15*(1.0-depth*0.6)*day_f*riverband;
 }
 float dist=length(cam-wp);
 float f=1.0-exp(-fog_den*fog_den*dist*dist);
 col=mix(col,fog_col,clamp(f,0.0,1.0));
 if(ghost>0.5)col=mix(col,ghost>1.5?vec3(0.9,0.15,0.1):vec3(0.2,0.9,0.35),0.55);
 frag=vec4(pow(aces(col*0.92),vec3(0.4545)),ghost>0.5?0.55:1.0);
})";
static const char* VS_DEPTH=R"(#version 330 core
layout(location=0) in vec3 pos; layout(location=3) in vec2 uv;
uniform mat4 vp; out vec2 vuv;
void main(){vuv=uv;gl_Position=vp*vec4(pos,1.0);})";
static const char* FS_DEPTH=R"(#version 330 core
in vec2 vuv; uniform sampler2D card; uniform float alpha_mode;
void main(){ if(alpha_mode>0.5 && texture(card,vuv).a<0.45) discard; })";
static const char* VS_SKY=R"(#version 330 core
layout(location=0) in vec3 pos; uniform mat4 vp; out vec3 dir;
void main(){dir=pos; vec4 p=vp*vec4(pos,1.0); gl_Position=p.xyww;})";
static const char* FS_SKY=R"(#version 330 core
in vec3 dir; uniform vec3 sun_dir; uniform float time; uniform float day_f; uniform vec3 fog_col; uniform float rain;
out vec4 frag;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);}
float fbm(vec2 p){float s=0.0,a=0.5;for(int i=0;i<5;i++){s+=a*noise(p);p*=2.07;a*=0.5;}return s;}
vec3 aces(vec3 x){return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0);}
void main(){
 vec3 d=normalize(dir);
 float h=max(d.y,0.0);
 vec3 day_col=mix(vec3(0.58,0.70,0.84),vec3(0.10,0.30,0.62),pow(h,0.55));
 vec3 over_col=mix(vec3(0.42,0.45,0.48),vec3(0.20,0.22,0.25),pow(h,0.5)); // 雨天阴云:灰暗低饱和
 day_col=mix(day_col,over_col,rain*0.92);
 vec3 night_col=mix(vec3(0.035,0.05,0.09),vec3(0.008,0.014,0.035),pow(h,0.6));
 vec3 col=mix(night_col,day_col,day_f);
 col=mix(fog_col,col,smoothstep(-0.02,0.12,d.y));
 // 真实星空：银河带+星等分布+星色+大气消光
 if(day_f<0.6){
   float night=smoothstep(0.6,0.15,day_f)*(1.0-rain); // 雨夜云层遮星
   // 银河带：银道面法线
   vec3 gn=normalize(vec3(0.55,0.35,0.76));
   float band=exp(-pow(dot(d,gn)*3.6,2.0)); // 带宽收窄,防整片灰亮
   vec2 mp=vec2(atan(d.z,d.x)*3.0,d.y*4.0);
   float neb=fbm(mp*2.2+7.0)*0.6+fbm(mp*5.5+2.0)*0.4;
   vec3 milky=mix(vec3(0.10,0.11,0.16),vec3(0.42,0.40,0.38),neb);
   milky+=vec3(0.10,0.07,0.04)*pow(neb,3.0); // 银心暖色
   float mext=pow(smoothstep(0.0,0.42,d.y),1.5); // 大气消光:近地平银河几乎不可见,天顶保留
   col+=milky*band*night*mext*0.34;
   // 星星：三层星等，亮星少而大、暗星多而小，颜色蓝白到暖黄
   for(int layer=0;layer<3;layer++){
     float scale=layer==0?38.0:(layer==1?75.0:150.0);
     vec2 sp=d.xz/(abs(d.y)+0.42)*scale+float(layer)*17.0;
     vec2 cell=floor(sp);
     float h=hash(cell+float(layer)*31.0);
     float thresh=layer==0?0.985:(layer==1?0.978:0.965);
     if(h>thresh){
       vec2 f=fract(sp)-0.5;
       float mag=(h-thresh)/(1.0-thresh); // 0暗 1亮
       float r=mix(0.03,0.16,mag*mag)*(layer==0?1.4:1.0);
       float star=smoothstep(r,0.0,length(f));
       float tw=0.82+0.18*sin(time*(1.5+h*3.0)+h*60.0);
       vec3 scol=mix(vec3(0.72,0.82,1.0),vec3(1.0,0.86,0.66),fract(h*13.7));
       float extinct=smoothstep(0.0,0.30,d.y); // 地平线消光
       col+=scol*star*tw*night*extinct*(0.18+mag*1.1);
     }
   }
 }
 float sd=max(dot(d,-sun_dir),0.0);
 col+=vec3(1.0,0.85,0.6)*(pow(sd,350.0)*3.0*mix(0.30,1.0,day_f)+pow(sd,8.0)*0.18*mix(0.05,1.0,day_f))*(1.0-0.92*rain); // 夜为月轮+弱晕 // 雨天日轮隐入云层
 if(d.y>0.015){
   vec2 cuv=d.xz/(d.y+0.18)*1.4+vec2(time*0.004,time*0.0015);
   float c=fbm(cuv);
   float cov=smoothstep(mix(0.52,0.30,rain),mix(0.78,0.55,rain),c)*smoothstep(0.015,0.14,d.y); // 雨天云盖满
   vec3 cloud=mix(vec3(0.62,0.66,0.72),vec3(1.05,1.03,1.0),smoothstep(0.5,0.9,c));
   cloud=mix(cloud,mix(vec3(0.16,0.17,0.19),vec3(0.38,0.40,0.43),smoothstep(0.35,0.85,c)),rain); // 雨云压暗
   vec3 cloud_night=mix(vec3(0.020,0.026,0.045),vec3(0.045,0.055,0.085),smoothstep(0.5,0.9,c)); // 夜云锚定夜空环境光,防黑洞/灰盖星
   cloud=mix(cloud_night,cloud,day_f);
   col=mix(col,cloud,cov*mix(0.85,0.97,rain));
 }
 frag=vec4(pow(aces(col*0.92),vec3(0.4545)),1.0);
})";
static const char* VS_WATER=R"(#version 330 core
layout(location=0) in vec3 pos; uniform mat4 vp; out vec3 wp;
void main(){wp=pos;gl_Position=vp*vec4(pos,1.0);})";
static const char* FS_WATER=R"(#version 330 core
in vec3 wp; uniform vec3 cam; uniform vec3 sun_dir; uniform float time;
uniform sampler2D scene; uniform vec2 res;
uniform vec3 fog_col; uniform float fog_den; uniform float season; uniform float day_f;
out vec4 frag;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);}
vec3 aces(vec3 x){return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0);}
void main(){
 vec2 p=wp.xz*0.55;
 float e=0.08;
 float h0=noise(p+vec2(time*0.22,time*0.13))+0.6*noise(p*2.7-vec2(time*0.31,0.0));
 float hx=noise(p+vec2(e,0.0)+vec2(time*0.22,time*0.13))+0.6*noise((p+vec2(e,0.0))*2.7-vec2(time*0.31,0.0));
 float hz=noise(p+vec2(0.0,e)+vec2(time*0.22,time*0.13))+0.6*noise((p+vec2(0.0,e))*2.7-vec2(time*0.31,0.0));
 vec3 n=normalize(vec3((h0-hx)*1.4,1.0,(h0-hz)*1.4));
 vec3 v=normalize(cam-wp);
 float fres=pow(1.0-max(dot(n,v),0.0),3.0);
 vec3 deep=vec3(0.008,0.055,0.075);
 vec3 sky=vec3(0.20,0.38,0.55);
 vec3 col=mix(deep,sky,0.25+0.65*fres);
 // 屏幕空间反射：镜像采样已渲染场景（树/天空倒影），波纹扰动
 vec2 suv=gl_FragCoord.xy/res;
 vec2 ruv=vec2(suv.x+n.x*0.045,1.0-suv.y+n.z*0.045);
 ruv=clamp(ruv,vec2(0.002),vec2(0.998));
 vec3 refl=texture(scene,ruv).rgb;
 refl=pow(refl,vec3(2.2)); // 回到线性再参与混合
 col=mix(col,refl*0.70,clamp(0.06+0.42*fres,0.0,0.55));
 float spec=pow(max(dot(reflect(sun_dir,n),v),0.0),180.0);
 col+=vec3(1.0,0.88,0.66)*spec*1.6;
 float dist=length(cam-wp);
 float f=1.0-exp(-fog_den*fog_den*dist*dist);
 col=mix(col,fog_col,clamp(f,0.0,1.0));
 float ice=clamp((season-2.55)/0.45,0.0,1.0);
 col=mix(col,vec3(0.78,0.86,0.92),ice*0.85);
 // 岸边泡沫+岸线侵蚀:边缘距离叠噪声与缓拍岸,防直白带/水面直边切草石
 float rz=55.0*sin(wp.x/90.0);
 float rd=abs(wp.z-rz);
 float edge=rd+(noise(wp.xz*0.85)-0.5)*2.4+sin(time*0.8+wp.x*0.35)*0.16;
 float shore_fade=1.0-smoothstep(8.6,10.0,edge);
 float foam_n=noise(wp.xz*2.3+vec2(time*0.7,0.0))*0.6+noise(wp.xz*5.1-vec2(time*0.5,0.0))*0.4;
 float foam=smoothstep(8.0,9.3,edge)*(1.0-smoothstep(9.2,10.0,edge))
           *smoothstep(0.55,0.85,foam_n)*(1.0-ice);
 col=mix(col,vec3(0.92,0.96,0.97),clamp(foam*0.38,0.0,0.30));
 // 流向条纹(沿河x向流动)
 float streak=noise(vec2(wp.x*0.35-time*0.9,wp.z*2.6));
 col+=vec3(0.05,0.07,0.07)*smoothstep(0.62,0.92,streak);
 col*=mix(0.16,1.0,day_f); // 夜暗化须在泡沫/冰面/流纹之后,否则夜里水面亮青
 float alpha=mix(0.86,0.97,clamp(fres*1.6,0.0,1.0)); // 俯看微透河底,掠射反射
 alpha=max(alpha,clamp(foam,0.0,0.9))*shore_fade; // 岸线渐隐露湿沙,冰面同理不恢复直边
 frag=vec4(pow(aces(col*0.92),vec3(0.4545)),mix(alpha,0.97*shore_fade,ice));
})";

static const char* VS_PART=R"(#version 330 core
uniform mat4 vp; uniform vec3 cam; uniform float time; uniform float season; uniform float rain;
out float vhash; out float vseason; out float vrain; out float vfade; out float vrand;
float hash(float n){return fract(sin(n)*43758.5453);}
void main(){
 float id=float(gl_VertexID);
 float h1=hash(id*1.37),h2=hash(id*2.11),h3=hash(id*3.71),h4=hash(id*5.13),h5=hash(id*7.97);
 float fall=mix(mix(0.55,1.5,step(2.5,season)),9.0,rain); // 雪慢落叶快,雨丝疾落
 float y=mod(h2*22.0-time*fall*(0.6+h4*0.7),22.0);
 float area=mix(56.0,38.0,rain),sway=1.6*(1.0-rain);
 vec3 p=cam+vec3((h1-0.5)*area+sin(time*0.9+id)*sway,
                 y-2.0,
                 (h3-0.5)*area+cos(time*0.7+id*1.3)*sway);
 vhash=h4; vseason=season; vrain=rain; vrand=h5;
 gl_Position=vp*vec4(p,1.0);
 float dist=length(p-cam);
 // 雨丝逐滴长短不一;远处淡入雨雾,贴镜头(<1.2m)不糊成白片
 float len=mix(160.0,mix(230.0,390.0,h5),rain);
 vfade=mix(1.0,clamp(1.18-dist/30.0,0.10,1.0)*smoothstep(0.35,1.4,dist),rain);
 gl_PointSize=clamp(len/max(dist,1.0),1.5,mix(7.0,19.0,rain));
})";
static const char* FS_PART=R"(#version 330 core
in float vhash; in float vseason; in float vrain; in float vfade; in float vrand; out vec4 frag;
void main(){
 vec2 c=gl_PointCoord-0.5;
 if(vrain>0.01){ // 雨丝:细软边微斜条,密度随雨量(hash门控),不画花瓣落叶
   if(vhash>vrain) discard;
   float x=c.x+c.y*0.16; // 风斜:点精灵内切变,旧版全竖直等宽白短线像纸屑
   float core=1.0-smoothstep(0.0,0.065,abs(x)); // 半宽6.5%点径+软边(旧版10%硬边;首版5%+低alpha过淡看不见雨,已回调)
   float tail=mix(0.22,1.0,c.y+0.5); // 上端拖尾淡、下端雨头实(gl_PointCoord y向下)
   float ends=smoothstep(0.50,0.20,abs(c.y)); // 两端收尖,不再方头
   float a=0.85*core*tail*ends*vfade*(0.55+0.45*vrand); // 逐滴透明度不一
   if(a<0.008) discard;
   frag=vec4(vec3(0.70,0.78,0.88),a); return; } // 蓝灰不近白,压进雨天灰调
 if(dot(c,c)>0.25) discard;
 vec3 petal=vec3(0.96,0.74,0.82);
 vec3 leaf=mix(vec3(0.85,0.42,0.12),vec3(0.92,0.66,0.20),vhash);
 vec3 snow=vec3(0.97,0.98,1.0);
 vec3 col=petal;
 col=mix(col,leaf,smoothstep(1.4,1.9,vseason));
 col=mix(col,snow,smoothstep(2.5,2.9,vseason));
 float summer=smoothstep(0.6,1.0,vseason)*(1.0-smoothstep(1.4,1.8,vseason));
 float a=0.9*(1.0-summer*0.985); // 夏天几乎不飘
 frag=vec4(col,a);
})";
static const char* VS_UI=R"(#version 330 core
out vec2 uv;
void main(){
 vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
 uv=p; gl_Position=vec4(p*2.0-1.0,0.0,1.0);
})";
static const char* FS_UI=R"(#version 330 core
in vec2 uv; uniform float aspect; uniform float fade; out vec4 frag;
float sd_circle(vec2 p,vec2 c,float r){return length((p-c)*vec2(aspect,1.0))-r;}
float sd_box(vec2 p,vec2 c,vec2 b){
 vec2 q=abs((p-c)*vec2(aspect,1.0))-b;
 return length(max(q,0.0))+min(max(q.x,q.y),0.0);
}
float sd_seg(vec2 p,vec2 a,vec2 b){
 vec2 pa=(p-a)*vec2(aspect,1.0),ba=(b-a)*vec2(aspect,1.0);
 float h=clamp(dot(pa,ba)/dot(ba,ba),0.0,1.0);
 return length(pa-ba*h);
}
// 印记：深色凹刻 + 下方一像素高光，像刻在按钮上
vec4 engrave(float d){
 float body=smoothstep(0.0035,0.0,d);
 float hl=smoothstep(0.0035,0.0,d-0.0045)-body;
 return vec4(vec3(0.08),body*0.62)+vec4(vec3(1.0),max(hl,0.0)*0.35);
}
void main(){
 vec3 col=vec3(1.0); float alpha=0.0;
 // 左摇杆底盘+摇杆头
 alpha=max(alpha,smoothstep(0.105,0.097,-sd_circle(uv,vec2(0.14,0.20),0.0))*0.0
   +smoothstep(0.008,0.0,sd_circle(uv,vec2(0.14,0.20),0.105))*0.16);
 alpha=max(alpha,smoothstep(0.004,0.0,abs(sd_circle(uv,vec2(0.14,0.20),0.105)))*0.55);
 alpha=max(alpha,smoothstep(0.008,0.0,sd_circle(uv,vec2(0.165,0.235),0.045))*0.45);
 // 右按钮
 alpha=max(alpha,smoothstep(0.008,0.0,sd_circle(uv,vec2(0.885,0.20),0.062))*0.30);
 alpha=max(alpha,smoothstep(0.004,0.0,abs(sd_circle(uv,vec2(0.885,0.20),0.062)))*0.6);
 alpha=max(alpha,smoothstep(0.008,0.0,sd_circle(uv,vec2(0.795,0.30),0.045))*0.30);
 alpha=max(alpha,smoothstep(0.004,0.0,abs(sd_circle(uv,vec2(0.795,0.30),0.045)))*0.6);
 alpha=max(alpha,smoothstep(0.008,0.0,sd_circle(uv,vec2(0.93,0.36),0.038))*0.26);
 alpha=max(alpha,smoothstep(0.004,0.0,abs(sd_circle(uv,vec2(0.93,0.36),0.038)))*0.55);
 vec4 ink=vec4(0.0);
 // 摇杆方向印记：上下左右小三角箭头
 vec2 jc=vec2(0.14,0.20);
 ink+=engrave(sd_seg(uv,jc+vec2(-0.012,0.072),jc+vec2(0.0,0.088))-0.0035);
 ink+=engrave(sd_seg(uv,jc+vec2(0.012,0.072),jc+vec2(0.0,0.088))-0.0035);
 ink+=engrave(sd_seg(uv,jc+vec2(-0.012,-0.072),jc+vec2(0.0,-0.088))-0.0035);
 ink+=engrave(sd_seg(uv,jc+vec2(0.012,-0.072),jc+vec2(0.0,-0.088))-0.0035);
 ink+=engrave(sd_seg(uv,jc+vec2(-0.045,-0.012),jc+vec2(-0.062,0.0))-0.0035);
 ink+=engrave(sd_seg(uv,jc+vec2(-0.045,0.012),jc+vec2(-0.062,0.0))-0.0035);
 ink+=engrave(sd_seg(uv,jc+vec2(0.045,-0.012),jc+vec2(0.062,0.0))-0.0035);
 ink+=engrave(sd_seg(uv,jc+vec2(0.045,0.012),jc+vec2(0.062,0.0))-0.0035);
 // 跳跃按钮：上箭头印记
 vec2 bc=vec2(0.885,0.20);
 ink+=engrave(sd_seg(uv,bc+vec2(0,-0.030),bc+vec2(0,0.032))-0.0045);
 ink+=engrave(sd_seg(uv,bc+vec2(-0.020,0.012),bc+vec2(0,0.034))-0.0045);
 ink+=engrave(sd_seg(uv,bc+vec2(0.020,0.012),bc+vec2(0,0.034))-0.0045);
 // 互动按钮：手掌印记（掌心圆+四指）
 vec2 hc=vec2(0.795,0.30);
 ink+=engrave(sd_circle(uv,hc+vec2(0,-0.010),0.013));
 for(int i=0;i<4;i++){
   float fx=-0.0135+float(i)*0.009;
   ink+=engrave(sd_seg(uv,hc+vec2(fx,0.002),hc+vec2(fx,0.020))-0.0032);
 }
 ink+=engrave(sd_seg(uv,hc+vec2(0.016,-0.012),hc+vec2(0.024,0.002))-0.0032);
 // 背包按钮：包身+翻盖印记
 vec2 pc=vec2(0.93,0.36);
 ink+=engrave(abs(sd_box(uv,pc,vec2(0.016,0.019)))-0.0032);
 ink+=engrave(sd_seg(uv,pc+vec2(-0.016,0.006),pc+vec2(0.016,0.006))-0.0032);
 ink+=engrave(sd_circle(uv,pc+vec2(0,0.0),0.0035));
 if(alpha<0.01&&ink.a<0.01) discard;
 col=mix(col,ink.rgb,clamp(ink.a,0.0,1.0));
 alpha=max(alpha,clamp(ink.a,0.0,1.0));
 frag=vec4(col,alpha*fade);
})";
static const char* FS_BLIT=R"(#version 330 core
in vec2 uv; uniform sampler2D scene; uniform vec2 texel; uniform float bloom_k; uniform float sharp_k; out vec4 frag;
void main(){
 vec3 c=texture(scene,uv).rgb;
 // 放大锐化（超分占位：MetalFX/DLSS 以后接这里）
 vec3 blur=(texture(scene,uv+vec2(texel.x,0)).rgb+texture(scene,uv-vec2(texel.x,0)).rgb
           +texture(scene,uv+vec2(0,texel.y)).rgb+texture(scene,uv-vec2(0,texel.y)).rgb)*0.25;
 c=c+(c-blur)*sharp_k; // 锐化过强放大地面贴图爬行感
 // Bloom：多抽头亮部泛光（低功耗版，无额外缓冲）
 vec3 bloom=vec3(0.0);
 for(int i=0;i<8;i++){
   float a=float(i)*0.785398;
   vec2 off=vec2(cos(a),sin(a))*texel*6.0;
   vec3 s1=texture(scene,uv+off).rgb;
   vec3 s2=texture(scene,uv+off*2.3).rgb;
   bloom+=max(s1-0.88,0.0)+max(s2-0.88,0.0)*0.6; // 阈值0.72时亮地面整片泛光吹白(实机白地),只留真高光
 }
 c+=bloom/8.0*bloom_k;
 // 轻微暗角
 float d=distance(uv,vec2(0.5));
 c*=1.0-smoothstep(0.55,0.95,d)*0.28;
 frag=vec4(c,1.0);
})";

static const char* VS_TEXT=R"(#version 330 core
layout(location=0) in vec2 p; layout(location=1) in vec2 uv; uniform vec2 off; out vec2 vuv;
void main(){vuv=uv;gl_Position=vec4(p+off,0.0,1.0);})";
static const char* FS_TEXT=R"(#version 330 core
in vec2 vuv; uniform sampler2D atlas; uniform vec4 col; out vec4 frag;
void main(){float a=texture(atlas,vuv).r;frag=vec4(col.rgb,col.a*a);})";
static const char* FS_MENU=R"(#version 330 core
in vec2 uv; uniform sampler2D bg;
uniform vec4 rect,col,col2,bcol,prm,bgx; uniform float aspect,time;
out vec4 frag;
float hash21(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float sd_rbox(vec2 p,vec2 c,vec2 b,float r){
 vec2 q=abs((p-c)*vec2(aspect,1.0))-(b*vec2(aspect,1.0)-r);
 return length(max(q,0.0))+min(max(q.x,q.y),0.0)-r;}
float sd_seg(vec2 p,vec2 a,vec2 b){
 vec2 pa=p-a,ba=b-a;float h=clamp(dot(pa,ba)/dot(ba,ba),0.0,1.0);
 return length(pa-ba*h);}
void main(){
 float mode=prm.z;
 if(mode<0.5){ // 全屏主视觉:引擎自渲染河湾黄昏 + Ken Burns + 渐变压暗 + 光尘
  vec2 q=uv-0.5; float img=1.7778;
  if(aspect>img)q.y*=img/aspect; else q.x*=aspect/img;
  vec2 buv=q/bgx.x+vec2(bgx.y,bgx.z)+0.5;
  vec3 c=texture(bg,clamp(buv,0.001,0.999)).rgb;
  c*=1.0-bgx.w;
  c*=1.0-0.34*smoothstep(0.70,1.0,uv.y);          // 顶部压暗衬标题
  c*=1.0-0.52*smoothstep(0.40,0.0,uv.y);          // 底部压暗衬状态/进度
  c*=1.0-0.20*smoothstep(0.45,0.0,uv.x)*smoothstep(0.55,1.0,uv.y);
  vec2 dv=(uv-0.5)*vec2(1.15,1.35);
  c*=1.0-0.28*smoothstep(0.35,0.95,length(dv));   // 暗角
  for(int i=0;i<2;i++){                            // 飘浮光尘(两层,极淡)
   float fi=float(i);
   vec2 gp=uv*vec2(13.0+fi*7.0,8.0+fi*4.0)
          +vec2(time*0.010*(fi+1.0),-time*0.014*(fi+1.0));
   vec2 cell=floor(gp); float h=hash21(cell+fi*17.0);
   vec2 f=fract(gp)-0.5-vec2(h-0.5,fract(h*7.3)-0.5)*0.55;
   float tw=0.5+0.5*sin(time*(0.5+h)+h*40.0);
   float a=smoothstep(0.055,0.0,length(f))*step(0.70,h)*0.10*tw
          *smoothstep(0.04,0.32,uv.y);
   c+=vec3(1.0,0.92,0.74)*a;
  }
  frag=vec4(c,1.0); return;
 }
 vec2 c0=(rect.xy+rect.zw)*0.5, half_=(rect.zw-rect.xy)*0.5;
 float sd=sd_rbox(uv,c0,half_,prm.x);
 float aa=0.0016;
 float alpha=smoothstep(aa,-aa,sd);
 if(alpha<=0.001)discard;
 vec2 local=(uv-rect.xy)/max(rect.zw-rect.xy,vec2(0.0001));
 vec4 c=mix(col2,col,clamp(local.y,0.0,1.0));     // 纵向渐变(col上 col2下)
 if(mode>1.5&&mode<2.5){                           // 选角卡:柔光+优雅剪影(无真角色模型,不冒充)
  float ra=(rect.z-rect.x)*aspect/max(rect.w-rect.y,0.0001);
  vec2 lp=vec2((local.x-0.5)*ra+0.5,local.y);
  float glow=exp(-pow(length((lp-vec2(0.5,0.68))*vec2(1.0,1.12)),2.0)*6.5);
  float sel=mod(prm.w,2.0);
  c.rgb+=bcol.rgb*glow*(0.22+0.28*sel);
  float head=length(lp-vec2(0.5,0.69))-0.134;
  float sil; float hair_sd=1.0;
  if(prm.w>1.5){                                   // 女生:长发垂肩+裙摆宽肩
   float hair=sd_seg(lp,vec2(0.5,0.72),vec2(0.5,0.38))
             -mix(0.112,0.175,smoothstep(0.72,0.38,lp.y));
   vec2 q=(lp-vec2(0.5,0.02))/vec2(0.38,0.44);
   float dress=(length(q)-1.0)*0.34;
   sil=min(min(head,hair),dress);
  }else{                                           // 男生:短发盖+宽肩
   float hair=max(length(lp-vec2(0.5,0.725))-0.140,0.700-lp.y); hair_sd=hair;
   float neck=sd_seg(lp,vec2(0.5,0.64),vec2(0.5,0.40))-0.078;
   vec2 q=(lp-vec2(0.5,0.14))/vec2(0.36,0.38);
   float sh=(length(q)-1.0)*0.34;
   sil=min(min(head,hair),min(neck,sh));
  }
  float body=smoothstep(0.014,-0.014,sil);
  body*=mix(0.22,1.0,smoothstep(0.02,0.30,local.y)); // 下缘溶入卡面衬标签
  float rim=smoothstep(0.022,0.0,abs(sil))*(0.18+0.62*sel);
  vec3 silcol=mix(vec3(0.055,0.095,0.080),vec3(0.15,0.22,0.18),local.y)
             +bcol.rgb*rim*0.5;
  c.rgb=mix(c.rgb,silcol,body);
  vec2 fq=(lp-vec2(0.5,0.675))/vec2(0.096,0.122);   // 面部柔光,剪影读成人像
  float face=smoothstep(1.0,0.70,length(fq));
  vec3 skin=mix(vec3(0.30,0.22,0.17),vec3(0.46,0.35,0.27),local.y);
  c.rgb=mix(c.rgb,skin,face*0.42*body);
  c.rgb=mix(c.rgb,silcol,smoothstep(0.010,-0.010,hair_sd)*0.92); // 男生发盖压回
  c.a=max(c.a,body*0.94);
 }
 if(mode>2.5){                                     // 分隔线:两端渐隐
  float a=pow(sin(3.14159*clamp(local.x,0.0,1.0)),1.4)
         *sin(3.14159*clamp(local.y,0.0,1.0));
  frag=vec4(col.rgb,col.a*a); return;
 }
 if(prm.y>0.0){                                    // 细边框
  float band=smoothstep(aa,-aa,abs(sd+prm.y*0.5)-prm.y*0.5);
  c.rgb=mix(c.rgb,bcol.rgb,band*bcol.a);
  c.a=max(c.a,band*bcol.a);
 }
 frag=vec4(c.rgb,alpha*c.a);
})";

static const char* VS_FIRE=R"(#version 330 core
uniform mat4 vp; uniform vec3 fire_pos; uniform float time; uniform float spark;
out float vlife; out float vhash;
float hash(float n){return fract(sin(n)*43758.5453);}
void main(){
 float id=float(gl_VertexID);
 float h1=hash(id*1.37),h2=hash(id*2.11),h3=hash(id*3.71);
 float life=fract(time*mix(0.55+h2*0.5,0.22+h2*0.2,spark)+h1);
 vlife=life; vhash=h3;
 float ang=h1*6.2831+life*2.2*(h3-0.5);
 float rad=0.34*(1.0-life)*(0.4+h2*0.6);
 vec3 p=fire_pos+vec3(cos(ang)*rad*(1.0+spark*life*2.4),life*mix(1.15*(0.78+h2*0.5),2.6,spark),sin(ang)*rad*(1.0+spark*life*2.4));
 float lean=(1.0-spark)*life*life;p.x+=sin(time*2.3+h1*17.0)*0.14*lean+sin(time*3.0+id)*0.05*life;p.z+=cos(time*1.9+h3*23.0)*0.10*lean;
 gl_Position=vp*vec4(p,1.0);
 gl_PointSize=mix(mix(34.0,7.0,life),3.2, spark)*(0.7+h3*0.6);
})";
static const char* FS_FIRE=R"(#version 330 core
in float vlife; in float vhash; uniform float spark; out vec4 frag;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
void main(){
 vec2 c=gl_PointCoord-0.5;
 if(spark>0.5){
   float d=length(c)*2.0;
   if(d>1.0) discard;
   float a=(1.0-d)*(1.0-vlife);
   frag=vec4(vec3(1.0,0.55,0.15)*a*2.2,a);
   return;
 }
 // 火焰形状：水滴形，底部宽顶部尖，随生命收窄上升
 float taper=mix(1.0,0.25,vlife);
 float x=c.x/taper;
 float y=c.y+0.18;
 float shape=1.0-(x*x*3.2+y*y*1.15);
 // 噪声侵蚀边缘，越往上越碎
 float n=hash(floor(gl_PointCoord*9.0)+floor(vhash*20.0));
 shape-=n*vlife*0.85;
 if(shape<0.0) discard;
 float core=smoothstep(0.0,0.75,shape);
 vec3 col=mix(vec3(0.85,0.22,0.02),vec3(1.0,0.52,0.08),core);
 col=mix(col,vec3(1.0,0.78,0.30),pow(core,2.6));
 col=mix(col,vec3(1.0,0.95,0.78),pow(core,11.0)*pow(1.0-vlife,2.0)*0.35);
 // 焰心底部蓝色
 float blue=smoothstep(0.30,0.05,vlife)*smoothstep(0.25,-0.35,c.y);
 col=mix(col,vec3(0.25,0.45,1.0),blue*0.75);
 float birth=smoothstep(0.02,0.30,vlife);
 float a=core*(1.0-vlife*0.75)*(0.08+0.92*birth);
 frag=vec4(col*a*0.38,a);
})";
static GLuint compile_prog(const char* vs,const char* fs){
 auto fix=[&](const char* src)->std::string{
   std::string r=src;
#if defined(__APPLE__)
   // iOS/Android GLES3:330 core -> 300 es
   const char* hdr="#version 330 core";
   size_t p=r.find(hdr);
   if(p!=std::string::npos&&(getenv("SHUTTLEFORGE_CUT_GLES")
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
     ||true
#endif
     ))
     r.replace(p,strlen(hdr),"#version 300 es\nprecision highp float;\nprecision highp int;");
#endif
   return r;};
 std::string vss=fix(vs),fss=fix(fs);
 vs=vss.c_str();fs=fss.c_str();
 auto sh=[&](GLenum t,const char* s){GLuint id=glCreateShader(t);
  glShaderSource(id,1,&s,nullptr);glCompileShader(id);
  GLint ok=0;glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
  if(!ok){char buf[2048];glGetShaderInfoLog(id,2048,nullptr,buf);
   fprintf(stderr,"shader error: %s\n",buf);} return id;};
 GLuint p=glCreateProgram();
 glAttachShader(p,sh(GL_VERTEX_SHADER,vs));
 glAttachShader(p,sh(GL_FRAGMENT_SHADER,fs));
 glLinkProgram(p);
 GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);
 if(!ok){char buf[2048];glGetProgramInfoLog(p,2048,nullptr,buf);
  fprintf(stderr,"link error: %s\n",buf);}
 return p;
}
static void uni_mat(GLuint p,const char* n,const Mat& m){
 glUniformMatrix4fv(glGetUniformLocation(p,n),1,GL_FALSE,m.m);}
static void uni_3f(GLuint p,const char* n,V3 v){
 glUniform3f(glGetUniformLocation(p,n),v.x,v.y,v.z);}
static void uni_1f(GLuint p,const char* n,float v){
 glUniform1f(glGetUniformLocation(p,n),v);}
static void uni_1i(GLuint p,const char* n,int v){
 glUniform1i(glGetUniformLocation(p,n),v);}

// procedural textures
static GLuint make_tex(int w,int h,const vector<unsigned char>& px,bool repeat){
 GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);
 glTexParameterf(GL_TEXTURE_2D,0x84FE,8.0f); // MAX_ANISOTROPY_EXT:地面掠射角摩尔纹爬行
 glGenerateMipmap(GL_TEXTURE_2D);return t;
}
static GLuint tex_detail(){
 int S=256;vector<unsigned char> px(S*S*4);
 for(int y=0;y<S;y++)for(int x=0;x<S;x++){
  float n=fbm_p(x*24.0f/S,y*24.0f/S,24), n2=fbm_p(x*3.0f/S+40,y*3.0f/S+7,3); // 整数周期,可平铺
  float blade=hash2(x*3,y*3);
  int i=(y*S+x)*4;
  px[i]=px[i+1]=(unsigned char)(std::max(0.f,std::min(1.f,n*0.8f+blade*0.25f))*255);
  px[i+1]=(unsigned char)(std::max(0.f,std::min(1.f,n2))*255);
  px[i+2]=128;px[i+3]=255;}
 return make_tex(S,S,px,true);
}
static GLuint tex_leafcard(){
 int S=256;vector<unsigned char> px(S*S*4,0);
 for(int k=0;k<6400;k++){
  float cx=S*0.5f+(rnd()+rnd()-1)*S*0.44f, cy=S*0.5f+(rnd()+rnd()-1)*S*0.44f;
  float r=2.6f+rnd()*5.2f, ang=rnd()*6.283f;
  float g=0.20f+rnd()*0.34f;
  unsigned char cr=(unsigned char)((0.10f+rnd()*0.10f)*255);
  unsigned char cg=(unsigned char)(g*255);
  unsigned char cb=(unsigned char)((0.08f+rnd()*0.08f)*255);
  for(int y=-8;y<=8;y++)for(int x=-8;x<=8;x++){
   float lx=x*cosf(ang)+y*sinf(ang), ly=-x*sinf(ang)+y*cosf(ang);
   if(lx*lx/(r*r)+ly*ly/(r*r*0.22f)>1)continue;
   int px_x=(int)cx+x, px_y=(int)cy+y;
   if(px_x<0||px_y<0||px_x>=S||px_y>=S)continue;
   int i=(px_y*S+px_x)*4;px[i]=cr;px[i+1]=cg;px[i+2]=cb;px[i+3]=255;}}
 return make_tex(S,S,px,false);
}
static GLuint tex_grasscard(){
 int W=128,H=128;vector<unsigned char> px(W*H*4,0);
 for(int k=0;k<300;k++){
  float x0=6+rnd()*(W-12), hgt=45+rnd()*78, bend=(rnd()-0.5f)*34;
  float g=0.34f+rnd()*0.36f;
  for(int s=0;s<26;s++){float t=s/26.0f;
   int x=(int)(x0+bend*t*t), y=(int)(H-1-hgt*t);
   if(x<1||x>=W-1||y<0||y>=H)continue;
   for(int dx=0;dx<=(t<0.25f?1:0);dx++){int i=(y*W+x+dx)*4;
    px[i]=(unsigned char)((0.12f+0.1f*t)*255);
    px[i+1]=(unsigned char)(g*(0.7f+0.5f*t)*255);
    px[i+2]=(unsigned char)(0.09f*255);px[i+3]=255;}}}
 return make_tex(W,H,px,false);
}

// ---- mesh building (merged static geometry, solid by default)
struct Vert{float p[3],n[3],c[3],uv[2];};
struct Mesh{vector<Vert> v;vector<unsigned> idx;GLuint vao=0,vbo=0,ebo=0;
 void tri(V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc,V3 col,
          float ua=0,float va=0,float ub=1,float vb=0,float uc=1,float vc=1){
  unsigned base=v.size();
  Vert vs[3];V3 ps[3]={a,b,c};V3 ns[3]={na,nb,nc};
  float us[3]={ua,ub,uc},vvs[3]={va,vb,vc};
  for(int i=0;i<3;i++){vs[i]={{ps[i].x,ps[i].y,ps[i].z},{ns[i].x,ns[i].y,ns[i].z},
   {col.x,col.y,col.z},{us[i],vvs[i]}};v.push_back(vs[i]);}
  idx.push_back(base);idx.push_back(base+1);idx.push_back(base+2);}
 void quad(V3 a,V3 b,V3 c,V3 d,V3 n,V3 col){
  tri(a,b,c,n,n,n,col,0,0,1,0,1,1);tri(a,c,d,n,n,n,col,0,0,1,1,0,1);}
 void upload(){glGenVertexArrays(1,&vao);glBindVertexArray(vao);
  glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
  glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vert),v.data(),GL_STATIC_DRAW);
  glGenBuffers(1,&ebo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*4,idx.data(),GL_STATIC_DRAW);
  glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vert),(void*)0);
  glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vert),(void*)12);
  glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(Vert),(void*)24);
  glVertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,sizeof(Vert),(void*)36);
  for(int i=0;i<4;i++)glEnableVertexAttribArray(i);}
 void draw(){glBindVertexArray(vao);
  glDrawElements(GL_TRIANGLES,(GLsizei)idx.size(),GL_UNSIGNED_INT,nullptr);}
};
static void tube(Mesh&m,V3 p0,V3 p1,float r0,float r1,V3 col,int seg=7){
 V3 axis=norm(p1-p0);
 V3 up=fabsf(axis.y)<0.9f?V3{0,1,0}:V3{1,0,0};
 V3 t1=norm(cross(axis,up)),t2=cross(axis,t1);
 vector<V3> ring0,ring1;vector<V3> n0;
 for(int i=0;i<seg;i++){float a=i/(float)seg*6.28318f;
  V3 d=t1*cosf(a)+t2*sinf(a);n0.push_back(d);
  ring0.push_back(p0+d*r0);ring1.push_back(p1+d*r1);}
 for(int i=0;i<seg;i++){int j=(i+1)%seg;
  m.tri(ring0[i],ring0[j],ring1[j],n0[i],n0[j],n0[j],col,0,0,1,0,1,1);
  m.tri(ring0[i],ring1[j],ring1[i],n0[i],n0[j],n0[i],col,0,0,1,1,0,1);}
}
struct Collider{float x,z,r;};
static vector<Collider> g_colliders;
struct BoxCol{float x0,x1,z0,z1,top;}; // top=顶面相对地形高度
static vector<BoxCol> g_boxes;
static float g_stand_top=-1e9f;
static Mesh g_terrain,g_far_terrain,g_props,g_bark,g_rockm,g_leaf,g_grass,g_water,g_sky,g_meat,g_hero_bark[4],g_hero_leaf[4],g_log_side,g_log_cap,g_notch;
static GLuint g_prog_lit,g_prog_depth,g_prog_sky,g_prog_water,g_prog_part,g_prog_ui,g_prog_blit,g_prog_fire,g_prog_text,g_prog_fade,g_prog_menu;
static GLuint g_font_tex=0,g_text_vao=0,g_text_vbo=0;
static GLuint g_tex_menu_bg=0; // 菜单主视觉(引擎自渲染1280x720 raw,菜单阶段加载不触发世界)
static GLuint g_part_vao=0;
static GLuint g_tex_detail,g_tex_leaf,g_tex_grass;
static GLuint g_tex_grass_g,g_tex_ground,g_tex_sand,g_tex_rock,g_tex_asphalt,g_tex_bark;
static GLuint g_tex_grass_n,g_tex_bark_n,g_tex_rock_n;
static GLuint g_tex_litter; // Fab Quixel Forest Floor 落叶层 1024
static GLuint load_raw_tex(const char* name){
 char path[512];snprintf(path,sizeof(path),"assets/tex/%s.raw",name);
 FILE* f=fopen(path,"rb");
 if(!f){snprintf(path,sizeof(path),"../assets/tex/%s.raw",name);f=fopen(path,"rb");}
 if(!f){fprintf(stderr,"missing texture %s\n",name);return g_tex_detail;}
 fseek(f,0,SEEK_END);long fsz=ftell(f);fseek(f,0,SEEK_SET);
 int dim=512;{int d=(int)sqrt((double)fsz/3.0);if(d>=64&&d*d*3==fsz)dim=d;
  else fprintf(stderr,"texture %s size %ld not square RGB, assume 512\n",name,fsz);}
 vector<unsigned char> px((size_t)dim*dim*3);
 size_t rd=fread(px.data(),1,px.size(),f);fclose(f);
 if(rd<px.size())fprintf(stderr,"short texture %s\n",name);
 GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,dim,dim,0,GL_RGB,GL_UNSIGNED_BYTE,px.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
 glTexParameterf(GL_TEXTURE_2D,0x84FE,8.0f); // MAX_ANISOTROPY_EXT
 glGenerateMipmap(GL_TEXTURE_2D);return t;
}
static GLuint load_menu_bg(){ // 1280x720 RGB raw(底行在前);缺失时渐变兜底不黑屏
 const char* paths[2]={"assets/tex/menu_bg.raw","../assets/tex/menu_bg.raw"};
 for(int i=0;i<2;i++){FILE* f=fopen(paths[i],"rb");if(!f)continue;
  vector<unsigned char> px((size_t)1280*720*3);
  size_t rd=fread(px.data(),1,px.size(),f);fclose(f);
  if(rd<px.size())break;
  GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,1280,720,0,GL_RGB,GL_UNSIGNED_BYTE,px.data());
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glGenerateMipmap(GL_TEXTURE_2D);return t;}
 fprintf(stderr,"missing menu_bg.raw, gradient fallback\n");
 int W=64,H=64;vector<unsigned char> px(W*H*4);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=(y*W+x)*4;
  float t=y/(float)H;px[i]=(unsigned char)(30+50*t);px[i+1]=(unsigned char)(55+70*t);
  px[i+2]=(unsigned char)(70+60*(1-t));px[i+3]=255;}
 return make_tex(W,H,px,false);
}
static GLuint g_shadow_fbo,g_shadow_tex;
static int g_w=1280,g_h=720;
static V3 g_cam=v3(0,3,-70); static float g_yaw=0,g_pitch=-0.05f,g_vy=0;
static bool g_grounded=true; static float g_fps=0;
static float g_season=1.0f; // 默认夏天
static int g_day=1; // 第几天:独立计数,开局第1天,跨午夜+1,不由季节导出(夏天开局曾显示第16天/跨年回绕)
static float g_rain=0.0f,g_weather_t=0.0f; static bool g_rain_forced=false; // 天气:0晴..1大雨;冬天转雪不下雨(设计2.4,右上不写天气字)
static bool g_touch_mode=false;
static bool g_tb_bag=false,g_tb_hand=false,g_tb_jump=false; // 触屏图标按钮
// ---- 真资产模型 (.cfm, Poly Haven CC0 扫描资产减面版) ----
struct CFGroup{Mesh mesh;GLuint tex=0;bool alpha=false;};
struct CFModel{vector<CFGroup> groups;bool ok=false;float mn[3]={1e9f,1e9f,1e9f},mx[3]={-1e9f,-1e9f,-1e9f};};
static CFModel g_mdl_tree,g_mdl_tree_lod,g_mdl_fern,g_mdl_boulder;
static CFModel g_mdl_props[6];
static CFModel g_mdl_hand,g_mdl_hand_relax,g_mdl_hand_fist,g_mdl_hand_grip2,g_mdl_bfly[3];
static CFModel g_mdl_hand_pose[4]; // MRTK真骨骼烘焙4姿势 open/half/grip/flick,运行时顶点插值(非实时骨骼,如实)
static CFModel g_mdl_tools[4];static CFModel g_mdl_scene[6];static CFModel g_mdl_food[5];static CFModel g_mdl_camp[27];static CFModel g_mdl_knives[9];static CFModel g_mdl_cleaver; // 草丛/荨麻/苔藓石/树桩/枯干/苹果
struct PropInst2{int mdl,group;float x,z,gy,rot,scale;};
static vector<PropInst2> g_props2;
struct PropInst{float x,z,gy,rot,scale;};
static vector<PropInst> g_ferns,g_boulders;
static bool load_cfm(const char* name,CFModel& out,bool quiet=false){
 char path[512];snprintf(path,sizeof(path),"assets/models/%s.cfm",name);
 FILE* f=fopen(path,"rb");
 if(!f){snprintf(path,sizeof(path),"../assets/models/%s.cfm",name);f=fopen(path,"rb");}
 if(!f){if(!quiet)fprintf(stderr,"missing model %s\n",name);return false;}
 char magic[4];if(fread(magic,1,4,f)!=4||memcmp(magic,"CFM1",4)){fclose(f);return false;}
 unsigned ng;fread(&ng,4,1,f);
 for(unsigned i=0;i<ng;i++){
   unsigned tl;fread(&tl,4,1,f);
   vector<char> tb(tl+1,0);fread(tb.data(),1,tl,f);
   unsigned nv,nf;fread(&nv,4,1,f);fread(&nf,4,1,f);
   CFGroup g;
   {char rp[512];snprintf(rp,sizeof(rp),"assets/tex/%s.rgba",tb.data());
    FILE* rf=fopen(rp,"rb");
    if(rf){fseek(rf,0,SEEK_END);long fsz=ftell(rf);fseek(rf,0,SEEK_SET);
      int dim=512;{int d=(int)sqrt((double)fsz/4.0);if(d>=64&&d*d*4==fsz)dim=d;}
      vector<unsigned char> px((size_t)dim*dim*4);size_t rd=fread(px.data(),1,px.size(),rf);fclose(rf);
      (void)rd;glGenTextures(1,&g.tex);glBindTexture(GL_TEXTURE_2D,g.tex);
      glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,dim,dim,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
      glGenerateMipmap(GL_TEXTURE_2D);g.alpha=true;
    }else g.tex=load_raw_tex(tb.data());}
   vector<float> verts(nv*8);fread(verts.data(),4,nv*8,f);
   vector<unsigned> idx(nf*3);fread(idx.data(),4,nf*3,f);
   g.mesh.v.resize(nv);
   for(unsigned k=0;k<nv;k++){
     Vert& v=g.mesh.v[k];
     v.p[0]=verts[k*8];v.p[1]=verts[k*8+1];v.p[2]=verts[k*8+2];
     v.n[0]=verts[k*8+3];v.n[1]=verts[k*8+4];v.n[2]=verts[k*8+5];
     v.c[0]=v.c[1]=v.c[2]=1.0f;
     v.uv[0]=verts[k*8+6];v.uv[1]=1.0f-verts[k*8+7];
     for(int j=0;j<3;j++){out.mn[j]=std::min(out.mn[j],v.p[j]);out.mx[j]=std::max(out.mx[j],v.p[j]);}
   }
   g.mesh.idx=idx;g.mesh.upload();
   out.groups.push_back(std::move(g));
 }
 fclose(f);out.ok=true;
 fprintf(stderr,"model %s groups=%u\n",name,ng);
 return true;
}
static GLuint g_scene_fbo=0,g_scene_tex=0,g_scene_depth=0,g_refl_tex=0;
static int g_scene_w=0,g_scene_h=0;
static float g_render_scale=1.0f,g_scale_cooldown=0;
static float g_bloom_k=0.50f,g_sharp_k=0.35f; // 后期对照开关(Mac白地逐变量排除)
static float g_last_time=0;
float engine_render_scale(){return g_render_scale;}
static void ensure_scene_fbo(int w,int h){
 if(g_scene_fbo&&w==g_scene_w&&h==g_scene_h)return;
 if(!g_scene_fbo){glGenFramebuffers(1,&g_scene_fbo);
  glGenTextures(1,&g_scene_tex);glGenRenderbuffers(1,&g_scene_depth);}
 g_scene_w=w;g_scene_h=h;
 glBindTexture(GL_TEXTURE_2D,g_scene_tex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glBindRenderbuffer(GL_RENDERBUFFER,g_scene_depth);
 glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
 glBindFramebuffer(GL_FRAMEBUFFER,g_scene_fbo);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,g_scene_tex,0);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,g_scene_depth);
 glBindFramebuffer(GL_FRAMEBUFFER,0);
}
static V3 g_model_off=v3(0,0,0);
static float g_meat_seed=0,g_meat_quality=0.8f,g_meat_cut=0,g_meat_cook=0,g_meat_salt=1;
static Mat g_model=Mat::identity();
static float g_notch_h=0,g_notch_depth=0,g_notch_ang=0,g_clip_y=0;
void engine_set_touch_mode(bool on){g_touch_mode=on;}
bool engine_touch_mode(){return g_touch_mode;}
void engine_set_season(float s){g_season=s;}
void engine_debug_rain(float r){g_rain_forced=true;g_rain=std::max(0.0f,std::min(1.0f,r));} // 截图/自测强制雨量
static float g_tod=10.5f;
// 画画：画架+真画布纹理（256x192 CPU缓冲，落笔上传）
static const int CANVAS_W=256,CANVAS_H=192;
static vector<unsigned char> g_canvas;
static GLuint g_canvas_tex=0; static bool g_canvas_dirty=true;
static float g_brush_x=128,g_brush_y=96; static int g_paint_color=2;
static const unsigned char PAINT_COLORS[8][3]={
 {245,242,235},{35,35,40},{52,110,52},{70,130,190},
 {235,180,60},{200,70,50},{120,80,45},{240,150,170}};
// 做饭仪式：0生肉在树桩 1已撒盐 2煎A面 3煎B面 4静置 5切片完成
static int g_cook_stage=0; static float g_cook_t=0,g_sear_a=0,g_sear_b=0,g_flip_anim=0;
void engine_set_cook(int stage,float cook){g_cook_stage=stage;g_sear_a=cook;g_sear_b=cook*0.8f;}
void engine_paint_demo(){ // 演示笔触：天空/山/河/草地
  auto dab=[&](float x,float y,int ci,int R){
    const unsigned char* c=PAINT_COLORS[ci];
    for(int dy=-R;dy<=R;dy++)for(int dx=-R;dx<=R;dx++){
      if(dx*dx+dy*dy>R*R)continue;
      int px=(int)x+dx,py=(int)y+dy;
      if(px<0||py<0||px>=CANVAS_W||py>=CANVAS_H)continue;
      unsigned char* p=&g_canvas[(py*CANVAS_W+px)*4];
      p[0]=(unsigned char)(p[0]*0.35f+c[0]*0.65f);
      p[1]=(unsigned char)(p[1]*0.35f+c[1]*0.65f);
      p[2]=(unsigned char)(p[2]*0.35f+c[2]*0.65f);
    }};
  for(int x=8;x<CANVAS_W-8;x+=7)for(int y=10;y<62;y+=8)dab(x,y,3,7);       // 天空
  for(int x=8;x<CANVAS_W-8;x+=7)dab(x,52+18*sinf(x*0.03f),6,8);          // 远山
  for(int x=8;x<CANVAS_W-8;x+=7)for(int y=78;y<120;y+=8)dab(x,y,2,7);    // 草地
  for(int t=0;t<40;t++)dab(30+t*5.2f,118+22*sinf(t*0.35f),3,6);         // 河
  dab(205,34,4,13);                                                       // 太阳
  for(int t=0;t<14;t++)dab(52+t*3.0f,96-t*1.6f,6,4);                    // 树干
  for(int t=0;t<26;t++)dab(72+16*sinf(t*2.4f),66+12*cosf(t*1.9f),2,7);  // 树冠
  g_canvas_dirty=true;
}
static int g_step_samples[7][4]; static int g_amb_samples[5]; static int g_pistol_samples[3];
static bool g_sitting=false,g_lying=false;static float g_crouch_blend=0;
static float g_sit_blend=0,g_lie_blend=0,g_breath_t=0;
// 地面/刀具解耦(2026-12-25 12:34所有者实机裁决「地面还是跟随刀」):
// 上一版把head-bob+眼高平滑+横向摆+呼吸全加在世界相机cam_r上,等于地面跟着刀一起晃,
// 所有者是对的。定版:世界相机=物理g_cam原样(眼高=地形+眼高,地面只随真实位移流动,
// 挥砍/检视/切刀零附加镜头运动);行走起伏/转头滞后/呼吸微动全部只加viewmodel偏移。
static float g_eye_y=0,g_eye_v=0;static bool g_eye_init=false;
static float g_bob_phase=0,g_bob_env=0,g_bob_y=0,g_walk_speed=0;
static float g_vm_sway_x=0,g_vm_sway_y=0,g_vm_sway_vx=0,g_vm_sway_vy=0;
static float g_prev_yaw=0,g_prev_pitch=0;static bool g_sway_init=false;
static bool g_knife_out=false;static float g_inspect_t=-1,g_swing_t=-1,g_knife_bob=0;
static bool g_inspect_queued=false; // V在掏刀动画中/收刀状态按下:排队,落定自动检视(旧版直接吞键=没反应)
static int g_swing_buffer=0; // 收刀后段连点缓冲:1轻2重,本刀收完接下一刀
static float swing_dur(bool heavy){return heavy?0.95f:0.72f;} // 含收刀:轻快重慢,不许劈完弹回
static const float INSPECT_DUR=3.2f;
static int g_knife_idx=0;
// 切刀/掏刀/收刀动画(2026-12-25 P0:此前数字键/Q瞬间换模型零动画,所有者实机裁决)
static float g_equip_t=-1,g_sheathe_t=-1; // >=0 动画进行中(秒)
static float g_bfly_open=1.0f; // 蝴蝶刀展开度 0折叠..1展开(>1过冲)
static int g_hand_sel=3; // 第一视角手:0=rig张开掌 1=Mint握拳 2=Mint握持 3=MRTK骨骼姿势插值(默认,手指真动)
static float equip_dur(){return g_knife_idx==8?0.85f:(g_knife_idx==3?0.55f:0.45f);}
static float ease_out_back(float u){float c1=1.70158f,c3=c1+1.0f;float w=u-1.0f;
  return 1.0f+c3*w*w*w+c1*w*w;} // 0->1 带约10%过冲落定
static void start_equip(){g_equip_t=0;g_sheathe_t=-1;g_inspect_t=-1;g_swing_t=-1;g_swing_buffer=0;
  if(g_knife_idx==8)g_bfly_open=0.0f;} // 蝴蝶刀从折叠甩开
static void start_sheathe(){g_sheathe_t=0;g_equip_t=-1;g_inspect_t=-1;g_swing_t=-1;g_swing_buffer=0;g_inspect_queued=false;}
struct BPItem{const char* name;const char* short_name;int knife;};
static const BPItem BP_ITEMS[20]={
 {"Kitchen Knife","Kitch",0},{"Hunting Knife","Hunt",1},{"Fish Knife","Fish",2},
 {"Machete","Mach",3},{"Dagger","Dagg",4},{"Survival Knife","Surv",5},
 {"Folding Knife","Fold",6},{"Chef Knife","Chef",7},{"Butterfly Knife","Bfly",8},
 {"Axe","Axe",-1},{"Saw","Saw",-1},{"Shovel","Shov",-1},{"Fishing Rod","Rod",-1},
 {"Camera","Cam",-1},{"Skateboard","Skate",-1},{"Book","Book",-1},
 {"Tent","Tent",-1},{"Bottle","Bottle",-1},{"Bed","Bed",-1},
 {"Karambit","Karam",9}};
static const char* BP_CN[20]={"菜刀","猎刀","鱼刀","砍刀","匕首","生存刀","折刀","厨刀","蝴蝶刀","斧头","锯子","铲子","鱼竿","相机","滑板","书","帐篷","水瓶","床","爪刀"};
static int g_hotbar_items[9]={0,1,2,3,4,5,6,7,8};
static int g_hotbar_sel=0; static int g_drag_item=-1;
static float g_drag_mx=0,g_drag_my=0;static int g_skin_idx=0;static bool g_skin_apply=false;
static int g_sticker_idx=0;static int g_character_idx=0; // 角色皮槽位:内容在dlc/character.pack单独包,本体只留接口
// DLC不预装:皮肤/贴纸是单独建模的DLC包,本体只留接口,装了dlc/包才解锁
static bool dlc_installed(const char* pack){
  char path[256];snprintf(path,sizeof(path),"dlc/%s.pack",pack);
  FILE* f=fopen(path,"rb");if(f){fclose(f);return true;}
  snprintf(path,sizeof(path),"assets/dlc/%s.pack",pack);
  f=fopen(path,"rb");if(f){fclose(f);return true;}
  return false;
}static float g_sticker_c[3]={0,0,0};static float g_sticker_plane=0;
static const char* STICKER_NAMES[6]={"没有","星星","爱心","叶子","太阳","波浪"};
static const char* SKIN_NAMES[7]={"原来的","红宝石","蓝宝石","绿宝石","金色","星空","渐变"};
static const float SKIN_COL[7][3]={{1,1,1},{0.85,0.05,0.12},{0.05,0.25,0.95},{0.05,0.85,0.35},{1.0,0.72,0.15},{0.45,0.15,0.85},{1.0,0.45,0.65}};static std::string g_toast;static float g_toast_age=99;
static bool g_backpack_open=false;
static int g_inv[7]={0,0,0,0,0,0,0}; // 真实库存:苹果/牛排(煎好)/藤条/铁/南瓜/胡萝卜/鱼,开局为0,采集/做饭/钓鱼增加,禁止写死假数量
static int g_state=0; // 0启动菜单(不加载世界) 3选择角色/名字 2加载世界进度条 1游戏中
static int g_player_sel=0; // 0女生 1男生(玩家选择,非DLC角色皮槽位)
static std::string g_player_name; // 玩家名字,空=确认时默认山谷朋友
static bool g_world_loaded=false; static int g_load_stage=0; static float g_load_t=0;
// 加载阶段文案在渲染处 stages[]（中文），此处旧英文 LOAD_LABELS 为死代码已删
static bool g_menu_open=false;static std::string g_interact_label; static bool g_quit_req=false;
static std::string g_update_info="正在检查更新…";
static volatile bool g_update_done=false;
// 强制更新状态机:0查版本 1可进入 2下载中 3安装中 4失败重试中(有新版时不许进游戏)
static volatile int g_upd_state=0; static volatile bool g_upd_started=false;
static volatile float g_upd_prog=0;
static volatile bool g_reload_req=false;
static volatile int g_upd_consent=-1; // 大版本同意:-1未定 0以后再说 1现在更新
static std::string g_upd_ver;
static float g_sleep_t=-1; static bool g_sleep_applied=false;
static std::string g_announce="";
static const char* GAME_VERSION="1.0.3"; // 版本规矩:每次同步Mac交付patch+1,功能批次minor+1,不许停滞
static float g_splash_t=0; static float g_splash_prog=0; static bool g_lantern_on=false;
static bool g_in_tent=false;
struct Fish{float x,off,spd,ph,size;int kind;};
static vector<Fish> g_fish; static bool g_fish_init=false;
static Mesh g_fish_mesh; static bool g_swimming=false;
// 钓鱼状态(2026-12-25):手持鱼竿右键抛竿/收线,左键仍放下鱼竿
static int g_cast_state=0; // 0未抛 1浮漂飞行 2等鱼(或落岸) 3咬钩窗口
static float g_float_x=0,g_float_y=0,g_float_z=0; // 浮漂当前位(渲染单一来源)
static float g_cast_x0=0,g_cast_y0=0,g_cast_z0=0,g_cast_x1=0,g_cast_z1=0,g_cast_t=0;
static float g_bite_wait=0,g_bite_win=0; static int g_cast_count=0;
struct Footprint{float x,z,rot,age;};
static vector<Footprint> g_footprints; static float g_snow_sink=0;
struct Placed{float x,z,rot;int kind;}; // kind=背包物品下标9..18(旧档0帐篷/1床读入时归一)
static vector<Placed> g_placed;
static float g_ghost=0; // 放置预览影子:0关 1可放(绿) 2不可放(红)
static bool g_skating=false;static float g_skate_dir=0,g_skate_speed=0;
static bool g_road_skate_taken=false;static bool g_reset_arm=false;
static int placed_item(const Placed&pl){return pl.kind==0?16:(pl.kind==1?18:pl.kind);}
static bool placeable_item(int it){return it>=9&&it<=18;} // 非刀工具全可放置,刀手持使用
static float place_radius(int it){return it==16?1.6f:(it==18?1.1f:(it==14?0.55f:0.4f));}
// 放置落点:面前固定距离;校验坡面/河面/重叠/上限,拒绝给中文原因(旧版只有帐篷床能放且无校验无提示)
static bool place_target(int it,float&ox,float&oz,const char*&why){
  float dist=(it==16||it==18)?2.9f:(it==14?1.9f:2.2f);
  ox=g_cam.x+sinf(g_yaw)*dist;oz=g_cam.z+cosf(g_yaw)*dist;
  if((int)g_placed.size()>=24){why="放太多了，先收回一件";return false;}
  float gx=terrain_h(ox+0.8f,oz)-terrain_h(ox-0.8f,oz);
  float gz=terrain_h(ox,oz+0.8f)-terrain_h(ox,oz-0.8f);
  if(hypotf(gx,gz)/1.6f>0.62f){why="这里太陡了，放不稳";return false;}
  if(fabsf(oz-river_z(ox))<7.5f&&terrain_h(ox,oz)<0.15f){why="水里不能放";return false;}
  float r=place_radius(it);
  for(auto&pl:g_placed)if(hypotf(ox-pl.x,oz-pl.z)<r+place_radius(placed_item(pl))*0.8f){
    why="这里太挤了，换个地方";return false;}
  for(auto&c:g_colliders)if(hypotf(ox-c.x,oz-c.z)<c.r+r*0.6f){
    why="这里有东西挡着";return false;}
  for(auto&b:g_boxes)if(ox>b.x0-r*0.5f&&ox<b.x1+r*0.5f&&oz>b.z0-r*0.5f&&oz<b.z1+r*0.5f){
    why="这里有东西挡着";return false;}
  why="";return true;
}
static int g_equip_item=0;static bool g_swing_heavy=false;

// 存档v1:角色/名字/位置朝向/时分季节/快捷栏装备。路径 SHUTTLEFORGE_CUT_SAVE 覆盖,
// 否则 $HOME/.shuttleforge-cut-save.txt(Win回退 USERPROFILE,iOS为沙盒HOME);
// 不写 cwd——Mac .app 的 cwd 在只读包内。坏档/越界值一律忽略不崩。
static bool g_save_has_pos=false; static float g_save_x=0,g_save_z=0,g_save_yaw=0,g_save_pitch=0;
static std::string save_path(){
  const char* e=getenv("SHUTTLEFORGE_CUT_SAVE"); if(e&&*e)return e;
  const char* h=getenv("HOME"); if(!h||!*h)h=getenv("USERPROFILE");
  if(h&&*h)return std::string(h)+"/.shuttleforge-cut-save.txt";
  return "shuttleforge-cut_save.txt";
}
static void save_game(bool with_pos){
  if(with_pos){g_save_has_pos=true;g_save_x=g_cam.x;g_save_z=g_cam.z;
    g_save_yaw=g_yaw;g_save_pitch=g_pitch;}
  std::string path=save_path(),tmp=path+".tmp";
  FILE* f=fopen(tmp.c_str(),"wb"); if(!f)return;
  fprintf(f,"shuttleforge-cut-save=2\nplayer=%d\nname=%s\ntod=%.4f\nseason=%.5f\nday=%d\n",
    g_player_sel,g_player_name.c_str(),g_tod,g_season,g_day);
  if(g_save_has_pos)fprintf(f,"pos=%.3f,%.3f,%.4f,%.4f\n",
    g_save_x,g_save_z,g_save_yaw,g_save_pitch);
  fprintf(f,"hotbar="); for(int i=0;i<9;i++)fprintf(f,"%s%d",i?",":"",g_hotbar_items[i]);
  fprintf(f,"\nequip=%d\nknife=%d\nknife_out=%d\n",g_equip_item,g_knife_idx,(int)g_knife_out);
  fprintf(f,"inv=%d,%d,%d,%d,%d,%d,%d\n",g_inv[0],g_inv[1],g_inv[2],g_inv[3],g_inv[4],g_inv[5],g_inv[6]);
  for(auto&pl:g_placed)fprintf(f,"placed=%d,%.3f,%.3f,%.4f\n",placed_item(pl),pl.x,pl.z,pl.rot);
  fclose(f); rename(tmp.c_str(),path.c_str()); // 原子替换,断电不留半截档
}
static void backup_save_file(const char* tag){
  std::string path=save_path();
  char dst[512];snprintf(dst,sizeof(dst),"%s.%s-%lld",path.c_str(),tag,(long long)time(nullptr));
  rename(path.c_str(),dst); // 改名留底,不删旧档
}
static void reset_progress(){ // 重置进度保留角色/名字:第1天/默认位置/空库存/无放置物
  g_tod=10.5f;g_season=1.0f;g_day=1;
  for(int i=0;i<7;i++)g_inv[i]=0;
  for(int i=0;i<9;i++)g_hotbar_items[i]=i;
  g_hotbar_sel=0;g_equip_item=0;g_knife_idx=0;g_knife_out=true;
  g_placed.clear();g_skating=false;g_skate_speed=0;g_road_skate_taken=false;
  g_save_has_pos=false;g_sitting=g_lying=false;g_cook_stage=0;
  g_cam=v3(0,terrain_h(0,-52)+1.7f,-52);g_yaw=0;g_pitch=-0.04f;g_vy=0;
}
static void load_save(){
  FILE* f=fopen(save_path().c_str(),"rb"); if(!f)return;
  char line[256]; bool saw_day=false,saw_season=false;int ver=0;
  while(fgets(line,sizeof(line),f)){
    int iv; float a,b,c,d;
    if(sscanf(line,"shuttleforge-cut-save=%d",&iv)==1)ver=iv;
    else if(sscanf(line,"player=%d",&iv)==1){if(iv==0||iv==1)g_player_sel=iv;}
    else if(!strncmp(line,"name=",5)){
      std::string n=line+5;
      while(!n.empty()&&(n.back()=='\n'||n.back()=='\r'))n.pop_back();
      if(!n.empty()&&n.size()<=24)g_player_name=n;}
    else if(sscanf(line,"tod=%f",&a)==1){if(a>=0&&a<24)g_tod=a;}
    else if(sscanf(line,"season=%f",&a)==1){if(a>=0&&a<4){g_season=a;saw_season=true;}}
    else if(sscanf(line,"day=%d",&iv)==1){if(iv>=1&&iv<100000){g_day=iv;saw_day=true;}}
    else if(sscanf(line,"pos=%f,%f,%f,%f",&a,&b,&c,&d)==4){
      if(fabsf(a)<1000&&fabsf(b)<1000){g_save_has_pos=true;
        g_save_x=a;g_save_z=b;g_save_yaw=c;g_save_pitch=d;}}
    else if(!strncmp(line,"hotbar=",7)){
      int v[9]; if(sscanf(line+7,"%d,%d,%d,%d,%d,%d,%d,%d,%d",
          &v[0],&v[1],&v[2],&v[3],&v[4],&v[5],&v[6],&v[7],&v[8])==9){
        bool ok=true; for(int i=0;i<9;i++)if(v[i]<0||v[i]>=20)ok=false;
        if(ok)for(int i=0;i<9;i++)g_hotbar_items[i]=v[i];}}
    else if(sscanf(line,"equip=%d",&iv)==1){if(iv>=-1&&iv<20)g_equip_item=iv;}
    else if(sscanf(line,"knife=%d",&iv)==1){if(iv>=0&&iv<10)g_knife_idx=iv;}
    else if(sscanf(line,"knife_out=%d",&iv)==1)g_knife_out=(iv!=0);
    else if(!strncmp(line,"placed=",7)){
      int k; if(sscanf(line+7,"%d,%f,%f,%f",&k,&a,&b,&c)==4){
        if(k==0)k=16;else if(k==1)k=18;
        if(k>=9&&k<=18&&fabsf(a)<1000&&fabsf(b)<1000&&(int)g_placed.size()<24)
          g_placed.push_back({a,b,c,k});}}
    else if(!strncmp(line,"inv=",4)){ // 旧档6项(无鱼)与新档7项都读,不丢库存
      int v[7]={0,0,0,0,0,0,0};
      int got=sscanf(line+4,"%d,%d,%d,%d,%d,%d,%d",&v[0],&v[1],&v[2],&v[3],&v[4],&v[5],&v[6]);
      if(got>=6)for(int i=0;i<got;i++)if(v[i]>=0&&v[i]<=99999)g_inv[i]=v[i];}
  }
  fclose(f);
  if(ver!=2){ // 旧版存档不兼容:自动备份旧档并新开,不让旧状态污染新版
    backup_save_file("bak-oldver");
    std::string nm=g_player_name;int ps=g_player_sel;
    reset_progress();g_player_name=nm;g_player_sel=ps;
    save_game(false);return;
  }
  // 旧档无day=:按旧显示口径(季节*15+1)续上,不让玩家天数倒退
  if(!saw_day&&saw_season)g_day=(int)(g_season*15.0f)+1;
}
static void inv_add(int i,int n){ if(i<0||i>=7)return; g_inv[i]+=n; save_game(true); } // 采集即落盘,关游戏不丢
void engine_debug_reload_save(){ // 自测:清掉内存态再读档,证明落盘可恢复
  g_player_sel=0;g_player_name.clear();g_save_has_pos=false;g_day=1;g_placed.clear();
  for(int i=0;i<7;i++)g_inv[i]=0; load_save();}
void engine_ensure_world();
void engine_debug_place_demo(){ // 截图:10件可放置物一字排开
  engine_ensure_world();g_state=1;g_placed.clear();
  for(int i=0;i<10;i++){float x=22.8f+i*1.6f;
    g_placed.push_back({x,road_z(x),0.0f,9+i});} // 公路上排开,草丛里看不见
  g_cam=v3(30.0f,terrain_h(30.0f,-93)+3.4f,-93);g_yaw=0;g_pitch=-0.20f;g_equip_item=-1;g_knife_out=false;}
void engine_debug_skate_demo(){engine_ensure_world();g_state=1;
  g_cam=v3(0,terrain_h(0,road_z(0))+1.82f,road_z(0));g_yaw=1.5708f;g_pitch=-0.06f;
  g_skating=true;g_skate_dir=1.5708f;g_skate_speed=6.0f;g_equip_item=-1;g_knife_out=false;}
bool engine_quit_requested(){return g_quit_req;}
// 公告卡已有「公告/NOTICE」标题,正文不再拼前缀;服务器 version.txt 第二行起是
// 公告原文,带不带 Announcement:/公告: 前缀都兼容,统一剥掉(含重复前缀/首尾空白)
static std::string normalize_announce(std::string a){
  auto trim=[&](){size_t b=a.find_first_not_of(" \t\r\n");
    if(b==std::string::npos){a="";return;}
    size_t e=a.find_last_not_of(" \t\r\n");a=a.substr(b,e-b+1);};
  trim();
  const char* pre[]={"Announcement:","Announcement\xef\xbc\x9a","NOTICE:","NOTICE\xef\xbc\x9a",
                     "\xe5\x85\xac\xe5\x91\x8a:","\xe5\x85\xac\xe5\x91\x8a\xef\xbc\x9a"};
  bool again=true;
  while(again){again=false;
    for(const char* q:pre){size_t n=strlen(q);
      if(a.compare(0,n,q)==0){a=a.substr(n);trim();again=true;break;}}}
  return a;
}
void engine_set_update_info(const char* info,const char* announce){
  g_update_info=info?info:""; g_announce=normalize_announce(announce?announce:"");}
void engine_ensure_world();
void engine_enter_game(){engine_ensure_world();g_state=1;}
static std::string http_get(const char* ip,int port,const char* path,int timeout_s){
  int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return "";
  struct timeval tv{timeout_s,0};
  setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
  setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));
  sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);
  inet_pton(AF_INET,ip,&a.sin_addr);
  if(connect(fd,(sockaddr*)&a,sizeof(a))<0){close(fd);return "";}
  char req[256];snprintf(req,sizeof(req),
    "GET %s HTTP/1.0\r\nHost: update\r\n\r\n",path);
  send(fd,req,strlen(req),0);
  std::string out;char buf[4096];ssize_t n;
  while((n=recv(fd,buf,sizeof(buf),0))>0)out.append(buf,n);
  close(fd);
  size_t p=out.find("\r\n\r\n");
  return p==std::string::npos?"":out.substr(p+4);
}

#if defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__)
#include <zlib.h>
#include <sys/stat.h>
static bool zip_extract_here(const char* zip_path){
  FILE* f=fopen(zip_path,"rb");if(!f)return false;
  fseek(f,0,SEEK_END);long sz=ftell(f);fseek(f,0,SEEK_SET);
  std::vector<unsigned char> d(sz);
  if(fread(d.data(),1,sz,f)!=(size_t)sz){fclose(f);return false;}
  fclose(f);
  size_t o=0;bool any=false;
  auto u16=[&](size_t p){return (unsigned)(d[p]|(d[p+1]<<8));};
  auto u32=[&](size_t p){return (unsigned)(d[p]|(d[p+1]<<8)|(d[p+2]<<16)|((unsigned)d[p+3]<<24));};
  while(o+30<=d.size()&&u32(o)==0x04034b50){
    unsigned method=u16(o+8);
    unsigned csize=u32(o+18),usize=u32(o+22);
    unsigned nlen=u16(o+26),elen=u16(o+28);
    if(o+30+nlen+elen+csize>d.size())break;
    std::string name((const char*)&d[o+30],nlen);
    const unsigned char* comp=&d[o+30+nlen+elen];
    o+=30+nlen+elen+csize;
    if(name.empty()||name.back()=='/')continue;
    if(name.find("..")!=std::string::npos)continue; // 防路径穿越
    // 建目录
    for(size_t i=0;i<name.size();i++)if(name[i]=='/'){
      std::string dir=name.substr(0,i);mkdir(dir.c_str(),0755);}
    std::vector<unsigned char> out(usize);
    bool ok=false;
    if(method==0&&csize==usize){memcpy(out.data(),comp,usize);ok=true;}
    else if(method==8){
      z_stream zs{};zs.next_in=(Bytef*)comp;zs.avail_in=csize;
      zs.next_out=out.data();zs.avail_out=usize;
      if(inflateInit2(&zs,-15)==Z_OK){
        ok=inflate(&zs,Z_FINISH)==Z_STREAM_END||zs.total_out==usize;
        inflateEnd(&zs);
      }
    }
    if(!ok)continue;
    FILE* of=fopen(name.c_str(),"wb");
    if(of){fwrite(out.data(),1,usize,of);fclose(of);any=true;}
  }
  return any;
}
#endif
static bool http_download(const char* ip,int port,const char* path,const char* file){
  int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return false;
  struct timeval tv{10,0};
  setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
  sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);
  inet_pton(AF_INET,ip,&a.sin_addr);
  if(connect(fd,(sockaddr*)&a,sizeof(a))<0){close(fd);return false;}
  char req[256];snprintf(req,sizeof(req),
    "GET %s HTTP/1.0\r\nHost: update\r\n\r\n",path);
  send(fd,req,strlen(req),0);
  std::string head;char buf[16384];ssize_t n;long total=-1;long got=0;
  FILE* f=nullptr;
  while((n=recv(fd,buf,sizeof(buf),0))>0){
    if(!f){
      head.append(buf,n);
      size_t p=head.find("\r\n\r\n");
      if(p==std::string::npos)continue;
      size_t cl=head.find("Content-Length:");
      if(cl!=std::string::npos)total=atol(head.c_str()+cl+15);
      f=fopen(file,"wb");if(!f){close(fd);return false;}
      size_t body_off=p+4;
      if(head.size()>body_off){fwrite(head.data()+body_off,1,head.size()-body_off,f);
        got+=(long)(head.size()-body_off);}
    }else{fwrite(buf,1,n,f);got+=n;}
    if(total>0)g_upd_prog=std::min(1.0f,(float)got/(float)total);
  }
  close(fd);if(f)fclose(f);
  return f&&(total<0||got>=total)&&got>0;
}
static void update_check_thread(){
  // 强制更新:查服务器版本->有新版必须下载安装完才许进游戏(离线查不到不锁死)
  const char* env_ip=getenv("SHUTTLEFORGE_CUT_UPDATE_IP");
  const char* env_port=getenv("SHUTTLEFORGE_CUT_UPDATE_PORT");
  int port=env_port?atoi(env_port):27016;
  std::string ips[2]={env_ip?env_ip:"127.0.0.1","127.0.0.1"};
  while(true){
    g_upd_state=0;g_upd_prog=0;
    g_update_info="正在检查更新…";
    std::string body,used_ip;
    for(int i=0;i<2;i++){body=http_get(ips[i].c_str(),port,"/version.txt",3);
      if(!body.empty()){used_ip=ips[i];break;}}
    if(body.empty()){
      g_update_info="查不到服务器，可以离线玩";
      g_announce="";
      g_upd_state=1;g_update_done=true;return;
    }
    size_t nl=body.find('\n');
    std::string ver=body.substr(0,nl);
    while(!ver.empty()&&(ver.back()=='\r'||ver.back()==' '))ver.pop_back();
    std::string ann=nl==std::string::npos?"":body.substr(nl+1);
    while(!ann.empty()&&(ann.back()=='\n'||ann.back()=='\r'))ann.pop_back();
    g_announce=normalize_announce(ann);
    g_upd_ver=ver;
    auto parse=[](const std::string&v,int*o){o[0]=o[1]=o[2]=0;sscanf(v.c_str(),"%d.%d.%d",&o[0],&o[1],&o[2]);};
    int sv[3],lv[3];parse(ver,sv);parse(GAME_VERSION,lv);
    bool newer=sv[0]>lv[0]||(sv[0]==lv[0]&&(sv[1]>lv[1]||(sv[1]==lv[1]&&sv[2]>lv[2])));
    if(!newer){
      g_update_info=std::string("已是最新（本地 ")+GAME_VERSION+"，服务器 "+ver+"）";
      g_upd_prog=1;g_upd_state=1;g_update_done=true;return;
    }
    // 大版本(minor/major涨)需用户同意;小补丁强制更新
    bool big=(sv[0]>lv[0])||(sv[0]==lv[0]&&sv[1]>lv[1]);
    if(big){
      g_upd_state=5;g_upd_consent=-1;
      g_update_info="有大版本 "+ver+"，你来选";
      while(g_upd_consent<0){struct timespec ts{0,100000000};nanosleep(&ts,nullptr);}
      if(g_upd_consent==0){
        g_update_info=std::string("不更新，本地版本 ")+GAME_VERSION;
        g_upd_prog=1;g_upd_state=1;g_update_done=true;return;
      }
    }
    // 有新版:强制下载,进度条走真实字节
    g_upd_state=2;g_upd_prog=0;
    g_update_info="新版本 "+ver+"，正在下载（必须更新）…";
    if(!http_download(used_ip.c_str(),port,"/update.zip","update_dl.zip")){
      g_upd_state=4;
      g_update_info="下载失败，正在重试（必须更新到 "+ver+"）";
      struct timespec ts{5,0};nanosleep(&ts,nullptr);
      continue;
    }
    g_upd_state=3;g_upd_prog=1;
    g_update_info="正在安装更新 "+ver+"…";
#if defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__)
    int rc=zip_extract_here("update_dl.zip")?0:1;
#else
    int rc=system("unzip -oq update_dl.zip -d .");
#endif
    if(rc!=0){
      g_upd_state=4;
      g_update_info="安装失败，正在重试…";
      struct timespec ts{5,0};nanosleep(&ts,nullptr);
      continue;
    }
    // 安装完:资产热重载,不用重启;包里有RESTART标记(换了程序本体)才自动重启自己
    FILE* rf=fopen("RESTART","rb");
    if(rf){fclose(rf);remove("RESTART");
      g_update_info="更新装好了，马上回来…";
      struct timespec ts{1,0};nanosleep(&ts,nullptr);
#if defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__)
      // iOS不能自重启:装完退出,用户重开即新版
#elif defined(__APPLE__)
      system("open -n \"../../..\" 2>/dev/null || true");
#else
      system("nohup ./shuttleforge-cut >/dev/null 2>&1 &");
#endif
      _exit(0);
    }
    g_reload_req=true;
    g_update_info="更新装好了（"+ver+"）。可以进了。";
    g_upd_state=1;g_update_done=true;return;
  }
}
void engine_start_update_check(){
  g_upd_started=true;
  std::thread(update_check_thread).detach();
}
void engine_debug_backpack(){engine_ensure_world();g_state=1;g_backpack_open=true;}
void engine_debug_menu(){engine_ensure_world();g_state=1;g_menu_open=true;} // 截图验证ESC菜单
void engine_debug_knife_idx(int idx){engine_ensure_world();g_state=1;g_knife_out=true;g_knife_idx=idx;
  g_equip_t=-1;g_sheathe_t=-1;g_bfly_open=1.0f;} // 截图默认落定姿态
void engine_debug_equip(float t){g_knife_out=true;g_sheathe_t=-1;g_inspect_t=-1;g_swing_t=-1;
  g_equip_t=t;if(g_knife_idx==8)g_bfly_open=0.0f;} // 截图切刀动画某一帧(秒)
void engine_debug_sheathe(float t){g_knife_out=true;g_equip_t=-1;g_inspect_t=-1;g_swing_t=-1;g_sheathe_t=t;} // 截图收刀帧(秒)
void engine_debug_post(float bloom,float sharp){g_bloom_k=bloom;g_sharp_k=sharp;} // 后期对照:bloom/锐化系数
void engine_debug_splash(){g_state=0;g_upd_state=1;g_update_done=true;g_menu_open=false;g_backpack_open=false;} // 连拍后回菜单
void engine_debug_knife_out(bool on){engine_ensure_world();g_state=1;g_knife_out=on;g_equip_t=g_sheathe_t=g_inspect_t=g_swing_t=-1;} // 截图收刀落定/空手帧
void engine_debug_tool_idx(int idx){engine_ensure_world();g_state=1;g_equip_item=idx;g_knife_out=false;
  g_equip_t=-1;g_sheathe_t=-1;g_inspect_t=-1;g_swing_t=-1;} // 截图工具手持(落定姿态)
void engine_debug_swing(float t){g_sheathe_t=-1;g_inspect_t=-1;g_equip_t=-1;g_swing_t=t;g_swing_heavy=false;}
void engine_debug_swing_heavy(float t){engine_debug_swing(t);g_swing_heavy=true;}
void engine_debug_inspect(float t){g_sheathe_t=-1;g_swing_t=-1;g_equip_t=-1;g_inspect_t=t;} // 截图挥砍某一帧(秒)
void engine_debug_hand(int n){g_hand_sel=n;} // 截图对比手模型
void engine_debug_sway(float x,float y){g_vm_sway_x=x;g_vm_sway_y=y;g_vm_sway_vx=g_vm_sway_vy=0;} // 截图转头sway帧
void engine_debug_bob(float phase,float env){g_bob_phase=phase;g_bob_env=env;
  g_bob_y=sinf(phase)*0.024f*env;} // 截图行走起伏某一相位(量地面/刀像素解耦)
// 调试入口同样受DLC门禁:没装单独包不许启用(防--skin/--sticker绕过),且钳制下标防越界
void engine_debug_splash_ready(){g_upd_state=1;g_update_done=true;}
void engine_debug_character_select(){g_state=3;}
void engine_debug_loading(){g_state=2;g_load_stage=2;} // 截图验证加载页(不真加载)
void engine_debug_big_update(){g_state=0;g_upd_state=5;g_upd_ver="1.1.0";g_upd_consent=-1;}
void engine_debug_updating(){g_state=0;g_upd_state=2;g_upd_ver="1.0.3";g_upd_prog=0.45f;} // 截图:小补丁强制更新中 // 截图验证大版本同意页 // 截图验证选择角色页 // 自测用:不联网模拟更新检查完成(离线允许进)
void engine_debug_skin(int i){g_skin_idx=dlc_installed("skins")?((i%7)+7)%7:0;}
void engine_debug_sticker(int i){g_sticker_idx=dlc_installed("stickers")?((i%6)+6)%6:0;}
static bool g_chat_open=false;static std::string g_chat_input;
struct ChatLine{std::string text;float age;};
static vector<ChatLine> g_chat_lines;
static void chat_add(const std::string& t){g_chat_lines.push_back({t,0});
  if(g_chat_lines.size()>8)g_chat_lines.erase(g_chat_lines.begin());}
bool engine_chat_open(){return g_chat_open;}
void engine_debug_knife(int mode){g_knife_out=true;
  if(mode==2)g_inspect_t=1.6f;else if(mode==3)g_swing_t=0.18f;}
void engine_debug_chat(){g_chat_open=true;g_chat_input="hello, look at the river";
  chat_add("P1: nice evening");chat_add("P0: come sit by the fire");} // 游戏时刻(小时)，1天=1现实小时
void engine_set_time_of_day(float h){g_tod=h;}
float engine_time_of_day(){return g_tod;}
static float sun_elev(){
 float a=(g_tod-6.0f)/12.0f*3.14159f;
 return sinf(a);
}
static V3 sun_dir(){
 float a=(g_tod-6.0f)/12.0f*3.14159f;
 V3 to_sun=v3(cosf(a)*0.85f,sinf(a),0.38f);
 if(to_sun.y<-0.08f) to_sun=v3(-cosf(a)*0.6f,0.55f,-0.3f); // 夜晚月光
 return norm(v3(-to_sun.x,-to_sun.y,-to_sun.z));
}
static float day_factor(){
 float e=sun_elev();
 float t=(e+0.13f)/0.30f; t=std::max(0.0f,std::min(1.0f,t));
 return t*t*(3-2*t);
}
static V3 sun_color(){
 float e=sun_elev(),d=day_factor();
 float warm=std::max(0.0f,1.0f-std::abs(e-0.02f)*4.5f); // 日出日落暖光
 V3 day=v3(1.25f,1.12f,0.92f),sunset=v3(1.50f,0.58f,0.26f),moon=v3(0.07f,0.09f,0.15f);
 V3 c=v3(moon.x+(day.x-moon.x)*d,moon.y+(day.y-moon.y)*d,moon.z+(day.z-moon.z)*d);
 c=v3(c.x+(sunset.x-c.x)*warm,c.y+(sunset.y-c.y)*warm,c.z+(sunset.z-c.z)*warm);
 float dim=1.0f-0.38f*g_rain; return v3(c.x*dim,c.y*dim,c.z*dim); // 雨天光线压暗
}
static V3 fog_color(){
 float d=day_factor();float e=sun_elev();
 float warm=std::max(0.0f,1.0f-std::abs(e-0.02f)*4.5f);
 V3 day=v3(0.62f,0.70f,0.78f),night=v3(0.03f,0.045f,0.075f),sunset=v3(0.85f,0.52f,0.36f);
 V3 c=v3(night.x+(day.x-night.x)*d,night.y+(day.y-night.y)*d,night.z+(day.z-night.z)*d);
 c=v3(c.x+(sunset.x-c.x)*warm*0.7f,c.y+(sunset.y-c.y)*warm*0.7f,c.z+(sunset.z-c.z)*warm*0.7f);
 float g=0.16f+0.34f*d,k=g_rain*0.6f; // 雨雾灰
 return v3(c.x+(g-c.x)*k,c.y+(g*1.05f-c.y)*k,c.z+(g*1.12f-c.z)*k);
}

static V3 terrain_color(float x,float z,float h,float slope){
 float dr=fabsf(z-river_z(x)), droad=fabsf(z-road_z(x));
 float n=fbm(x*0.05f,z*0.05f);
 V3 grass=v3(0.07f+0.06f*n,0.19f+0.09f*n,0.05f+0.03f*n);
 V3 dry=v3(0.26f,0.24f,0.10f);
 V3 col=grass*(1-sstep(0.62f,0.8f,n))+dry*sstep(0.62f,0.8f,n);
 V3 dirt=v3(0.30f,0.22f,0.13f);
 float path=sstep(2.6f,1.2f,fabsf(x))*sstep(-84,-76,z)*sstep(-8,-16,z);
 col=col*(1-path*0.8f)+dirt*(path*0.8f);
 V3 sand=v3(0.55f,0.46f,0.30f);
 float sandt=sstep(11,7.5f,dr);
 col=col*(1-sandt)+sand*sandt;
 V3 rock=v3(0.32f,0.32f,0.33f);
 float rockt=sstep(0.55f,0.95f,slope);
 col=col*(1-rockt)+rock*rockt;
 V3 asphalt=v3(0.10f,0.10f,0.11f);
 float at=sstep(5.2f,4.4f,droad);
 col=col*(1-at)+asphalt*at;
 V3 snow=v3(0.88f,0.90f,0.94f);
 float st=sstep(38,58,h)*(1-rockt*0.6f);
 col=col*(1-st)+snow*st;
 if(h<-0.6f)col=col*0.55f+V3{0.10f,0.12f,0.08f}*0.45f;
 return col;
}
static void build_far_terrain(){ // 2x2公里远景地形(10m网格,近景下压0.08防闪烁)
 const float EXT=1000.0f,STEP=10.0f;
 int N=(int)(EXT*2/STEP)+1;
 vector<float> hs(N*N);
 for(int j=0;j<N;j++)for(int i=0;i<N;i++)
  hs[j*N+i]=terrain_h(-EXT+i*STEP,-EXT+j*STEP)-0.08f;
 for(int j=0;j<N-1;j++)for(int i=0;i<N-1;i++){
  float x=-EXT+i*STEP,z=-EXT+j*STEP;
  if(fabsf(x)<130&&fabsf(z)<130)continue; // 近景覆盖区跳过
  V3 p00=v3(x,hs[j*N+i],z),p10=v3(x+STEP,hs[j*N+i+1],z);
  V3 p01=v3(x,hs[(j+1)*N+i],z+STEP),p11=v3(x+STEP,hs[(j+1)*N+i+1],z+STEP);
  V3 n=norm(cross(p01-p00,p10-p00));
  if(n.y<0)n=v3(-n.x,-n.y,-n.z);
  V3 col=terrain_color(x+STEP/2,z+STEP/2,hs[j*N+i],(1-n.y)*2.2f);
  float u=x*0.35f,v=z*0.35f,du=STEP*0.35f;
  g_far_terrain.tri(p00,p01,p11,n,n,n,col,u,v,u,v+du,u+du,v+du);
  g_far_terrain.tri(p00,p11,p10,n,n,n,col,u,v,u+du,v+du,u+du,v);
 }
}
static void build_terrain(){
 const float EXT=125.0f,STEP=0.625f;
 int N=(int)(EXT*2/STEP)+1;
 vector<float> hs(N*N);
 for(int j=0;j<N;j++)for(int i=0;i<N;i++)
  hs[j*N+i]=terrain_h(-EXT+i*STEP,-EXT+j*STEP);
 for(int j=0;j<N-1;j++)for(int i=0;i<N-1;i++){
  float x=-EXT+i*STEP,z=-EXT+j*STEP;
  V3 p00=v3(x,hs[j*N+i],z),p10=v3(x+STEP,hs[j*N+i+1],z);
  V3 p01=v3(x,hs[(j+1)*N+i],z+STEP),p11=v3(x+STEP,hs[(j+1)*N+i+1],z+STEP);
  auto nrm=[&](int ii,int jj){
   float hl=hs[jj*N+std::max(ii-1,0)],hr=hs[jj*N+std::min(ii+1,N-1)];
   float hd=hs[std::max(jj-1,0)*N+ii],hu=hs[std::min(jj+1,N-1)*N+ii];
   return norm(V3{hl-hr,2*STEP,hd-hu});};
  V3 n00=nrm(i,j),n10=nrm(i+1,j),n01=nrm(i,j+1),n11=nrm(i+1,j+1);
  float slope=1.0f-n00.y;
  V3 col=terrain_color(x+STEP/2,z+STEP/2,hs[j*N+i],slope*2.2f);
  float u=x*0.35f,v=z*0.35f,du=STEP*0.35f;
  g_terrain.tri(p00,p01,p11,n00,n01,n11,col,u,v,u,v+du,u+du,v+du);
  g_terrain.tri(p00,p11,p10,n00,n11,n10,col,u,v,u+du,v+du,u+du,v);
 }
}
static void leaf_card(V3 c,float size){
 float yaw=rnd()*6.283f,pitch=(rnd()-0.5f)*1.1f;
 V3 right=v3(cosf(yaw),0,sinf(yaw));
 V3 up=norm(v3(-sinf(yaw)*sinf(pitch),cosf(pitch),cosf(yaw)*sinf(pitch)));
 V3 n=v3(0,1,0); // up normals: even canopy lighting
 V3 col=v3(0.34f+rnd()*0.20f,0.42f+rnd()*0.20f,0.34f+rnd()*0.08f);
 V3 a=c-right*(size/2)-up*(size/2),b=c+right*(size/2)-up*(size/2);
 V3 cc=c+right*(size/2)+up*(size/2),d=c-right*(size/2)+up*(size/2);
 g_leaf.quad(a,b,cc,d,n,col);
 g_leaf.quad(b,a,d,cc,n,col);
}
static void build_tree(float x,float z,float scale){
 float gy=terrain_h(x,z);
 V3 p=v3(x,gy-0.2f,z);vector<V3> pts{p};
 for(int i=0;i<4;i++){p=v3(p.x+(rnd()-0.5f)*0.3f*scale,p.y+1.15f*scale,
  p.z+(rnd()-0.5f)*0.3f*scale);pts.push_back(p);}
 float radii[5]={0.42f,0.30f,0.23f,0.17f,0.11f};
 V3 bark=v3(0.23f,0.16f,0.10f);
 for(int i=0;i<4;i++)tube(g_bark,pts[i],pts[i+1],radii[i]*scale,radii[i+1]*scale,bark,8);
 vector<V3> tips;
 for(int b=0;b<7;b++){
  V3 start=pts[2+(int)(rnd()*2.99f)];
  float ang=b/7.0f*6.283f+(rnd()-0.5f)*0.8f;
  float elev=0.5f+rnd()*0.5f,len=(1.8f+rnd()*1.2f)*scale;
  V3 mid=start+v3(cosf(ang)*len*0.55f,elev*len*0.55f,sinf(ang)*len*0.55f);
  V3 end=start+v3(cosf(ang)*len,elev*len,sinf(ang)*len);
  tube(g_bark,start,mid,0.10f*scale,0.06f*scale,bark,6);
  tube(g_bark,mid,end,0.06f*scale,0.025f*scale,bark,5);
  tips.push_back(end);tips.push_back(mid);
 }
 tips.push_back(pts[4]+V3{0,1.2f*scale,0});
 for(V3 t:tips)for(int k=0;k<44;k++){
  V3 c=t+v3((rnd()+rnd()-1)*0.85f*scale,(rnd()+rnd()-1)*0.7f*scale,
            (rnd()+rnd()-1)*0.85f*scale);
  leaf_card(c,(0.52f+rnd()*0.42f)*scale);
 }
 g_colliders.push_back({x,z,0.45f*scale});
}
static void build_rock(float x,float z,float s){
 // 足迹0.75s圆周最低点落座:下表面在0.75s处约gy-0.13s,取disc+0.12s刚好贴地
 float gy=std::max(std::min(terrain_h(x,z),ground_min_disc(x,z,0.75f*s)+0.12f*s),terrain_h(x,z)-0.22f*s); // 下沉封顶,防陡岸整石埋没
 // 棱角化(2026-12-25):旧版10x14球面+光滑法线=dome馒头石。改低面数+
 // 方向噪声位移+逐面平面法线;各向异性种子由坐标哈希派生,不多吃rnd()
 // 以免扰动后续世界生成序列。底面钳到gy-0.28s防位移后悬空。
 int lat=8,lon=11;float ph=rnd()*6.28f;
 int hx=(int)lroundf(x*7.0f),hz=(int)lroundf(z*7.0f);
 float sx=0.84f+0.36f*hash2(hx,hz),sz=0.84f+0.36f*hash2(hz,hx+31);
 float sy=0.60f+0.24f*hash2(hx+57,hz-13);
 float seed=ph*3.1f+hash2(hx-7,hz+3)*17.0f;
 vector<vector<V3>> pts(lat+1,vector<V3>(lon));
 for(int i=0;i<=lat;i++){float th=i/(float)lat*3.14159f;
  for(int j=0;j<lon;j++){float a=j/(float)lon*6.283f+ph;
   V3 d=v3(sinf(th)*cosf(a),cosf(th),sinf(th)*sinf(a));
   float n=fbm(d.x*1.9f+seed,d.z*1.9f+d.y*1.4f-seed);
   float r=s*(0.80f+0.44f*n+0.05f*sinf(7.0f*d.x+seed)*sinf(6.0f*d.z-seed));
   float py=gy+d.y*r*sy+s*0.35f;
   if(py<gy-0.28f*s)py=gy-0.28f*s;
   pts[i][j]=V3{x+d.x*r*sx,py,z+d.z*r*sz};}}
 V3 col=v3(0.34f,0.34f,0.35f);
 V3 cen=V3{x,gy+s*0.35f,z};
 auto ftri=[&](V3 a,V3 b,V3 c){
  V3 n=norm(cross(b-a,c-a));
  V3 fc=V3{(a.x+b.x+c.x)/3,(a.y+b.y+c.y)/3,(a.z+b.z+c.z)/3};
  if(dot(n,fc-cen)<0)n=V3{-n.x,-n.y,-n.z};
  g_rockm.tri(a,b,c,n,n,n,col);};
 for(int i=0;i<lat;i++)for(int j=0;j<lon;j++){int k=(j+1)%lon;
  ftri(pts[i][j],pts[i][k],pts[i+1][k]);
  ftri(pts[i][j],pts[i+1][k],pts[i+1][j]);}
 g_colliders.push_back({x,z,s*0.85f});
}
static int g_hero_idx=0;
static void hero_leaf_card(V3 c,float size){
 float yaw=rnd()*6.283f,pitch=(rnd()-0.5f)*1.1f;
 V3 right=v3(cosf(yaw),0,sinf(yaw));
 V3 up=norm(v3(-sinf(yaw)*sinf(pitch),cosf(pitch),cosf(yaw)*sinf(pitch)));
 V3 n=v3(0,1,0);
 V3 col=v3(0.34f+rnd()*0.20f,0.42f+rnd()*0.20f,0.34f+rnd()*0.08f);
 V3 a=c-right*(size/2)-up*(size/2),b=c+right*(size/2)-up*(size/2);
 V3 cc=c+right*(size/2)+up*(size/2),d=c-right*(size/2)+up*(size/2);
 g_hero_leaf[g_hero_idx].quad(a,b,cc,d,n,col);
 g_hero_leaf[g_hero_idx].quad(b,a,d,cc,n,col);
}
// 实体树原型：本地坐标，整棵可旋转（倒下）/砍口/分段
static void build_hero_tree(){
 float scale=1.55f;
 V3 p=v3(0,-0.2f,0);vector<V3> pts{p};
 for(int i=0;i<4;i++){p=v3(p.x+(rnd()-0.5f)*0.25f,p.y+1.15f*scale,p.z+(rnd()-0.5f)*0.25f);pts.push_back(p);}
 float radii[5]={0.42f,0.30f,0.23f,0.17f,0.11f};
 V3 bark=v3(0.23f,0.16f,0.10f);
 for(int i=0;i<4;i++)tube(g_hero_bark[g_hero_idx],pts[i],pts[i+1],radii[i]*scale,radii[i+1]*scale,bark,12);
 vector<V3> tips;
 for(int b=0;b<8;b++){
  V3 start=pts[2+(int)(rnd()*2.99f)];
  float ang=b/8.0f*6.283f+(rnd()-0.5f)*0.7f;
  float elev=0.5f+rnd()*0.5f,len=(1.9f+rnd()*1.2f)*scale;
  V3 mid=start+v3(cosf(ang)*len*0.55f,elev*len*0.55f,sinf(ang)*len*0.55f);
  V3 end=start+v3(cosf(ang)*len,elev*len,sinf(ang)*len);
  tube(g_hero_bark[g_hero_idx],start,mid,0.10f*scale,0.06f*scale,bark,7);
  tube(g_hero_bark[g_hero_idx],mid,end,0.06f*scale,0.025f*scale,bark,6);
  tips.push_back(end);tips.push_back(mid);
 }
 tips.push_back(pts[4]+V3{0,1.3f*scale,0});
 for(V3 t:tips)for(int k=0;k<46;k++){
  V3 c=t+v3((rnd()+rnd()-1)*0.9f*scale,(rnd()+rnd()-1)*0.72f*scale,(rnd()+rnd()-1)*0.9f*scale);
  hero_leaf_card(c,(0.52f+rnd()*0.42f)*scale);
 }
 // 木段：圆柱侧面(树皮)+两端年轮切面
 int NU=24;float R=0.34f,L=1.15f;
 for(int j=0;j<NU;j++){int k=(j+1)%NU;
  float a1=j/(float)NU*6.283f,a2=k/(float)NU*6.283f;
  V3 p1=v3(cosf(a1)*R,-L/2,sinf(a1)*R),p2=v3(cosf(a2)*R,-L/2,sinf(a2)*R);
  V3 p3=v3(cosf(a2)*R,L/2,sinf(a2)*R),p4=v3(cosf(a1)*R,L/2,sinf(a1)*R);
  V3 n=v3(cosf(a1),0,sinf(a1));
  g_log_side.quad(p1,p2,p3,p4,n,bark);
  g_log_cap.tri(v3(0,L/2,0),p4,p3,v3(0,1,0),v3(0,1,0),v3(0,1,0),v3(0.7,0.55,0.35));
  g_log_cap.tri(v3(0,-L/2,0),p2,p1,v3(0,-1,0),v3(0,-1,0),v3(0,-1,0),v3(0.7,0.55,0.35));
 }
 // 砍口内壁：V形两面木纹
 V3 wood=v3(0.72,0.56,0.36);
 g_notch.quad(v3(-0.05f,0,-0.30f),v3(-0.05f,0,0.30f),v3(0.42f,0.20f,0.30f),v3(0.42f,0.20f,-0.30f),v3(0,1,0),wood);
 g_notch.quad(v3(-0.05f,0,0.30f),v3(-0.05f,0,-0.30f),v3(0.42f,-0.20f,-0.30f),v3(0.42f,-0.20f,0.30f),v3(0,-1,0),wood);
 // 侧墙+背墙封口，砍口不透光
 g_notch.quad(v3(-0.05f,0,0.30f),v3(0.42f,0.20f,0.30f),v3(0.42f,-0.20f,0.30f),v3(-0.05f,0,0.30f),v3(0,0,1),wood);
 g_notch.tri(v3(-0.05f,0,0.30f),v3(0.42f,-0.20f,0.30f),v3(0.42f,0.20f,0.30f),v3(0,0,1),v3(0,0,1),v3(0,0,1),wood);
 g_notch.tri(v3(-0.05f,0,-0.30f),v3(0.42f,0.20f,-0.30f),v3(0.42f,-0.20f,-0.30f),v3(0,0,-1),v3(0,0,-1),v3(0,0,-1),wood);
 g_notch.quad(v3(-0.05f,-0.02f,-0.30f),v3(-0.05f,-0.02f,0.30f),v3(-0.05f,0.02f,0.30f),v3(-0.05f,0.02f,-0.30f),v3(1,0,0),wood);
}
struct TreeEnt{
 float x,z,gy,scale,rot;
 int variant;
 float notch_h=0,notch_depth=0,notch_ang=0;
 int state=0; // 0站立 1倒下中 2已倒
 float fall=0,fall_dir=0,fall_vel=0;
 float cut_len=0; // 倒下后剩余长度(本地高),0=未锯
};
static vector<TreeEnt> g_trees;
void engine_debug_info(char* buf,int cap){
  float bd=1e9,notch=0;int tstate=-1;
  for(auto&te:g_trees){float d=hypotf(g_cam.x-te.x,g_cam.z-te.z);
    if(d<bd){bd=d;notch=te.notch_depth;tstate=te.state;}}
  snprintf(buf,cap,
   "state=%d menu=%d bp=%d hotbar0=%d equip=%d knife=%d knife_out=%d "
   "skate=%d,%.2f swim=%d skin=%d sticker=%d char=%d player=%d pname=%s menubg=%d bfly_model=%d equip_t=%.2f swing=%.2f insp=%.2f sheathe=%.2f bfly=%.2f rain=%.2f tod=%.2f season=%.4f day=%d cam=%.1f,%.1f,%.1f eyelag=%.3f bob=%.3f sway=%.3f,%.3f in_tent=%d placed=%zu tree_dist=%.1f notch=%.2f tree_state=%d inv=%d,%d,%d,%d,%d,%d label=%s toast=%s ann=%s",
   g_state,(int)g_menu_open,(int)g_backpack_open,g_hotbar_items[0],g_equip_item,
   g_knife_idx,(int)g_knife_out,(int)g_skating,g_skate_speed,(int)g_swimming,g_skin_idx,g_sticker_idx,g_character_idx,g_player_sel,g_player_name.c_str(),(int)(g_tex_menu_bg!=0),(int)(g_mdl_bfly[0].ok&&g_mdl_bfly[1].ok&&g_mdl_bfly[2].ok),g_equip_t,g_swing_t,g_inspect_t,g_sheathe_t,g_bfly_open,g_rain,g_tod,g_season,g_day,g_cam.x,g_cam.y,g_cam.z,
   (g_eye_init?g_cam.y-g_eye_y:0.0f),g_bob_env,g_vm_sway_x,g_vm_sway_y,(int)g_in_tent,g_placed.size(),bd,notch,tstate,g_inv[0],g_inv[1],g_inv[2],g_inv[3],g_inv[4],g_inv[5],g_interact_label.c_str(),g_toast.c_str(),g_announce.c_str());
}static bool g_talk_held=false;static float g_voice_rx_age=99;
static const char* KNIFE_NAMES[10]={"Kitchen Knife","Hunting Knife","Fish Knife","Machete","Dagger","Survival Knife","Folding Knife","Chef Knife","Butterfly Knife","Karambit"};
// IMA ADPCM 对讲编解码 16kHz 20ms帧=320采样->160字节
static const int ADPCM_STEP[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int ADPCM_IDX[16]={-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8};
struct Adpcm{int pred=0,idx=0;
  int decode(int code){int step=ADPCM_STEP[idx];
    int diff=step>>3;if(code&4)diff+=step;if(code&2)diff+=step>>1;if(code&1)diff+=step>>2;
    if(code&8)pred-=diff;else pred+=diff;
    pred=std::max(-32768,std::min(32767,pred));
    idx=std::max(0,std::min(88,idx+ADPCM_IDX[code]));return pred;}
  int encode(int sample){int step=ADPCM_STEP[idx];int diff=sample-pred;
    int code=0;if(diff<0){code=8;diff=-diff;}
    if(diff>=step){code|=4;diff-=step;}
    if(diff>=step>>1){code|=2;diff-=step>>1;}
    if(diff>=step>>2)code|=1;
    decode(code);return code;}
};
static Adpcm g_adpcm_enc,g_adpcm_dec;
static short g_mic_buf[320];static int g_mic_n=0;
void engine_voice_input(const short* pcm,int n){
  if(!g_talk_held)return;
  for(int i=0;i<n;i++){
    g_mic_buf[g_mic_n++]=pcm[i];
    if(g_mic_n==320){
      unsigned char out[160];
      for(int j=0;j<160;j++)
        out[j]=(unsigned char)(g_adpcm_enc.encode(g_mic_buf[j*2])|
              (g_adpcm_enc.encode(g_mic_buf[j*2+1])<<4));
      net_send_voice(out,160);g_mic_n=0;
    }
  }
}

struct LogEnt{float x,z,gy,rot,len=1.15f;};
static vector<LogEnt> g_logs;
static void build_world(){
 // 预置演示：营地旁挖好的坑+土堆
 for(int k=0;k<9;k++)dig_at(-2.6f,-35.2f,0.95f,-0.16f);
 for(int k=0;k<5;k++)dig_at(-1.3f,-35.0f,0.65f,0.10f);
 build_terrain();
 // forest
 int trees=0,tries=0;
 while(trees<170&&tries<2400){tries++;
  float x=-112+rnd()*224,z=-112+rnd()*224;
  if(fabsf(z-river_z(x))<14)continue;
  if(fabsf(z-road_z(x))<10)continue;
  if(hypotf(x,z+38)<13)continue;
  if(fabsf(x)<4&&z>-84&&z<-8)continue;
  if(terrain_h(x,z)>15)continue;
  TreeEnt te;te.x=x;te.z=z;te.gy=terrain_h(x,z);
  te.scale=0.85f+rnd()*0.55f;te.rot=rnd()*6.283f;te.variant=(int)(rnd()*3.99f);
  g_trees.push_back(te);
  g_colliders.push_back({x,z,0.55f*te.scale});
  trees++;}
 // rocks
 for(int i=0;i<70;i++){
  float x,z;
  if(rnd()<0.55f){x=-105+rnd()*210;
   z=river_z(x)+(rnd()<0.5f?-1:1)*(8.5f+rnd()*4.5f);}
  else{x=-100+rnd()*200;z=-100+rnd()*200;}
  build_rock(x,z,0.5f+rnd()*1.9f);}
 // 草：真草叶几何，四种样子混生（绿草/枯草/三叶草/野花）
 int placed=0;
 tries=0;
 auto blade=[&](float x,float y,float z,float h,float w,float yaw,float bend,V3 col,V3 tip){
   V3 dir=v3(cosf(yaw),0,sinf(yaw)),side=v3(-sinf(yaw),0,cosf(yaw));
   V3 prevL,prevR;float prevT=0;
   for(int seg=0;seg<=2;seg++){
     float t=seg/2.0f;
     float ww=w*(1.0f-t*0.85f);
     V3 c=v3(x,y,z)+dir*(bend*t*t)+v3(0,h*t,0);
     V3 L=c-side*ww,R=c+side*ww;
     if(seg>0){
       V3 cc=col+(tip-col)*prevT;
       // uv.y = 高度比例，着色器做根部暗尖部亮
       g_grass.tri(prevL,prevR,R,v3(0,1,0),v3(0,1,0),v3(0,1,0),cc,0,prevT,1,prevT,1,t);
       g_grass.tri(prevL,R,L,v3(0,1,0),v3(0,1,0),v3(0,1,0),cc,0,prevT,1,t,0,t);
     }
     prevL=L;prevR=R;prevT=t;
   }
 };
 while(placed<8000&&tries<80000){tries++;
  float x,z;
  if(rnd()<0.66f){x=(rnd()+rnd()-1)*44;z=-30+(rnd()+rnd()-1)*44;}
  else{x=-108+rnd()*216;z=-108+rnd()*216;}
  if(fabsf(z-river_z(x))<8.6f)continue;
  if(fabsf(z-road_z(x))<6.2f)continue;
  if(x*x+(z+38)*(z+38)<9.0f)continue;
  if((x-1.2f)*(x-1.2f)+(z+36.4f)*(z+36.4f)<1.2f)continue;
  if((x+2.6f)*(x+2.6f)+(z+35.2f)*(z+35.2f)<2.6f)continue;
  float y=terrain_h(x,z)-0.02f;
  if(y>13)continue;
  float species=rnd();
  int blades=species<0.55f?9:(species<0.75f?7:(species<0.92f?6:5));
  for(int b=0;b<blades;b++){
    float bx=x+(rnd()-0.5f)*0.22f,bz=z+(rnd()-0.5f)*0.22f;
    float by=terrain_h(bx,bz)-0.02f;
    float yaw=rnd()*6.283f;
    if(species<0.55f){ // 绿草：细长
      float g=0.30f+rnd()*0.22f;
      blade(bx,by,bz,0.34f+rnd()*0.30f,0.016f,yaw,0.10f+rnd()*0.16f,
            v3(0.10f,0.22f,0.07f),v3(0.30f,g+0.18f,0.14f));
    }else if(species<0.75f){ // 枯草：黄、弯得厉害
      blade(bx,by,bz,0.30f+rnd()*0.24f,0.014f,yaw,0.22f+rnd()*0.22f,
            v3(0.32f,0.26f,0.12f),v3(0.62f,0.52f,0.26f));
    }else if(species<0.92f){ // 三叶草：宽叶矮
      blade(bx,by,bz,0.13f+rnd()*0.09f,0.045f,yaw,0.05f+rnd()*0.06f,
            v3(0.08f,0.26f,0.10f),v3(0.20f,0.48f,0.20f));
    }else{ // 野花：细茎+彩色花头
      float h=0.30f+rnd()*0.22f;
      blade(bx,by,bz,h,0.010f,yaw,0.06f+rnd()*0.08f,
            v3(0.10f,0.24f,0.08f),v3(0.24f,0.44f,0.16f));
      V3 fc=v3(bx+cosf(yaw)*0.08f,by+h+0.02f,bz+sinf(yaw)*0.08f);
      V3 cols[4]={v3(0.85,0.75,0.25),v3(0.88,0.45,0.55),v3(0.92,0.90,0.85),v3(0.60,0.45,0.80)};
      V3 fcol=cols[(int)(rnd()*3.99f)];
      float fr=0.035f;
      g_grass.quad(fc+v3(-fr,0,0),fc+v3(fr,0,0),fc+v3(fr,fr*1.4f,0),fc+v3(-fr,fr*1.4f,0),v3(0,1,0),fcol);
      g_grass.quad(fc+v3(0,0,-fr),fc+v3(0,0,fr),fc+v3(0,fr*1.4f,fr),fc+v3(0,fr*1.4f,-fr),v3(0,1,0),fcol);
    }
  }
  placed++;}
 // campfire: stone ring + logs
 float campx=0,campz=-38,cy=terrain_h(campx,campz);
 for(int i=0;i<9;i++){float a=i/9.0f*6.283f;
  build_rock(campx+cosf(a)*1.05f,campz+sinf(a)*1.05f,0.30f+rnd()*0.14f);}
 for(int i=0;i<5;i++){float a=i/5.0f*6.283f+0.4f;
  tube(g_props,v3(campx+cosf(a)*0.62f,cy+0.10f,campz+sinf(a)*0.62f),
       v3(campx+cosf(a)*0.08f,cy+0.52f,campz+sinf(a)*0.08f),
       0.075f,0.06f,V3{0.20f,0.13f,0.08f},6);}
 // 切肉树桩台
 tube(g_bark,v3(1.2f,terrain_h(1.2f,-36.4f),-36.4f),
      v3(1.2f,terrain_h(1.2f,-36.4f)+0.6f,-36.4f),0.55f,0.55f,v3(0.5,0.38,0.26),14);
 // sit log
 tube(g_props,V3{2.0f,cy+0.30f,-36.2f},V3{4.6f,cy+0.30f,-35.4f},
      0.30f,0.28f,V3{0.26f,0.18f,0.11f},9);
 g_colliders.push_back({3.3f,-35.8f,1.1f});
 { // 营地实物碰撞(防穿模)
   const float cp[][3]={{4.6f,-35.5f,1.3f},{3.4f,-34.2f,0.45f},
     {-5.2f,-35.8f,0.55f},{-4.3f,-36.4f,0.5f},{-3.4f,-38.6f,0.7f},
     {0.6f,-36.2f,0.75f},{0.0f,-38.0f,1.15f},{-2.6f,-33.6f,0.4f},{-3.6f,-32.4f,0.4f},
     {-7.6f,-29.5f,1.2f},{1.2f,-41.6f,0.3f},{-1.05f,-37.3f,0.35f},{-4.6f,-31.5f,0.35f},
     {3.2f,-39.6f,0.38f},{4.1f,-39.9f,0.32f},   // 南瓜x2(审计补:旧版可穿)
     {-2.6f,-37.6f,0.28f},{-6.9f,-30.2f,0.30f}, // 提灯/桨
     {-16.0f,-54.0f,0.85f},                     // 熊
     {1.2f,-36.4f,0.58f},                       // 切肉树桩台
     {-3.5f,-33.0f,0.55f},                      // 预置砍口树(旧版漏登记)
     {-8.6f,-28.6f,0.80f},{-6.6f,-30.4f,0.80f}}; // 独木舟两端(中心r1.2盖不住长艇)
   g_colliders.push_back({6.0f,road_z(6.0f),0.45f}); // 路边滑板
   for(auto&c:cp)g_colliders.push_back({c[0],c[1],c[2]});
   for(int i=0;i<5;i++)g_colliders.push_back({2.0f+i*1.02f,-40.5f,0.55f}); // 篱笆
   // 真AABB碰撞箱:桌/箱/桶/树桩/柴堆/篱笆/帐篷三面墙(留门)
   auto box=[&](float cx,float cz,float hx,float hz,float top){
     g_boxes.push_back({cx-hx,cx+hx,cz-hz,cz+hz,top});};
   box(4.6f,-35.5f,0.95f,0.55f,0.78f);   // 野餐桌(可站)
   box(-5.2f,-35.8f,0.42f,0.42f,0.62f);  // 木箱
   box(-4.3f,-36.4f,0.36f,0.36f,0.92f);  // 酒桶
   box(0.6f,-36.2f,0.55f,0.55f,0.66f);   // 砍柴树桩
   box(-3.4f,-38.6f,0.65f,0.45f,0.55f);  // 柴堆
   box(3.4f,-34.2f,0.30f,0.30f,0.48f);   // 椅子
   for(int i=0;i<5;i++)box(2.0f+i*1.02f,-40.5f,0.51f,0.09f,0.85f); // 篱笆
   // 帐篷墙:中心(-6.2,-33.5) 半宽1.35,南面留门
   box(-6.2f,-34.85f,1.35f,0.12f,2.2f);
   box(-7.55f,-33.5f,0.12f,1.35f,2.2f);
   box(-4.85f,-33.5f,0.12f,1.35f,2.2f);
 }
 // water: river strip following bend + downstream plane
 for(float x=-1000;x<1000;x+=4){
  float z0=river_z(x),z1=river_z(x+4);
  V3 a=v3(x,-0.55f,z0-10),b=v3(x+4,-0.55f,z1-10),c=v3(x+4,-0.55f,z1+10),d=v3(x,-0.55f,z0+10);
  V3 n=v3(0,1,0),col=v3(1,1,1);
  g_water.quad(a,d,c,b,n,col); // 绕序朝上,否则背面剔除整条河不可见
 }
 // sky dome (inverted sphere, drawn with depth LEQUAL)
 {
  int lat=16,lon=24;
  vector<vector<V3>> pts(lat+1,vector<V3>(lon));
  for(int i=0;i<=lat;i++){float th=i/(float)lat*3.14159f;
   for(int j=0;j<lon;j++){float a=j/(float)lon*6.283f;
    pts[i][j]=v3(sinf(th)*cosf(a),cosf(th),sinf(th)*sinf(a))*400.0f;}}
  V3 n=v3(0,1,0),col=v3(1,1,1);
  for(int i=0;i<lat;i++)for(int j=0;j<lon;j++){int k=(j+1)%lon;
   g_sky.tri(pts[i][j],pts[i+1][k],pts[i][k],n,n,n,col);
   g_sky.tri(pts[i][j],pts[i+1][j],pts[i+1][k],n,n,n,col);}
 }
 { // 牛排实体：厚切肉排（超椭圆截面+倒角），不是肉饼
  const int NU=36;
  struct Ring{float y,sc;};
  Ring rings[5]={{-0.030f,0.86f},{-0.022f,0.99f},{0.0f,1.0f},{0.022f,0.99f},{0.030f,0.86f}};
  vector<vector<V3>> pts(5,vector<V3>(NU));
  for(int i=0;i<5;i++)for(int j=0;j<NU;j++){
   float th=j/(float)NU*6.28318f;
   float c=cosf(th),sn=sinf(th);
   float ex=0.62f; // 超椭圆指数：更方更像肉排
   float px=(c<0?-1:1)*powf(fabsf(c),ex)*0.165f;
   float pz=(sn<0?-1:1)*powf(fabsf(sn),ex)*0.105f;
   float wob=1.0f+0.05f*sinf(th*3+1.2f)+0.03f*sinf(th*7);
   pts[i][j]=v3(px*rings[i].sc*wob,rings[i].y,pz*rings[i].sc*wob);
  }
  for(int i=0;i<4;i++)for(int j=0;j<NU;j++){int k=(j+1)%NU;
   V3 n1=norm(cross(pts[i][k]-pts[i][j],pts[i+1][k]-pts[i][j]));
   g_meat.tri(pts[i][j],pts[i][k],pts[i+1][k],n1,n1,n1,v3(0.5,0.15,0.13));
   g_meat.tri(pts[i][j],pts[i+1][k],pts[i+1][j],n1,n1,n1,v3(0.5,0.15,0.13));}
  // 顶/底面扇形
  for(int j=0;j<NU;j++){int k=(j+1)%NU;
   g_meat.tri(v3(0,0.031f,0),pts[4][k],pts[4][j],v3(0,1,0),v3(0,1,0),v3(0,1,0),v3(0.5,0.15,0.13));
   g_meat.tri(v3(0,-0.031f,0),pts[0][j],pts[0][k],v3(0,-1,0),v3(0,-1,0),v3(0,-1,0),v3(0.5,0.15,0.13));}
 }
 g_terrain.upload();g_props.upload();g_bark.upload();g_rockm.upload();g_leaf.upload();g_meat.upload();for(int i=0;i<4;i++){g_hero_idx=i;build_hero_tree();g_hero_bark[i].upload();g_hero_leaf[i].upload();}
 { // 预置演示：砍口树/倒树/木段
   TreeEnt a;a.x=-3.5f;a.z=-33.0f;a.gy=terrain_h(a.x,a.z);a.scale=1.0f;a.rot=0.4f;a.variant=0;
   a.notch_h=1.15f;a.notch_depth=0.0f;a.notch_ang=0.9f;g_trees.push_back(a);
   TreeEnt b;b.x=5.5f;b.z=-30.0f;b.gy=terrain_h(b.x,b.z);b.scale=1.0f;b.rot=0.5f;b.variant=1;
   b.state=2;b.fall=1.43f;b.fall_dir=0.0f;g_trees.push_back(b);
   for(int i=0;i<3;i++){LogEnt l;l.x=2.6f+i*0.85f;l.z=-34.6f+(i%2)*0.5f;
     l.rot=0.4f+i*0.35f;
     l.gy=ground_min_along(l.x,l.z,l.rot,0.58f)+0.29f;g_logs.push_back(l);}
 }g_log_side.upload();g_log_cap.upload();g_notch.upload();
 build_far_terrain();g_far_terrain.upload();
 g_grass.upload();g_water.upload();g_sky.upload();
 fprintf(stderr,"world: terrain=%zu props=%zu leaf=%zu grass=%zu colliders=%zu\n",
  g_terrain.idx.size()/3,g_props.idx.size()/3,g_leaf.idx.size()/3,
  g_grass.idx.size()/3,g_colliders.size());
}

extern "C" {
void api_log(const char* m){printf("[py] %s\n",m);}
void api_dig(float x,float z,float d){
  dig_at(x,z,0.62f,d);
  g_terrain.v.clear();g_terrain.idx.clear();
  build_terrain();g_terrain.upload();
}
int api_tree_count(){return (int)g_trees.size();}
float api_terrain_h(float x,float z){return terrain_h(x,z);}
void api_set_time(float h){g_tod=h;}
float api_get_time(){return g_tod;}
}
bool engine_init(){
 load_save(); // 恢复角色/名字/时间/季节/快捷栏(位置进世界时用)
 g_prog_lit=compile_prog(VS_LIT,FS_LIT);
 g_prog_depth=compile_prog(VS_DEPTH,FS_DEPTH);
 g_prog_sky=compile_prog(VS_SKY,FS_SKY);
 g_prog_water=compile_prog(VS_WATER,FS_WATER);
 g_prog_part=compile_prog(VS_PART,FS_PART);
 g_prog_ui=compile_prog(VS_UI,FS_UI);
 g_prog_blit=compile_prog(VS_UI,FS_BLIT);
 g_prog_fire=compile_prog(VS_FIRE,FS_FIRE);
 g_prog_text=compile_prog(VS_TEXT,FS_TEXT);
 g_prog_fade=compile_prog(VS_UI,"#version 330 core\nin vec2 uv;uniform vec4 col;uniform vec4 rect;out vec4 frag;\nvoid main(){if(uv.x<rect.x||uv.x>rect.z||uv.y<rect.y||uv.y>rect.w)discard;frag=col;}");
 g_prog_menu=compile_prog(VS_UI,FS_MENU);
 g_tex_menu_bg=load_menu_bg(); // 只加载菜单主视觉贴图,不加载世界
 glGenTextures(1,&g_font_tex);glBindTexture(GL_TEXTURE_2D,g_font_tex);
 glTexImage2D(GL_TEXTURE_2D,0,0x8229,FONT2_COLS*FONT2_CELL,FONT2_ROWS*FONT2_CELL,0,0x1903,GL_UNSIGNED_BYTE,FONT2_ATLAS);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glGenVertexArrays(1,&g_text_vao);glGenBuffers(1,&g_text_vbo);
 glGenVertexArrays(1,&g_part_vao);
 glEnable(GL_PROGRAM_POINT_SIZE);
 g_tex_detail=tex_detail();g_tex_leaf=tex_leafcard();g_tex_grass=tex_grasscard();
 g_tex_grass_g=load_raw_tex("grass_diff");g_tex_ground=load_raw_tex("ground_diff");
 g_tex_sand=load_raw_tex("sand_diff");g_tex_rock=load_raw_tex("rock_diff");
 g_tex_asphalt=load_raw_tex("asphalt_diff");g_tex_bark=load_raw_tex("bark_diff");
 g_tex_grass_n=load_raw_tex("grass_nor");g_tex_bark_n=load_raw_tex("bark_nor");
 g_tex_rock_n=load_raw_tex("rock_nor");
 g_tex_litter=load_raw_tex("forest_floor_diff");
 // shadow map
 glGenTextures(1,&g_shadow_tex);glBindTexture(GL_TEXTURE_2D,g_shadow_tex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,2048,2048,0,
  GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glGenFramebuffers(1,&g_shadow_fbo);glBindFramebuffer(GL_FRAMEBUFFER,g_shadow_fbo);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,g_shadow_tex,0);
 glDrawBuffers(0,nullptr);
 GLenum st=glCheckFramebufferStatus(GL_FRAMEBUFFER);
 if(st!=GL_FRAMEBUFFER_COMPLETE)fprintf(stderr,"shadow fbo incomplete %u\n",st);
 glBindFramebuffer(GL_FRAMEBUFFER,0);
 g_canvas.assign(CANVAS_W*CANVAS_H*4,255);
 for(int i=0;i<CANVAS_W*CANVAS_H;i++){g_canvas[i*4]=248;g_canvas[i*4+1]=244;g_canvas[i*4+2]=232;g_canvas[i*4+3]=255;}
 glGenTextures(1,&g_canvas_tex);glBindTexture(GL_TEXTURE_2D,g_canvas_tex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,CANVAS_W,CANVAS_H,0,GL_RGBA,GL_UNSIGNED_BYTE,g_canvas.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 return true; // 只初始化菜单所需(着色器/字体),世界等点进入后分阶段加载
}
bool engine_load_world_step(){ // 每调用推进一阶段,返回true=全部加载完
 switch(g_load_stage){
  case 0: {
 load_cfm("island_tree",g_mdl_tree);load_cfm("island_tree_lod",g_mdl_tree_lod);
 load_cfm("fern",g_mdl_fern);
 load_cfm("boulder",g_mdl_boulder);
 {const char* pn[6]={"grass_medium_02","nettle_plant","rock_moss_set_01",
   "tree_stump_01","dead_tree_trunk","food_apple_01"};
  for(int i=0;i<6;i++)load_cfm(pn[i],g_mdl_props[i]);}
   } break;
  case 1: {
 {const char* sn2[6]={"tent","easel_real","skateboard","rabbit","fishing_rod","frying_pan"};
  for(int i=0;i<6;i++)load_cfm(sn2[i],g_mdl_scene[i]);
  const char* kn[9]={"hunting_knife","fish_knife","machete","ornate_medieval_dagger","survival_knife","folding_knife","chef_knife",nullptr,"karambit_knife"};
  for(int i=0;i<9;i++)if(kn[i])load_cfm(kn[i],g_mdl_knives[i]);
  // 蝴蝶刀 Tanky 真模型拆三件(tools/convert_butterfly.py):blade/grip1/grip2 各以铰链为原点
  load_cfm("butterfly_blade",g_mdl_bfly[0]);load_cfm("butterfly_grip1",g_mdl_bfly[1]);
  load_cfm("butterfly_grip2",g_mdl_bfly[2]);
  load_cfm("kitchen_knife",g_mdl_cleaver);load_cfm("vintage_video_camera",g_mdl_tools[0]);
  load_cfm("binder_notebook",g_mdl_tools[1]);
  load_cfm("plastic_thermos",g_mdl_tools[2]);
  load_cfm("vintage_day_bed",g_mdl_tools[3]);
  load_cfm("hand_rig_grip",g_mdl_hand);load_cfm("hand_rig_relax",g_mdl_hand_relax);
  load_cfm("hand_fist",g_mdl_hand_fist);load_cfm("hand_grip",g_mdl_hand_grip2); // Mint CC0握拳/握持,替张开手掌
  load_cfm("hand_pose_open",g_mdl_hand_pose[0]);load_cfm("hand_pose_half",g_mdl_hand_pose[1]);
  load_cfm("hand_pose_grip",g_mdl_hand_pose[2]);load_cfm("hand_pose_flick",g_mdl_hand_pose[3]); // MRTK3骨骼烘焙姿势
  load_cfm("garlic",g_mdl_food[0]);load_cfm("lamb_ribs",g_mdl_food[1]);
  load_cfm("raw_meat",g_mdl_food[2]);load_cfm("bread_roll",g_mdl_food[3]);
  load_cfm("roasted_piglet",g_mdl_food[4]);
   } break;
  case 2: {
  {const char* cn[27]={"wooden_axe","handsaw_wood","rusted_spade_01",
    "wooden_lantern_01","brass_pot_01","wooden_bucket_01","wooden_crate_01",
    "barrel_03","wooden_picnic_table","painted_wooden_chair_01",
    "wooden_bowl_01","carved_wooden_plate","vintage_electric_kettle","sweet_potato",
    "kenney_bear","kenney_canoe","kenney_canoe_paddle","kenney_bedSingle",
    "kenney_fence_simple","kenney_sign","kenney_crop_pumpkin","kenney_crop_carrot",
    "kenney_log_stack","kenney_tent_detailedOpen",
    "flower_gazania","periwinkle_plant","weed_plant_02"};
   for(int i=0;i<27;i++)load_cfm(cn[i],g_mdl_camp[i]);}}
   } break;
  case 3: {
 build_world();
 for(int i=0;i<160;i++){ // 蕨类：林下/河岸
   float x=(rnd()+rnd()-1)*70,z=-30+(rnd()+rnd()-1)*70;
   if(fabsf(z-river_z(x))<7.5f||fabsf(z-road_z(x))<5.5f)continue;
   if(x*x+(z+38)*(z+38)<16.0f)continue;
   g_ferns.push_back({x,z,terrain_h(x,z)-0.03f,rnd()*6.283f,0.65f+rnd()*0.55f});
 }
 for(int i=0;i<36;i++){ // 真岩石：河岸+散布
   float x=-100+rnd()*200;
   float z=(rnd()<0.6f)?river_z(x)+(rnd()<0.5f?-1:1)*(8.0f+rnd()*4.0f):-90+rnd()*180;
   if(x*x+(z+38)*(z+38)<25.0f)continue;
   float bsc=0.9f+rnd()*1.8f; // 模型底y=-0.055,足迹半径约0.62*scale
   float bgy=std::max(std::min(terrain_h(x,z)-0.15f,ground_min_disc(x,z,0.5f*bsc)-0.02f),terrain_h(x,z)-0.50f);
   g_boulders.push_back({x,z,bgy,rnd()*6.283f,bsc});
 }
 // 开源真资产散布（Poly Haven CC0）
 for(int i=0;i<260;i++){ // 草丛
   float x=(rnd()+rnd()-1)*55,z=-30+(rnd()+rnd()-1)*55;
   if(fabsf(z-river_z(x))<8.0f||fabsf(z-road_z(x))<5.5f)continue;
   if(x*x+(z+38)*(z+38)<9.0f)continue;
   g_props2.push_back({0,-1,x,z,terrain_h(x,z)-0.02f,rnd()*6.283f,1.5f+rnd()*1.1f});
 }
 for(int i=0;i<70;i++){ // 荨麻
   float x=(rnd()+rnd()-1)*60,z=-30+(rnd()+rnd()-1)*60;
   if(fabsf(z-river_z(x))<8.0f||fabsf(z-road_z(x))<5.5f)continue;
   g_props2.push_back({1,-1,x,z,terrain_h(x,z)-0.02f,rnd()*6.283f,2.2f+rnd()*1.6f});
 }
 for(int i=0;i<14;i++){ // 苔藓石（每实例取一组变体）
   float x=-90+rnd()*180;
   float z=(rnd()<0.6f)?river_z(x)+(rnd()<0.5f?-1:1)*(8.5f+rnd()*5.0f):-80+rnd()*160;
   if(x*x+(z+38)*(z+38)<25.0f)continue;
   float msc=0.7f+rnd()*0.7f;
   float mgy=std::max(std::min(terrain_h(x,z)-0.25f,ground_min_disc(x,z,1.0f*msc)-0.10f),terrain_h(x,z)-0.55f);
   g_props2.push_back({2,(int)(rnd()*5.99f),x,z,mgy,rnd()*6.283f,msc});
 }
 for(int i=0;i<8;i++){ // 真树桩
   float x=(rnd()+rnd()-1)*65,z=-30+(rnd()+rnd()-1)*65;
   if(fabsf(z-river_z(x))<9.0f||x*x+(z+38)*(z+38)<30.0f)continue;
   g_props2.push_back({3,-1,x,z,terrain_h(x,z)-0.10f,rnd()*6.283f,0.9f+rnd()*0.6f});
 }
 for(int i=0;i<10;i++){ // 枯树干
   float x=(rnd()+rnd()-1)*70,z=-30+(rnd()+rnd()-1)*70;
   if(fabsf(z-river_z(x))<9.0f||x*x+(z+38)*(z+38)<25.0f)continue;
   float rot=rnd()*6.283f,sc=0.9f+rnd()*0.8f; // 模型长约3.04m,底面y=-0.027
   float gy=ground_min_along(x,z,rot,1.52f*sc)-0.06f+0.027f*sc;
   g_props2.push_back({4,-1,x,z,gy,rot,sc});
 }
 for(int i=0;i<5;i++){ // 苹果：营地树桩边
   float x=1.05f+rnd()*0.55f,z=-36.15f+rnd()*0.3f;
   g_props2.push_back({5,-1,x,z,terrain_h(1.2f,-36.4f)+0.62f,rnd()*6.283f,1.0f});
 }
   } break;
  case 4: {
 audio_init(48000);
 {const char* sn[7]={"grass","dirt","sand","snow","wood","asphalt","leaf"};
  for(int i=0;i<7;i++)for(int j=0;j<4;j++){
    char path[256];snprintf(path,sizeof(path),"assets/audio/step_%s_%d.wav",sn[i],j);
    g_step_samples[i][j]=audio_load_wav(path);}
  const char* an[5]={"birds","stream","wind","fire","rain"};
  for(int i=0;i<5;i++){char path[256];
    snprintf(path,sizeof(path),"assets/audio/amb_%s.wav",an[i]);
    g_amb_samples[i]=audio_load_wav(path);
    if(g_amb_samples[i]>=0)audio_set_loop(g_amb_samples[i],0.0f);}
  for(int i=0;i<3;i++){char path[256];
    snprintf(path,sizeof(path),"assets/audio/pistol_fire_%d.wav",i);
    g_pistol_samples[i]=audio_load_wav(path);}}
   } break;
  case 5: {
 scripting_init();
   g_world_loaded=true;} break;
  default:return true;
 }
 g_load_stage++;
 return g_load_stage>=6;
}
void engine_ensure_world(){while(!g_world_loaded)engine_load_world_step();}

void engine_resize(int w,int h){g_w=w;g_h=h;
 // 内部分辨率锁档(2026-12-25所有者实机:掏刀地面瞎晃):按窗口像素一次定档,
 // 游戏中永不随帧率跳变。旧动态缩放fps<48每0.6s降0.05/>57升回,掏刀掉帧
 // 触发全屏缩放来回跳+bloom采样间距变=地面晃/吹白。Mac 2560x1440->0.75=1920x1080。
 double px=(double)w*h; double sc=px>2073600.0?sqrt(2073600.0/px):1.0;
 if(sc<0.5)sc=0.5; g_render_scale=(float)sc;}
void engine_set_camera(float x,float y,float z,float yaw_deg,float pitch_deg){
 engine_ensure_world();g_state=1;g_cam=V3{x,y,z};g_yaw=yaw_deg*0.0174533f;g_pitch=pitch_deg*0.0174533f;
 g_eye_y=y;g_eye_v=0;g_eye_init=true;g_prev_yaw=g_yaw;g_prev_pitch=g_pitch;g_sway_init=true;g_vm_sway_x=g_vm_sway_y=g_vm_sway_vx=g_vm_sway_vy=0;}
float engine_fps(){return g_fps;}

bool engine_net_host(int port){return net_host(port);}
bool engine_net_join(const char* ip,int port){return net_join(ip,port);}
// 兔子:有状态动物(旧版只是渲染里按time绕营地转圈,玩家可直接穿身、也不会躲人)。
// 位置单一来源:g_rabbit_x/z 由update推进,渲染与玩家碰撞共用同一坐标,不再各算各的。
// 定版"动物逃跑AI":玩家进3.2m就蹦跳逃开,平时在营地椭圆内慢逛/停下吃草,越界往回拐不进河。
static float g_rabbit_x=9.0f,g_rabbit_z=-36.0f,g_rabbit_yaw=0,g_rabbit_hop=0;
static float g_rabbit_t=0,g_rabbit_speed=0;
// 相机(2026-12-25):手持相机右键拍照,左键仍放下相机。拍照帧藏HUD/viewmodel,
// blit后读默认帧缓冲真落盘PPM到 ~/shuttleforge-cut-photos/(SHUTTLEFORGE_CUT_PHOTO_DIR可覆盖,自测用),
// 存不上明说不假装。旧版相机只有放置/收回,右键按了没反应。
static bool g_photo_pending=false; static float g_photo_flash=-1; // 闪光年龄s,-1无
static int g_photo_count=0; static std::string g_photo_last;
static void camera_click(){ if(!g_photo_pending)g_photo_pending=true; }
static void camera_capture_frame(){ // engine_render blit后调用
  if(!g_photo_pending)return; g_photo_pending=false;
  int w=g_w,h=g_h; if(w<16||h<16)return;
  vector<unsigned char> px((size_t)w*h*3);
  glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,px.data());
  const char* env=getenv("SHUTTLEFORGE_CUT_PHOTO_DIR");
  std::string dir;
  if(env&&*env)dir=env;
  else{const char* hm=getenv("HOME"); if(!hm||!*hm)hm=getenv("USERPROFILE");
    dir=(hm&&*hm)?std::string(hm)+"/shuttleforge-cut-photos":std::string("shuttleforge-cut-photos");}
  CF_MKDIR(dir.c_str());
  char path[1024];
  snprintf(path,sizeof(path),"%s/photo-%lld-%d.ppm",dir.c_str(),
           (long long)time(nullptr),g_photo_count+1);
  FILE* f=fopen(path,"wb");
  if(!f){g_toast="照片没存上";g_toast_age=0;return;}
  fprintf(f,"P6\n%d %d\n255\n",w,h);
  for(int y=h-1;y>=0;y--)fwrite(&px[(size_t)y*w*3],1,(size_t)w*3,f);
  fclose(f);
  g_photo_count++; g_photo_last=path; g_photo_flash=0;
  g_toast="拍好了，照片存好了"; g_toast_age=0;
}
int engine_debug_photo_count(){return g_photo_count;}
void engine_debug_photo_path(char* buf,int cap){
  snprintf(buf,cap,"%s",g_photo_last.c_str());}
static bool bob_in_water(float x,float z){
  return fabsf(z-river_z(x))<8.0f&&terrain_h(x,z)<-0.55f;}
static void fishing_click(){ // 右键:抛竿/收线;咬钩窗口内收线=钓到
  if(g_cast_state==0){
    float dist=std::max(4.0f,std::min(10.0f,7.0f+g_pitch*4.0f));
    g_cast_x0=g_cam.x+sinf(g_yaw)*0.6f;g_cast_y0=g_cam.y-0.1f;
    g_cast_z0=g_cam.z+cosf(g_yaw)*0.6f;
    g_cast_x1=g_cam.x+sinf(g_yaw)*dist;g_cast_z1=g_cam.z+cosf(g_yaw)*dist;
    g_float_x=g_cast_x0;g_float_y=g_cast_y0;g_float_z=g_cast_z0;
    g_cast_t=0;g_cast_state=1;g_cast_count++;
    g_swing_t=0;g_swing_heavy=false; // 甩竿动作复用挥砍曲线
  }else if(g_cast_state==3){
    static const char* sp[4]={"鲫鱼","鲤鱼","鲈鱼","虹鳟"};
    float h=fract_sinf(g_cast_count*17.31f+g_float_x*0.37f+g_float_z*0.53f);
    int k=std::min(3,(int)(h*4.0f));
    float jin=0.3f+fract_sinf(g_cast_count*7.77f+2.0f)*(k==3?1.2f:2.5f);
    char buf[96];snprintf(buf,sizeof(buf),"钓到%s %.1f斤（背包+1）",sp[k],jin);
    g_toast=buf;g_toast_age=0;g_cast_state=0;inv_add(6,1); // 背包鱼+1并落盘
  }else if(g_cast_state==2){
    g_toast=bob_in_water(g_float_x,g_float_z)?"收线太早，鱼跑了":"浮漂落在岸上，朝河面抛";
    g_toast_age=0;g_cast_state=0;
  } // 浮漂飞行中右键不打断
}
static void fishing_update(float dt){
  if(g_cast_state==0)return;
  if(g_equip_item!=12){g_cast_state=0;return;} // 切走/放下鱼竿自动收线,不留幽灵浮漂
  if(g_cast_state>1&&hypotf(g_cam.x-g_float_x,g_cam.z-g_float_z)>16.0f){
    g_cast_state=0;g_toast="走太远，鱼线断了";g_toast_age=0;return;}
  if(g_cast_state==1){
    g_cast_t+=dt/0.65f;
    float y1=bob_in_water(g_cast_x1,g_cast_z1)?-0.55f
             :terrain_h(g_cast_x1,g_cast_z1)+0.05f;
    if(g_cast_t>=1.0f){g_cast_t=1;g_cast_state=2;
      g_float_x=g_cast_x1;g_float_z=g_cast_z1;g_float_y=y1;
      bool w=bob_in_water(g_float_x,g_float_z);
      g_bite_wait=3.0f+fract_sinf(g_cast_count*3.97f)*5.0f; // 3-8秒咬钩
      g_toast=w?"浮漂落水，等鱼咬钩":"浮漂落在岸上，朝河面抛";g_toast_age=0;
    }else{float u=g_cast_t;
      g_float_x=g_cast_x0+(g_cast_x1-g_cast_x0)*u;
      g_float_z=g_cast_z0+(g_cast_z1-g_cast_z0)*u;
      g_float_y=g_cast_y0+(y1-g_cast_y0)*u+sinf(u*3.14159f)*1.6f;}
  }else if(g_cast_state==2){
    if(bob_in_water(g_float_x,g_float_z)){
      g_float_y=-0.55f+sinf(g_bite_wait*2.2f)*0.03f; // 水面轻晃
      g_bite_wait-=dt;
      if(g_bite_wait<=0){g_cast_state=3;g_bite_win=1.1f;
        g_toast="鱼咬钩了！右键收线";g_toast_age=0;}
      if(!g_backpack_open)g_interact_label="[右键] 收线（等鱼咬钩）";
    }else if(!g_backpack_open)g_interact_label="浮漂在岸上，[右键] 收回";
  }else if(g_cast_state==3){
    g_float_y=-0.55f-0.16f*(1.0f-g_bite_win/1.1f); // 浮漂被鱼拖沉
    g_bite_win-=dt;
    if(!g_backpack_open)g_interact_label="鱼咬钩了！[右键] 收线";
    if(g_bite_win<=0){g_cast_state=2; // 没赶上:鱼跑了,重新等下一口
      g_bite_wait=4.0f+fract_sinf(g_cast_count*5.13f+g_float_x)*4.0f;
      g_toast="等太久，鱼跑了";g_toast_age=0;}
  }
}
void engine_debug_fishing(int mode){ // 截图/自测:1浮漂落水等鱼 2咬钩窗口 0清
  engine_ensure_world();g_state=1;g_equip_item=12;g_knife_out=false;
  if(mode==0){g_cast_state=0;return;}
  g_float_x=g_cam.x+sinf(g_yaw)*6.0f;g_float_z=g_cam.z+cosf(g_yaw)*6.0f;
  g_float_y=bob_in_water(g_float_x,g_float_z)?-0.55f:terrain_h(g_float_x,g_float_z)+0.05f;
  g_cast_state=mode==2?3:2;g_bite_wait=30.0f;g_bite_win=1.1f;
  if(mode==2){g_toast="鱼咬钩了！右键收线";g_toast_age=0;}
}
int engine_debug_fish_state(){return g_cast_state;}
int engine_debug_fish_inv(){return g_inv[6];}
static void rabbit_update(float dt){
 g_rabbit_t+=dt;
 float dx=g_rabbit_x-g_cam.x,dz=g_rabbit_z-g_cam.z;
 float pd=sqrtf(dx*dx+dz*dz);
 float dirx,dirz,speed;
 if(pd<3.2f){ // 逃跑:背离玩家+一点侧偏,不直愣愣撞树
   if(pd<0.05f){dx=sinf(g_yaw);dz=cosf(g_yaw);pd=1.0f;}
   float tx=-dz/pd,tz=dx/pd,side=sinf(g_rabbit_t*0.7f)*0.35f;
   dirx=dx/pd+tx*side;dirz=dz/pd+tz*side;speed=3.4f;
 }else{ // 慢逛:方向缓转,周期性停下吃草(speed近0时hop也停)
   float a=g_rabbit_t*0.11f+sinf(g_rabbit_t*0.23f)*1.2f;
   dirx=sinf(a);dirz=cosf(a);
   float graze=0.5f+0.5f*sinf(g_rabbit_t*0.45f);
   speed=graze<0.25f?0.0f:0.75f;
   float ex=g_rabbit_x/11.0f,ez=(g_rabbit_z+36.0f)/8.5f;
   if(ex*ex+ez*ez>1.0f){dirx=-g_rabbit_x;dirz=-(g_rabbit_z+36.0f);speed=1.1f;}
 }
 float dl=sqrtf(dirx*dirx+dirz*dirz);
 if(dl>1e-4f&&speed>0){
   dirx/=dl;dirz/=dl;
   float want=atan2f(dirx,dirz);
   float turn=want-g_rabbit_yaw;
   while(turn>3.14159f)turn-=6.28318f;
   while(turn<-3.14159f)turn+=6.28318f;
   g_rabbit_yaw+=std::max(-6.0f*dt,std::min(6.0f*dt,turn)); // 转身有上限,不瞬移朝向
   g_rabbit_x+=sinf(g_rabbit_yaw)*speed*dt;
   g_rabbit_z+=cosf(g_rabbit_yaw)*speed*dt;
   g_rabbit_hop+=dt*(4.0f+speed*2.2f); // 跑得越快蹦得越勤
 }
 g_rabbit_speed=speed;
}
void engine_debug_rabbit_place(float x,float z){engine_ensure_world();g_state=1;
 g_rabbit_x=x;g_rabbit_z=z;g_rabbit_speed=0;}
void engine_debug_rabbit_pos(float* x,float* z){*x=g_rabbit_x;*z=g_rabbit_z;}
float engine_debug_rabbit_dist(){return hypotf(g_cam.x-g_rabbit_x,g_cam.z-g_rabbit_z);} // 自测:玩家-兔子间距
void engine_update(float dt,const Input& in_raw){
 Input in=in_raw;
 if(dt>0.1f)dt=0.1f;
 g_drag_mx=in.mx;g_drag_my=in.my;
 if(g_state==0){ // 启动页:动态宣传背景+公告+更新状态,点击进入
   g_splash_t+=dt;
   float a=g_splash_t*0.05f;
   // 展示机位:河岸高处看营地+山,缓慢横移,不钻树冠
   g_cam=v3(26.0f+sinf(a)*6.0f,terrain_h(0,-38)+16.0f,-88.0f+cosf(a)*4.0f);
   g_yaw=-0.48f+sinf(a*0.7f)*0.07f;g_pitch=-0.36f;
   if(g_upd_state==5){ // 大版本同意:Enter/点现在更新 Esc/点以后再说(按钮区与菜单绘制同步)
     if(in.enter)g_upd_consent=1;
     else if(in.esc)g_upd_consent=0;
     else if(in.click&&in.my>=-0.66f&&in.my<=-0.50f){
       if(in.mx>=-0.44f&&in.mx<=-0.05f)g_upd_consent=1;
       else if(in.mx>=0.05f&&in.mx<=0.44f)g_upd_consent=0;
     }
   }
   if(g_reload_req){g_reload_req=false;} // 菜单阶段世界未加载,更新装完直接进加载流程即是新资产,不重启
   {static bool click_prev=true; // 防点窗口聚焦误入:必须松开后再点
    bool ready=(g_upd_state==1)||(!g_upd_started&&g_splash_t>4.0f); // 强制更新:没装完不许进
    if(ready&&g_splash_t>1.0f&&((in.click&&!click_prev)||in.enter)){
      g_state=3; // 点击进入->选择角色/名字->确认后才加载世界
    }
    click_prev=in.click;}
   return;
 }
 if(g_state==3){ // 选择角色/名字:点卡片或按1/2,打字起名,Enter或点进入山谷确认,Esc返回
   static bool armed=false,bs_prev=false,enter_prev=false;
   if(!in.click)armed=true; // 进入本页的那次点击松开后才接受点选,防误确认
   if(in.hotbar==0||in.hotbar==1)g_player_sel=in.hotbar;
   for(int i=0;i<in.typed_len;i++){unsigned char c=(unsigned char)in.typed[i];
     if((c>=33&&c<127)||c>=128){if(g_player_name.size()<24)g_player_name+=(char)c;}}
   if(in.backspace&&!bs_prev&&!g_player_name.empty()){
     while(!g_player_name.empty()&&((unsigned char)g_player_name.back()&0xC0)==0x80)
       g_player_name.pop_back();
     if(!g_player_name.empty())g_player_name.pop_back();}
   bs_prev=in.backspace;
   bool confirm=(in.enter&&!enter_prev);
   enter_prev=in.enter;
   if(armed&&in.click){
     if(in.mx>=-0.47f&&in.mx<=-0.17f&&in.my>=-0.20f&&in.my<=0.52f)g_player_sel=0;
     else if(in.mx>=0.17f&&in.mx<=0.47f&&in.my>=-0.20f&&in.my<=0.52f)g_player_sel=1;
     else if(in.mx>=-0.20f&&in.mx<=0.20f&&in.my>=-0.695f&&in.my<=-0.535f)confirm=true;
   }
   if(in.esc){g_state=0;armed=false;return;}
   if(confirm){
     if(g_player_name.empty())g_player_name="山谷朋友";
     save_game(false);
     armed=false;g_state=2;g_load_stage=0;g_load_t=0; // 确认后加载世界走进度条
   }
   return;
 }
 if(g_state==2){ // 加载世界:每帧一阶段,进度条+阶段名,最少展示约1.5秒
   g_load_t+=dt;
   if(g_load_t>0.25f){g_load_t=0;
     if(engine_load_world_step()){
       g_state=1;
       if(g_save_has_pos){g_cam=v3(g_save_x,terrain_h(g_save_x,g_save_z)+1.7f,g_save_z);g_yaw=g_save_yaw;g_pitch=g_save_pitch;}
       else{g_cam=v3(0,terrain_h(0,-52)+1.7f,-52);g_yaw=0;g_pitch=-0.04f;}
       g_eye_init=false;g_sway_init=false;g_bob_env=0;g_toast="欢迎来到山谷";g_toast_age=0;
       if(g_equip_item>=0&&BP_ITEMS[g_equip_item].knife>=0){
         g_knife_idx=BP_ITEMS[g_equip_item].knife;g_knife_out=true;} // 新档进世界手刀可见(旧版knife_out=0手刀全无)
       else g_knife_out=false;
       start_equip();
     }}
   return;
 }
 if(g_sleep_t>=0){ // 睡觉:黑屏淡入->跳到清晨->淡出,期间锁移动,不真躺穿模
   g_sleep_t+=dt;
   if(g_sleep_t>1.1f&&!g_sleep_applied){g_sleep_applied=true;
     // 睡到下一个清晨6:30:跳过的时间同样推进季节/天数(1季=15游戏天),
     // 白天睡不许时间倒退回当天清晨
     float adv=fmodf(6.5f-g_tod+24.0f,24.0f);if(adv<0.01f)adv=24.0f;
     g_season+=adv/(24.0f*15.0f);if(g_season>=4.0f)g_season-=4.0f;
     g_day+=(int)((g_tod+adv)/24.0f); // 睡过午夜天数+1
     g_tod=6.5f;
     g_lying=false;g_sitting=false;g_in_tent=false;
     g_toast="早晨，睡得很好";g_toast_age=0;}
   if(g_sleep_t>2.4f)g_sleep_t=-1;
   return;
 }
 { // ESC 菜单(三角洲式):ESC开关,Q退出,B背包
   static bool esc_prev=false;
   if(in.esc&&!esc_prev&&!g_chat_open){
     if(g_backpack_open)g_backpack_open=false;
     else g_menu_open=!g_menu_open;
   }
   esc_prev=in.esc;
   if(g_menu_open){
     static bool u_prev=false,clk_prev=false;
     bool do_reset=false;
     if(in.update_key&&!u_prev){if(g_reset_arm)do_reset=true;else g_reset_arm=true;}
     u_prev=in.update_key;
     if(in.click&&!clk_prev&&in.mx>-0.44f&&in.mx<0.44f){
       if(in.my>0.20f&&in.my<0.40f){g_menu_open=false;g_reset_arm=false;}
       else if(in.my>0.06f&&in.my<=0.20f){save_game(true);g_quit_req=true;}
       else if(in.my>-0.10f&&in.my<=0.06f){if(g_reset_arm)do_reset=true;else g_reset_arm=true;}
     }
     clk_prev=in.click;
     if(do_reset){ // 重置存档二次确认后:旧档改名备份,进度清零回默认位置
       backup_save_file("bak-reset");reset_progress();save_game(true);
       g_menu_open=false;g_reset_arm=false;
       g_toast="存档已重置，旧档已备份";g_toast_age=0;}
     if(in.knife){save_game(true);g_quit_req=true;} // 菜单里按Q退出游戏(先存档)
     return; // 暂停世界
   }else g_reset_arm=false;
 }
 rabbit_update(dt); // 动物AI:菜单/睡觉时update已提前return,兔子跟着世界一起暂停
 scripting_update(dt);
 net_update(dt,g_cam.x,g_cam.y,g_cam.z,g_yaw,g_pitch);
 {char buf[128];int from=-1;
  while(net_poll_chat(buf,sizeof(buf),&from)){
    char line[160];snprintf(line,sizeof(line),"P%d: %s",from,buf);chat_add(line);}}
 for(auto&l:g_chat_lines)l.age+=dt;
 while(!g_chat_lines.empty()&&g_chat_lines[0].age>14.0f)
   g_chat_lines.erase(g_chat_lines.begin());
 {static bool chat_prev=false,enter_prev=false,esc_prev=false;
  if(in.chat_key&&!chat_prev)g_chat_open=!g_chat_open;
  chat_prev=in.chat_key;
  if(g_chat_open){
    for(int i=0;i<in.typed_len;i++){char c=in.typed[i];
      if(c>=32&&c<127&&g_chat_input.size()<90)g_chat_input+=c;}
    if(in.backspace&&!g_chat_input.empty())g_chat_input.pop_back();
    if(in.enter&&!enter_prev){
      if(!g_chat_input.empty()){
        net_send_chat(g_chat_input.c_str());
        char line[160];int me=net_my_id();
        snprintf(line,sizeof(line),"P%d: %s",me<0?0:me,g_chat_input.c_str());
        chat_add(line);g_chat_input.clear();}
      g_chat_open=false;}
    if(in.esc&&!esc_prev){g_chat_open=false;g_chat_input.clear();}
  }
  enter_prev=in.enter;esc_prev=in.esc;}
 if(g_inspect_t>=0){g_inspect_t+=dt;if(g_inspect_t>INSPECT_DUR)g_inspect_t=-1;}
 if(g_swing_t>=0){g_swing_t+=dt;
   if(g_swing_t>=swing_dur(g_swing_heavy)){ // 收刀落定才结束;有缓冲立刻接下一刀预备
     if(g_swing_buffer){g_swing_heavy=g_swing_buffer==2;g_swing_buffer=0;g_swing_t=0;}
     else g_swing_t=-1;}}
 if(g_equip_t>=0){g_equip_t+=dt;
   if(g_knife_idx==8){float u=std::max(0.0f,std::min(1.0f,(g_equip_t/equip_dur()-0.35f)/0.60f));
     g_bfly_open=ease_out_back(u);} // 先折叠贴拳升起后甩开,带过冲回弹(与渲染段同口径)
   if(g_equip_t>=equip_dur()){g_equip_t=-1;g_bfly_open=1.0f;
     if(g_inspect_queued){g_inspect_queued=false;g_inspect_t=0;}}} // 排队V:掏刀落定立刻检视
 if(g_sheathe_t>=0){g_sheathe_t+=dt;
   if(g_knife_idx==8)g_bfly_open=std::max(0.0f,1.0f-g_sheathe_t/0.32f); // 收刀先折柄
   if(g_sheathe_t>=0.32f){g_sheathe_t=-1;g_knife_out=false;g_bfly_open=1.0f;}}
 {static bool knife_prev=false,insp_prev=false,swing_prev=false;
  if(in.knife&&!knife_prev&&!g_chat_open&&g_equip_item>=9){
    g_toast="手里是工具，切到刀再按Q出刀";g_toast_age=0; // 旧版手持斧按Q凭空出刀,装备与手持不一致
  }else if(in.knife&&!knife_prev&&!g_chat_open){ // Q掏刀/收刀都走动画,不瞬间出现/消失
    if(g_sheathe_t>=0){g_sheathe_t=-1;start_equip();} // 收刀中途再按Q:重新掏出不卡死
    else if(g_knife_out)start_sheathe();
    else{g_knife_out=true;start_equip();}}
  knife_prev=in.knife;
  if(in.inspect&&!insp_prev&&!g_chat_open){
    if((g_knife_out||(g_equip_item>=9&&BP_ITEMS[g_equip_item].knife<0))&&g_equip_t<0&&g_sheathe_t<0&&g_swing_t<0){
      if(g_inspect_t<0)g_inspect_t=0;
      else g_inspect_t=std::max(g_inspect_t,INSPECT_DUR*0.82f);} // 再按V:跳到收回段干净回位,不硬切
    else if(g_equip_t>=0)g_inspect_queued=true; // 掏刀/切刀动画中按V:排队不吞键
    else if(g_sheathe_t>=0){g_sheathe_t=-1;g_knife_out=true;start_equip();g_inspect_queued=true;}
    else if(!g_knife_out&&g_equip_item>=0&&BP_ITEMS[g_equip_item].knife>=0){
      g_knife_idx=BP_ITEMS[g_equip_item].knife;g_knife_out=true;start_equip();
      g_inspect_queued=true;} // 刀收着按V:先掏刀再检视,不许没反应
    else if(g_swing_t>=0)g_inspect_queued=true;} // 挥砍中按V排队(收刀落定后由equip队列外兜底见下)
  if(g_inspect_queued&&g_equip_t<0&&g_sheathe_t<0&&g_swing_t<0&&g_inspect_t<0&&g_knife_out){
    g_inspect_queued=false;g_inspect_t=0;}
  insp_prev=in.inspect;
  // 挥砍:检视中可打断(先收检视);收刀后段(t>58%)连点进缓冲接下一刀;工具同理补收势
  bool pure_place=placeable_item(g_equip_item)&&g_equip_item>11; // 纯放置件左键放下不挥砍
  if(in.swing&&!swing_prev&&g_equip_t<0&&g_sheathe_t<0&&!pure_place){
    if(g_swing_t>=0){if(g_swing_t>swing_dur(g_swing_heavy)*0.58f)g_swing_buffer=1;}
    else{g_inspect_t=-1;g_inspect_queued=false;g_swing_t=0;g_swing_heavy=false;}}
  if(in.swing_heavy&&!swing_prev&&g_equip_item==12&&!g_backpack_open&&!g_chat_open)
    fishing_click(); // 鱼竿右键抛竿/收线(左键仍放下,放置系统已排除右键)
  if(in.swing_heavy&&!swing_prev&&g_equip_item==13&&!g_backpack_open&&!g_chat_open)
    camera_click(); // 相机右键拍照(左键仍放下,放置系统已排除右键)
  if(in.swing_heavy&&!swing_prev&&g_equip_t<0&&g_sheathe_t<0&&!placeable_item(g_equip_item)){
    if(g_swing_t>=0){if(g_swing_t>swing_dur(g_swing_heavy)*0.58f)g_swing_buffer=2;}
    else{g_inspect_t=-1;g_inspect_queued=false;g_swing_t=0;g_swing_heavy=true;}} // CS右键重击,收刀更慢
  swing_prev=in.swing||in.swing_heavy;}
 g_talk_held=in.talk&&!g_chat_open;
 {unsigned char vb[160];int vl=0,vfrom=-1;
  while(net_poll_voice(vb,&vl,&vfrom)){
    float pcm[320];
    for(int j=0;j<160;j++){
      pcm[j*2]=g_adpcm_dec.decode(vb[j]&15)/32768.0f;
      pcm[j*2+1]=g_adpcm_dec.decode(vb[j]>>4)/32768.0f;}
    audio_voice_push(pcm,320,0.95f);g_voice_rx_age=0;}}
 g_voice_rx_age+=dt;g_toast_age+=dt;
 if(g_photo_flash>=0){g_photo_flash+=dt;if(g_photo_flash>0.35f)g_photo_flash=-1;}
 {static bool cyc_prev=false,bp_prev=false;
  cyc_prev=in.cycle_knife; // Z不再切换:背包拖到快捷栏+数字键
  {static bool sk_prev=false;
   if(in.skin&&!sk_prev&&!g_chat_open){
     if(!dlc_installed("skins")){g_skin_idx=0;
       g_toast="刀皮肤是单独的包（还没装）";g_toast_age=0;}
     else{g_skin_idx=(g_skin_idx+1)%7;
       g_toast=std::string("刀皮肤：")+SKIN_NAMES[g_skin_idx];g_toast_age=0;}}
   sk_prev=in.skin;}
  {static bool st_prev=false;
   if(in.sticker&&!st_prev&&!g_chat_open){
     if(!dlc_installed("stickers")){g_sticker_idx=0;
       g_toast="刀上小画是单独的包（还没装）";g_toast_age=0;}
     else{g_sticker_idx=(g_sticker_idx+1)%6;
       g_toast=std::string("刀上小画：")+STICKER_NAMES[g_sticker_idx];g_toast_age=0;}}
   st_prev=in.sticker;}
  {static bool ch_prev=false;
   if(in.character&&!ch_prev&&!g_chat_open){
     if(!dlc_installed("character")){g_character_idx=0;
       g_toast="角色衣装是单独的包（还没装）";g_toast_age=0;}
     else{g_character_idx=(g_character_idx+1)%4;
       g_toast="角色衣装第"+std::to_string(g_character_idx)+"套（来自单独的包）";g_toast_age=0;}}
   ch_prev=in.character;}
  {static int hb_prev=-1;
   if(in.hotbar==9&&in.hotbar!=hb_prev&&!g_chat_open&&!g_backpack_open){
     g_equip_item=-1;g_knife_out=false;g_hotbar_sel=9;start_equip(); // 空手拳头也升起
     g_toast="空手";g_toast_age=0;}
   if(in.hotbar>=0&&in.hotbar<9&&in.hotbar!=hb_prev&&!g_chat_open){
     float d_e=hypotf(g_cam.x+2.6f,g_cam.z+33.6f);
     if(!(in.paint&&d_e<2.6f)&&!g_backpack_open){
       g_hotbar_sel=in.hotbar;
       const BPItem& it=BP_ITEMS[g_hotbar_items[in.hotbar]];
       g_equip_item=g_hotbar_items[in.hotbar];
       if(it.knife>=0){g_knife_idx=it.knife;g_knife_out=true;}
       else g_knife_out=false;
       start_equip(); // 切刀/切工具:从右下低位带旋转升起,动画中再切直接重播不卡死
       g_toast=BP_CN[g_hotbar_items[in.hotbar]]; // 中文名(字形已在背包验证),不再英文toast
       g_toast_age=0;}}
   hb_prev=in.hotbar;}
  if(in.touch_active&&in.click){ // 图标按钮命中:包/手/跳(uv坐标与FS_UI一致)
     float ux=(in.mx+1)*0.5f,uy=(in.my+1)*0.5f;
     auto hit=[&](float cx,float cy,float r){
       float dx=(ux-cx)*1.7f,dy=uy-cy;return dx*dx+dy*dy<r*r;};
     if(hit(0.93f,0.36f,0.05f))g_tb_bag=true;
     else if(hit(0.795f,0.30f,0.06f))g_tb_hand=true;
     else if(hit(0.885f,0.20f,0.08f))g_tb_jump=true;
   }
   if((in.backpack||g_tb_bag)&&!bp_prev&&!g_chat_open){g_backpack_open=!g_backpack_open;g_drag_item=-1;}
   g_tb_bag=false;
  bp_prev=in.backpack;
  if(g_backpack_open){ // 点击拿起/放下,或拖到快捷栏松手
    static bool md_prev=false;
    auto hit_slot=[&](float mx,float my)->int{
      for(int i=0;i<9;i++){float sx=-0.585f+i*0.13f;
        if(mx>sx&&mx<sx+0.12f&&my>-0.985f&&my<-0.825f)return i;}
      return -1;};
    auto hit_item=[&](float mx,float my)->int{
      for(int i=0;i<20;i++){float ix=-0.75f+(i%6)*0.25f,iy=0.58f-(i/6)*0.24f;
        if(mx>ix&&mx<ix+0.23f&&my>iy-0.22f&&my<iy)return i;}
      return -1;};
    static int last_it=-1;static float last_t=-9,clk_clock=0;clk_clock+=dt;
    if(in.click){
      int sl=hit_slot(in.mx,in.my),it=hit_item(in.mx,in.my);
      if(it>=0&&it==last_it&&clk_clock-last_t<0.45f){ // 双击直接装备到当前快捷格并关背包
        g_hotbar_items[g_hotbar_sel<9?g_hotbar_sel:0]=it;g_equip_item=it;
        if(BP_ITEMS[it].knife>=0){g_knife_idx=BP_ITEMS[it].knife;g_knife_out=true;}
        else g_knife_out=false;
        start_equip();g_drag_item=-1;g_backpack_open=false;last_it=-1;
        g_toast=std::string("装备 ")+BP_CN[it];g_toast_age=0;
      }else if(it>=0){last_it=it;last_t=clk_clock;}
      if(sl>=0&&g_drag_item>=0){g_hotbar_items[sl]=g_drag_item;g_drag_item=-1;
        g_toast=std::string(BP_CN[g_hotbar_items[sl]])+" 放到第"+std::to_string(sl+1)+"格";
        g_toast_age=0;}
      else if(it>=0)g_drag_item=(g_drag_item==it?-1:it);
      else if(g_drag_item<0&&g_swing_t<0){
        g_swing_t=0;g_swing_heavy=false; // 背包开着点空处也能攻击
      }
    }
    if(md_prev&&!in.mouse_down&&g_drag_item>=0){ // 拖放松手
      int sl=hit_slot(in.mx,in.my);
      if(sl>=0){g_hotbar_items[sl]=g_drag_item;g_drag_item=-1;
        g_toast=std::string(BP_CN[g_hotbar_items[sl]])+" 放到第"+std::to_string(sl+1)+"格";
        g_toast_age=0;}
    }
    md_prev=in.mouse_down;
  }
}
 if(g_chat_open){in.fwd=in.back=in.left=in.right=in.jump=in.act=false;
   in.dig=in.sit=in.lie=in.interact=in.paint=false;
   in.mouse_dx=in.mouse_dy=0;}
 g_season+=dt/(15.0f*3600.0f);
 g_tod+=dt*24.0f/3600.0f; // 1游戏天=1现实小时
 while(g_tod>=24.0f){g_tod-=24.0f;g_day++;} // 跨午夜天数+1
 if(g_season>=4.0f)g_season-=4.0f;
 {static float save_t=0;save_t+=dt;if(save_t>=10.0f){save_t=0;save_game(true);}} // 每10秒自动存档
 g_weather_t+=dt; // 天气周期12分钟:晴6分->小雨->大雨->停;冬季不下雨(飘雪粒子已有)
 if(!g_rain_forced){float wt=fmodf(g_weather_t,720.0f);
  float target=(wt<360.0f)?0.0f:(wt<450.0f)?0.5f:(wt<540.0f)?0.9f:0.0f;
  if(g_season>2.55f&&g_season<3.6f)target=0.0f;
  g_rain+=(target-g_rain)*std::min(1.0f,dt*0.05f);}
 if(dt>0)g_fps=g_fps*0.92f+(1.0f/dt)*0.08f;
 // 输入自动切换：WASD 键盘输入 -> 隐藏触屏控件；触摸 -> 显示
 if(in.fwd||in.back||in.left||in.right||in.jump) g_touch_mode=false;
 if(in.touch_active) g_touch_mode=true;
 // 画画：走近画架按住落笔，鼠标移动=笔触（不转镜头）
 float d_easel=hypotf(g_cam.x+2.6f,g_cam.z+33.6f);
 bool painting=in.paint&&d_easel<2.6f;
 if(painting&&in.paint_color>=0&&in.paint_color<8)g_paint_color=in.paint_color;
 if(painting){
   g_brush_x=std::max(0.0f,std::min((float)CANVAS_W-1,g_brush_x+in.mouse_dx*0.55f));
   g_brush_y=std::max(0.0f,std::min((float)CANVAS_H-1,g_brush_y+in.mouse_dy*0.55f));
   const unsigned char* c=PAINT_COLORS[g_paint_color];
   int R=5;
   for(int dy=-R;dy<=R;dy++)for(int dx=-R;dx<=R;dx++){
     if(dx*dx+dy*dy>R*R)continue;
     int px=(int)g_brush_x+dx,py=(int)g_brush_y+dy;
     if(px<0||py<0||px>=CANVAS_W||py>=CANVAS_H)continue;
     unsigned char* pxp=&g_canvas[(py*CANVAS_W+px)*4];
     float a=0.55f;
     pxp[0]=(unsigned char)(pxp[0]*(1-a)+c[0]*a);
     pxp[1]=(unsigned char)(pxp[1]*(1-a)+c[1]*a);
     pxp[2]=(unsigned char)(pxp[2]*(1-a)+c[2]*a);
   }
   g_canvas_dirty=true;
 }else{
   g_yaw-=in.mouse_dx*0.0026f;
   g_pitch-=in.mouse_dy*0.0026f;
 }
 if(g_touch_mode){
   g_yaw-=in.look_dx*0.0042f;
   g_pitch-=in.look_dy*0.0042f;
 }
 g_pitch=std::max(-1.45f,std::min(1.45f,g_pitch));
 g_crouch_blend+=(((in.crouch&&!g_sitting&&!g_lying)?1.0f:0.0f)-g_crouch_blend)*std::min(1.0f,dt*8.0f);
 bool on_snow=(g_season>2.55f&&g_season<3.6f)||terrain_h(g_cam.x,g_cam.z)>34.0f;
 g_snow_sink+=(((on_snow&&g_grounded)?1.0f:0.0f)-g_snow_sink)*std::min(1.0f,dt*4.0f);
 float sp=(in.run?11.0f:5.2f)*(1.0f-0.55f*g_crouch_blend)
         *(1.0f-0.42f*g_snow_sink); // 陷雪减速
 V3 fwd=v3(sinf(g_yaw),0,cosf(g_yaw));
 V3 right=v3(-cosf(g_yaw),0,sinf(g_yaw)); // 屏幕右手边(面朝+z时为-x)
 V3 mv=v3(0,0,0);
 if(in.fwd)mv=mv+fwd; if(in.back)mv=mv-fwd;
 if(in.right)mv=mv+right; if(in.left)mv=mv-right;
 if(dot(mv,mv)>0)mv=norm(mv)*sp;
 if(g_touch_mode&&(in.joy_x!=0||in.joy_y!=0)){
   float mag=std::min(1.0f,sqrtf(in.joy_x*in.joy_x+in.joy_y*in.joy_y));
   float tsp=(mag>0.92f?11.0f:5.2f)*mag; // 摇杆推满=跑
   mv=(fwd*(-in.joy_y)+right*in.joy_x);
   if(dot(mv,mv)>0)mv=norm(mv)*tsp;
 }
 if(g_skating){ // 滑板: W蹬地加速 S刹车 A/D转向,摩擦+坡面重力,草地阻力大公路顺滑
   float turn=(in.left?1.0f:0.0f)-(in.right?1.0f:0.0f);
   g_skate_dir+=turn*dt*(0.55f+std::min(1.3f,fabsf(g_skate_speed)*0.16f));
   if(in.fwd)g_skate_speed+=5.5f*dt;
   if(in.back)g_skate_speed-= (g_skate_speed>0.3f?9.0f:2.5f)*dt; // 先刹后倒滑
   float fx2=sinf(g_skate_dir),fz2=cosf(g_skate_dir);
   float slope=(terrain_h(g_cam.x+fx2*1.2f,g_cam.z+fz2*1.2f)-terrain_h(g_cam.x-fx2*1.2f,g_cam.z-fz2*1.2f))/2.4f;
   g_skate_speed-=slope*7.0f*dt; // 下坡加速上坡减速
   bool on_road=fabsf(g_cam.z-road_z(g_cam.x))<4.6f;
   float fric=on_road?0.10f:0.85f;
   g_skate_speed*=std::max(0.0f,1.0f-fric*dt);
   g_skate_speed=std::max(-2.5f,std::min(on_road?13.0f:7.0f,g_skate_speed));
   mv=v3(fx2*g_skate_speed,0,fz2*g_skate_speed);
   if(in.jump&&g_grounded){g_vy=3.4f;g_grounded=false;} // 小跳带板
 }
 g_cam=g_cam+mv*dt;g_walk_speed=sqrtf(dot(mv,mv));
 // solid colliders: push out horizontally
 for(auto&c:g_colliders){
  if(g_road_skate_taken&&c.x==6.0f&&c.r==0.45f)continue; // 路边滑板拿走后不留隐形墙
  float dx=g_cam.x-c.x,dz=g_cam.z-c.z;
  float rr=c.r+0.38f,d2=dx*dx+dz*dz;
  if(d2<rr*rr&&d2>1e-6f){float d=sqrtf(d2);
   g_cam.x=c.x+dx/d*rr;g_cam.z=c.z+dz/d*rr;}
 }
 g_stand_top=-1e9f;
 { // 动态实体(审计补):木段可站/倒树干/玩家放置的帐篷(中心柱,留门进)/床(可站)
   float feet=g_cam.y-1.7f;
   auto push=[&](float cx,float cz,float r){
     float dx=g_cam.x-cx,dz=g_cam.z-cz,rr=r+0.38f,d2=dx*dx+dz*dz;
     if(d2<rr*rr&&d2>1e-6f){float d=sqrtf(d2);g_cam.x=cx+dx/d*rr;g_cam.z=cz+dz/d*rr;}};
   for(auto&l:g_logs){
     if(feet>=l.gy+0.05f){ // 站上木段
       if(hypotf(g_cam.x-l.x,g_cam.z-l.z)<0.45f)
         g_stand_top=std::max(g_stand_top,l.gy+0.30f);
     }else push(l.x,l.z,0.30f);
   }
   for(auto&te:g_trees)if(te.state==2&&te.fall>1.2f){ // 倒下树干一串圆
     float dx=cosf(te.fall_dir),dz=-sinf(te.fall_dir);
     for(float d=1.0f;d<8.5f*te.scale;d+=1.2f)push(te.x+dx*d,te.z+dz*d,0.42f);
   }
   if(feet<terrain_h(g_rabbit_x,g_rabbit_z)+0.55f)push(g_rabbit_x,g_rabbit_z,0.20f); // 兔子实体:贴地挡人,跳起可越过(旧版可穿身)
   for(auto&pl:g_placed){
     int pk=placed_item(pl);
     if(pk==16)push(pl.x,pl.z,0.55f); // 帐篷中心柱实体,四周可进(墙面朝向近似,待精修)
     else if(pk==14){ // 滑板:可站上板面,侧面挡
       float top_y=terrain_h(pl.x,pl.z)+0.14f;
       if(hypotf(g_cam.x-pl.x,g_cam.z-pl.z)<0.55f&&feet>=top_y-0.35f)
         g_stand_top=std::max(g_stand_top,top_y);
       else if(hypotf(g_cam.x-pl.x,g_cam.z-pl.z)<0.55f)push(pl.x,pl.z,0.30f);
     }
     else if(pk!=18)push(pl.x,pl.z,pk==15||pk==17?0.16f:0.28f); // 其余放置物小实体
     else{ // 床:轴对齐近似盒,可站上
       float top_y=terrain_h(pl.x,pl.z)+0.55f;
       bool inside=fabsf(g_cam.x-pl.x)<0.87f&&fabsf(g_cam.z-pl.z)<1.37f;
       if(inside&&feet>=top_y-0.45f){
         if(fabsf(g_cam.x-pl.x)<0.55f&&fabsf(g_cam.z-pl.z)<1.05f)
           g_stand_top=std::max(g_stand_top,top_y);
       }else if(inside)push(pl.x,pl.z,0.75f);
     }
   }
 }
 { // AABB:脚低于顶面则推出,高于则可站上
   float feet=g_cam.y-1.7f;
   float gy0=terrain_h(g_cam.x,g_cam.z);
   for(auto&b:g_boxes){
     float top_y=terrain_h((b.x0+b.x1)/2,(b.z0+b.z1)/2)+b.top;
     bool inside=g_cam.x>b.x0-0.32f&&g_cam.x<b.x1+0.32f&&
                 g_cam.z>b.z0-0.32f&&g_cam.z<b.z1+0.32f;
     if(!inside)continue;
     if(feet>=top_y-0.45f){ // 站在上面
       if(g_cam.x>b.x0&&g_cam.x<b.x1&&g_cam.z>b.z0&&g_cam.z<b.z1)
         g_stand_top=std::max(g_stand_top,top_y);
     }else{ // 推出最近边
       float dl=g_cam.x-(b.x0-0.32f),dr=(b.x1+0.32f)-g_cam.x;
       float dn=g_cam.z-(b.z0-0.32f),df=(b.z1+0.32f)-g_cam.z;
       float m=std::min(std::min(dl,dr),std::min(dn,df));
       if(m==dl)g_cam.x=b.x0-0.32f;else if(m==dr)g_cam.x=b.x1+0.32f;
       else if(m==dn)g_cam.z=b.z0-0.32f;else g_cam.z=b.z1+0.32f;
     }
   }
   (void)gy0;
 }
 { // 雪地脚印+坡面滑动
   static float fp_acc=0;static V3 fp_last=g_cam;
   float mv2=hypotf(g_cam.x-fp_last.x,g_cam.z-fp_last.z);
   if(g_snow_sink>0.4f&&g_grounded){
     fp_acc+=mv2;
     if(fp_acc>0.75f){fp_acc=0;
       g_footprints.push_back({g_cam.x,g_cam.z,g_yaw,0});
       if(g_footprints.size()>90)g_footprints.erase(g_footprints.begin());
     }
     float gx=terrain_h(g_cam.x+1.5f,g_cam.z)-terrain_h(g_cam.x-1.5f,g_cam.z);
     float gz=terrain_h(g_cam.x,g_cam.z+1.5f)-terrain_h(g_cam.x,g_cam.z-1.5f);
     float steep=hypotf(gx,gz)/3.0f;
     if(steep>0.55f){ // 陡雪坡向下滑
       g_cam.x-=gx*dt*1.4f;g_cam.z-=gz*dt*1.4f;
     }
   }
   fp_last=g_cam;
   for(auto&fp:g_footprints)fp.age+=dt;
 }
 // 脚步声：按行走距离触发，表面按位置判定
 {
   static float step_acc=0; static V3 last_pos=g_cam;
   float moved=hypotf(g_cam.x-last_pos.x,g_cam.z-last_pos.z);
   last_pos=g_cam;
   if(g_grounded&&moved<2.0f){
     step_acc+=moved;
     float stride=in.run?2.6f:1.9f;
     if(step_acc>stride){step_acc=0;
       int surf=SURF_GRASS;
       float dr=fabsf(g_cam.z-river_z(g_cam.x));
       float droad=fabsf(g_cam.z-road_z(g_cam.x));
       float gy=terrain_h(g_cam.x,g_cam.z);
       if(dr<6.5f)surf=SURF_SAND;
       else if(droad<4.6f)surf=SURF_ASPHALT;
       else if(gy>17.0f)surf=SURF_SNOW;
       else if(hypotf(g_cam.x,g_cam.z+38)<7.0f)surf=SURF_DIRT;
       int sid=g_step_samples[surf][(int)(rnd()*3.99f)];
       if(sid>=0)audio_play_sample(sid,in.run?0.34f:0.20f,(rnd()-0.5f)*0.25f);
       else audio_footstep(surf,in.run?0.35f:0.18f);
     }
   }
   // 环境声：风常驻，水随河距，火随营火距，鸟白天
   float dr=fabsf(g_cam.z-river_z(g_cam.x));
   float dfire=hypotf(g_cam.x-0.0f,g_cam.z+38.0f);
   float day=(g_tod>6.0f&&g_tod<19.0f)?1.0f:0.15f;
   audio_set_ambient(0.10f,0.0f,0.0f,0.0f); // 合成层只留一点风，真录音为主
   if(g_amb_samples[0]>=0)audio_set_loop(g_amb_samples[0],0.16f*day*(1.0f-0.85f*g_rain)); // 雨天鸟声退
   if(g_amb_samples[1]>=0)audio_set_loop(g_amb_samples[1],std::max(0.0f,0.34f-dr*0.012f));
   if(g_amb_samples[2]>=0)audio_set_loop(g_amb_samples[2],0.10f+0.07f*g_rain);
   if(g_amb_samples[4]>=0)audio_set_loop(g_amb_samples[4],0.22f*g_rain); // amb_rain 真录音(已归一)
   if(g_amb_samples[3]>=0)audio_set_loop(g_amb_samples[3],std::max(0.0f,0.34f-dfire*0.03f));
 }
 // 可交互物:靠近显示[E]提示,按E触发
 {
   struct Inter{float x,z,r;const char* label;int act;};
   static const Inter inters[]={
     {3.4f,-34.2f,2.2f,"坐椅子",1},{4.6f,-35.5f,2.6f,"坐桌边",1},
     {-6.2f,-33.5f,3.2f,"进帐篷睡觉",3},
     {-2.6f,-37.6f,2.0f,"灯开关",4},{-5.2f,-35.8f,2.0f,"开木箱",5},
     {-4.3f,-36.4f,2.0f,"木桶",6},{-4.6f,-31.5f,2.0f,"河水桶",7},
     {-7.6f,-29.5f,2.6f,"独木舟（还没做好）",8},{6.0f,-100.0f,3.0f,"上滑板",9},
     {-2.6f,-33.6f,2.6f,"画画：按住P，1-8选色",10},
     {2.9f,-34.6f,2.0f,"鱼竿（还没做好）",11},
     {-1.05f,-37.3f,2.0f,"铜锅",12},{1.35f,-36.9f,2.0f,"斧头：F砍树",13},
     {3.3f,-35.8f,2.2f,"坐木头",20},{0.6f,-36.2f,2.0f,"坐树桩",20},
     {1.2f,-41.6f,2.0f,"看路牌",21},{3.2f,-39.6f,1.8f,"摘南瓜",22},
     {3.65f,-39.3f,1.8f,"摘胡萝卜",23},{4.6f,-35.5f,2.4f,"桌边吃饭",24},
     {0.75f,-35.9f,1.8f,"大蒜",25},{1.55f,-35.75f,1.8f,"羊排",26},
     {0.95f,-36.15f,1.8f,"红薯",27},{-16.0f,-54.0f,3.5f,"熊，离远点",28},
     {2.3f,-35.2f,1.8f,"藤篮",29},{-6.5f,-23.0f,3.0f,"蟹笼",30},
     {0.0f,-38.0f,2.6f,"营火暖手",31},{6.0f,-100.0f,3.0f,"上滑板",9},
     {-3.4f,-38.6f,2.0f,"柴堆",32},{-5.2f,-35.8f,2.0f,"开木箱",5},
   };
   static bool e_prev2=false; g_interact_label="";
   float dcook0=hypotf(g_cam.x-0.6f,g_cam.z+37.0f);
   if(dcook0>=2.4f)for(auto&it:inters){ // 旧4.5m内E全被做饭吞,营地交互按了没反应
     if(hypotf(g_cam.x-it.x,g_cam.z-it.z)<it.r){
       g_interact_label=std::string("[E] ")+it.label;
       if((in.interact||g_tb_hand)&&!e_prev2&&!g_backpack_open&&!g_chat_open){
         switch(it.act){
           case 1:g_sitting=!g_sitting;g_lying=false;break;
           case 2:g_lying=!g_lying;g_sitting=false;break;
           case 3:
             g_sleep_t=0;g_sleep_applied=false; // 黑屏睡觉,不进帐篷躺穿模
             g_toast="睡觉…";g_toast_age=0;break;
           case 4:g_lantern_on=!g_lantern_on;
             g_toast=g_lantern_on?"灯开了":"灯关了";g_toast_age=0;break;
           case 5:inv_add(0,1);inv_add(2,1);inv_add(3,1);g_toast="木箱：苹果、藤条、铁各+1（看背包）";g_toast_age=0;break;
           case 6:g_toast="木桶里是雨水";g_toast_age=0;break;
           case 7:g_toast="清凉河水";g_toast_age=0;break;
           case 12:g_toast="铜锅煮汤";g_toast_age=0;break;
           case 20:g_sitting=!g_sitting;g_lying=false;
             g_toast=g_sitting?"坐下了":"站起来";g_toast_age=0;break;
           case 21:g_toast="路牌：河在这边，小心熊";g_toast_age=0;break;
           case 22:inv_add(4,1);g_toast="摘了南瓜（背包+1）";g_toast_age=0;break;
           case 23:inv_add(5,1);g_toast="摘了胡萝卜（背包+1）";g_toast_age=0;break;
           case 24:g_toast="火边安静吃饭";g_toast_age=0;break;
           case 25:g_toast="大蒜，做饭用";g_toast_age=0;break;
           case 26:g_toast="羊排，准备下锅";g_toast_age=0;break;
           case 27:g_toast="红薯，埋进火里烤";g_toast_age=0;break;
           case 28:g_toast="熊看着你，慢慢后退";g_toast_age=0;break;
           case 29:g_toast="编好的藤篮";g_toast_age=0;break;
           case 30:g_toast="蟹笼，天亮再看";g_toast_age=0;break;
           case 9: // 路边滑板:上板骑行(W蹬 S刹 A/D转向 E下板)
             if(!g_road_skate_taken){g_road_skate_taken=true;g_skating=true;
               g_skate_dir=g_yaw;g_skate_speed=0;
               g_toast="上板了：W蹬地 S刹车 A/D转向 E下板";g_toast_age=0;}
             break;
           case 31:g_toast="暖和，火星飞进松林";g_toast_age=0;break;
           case 32:g_toast="干柴，够今晚用";g_toast_age=0;break;
           default:g_toast=it.label;g_toast_age=0;break;
         }
       }
       break;
     }
   }
   if(g_interact_label.empty()&&fabsf(g_cam.z-river_z(g_cam.x))<8.5f){
     g_interact_label="[E] 河边喝水洗手";
     if((in.interact||g_tb_hand)&&!e_prev2){g_toast="清凉的河水";g_toast_age=0;}
   }
   e_prev2=in.interact||g_tb_hand;g_tb_hand=false;
 }
 { // 放置系统:非刀工具全可放(斧锯铲右键放,其余左键放),预览影子+落点校验+收回
   static bool place_prev=false,pe_prev=false;
   bool want_place=in.click&&!place_prev&&!g_backpack_open&&!g_menu_open&&!g_chat_open
     &&g_state==1&&placeable_item(g_equip_item)&&!g_skating&&!g_swimming
     &&g_sit_blend<0.3f&&g_lie_blend<0.3f
     &&(g_equip_item>11?!in.swing_heavy:in.swing_heavy);
   if(want_place){
     float px,pz;const char*why="";
     if(place_target(g_equip_item,px,pz,why)){
       g_placed.push_back({px,pz,-g_yaw,g_equip_item});
       g_toast=std::string("放好")+BP_CN[g_equip_item]+
         (g_equip_item==14?"（走近按E上板）":(g_equip_item==16||g_equip_item==18?"（走近按E睡觉）":"（走近按E收回）"));
       g_toast_age=0;save_game(true);
     }else{g_toast=why;g_toast_age=0;} // 拒绝原因明说,不再点了没反应
   }
   place_prev=in.click;
   if(g_skating){
     g_interact_label="[E] 下滑板  W蹬地 S刹车 A/D转向";
     if(in.interact&&!pe_prev&&!g_backpack_open&&!g_chat_open){
       float fx=sinf(g_yaw),fz=cosf(g_yaw);
       g_placed.push_back({g_cam.x+fx*0.9f,g_cam.z+fz*0.9f,-g_skate_dir,14});
       g_skating=false;g_skate_speed=0;g_toast="下板了，滑板放在脚边";g_toast_age=0;
       save_game(true);
     }
   }else{
     // 靠近自己放的东西:E睡觉/上板/收回(最近一件优先)
     Placed* near_pl=nullptr;float nd=2.4f;
     for(auto&pl:g_placed){float d=hypotf(g_cam.x-pl.x,g_cam.z-pl.z);
       if(d<nd){nd=d;near_pl=&pl;}}
     if(near_pl){
       int pk=placed_item(*near_pl);
       g_interact_label=pk==16?"[E] 帐篷里睡觉":pk==18?"[E] 床上睡觉":
         pk==14?"[E] 上滑板":std::string("[E] 收回")+BP_CN[pk];
       if(in.interact&&!pe_prev&&!g_backpack_open&&!g_chat_open){
         if(pk==16||pk==18){g_sleep_t=0;g_sleep_applied=false;g_toast="睡觉…";g_toast_age=0;}
         else if(pk==14){g_skating=true;g_skate_dir=g_yaw;g_skate_speed=0;
           g_placed.erase(g_placed.begin()+(near_pl-&g_placed[0]));
           g_toast="上板了：W蹬地 S刹车 A/D转向 E下板";g_toast_age=0;save_game(true);}
         else{g_toast=std::string("收回")+BP_CN[pk];g_toast_age=0;
           g_placed.erase(g_placed.begin()+(near_pl-&g_placed[0]));save_game(true);}
       }
     }else if(placeable_item(g_equip_item)&&g_state==1&&!g_backpack_open){
       float px,pz;const char*why="";
       bool ok=place_target(g_equip_item,px,pz,why);
       g_interact_label=g_equip_item==12?"[右键] 抛竿  [左键] 放下鱼竿"
        :g_equip_item==13?"[右键] 拍照  [左键] 放下相机"
        :ok?std::string(g_equip_item>11?"[左键] 放下":"[右键] 放下")+BP_CN[g_equip_item]
                          :std::string("这里不能放：")+why;
     }
   }
   pe_prev=in.interact;
 }
 { // 河流物理:水流推力+浮力游泳+鱼群
   float drw=fabsf(g_cam.z-river_z(g_cam.x));
   bool in_water=drw<9.0f&&g_cam.y-1.7f<-0.55f;
   if(in_water){
     if(g_skating){g_skating=false;g_skate_speed=0;
       g_placed.push_back({g_cam.x,g_cam.z,-g_skate_dir,14});
       g_toast="滑进水里了，先下板";g_toast_age=0;}
     g_swimming=true;
     float flow=0.85f; // 水流向下游(+x)
     g_cam.x+=flow*dt;
     g_cam.z+=(river_z(g_cam.x)-g_cam.z)*dt*0.25f; // 向河心缓漂
     float target_y=-0.55f+1.35f; // 眼睛露出水面
     if(in.jump)target_y+=0.35f;
     if(in.crouch)target_y-=0.8f; // CTRL潜下去
     g_cam.y+=(target_y-g_cam.y)*std::min(1.0f,dt*3.0f);
     g_vy=0;g_grounded=false;
   }else g_swimming=false;
   if(!g_fish_init){g_fish_init=true;
     for(int i=0;i<28;i++){
       Fish f;f.x=-90.0f+i*6.5f+fract_sinf(i*3.7f)*4.0f;
       f.off=(fract_sinf(i*9.1f)-0.5f)*11.0f;
       f.spd=(0.5f+fract_sinf(i*5.3f)*0.9f)*(i%3==0?-1:1);
       f.ph=fract_sinf(i*7.7f)*6.28f;f.size=0.7f+fract_sinf(i*2.9f)*0.9f;
       f.kind=i%4;g_fish.push_back(f);
     }
     // 鱼身:流线菱形体+尾鳍(顶点色银绿)
     auto V=[&](float x,float y,float z,float r,float g,float b){
       Vert v{};v.p[0]=x;v.p[1]=y;v.p[2]=z;v.n[0]=0;v.n[1]=1;v.n[2]=0;
       v.c[0]=r;v.c[1]=g;v.c[2]=b;v.uv[0]=0;v.uv[1]=0;return v;};
     Vert nose=V(0.34f,0,0,0.55f,0.62f,0.55f),tail=V(-0.30f,0,0,0.35f,0.45f,0.38f);
     Vert top=V(0,0.11f,0,0.25f,0.42f,0.30f),bot=V(0,-0.10f,0,0.85f,0.88f,0.82f);
     Vert lf=V(0,0,0.085f,0.45f,0.58f,0.48f),rt=V(0,0,-0.085f,0.45f,0.58f,0.48f);
     Vert tf1=V(-0.48f,0.13f,0,0.30f,0.48f,0.36f),tf2=V(-0.48f,-0.13f,0,0.30f,0.48f,0.36f);
     auto tri=[&](Vert a,Vert b,Vert c){
       unsigned base=g_fish_mesh.v.size();
       g_fish_mesh.v.push_back(a);g_fish_mesh.v.push_back(b);g_fish_mesh.v.push_back(c);
       g_fish_mesh.idx.push_back(base);g_fish_mesh.idx.push_back(base+1);
       g_fish_mesh.idx.push_back(base+2);};
     tri(nose,top,lf);tri(nose,lf,bot);tri(nose,bot,rt);tri(nose,rt,top);
     tri(tail,lf,top);tri(tail,bot,lf);tri(tail,rt,bot);tri(tail,top,rt);
     tri(tail,tf1,tf2);
     g_fish_mesh.upload();
   }
   for(auto&f:g_fish){
     f.x+=f.spd*dt+0.35f*dt; // 游动+水流
     if(f.x>120)f.x=-120;if(f.x<-120)f.x=120;
   }
 }
 fishing_update(dt); // 浮漂飞行/等鱼/咬钩窗口;标签在此覆盖放置提示
 // 做饭：靠近树桩/营火按 E 推进仪式
 {
   static bool int_prev=false;
   float dcook=hypotf(g_cam.x-0.6f,g_cam.z+37.0f);
   if(in.interact&&!int_prev&&dcook<2.4f){
     if(g_cook_stage<5){g_cook_stage++; if(g_cook_stage==5)inv_add(1,1);} // 切片装盘=一份牛排入背包计数
     else {g_cook_stage=0;g_sear_a=g_sear_b=0;} // 吃完再来一块
     if(g_cook_stage==3)g_flip_anim=1.0f;
     printf("[cook] stage=%d\n",g_cook_stage);fflush(stdout);
   }
   int_prev=in.interact;
   if(g_cook_stage==2)g_sear_a=std::min(1.0f,g_sear_a+dt/22.0f);
   if(g_cook_stage==3)g_sear_b=std::min(1.0f,g_sear_b+dt/18.0f);
   if(g_flip_anim>0)g_flip_anim=std::max(0.0f,g_flip_anim-dt*2.2f);
   audio_set_sizzle((g_cook_stage==2||g_cook_stage==3)?0.85f:0.0f);
 }
 // 砍树：F 砍向最近的树，砍口在瞄准高度/方向
 static bool act_prev=false;
 bool act_now=in.act||(g_touch_mode&&in.btn_act)||((in.swing||in.swing_heavy)&&(g_knife_out||g_equip_item==9||g_equip_item==10)); // 斧左键砍树/锯左键锯段
 if(act_now&&!act_prev){
   // 先看倒下的树干：任意位置锯段
   bool sawed=false;
   for(auto&te:g_trees){
     if(te.state!=2||te.cut_len<1.2f)continue;
     float dx=cosf(te.fall_dir),dz=-sinf(te.fall_dir);
     float px=g_cam.x-te.x,pz=g_cam.z-te.z;
     float along=px*dx+pz*dz;
     float perp=fabsf(px*(-dz)+pz*dx);
     if(along>0.8f&&along<te.cut_len-0.4f&&perp<2.6f){
       float seg=te.cut_len-along;
       LogEnt l;l.x=te.x+dx*(along+seg/2)+(-dz)*0.9f;
       l.z=te.z+dz*(along+seg/2)+dx*0.9f;
       l.rot=te.fall_dir;l.len=std::min(seg,2.6f);
       l.gy=ground_min_along(l.x,l.z,l.rot,l.len*0.5f)+0.29f;
       g_logs.push_back(l);
       te.cut_len=along;
       sawed=true;break;
     }
   }
   TreeEnt* best=nullptr;float bd=sawed?0:4.2f;
   for(auto&te:g_trees){if(te.state!=0)continue;
     float d=hypotf(g_cam.x-te.x,g_cam.z-te.z);
     if(d<bd){bd=d;best=&te;}}
   if(best){
     float hit_h=std::max(0.25f,std::min(2.2f,g_cam.y-best->gy-0.25f));
     float ang=atan2f(g_cam.z-best->z,g_cam.x-best->x);
     // 斧子6刀,刀8刀(多两刀)
     float tool_dmg=(g_equip_item==10&&!g_knife_out)?0.05f:0.17f; // 锯站树慢(本职锯倒木),斧6刀
     float dmg_first=(g_knife_out?0.13f:tool_dmg*0.94f)*(in.swing_heavy?2.2f:1.0f);
     float dmg=(g_knife_out?0.125f:tool_dmg)*(in.swing_heavy?2.2f:1.0f);
     if(best->notch_depth<0.03f||fabsf(hit_h-best->notch_h)>0.45f){
       best->notch_h=hit_h;best->notch_ang=ang;best->notch_depth=dmg_first;
     }else{
       best->notch_ang=ang;
       best->notch_depth+=dmg;
     }
     if(best->notch_depth>=1.0f){
       best->state=1;best->fall=0.02f;best->fall_vel=0.12f;
       best->fall_dir=ang+3.14159f; // 朝砍口对面倒（砍口朝向玩家，树往远离玩家倒）
     }
   }
 }
 act_prev=act_now;
 // 挖土：G 一铲，面前凹陷、土堆到侧边，地形网格重建
 static bool dig_prev=false;
 bool dig_now=in.dig||(in.swing&&g_equip_item==11&&!g_backpack_open); // 铲左键挖土(同G)
 if(dig_now&&!dig_prev){
   float fx=sinf(g_yaw),fz=cosf(g_yaw);
   float cx=g_cam.x+fx*1.7f,cz=g_cam.z+fz*1.7f;
   dig_at(cx,cz,0.62f,-0.14f);
   dig_at(cx-fz*1.0f,cz+fx*1.0f,0.55f,0.09f); // 土堆
   g_terrain.v.clear();g_terrain.idx.clear();
   build_terrain();g_terrain.upload();
 }
 dig_prev=dig_now;
 // 倒下物理：重力加速旋转，落地弹跳衰减
 for(auto&te:g_trees){
   if(te.state!=1)continue;
   te.fall_vel+=dt*1.9f*sinf(te.fall+0.15f);
   te.fall+=te.fall_vel*dt;
   if(te.fall>=1.45f){
     te.fall=1.45f;
     if(te.fall_vel>0.55f){te.fall_vel=-te.fall_vel*0.22f;te.fall=1.42f;}
     else{te.state=2;te.fall_vel=0;te.cut_len=9.5f*te.scale;}
   }
 }
 g_cam.x=std::max(-970.f,std::min(970.f,g_cam.x));
 g_cam.z=std::max(-970.f,std::min(970.f,g_cam.z));
 static bool sit_prev=false,lie_prev=false;
 if(in.sit&&!sit_prev){g_sitting=!g_sitting;if(g_sitting)g_lying=false;}
 sit_prev=in.sit;
 if(in.lie&&!lie_prev){g_lying=!g_lying;if(g_lying)g_sitting=false;}
 lie_prev=in.lie;
 if(in.fwd||in.back||in.left||in.right||in.jump){g_sitting=false;g_lying=false;}
 g_sit_blend+= ((g_sitting?1.0f:0.0f)-g_sit_blend)*std::min(1.0f,dt*3.5f);
 g_lie_blend+= ((g_lying?1.0f:0.0f)-g_lie_blend)*std::min(1.0f,dt*2.6f);
 g_breath_t+=dt;
 // 哪儿都能坐/躺：站1.7m 坐0.85m 躺0.38m
 float eye=1.7f-0.62f*g_crouch_blend-0.20f*g_snow_sink-0.85f*g_sit_blend-1.32f*g_lie_blend;
 if(eye<0.38f)eye=0.38f;
 float ground=std::max(terrain_h(g_cam.x,g_cam.z),g_stand_top)+eye;
 if((in.jump||(g_touch_mode&&(in.btn_jump||g_tb_jump)))&&g_grounded){g_vy=4.6f;g_grounded=false;} g_tb_jump=false;
 g_vy-=13.5f*dt;
 g_cam.y+=g_vy*dt;
 if(g_cam.y<=ground){g_cam.y=ground;g_vy=0;g_grounded=true;}
 { // 世界相机零平滑零bob:g_eye_y恒等于物理眼高(eyelag恒0),地面不跟刀晃
   g_eye_y=g_cam.y;g_eye_v=0;g_eye_init=true;
   // 行走起伏相位:只驱动viewmodel(刀+手)偏移,绝不进世界相机;坐/躺/游泳抑制
   float bob_target=(g_grounded&&!g_swimming&&g_sit_blend<0.3f&&g_lie_blend<0.3f&&g_walk_speed>0.5f)
     ?std::min(1.0f,g_walk_speed/5.2f):0.0f;
   g_bob_env+=(bob_target-g_bob_env)*std::min(1.0f,dt*6.0f);
   if(g_bob_env>0.01f)g_bob_phase+=dt*(3.8f+g_walk_speed*0.55f);
   float insp=g_inspect_t>=0?0.25f:1.0f; // 检视时抑制刀bob/sway,看清刃面
   g_bob_y=sinf(g_bob_phase)*0.024f*g_bob_env*insp; // 仅viewmodel用
   // 刀具sway:转头角速度驱动弹簧目标,刀滞后摆动再回正(不再与镜头/地面刚性同起同落)
   if(!g_sway_init){g_prev_yaw=g_yaw;g_prev_pitch=g_pitch;g_sway_init=true;}
   float dyaw=g_yaw-g_prev_yaw;
   while(dyaw>3.14159f)dyaw-=6.28318f;while(dyaw<-3.14159f)dyaw+=6.28318f;
   float dpitch=g_pitch-g_prev_pitch;
   g_prev_yaw=g_yaw;g_prev_pitch=g_pitch;
   float k=(g_swing_t>=0?0.4f:1.0f)*insp;
   float tx=std::max(-0.045f,std::min(0.045f,(dt>0?dyaw/dt:0)*0.035f))*k;
   float ty=std::max(-0.035f,std::min(0.035f,(dt>0?-dpitch/dt:0)*0.025f))*k;
   float sk=90.0f,sc=14.0f; // 弹簧刚度/阻尼,约0.35s回正带轻微过冲
   g_vm_sway_vx+=((tx-g_vm_sway_x)*sk-g_vm_sway_vx*sc)*dt;
   g_vm_sway_vy+=((ty-g_vm_sway_y)*sk-g_vm_sway_vy*sc)*dt;
   g_vm_sway_x+=g_vm_sway_vx*dt;g_vm_sway_y+=g_vm_sway_vy*dt;
 }
}

static Mat light_vp(){
 V3 eye=V3{0,0,0}-sun_dir()*180.0f;
 Mat v=mat_look(eye,V3{0,0,0},V3{0,1,0});
 Mat p=mat_ortho(-125,125,-125,125,10,380);
 return mat_mul(p,v);
}
static void draw_lit(GLuint prog,Mesh&m,float alpha,GLuint card,
                     const Mat& vp,const Mat& lvp,float time,float tex_mode=0){
 glUseProgram(prog);
 uni_mat(prog,"vp",vp);uni_mat(prog,"light_vp",lvp);
 uni_3f(prog,"sun_dir",sun_dir());
 uni_3f(prog,"sun_col",sun_color());
 uni_3f(prog,"cam",g_cam);
 uni_3f(prog,"fog_col",fog_color());
 uni_1f(prog,"fog_den",0.0015f);
 uni_1f(prog,"alpha_mode",alpha);uni_1f(prog,"ghost",g_ghost);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g_tex_detail);
 uni_1i(prog,"detail",0);
 glActiveTexture(GL_TEXTURE0+1);glBindTexture(GL_TEXTURE_2D,g_shadow_tex);
 uni_1i(prog,"shadowmap",1);
 glActiveTexture(GL_TEXTURE0+2);glBindTexture(GL_TEXTURE_2D,card);
 uni_1i(prog,"card",2);
 uni_1f(prog,"tex_mode",tex_mode);
 const char* names[6]={"t_grass","t_ground","t_sand","t_rock","t_asphalt","t_bark"};
 GLuint texs[6]={g_tex_grass_g,g_tex_ground,g_tex_sand,g_tex_rock,g_tex_asphalt,g_tex_bark};
 for(int i=0;i<6;i++){glActiveTexture(GL_TEXTURE0+3+i);
  glBindTexture(GL_TEXTURE_2D,texs[i]);uni_1i(prog,names[i],3+i);}
 const char* nnames[3]={"t_grass_n","t_bark_n","t_rock_n"};
 GLuint ntexs[3]={g_tex_grass_n,g_tex_bark_n,g_tex_rock_n};
 for(int i=0;i<3;i++){glActiveTexture(GL_TEXTURE0+9+i);
  glBindTexture(GL_TEXTURE_2D,ntexs[i]);uni_1i(prog,nnames[i],9+i);}
 glActiveTexture(GL_TEXTURE0+12);glBindTexture(GL_TEXTURE_2D,g_tex_litter);
 uni_1i(prog,"t_litter",12);
 uni_1f(prog,"time",time);
 uni_1f(prog,"sway",alpha);
 uni_1f(prog,"season",g_season);
 uni_1f(prog,"rain",g_rain);
 uni_1f(prog,"day_f",day_factor());
 {float fy=terrain_h(0,-38)+0.55f;
  uni_3f(prog,"fire_pos",v3(0,fy,-38));
  float fl=0.85f+0.15f*sinf(time*11.0f)+0.10f*sinf(time*23.7f+1.3f);
  uni_1f(prog,"fire_flicker",fl);}
 uni_3f(prog,"model_off",g_model_off);
 uni_mat(prog,"model",g_model);
 uni_1f(prog,"clip_y",g_clip_y);
 uni_1f(prog,"notch_h",g_notch_h);
 uni_1f(prog,"notch_depth",g_notch_depth);
 uni_1f(prog,"notch_ang",g_notch_ang);
 uni_1f(prog,"meat_seed",g_meat_seed);
 uni_3f(prog,"skin_tint",v3(SKIN_COL[g_skin_idx][0],SKIN_COL[g_skin_idx][1],SKIN_COL[g_skin_idx][2]));
 uni_1f(prog,"skin_on",(g_skin_apply&&g_skin_idx>0)?1.0f:0.0f);
 uni_1f(prog,"sticker",g_skin_apply?(float)g_sticker_idx:0.0f);
 uni_3f(prog,"sticker_c",v3(g_sticker_c[0],g_sticker_c[1],g_sticker_c[2]));
 uni_1f(prog,"sticker_plane",g_sticker_plane);
 uni_1f(prog,"meat_quality",g_meat_quality);
 uni_1f(prog,"meat_cut",g_meat_cut);uni_1f(prog,"meat_cook",g_meat_cook);uni_1f(prog,"meat_salt",g_meat_salt);
 (void)time;
 m.draw();
}

// MiSans文字:UTF8解码+字库图集,px为字高倍率(1=约26px)
struct TVQ{float x,y,u,v;};
// 缺字回退:全角ASCII区(？；～Ａ１等)映射半角同形字,全角空格映射空格,
// 字库里没有的字画"?"占位,不再留空白格让玩家以为漏字。
// 全角？在图集里是缺字空白格(生成器missing),须按缺字处理。
static int font_idx(unsigned cp){
  auto find=[](unsigned c){int lo=0,hi=FONT2_N-1;
    while(lo<=hi){int mid=(lo+hi)/2;
      if(FONT2_CODES[mid]==c)return mid;
      if(FONT2_CODES[mid]<c)lo=mid+1;else hi=mid-1;}
    return -1;};
  if(cp!=0xFF1F){int i=find(cp);if(i>=0)return i;}
  if(cp>=0xFF01&&cp<=0xFF5E){int i=find(cp-0xFEE0);if(i>=0)return i;}
  if(cp==0x3000)return find(32);
  return find(63); // '?'
}
int engine_debug_font_cp(unsigned cp){int i=font_idx(cp);return i>=0?(int)FONT2_CODES[i]:-1;}
static float text_width(const std::string& str,float px){
  float ch=px*26.0f/g_h*2.0f;float w=0;
  for(size_t i=0;i<str.size();){
    unsigned char c=str[i];unsigned cp;int n;
    if(c<0x80){cp=c;n=1;}else if((c&0xE0)==0xC0){cp=c&0x1F;n=2;}
    else if((c&0xF0)==0xE0){cp=c&0x0F;n=3;}else{cp=c&0x07;n=4;}
    for(int k=1;k<n&&i+k<str.size();k++)cp=(cp<<6)|(str[i+k]&0x3F);
    i+=n;
    int idx=font_idx(cp);
    w+=ch*0.82f*(idx>=0?FONT2_ADV[idx]:0.55f)*(float)g_h/g_w;
  }
  return w;
}

// 公告折行:优先在标点/空格后断行(不拆词组),闭合标点不落行首、开括号不落行尾,
// 服务器公告里的显式换行照排。旧版纯按字宽硬折,会把"待着"这类词拆到两行。
static std::vector<std::string> wrap_text_lines(const std::string& ann,float maxw,float px,int max_lines=0){
  auto is_closing=[](const std::string&ch){
    if(ch.size()>1)return ch=="、"||ch=="，"||ch=="。"||ch=="！"||ch=="？"||ch=="；"||ch=="："||ch=="）"||ch=="」"||ch=="》"||ch=="…";
    return strchr(",.!?;:%)",ch[0])!=nullptr;};
  auto is_opening=[](const std::string&ch){
    if(ch.size()>1)return ch=="（"||ch=="「"||ch=="《";
    return strchr("([",ch[0])!=nullptr;};
  auto join=[](const std::vector<std::string>&t,size_t a,size_t b){
    std::string r;for(size_t i=a;i<b;i++)r+=t[i];return r;};
  std::vector<std::string> lines,lt;
  auto flush=[&](size_t k){ // 吐出 lt 前 k 个字元,余下留作下一行开头
    std::string head=join(lt,0,k);
    while(!head.empty()&&head.back()==' ')head.pop_back();
    lines.push_back(head);
    lt.erase(lt.begin(),lt.begin()+k);
    while(!lt.empty()&&lt[0]==" ")lt.erase(lt.begin());};
  for(size_t i=0;i<ann.size();){
    unsigned char c=ann[i];int n=c<0x80?1:(c&0xE0)==0xC0?2:(c&0xF0)==0xE0?3:4;
    if(i+n>ann.size())n=ann.size()-i;
    std::string ch=ann.substr(i,n);i+=n;
    if(ch=="\n"){flush(lt.size());continue;}
    if(lt.empty()&&ch==" ")continue;
    if(is_closing(ch)||text_width(join(lt,0,lt.size())+ch,px)<=maxw){lt.push_back(ch);continue;}
    // 溢出:回找最近的体面断点(标点/空格之后,或开括号之前),太靠前的不用
    size_t best=0;
    for(size_t k=1;k<=lt.size();k++){
      bool opening=k<lt.size()&&is_opening(lt[k]);
      bool cand=is_closing(lt[k-1])||lt[k-1]==" "||opening;
      if(!cand)continue;
      float w=text_width(join(lt,0,k),px);
      float need=opening?maxw*0.30f:maxw*0.55f;
      if(w>=need)best=k;
    }
    flush(best?best:lt.size());
    if(!(lt.empty()&&ch==" "))lt.push_back(ch);
  }
  if(!lt.empty())flush(lt.size());
  if(max_lines>0&&(int)lines.size()>max_lines){ // 卡片装不下:末行加省略号,不静默吞字
    lines.resize(max_lines);
    std::string&last=lines.back();
    auto pop_ch=[&](){size_t i=last.size();
      while(i>0&&((unsigned char)last[i-1]&0xC0)==0x80)i--;
      if(i>0)last.resize(i-1);};
    while(!last.empty()&&(last.back()==' '||last.size()>=3&&
        (last.compare(last.size()-3,3,"，")==0||last.compare(last.size()-3,3,"、")==0||
         last.compare(last.size()-3,3,"；")==0||last.compare(last.size()-3,3,"：")==0)))pop_ch();
    while(!last.empty()&&text_width(last+"…",px)>maxw)pop_ch();
    last+="…";
  }
  return lines;
}
static std::string current_announce(){
  return g_announce.empty()
    ?"欢迎来到山谷。砍树、钓鱼、做饭、画画，什么都不做，慢慢待着。":g_announce;
}
void engine_debug_announce_wrap(char* buf,int cap){ // 自测:公告折行结果,行间以 / 分隔
  std::string out;
  for(auto&l:wrap_text_lines(current_announce(),0.425f,1.22f,4)){
    if(!out.empty())out+="/";out+=l;}
  snprintf(buf,cap,"%s",out.c_str());
}
// 聊天长行折行:输入上限90字/网络行160字节,旧版整行从-0.97画出屏幕外。
// 显示行按屏宽折(1.86 NDC,px1.3),只留最近6个子行;输入框尾随显示,截断处加…。
// 旧行高15px远小于字高,多行聊天互相叠字;现行高按字高*1.18,读序上旧下新。
static std::vector<std::string> chat_display_lines(){
  std::vector<std::string> out;
  for(auto&l:g_chat_lines)
    for(auto&w:wrap_text_lines(l.text,1.86f,1.3f))out.push_back(w);
  if(out.size()>6)out.erase(out.begin(),out.begin()+(out.size()-6));
  return out;
}
static std::string chat_input_display(){
  std::string tail=g_chat_input;bool cut=false;
  while(!tail.empty()&&text_width(std::string("> ")+(cut?"…":"")+tail+"_",1.5f)>1.86f){
    size_t n=1; // 按UTF-8字元丢首字,不切半个字
    unsigned char c=tail[0];
    if(c>=0xF0)n=4;else if(c>=0xE0)n=3;else if(c>=0xC0)n=2;
    if(n>tail.size())n=tail.size();
    tail.erase(0,n);cut=true;
  }
  if(cut){size_t sp=tail.find(' '); // 截断别留半个词:丢到下一个空格后
    if(sp!=std::string::npos&&sp<=12)tail.erase(0,sp+1);}
  return std::string("> ")+(cut?"…":"")+tail+"_";
}
// toast居中底板:旧版固定x=-0.08左起px1.9白字无底板,长toast冲右缘且压手持名/快捷栏。
// 现px1.5居中,超宽(>1.66 NDC)自动缩字号保证不溢屏;底板在rect层按文宽收缩。
static float toast_px(){float px=1.5f;float w=text_width(g_toast,px);
  if(w>1.66f)px*=1.66f/w;return px;}
void engine_debug_toast(const char* s){g_toast=s?s:"";g_toast_age=0;}
void engine_debug_label(const char* s){g_interact_label=s?s:"";}
// 对讲指示:旧版左上英文裸字[TALK]/[VOICE]且ESC菜单打开也画,与中文UI不一致。
// 现中文"对讲中/有人在说"(字形已核在982字库)+rect层底板,菜单打开藏(菜单内update提前return,g_talk_held会残留)。
static const char* talk_label(){return g_talk_held?"对讲中":(g_voice_rx_age<0.6f?"有人在说":"");}
static const char* clock_label(){static char buf[64];int hh=(int)g_tod,mm=(int)((g_tod-hh)*60);
  snprintf(buf,sizeof(buf),"第%d天  %02d:%02d",g_day,hh,mm);return buf;} // 右上时钟文案单一来源,底板(rect层)与文字共用同一串量宽
void engine_debug_talk(int mode){g_talk_held=(mode==1);g_voice_rx_age=(mode==2?0.0f:99.0f);} // 截图/自测:1=自己对讲 2=收到语音 0=清
void engine_debug_talk_label(char* buf,int cap){snprintf(buf,cap,"%s",talk_label());}
// 睡觉黑屏不透明度单一来源:rect层黑幕与文字/触屏层淡出共用,免各算各的对不上
static float sleep_alpha(){if(g_sleep_t<0)return 0;
  return g_sleep_t<1.1f?g_sleep_t/1.1f:(g_sleep_t>1.6f?std::max(0.0f,1.0f-(g_sleep_t-1.6f)/0.8f):1.0f);}
void engine_debug_sleep(float t){engine_ensure_world();g_state=1;g_sleep_t=t;g_sleep_applied=t>1.1f;
  g_toast="睡觉…";g_toast_age=0;g_interact_label="[E] 帐篷里睡觉";} // 截图/自测:定格睡觉某时刻
float engine_debug_sleep_alpha(){return sleep_alpha();}
void engine_debug_toast_layout(char* buf,int cap){float px=toast_px();
  snprintf(buf,cap,"px=%.2f w=%.3f",px,text_width(g_toast,px));}
void engine_debug_chat_long(){ // 截图/自测:长聊天行+长输入
  g_chat_open=true;
  g_chat_input="the river is very quiet tonight, come sit by the fire and watch the stars with me ok";
  chat_add("P1: the river is very quiet tonight, come sit by the fire and watch the stars with me, bring the tent and the fishing rod please");
}
void engine_debug_chat_wrap(char* buf,int cap){ // 自测:显示子行/分隔 + | + 输入框显示
  std::string out;
  for(auto&l:chat_display_lines()){if(!out.empty())out+="/";out+=l;}
  out+="|"+chat_input_display();
  snprintf(buf,cap,"%s",out.c_str());
}

template<typename TV>
static void text_quads(vector<TV>& tv,const std::string& str,float x,float y,float px){
  float ch=px*26.0f/g_h*2.0f;float cx=x;
  for(size_t i=0;i<str.size();){
    unsigned char c=str[i];unsigned cp;int n;
    if(c<0x80){cp=c;n=1;}else if((c&0xE0)==0xC0){cp=c&0x1F;n=2;}
    else if((c&0xF0)==0xE0){cp=c&0x0F;n=3;}else{cp=c&0x07;n=4;}
    for(int k=1;k<n&&i+k<str.size();k++)cp=(cp<<6)|(str[i+k]&0x3F);
    i+=n;
    int idx=font_idx(cp);
    float adv=ch*0.82f*(idx>=0?FONT2_ADV[idx]:0.55f)*(float)g_h/g_w;
    if(idx>=0&&FONT2_CODES[idx]!=32){
      float cw=ch*(float)g_h/g_w;
      float u0=(idx%FONT2_COLS)*1.0f/FONT2_COLS,v0=(idx/FONT2_COLS)*1.0f/FONT2_ROWS;
      float u1=u0+1.0f/FONT2_COLS,v1=v0+1.0f/FONT2_ROWS;
      float x0=cx-(cw-adv)*0.5f,x1=x0+cw,y1=y,y0=y-ch;
      tv.insert(tv.end(),{{x0,y0,u0,v1},{x1,y0,u1,v1},{x1,y1,u1,v0},
                          {x0,y0,u0,v1},{x1,y1,u1,v0},{x0,y1,u0,v0}});
    }
    cx+=adv;
  }
}
static void render_menu_loading(float time){
 // P0-2 菜单视觉重做(2026-12-25 所有者裁决后):引擎自渲染河湾黄昏全屏主视觉
 // +Ken Burns+光尘,毛玻璃公告卡,选角剪影竖卡。流程不变:菜单不加载世界,
 // 查更新/小补丁强制/大版本同意/点击进入/选角起名/加载进度全保留。
 // 玩家视角:引擎名/编号不上屏。背景贴图 assets/tex/menu_bg.raw(自家渲染)。
 glBindFramebuffer(GL_FRAMEBUFFER,0);
 glViewport(0,0,g_w,g_h);
 glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);
 glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 float asp=(float)g_w/g_h;
 struct C4{float r,g,b,a;};
 auto quad=[&](float mode,float x0,float y0,float x1,float y1,
               C4 col,C4 col2,C4 bcol,float radius,float border,float extra){
   glUseProgram(g_prog_menu);
   auto u4=[&](const char* n,float a,float b,float c,float d){
     int l=glGetUniformLocation(g_prog_menu,n);if(l>=0)glUniform4f(l,a,b,c,d);};
   u4("rect",(x0+1)*0.5f,(y0+1)*0.5f,(x1+1)*0.5f,(y1+1)*0.5f);
   u4("col",col.r,col.g,col.b,col.a);
   u4("col2",col2.r,col2.g,col2.b,col2.a);
   u4("bcol",bcol.r,bcol.g,bcol.b,bcol.a);
   u4("prm",radius,border,mode,extra);
   float kb=0.5f+0.5f*sinf(time*0.045f); // Ken Burns 约140s往返,极缓
   float dim=g_state==3?0.16f:(g_state==2?0.10f:0.0f);
   u4("bgx",1.07f+0.06f*kb,-0.012f+0.024f*kb,0.006f-0.010f*kb,dim);
   uni_1f(g_prog_menu,"aspect",asp);
   uni_1f(g_prog_menu,"time",time);
   glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g_tex_menu_bg);
   uni_1i(g_prog_menu,"bg",0);
   glBindVertexArray(g_part_vao);glDrawArrays(GL_TRIANGLES,0,3);
 };
 const C4 GOLD={0.93f,0.78f,0.45f,1.0f};
 const C4 GLASS_T={0.10f,0.16f,0.14f,0.58f},GLASS_B={0.05f,0.09f,0.08f,0.66f};
 const C4 EDGE={1.0f,1.0f,1.0f,0.20f};
 // 主视觉背景
 quad(0,-1,-1,1,1,{0,0,0,1},{0,0,0,1},{0,0,0,0},0,0,0);
 // 进度(口径与旧版一致)
 float bp;
 if(g_state==2)bp=g_load_stage/6.0f;
 else if(g_state==3)bp=1.0f;
 else bp=g_upd_state==0?std::min(0.30f,g_splash_t/10.0f)
        :g_upd_state==2?0.30f+0.65f*g_upd_prog
        :g_upd_state==3?0.97f:g_upd_state==5?0.30f:g_upd_state==1?1.0f:g_upd_prog;
 bp=std::max(0.0f,std::min(1.0f,bp));
 // 公告卡(右,毛玻璃深色圆角)
 if(g_state==0){
   quad(1,0.42f,0.02f,0.94f,0.50f,GLASS_T,GLASS_B,EDGE,0.028f,0.0016f,0);
   quad(3,0.465f,0.378f,0.895f,0.384f,{0.93f,0.78f,0.45f,0.55f},
        {0,0,0,0},{0,0,0,0},0,0,0);
 }
 // 选角竖卡(点击区与 engine_update state3 同步:女[-0.47,-0.17] 男[0.17,0.47] y[-0.20,0.52])
 if(g_state==3){
   for(int i=0;i<2;i++){
     float x0=i?0.17f:-0.47f,x1=x0+0.30f,y0=-0.20f,y1=0.52f;
     bool sel=(i==g_player_sel);
     if(sel)quad(1,x0-0.016f,y0-0.016f,x1+0.016f,y1+0.016f,
                 {0.93f,0.78f,0.45f,0.16f},{0.93f,0.78f,0.45f,0.05f},
                 {0,0,0,0},0.040f,0,0); // 选中金晕
     float e=sel?0.008f:0.0f; // 选中微放大
     C4 glow=i?C4{0.45f,0.65f,0.85f,1.0f}:C4{0.95f,0.62f,0.45f,1.0f};
     quad(2,x0-e,y0-e,x1+e,y1+e,
          sel?C4{0.16f,0.23f,0.20f,0.72f}:C4{0.11f,0.16f,0.15f,0.62f},
          sel?C4{0.07f,0.11f,0.10f,0.78f}:C4{0.05f,0.08f,0.07f,0.70f},
          glow,0.032f,0.0016f,(i==0?2.0f:0.0f)+(sel?1.0f:0.0f));
     // 编号徽标
     float cx=x0+0.045f,cy=0.455f;
     quad(1,cx-0.026f,cy-0.046f,cx+0.026f,cy+0.046f,
          sel?C4{0.93f,0.78f,0.45f,0.92f}:C4{0.10f,0.15f,0.13f,0.75f},
          sel?C4{0.80f,0.63f,0.32f,0.92f}:C4{0.06f,0.09f,0.08f,0.75f},
          EDGE,0.030f,0.0012f,0);
   }
   // 名字输入框(毛玻璃)
   quad(1,-0.34f,-0.465f,0.34f,-0.325f,GLASS_T,GLASS_B,EDGE,0.024f,0.0016f,0);
   // 进入山谷按钮(圆角实色;点击区 x[-0.20,0.20] y[-0.695,-0.535])
   quad(1,-0.20f,-0.695f,0.20f,-0.535f,
        {0.24f,0.55f,0.38f,0.96f},{0.13f,0.38f,0.26f,0.96f},
        {0.93f,0.78f,0.45f,0.55f},0.080f,0.0016f,0);
 }
 // 大版本同意按钮(点击区与 engine_update state0 同步)
 if(g_state==0&&g_upd_state==5){
   quad(1,-0.44f,-0.66f,-0.05f,-0.50f,
        {0.24f,0.55f,0.38f,0.96f},{0.13f,0.38f,0.26f,0.96f},
        {0.93f,0.78f,0.45f,0.55f},0.080f,0.0016f,0);
   quad(1,0.05f,-0.66f,0.44f,-0.50f,GLASS_T,GLASS_B,EDGE,0.080f,0.0016f,0);
 }
 // 状态 ornament 分隔线(点击进入两侧)
 if(g_state==0&&g_upd_state==1){
   quad(3,-0.54f,-0.668f,-0.31f,-0.662f,{1,1,1,0.45f},{0,0,0,0},{0,0,0,0},0,0,0);
   quad(3,0.31f,-0.668f,0.54f,-0.662f,{1,1,1,0.45f},{0,0,0,0},{0,0,0,0},0,0,0);
 }
 // 底部进度条(全宽细条+金色填充+辉光线)
 quad(1,-1,-1.0f,1,-0.984f,{0,0,0,0.55f},{0,0,0,0.55f},{0,0,0,0},0,0,0);
 if(bp>0.001f){
   quad(1,-1.02f,-1.0f,-1+2.0f*bp,-0.984f,
        {1.0f,0.90f,0.60f,1.0f},{0.85f,0.68f,0.34f,1.0f},{0,0,0,0},0.008f,0,0);
   quad(3,-1.0f,-0.982f,-1+2.0f*bp,-0.976f,
        {1.0f,0.92f,0.66f,0.35f},{0,0,0,0},{0,0,0,0},0,0,0);
 }
 // ---- 文字(逐条颜色/透明度/阴影)----
 struct TItem{std::string s;float x,y,px,r,g,b,a;bool shadow;};
 vector<TItem> items;
 auto draw=[&](const std::string& s,float x,float y,float px,
               float r,float g,float b,float a,bool shadow=true){
   items.push_back({s,x,y,px,r,g,b,a,shadow});};
 auto center=[&](const std::string& s,float y,float px,
                 float r,float g,float b,float a){
   draw(s,-text_width(s,px)*0.5f,y,px,r,g,b,a);};
 // 标题(左上大字)+金线+英文副标题
 draw("Shuttleforge Cut",-0.93f,0.905f,2.95f,1,1,1,0.98f);
 quad(3,-0.925f,0.660f,-0.50f,0.666f,{0.93f,0.78f,0.45f,0.90f},
      {0,0,0,0},{0,0,0,0},0,0,0);
 draw("Shuttleforge Cut",-0.925f,0.625f,1.12f,1,1,1,0.82f);
 if(g_state==3){
   center("选择角色",0.72f,2.1f,1,1,1,0.97f);
   for(int i=0;i<2;i++){
     float cx=i?0.32f:-0.32f;bool sel=(i==g_player_sel);
     const char* lab=i?"男生":"女生";
     draw(lab,cx-text_width(lab,1.8f)*0.5f,-0.03f,1.8f,
          sel?0.97f:1.0f,sel?0.86f:1.0f,sel?0.58f:1.0f,0.97f);
     draw(i?"2":"1",cx-0.105f-text_width(i?"2":"1",1.15f)*0.5f,0.497f,1.15f,
          sel?0.16f:1.0f,sel?0.13f:1.0f,sel?0.07f:1.0f,0.95f,false);
   }
   draw("名字",-0.34f,-0.262f,1.05f,1,1,1,0.75f);
   std::string nm=g_player_name.empty()?"山谷朋友":g_player_name;
   bool cursor=fmodf(time,1.06f)<0.62f;
   draw(nm+(cursor?"_":""),-0.30f,-0.365f,1.55f,1,1,1,
        g_player_name.empty()?0.72f:0.97f,false);
   draw("进入山谷",-text_width("进入山谷",1.65f)*0.5f,-0.56f,1.65f,1,1,1,0.98f);
   center("点卡片选择 · 1 / 2 · Esc 返回",-0.76f,1.0f,1,1,1,0.62f);
 }else if(g_state==2){
   center("正在加载世界",0.20f,2.5f,1,1,1,0.97f);
   const char* stages[6]={"正在准备树木","正在准备工具","正在准备营地",
                          "正在生成山谷","正在准备声音","马上就好"};
   center(stages[std::min(5,g_load_stage)],0.045f,1.5f,1,1,1,0.85f);
 }else{
   draw("公告",0.465f,0.462f,1.42f,GOLD.r,GOLD.g,GOLD.b,0.97f,false);
   draw("NOTICE",0.895f-text_width("NOTICE",0.82f),0.448f,0.82f,1,1,1,0.50f,false);
   float y=0.355f;
   for(auto&line:wrap_text_lines(current_announce(),0.425f,1.22f,4)){
     if(y<=0.06f)break;
     if(!line.empty())draw(line,0.465f,y,1.22f,1,1,1,0.92f,false);
     y-=0.080f;
   }
   if(g_upd_state==5){
     char b[128];snprintf(b,sizeof(b),"有大版本更新 %s → %s",GAME_VERSION,g_upd_ver.c_str());
     center(b,-0.30f,1.95f,1,1,1,0.97f);
     center("更新后进入游戏",-0.43f,1.05f,1,1,1,0.72f);
     draw("现在更新",-0.245f-text_width("现在更新",1.5f)*0.5f,-0.532f,1.5f,1,1,1,0.98f);
     draw("以后再说",0.245f-text_width("以后再说",1.5f)*0.5f,-0.532f,1.5f,1,1,1,0.92f);
   }else if(g_upd_state==1){
     float pulse=0.74f+0.26f*(0.5f+0.5f*sinf(time*2.4f));
     center("点击进入游戏",-0.585f,2.3f,1,1,1,pulse);
     center("CLICK TO ENTER",-0.745f,0.85f,1,1,1,0.55f*pulse+0.15f);
   }else{
     char b[160];
     if(g_upd_state==2||g_upd_state==3||g_upd_state==4){
       // 小补丁强制更新:明确「正在更新 当前→目标」,不许只转圈不说版本
       snprintf(b,sizeof(b),"正在更新 %s → %s",GAME_VERSION,
                g_upd_ver.empty()?"最新版":g_upd_ver.c_str());
       center(b,-0.52f,2.05f,1,1,1,0.97f);
       center(g_upd_state==2?"正在下载更新包":g_upd_state==3?"正在安装更新":"更新失败，正在重试",
              -0.665f,1.10f,1,1,1,0.78f);
     }else{
       snprintf(b,sizeof(b),"正在检查更新（当前版本 %s）",GAME_VERSION);
       center(b,-0.585f,1.70f,1,1,1,0.95f);
     }
     for(int i=0;i<3;i++){ // 等待点
       float a=0.25f+0.75f*std::max(0.0f,sinf(time*3.2f-i*0.9f));
       float cx=-0.045f+i*0.045f;
       quad(1,cx-0.008f,-0.745f,cx+0.008f,-0.716f,
            {1,1,1,a},{1,1,1,a},{0,0,0,0},0.010f,0,0);
     }
   }
 }
 {char b[64];snprintf(b,sizeof(b),"版本 %s",GAME_VERSION);
  draw(b,-0.965f,-0.905f,1.0f,1,1,1,0.75f);}
 {char b[32];snprintf(b,sizeof(b),"%d%%",(int)(bp*100+0.5f));
  draw(b,0.965f-text_width(b,1.45f),-0.915f,1.45f,1,1,1,0.90f);}
 draw("Font by MiSans",-text_width("Font by MiSans",0.75f)*0.5f,-0.925f,0.75f,1,1,1,0.52f);
 // 逐条绘制(阴影偏移+正色)
 struct TV{float x,y,u,v;};
 glUseProgram(g_prog_text);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g_font_tex);
 uni_1i(g_prog_text,"atlas",0);
 int loc=glGetUniformLocation(g_prog_text,"col");
 int loff=glGetUniformLocation(g_prog_text,"off");
 glBindVertexArray(g_text_vao);
 glBindBuffer(GL_ARRAY_BUFFER,g_text_vbo);
 for(auto&it:items){
   vector<TV> tv;text_quads(tv,it.s,it.x,it.y,it.px);
   if(tv.empty())continue;
   glBufferData(GL_ARRAY_BUFFER,tv.size()*sizeof(TV),tv.data(),GL_DYNAMIC_DRAW);
   glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(TV),(void*)0);
   glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(TV),(void*)8);
   glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
   if(it.shadow){
     if(loff>=0)glUniform2f(loff,3.2f/g_w,-3.2f/g_h);
     if(loc>=0)glUniform4f(loc,0,0,0,0.50f*it.a);
     glDrawArrays(GL_TRIANGLES,0,(GLsizei)tv.size());
   }
   if(loff>=0)glUniform2f(loff,0,0);
   if(loc>=0)glUniform4f(loc,it.r,it.g,it.b,it.a);
   glDrawArrays(GL_TRIANGLES,0,(GLsizei)tv.size());
 }
 glEnable(GL_DEPTH_TEST);
}

void engine_render(float time){
 if(g_state!=1){render_menu_loading(time);return;}
 Mat lvp=light_vp();
 // shadow pass
 glBindFramebuffer(GL_FRAMEBUFFER,g_shadow_fbo);
 glViewport(0,0,2048,2048);
 glClear(GL_DEPTH_BUFFER_BIT);
 glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
 glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(2.0f,4.0f);
 glUseProgram(g_prog_depth);
 uni_mat(g_prog_depth,"vp",lvp);
 uni_1f(g_prog_depth,"alpha_mode",0);
 g_terrain.draw();g_props.draw();g_bark.draw();g_rockm.draw();
 uni_1f(g_prog_depth,"alpha_mode",1);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g_tex_leaf);
 uni_1i(g_prog_depth,"card",0);
 g_leaf.draw();
 glDisable(GL_POLYGON_OFFSET_FILL);
 // 内部分辨率锁档见engine_resize:此处永不改scale,掏刀/切刀/挥砍地面零跳变
 g_last_time=time; (void)g_scale_cooldown;
 int rw=std::max(320,(int)(g_w*g_render_scale));
 int rh=std::max(180,(int)(g_h*g_render_scale));
 ensure_scene_fbo(rw,rh);
 // main pass -> scene FBO
 glBindFramebuffer(GL_FRAMEBUFFER,g_scene_fbo);
 glViewport(0,0,rw,rh);
 {V3 fc=fog_color();glClearColor(fc.x,fc.y,fc.z,1);}
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 V3 fwd=v3(sinf(g_yaw)*cosf(g_pitch),sinf(g_pitch),cosf(g_yaw)*cosf(g_pitch));
 // 世界相机=物理位置原样:无head-bob/无横向摆/无呼吸/无眼高平滑。
 // 地面只随人真实位移流动;起伏全在viewmodel偏移里(见下方sway+bob块)。
 V3 cam_r=g_cam;
 Mat view=mat_look(cam_r,cam_r+fwd,V3{0,1,0});
 Mat proj=mat_persp(1.15f,(float)g_w/g_h,0.1f,600.0f);
 Mat vp=mat_mul(proj,view);
 // sky
 glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);glDisable(GL_CULL_FACE);
 glUseProgram(g_prog_sky);
 Mat skyvp=vp; // dome centred on origin; camera near origin, fine
 uni_mat(g_prog_sky,"vp",skyvp);
 uni_3f(g_prog_sky,"sun_dir",sun_dir());
 uni_1f(g_prog_sky,"time",time);
 uni_1f(g_prog_sky,"day_f",day_factor());
 uni_3f(g_prog_sky,"fog_col",fog_color());
 uni_1f(g_prog_sky,"rain",g_rain); // 天空overcast随雨量
 g_sky.draw();
 glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);
 glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
 g_clip_y=0;g_notch_depth=0;g_skin_apply=false;g_model_off=v3(0,0,0);
 g_model=Mat::identity(); // P0真凶:viewmodel刀矩阵残留到下一帧,地形/道具/树干/岩石全跟刀矩阵走=地面连刀瞎晃+整片白
 glDepthMask(GL_TRUE);glDisable(GL_BLEND);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
 draw_lit(g_prog_lit,g_far_terrain,0,g_tex_detail,vp,lvp,time,1);
 draw_lit(g_prog_lit,g_terrain,0,g_tex_detail,vp,lvp,time,1);
 draw_lit(g_prog_lit,g_props,0,g_tex_detail,vp,lvp,time);
 draw_lit(g_prog_lit,g_bark,0,g_tex_detail,vp,lvp,time,2);
 draw_lit(g_prog_lit,g_rockm,0,g_tex_detail,vp,lvp,time,3);
 { // 做饭仪式：铸铁锅+牛排（E 推进：撒盐→下锅→翻面→静置→切片）
   static Mesh pan; static bool pan_built=false;
   if(!pan_built){pan_built=true;
     V3 iron=v3(0.05f,0.05f,0.055f);
     int seg=28;float R=0.30f;
     for(int i=0;i<seg;i++){float a0=i*6.28318f/seg,a1=(i+1)*6.28318f/seg;
       V3 c=v3(0,0.02f,0);
       pan.tri(c,v3(sinf(a0)*R,0.02f,cosf(a0)*R),v3(sinf(a1)*R,0.02f,cosf(a1)*R),
               v3(0,1,0),v3(0,1,0),v3(0,1,0),iron);
       V3 n0=v3(sinf(a0),0.35f,cosf(a0)),n1=v3(sinf(a1),0.35f,cosf(a1));
       pan.quad(v3(sinf(a0)*R,0.02f,cosf(a0)*R),v3(sinf(a0)*(R+0.05f),0.085f,cosf(a0)*(R+0.05f)),
                v3(sinf(a1)*(R+0.05f),0.085f,cosf(a1)*(R+0.05f)),v3(sinf(a1)*R,0.02f,cosf(a1)*R),
                n0,iron);
     }
     // 手柄
     pan.quad(v3(0.30f,0.05f,-0.035f),v3(0.62f,0.09f,-0.035f),v3(0.62f,0.09f,0.035f),v3(0.30f,0.05f,0.035f),v3(0,1,0),iron);
     pan.quad(v3(0.30f,0.02f,0.035f),v3(0.62f,0.06f,0.035f),v3(0.62f,0.06f,-0.035f),v3(0.30f,0.02f,-0.035f),v3(0,-1,0),iron);
     pan.upload();
   }
   float pan_y=terrain_h(1.0f,-37.05f)+0.34f;
   g_model=Mat::scaling(v3(1.15f,1.15f,1.15f));
   g_model_off=v3(1.0f,pan_y,-37.05f);
   draw_lit(g_prog_lit,pan,0,g_tex_detail,vp,lvp,time,0);
   float by=terrain_h(1.2f,-36.4f)+0.64f;
   g_meat_seed=1.0f;g_meat_quality=0.9f;
   if(g_cook_stage==5){ // 切片扇形摆开，切面看熟度
     for(int i=0;i<5;i++){
       g_model=Mat::scaling(v3(0.55f,1.9f,1.55f));
       g_model_off=v3(1.02f+i*0.085f,by+0.02f,-36.42f+i*0.012f);
       g_meat_cut=1;g_meat_cook=(g_sear_a+g_sear_b)*0.5f;g_meat_salt=0.4f;
       draw_lit(g_prog_lit,g_meat,0,g_tex_detail,vp,lvp,time,4);
     }
   }else{
     bool inpan=(g_cook_stage==2||g_cook_stage==3);
     float lift=g_flip_anim>0?sinf(g_flip_anim*3.14159f)*0.22f:0;
     g_model=Mat::scaling(v3(1.55f,1.9f,1.55f));
     g_model_off=inpan?v3(1.0f,pan_y+0.075f+lift,-37.05f):v3(1.2f,by+0.02f,-36.4f);
     g_meat_cut=0;
     g_meat_cook=(g_cook_stage==3)?g_sear_b:(g_cook_stage>=4?(g_sear_a+g_sear_b)*0.5f:g_sear_a*0.85f);
     g_meat_salt=(g_cook_stage>=1)?1.0f:0.0f;
     draw_lit(g_prog_lit,g_meat,0,g_tex_detail,vp,lvp,time,4);
     // 旁边一块差牛对照（雪花少）
     g_model=Mat::scaling(v3(1.55f,1.9f,1.55f));
     g_model_off=v3(1.62f,by+0.02f,-36.55f);
     g_meat_seed=2.0f;g_meat_quality=0.18f;g_meat_cook=0;g_meat_salt=0;
     draw_lit(g_prog_lit,g_meat,0,g_tex_detail,vp,lvp,time,4);
   }
   g_model_off=v3(0,0,0);g_model=Mat::identity();g_meat_cut=0;g_meat_cook=0;g_meat_salt=1;
 }
 { // 画架+画布（河边，走近按住P/鼠标落笔，1-8换色）
   static Mesh easel,canvas_mesh; static bool easel_built=false;
   if(!easel_built){easel_built=true;
     V3 wood=v3(0.42f,0.30f,0.18f);
     auto leg=[&](float x0,float z0,float x1,float z1){
       V3 a=v3(x0,0,z0),b=v3(x1,1.55f,z1);
       V3 side=v3(0.055f,0,0.02f);
       easel.quad(a-side,b-side,b+side,a+side,v3(0,0,1),wood);
       easel.quad(a+side,b+side,b-side,a-side,v3(0,0,-1),wood);
     };
     leg(-0.42f,0.10f,-0.30f,-0.06f);
     leg(0.42f,0.10f,0.30f,-0.06f);
     leg(0.0f,-0.45f,0.0f,-0.10f);
     easel.quad(v3(-0.48f,0.52f,0.045f),v3(0.48f,0.52f,0.045f),
                v3(0.48f,0.58f,0.045f),v3(-0.48f,0.58f,0.045f),v3(0,0,1),wood);
     // 画框四边+背板
     V3 frame=v3(0.30f,0.20f,0.11f);
     easel.quad(v3(-0.48f,0.54f,0.02f),v3(0.48f,0.54f,0.02f),
                v3(0.48f,0.60f,0.015f),v3(-0.48f,0.60f,0.015f),v3(0,0,1),frame);
     easel.quad(v3(-0.48f,1.22f,-0.05f),v3(0.48f,1.22f,-0.05f),
                v3(0.48f,1.28f,-0.055f),v3(-0.48f,1.28f,-0.055f),v3(0,0,1),frame);
     easel.quad(v3(-0.48f,0.54f,0.02f),v3(-0.42f,0.54f,0.02f),
                v3(-0.42f,1.28f,-0.055f),v3(-0.48f,1.28f,-0.055f),v3(0,0,1),frame);
     easel.quad(v3(0.42f,0.54f,0.02f),v3(0.48f,0.54f,0.02f),
                v3(0.48f,1.28f,-0.055f),v3(0.42f,1.28f,-0.055f),v3(0,0,1),frame);
     easel.quad(v3(-0.44f,0.58f,-0.015f),v3(0.44f,0.58f,-0.015f),
                v3(0.44f,1.24f,-0.08f),v3(-0.44f,1.24f,-0.08f),v3(0,0,-1),frame);
     easel.upload();
     // 画布面（微倾）
     canvas_mesh.quad(v3(-0.44f,0.58f,0.03f),v3(0.44f,0.58f,0.03f),
                      v3(0.44f,1.24f,-0.035f),v3(-0.44f,1.24f,-0.035f),v3(0,0.1f,1),v3(1,1,1));
     // quad uv: a(0,0) b(1,0) c(1,1) d(0,1) via tri defaults - ok
     canvas_mesh.upload();
   }
   if(g_canvas_dirty&&g_canvas_tex){
     glBindTexture(GL_TEXTURE_2D,g_canvas_tex);
     static vector<unsigned char> flipped;
     flipped.resize(g_canvas.size());
     for(int y=0;y<CANVAS_H;y++)
       memcpy(&flipped[y*CANVAS_W*4],&g_canvas[(CANVAS_H-1-y)*CANVAS_W*4],CANVAS_W*4);
     glTexSubImage2D(GL_TEXTURE_2D,0,0,0,CANVAS_W,CANVAS_H,GL_RGBA,GL_UNSIGNED_BYTE,flipped.data());
     g_canvas_dirty=false;
   }
   float ey=terrain_h(-2.6f,-33.6f);
   g_model=Mat::translation(v3(-2.6f,ey,-33.6f))*Mat::rotation_y(0.85f);
   g_model_off=v3(0,0,0);
   glDisable(GL_CULL_FACE);
   draw_lit(g_prog_lit,easel,0,g_tex_detail,vp,lvp,time,0);
   draw_lit(g_prog_lit,canvas_mesh,0,g_canvas_tex,vp,lvp,time,10);
   glEnable(GL_CULL_FACE);
   g_model=Mat::identity();
 }
 glDisable(GL_CULL_FACE);
 { // 全部实体树：逐棵绘制（砍口/倒下状态独立）
   for(auto&te:g_trees){
     // 真资产树:站立/砍口/倒下/锯段全部用扫描模型,不再切旧建模
     float dc=hypotf(g_cam.x-te.x,g_cam.z-te.z);
     float sc=te.scale*2.7f;
     Mat m=Mat::translation(v3(te.x,te.gy-0.05f+(te.state>0?0.30f:0),te.z));
     if(te.state>0)
       m=m*Mat::rotation_y(-te.fall_dir)*Mat::rotation_z(-te.fall)*Mat::rotation_y(te.fall_dir);
     m=m*Mat::rotation_y(te.rot)*Mat::scaling(v3(sc,sc,sc));
     g_model=m;
     g_clip_y=(te.state==2&&te.cut_len>0)?te.cut_len/sc:0;
     g_notch_depth=0;
     glDisable(GL_CULL_FACE);
     {int gi=0;for(auto&g:(dc<34.0f?g_mdl_tree:g_mdl_tree_lod).groups)
       draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,gi++==1?11:8);}
     glEnable(GL_CULL_FACE);
     g_clip_y=0;
     if(te.notch_depth>0.03f&&te.state==0){ // 砍口木芯楔形叠在真树干上
       g_model=Mat::translation(v3(te.x,te.gy+te.notch_h,te.z))
              *Mat::rotation_y(-(te.notch_ang))
              *Mat::scaling(v3(te.scale*1.6f,te.scale*1.6f,te.scale*1.6f));
       draw_lit(g_prog_lit,g_notch,0,g_tex_detail,vp,lvp,time,6);
     }
     if(te.state>0){ // 树桩:真树桩模型
       g_model=Mat::translation(v3(te.x,te.gy,te.z))*Mat::rotation_y(te.rot)
              *Mat::scaling(v3(te.scale*1.3f,te.scale*1.3f,te.scale*1.3f));
       for(auto&g:g_mdl_props[3].groups) // tree_stump_01在props[3];scene[3]是兔子,旧版砍倒树原地长兔子
         draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,g.alpha?9:8);
     }
   }
   { // 远景森林:130-850m环带LOD树(确定性散布,420m内绘制)
     glDisable(GL_CULL_FACE);
     for(int i=0;i<340;i++){
       float h1=fract_sinf(i*17.13f),h2=fract_sinf(i*91.7f),h3=fract_sinf(i*47.3f);
       float ang=h1*6.28318f,rad=135.0f+h2*700.0f;
       float tx=cosf(ang)*rad,tz=sinf(ang)*rad-38.0f;
       if(fabsf(tz-river_z(tx))<9.0f)continue;
       if(fabsf(tz-road_z(tx))<8.0f)continue;
       if(hypotf(g_cam.x-tx,g_cam.z-tz)>430.0f)continue;
       float gy=terrain_h(tx,tz);
       if(gy>30.0f)continue; // 雪线以上不长树,防浮空
       float slope=fabsf(terrain_h(tx+2.5f,tz)-terrain_h(tx-2.5f,tz))
                  +fabsf(terrain_h(tx,tz+2.5f)-terrain_h(tx,tz-2.5f));
       float sc=2.4f+h3*1.6f;
       g_model=Mat::translation(v3(tx,gy-0.05f-slope*0.22f,tz))
              *Mat::rotation_y(h3*6.28f)*Mat::scaling(v3(sc,sc,sc));
       int gi=0;for(auto&g:g_mdl_tree_lod.groups)
         draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,gi++==1?11:8);
     }
     glEnable(GL_CULL_FACE);
   }
   for(auto&l:g_logs){
     g_model=Mat::translation(v3(l.x,l.gy,l.z))*Mat::rotation_y(l.rot)*Mat::rotation_z(1.5708f)*Mat::scaling(v3(1,l.len/1.15f,1));
     draw_lit(g_prog_lit,g_log_side,0,g_tex_detail,vp,lvp,time,2);
     draw_lit(g_prog_lit,g_log_cap,0,g_tex_detail,vp,lvp,time,5);
   }
   if(g_mdl_fern.ok)for(auto&pr:g_ferns){
     if(hypotf(g_cam.x-pr.x,g_cam.z-pr.z)>45.0f)continue;
     g_model=Mat::translation(v3(pr.x,pr.gy,pr.z))*Mat::rotation_y(pr.rot)
            *Mat::scaling(v3(pr.scale,pr.scale,pr.scale));
     for(auto&g:g_mdl_fern.groups)draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,15); // 蕨独立mode15降饱和,黑底丢弃
   }
   if(g_mdl_boulder.ok)for(auto&pr:g_boulders){
     if(hypotf(g_cam.x-pr.x,g_cam.z-pr.z)>70.0f)continue;
     g_model=Mat::translation(v3(pr.x,pr.gy,pr.z))*Mat::rotation_y(pr.rot)
            *Mat::scaling(v3(pr.scale,pr.scale,pr.scale));
     for(auto&g:g_mdl_boulder.groups)draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,13);
   }
   for(auto&pr:g_props2){ // 开源真资产道具
     CFModel& m=g_mdl_props[pr.mdl];if(!m.ok)continue;
     if(hypotf(g_cam.x-pr.x,g_cam.z-pr.z)>58.0f)continue;
     g_model=Mat::translation(v3(pr.x,pr.gy,pr.z))*Mat::rotation_y(pr.rot)
            *Mat::scaling(v3(pr.scale,pr.scale,pr.scale));
     float pmode=(pr.mdl==2?13:8); // 苔藓石走岩石湿痕/苔藓收尾
     if(pr.group>=0&&pr.group<(int)m.groups.size()){
       auto&g=m.groups[pr.group];
       draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,g.alpha?9:pmode);
     }else for(auto&g:m.groups)
       draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,g.alpha?9:pmode);
   }
   { // Fab真道具：帐篷/真画架/滑板/兔子/鱼竿/煎锅
     auto draw_model=[&](CFModel&m,V3 pos,float rot,float scale,int only_group=-1,int mode=-1){
       if(!m.ok)return;
       g_model=Mat::translation(pos)*Mat::rotation_y(rot)
              *Mat::scaling(v3(scale,scale,scale));
       if(only_group>=0&&only_group<(int)m.groups.size()){
         auto&g=m.groups[only_group];
         draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,mode>=0?mode:(g.alpha?9:8));
       }else for(auto&g:m.groups)
         draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,mode>=0?mode:(g.alpha?9:8));
     };
     draw_model(g_mdl_scene[0],v3(-6.2f,terrain_h(-6.2f,-33.5f),-33.5f),0.8f,1.7f);
     draw_model(g_mdl_scene[1],v3(-3.6f,terrain_h(-3.6f,-32.4f),-32.4f),2.6f,7.5f);
     if(!g_road_skate_taken)draw_model(g_mdl_scene[2],v3(6.0f,terrain_h(6.0f,road_z(6.0f))+0.02f,road_z(6.0f)),1.2f,1.0f);
     { // 兔子:画update推进的同一坐标(逃跑/慢逛/吃草),蹦高随速度,停下吃草不原地蹦
       float hop=g_rabbit_speed>0?fabsf(sinf(g_rabbit_hop))*(0.10f+g_rabbit_speed*0.035f):0.0f;
       // 全6组都画:旧版只画group0(包围盒y[-0.43,-0.02]的下半块),兔子大半截没画出来藏草里。
       // 模型头在+x侧(高组x[0,0.50]),rotation_y把+x映到(cos,-sin),对齐移动方向(sin,cos)须rot=yaw-1.57(旧+1.57头朝后)。
       draw_model(g_mdl_scene[3],v3(g_rabbit_x,terrain_h(g_rabbit_x,g_rabbit_z)+0.26f+hop,g_rabbit_z),
                  g_rabbit_yaw-1.57f,0.55f);
     }
     g_model=Mat::translation(v3(2.9f,terrain_h(2.9f,-34.6f),-34.6f))
            *Mat::rotation_z(0.5f)*Mat::scaling(v3(1,1,1));
     if(g_mdl_scene[4].ok)for(auto&g:g_mdl_scene[4].groups)
       draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,8);
     draw_model(g_mdl_scene[5],v3(1.9f,terrain_h(1.9f,-35.6f)+0.03f,-35.6f),0.4f,1.0f);
     // 真食物模型：大蒜/羊排/生肉摆营地树桩边
     draw_model(g_mdl_food[0],v3(0.75f,terrain_h(0.75f,-35.9f)+0.66f,-35.9f),0.3f,1.4f);
     draw_model(g_mdl_food[1],v3(1.55f,terrain_h(1.55f,-35.75f)+0.63f,-35.75f),1.1f,1.5f);
     draw_model(g_mdl_food[2],v3(2.45f,terrain_h(2.45f,-36.6f)+0.05f,-36.6f),0.6f,1.0f);
     draw_model(g_mdl_food[3],v3(4.85f,terrain_h(4.6f,-35.5f)+0.77f,-35.75f),0.9f,1.0f); // 面包卷野餐桌上
     draw_model(g_mdl_food[4],v3(2.0f,terrain_h(2.0f,-36.9f)-0.08f,-36.9f),0.7f,0.75f); // 烤乳猪营火边
     // 营地生活道具(Poly Haven CC0)：工具/提灯/锅桶/桌椅/餐具
     draw_model(g_mdl_camp[0],v3(1.35f,terrain_h(1.35f,-36.9f)+0.55f,-36.9f),0.7f,1.1f); // 斧插树桩
     draw_model(g_mdl_camp[1],v3(0.55f,terrain_h(0.55f,-35.5f)+0.64f,-35.5f),1.9f,1.0f); // 锯
     draw_model(g_mdl_camp[2],v3(-1.8f,terrain_h(-1.8f,-35.0f)+0.45f,-35.0f),0.4f,1.0f); // 铲
     draw_model(g_mdl_camp[3],v3(-2.6f,terrain_h(-2.6f,-37.6f)+0.02f,-37.6f),0.9f,1.15f); // 提灯
     draw_model(g_mdl_camp[4],v3(-1.05f,terrain_h(-1.05f,-37.3f)+0.02f,-37.3f),0.2f,1.0f); // 铜锅
     draw_model(g_mdl_camp[5],v3(-4.6f,terrain_h(-4.6f,-31.5f)+0.02f,-31.5f),0.5f,1.0f); // 木桶河边
     draw_model(g_mdl_camp[6],v3(-5.2f,terrain_h(-5.2f,-35.8f)+0.02f,-35.8f),0.35f,1.2f); // 木箱
     draw_model(g_mdl_camp[7],v3(-4.3f,terrain_h(-4.3f,-36.4f)+0.02f,-36.4f),0.1f,1.0f); // 木桶(酒桶)
     draw_model(g_mdl_camp[8],v3(4.6f,terrain_h(4.6f,-35.5f)+0.02f,-35.5f),1.35f,1.0f); // 野餐桌
     draw_model(g_mdl_camp[9],v3(3.4f,terrain_h(3.4f,-34.2f)+0.02f,-34.2f),-2.2f,1.0f); // 椅子
     draw_model(g_mdl_camp[10],v3(4.35f,terrain_h(4.6f,-35.5f)+0.77f,-35.2f),0.4f,1.0f); // 木碗桌上
     draw_model(g_mdl_camp[11],v3(4.85f,terrain_h(4.6f,-35.5f)+0.76f,-35.8f),0.9f,1.0f); // 木盘
     draw_model(g_mdl_camp[12],v3(4.6f,terrain_h(4.6f,-35.5f)+0.76f,-35.5f),2.4f,1.0f); // 水壶
     draw_model(g_mdl_camp[13],v3(0.95f,terrain_h(0.95f,-36.15f)+0.66f,-36.15f),0.8f,1.3f); // 红薯
     // Kenney CC0 占位(卡通风,待写实替换): 熊/独木舟/床/篱笆/路牌/菜园/柴堆
     draw_model(g_mdl_camp[14],v3(-16.0f,terrain_h(-16.0f,-54.0f)+0.02f,-54.0f),2.6f,3.2f,-1,12); // 熊林边
     draw_model(g_mdl_camp[15],v3(-7.6f,terrain_h(-7.6f,-29.5f)+0.16f,-29.5f),1.57f,2.9f,-1,12); // 独木舟河岸
     draw_model(g_mdl_camp[16],v3(-6.9f,terrain_h(-6.9f,-30.2f)+0.35f,-30.2f),1.2f,2.6f,-1,12); // 桨
     auto draw_placed=[&](int pk,float x,float z,float rot){
       float gy=terrain_h(x,z);
       struct PM{CFModel* m;float sc,yo,rz,rx;};
       PM pm{nullptr,1,0.02f,0,0};
       switch(pk){
         case 9:pm={&g_mdl_camp[0],1.1f,0.30f,0.55f,0};break;
         case 10:pm={&g_mdl_camp[1],1.0f,0.04f,1.45f,0};break; // 锯面躺平
         case 11:pm={&g_mdl_camp[2],1.0f,0.35f,0.45f,0};break;
         case 12:pm={&g_mdl_scene[4],1.0f,0.45f,0.35f,0};break; // 竿斜靠,握把不埋地
         case 13:pm={&g_mdl_tools[0],2.2f,0.02f,0,0};break; // 相机源模仅14cm,放大到可辨
         case 14:pm={&g_mdl_scene[2],1.0f,0.02f,0,0};break;
         case 15:pm={&g_mdl_tools[1],1.4f,0.03f,0,0};break; // 书源模本就平躺
         case 16:pm={&g_mdl_scene[0],1.7f,0.02f,0,0};break;
         case 17:pm={&g_mdl_tools[2],1.2f,0.02f,0,0};break;
         case 18:pm={&g_mdl_tools[3],1.0f,0.02f,0,0};break;
         default:break;
       }
       if(!pm.m||!pm.m->ok)return;
       g_model=Mat::translation(v3(x,gy+pm.yo,z))*Mat::rotation_y(rot)
              *Mat::rotation_z(pm.rz)*Mat::rotation_x(pm.rx)
              *Mat::scaling(v3(pm.sc,pm.sc,pm.sc));
       for(auto&g:pm.m->groups)
         draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,g.alpha?9:8);
     };
     for(auto&pl:g_placed)draw_placed(placed_item(pl),pl.x,pl.z,pl.rot);
     if(g_skating)draw_placed(14,g_cam.x,g_cam.z,-g_skate_dir); // 板在脚下随行
     if(g_state==1&&!g_menu_open&&!g_backpack_open&&!g_skating&&placeable_item(g_equip_item)){
       float px,pz;const char*why="";bool ok=place_target(g_equip_item,px,pz,why);
       g_ghost=ok?1.0f:2.0f; // 绿=可放 红=不可放
       glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
       glDepthMask(GL_FALSE);
       draw_placed(g_equip_item,px,pz,-g_yaw);
       glDepthMask(GL_TRUE);glDisable(GL_BLEND);g_ghost=0;
     }
     for(int i=0;i<5;i++){float fx=2.0f+i*1.02f;
       draw_model(g_mdl_camp[18],v3(fx,terrain_h(fx,-40.5f)+0.05f,-40.5f),0.0f,1.0f,-1,12);} // 篱笆
     draw_model(g_mdl_camp[19],v3(1.2f,terrain_h(1.2f,-41.6f)+0.05f,-41.6f),0.3f,1.6f,-1,12); // 路牌
     draw_model(g_mdl_camp[20],v3(3.2f,terrain_h(3.2f,-39.6f)+0.05f,-39.6f),0.4f,1.3f,-1,12); // 南瓜
     draw_model(g_mdl_camp[20],v3(4.1f,terrain_h(4.1f,-39.9f)+0.05f,-39.9f),1.4f,1.0f,-1,12);
     draw_model(g_mdl_camp[21],v3(3.65f,terrain_h(3.65f,-39.3f)+0.05f,-39.3f),0.2f,0.8f,-1,12); // 胡萝卜
     draw_model(g_mdl_camp[22],v3(-3.4f,terrain_h(-3.4f,-38.6f)+0.05f,-38.6f),0.6f,1.1f,-1,12); // 柴堆
     { // 真花小簇:勋章菊/长春花/野草,小尺寸散布草甸河岸
       for(int i=0;i<110;i++){
         float h1=fract_sinf(i*12.9898f),h2=fract_sinf(i*78.233f),h3=fract_sinf(i*37.719f);
         float fx=(h1-0.5f)*76.0f,fz=-38.0f+(h2-0.5f)*62.0f;
         if(hypotf(fx,fz+38.0f)<5.5f)continue; // 营地空地不长
         if(fabsf(fz-river_z(fx))<5.0f)continue;
         if(fabsf(fz-road_z(fx))<5.0f)continue;
         if(hypotf(g_cam.x-fx,g_cam.z-fz)>55.0f)continue;
         int mi=24+(i%3);
         draw_model(g_mdl_camp[mi],v3(fx,terrain_h(fx,fz)+0.01f,fz),
                    h3*6.28f,0.38f+h3*0.30f,-1,16); // mode16季节/雨湿,只染叶不染花
       }
     }
   }
   { // 柳条编织：捕蟹笼(河边)+鱼陷阱+筐(营地)，经纬环竖条
     static Mesh trap,basket;static bool woven_built=false;
     if(!woven_built){woven_built=true;
       auto woven=[&](Mesh&m,float R,float H,int ribs,int rings,float taper){
         for(int r=0;r<rings;r++){
           float t=(float)r/(rings-1),y=t*H;
           float rad=R*(1.0f-taper*t)*(0.82f+0.18f*sinf(t*3.14159f));
           float tube=0.012f;
           int seg=28;unsigned base=m.v.size();
           for(int i=0;i<=seg;i++){float a=i*6.28318f/seg;
             float wob=1.0f+0.05f*sinf(a*ribs+(r%2)*3.14159f);
             for(int k=0;k<5;k++){float b=k*6.28318f/4;
               Vert v{};float rr=rad*wob+cosf(b)*tube;
               v.p[0]=sinf(a)*rr;v.p[1]=y+sinf(b)*tube;v.p[2]=cosf(a)*rr;
               v.n[0]=sinf(a)*cosf(b);v.n[1]=sinf(b);v.n[2]=cosf(a)*cosf(b);
               v.c[0]=0.66f;v.c[1]=0.50f;v.c[2]=0.31f;
               v.uv[0]=a*2.0f;v.uv[1]=t*3.0f;m.v.push_back(v);}}
           for(int i=0;i<seg;i++)for(int k=0;k<4;k++){
             unsigned a0=base+i*5+k,b0=base+(i+1)*5+k;
             m.idx.insert(m.idx.end(),{a0,b0,a0+1,b0,b0+1,a0+1});}
         }
         for(int i=0;i<ribs;i++){ // 竖条
           float a=i*6.28318f/ribs;int steps=10;unsigned base=m.v.size();
           for(int j=0;j<=steps;j++){float t=(float)j/steps,y=t*H;
             float rad=R*(1.0f-taper*t)*(0.82f+0.18f*sinf(t*3.14159f));
             float wob=1.0f+0.05f*sinf(t*rings*3.14159f+(i%2)*3.14159f);
             for(int k=0;k<5;k++){float b=k*6.28318f/4;float tube=0.010f;
               Vert v{};float rr=rad*wob+cosf(b)*tube;
               v.p[0]=sinf(a)*rr;v.p[1]=y+sinf(b)*tube*0.4f;v.p[2]=cosf(a)*rr;
               v.n[0]=sinf(a);v.n[1]=0.2f;v.n[2]=cosf(a);
               v.c[0]=0.59f;v.c[1]=0.44f;v.c[2]=0.25f;
               v.uv[0]=i*0.5f;v.uv[1]=t*3.0f;m.v.push_back(v);}}
           for(int j=0;j<steps;j++)for(int k=0;k<4;k++){
             unsigned a0=base+j*5+k,b0=base+(j+1)*5+k;
             m.idx.insert(m.idx.end(),{a0,b0,a0+1,b0,b0+1,a0+1});}
         }
         m.upload();
       };
       woven(trap,0.34f,0.62f,18,11,0.45f);
       woven(basket,0.26f,0.34f,16,8,-0.25f);
     }
     float tx=-6.5f,tz=river_z(tx)+6.8f;
     g_model=Mat::translation(v3(tx,terrain_h(tx,tz)+0.02f,tz))*Mat::rotation_y(0.7f);
     draw_lit(g_prog_lit,trap,0,g_tex_detail,vp,lvp,time,2);
     float fx2=-4.2f,fz2=river_z(fx2)+8.6f;
     g_model=Mat::translation(v3(fx2,terrain_h(fx2,fz2)+0.02f,fz2))
            *Mat::rotation_z(1.45f)*Mat::rotation_y(0.4f);
     draw_lit(g_prog_lit,trap,0,g_tex_detail,vp,lvp,time,2);
     g_model=Mat::translation(v3(2.3f,terrain_h(2.3f,-35.2f)+0.02f,-35.2f));
     draw_lit(g_prog_lit,basket,0,g_tex_detail,vp,lvp,time,2);
   }
   // 远端玩家：简单身体（胶囊躯干+头），陪伴散步可见
   {
     static Mesh body; static bool body_built=false;
     if(!body_built){body_built=true;
       auto add_cyl=[&](float y0,float y1,float r,unsigned char cr,unsigned char cg,unsigned char cb){
         int seg=12;unsigned base=body.v.size();
         for(int i=0;i<=seg;i++){float a=i*6.28318f/seg;
           for(int k=0;k<2;k++){Vert v{};v.p[0]=sinf(a)*r;v.p[1]=k?y1:y0;v.p[2]=cosf(a)*r;
             v.n[0]=sinf(a);v.n[1]=0;v.n[2]=cosf(a);
             v.c[0]=cr/255.0f;v.c[1]=cg/255.0f;v.c[2]=cb/255.0f;v.uv[0]=0;v.uv[1]=k;
             body.v.push_back(v);}}
         for(int i=0;i<seg;i++){unsigned a=base+i*2;
           body.idx.insert(body.idx.end(),{a,a+1,a+2,a+1,a+3,a+2});}
       };
       auto add_sphere=[&](float cy,float r,unsigned char cr,unsigned char cg,unsigned char cb){
         int seg=12,rings=8;unsigned base=body.v.size();
         for(int j=0;j<=rings;j++){float ph=j*3.14159f/rings;
           for(int i=0;i<=seg;i++){float th=i*6.28318f/seg;Vert v{};
             v.p[0]=sinf(ph)*sinf(th)*r;v.p[1]=cy+cosf(ph)*r;v.p[2]=sinf(ph)*cosf(th)*r;
             v.n[0]=sinf(ph)*sinf(th);v.n[1]=cosf(ph);v.n[2]=sinf(ph)*cosf(th);
             v.c[0]=cr/255.0f;v.c[1]=cg/255.0f;v.c[2]=cb/255.0f;v.uv[0]=0;v.uv[1]=0;
             body.v.push_back(v);}}
         for(int j=0;j<rings;j++)for(int i=0;i<seg;i++){
           unsigned a=base+j*(seg+1)+i,b=a+seg+1;
           body.idx.insert(body.idx.end(),{a,b,a+1,b,b+1,a+1});}
       };
       add_cyl(0.0f,0.85f,0.19f,70,80,110);      // 腿/下身
       add_cyl(0.85f,1.45f,0.23f,180,90,60);     // 躯干（暖色衣服）
       add_sphere(1.62f,0.16f,232,190,160);      // 头
       body.upload();
     }
     int cnt=0;const NetPlayer* rp=net_players(cnt);
     for(int i=0;i<cnt;i++)if(rp[i].active){
       float gy=rp[i].y-1.7f;
       g_model=Mat::translation(v3(rp[i].x,gy,rp[i].z))*Mat::rotation_y(rp[i].yaw);
       draw_lit(g_prog_lit,body,0,0,vp,lvp,time,0);
     }
   }
   g_model=Mat::identity();
 }
 draw_lit(g_prog_lit,g_leaf,1,g_tex_leaf,vp,lvp,time);
 glDisable(GL_CULL_FACE);
 draw_lit(g_prog_lit,g_grass,0,g_tex_grass,vp,lvp,time,7);
 glEnable(GL_CULL_FACE);
 { // 雪地脚印:压实的椭圆凹痕
   for(auto&fp:g_footprints){
     if(fp.age>240.0f)continue;
     g_model=Mat::translation(v3(fp.x,terrain_h(fp.x,fp.z)+0.015f,fp.z))
            *Mat::rotation_y(-fp.rot)*Mat::scaling(v3(0.16f,0.02f,0.30f));
     draw_lit(g_prog_lit,g_log_cap,0,g_tex_detail,vp,lvp,time,5);
   }
   g_model=Mat::identity();
 }
 { // 鱼群:沿河弯游动,尾巴摆动,偶尔跃出水面(水面下先画)
   for(auto&f:g_fish){
     float fz=river_z(f.x)+f.off;
     if(hypotf(g_cam.x-f.x,g_cam.z-fz)>70.0f)continue;
     float jump=powf(std::max(0.0f,sinf(time*0.35f+f.ph*3.0f)),24.0f)*0.55f;
     float fy=-0.95f+0.18f*sinf(time*1.3f+f.ph)+jump;
     float dir=f.spd>=0?0.0f:3.14159f;
     float wig=sinf(time*7.0f+f.ph)*0.28f;
     g_model=Mat::translation(v3(f.x,fy,fz))*Mat::rotation_y(-dir+wig)
            *Mat::rotation_z(jump*1.2f)
            *Mat::scaling(v3(f.size,f.size,f.size));
     g_notch_depth=0;g_clip_y=0;
     draw_lit(g_prog_lit,g_fish_mesh,0,g_tex_detail,vp,lvp,time,14); // 鱼独立mode14,勿与草7共用
   }
   g_model=Mat::identity();
   // 河底卵石
   if(g_mdl_boulder.ok)for(int i=0;i<130;i++){
     float h1=fract_sinf(i*13.7f),h2=fract_sinf(i*71.3f),h3=fract_sinf(i*29.9f);
     float px=-95.0f+h1*190.0f,pz=river_z(px)+(h2-0.5f)*13.0f;
     if(hypotf(g_cam.x-px,g_cam.z-pz)>55.0f)continue;
     float sc=0.10f+h3*0.30f;
     g_model=Mat::translation(v3(px,terrain_h(px,pz)+0.02f,pz))
            *Mat::rotation_y(h3*6.28f)*Mat::scaling(v3(sc,sc*0.6f,sc));
     for(auto&g:g_mdl_boulder.groups)
       draw_lit(g_prog_lit,g.mesh,0,g.tex,vp,lvp,time,13);
   }
   g_model=Mat::identity();
 }
 // water transparent: 先拷贝场景供水面反射采样
 if(!g_refl_tex)glGenTextures(1,&g_refl_tex);
 glBindTexture(GL_TEXTURE_2D,g_refl_tex);
 glCopyTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,0,0,g_scene_w,g_scene_h,0);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glDepthMask(GL_FALSE);
 glUseProgram(g_prog_water);
 uni_mat(g_prog_water,"vp",vp);
 uni_3f(g_prog_water,"cam",g_cam);
 uni_3f(g_prog_water,"sun_dir",sun_dir());
 uni_1f(g_prog_water,"time",time);
 uni_3f(g_prog_water,"fog_col",fog_color());
 uni_1f(g_prog_water,"fog_den",0.0028f);
 uni_1f(g_prog_water,"season",g_season);
 uni_1f(g_prog_water,"day_f",day_factor());
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g_refl_tex);
 {GLint loc=glGetUniformLocation(g_prog_water,"scene");if(loc>=0)glUniform1i(loc,0);}
 {GLint loc=glGetUniformLocation(g_prog_water,"res");
  if(loc>=0)glUniform2f(loc,(float)g_scene_w,(float)g_scene_h);}
 g_water.draw();
 glDepthMask(GL_TRUE);
 if(g_cast_state>0){ // 浮漂(红白)+鱼线:透明水面之后画,不被水面盖住;mode14保顶点色
   static Mesh bob_mesh,line_mesh;
   if(!bob_mesh.vao){
     tube(bob_mesh,v3(0,-0.13f,0),v3(0,0.0f,0),0.052f,0.068f,v3(0.92f,0.92f,0.90f),10);
     tube(bob_mesh,v3(0,0.0f,0),v3(0,0.15f,0),0.068f,0.016f,v3(0.85f,0.12f,0.10f),10);
     bob_mesh.upload();
     tube(line_mesh,v3(0,0,0),v3(0,1,0),0.006f,0.006f,v3(0.85f,0.88f,0.85f),5);
     line_mesh.upload();}
   glDisable(GL_BLEND);
   g_model=Mat::translation(v3(g_float_x,g_float_y,g_float_z));
   draw_lit(g_prog_lit,bob_mesh,0,g_tex_detail,vp,lvp,time,14);
   // 竿尖近似位:按相机基(前/右/上)偏移对齐viewmodel竿尖的屏幕位置,
   // 旧版固定世界偏移鱼线终点悬空与竿脱节(2026-12-25截图实证)
   float sy=sinf(g_yaw),cy=cosf(g_yaw),sp2=sinf(g_pitch),cp2=cosf(g_pitch);
   V3 fwd3=v3(sy*cp2,sp2,cy*cp2),rgt=v3(-cy,0,sy),upv=v3(-sy*sp2,cp2,-cy*sp2);
   V3 tip=g_cam+fwd3*1.8f+rgt*1.02f+upv*0.22f;
   V3 bob=v3(g_float_x,g_float_y+0.08f,g_float_z);
   V3 axis=bob-tip;float len=sqrtf(dot(axis,axis));
   if(len>0.1f){axis=axis*(1.0f/len);
     V3 up=fabsf(axis.y)<0.9f?v3(0,1,0):v3(1,0,0);
     V3 t1=norm(cross(axis,up)),t2=cross(axis,t1);
     Mat lm=Mat::identity(); // 单位圆柱沿+y:基列=侧向/轴向*长/侧向,平移=竿尖
     lm.m[0]=t1.x;lm.m[1]=t1.y;lm.m[2]=t1.z;
     lm.m[4]=axis.x*len;lm.m[5]=axis.y*len;lm.m[6]=axis.z*len;
     lm.m[8]=t2.x;lm.m[9]=t2.y;lm.m[10]=t2.z;
     lm.m[12]=tip.x;lm.m[13]=tip.y;lm.m[14]=tip.z;
     g_model=lm;draw_lit(g_prog_lit,line_mesh,0,g_tex_detail,vp,lvp,time,14);}
   g_model=Mat::identity();glEnable(GL_BLEND);
 }
 // 四季飘落粒子：春花瓣/秋落叶/冬雪
 glUseProgram(g_prog_part);
 uni_mat(g_prog_part,"vp",vp);
 uni_3f(g_prog_part,"cam",g_cam);
 uni_1f(g_prog_part,"time",time);
 uni_1f(g_prog_part,"season",g_season);
 uni_1f(g_prog_part,"rain",g_rain);
 glBindVertexArray(g_part_vao);
 glDrawArrays(GL_POINTS,0,1600+(int)(2600.0f*g_rain));
 // 营火火焰粒子（加色混合）
 glBlendFunc(GL_ONE,GL_ONE);
 glDepthMask(GL_FALSE);
 glUseProgram(g_prog_fire);
 uni_mat(g_prog_fire,"vp",vp);
 uni_3f(g_prog_fire,"fire_pos",v3(0,terrain_h(0,-38)+0.18f,-38));
 uni_1f(g_prog_fire,"time",time);
 uni_1f(g_prog_fire,"spark",0);
 glBindVertexArray(g_part_vao);
 glDrawArrays(GL_POINTS,0,120);
 uni_1f(g_prog_fire,"spark",1); // 火星
 glDrawArrays(GL_POINTS,0,130);
 glDepthMask(GL_TRUE);
 glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

 // ---- 菜刀第一视角（Q掏刀 V检视 左键挥砍；真模型文件待取回后替换）----
 if(g_state==1&&!g_photo_pending&&(g_knife_out||g_equip_item<0||BP_ITEMS[g_equip_item].knife<0)){ // 拍照帧不拍进手/相机
   static Mesh cleaver,hand_mesh,bfly_blade,bfly_handle;static bool cleaver_built=false;
   if(!cleaver_built){cleaver_built=true;
     V3 steel=v3(0.62f,0.65f,0.68f),edge=v3(0.85f,0.88f,0.90f),
        wood=v3(0.42f,0.27f,0.15f),skin=v3(0.80f,0.60f,0.45f);
     // 刀身：宽矩形薄片，刃口向下，前端微弧
     float L=0.30f,H=0.105f,T=0.004f;
     Mesh* cur=&cleaver;
     auto box=[&](float x0,float x1,float y0,float y1,float z0,float z1,V3 c){
       V3 a=v3(x0,y0,z0),b=v3(x1,y0,z0),cc=v3(x1,y1,z0),d=v3(x0,y1,z0);
       V3 a2=v3(x0,y0,z1),b2=v3(x1,y0,z1),c2=v3(x1,y1,z1),d2=v3(x0,y1,z1);
       cur->quad(a,b,cc,d,v3(0,0,-1),c);
       cur->quad(b2,a2,d2,c2,v3(0,0,1),c);
       cur->quad(d,cc,c2,d2,v3(0,1,0),c);
       cur->quad(b,a,a2,b2,v3(0,-1,0),c);
       cur->quad(cc,b,b2,c2,v3(1,0,0),c);
       cur->quad(a,d,d2,a2,v3(-1,0,0),c);
     };
     box(0.02f,L,0.0f,H,-T,T,steel);                 // 刀身
     box(0.02f,L,-0.012f,0.0f,-T*0.7f,T*0.7f,edge); // 刃口
     box(-0.115f,0.02f,0.028f,0.082f,-0.013f,0.013f,wood); // 木柄
     cur=&hand_mesh;
     box(-0.105f,-0.02f,0.022f,0.088f,-0.032f,-0.010f,skin); // 手掌(柄后)
     for(int i=0;i<4;i++) // 手指包柄
       box(-0.095f+i*0.024f,-0.080f+i*0.024f,0.016f,0.094f,0.013f,0.026f,skin);
     cur=&bfly_blade;
     box(0.0f,0.16f,-0.011f,0.011f,-0.0022f,0.0022f,steel);
     box(0.16f,0.185f,-0.004f,0.011f,-0.0018f,0.0018f,edge);
     box(-0.012f,0.012f,-0.014f,0.014f,-0.004f,0.004f,v3(0.35f,0.36f,0.38f));
     cur=&bfly_handle;
     V3 bcol=v3(0.10f,0.22f,0.55f);
     box(-0.135f,0.0f,-0.013f,0.013f,0.003f,0.015f,bcol);
     for(int i=0;i<4;i++)
       box(-0.12f+i*0.03f,-0.105f+i*0.03f,-0.006f,0.006f,0.015f,0.017f,v3(0.75f,0.78f,0.82f));
     cleaver.upload();hand_mesh.upload();bfly_blade.upload();bfly_handle.upload();
   }
   glClear(GL_DEPTH_BUFFER_BIT);
   V3 fwd3=v3(sinf(g_yaw)*cosf(g_pitch),sinf(g_pitch),cosf(g_yaw)*cosf(g_pitch));
   V3 right3=norm(cross(fwd3,v3(0,1,0)));
   V3 up3=cross(right3,fwd3);
   // 独立viewmodel通道:深度已清+小FOV(0.98<世界1.15)+近平面0.01,地面/墙永不裁刀;
   // 偏移距离乘VMK=tan(1.15/2)/tan(0.98/2)补偿焦距,屏幕位置/大小保持二轮成果
   Mat vm_vp=mat_mul(mat_persp(0.98f,(float)g_w/g_h,0.01f,10.0f),
                     mat_look(cam_r,cam_r+fwd3,V3{0,1,0}));
   const float VMK=1.214f;
   // 呼吸微动只在刀上(坐/躺更明显),世界相机不动
   float bob=sinf(g_breath_t*1.57f)*(0.004f+0.006f*g_sit_blend+0.008f*g_lie_blend);
   float ox=0.24f,oy=-0.21f+bob,oz=0.52f;
   float rx=-0.25f,ry=0.55f,rz=0.12f;
   { // 持刀姿势:pos=握把点(拳心),刀柄穿拳、刃朝右上斜指(P0握姿重做)
     // P0第二轮:oz拉远0.48->0.60整体缩约0.8倍+右移下移,拳不再居中挡视野(CS式右下)
     ox=0.29f;oy=-0.23f+bob;oz=0.60f;ry=0.30f;rz=0.65f;rx=-0.12f;}
   if(g_inspect_t>=0){ // 检视重做(12:48所有者:手向内弯/穿模/穿屏/太假):
     // 旧版刀与手两套独立大角度旋转(刀ry+-1.7/rz+-1.15,手另一相位)必然脱柄穿掌,
     // 且oz拉近到0.52穿屏。定版:手刀同一变换锁死相对位姿,只沿前臂纵轴小幅
     // 旋前/旋后看刃面两面,腕角钳真人范围;viewmodel后移缩小,轨迹包围盒钳制。
     float t=g_inspect_t/INSPECT_DUR;
     float ease=t<0.18f?(t/0.18f)*(t/0.18f)*(3-2*(t/0.18f))
               :t>0.82f?1.0f-((t-0.82f)/0.18f)*((t-0.82f)/0.18f)*(3-2*((t-0.82f)/0.18f)):1.0f;
     float u=std::max(0.0f,std::min(1.0f,(t-0.18f)/0.64f));
     float turn=sinf(u*3.14159f);
     float roll=sinf(u*6.28318f);
     float a_ry=0.42f,a_rz=0.30f,a_rx=0.18f,lift=0.075f;
     if(!g_knife_out&&g_equip_item>=9){a_ry=0.34f;a_rz=0.22f;lift=0.06f;}
     else if(g_knife_idx==0){a_ry=0.30f;a_rz=0.38f;a_rx=0.22f;}
     else if(g_knife_idx==1){a_ry=0.50f;a_rx=0.20f;}
     else if(g_knife_idx==2){a_ry=0.36f;a_rz=0.34f;roll=sinf(u*12.566f)*0.7f;}
     else if(g_knife_idx==3){a_ry=0.28f;a_rz=0.24f;a_rx=0.14f;lift=0.05f;}
     else if(g_knife_idx==8){a_ry=0.34f;a_rz=0.26f;}
     else if(g_knife_idx==9){a_ry=0.38f;a_rz=0.36f;roll=sinf(u*12.566f)*0.8f;}
     else if(g_knife_idx==4){a_ry=0.48f;a_rx=0.24f;}
     ox=0.29f-0.045f*ease; oy=-0.23f+lift*ease; oz=0.60f+0.07f*ease;
     ry=0.30f+a_ry*ease*roll;
     rz=0.65f-a_rz*ease*turn;
     rx=-0.12f-a_rx*ease*turn;
     ox=std::max(0.17f,std::min(0.35f,ox));
     oy=std::max(-0.29f,std::min(-0.07f,oy));
     oz=std::max(0.58f,std::min(0.74f,oz));
   }
   if(g_swing_t>=0){ // 挥砍+收刀(12:43所有者:攻击后收刀动作没有):
     // 旧版0.45s正弦劈完瞬间弹回待机。定版五段:预备后拉->加速劈->命中过冲->
     // 减速收刀回位(手腕翻回)->落定微沉。轻0.72s收刀快,重0.95s收刀慢。
     // 工具同曲线(斧劈/锯拉/铲挖都有收势),大件幅度缩放不变。
     float t=g_swing_t/swing_dur(g_swing_heavy);
     if(g_swing_heavy){ // 重击前刺:收势->刺出过冲->停顿->慢抽回+手腕翻回->微沉落定
       float stab; // 刺出量0..1.12
       if(t<0.18f)stab=-0.22f*sinf(t/0.18f*1.5708f);                    // 预备回收
       else if(t<0.42f){float u=(t-0.18f)/0.24f;stab=-0.22f+1.34f*powf(u,1.7f);} // 加速刺到过冲1.12
       else if(t<0.56f)stab=1.12f-0.12f*sinf((t-0.42f)/0.14f*1.5708f); // 命中停顿回落到1.0
       else if(t<0.92f){float u=(t-0.56f)/0.36f;stab=1.0f-(1.0f-cosf(u*3.14159f))*0.5f*0.96f;} // 慢抽回
       else stab=0.04f-0.04f*sinf((t-0.92f)/0.08f*3.14159f);           // 落定微沉回正
       float rec=t<0.56f?0.0f:std::min(1.0f,(t-0.56f)/0.36f);          // 收刀进度(手腕翻回)
       ox=0.29f-0.07f*std::max(0.0f,stab);oy=-0.23f+0.07f*std::max(0.0f,stab)
          -0.018f*sinf(std::max(0.0f,std::min(1.0f,(t-0.88f)/0.12f))*3.14159f);
       oz=0.60f-0.23f*stab; // 过冲oz~0.34,不贴近平面填屏
       rz=0.65f-0.40f*std::max(0.0f,stab)+0.10f*sinf(rec*3.14159f);    // 收刀手腕翻回带小弧
       ry=0.30f-0.25f*std::max(0.0f,stab);rx=-0.12f-0.23f*std::max(0.0f,stab);
     }else{
       float sw; // 劈砍量:预备-0.28 -> 过冲1.12 -> 跟随1.0 -> 收刀0.05 -> 微沉0
       if(t<0.15f)sw=-0.28f*sinf(t/0.15f*1.5708f);
       else if(t<0.42f){float u=(t-0.15f)/0.27f;sw=-0.28f+1.40f*powf(u,1.6f);}
       else if(t<0.56f)sw=1.12f-0.12f*sinf((t-0.42f)/0.14f*1.5708f);
       else if(t<0.90f){float u=(t-0.56f)/0.34f;sw=1.0f-(1.0f-cosf(u*3.14159f))*0.5f*0.95f;}
       else sw=0.05f-0.05f*sinf((t-0.90f)/0.10f*3.14159f);
       float rec=t<0.56f?0.0f:std::min(1.0f,(t-0.56f)/0.34f);
       ox=0.29f-0.21f*sw;
       oy=-0.23f+0.13f*sw-0.055f*std::max(0.0f,sw)*std::max(0.0f,sw)
          -0.016f*sinf(std::max(0.0f,std::min(1.0f,(t-0.88f)/0.12f))*3.14159f); // 落定微沉
       oz=0.60f-0.05f*sw+0.03f*sinf(rec*3.14159f); // 收刀略后撤再回位
       rz=0.65f-1.15f*sw+0.12f*sinf(rec*3.14159f); // 收刀手腕翻回
       ry=0.35f-0.5f*sw;rx=-0.15f-0.45f*sw+0.08f*sinf(rec*3.14159f);
       if(g_equip_item==9||g_equip_item==11)oy+=0.09f*sw; // 斧/铲抬高过顶再劈下
     }
     if(!g_knife_out&&g_equip_item>=9){ // 大件收幅防填屏/出画,斧铲全幅
       float k=(g_equip_item==9||g_equip_item==11)?1.0f:(g_equip_item==12||g_equip_item==17)?0.7f
              :(g_equip_item==10)?0.55f:0.45f;
       ox=0.29f+(ox-0.29f)*k;oy=-0.23f+(oy+0.23f)*k;oz=0.60f+(oz-0.60f)*k;
       rz=0.65f+(rz-0.65f)*k;ry=0.30f+(ry-0.30f)*k;rx=-0.12f+(rx+0.12f)*k;
     }
   }
   if(g_equip_t>=0){ // 切刀/掏刀:预备下沉->加速升起->过冲落定(CS手感,非匀速)
     float u=std::min(1.0f,g_equip_t/equip_dur());
     float f=u<0.18f?-0.14f*sinf(u/0.18f*1.5708f)
                    :ease_out_back(std::min(1.0f,(u-0.18f)/0.82f));
     float dip=(g_knife_idx==3?0.42f:0.30f); // 砍刀沉,下沉更多
     float rotk=(g_knife_idx==8?0.45f:1.0f); // 蝴蝶折叠态贴拳升起,少转防刀拳分离
     oy-=dip*(1.0f-f);ox+=0.11f*(1.0f-f);oz+=0.07f*(1.0f-f);
     rz-=0.95f*rotk*(1.0f-f);ry+=0.55f*rotk*(1.0f-f);rx+=0.35f*rotk*(1.0f-f);
   }
   if(g_sheathe_t>=0){ // 收刀:下沉旋转再消失,不瞬间没
     float u=std::min(1.0f,g_sheathe_t/0.32f);float e=u*u;
     oy-=0.38f*e;ox+=0.09f*e;oz+=0.05f*e;rz-=0.85f*e;ry+=0.45f*e;
   }
   // 手部变换与刀分离:检视时刀绕握把点翻转,手只做有限转腕(旧版手跟整圈转,袖口横过画面);
   // 挥砍时手小角度滞后于刀(手腕跟随,非手指动画)。equip/收刀手刀同升同降。
   { // 全部动态只加刀:行走起伏(上下+横摆+前后+滚转)+转头滞后sway。
     // 世界相机已锁物理位置,地面像素不随这些量动——刀明显独立于地面起伏。
     float inspk=g_inspect_t>=0?0.25f:1.0f;
     float be=g_bob_env*inspk;
     ox+=g_vm_sway_x+sinf(g_bob_phase*0.5f)*0.016f*be;
     oy+=g_vm_sway_y+sinf(g_bob_phase)*0.024f*be;
     oz+=cosf(g_bob_phase)*0.008f*be;
     rz+=g_vm_sway_x*1.6f+sinf(g_bob_phase*0.5f)*0.05f*be;
     ry+=g_vm_sway_x*0.8f;rx+=g_vm_sway_y*0.8f+cosf(g_bob_phase)*0.03f*be;
   }
   float hx=ox,hy=oy,hz=oz,hrx=rx,hry=ry,hrz=rz;
   if(g_inspect_t>=0){
     // 手刀相对变换全程锁死:hx/hy/hz/hrx/hry/hrz已等于刀的ox/oy/oz/rx/ry/rz,
     // 不再给手第二套旋转(旧版手向内折/脱柄/穿掌真凶)
   }else if(g_swing_t>=0){
     hx=0.29f+(ox-0.29f)*0.88f;hy=-0.23f+(oy+0.23f)*0.88f;hz=0.60f+(oz-0.60f)*0.88f;
     hry=0.30f+(ry-0.30f)*0.78f;hrz=0.65f+(rz-0.65f)*0.78f;hrx=-0.12f+(rx+0.12f)*0.78f;
   }
   V3 pos=cam_r+right3*(ox*VMK)+up3*(oy*VMK)+fwd3*(oz*VMK);
   V3 hpos0=cam_r+right3*(hx*VMK)+up3*(hy*VMK)+fwd3*(hz*VMK);
   Mat basis=mat_identity();
   basis.m[0]=right3.x;basis.m[1]=right3.y;basis.m[2]=right3.z;
   basis.m[4]=up3.x;basis.m[5]=up3.y;basis.m[6]=up3.z;
   basis.m[8]=-fwd3.x;basis.m[9]=-fwd3.y;basis.m[10]=-fwd3.z;
   g_model=Mat::translation(pos)*basis
          *Mat::rotation_y(ry)*Mat::rotation_x(rx)*Mat::rotation_z(rz);
   glDisable(GL_CULL_FACE);
   g_skin_apply=true;
   auto draw_real_hand=[&](Mat base){
     // 前臂+袖口:从拳心向右下出画,遮住断腕(旧版只有一只浮空手掌无前臂)
     {static Mesh arm;static bool arm_built=false;
      if(!arm_built){arm_built=true;
        tube(arm,v3(0.005f,-0.01f,0.01f),v3(0.025f,-0.055f,0.025f),0.017f,0.019f,v3(0.45f,0.30f,0.22f),12);
        tube(arm,v3(0.025f,-0.055f,0.025f),v3(0.105f,-0.245f,0.055f),0.019f,0.024f,v3(0.23f,0.26f,0.20f),12); // 袖口收细缩短斜下出画,不再长杆钉右下角(07:26所有者:刀和地面绑在一起)
        arm.upload();}
      Mat save=g_model;float save_sticker=g_sticker_c[2];g_sticker_c[2]=0;
      g_model=base; // 前臂跟手腕一起转,检视时不横成巨柱遮刀
      g_skin_apply=false;
      draw_lit(g_prog_lit,arm,0,g_tex_detail,vm_vp,lvp,time,0);
      g_model=save;g_sticker_c[2]=save_sticker;}
     if(g_hand_sel==3&&g_mdl_hand_pose[2].ok&&!g_mdl_hand_pose[2].groups.empty()){
       // MRTK骨骼姿势插值:curl按柄径/动作变(切刀松->握紧过冲,挥砍预备松劈下紧,
       // 检视松开调整,蝴蝶展开拨柄flick)。烘焙姿势插值,非实时骨骼蒙皮,如实。
       static const float HANDLE_CURL[10]={0.82f,0.88f,0.85f,0.96f,0.80f,0.90f,0.82f,0.84f,0.82f,0.74f}; // 鱼刀旧0.62手指垂柄外未握;折刀0.70捏柄尾;蝴蝶0.78双柄未包满
       float curl=g_knife_out?HANDLE_CURL[g_knife_idx]:(g_equip_item<0?0.55f:0.82f);
       float flick=0;
       if(g_equip_t>=0){float u=std::min(1.0f,g_equip_t/equip_dur());
         curl*=0.35f+0.65f*ease_out_back(u); // 掏出时手指张开,落定握紧带过冲
         if(g_knife_idx==8)flick=sinf(std::max(0.0f,std::min(1.0f,(u-0.35f)/0.6f))*3.14159f);}
       if(g_sheathe_t>=0)curl*=1.0f-0.55f*std::min(1.0f,g_sheathe_t/0.32f);
       if(g_swing_t>=0){float t=g_swing_t/swing_dur(g_swing_heavy);
         curl*=t<0.15f?0.88f:t<0.56f?1.14f:t<0.90f?1.14f-0.14f*((t-0.56f)/0.34f):1.0f;}
         // 手指:预备微松->劈下/过冲收紧->收刀渐松回握姿
       if(g_inspect_t>=0){float t=g_inspect_t/INSPECT_DUR;
         float ease=t<0.18f?t/0.18f:(t>0.82f?(1-t)/0.18f:1.0f);
         float u=std::max(0.0f,std::min(1.0f,(t-0.18f)/0.64f));
         curl*=1.0f-0.15f*ease; // 检视手指只微松,不摊掌脱柄
         if(g_knife_idx==8||g_knife_idx==9||g_knife_idx==2)
           flick=std::max(flick,(sinf(u*6.28318f)*0.5f+0.5f)*0.35f)*ease;}
       curl=std::max(0.0f,std::min(1.08f,curl));
       // 姿势权重:open->half->grip分段,再混flick
       float w[4]={0,0,0,0};
       if(curl<0.55f){w[0]=1-curl/0.55f;w[1]=curl/0.55f;}
       else{w[1]=1-(curl-0.55f)/0.45f;w[2]=(curl-0.55f)/0.45f;}
       flick=std::max(0.0f,std::min(1.0f,flick));
       for(int i=0;i<3;i++)w[i]*=1-flick;w[3]=flick;
       static vector<float> pose_src[4];static float last_w[4]={-9,-9,-9,-9};
       Mesh& pm=g_mdl_hand_pose[2].groups[0].mesh;
       if(pose_src[0].empty())for(int i=0;i<4;i++){
         auto& mv=g_mdl_hand_pose[i].groups[0].mesh.v;
         pose_src[i].resize(mv.size()*6);
         for(size_t k=0;k<mv.size();k++)for(int j=0;j<3;j++){
           pose_src[i][k*6+j]=mv[k].p[j];pose_src[i][k*6+3+j]=mv[k].n[j];}}
       bool dirty=false;for(int i=0;i<4;i++)if(fabsf(w[i]-last_w[i])>0.002f)dirty=true;
       if(dirty){for(int i=0;i<4;i++)last_w[i]=w[i];
         for(size_t k=0;k<pm.v.size();k++)for(int j=0;j<3;j++){
           float pp=0,nn=0;
           for(int i=0;i<4;i++){pp+=w[i]*pose_src[i][k*6+j];nn+=w[i]*pose_src[i][k*6+3+j];}
           pm.v[k].p[j]=pp;pm.v[k].n[j]=nn;}
         glBindBuffer(GL_ARRAY_BUFFER,pm.vbo);
         glBufferSubData(GL_ARRAY_BUFFER,0,pm.v.size()*sizeof(Vert),pm.v.data());}
       static float hp3[7]={1.10f,0,3.10f,1.05f,-0.02f,0.035f,0}; // 08:03看门狗复拍:rz2.50掌心朝镜头柄躺掌上手指不包前侧,3.10手指包柄前侧(猎刀/蝴蝶实证)
       static bool hp3_read=false;
       if(!hp3_read){hp3_read=true;const char* e=getenv("SHUTTLEFORGE_CUT_HAND_POSE");
         if(e)sscanf(e,"%f,%f,%f,%f,%f,%f,%f",&hp3[0],&hp3[1],&hp3[2],&hp3[3],&hp3[4],&hp3[5],&hp3[6]);}
       Mat save=g_model;float save_sticker=g_sticker_c[2];g_sticker_c[2]=0;
       g_model=base*Mat::translation(v3(hp3[4],hp3[5],hp3[6]))
              *Mat::rotation_y(hp3[1])*Mat::rotation_x(hp3[0])*Mat::rotation_z(hp3[2])
              *Mat::scaling(v3(hp3[3],hp3[3],hp3[3]));
       g_skin_apply=false;
       draw_lit(g_prog_lit,pm,0,g_mdl_hand_pose[2].groups[0].tex,vm_vp,lvp,time,8.3f);
       g_model=save;g_sticker_c[2]=save_sticker;g_skin_apply=true;
       return;
     }
     CFModel& hm=(g_hand_sel==1&&g_mdl_hand_fist.ok)?g_mdl_hand_fist
               :(g_hand_sel==2&&g_mdl_hand_grip2.ok)?g_mdl_hand_grip2:g_mdl_hand;
     if(!hm.ok){g_model=base;draw_lit(g_prog_lit,hand_mesh,0,g_tex_detail,vm_vp,lvp,time,0);return;}
     // 手模位姿:Mint握拳/握持为单位尺度需缩放;SHUTTLEFORGE_CUT_HAND_POSE=rx,ry,rz,scale,ox,oy,oz 调参用
     static float hp[7]={0.35f,0,-0.60f,0.078f,0,0,0};static bool hp_read=false; // 拳轴对齐柄轴(截图调定)
     if(!hp_read){hp_read=true;const char* e=getenv("SHUTTLEFORGE_CUT_HAND_POSE");
       if(e)sscanf(e,"%f,%f,%f,%f,%f,%f,%f",&hp[0],&hp[1],&hp[2],&hp[3],&hp[4],&hp[5],&hp[6]);}
     if(g_hand_sel==0){ // rig张开掌(旧,默认不用)
       g_model=base*Mat::translation(v3(-0.02f,-0.01f,0.015f))
              *Mat::rotation_z(0.30f)*Mat::rotation_y(-0.4f)*Mat::rotation_x(0.55f)*Mat::rotation_z(3.14159f)
              *Mat::scaling(v3(1.02f,1.02f,1.02f));
     }else{
       float sc=hp[3]>0?hp[3]:0.085f;
       g_model=base*Mat::translation(v3(hp[4],hp[5],hp[6]))
              *Mat::rotation_y(hp[1])*Mat::rotation_x(hp[0])*Mat::rotation_z(hp[2])
              *Mat::scaling(v3(sc,sc,sc));
     }
     g_skin_apply=false;
     float save_sticker=g_sticker_c[2];g_sticker_c[2]=0; // 贴纸只贴刃面,不贴手
     for(auto&g:hm.groups)draw_lit(g_prog_lit,g.mesh,0,g.tex,vm_vp,lvp,time,8.3f);
     g_sticker_c[2]=save_sticker;
     g_skin_apply=true;
   };
   {static const float STC[10][4]={ // cx,cy,r,plane(0=xy 1=zy) 各刀刃面贴纸位(末项蝴蝶刀推算,待模型核)
     {0.055f,0.005f,0.04f,0},{0,0.88f,0.15f,0},{0,0.05f,0.03f,0},{0.01f,0.30f,0.09f,1},
     {0.01f,0.15f,0.05f,0},{0,0.50f,0.22f,1},{0,0.50f,0.30f,1},{0,0.50f,0.14f,1},
     {-0.06f,0.005f,0.02f,0},{0.9f,1.2f,0.35f,0}}; // 蝴蝶刀刃面本地坐标/爪刀推算
   if(g_knife_out&&g_knife_idx>=0&&g_knife_idx<10){
     g_sticker_c[0]=STC[g_knife_idx][0];g_sticker_c[1]=STC[g_knife_idx][1];
     g_sticker_c[2]=STC[g_knife_idx][2];g_sticker_plane=STC[g_knife_idx][3];
   }else g_sticker_c[2]=0;}
   if(g_knife_out&&g_knife_idx==0){
     if(g_mdl_cleaver.ok){ // 真菜刀模型(CC0 kitchen knife),握把中心对拳心
       Mat save_model=g_model;
       {float ks=0.30f/std::max(0.01f,g_mdl_cleaver.mx[0]-g_mdl_cleaver.mn[0]);
        g_model=g_model*Mat::scaling(v3(1.0f,1.70f,1.0f))*Mat::rotation_z(2.63f)*Mat::scaling(v3(ks,ks,ks))
               *Mat::translation(v3(-0.120f,-0.070f,0));} // 模型长轴斜29deg转平;横向加宽1.55露宽刃面(原模型窄厨师形);握点靠柄端防黑柄垂拳下
       for(auto&g:g_mdl_cleaver.groups)
         draw_lit(g_prog_lit,g.mesh,0,g.tex,vm_vp,lvp,time,8.44f); // 菜刀刃面同厨师刀压曝光防惨白
       g_model=save_model;
     }else draw_lit(g_prog_lit,cleaver,0,g_tex_detail,vm_vp,lvp,time,0);
     V3 hpos=hpos0; // 菜刀检视不抛接:手刀锁死倾刃看刃口(旧颠刀脱柄太假)
     draw_real_hand(Mat::translation(hpos)*basis
            *Mat::rotation_y(hry)*Mat::rotation_x(hrx)*Mat::rotation_z(hrz)
            *Mat::translation(v3(0,0,0)));
   }else if(g_equip_item<0){ // 空手:拳头
     draw_real_hand(Mat::translation(hpos0)*basis
            *Mat::rotation_y(hry)*Mat::rotation_x(hrx)*Mat::rotation_z(hrz)
            *Mat::translation(v3(-0.01f,0.0f,0)));
   }else if(!g_knife_out){ // 工具手持模型(下载的真模型)
     // 工具逐件握姿(2026-12-25 06:51 自玩巡检):旧版不做握点对齐,斧/铲柄在拳外、
     // 锯刃横填半屏、书平躺不可见、帐篷/床整件糊脸。gx/gy/gz=模型本地握点对拳心,
     // rz=屏面倾角(外层已有0.65,此处多为负值抵消),ry/rx=模型朝向。
     struct ToolVM{CFModel* m;float sc,rz,ry,rx,ox,oy,gx,gy,gz;};
     ToolVM tv{nullptr,1,0,0,0,0,0,0,0,0};
     switch(g_equip_item){
       case 9: tv={&g_mdl_camp[0],0.62f,-0.95f,0.2f,0,0.045f,0.01f,0,-0.03f,0};break;   // 斧:柄穿拳,斧头左上
       case 10:tv={&g_mdl_camp[1],0.66f,-0.45f,1.45f,0,-0.015f,0.03f,0,0,-0.03f};break;      // 锯:长轴z转入屏面,柄在拳里刃朝右上
       case 11:tv={&g_mdl_camp[2],0.37f,2.19f,0.15f,0,-0.02f,0.01f,0,0.38f,0};break;    // 铲:铲面朝上左,D柄垂拳下
       case 12:tv={&g_mdl_scene[4],0.22f,-1.05f,0.1f,0,-0.03f,0.01f,0.25f,-0.05f,0};break;  // 鱼竿:握把/轮在拳里,竿尖斜上左
       case 13:tv={&g_mdl_tools[0],0.85f,-0.55f,2.9f,0.1f,-0.05f,0.02f,0,0.01f,0.01f};break; // 相机:托在拳上,镜头朝前
       case 14:tv={&g_mdl_scene[2],0.50f,-0.75f,0.5f,0,-0.06f,0.055f,0,0.10f,0};break;  // 滑板:横抱左下,拳扣近边
       case 15:tv={&g_mdl_tools[1],0.62f,-0.50f,0,1.35f,-0.05f,0.015f,0.03f,0.01f,0.09f};break; // 书:立起封面朝人,下沿入拳
       case 16:tv={&g_mdl_scene[0],0.12f,-0.60f,0.5f,0,-0.07f,0.03f,0,0,0};break;      // 帐篷:手持预览缩略,不整件糊脸
       case 17:tv={&g_mdl_tools[2],0.62f,-0.85f,0.2f,0,-0.035f,0.01f,-0.015f,0.13f,0};break; // 水瓶:瓶身入拳,盖朝左上
       case 18:tv={&g_mdl_tools[3],0.15f,-0.60f,0.45f,0,-0.08f,0.02f,0,0.25f,0};break;     // 床:手持预览缩略
       default:break;
     }
     if(tv.m&&tv.m->ok){
       g_model=g_model*Mat::translation(v3(tv.ox,tv.oy,0))
              *Mat::rotation_z(tv.rz)*Mat::rotation_y(tv.ry)*Mat::rotation_x(tv.rx)
              *Mat::scaling(v3(tv.sc,tv.sc,tv.sc))
              *Mat::translation(v3(-tv.gx,-tv.gy,-tv.gz));
       for(auto&g:tv.m->groups)draw_lit(g_prog_lit,g.mesh,0,g.tex,vm_vp,lvp,time,g.alpha?9:8.4f); // 8.4与刀同压曝光,防锯刃/床惨白
     }
     draw_real_hand(Mat::translation(hpos0)*basis
            *Mat::rotation_y(hry)*Mat::rotation_x(hrx)*Mat::rotation_z(hrz)
            *Mat::translation(v3(0,0,0)));
   }else if(g_knife_idx==8){ // 蝴蝶刀Tanky真模型三件:blade固定,双柄绕各自铰链转
     Mat save_model=g_model;
     float open=g_bfly_open;
     if(g_equip_t>=0){float u=std::max(0.0f,std::min(1.0f,(g_equip_t/equip_dur()-0.35f)/0.60f));
       open=ease_out_back(u);} // 先折叠贴拳升起,后半程才甩开(旧版0.18s刀拳分离悬空)
     if(g_sheathe_t>=0)open=std::max(0.0f,1.0f-g_sheathe_t/0.32f);
     if(g_inspect_t>=0){float t=g_inspect_t/INSPECT_DUR;
       float u=std::max(0.0f,std::min(1.0f,(t-0.18f)/0.64f));
       open=1.0f-(0.5f-0.5f*cosf(u*12.566f));} // 检视:折-开两次
     float oc=std::max(0.0f,std::min(1.0f,open));
     // 源模型是半开陈列姿态:双柄轴线-32.8°/-5.4°张成V形;展开落定须对齐+x与刃成一直线并拢
     // (对齐量随oc渐入,折叠端保持旧折叠角盖刃;过冲open>1时对齐封顶不反折)
     float a1=(1.0f-open)*-2.76f+0.572f*oc,a2=(1.0f-open)*-3.05f+0.094f*oc; // 折叠角:柄转到盖住刃面
     // 源坐标刃指-x/柄+x;整刀转-2.64rad使刃朝右上、双柄穿拳向左下
     // 铰链位随展开插值:折叠时铰链在拳内低位(折柄盖刃穿拳),展开后移到拳上(双柄穿拳)
     Mat bb=g_model*Mat::translation(v3(-0.02f+0.085f*oc,-0.03f+0.08f*oc,0))
           *Mat::rotation_z(-2.64f)*Mat::scaling(v3(1.45f,1.45f,1.45f));
     if(g_mdl_bfly[0].ok){g_model=bb;
       for(auto&g:g_mdl_bfly[0].groups)draw_lit(g_prog_lit,g.mesh,0,g.tex,vm_vp,lvp,time,8.4f);}
     // 铰链相对刀身原点(HB=(-7,24)mm):H1-HB=(7,7)mm,H2-HB=(-7,-7)mm
     if(g_mdl_bfly[1].ok){g_model=bb*Mat::translation(v3(0.007f,0.007f,0.0045f))*Mat::rotation_z(a1); // z错开:并拢后双柄厚度方向并排不互穿
       for(auto&g:g_mdl_bfly[1].groups)draw_lit(g_prog_lit,g.mesh,0,g.tex,vm_vp,lvp,time,8.4f);}
     if(g_mdl_bfly[2].ok){g_model=bb*Mat::translation(v3(-0.007f,-0.007f,-0.0045f))*Mat::rotation_z(a2);
       for(auto&g:g_mdl_bfly[2].groups)draw_lit(g_prog_lit,g.mesh,0,g.tex,vm_vp,lvp,time,8.4f);}
     g_model=save_model;
     draw_real_hand(Mat::translation(hpos0)*basis
            *Mat::rotation_y(hry)*Mat::rotation_x(hrx)*Mat::rotation_z(hrz)
            *Mat::translation(v3(0,0,0)));
   }else{ // 其余刀:逐把握把中心对拳心(旧版按包围盒中心放+手偏移-0.07=整把浮空)
     CFModel& km=g_mdl_knives[g_knife_idx-1];
     struct KFit{float len,grip_y,rz,ry,grip_x;}; // grip_x=0用包围盒中心x
     static const KFit KFIT[10]={
       {0.30f,0,0,0,0},        // 0菜刀走上面分支
       {0.34f,-0.18f,0,0,0},   // 1猎刀 握点靠柄尾,柄尾不垂出拳下
       {0.37f,-0.05f,0.10f,0.10f,0}, // 2鱼刀 放大+刃面转正对镜头(旧ry0.5转成细针)
       {0.42f,-0.13f,-0.12f,1.15f,0}, // 3砍刀 ry转面防黑棍
       {0.32f,-0.03f,0.05f,0,0},  // 4匕首
       {0.32f,-0.62f,0,0.55f,0},  // 5生存刀 柄心靠尾+刃面半转(全转柄成平板压拳上)
       {0.27f,-0.42f,0.08f,0.10f,0}, // 6折刀 握点由柄尾移向柄中(旧-0.60只捏住柄尾,整段柄露拳外) 模型长轴在YZ斜置,不可roll(全转刀身横平)
       {0.34f,-0.62f,0,1.0f,0},   // 7厨师刀 柄心y~-0.65+刃面转正,曝光走8.44再压
       {0.30f,0,0,0,0},           // 8蝴蝶走上面分支
       {0.26f,-1.62f,-0.50f,0,-0.95f}};// 9爪刀 指环(模型x-0.95,y-2.05)落指根下缘可见,rz压爪贴拳防悬空
     const KFit& kf=KFIT[g_knife_idx];
     float ylen=km.ok?std::max(0.01f,km.mx[1]-km.mn[1]):1.0f;
     float ks=kf.len/ylen;
     float cx=kf.grip_x!=0?kf.grip_x:(km.ok?(km.mn[0]+km.mx[0])*0.5f:0);
     float cz=km.ok?(km.mn[2]+km.mx[2])*0.5f:0;
     g_model=g_model*Mat::rotation_z(kf.rz)*Mat::rotation_z(-1.5708f)*Mat::rotation_y(kf.ry) // ry=绕模型长轴roll转面(砍/鱼刃面原侧对镜头)
            *Mat::scaling(v3(ks,ks,ks))
            *Mat::translation(v3(-cx,-kf.grip_y,-cz));
     if(km.ok)for(auto&g:km.groups)
       draw_lit(g_prog_lit,g.mesh,0,g.tex,vm_vp,lvp,time,g_knife_idx==7?8.44f:8.4f); // 厨师刀8.44刃面再压曝光
     draw_real_hand(Mat::translation(hpos0)*basis
            *Mat::rotation_y(hry)*Mat::rotation_x(hrx)*Mat::rotation_z(hrz)
            *Mat::translation(v3(0,0,0)));
   }
   g_skin_apply=false;g_sticker_c[2]=0;
   g_model=Mat::identity();g_model_off=v3(0,0,0); // viewmodel矩阵不许泄漏到世界绘制
   glEnable(GL_CULL_FACE);
 }
 { // 启动页底板+更新进度条 / 睡觉黑屏
   auto rect=[&](float x0,float y0,float x1,float y1,float r,float g,float b,float a){
     if(g_photo_pending)return; // 拍照帧:底板/图标/快捷栏全不进照片
     glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);
     glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
     glUseProgram(g_prog_fade);
     int lc=glGetUniformLocation(g_prog_fade,"col");
     int lr=glGetUniformLocation(g_prog_fade,"rect");
     if(lc>=0)glUniform4f(lc,r,g,b,a);
     if(lr>=0)glUniform4f(lr,(x0+1)*0.5f,(y0+1)*0.5f,(x1+1)*0.5f,(y1+1)*0.5f);
     glBindVertexArray(g_part_vao);
     glDrawArrays(GL_TRIANGLES,0,3);
     glEnable(GL_DEPTH_TEST);
   };

   // 物品缩略图图标(方框内)
   auto item_icon=[&](int idx,float cx,float cy,float s){
     float u=s; // 半宽
     float ys=(idx==4||idx==9||idx==19)?0.72f:1.0f; // 匕首/斧/爪刀纵长,压纵向免下端压住格内物品名
     auto R=[&](float x0,float y0,float x1,float y1,float r,float g,float b){
       rect(cx+x0*u,cy+y0*ys*u*1.6f,cx+x1*u,cy+y1*ys*u*1.6f,r,g,b,0.95f);};
     // 逐把刀形图标(旧版10把刀共用同一斜刃,快捷栏默认全是刀根本分不清)
     auto D=[&](float x0,float y0,float x1,float y1,float w,float r,float g,float b){
       int n=14;for(int i=0;i<=n;i++){float t=(float)i/n;
         float x=x0+(x1-x0)*t,y=y0+(y1-y0)*t;
         R(x-w,y-w,x+w,y+w,r,g,b);}}; // 阶梯斜线段
     const float SR=0.85f,SG=0.88f,SB=0.92f; // 刃面银
     if(idx==0){ // 菜刀:宽矩形刃+左柄
       R(-0.05f,-0.30f,0.88f,0.55f,SR,SG,SB);
       R(-0.05f,-0.42f,0.88f,-0.30f,0.55f,0.60f,0.68f);
       R(-0.88f,-0.28f,-0.05f,0.08f,0.35f,0.22f,0.14f);
       R(0.62f,0.28f,0.74f,0.42f,0.45f,0.50f,0.58f);
     }else if(idx==1){ // 猎刀:斜刃上挑尖+护手+棕柄
       D(-0.25f,-0.25f,0.55f,0.55f,0.17f,SR,SG,SB);
       D(0.45f,0.45f,0.88f,0.82f,0.09f,SR,SG,SB);
       R(-0.42f,-0.48f,-0.18f,-0.10f,0.80f,0.62f,0.25f);
       D(-0.85f,-0.80f,-0.38f,-0.40f,0.15f,0.42f,0.26f,0.15f);
     }else if(idx==2){ // 鱼刀:细长上弯刃+蓝柄
       for(int i=0;i<=12;i++){float t=i/12.0f;
         float x=-0.30f+t*1.15f,y=-0.30f+t*0.75f+t*t*0.35f;
         R(x-0.07f,y-0.07f,x+0.07f,y+0.07f,SR,SG,SB);}
       D(-0.88f,-0.78f,-0.34f,-0.34f,0.12f,0.30f,0.45f,0.55f);
     }else if(idx==3){ // 砍刀:超长宽刃+方头
       D(-0.30f,-0.30f,0.70f,0.70f,0.24f,0.72f,0.76f,0.82f);
       R(0.58f,0.58f,0.92f,0.92f,0.72f,0.76f,0.82f);
       D(-0.88f,-0.85f,-0.36f,-0.36f,0.14f,0.20f,0.16f,0.12f);
     }else if(idx==4){ // 匕首:窄菱刃+十字护手+缠绳柄(旧版宽三角像帽子,柄看不见)
       for(int i=0;i<8;i++){float t=i/7.0f,w=0.27f*(1.0f-t)+0.03f;
         R(-w,0.06f+t*0.80f,w,0.19f+t*0.80f,SR,SG,SB);}
       R(-0.035f,0.12f,0.035f,0.82f,0.55f,0.60f,0.68f); // 中脊
       R(-0.55f,-0.10f,0.55f,0.06f,0.80f,0.62f,0.25f); // 护手
       R(-0.20f,-0.80f,0.20f,-0.10f,0.48f,0.30f,0.17f); // 柄
       for(int i=0;i<3;i++)R(-0.20f,-0.66f+i*0.20f,0.20f,-0.58f+i*0.20f,0.28f,0.17f,0.10f); // 缠绳纹
       R(-0.27f,-0.95f,0.27f,-0.80f,0.80f,0.62f,0.25f); // 柄尾金帽
     }else if(idx==5){ // 生存刀:厚刃+锯齿背+黑柄孔
       D(-0.20f,-0.20f,0.60f,0.60f,0.22f,0.62f,0.66f,0.72f);
       D(0.50f,0.50f,0.90f,0.88f,0.10f,0.62f,0.66f,0.72f);
       for(int i=0;i<4;i++){float t=i/3.0f;
         float x=-0.02f+t*0.42f,y=0.22f+t*0.42f;
         R(x-0.06f,y-0.06f,x+0.06f,y+0.06f,0.10f,0.13f,0.11f);}
       D(-0.88f,-0.85f,-0.28f,-0.28f,0.17f,0.16f,0.17f,0.18f);
       R(-0.72f,-0.72f,-0.60f,-0.60f,0.75f,0.78f,0.82f);
     }else if(idx==6){ // 折刀:短刃半开+双柄片+转轴
       D(-0.05f,0.05f,0.75f,0.80f,0.14f,SR,SG,SB);
       D(-0.85f,-0.55f,0.02f,0.02f,0.13f,0.55f,0.35f,0.20f);
       D(-0.70f,-0.85f,0.05f,-0.18f,0.13f,0.40f,0.24f,0.14f);
       R(-0.10f,-0.08f,0.06f,0.08f,0.85f,0.70f,0.30f);
     }else if(idx==7){ // 厨刀:宽刃渐尖+黑柄铆钉
       for(int i=0;i<8;i++){float t=i/7.0f;
         float x=-0.15f+t*0.95f,y=-0.15f+t*0.85f,w=0.30f*(1.0f-t)+0.04f;
         R(x-w,y-w*0.6f,x+w,y+w*0.6f,SR,SG,SB);}
       D(-0.88f,-0.82f,-0.22f,-0.22f,0.15f,0.14f,0.14f,0.16f);
       R(-0.66f,-0.66f,-0.54f,-0.54f,0.85f,0.85f,0.88f);
       R(-0.44f,-0.44f,-0.32f,-0.32f,0.85f,0.85f,0.88f);
     }else if(idx==8){ // 蝴蝶刀:刃居中上+双柄V形张开
       D(0.0f,0.05f,0.10f,0.90f,0.13f,SR,SG,SB);
       D(-0.05f,0.0f,-0.80f,-0.85f,0.12f,0.30f,0.32f,0.38f);
       D(0.08f,0.0f,0.85f,-0.80f,0.12f,0.42f,0.45f,0.52f);
       R(-0.16f,-0.06f,0.0f,0.10f,0.85f,0.70f,0.30f);
       R(0.04f,-0.06f,0.20f,0.10f,0.85f,0.70f,0.30f);
     }else if(idx==19){ // 爪刀:弯爪弧+指环
       for(int i=0;i<=16;i++){float t=i/16.0f,a=2.7f-t*2.35f;
         float x=0.08f+0.72f*cosf(a),y=0.22f+0.72f*sinf(a),w=0.17f-0.09f*t;
         R(x-w,y-w,x+w,y+w,SR,SG,SB);}
       D(-0.60f,-0.46f,-0.46f,0.40f,0.21f,0.20f,0.16f,0.12f); // 柄:上接爪根、下接指环(旧版两头都断开)
       D(-0.52f,0.28f,-0.44f,0.48f,0.16f,0.80f,0.62f,0.25f); // 金色护手箍
       for(int i=0;i<3;i++){float y=-0.30f+i*0.24f; // 指槽暗纹
         R(-0.72f,y,-0.40f,y+0.07f,0.10f,0.08f,0.06f);}
       for(int i=0;i<12;i++){float a=i/12.0f*6.2832f;
         float x=-0.66f+0.26f*cosf(a),y=-0.64f+0.26f*sinf(a);
         R(x-0.09f,y-0.09f,x+0.09f,y+0.09f,0.80f,0.83f,0.88f);}
     }else if(idx==9){ // 斧
       R(-0.13f,-0.92f,0.08f,0.72f,0.45f,0.30f,0.18f);
       for(int i=0;i<6;i++){float t=i/5.0f; // 楔形斧头:靠柄窄、刃口宽高
         R(0.02f+t*0.72f,0.28f-t*0.30f,0.18f+t*0.72f,0.62f+t*0.34f,0.70f,0.73f,0.78f);}
       R(0.78f,-0.08f,0.92f,0.98f,0.88f,0.90f,0.94f); // 刃口亮边
       R(-0.22f,0.55f,0.10f,0.78f,0.55f,0.58f,0.64f); // 斧眼/锤背
     }else if(idx==10){ // 锯:高刃身+下缘锯齿+D形木柄(旧版一条细齿像梳子)
       R(-0.90f,0.02f,0.42f,0.48f,0.78f,0.81f,0.86f); // 刃身
       R(-0.90f,0.38f,0.42f,0.48f,0.58f,0.62f,0.68f); // 背脊压暗
       for(int i=0;i<9;i++){float x=-0.88f+i*0.145f; // 齿
         R(x,-0.22f,x+0.07f,0.04f,0.88f,0.90f,0.94f);}
       R(0.42f,-0.42f,0.90f,0.58f,0.52f,0.34f,0.20f); // 木柄
       R(0.56f,-0.20f,0.78f,0.36f,0.10f,0.13f,0.11f); // 柄孔(透底色)
     }else if(idx==11){ // 铲:D形握把+木柄+尖头铲面中脊(旧版方块刃像牌子)
       R(-0.34f,0.62f,-0.18f,0.92f,0.30f,0.20f,0.12f); // D柄两边
       R(0.18f,0.62f,0.34f,0.92f,0.30f,0.20f,0.12f);
       R(-0.34f,0.78f,0.34f,0.92f,0.42f,0.28f,0.16f); // D柄横握
       R(-0.09f,-0.02f,0.09f,0.66f,0.55f,0.38f,0.22f); // 木柄
       R(-0.09f,0.30f,0.09f,0.40f,0.42f,0.28f,0.16f); // 柄纹
       R(-0.15f,-0.20f,0.15f,0.02f,0.50f,0.53f,0.58f); // 铲颈套筒
       for(int i=0;i<7;i++){float t=i/6.0f,w=0.46f-0.40f*t*t; // 铲面:上宽下收成尖
         R(-w,-0.20f-t*0.66f,w,-0.08f-t*0.66f,0.68f,0.71f,0.76f);}
       R(-0.06f,-0.78f,0.06f,-0.16f,0.52f,0.56f,0.62f); // 中脊压暗
       R(-0.46f,-0.24f,-0.38f,-0.10f,0.90f,0.92f,0.95f); // 两侧刃口亮边
       R(0.38f,-0.24f,0.46f,-0.10f,0.90f,0.92f,0.95f);
     }else if(idx==12){ // 鱼竿
       D(-0.82f,-0.72f,0.70f,0.68f,0.075f,0.35f,0.55f,0.35f); // 竿身加粗(旧版点线近乎隐形)
       D(-0.82f,-0.72f,-0.45f,-0.38f,0.11f,0.45f,0.30f,0.18f); // 握把
       R(0.68f,-0.52f,0.72f,0.58f,0.92f,0.92f,0.92f); // 垂线(旧版y上下倒置根本没画出来)
       R(0.62f,-0.66f,0.78f,-0.52f,0.85f,0.30f,0.22f); // 红浮漂
       R(0.62f,-0.59f,0.78f,-0.52f,0.95f,0.95f,0.92f);
     }else if(idx==13){ // 相机:大机身+取景器凸起+同心镜头(旧版小黑盒)
       R(-0.88f,-0.58f,0.88f,0.42f,0.30f,0.31f,0.35f); // 机身
       R(-0.30f,0.42f,0.30f,0.66f,0.30f,0.31f,0.35f); // 取景器
       R(-0.88f,0.22f,0.88f,0.42f,0.55f,0.42f,0.28f); // 皮革饰条
       R(0.58f,0.48f,0.78f,0.62f,0.85f,0.35f,0.25f); // 快门钮
       R(-0.72f,0.48f,-0.48f,0.62f,0.92f,0.90f,0.80f); // 闪光灯
       R(-0.40f,-0.48f,0.40f,0.32f,0.16f,0.17f,0.20f); // 镜头筒
       R(-0.28f,-0.36f,0.28f,0.20f,0.35f,0.55f,0.78f); // 镜片
       R(-0.14f,-0.22f,0.14f,0.06f,0.10f,0.18f,0.32f);
       R(-0.20f,0.08f,-0.08f,0.18f,0.85f,0.92f,1.0f); // 高光
     }else if(idx==14){ // 滑板:两头上翘+奶白轮(旧版轮子黑底黑轮看不见)
       R(-0.72f,0.02f,0.72f,0.26f,0.88f,0.48f,0.20f); // 板面
       R(-0.92f,0.14f,-0.72f,0.38f,0.88f,0.48f,0.20f); // 翘头
       R(0.72f,0.14f,0.92f,0.38f,0.88f,0.48f,0.20f);
       R(-0.72f,0.16f,0.72f,0.26f,0.25f,0.55f,0.60f); // 板面条纹
       R(-0.62f,-0.14f,-0.40f,0.02f,0.65f,0.68f,0.72f); // 支架
       R(0.40f,-0.14f,0.62f,0.02f,0.65f,0.68f,0.72f);
       R(-0.66f,-0.48f,-0.36f,-0.16f,0.95f,0.92f,0.82f); // 轮
       R(0.36f,-0.48f,0.66f,-0.16f,0.95f,0.92f,0.82f);
       R(-0.56f,-0.38f,-0.46f,-0.26f,0.35f,0.35f,0.38f); // 轮毂
       R(0.46f,-0.38f,0.56f,-0.26f,0.35f,0.35f,0.38f);
     }else if(idx==15){ // 书:封面+书脊+书名条+书签带(旧版像窗户)
       R(-0.58f,-0.72f,0.62f,0.72f,0.95f,0.92f,0.85f); // 书页边(右/下露白)
       R(-0.62f,-0.66f,0.54f,0.72f,0.52f,0.24f,0.20f); // 封面
       R(-0.62f,-0.66f,-0.44f,0.72f,0.36f,0.16f,0.13f); // 书脊
       R(-0.30f,0.38f,0.38f,0.52f,0.92f,0.82f,0.55f); // 书名条
       R(-0.30f,0.16f,0.20f,0.27f,0.85f,0.74f,0.48f);
       R(0.28f,-0.72f,0.42f,0.10f,0.80f,0.62f,0.25f); // 书签带
     }else if(idx==16){ // 帐篷
       for(int i=0;i<8;i++){float t=i/7.0f;
         R(-0.85f*(1-t),-0.65f+t*1.25f,0.85f*(1-t),-0.52f+t*1.25f,0.25f,0.50f,0.35f);}
       R(-0.18f,-0.65f,0.18f,-0.05f,0.10f,0.20f,0.14f);
     }else if(idx==17){ // 水瓶
       R(-0.28f,-0.75f,0.28f,0.35f,0.35f,0.65f,0.85f);
       R(-0.14f,0.35f,0.14f,0.62f,0.35f,0.65f,0.85f);
       R(-0.16f,0.62f,0.16f,0.80f,0.85f,0.35f,0.25f);
     }else{ // 床:床头板+枕头+被子折边+木腿(旧版白块+蓝条,腿看不见)
       R(-0.92f,-0.30f,-0.74f,0.62f,0.55f,0.38f,0.24f); // 床头板
       R(-0.92f,0.48f,-0.74f,0.62f,0.68f,0.48f,0.30f);
       R(-0.74f,-0.30f,0.92f,0.02f,0.93f,0.90f,0.85f); // 床垫
       R(-0.70f,0.02f,-0.28f,0.34f,1.0f,0.99f,0.96f); // 枕头
       R(-0.20f,-0.30f,0.92f,0.10f,0.35f,0.55f,0.75f); // 被子
       R(-0.20f,-0.02f,0.92f,0.10f,0.55f,0.72f,0.88f); // 被子折边
       R(-0.86f,-0.68f,-0.70f,-0.30f,0.55f,0.38f,0.24f); // 腿
       R(0.74f,-0.68f,0.90f,-0.30f,0.55f,0.38f,0.24f);
     }
   };
   auto box=[&](float x0,float y0,float x1,float y1,bool sel){
     rect(x0,y0,x1,y1,0.08f,0.11f,0.09f,0.88f);
     float b=0.006f;
     float r=sel?0.55f:0.75f,g=sel?0.95f:0.78f,bl=sel?0.55f:0.75f;
     rect(x0,y1-b,x1,y1,r,g,bl,0.95f);rect(x0,y0,x1,y0+b,r,g,bl,0.95f);
     rect(x0,y0,x0+b,y1,r,g,bl,0.95f);rect(x1-b,y0,x1,y1,r,g,bl,0.95f);
   };
   if(g_state==1&&!g_menu_open){ // 快捷栏方框+缩略图(ESC菜单打开时藏HUD,不压面板外)
     // 高亮跟实际手持走:槽位与手持一致时保留槽位(同物品多格不跳格);
     // 读档恢复工具/拖放换掉选中格时改找含手持物的格,不在栏内或空手则不高亮
     int hl=g_hotbar_sel;
     if(g_equip_item<0)hl=9;
     else if(hl<0||hl>=9||g_hotbar_items[hl]!=g_equip_item){
       hl=9; for(int i=0;i<9;i++)if(g_hotbar_items[i]==g_equip_item){hl=i;break;}
     }
     for(int i=0;i<9;i++){
       float x0=-0.585f+i*0.13f;
       box(x0,-0.985f,x0+0.12f,-0.825f,i==hl);
       item_icon(g_hotbar_items[i],x0+0.06f,-0.895f,0.038f);
     }
   }
   if(g_backpack_open&&!g_menu_open){ // 背包面板+整方框格子
     rect(-0.80f,-0.52f,0.80f,0.76f,0.05f,0.08f,0.06f,0.92f);
     rect(-0.80f,0.64f,0.80f,0.76f,0.16f,0.42f,0.30f,0.98f);
     for(int i=0;i<20;i++){
       float x0=-0.75f+(i%6)*0.25f,y1=0.58f-(i/6)*0.24f;
       box(x0,y1-0.22f,x0+0.23f,y1,i==g_drag_item);
       item_icon(i,x0+0.115f,y1-0.085f,0.055f);
     }
   }
   if(g_menu_open){ // ESC菜单:压暗世界+深色面板,文字不再裸压亮景(旧版无底板)
     rect(-1,-1,1,1,0.02f,0.04f,0.03f,0.45f);
     rect(-0.44f,-0.74f,0.44f,0.66f,0.05f,0.08f,0.06f,0.94f);
     rect(-0.44f,0.645f,0.44f,0.66f,0.85f,0.68f,0.35f,0.95f); // 金线
   }
   if(g_state==1&&!g_menu_open){ // 聊天底板:白字旧版裸压亮地面对比低,按实际行宽/行数收缩的半透明深板
     auto dl=chat_display_lines();
     if(!dl.empty()||g_chat_open){
       float line_h=1.3f*26.0f/g_h*2.0f*1.18f;
       float ch_line=1.3f*26.0f/g_h*2.0f,ch_in=1.5f*26.0f/g_h*2.0f;
       float maxw=0;
       for(auto&l:dl)maxw=std::max(maxw,text_width(l,1.3f));
       if(g_chat_open)maxw=std::max(maxw,text_width(chat_input_display(),1.5f));
       float x1=std::min(0.99f,-0.97f+maxw+0.025f);
       float y1=dl.empty()?-0.68f+0.018f:-0.54f+(float)(dl.size()-1)*line_h+0.018f;
       float y0=g_chat_open?-0.68f-ch_in-0.018f:-0.54f-ch_line-0.018f;
       rect(-0.992f,y0,x1,y1,0.03f,0.05f,0.04f,0.55f);
       rect(-0.992f,y0,-0.986f,y1,0.85f,0.68f,0.35f,0.65f); // 左侧金线,与菜单同语言
       if(g_chat_open&&!dl.empty()) // 输入框与历史行之间细分隔
         rect(-0.97f,-0.655f,x1-0.02f,-0.652f,1,1,1,0.18f);
     }
   }
   if(g_state==1&&!g_menu_open&&!g_backpack_open&&!g_interact_label.empty()){
     float w=text_width(g_interact_label,1.6f),ch=1.6f*26.0f/g_h*2.0f;
     rect(-w*0.5f-0.03f,-0.50f-ch-0.012f,w*0.5f+0.03f,-0.50f+0.012f,0.03f,0.05f,0.04f,0.45f);
   }
   if(g_toast_age<2.2f&&!g_toast.empty()&&!g_menu_open){
     float px=toast_px(),w=text_width(g_toast,px),ch=px*26.0f/g_h*2.0f;
     rect(-w*0.5f-0.035f,-0.635f-ch-0.014f,w*0.5f+0.035f,-0.635f+0.014f,0.03f,0.05f,0.04f,0.55f);
     rect(-w*0.5f-0.035f,-0.635f+0.010f,w*0.5f+0.035f,-0.635f+0.014f,0.85f,0.68f,0.35f,0.65f); // 顶金线,与菜单/聊天同语言
   }
   if(g_state==1&&!g_menu_open&&!g_chat_open&&!(g_toast_age<2.2f&&!g_toast.empty())&&g_equip_item>=0&&g_equip_item<20){
     // 手持名底板:旧版px1.5顶-0.765,字底-0.873压进快捷栏上沿(-0.825);改px1.3顶-0.72字底约-0.814留缝。
     // toast显示时藏手持名(toast底板下沿-0.757与手持名区重叠,且toast常就是物品名,不重复);
     // 聊天输入打开时也藏(输入框底板横贯左下,会压中心手持名)。
     float w=text_width(BP_CN[g_equip_item],1.3f),ch=1.3f*26.0f/g_h*2.0f;
     rect(-w*0.5f-0.025f,-0.72f-ch-0.008f,w*0.5f+0.025f,-0.72f+0.008f,0.03f,0.05f,0.04f,0.45f);
   }
   if(g_state==1&&!g_menu_open&&talk_label()[0]){ // 对讲指示底板,按文宽收缩,左金线与聊天同语言
     float w=text_width(talk_label(),1.5f),ch=1.5f*26.0f/g_h*2.0f;
     rect(-0.992f,0.90f-ch-0.012f,-0.97f+w+0.025f,0.912f,0.03f,0.05f,0.04f,0.55f);
     rect(-0.992f,0.90f-ch-0.012f,-0.986f,0.912f,0.85f,0.68f,0.35f,0.65f);
   }
   if(g_state==1&&!g_menu_open){ // 右上时钟底板:白字旧版裸压亮天空只靠阴影,对比低;按文宽收缩,右金线与对讲左金线对称
     float w=text_width(clock_label(),1.5f),ch=1.5f*26.0f/g_h*2.0f;
     rect(0.97f-w-0.025f,0.945f-ch-0.012f,0.992f,0.957f,0.03f,0.05f,0.04f,0.55f);
     rect(0.986f,0.945f-ch-0.012f,0.992f,0.957f,0.85f,0.68f,0.35f,0.65f);
   }
   if(g_photo_flash>=0)rect(-1,-1,1,1,1,1,1,0.85f*(1.0f-g_photo_flash/0.35f)); // 快门闪光,拍完下一帧起淡出
   if(g_sleep_t>=0)rect(-1,-1,1,1,0,0,0,sleep_alpha()); // 黑幕在rect层:底板/图标先画被它压暗
 }
 // ---- 聊天/HUD 文字（无框小字）----
 {
   struct TV{float x,y,u,v;};
   vector<TV> tv;
   auto draw_str=[&](const std::string& str,float x,float y,float px){text_quads(tv,str,x,y,px);};
   float line_h=1.3f*26.0f/g_h*2.0f*1.18f;
   if(!g_menu_open){auto dl=chat_display_lines();
     for(size_t i=0;i<dl.size();i++) // 上旧下新:最后一行贴输入框上方
       draw_str(dl[i],-0.97f,-0.54f+(float)(dl.size()-1-i)*line_h,1.3f);}
   if(g_chat_open&&!g_menu_open){
     draw_str(chat_input_display(),-0.97f,-0.68f,1.5f);
   }
   if(g_toast_age<2.2f&&!g_toast.empty()&&!g_menu_open)
     draw_str(g_toast,-text_width(g_toast,toast_px())*0.5f,-0.635f,toast_px());
   if(g_state==1&&!g_menu_open){ // 快捷栏数字(方框+缩略图在rect层)
     for(int i=0;i<9;i++){
       char buf[8];snprintf(buf,sizeof(buf),"%d",i+1);
       draw_str(buf,-0.578f+i*0.13f,-0.845f,1.0f);
     }
     if(g_equip_item>=0&&g_equip_item<20&&!g_chat_open&&!(g_toast_age<2.2f&&!g_toast.empty())){ // 手持物品中文名常显在快捷栏上方,不靠猜图标;取实际手持物而非快捷栏槽位;toast/聊天输入显示时藏(底板区重叠,见rect层注释)
       const char* nm=BP_CN[g_equip_item];
       draw_str(nm,-text_width(nm,1.3f)*0.5f,-0.72f,1.3f);
     }
   }
   if(g_menu_open){
     // 菜单内只有ESC/Q生效(update在菜单打开时提前return,B/1-9等按了没反应),
     // 故分两段写:上段菜单内按键,下段操作说明是回到游戏后的按键,不再混排误导。
     // 文案逐字核过MiSans字库(贴/肤/按住/存档等字不在594字内,避开不用)。
     draw_str("菜单",-text_width("菜单",3.0f)*0.5f,0.50f,3.0f);
     draw_str("ESC    继续游戏",-0.34f,0.36f,2.0f);
     draw_str("Q      保存退出",-0.34f,0.22f,2.0f);
     if(g_reset_arm)draw_str("U      再按一次真的重置存档？",-0.34f,0.08f,2.0f);
     else draw_str("U      重置存档",-0.34f,0.08f,2.0f);
     draw_str("操作说明",-text_width("操作说明",1.6f)*0.5f,-0.05f,1.6f);
     draw_str("1-9 快捷栏物品   0 空手",-0.34f,-0.16f,1.7f);
     draw_str("B 背包   V 检视   Q 出刀",-0.34f,-0.26f,1.7f);
     draw_str("E 互动收回上板   F 砍树",-0.34f,-0.36f,1.7f);
     draw_str("G 挖土   P 画画   C 坐下",-0.34f,-0.46f,1.7f);
     draw_str("X 躺下   T 聊天   Y 长对讲",-0.34f,-0.56f,1.7f);
     draw_str("N 刀皮  M 刀画  K 角色衣装",-0.34f,-0.66f,1.7f);
   }
   if(g_state==1&&!g_interact_label.empty()&&!g_menu_open&&!g_backpack_open)
     draw_str(g_interact_label,-text_width(g_interact_label,1.6f)*0.5f,-0.50f,1.6f);
   if(g_state==1&&!g_menu_open&&talk_label()[0])draw_str(talk_label(),-0.97f,0.90f,1.5f);
   if(g_backpack_open&&!g_menu_open){
     draw_str("背包",-0.75f,0.745f,1.9f);
     draw_str("点物品,再点快捷栏格子放进去",-0.45f,0.735f,1.2f);
     for(int i=0;i<20;i++){
       float ix=-0.75f+(i%6)*0.25f,iy=0.58f-(i/6)*0.24f;
       float w=text_width(BP_CN[i],1.15f);
       draw_str(BP_CN[i],ix+0.115f-w*0.5f,iy-0.155f,1.15f);
     }
     { char ib[128];
      snprintf(ib,sizeof(ib),"苹果 x%d   牛排 x%d   藤条 x%d",g_inv[0],g_inv[1],g_inv[2]);
      draw_str(ib,-0.75f,-0.405f,1.2f);
      snprintf(ib,sizeof(ib),"铁 x%d   南瓜 x%d   胡萝卜 x%d   鱼 x%d",g_inv[3],g_inv[4],g_inv[5],g_inv[6]);
      draw_str(ib,-0.75f,-0.485f,1.2f); }
     if(g_drag_item>=0)
       draw_str(BP_CN[g_drag_item],g_drag_mx+0.02f,g_drag_my,1.6f);
   }
   if(g_state==1&&!g_menu_open) // 右上：第几天 + 时分,底板在rect层;右对齐,天数变长不被右缘裁掉
     draw_str(clock_label(),0.97f-text_width(clock_label(),1.5f),0.945f,1.5f);
   float hud_a=(1.0f-sleep_alpha())*(g_photo_pending?0.0f:1.0f); // 拍照帧文字不进照片;文字层在黑幕之后画:旧版睡觉全黑时时钟/toast/标签/快捷栏数字仍白字浮在黑屏上,现随黑幕同步淡出
   if(!tv.empty()&&hud_a>0.01f){
     glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);
     glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
     glUseProgram(g_prog_text);
     glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g_font_tex);
     uni_1i(g_prog_text,"atlas",0);
     int loc=glGetUniformLocation(g_prog_text,"col");
     if(loc>=0)glUniform4f(loc,0.97f,0.97f,0.95f,0.92f);
     glBindVertexArray(g_text_vao);
     glBindBuffer(GL_ARRAY_BUFFER,g_text_vbo);
     glBufferData(GL_ARRAY_BUFFER,tv.size()*sizeof(TV),tv.data(),GL_DYNAMIC_DRAW);
     glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(TV),(void*)0);
     glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(TV),(void*)8);
     glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
     // 阴影字先画一遍偏移(此前无偏移,黑字被白字同位盖死,亮天空下时钟不可读)
     int loff=glGetUniformLocation(g_prog_text,"off");
     if(loff>=0)glUniform2f(loff,3.6f/g_w,-3.6f/g_h); // 右下约1.8px
     if(loc>=0)glUniform4f(loc,0,0,0,0.68f*hud_a);
     glDrawArrays(GL_TRIANGLES,0,(GLsizei)tv.size());
     if(loff>=0)glUniform2f(loff,0,0);
     if(loc>=0)glUniform4f(loc,0.97f,0.97f,0.95f,0.95f*hud_a);
     glDrawArrays(GL_TRIANGLES,0,(GLsizei)tv.size());
     glEnable(GL_DEPTH_TEST);
   }
 }
 if(g_touch_mode&&!g_photo_pending&&sleep_alpha()<0.99f){ // 触屏摇杆/按钮同理随黑幕淡出,不浮在黑屏上;拍照帧不进照片
   glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
   glUseProgram(g_prog_ui);
   uni_1f(g_prog_ui,"aspect",(float)g_w/g_h);
   uni_1f(g_prog_ui,"fade",1.0f-sleep_alpha());
   glBindVertexArray(g_part_vao);
   glDrawArrays(GL_TRIANGLES,0,3);
   glEnable(GL_DEPTH_TEST);
 }
 glDisable(GL_BLEND);
 // 放大到屏幕（锐化+暗角）
 glBindFramebuffer(GL_FRAMEBUFFER,0);
 glViewport(0,0,g_w,g_h);
 glDisable(GL_DEPTH_TEST);
 glUseProgram(g_prog_blit);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g_scene_tex);
 uni_1i(g_prog_blit,"scene",0); uni_1f(g_prog_blit,"bloom_k",g_bloom_k); uni_1f(g_prog_blit,"sharp_k",g_sharp_k);
 int loc=glGetUniformLocation(g_prog_blit,"texel");
 if(loc>=0)glUniform2f(loc,1.0f/g_scene_w,1.0f/g_scene_h);
 glBindVertexArray(g_part_vao);
 glDrawArrays(GL_TRIANGLES,0,3);
 glEnable(GL_DEPTH_TEST);
 camera_capture_frame(); // 拍照:blit到默认帧缓冲后读回落盘(拍照帧已藏HUD/viewmodel)
}
