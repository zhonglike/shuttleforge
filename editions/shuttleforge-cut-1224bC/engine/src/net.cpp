#include "net.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <chrono>
// TCP 陪伴联机：官方房间(阉割版服务器) / 手填IP开房 / 加入。2-8人，20Hz。
static int g_listen=-1,g_conn=-1; static bool g_is_host=false,g_dedicated=false;
static int g_my_id=-1; static float g_send_t=0; static double g_now=0;
struct Peer{int fd=-1;NetPlayer p;unsigned char buf[1024];int buflen=0;};
static Peer g_peers[8]; static NetPlayer g_remote[8];
static unsigned char g_cbuf[1024]; static int g_cbuflen=0;
static double now_s(){return std::chrono::duration<double>(
  std::chrono::steady_clock::now().time_since_epoch()).count();}
struct Pkt{char magic[4];int type;int id;float x,y,z,yaw,pitch;char text[192];};
enum{PK_HELLO=1,PK_WELCOME=2,PK_STATE=3,PK_LEAVE=4,PK_CHAT=5,PK_VOICE=6};
static void set_nb(int fd){int f=fcntl(fd,F_GETFL,0);fcntl(fd,F_SETFL,f|O_NONBLOCK);
  int one=1;setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,&one,sizeof(one));}
static unsigned char g_voiceq[32][160];static int g_voiceq_id[32];
static int g_voiceq_head=0,g_voiceq_tail=0;
static void voice_push(int id,const unsigned char* d,int len){
  int nxt=(g_voiceq_tail+1)%32;if(nxt==g_voiceq_head)return;
  memcpy(g_voiceq[g_voiceq_tail],d,len<160?len:160);
  g_voiceq_id[g_voiceq_tail]=id;g_voiceq_tail=nxt;
}
bool net_poll_voice(unsigned char* out,int* len,int* from_id){
  if(g_voiceq_head==g_voiceq_tail)return false;
  memcpy(out,g_voiceq[g_voiceq_head],160);*len=160;
  if(from_id)*from_id=g_voiceq_id[g_voiceq_head];
  g_voiceq_head=(g_voiceq_head+1)%32;return true;
}
static char g_chatq[16][128];static int g_chatq_id[16];static int g_chatq_head=0,g_chatq_tail=0;
static void chat_push(int id,const char* text){
  int nxt=(g_chatq_tail+1)%16;if(nxt==g_chatq_head)return;
  snprintf(g_chatq[g_chatq_tail],128,"%s",text);g_chatq_id[g_chatq_tail]=id;
  g_chatq_tail=nxt;
}
bool net_poll_chat(char* out,int cap,int* from_id){
  if(g_chatq_head==g_chatq_tail)return false;
  snprintf(out,cap,"%s",g_chatq[g_chatq_head]);
  if(from_id)*from_id=g_chatq_id[g_chatq_head];
  g_chatq_head=(g_chatq_head+1)%16;return true;
}
static void send_pkt_fd(int fd,int type,int id,float x,float y,float z,float yaw,float pitch,
                        const char* text=nullptr){
  if(fd<0)return;
  Pkt p{};memcpy(p.magic,"CFNL",4);p.type=type;p.id=id;p.x=x;p.y=y;p.z=z;p.yaw=yaw;p.pitch=pitch;
  if(text)snprintf(p.text,sizeof(p.text),"%s",text);
  const char* d=(const char*)&p;int left=sizeof(p);
  while(left>0){ssize_t n=send(fd,d,left,0);if(n<=0)break;d+=n;left-=n;}
}
static bool listen_on(int port){
  g_listen=socket(AF_INET,SOCK_STREAM,0);if(g_listen<0)return false;
  int one=1;setsockopt(g_listen,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
  sockaddr_in a{};memset(&a,0,sizeof(a));a.sin_family=AF_INET;
  a.sin_addr.s_addr=INADDR_ANY;a.sin_port=htons(port);
  if(bind(g_listen,(sockaddr*)&a,sizeof(a))<0){perror("net bind");return false;}
  if(listen(g_listen,8)<0)return false;
  set_nb(g_listen);return true;
}
bool net_host(int port){ // 开房（自己也是玩家0）
  if(!listen_on(port))return false;
  g_is_host=true;g_dedicated=false;g_my_id=0;
  printf("[net] room hosted on TCP %d\n",port);fflush(stdout);return true;
}
bool net_server(int port){ // 官方房间阉割版服务器（无本地玩家）
  if(!listen_on(port))return false;
  g_is_host=true;g_dedicated=true;g_my_id=-2;
  printf("[net] official room server on TCP %d\n",port);fflush(stdout);return true;
}
bool net_join(const char* ip,int port){
  g_conn=socket(AF_INET,SOCK_STREAM,0);if(g_conn<0)return false;
  sockaddr_in a{};memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_port=htons(port);
  inet_pton(AF_INET,ip,&a.sin_addr);
  if(connect(g_conn,(sockaddr*)&a,sizeof(a))<0){perror("net connect");close(g_conn);g_conn=-1;return false;}
  set_nb(g_conn);g_is_host=false;
  send_pkt_fd(g_conn,PK_HELLO,-1,0,0,0,0,0);
  printf("[net] connected to %s:%d\n",ip,port);fflush(stdout);return true;
}
bool net_active(){return g_listen>=0||g_conn>=0;}
int net_my_id(){return g_my_id;}
const NetPlayer* net_players(int& count){count=8;return g_remote;}
void net_shutdown(){
  if(g_conn>=0){send_pkt_fd(g_conn,PK_LEAVE,g_my_id,0,0,0,0,0);close(g_conn);g_conn=-1;}
  for(auto&pr:g_peers)if(pr.fd>=0)close(pr.fd);
  if(g_listen>=0)close(g_listen);g_listen=-1;
}
static void handle_pkt(const Pkt& p,int from_slot){
  if(g_is_host){
    if(p.type==PK_STATE&&from_slot>=0){
      auto&pl=g_peers[from_slot].p;
      pl.active=true;pl.id=from_slot;pl.x=p.x;pl.y=p.y;pl.z=p.z;
      pl.yaw=p.yaw;pl.pitch=p.pitch;pl.last_seen=(float)g_now;
      g_remote[from_slot]=pl;
      for(int i=0;i<8;i++)if(i!=from_slot&&g_peers[i].fd>=0)
        send_pkt_fd(g_peers[i].fd,PK_STATE,from_slot,p.x,p.y,p.z,p.yaw,p.pitch);
    }else if(p.type==PK_LEAVE&&from_slot>=0){
      g_remote[from_slot].active=false;
    }else if(p.type==PK_VOICE&&from_slot>=0){
      voice_push(from_slot,(const unsigned char*)p.text,160);
      for(int i=0;i<8;i++)if(i!=from_slot&&g_peers[i].fd>=0)
        send_pkt_fd(g_peers[i].fd,PK_VOICE,from_slot,0,0,0,0,0,p.text);
    }else if(p.type==PK_CHAT&&from_slot>=0){
      chat_push(from_slot,p.text);
      for(int i=0;i<8;i++)if(i!=from_slot&&g_peers[i].fd>=0)
        send_pkt_fd(g_peers[i].fd,PK_CHAT,from_slot,0,0,0,0,0,p.text);
    }
  }else{
    if(p.type==PK_WELCOME){g_my_id=p.id;
      printf("[net] joined room as player %d\n",p.id);fflush(stdout);}
    else if(p.type==PK_CHAT){chat_push(p.id,p.text);}
    else if(p.type==PK_VOICE){voice_push(p.id,(const unsigned char*)p.text,160);}
    else if(p.type==PK_STATE&&p.id!=g_my_id&&p.id>=0&&p.id<8){
      auto&pl=g_remote[p.id];
      pl.active=true;pl.id=p.id;pl.x=p.x;pl.y=p.y;pl.z=p.z;
      pl.yaw=p.yaw;pl.pitch=p.pitch;pl.last_seen=(float)g_now;
    }
  }
}
static void drain(int fd,unsigned char* buf,int& buflen,int slot){
  for(;;){
    ssize_t n=recv(fd,buf+buflen,sizeof(Pkt)*4-buflen,0);
    if(n==0){ // closed
      if(g_is_host&&slot>=0){close(g_peers[slot].fd);g_peers[slot].fd=-1;
        g_remote[slot].active=false;
        printf("[net] player %d left\n",slot);fflush(stdout);}
      else if(!g_is_host){close(g_conn);g_conn=-1;}
      return;
    }
    if(n<0)return;
    buflen+=n;
    while(buflen>=(int)sizeof(Pkt)){
      Pkt p;memcpy(&p,buf,sizeof(p));
      if(memcmp(p.magic,"CFNL",4)){buflen=0;return;}
      handle_pkt(p,slot);
      memmove(buf,buf+sizeof(Pkt),buflen-sizeof(Pkt));
      buflen-=sizeof(Pkt);
    }
  }
}
void net_update(float dt,float x,float y,float z,float yaw,float pitch){
  if(!net_active())return;
  g_now=now_s();
  if(g_is_host){
    for(;;){int fd=accept(g_listen,nullptr,nullptr);if(fd<0)break;
      int slot=-1;int start=g_dedicated?0:1;
      for(int i=start;i<8;i++)if(g_peers[i].fd<0){slot=i;break;}
      if(slot<0){close(fd);continue;}
      set_nb(fd);g_peers[slot].fd=fd;g_peers[slot].buflen=0;
      g_peers[slot].p=NetPlayer{};g_peers[slot].p.id=slot;
      send_pkt_fd(fd,PK_WELCOME,slot,0,0,0,0,0);
      printf("[net] player %d joined room\n",slot);fflush(stdout);
    }
    for(int i=0;i<8;i++)if(g_peers[i].fd>=0)
      drain(g_peers[i].fd,g_peers[i].buf,g_peers[i].buflen,i);
  }else if(g_conn>=0){
    drain(g_conn,g_cbuf,g_cbuflen,-1);
  }
  for(int i=0;i<8;i++)
    if(g_remote[i].active&&g_now-g_remote[i].last_seen>5.0)g_remote[i].active=false;
  g_send_t+=dt;if(g_send_t<0.05f)return;g_send_t=0;
  if(g_is_host&&!g_dedicated){
    for(int i=0;i<8;i++)if(g_peers[i].fd>=0)
      send_pkt_fd(g_peers[i].fd,PK_STATE,0,x,y,z,yaw,pitch);
  }else if(!g_is_host&&g_conn>=0&&g_my_id>=0){
    send_pkt_fd(g_conn,PK_STATE,g_my_id,x,y,z,yaw,pitch);
  }
}

void net_send_chat(const char* text){
  if(!text||!text[0])return;
  if(g_is_host){
    for(int i=0;i<8;i++)if(g_peers[i].fd>=0)
      send_pkt_fd(g_peers[i].fd,PK_CHAT,0,0,0,0,0,0,text);
  }else if(g_conn>=0){
    send_pkt_fd(g_conn,PK_CHAT,g_my_id,0,0,0,0,0,text);
  }
}

void net_send_voice(const unsigned char* data,int len){
  char buf[192]={};memcpy(buf,data,len<160?len:160);
  if(g_is_host){
    for(int i=0;i<8;i++)if(g_peers[i].fd>=0)
      send_pkt_fd(g_peers[i].fd,PK_VOICE,0,0,0,0,0,0,buf);
  }else if(g_conn>=0){
    send_pkt_fd(g_conn,PK_VOICE,g_my_id,0,0,0,0,0,buf);
  }
}
