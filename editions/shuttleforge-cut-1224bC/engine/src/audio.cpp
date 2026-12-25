#include "audio.h"
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <algorithm>
static int SR=48000;
struct Sample{std::vector<float> data;int channels=1;};
static std::vector<Sample> g_samples;
struct SPlay{int id;size_t pos=0;float gain=1,pan=0;bool loop=false;};
static std::vector<SPlay> g_splays;

static unsigned g_rng=22222;
static float rnd(){g_rng^=g_rng<<13;g_rng^=g_rng>>17;g_rng^=g_rng<<5;
  return (g_rng>>8)/16777216.0f;}
static float noise(){return rnd()*2-1;}
struct Voice{
  int type=0; //0 footstep 1 chop 2 splash
  float t=0,dur=0.3f,amp=0.5f;
  float lp=0,bp=0,bp2=0,phase=0,freq=100;
  int surface=0; float seed=0;
};
static std::vector<Voice> g_voices;
static float g_sizzle=0;
static float g_wind=0.3f,g_water=0.0f,g_fire=0.0f,g_birds=0.0f;
static float amb_lp=0,amb_lp2=0,amb_bp=0,fire_lp=0,water_lp=0,water_bp=0;
static float g_t=0; static float bird_t=2.0f,bird_phase=0,bird_freq=2400,bird_dur=0;
void audio_init(int sample_rate){SR=sample_rate;}
void audio_set_sizzle(float l){g_sizzle=l;}
void audio_set_ambient(float wind,float water,float fire,float birds){
  g_wind=wind;g_water=water;g_fire=fire;g_birds=birds;}
static void add_voice(int type,int surface,float amp,float dur){
  Voice v;v.type=type;v.surface=surface;v.amp=amp;v.dur=dur;v.seed=rnd()*100;
  v.freq=70+rnd()*40;g_voices.push_back(v);
}
void audio_footstep(int surface,float intensity){
  float dur=0.28f;
  if(surface==SURF_GRASS||surface==SURF_LEAF)dur=0.38f;
  if(surface==SURF_SNOW)dur=0.34f;
  if(surface==SURF_WOOD)dur=0.22f;
  add_voice(0,surface,0.25f+0.55f*intensity,dur);
}
void audio_chop(){add_voice(1,0,0.9f,0.35f);}
void audio_splash(float i){add_voice(2,0,0.3f+0.6f*i,0.6f);}
static float voice_sample(Voice& v){
  float dt=1.0f/SR; v.t+=dt;
  float x=v.t/v.dur; if(x>=1.0f)return 0;
  float env=expf(-x*4.5f)*(1.0f-expf(-v.t*300.0f));
  float n=noise();
  float out=0;
  if(v.type==1){ // chop: 木质闷响+纤维撕裂
    v.lp+=(n-v.lp)*0.25f;
    v.phase+=v.freq*dt;
    float thump=sinf(v.phase*6.28318f)*expf(-v.t*55.0f);
    float crack=(v.t<0.03f)?noise()*expf(-v.t*160.0f):0;
    out=(thump*0.9f+v.lp*0.5f*env+crack*0.6f)*v.amp;
  }else if(v.type==2){ // splash
    v.bp+=(n-v.bp)*0.08f; float hp=n-v.bp;
    float bubble=sinf((400+900*expf(-v.t*6))*v.t*6.28318f)*expf(-v.t*9)*0.15f;
    out=(hp*0.7f*env+bubble)*v.amp;
  }else switch(v.surface){
    case SURF_GRASS:{ // 草叶摩擦：多层细碎沙沙+柔软压草
      v.bp+=(n-v.bp)*0.12f; float hp=n-v.bp;
      float rustle=hp*(0.6f+0.4f*sinf(v.t*90+v.seed));
      float micro=(rnd()<0.02f)?noise()*0.5f*env:0;
      v.lp+=(n-v.lp)*0.03f;
      out=(rustle*0.55f+micro+v.lp*0.35f)*env*v.amp;
      break;}
    case SURF_LEAF:{ // 落叶：干脆碎裂
      v.bp+=(n-v.bp)*0.2f; float hp=n-v.bp;
      float crinkle=hp*((rnd()<0.3f)?1.0f:0.25f);
      out=crinkle*0.8f*env*v.amp;
      break;}
    case SURF_DIRT:{ // 土：低沉闷响+颗粒
      v.lp+=(n-v.lp)*0.10f;
      v.phase+=v.freq*dt;
      float thump=sinf(v.phase*6.28318f)*expf(-v.t*48.0f);
      out=(thump*0.7f+v.lp*0.9f*env)*v.amp;
      break;}
    case SURF_SAND:{ // 沙：细 hiss 滑动
      v.bp+=(n-v.bp)*0.05f; float hp=n-v.bp;
      float slide=hp*(0.5f+0.5f*sinf(3.14159f*std::min(1.0f,x*1.4f)));
      out=slide*0.65f*env*v.amp;
      break;}
    case SURF_SNOW:{ // 雪：咯吱压缩
      v.bp+=(n-v.bp)*0.16f; float hp=n-v.bp;
      float crunch=hp*(0.4f+0.6f*powf(fabsf(sinf(v.t*46+v.seed)),2.0f));
      v.lp+=(n-v.lp)*0.05f;
      out=(crunch*0.7f+v.lp*0.4f)*env*v.amp;
      break;}
    case SURF_WOOD:{ // 木板：共振敲击
      v.phase+=(150+v.seed)*dt;
      float knock=sinf(v.phase*6.28318f)*expf(-v.t*38.0f)
                 +0.5f*sinf(v.phase*2.76f*6.28318f)*expf(-v.t*60.0f);
      v.lp+=(n-v.lp)*0.2f;
      out=(knock*0.8f+v.lp*0.25f*env)*v.amp;
      break;}
    default:{ // 沥青：硬底鞋声
      v.bp+=(n-v.bp)*0.3f; float hp=n-v.bp;
      v.phase+=v.freq*1.4f*dt;
      float tap=sinf(v.phase*6.28318f)*expf(-v.t*70.0f);
      out=(hp*0.45f*env+tap*0.55f)*v.amp;
      break;}
  }
  return out;
}
static float g_voice_ring[48000];static int g_voice_w=0,g_voice_r=0;
static float g_voice_gain=0.9f,g_voice_resid=0;
void audio_voice_push(const float* mono16k,int n,float gain){
  g_voice_gain=gain;
  for(int i=0;i<n;i++)for(int k=0;k<3;k++){ // 16k->48k 线性插值
    float a=mono16k[i],b=(i+1<n)?mono16k[i+1]:a;
    float v=a+(b-a)*k/3.0f;
    int nxt=(g_voice_w+1)%48000;
    if(nxt==g_voice_r)g_voice_r=(g_voice_r+1)%48000;
    g_voice_ring[g_voice_w]=v;g_voice_w=nxt;
  }
}
void audio_mix(float* out,int frames){
  float dt=1.0f/SR;
  for(int i=0;i<frames;i++){
    g_t+=dt;
    float s=0;
    for(auto&v:g_voices)s+=voice_sample(v);
    // 环境层
    float n=noise();
    amb_lp+=(n-amb_lp)*0.012f; amb_lp2+=(amb_lp-amb_lp2)*0.02f;
    float gust=0.55f+0.45f*sinf(g_t*0.23f)*sinf(g_t*0.071f+1.7f);
    float wind=amb_lp2*2.4f*gust*g_wind;
    // 树叶风声（高频沙沙随阵风）
    amb_bp+=(n-amb_bp)*0.25f;
    float leaves=(n-amb_bp)*0.10f*gust*gust*g_wind;
    // 水声：宽带流动+气泡感
    water_lp+=(n-water_lp)*0.06f; water_bp+=(water_lp-water_bp)*0.1f;
    float water=(water_lp-water_bp)*3.2f*g_water*(0.8f+0.2f*sinf(g_t*1.3f));
    // 火声：低频烘烘+随机噼啪
    fire_lp+=(n-fire_lp)*0.04f;
    float crackle=(rnd()<0.0016f)?noise()*0.7f:0;
    float fire=(fire_lp*1.1f+crackle)*g_fire;
    // 鸟鸣：随机短啭
    float bird=0;
    bird_t-=dt;
    if(bird_t<0){bird_t=1.5f+rnd()*5.0f;bird_dur=0.12f+rnd()*0.25f;
      bird_freq=2100+rnd()*1800;bird_phase=0;}
    if(bird_dur>0){bird_dur-=dt;bird_phase+=dt;
      float f=bird_freq*(1.0f+0.25f*sinf(bird_phase*40));
      bird=sinf(bird_phase*f*6.28318f)*expf(-bird_phase*7)*0.10f*g_birds;}
    // 煎肉滋滋：高频油爆+随机爆点
    float sizzle=0;
    if(g_sizzle>0.01f){
      float hp=n-amb_bp;
      float pops=(rnd()<0.02f)?noise()*0.8f:0;
      sizzle=(hp*0.35f+pops)*g_sizzle*(0.75f+0.25f*sinf(g_t*23.0f));
    }
    s+=wind+leaves+water+fire+bird+sizzle;
    float sl=s,sr=s*0.97f;
    for(auto&p:g_splays){
      const Sample& smp=g_samples[p.id];
      size_t total=smp.data.size()/smp.channels;
      if(total==0)continue;
      if(p.pos>=total){if(p.loop)p.pos=0;else continue;}
      float l,r;
      if(smp.channels==2){l=smp.data[p.pos*2];r=smp.data[p.pos*2+1];}
      else{l=r=smp.data[p.pos];}
      float gl=p.gain*(p.pan>0?1-p.pan:1.0f);
      float gr=p.gain*(p.pan<0?1+p.pan:1.0f);
      sl+=l*gl;sr+=r*gr;
      p.pos++;
    }
    if(g_voice_r!=g_voice_w){float v=g_voice_ring[g_voice_r]*g_voice_gain;
      g_voice_r=(g_voice_r+1)%48000;sl+=v;sr+=v;}
    out[i*2]=std::max(-0.98f,std::min(0.98f,sl));
    out[i*2+1]=std::max(-0.98f,std::min(0.98f,sr));
  }
  g_voices.erase(std::remove_if(g_voices.begin(),g_voices.end(),
    [](const Voice&v){return v.t>=v.dur;}),g_voices.end());
  g_splays.erase(std::remove_if(g_splays.begin(),g_splays.end(),
    [](const SPlay&p){return !p.loop&&p.pos>=g_samples[p.id].data.size()/(size_t)g_samples[p.id].channels;}),
    g_splays.end());
}

// ---- WAV 采样 ----
#include <cstdio>
int audio_load_wav(const char* path){
  FILE* f=fopen(path,"rb");if(!f)return -1;
  fseek(f,0,SEEK_END);long sz=ftell(f);fseek(f,0,SEEK_SET);
  std::vector<unsigned char> buf(sz);
  if(fread(buf.data(),1,sz,f)!=(size_t)sz){fclose(f);return -1;}
  fclose(f);
  if(sz<44||memcmp(buf.data(),"RIFF",4)||memcmp(buf.data()+8,"WAVE",4))return -1;
  int fmt=1,ch=1,rate=48000,bits=16;
  const unsigned char* data=nullptr;size_t dlen=0;
  for(size_t o=12;o+8<=(size_t)sz;){
    unsigned csz=*(unsigned*)(buf.data()+o+4);
    if(!memcmp(buf.data()+o,"fmt ",4)){
      fmt=*(unsigned short*)(buf.data()+o+8);
      ch=*(unsigned short*)(buf.data()+o+10);
      rate=*(unsigned*)(buf.data()+o+12);
      bits=*(unsigned short*)(buf.data()+o+22);
    }else if(!memcmp(buf.data()+o,"data",4)){
      data=buf.data()+o+8;dlen=std::min<size_t>(csz,sz-(o+8));
    }
    o+=8+csz+(csz&1);
  }
  if(!data||ch<1||ch>2)return -1;
  int bytes=bits/8;if(bytes<1)return -1;
  size_t frames=dlen/(bytes*ch);
  Sample s;s.channels=ch;
  size_t out_frames=(size_t)((double)frames*SR/rate);
  s.data.resize(out_frames*ch);
  for(size_t i=0;i<out_frames;i++){
    double src=(double)i*rate/SR;
    size_t i0=(size_t)src,i1=std::min(frames-1,i0+1);
    float fr=(float)(src-i0);
    for(int c=0;c<ch;c++){
      auto rd=[&](size_t fr_i)->float{
        const unsigned char* p=data+(fr_i*ch+c)*bytes;
        if(fmt==3&&bits==32)return *(float*)p;
        if(bits==16)return *(short*)p/32768.0f;
        if(bits==24){int v=p[0]|(p[1]<<8)|(p[2]<<16);if(v&0x800000)v-=0x1000000;return v/8388608.0f;}
        if(bits==8)return (p[0]-128)/128.0f;
        if(bits==32)return *(int*)p/2147483648.0f;
        return 0;};
      s.data[i*ch+c]=rd(i0)*(1-fr)+rd(i1)*fr;
    }
  }
  g_samples.push_back(std::move(s));
  printf("[audio] sample %zu %s ch=%d %.2fs\n",g_samples.size()-1,path,ch,
         out_frames/(double)SR);fflush(stdout);
  return (int)g_samples.size()-1;
}
void audio_play_sample(int id,float gain,float pan){
  if(id<0||id>=(int)g_samples.size())return;
  g_splays.push_back({id,0,gain,pan,false});
}
void audio_set_loop(int id,float gain){
  if(id<0||id>=(int)g_samples.size())return;
  for(auto&p:g_splays)if(p.loop&&p.id==id){p.gain=gain;return;}
  if(gain>0.001f)g_splays.push_back({id,(size_t)(rnd()*100000),gain,0,true});
}
