#pragma once
// Shuttleforge-cut 联机：UDP 陪伴式散步同步（2-3人），原生 C++
// 协议：HELLO/WELCOME/STATE/LEAVE，20Hz 状态广播，服务端权威转发
struct NetPlayer { bool active=false; float x=0,y=0,z=0,yaw=0,pitch=0; int id=-1; float last_seen=0; };
bool net_host(int port);                    // 开房（自己是玩家0）
bool net_server(int port);                  // 官方房间阉割版服务器
bool net_join(const char* ip,int port);     // 加入
void net_update(float dt,float x,float y,float z,float yaw,float pitch);
const NetPlayer* net_players(int& count);   // 远端玩家列表
int net_my_id();
bool net_active();
void net_shutdown();
void net_send_chat(const char* text);          // 发聊天（主机广播/客户端上行）
bool net_poll_chat(char* out,int cap,int* from_id); // 取一条收到的聊天
void net_send_voice(const unsigned char* data,int len); // 对讲帧(ADPCM)
bool net_poll_voice(unsigned char* out,int* len,int* from_id);
