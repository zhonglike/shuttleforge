// Shuttleforge-cut-1224bC - 《Shuttleforge Cut / Shuttleforge Cut》阉割阉割版
// 超级阉割版：只做这个游戏。原生 C++17 + OpenGL 3.3。
#pragma once
struct Input {
    bool fwd=false, back=false, left=false, right=false, run=false, jump=false;
    bool crouch=false; // CTRL蹲
    float mouse_dx=0, mouse_dy=0;
    // 触屏：左摇杆 (-1..1)、右半屏滑动转向、按钮
    bool touch_active=false;
    float joy_x=0, joy_y=0;
    float look_dx=0, look_dy=0;
    bool btn_jump=false, btn_act=false;
    bool act=false; // F 互动/砍
    bool dig=false; // G 挖土
    bool sit=false; // C 坐下/起来
    bool interact=false; // E 互动（做饭等）
    bool paint=false; // 按住 P/鼠标在画架前落笔
    int paint_color=-1; // 0..7 选色，-1 不变
    bool lie=false;     // X 躺下/起来（哪儿都能躺）
    bool knife=false;   // Q 掏刀/收刀
    bool inspect=false; // V 检视刀
    bool swing=false; bool swing_heavy=false; // 右键重击   // 左键挥砍
    bool click=false;   // 左键点击(启动页进入)
    float mx=0,my=0;    // 鼠标NDC坐标(背包拖拽)
    bool mouse_down=false;
    bool chat_key=false;// T 开关聊天
    bool cycle_knife=false; // Z 换刀
    bool backpack=false;    // B 背包
    int hotbar=-1; bool skin=false; bool sticker=false; bool character=false; bool update_key=false; // K角色皮(DLC单独包接口) // M贴纸 U更新 // U下载更新(启动页) // N 换刀皮(DLC涂装)         // 1-9 快捷栏选刀
    bool talk=false;        // Y 按住对讲
    bool enter=false,backspace=false,esc=false;
    char typed[16]={};int typed_len=0; // 本帧输入字符(聊天用)
};
bool engine_init();
void engine_resize(int w, int h);
void engine_update(float dt, const Input& in);
void engine_render(float time_s);
void engine_set_camera(float x,float y,float z,float yaw_deg,float pitch_deg);
float engine_fps();
void engine_set_season(float s); // 0春 1夏 2秋 3冬，可小数过渡
void engine_set_touch_mode(bool on); // 触屏控件显隐（键盘输入自动关、触摸自动开）
bool engine_touch_mode();
float engine_render_scale(); // 动态分辨率当前比例 0.5..1
void engine_set_time_of_day(float h);
void engine_set_cook(int stage,float cook);
void engine_paint_demo();
bool engine_chat_open();
bool engine_quit_requested();
void engine_set_update_info(const char* info,const char* announce);
void engine_enter_game();
void engine_start_update_check();
void engine_debug_info(char* buf,int cap);
void engine_debug_knife(int mode); // 截图验证:1持刀 2检视中段 3挥砍中段
void engine_debug_chat();          // 截图验证聊天框
void engine_voice_input(const short* pcm16k,int n); // 麦克风16k单声道
void engine_debug_backpack();
void engine_debug_menu(); // 截图验证ESC菜单
void engine_debug_knife_idx(int idx);
void engine_debug_equip(float t); // 截图切刀动画帧(秒)
void engine_debug_sheathe(float t); // 截图收刀帧(秒)
void engine_debug_post(float bloom,float sharp); // 后期对照开关
void engine_debug_knife_out(bool on); // 截图空手/收刀落定帧
void engine_debug_splash(); // 回全屏菜单(连拍后)
void engine_debug_tool_idx(int idx); // 截图工具手持
void engine_debug_swing(float t); // 截图挥砍帧(秒)
void engine_debug_swing_heavy(float t);
void engine_debug_inspect(float t); // 截图检视帧(秒)
void engine_debug_hand(int n); // 截图对比手模型 0rig 1握拳 2握持
void engine_debug_sway(float x,float y); // 截图转头sway帧(刀具滞后偏移)
void engine_debug_bob(float phase,float env); // 截图行走起伏相位/包络
void engine_debug_splash_ready();
void engine_debug_character_select();
void engine_debug_loading(); // 截图验证加载页
void engine_debug_big_update(); // 截图验证大版本同意页
void engine_debug_updating(); // 截图验证小补丁强制更新中
void engine_debug_skin(int i);
void engine_debug_sticker(int i);
void engine_debug_rain(float r); // 强制雨量0..1(截图/自测)
void engine_debug_reload_save();
void engine_debug_place_demo(); // 截图:10件可放置物排开
void engine_debug_skate_demo(); // 截图:滑板骑行中
void engine_debug_announce_wrap(char* buf,int cap);
void engine_debug_chat_long(); // 截图/自测:长聊天行+长输入
void engine_debug_toast(const char* s); // 截图/自测:指定toast文案
void engine_debug_toast_layout(char* buf,int cap); // 自测:toast字号/宽度
void engine_debug_label(const char* s); // 截图/自测:指定互动标签(--shot不跑update算不出标签)
void engine_debug_talk(int mode); // 截图/自测:1=对讲中 2=有人在说 0=清
void engine_debug_talk_label(char* buf,int cap); // 自测:当前对讲指示文案
void engine_debug_sleep(float t); // 截图/自测:定格睡觉某时刻(黑屏淡入/全黑/淡出)
float engine_debug_sleep_alpha(); // 自测:当前黑屏不透明度
void engine_debug_rabbit_place(float x,float z); // 自测:把兔子放到指定处
void engine_debug_rabbit_pos(float* x,float* z); // 自测:读兔子当前坐标
float engine_debug_rabbit_dist(); // 自测:玩家-兔子间距
void engine_debug_fishing(int mode); // 截图/自测:1浮漂落水等鱼 2咬钩窗口 0清
int engine_debug_fish_state(); // 自测:0未抛 1飞行 2等鱼 3咬钩
int engine_debug_fish_inv(); // 自测:背包鱼数量
int engine_debug_photo_count(); // 自测:已拍照片数
void engine_debug_photo_path(char* buf,int cap); // 自测:最近一张照片路径
void engine_debug_chat_wrap(char* buf,int cap); // 自测:聊天折行结果
int engine_debug_font_cp(unsigned cp); // 自测:缺字回退后实际画的码点 // 自测:公告折行,行间 / 分隔 // 自测:清内存态后读档
bool engine_net_host(int port);
bool engine_net_join(const char* ip,int port); // 0..24
float engine_time_of_day();
