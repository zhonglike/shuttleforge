#pragma once
// 自然音频引擎：程序合成（无录音文件），踩草/土/沙/雪/木/路面 + 风/水/火环境层
enum Surface { SURF_GRASS=0, SURF_DIRT, SURF_SAND, SURF_SNOW, SURF_WOOD, SURF_ASPHALT, SURF_LEAF };
void audio_init(int sample_rate=48000);
void audio_footstep(int surface,float intensity);   // intensity 0..1 (走/跑)
void audio_chop();                                   // 斧子砍木
void audio_splash(float intensity);                  // 踩水/落水
void audio_set_sizzle(float level);
void audio_set_ambient(float wind,float water,float fire,float birds);
void audio_mix(float* out,int frames);               // 立体声交错输出
// 真录音采样（Fab 音频资产）：WAV 加载/播放/环境循环
int audio_load_wav(const char* path);          // 返回采样id，失败-1
void audio_play_sample(int id,float gain,float pan=0.0f);
void audio_set_loop(int id,float gain);        // 环境循环层（水/火/风/鸟），gain=0停
void audio_voice_push(const float* mono16k,int n,float gain); // 对讲语音播放(16k单声道)
