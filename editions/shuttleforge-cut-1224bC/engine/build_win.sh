#!/bin/bash
# Windows exe 交叉编译（mingw-w64）。用法: ./build_win.sh
# 产物: shuttleforge-cut-win.exe（console 子系统，方便看日志/--shot 证据；
#       须与 assets/ 同目录运行，资产相对路径加载）
# net.cpp 是 POSIX socket 且不改源码：本脚本在 /tmp 生成 winsock 兼容 shim 头
# （sys/socket.h 等），用 -I 顶替，net.cpp 原样编译。
set -e
cd "$(dirname "$0")"
CXX=${CXX:-x86_64-w64-mingw32-g++-posix}  # posix 线程模型(std::thread 需要)
if ! command -v "$CXX" >/dev/null; then
  echo "缺 $CXX，先装: apt-get install -y g++-mingw-w64-x86-64" >&2; exit 1
fi
SHIM=/tmp/shuttleforge-cut-win-compat
mkdir -p "$SHIM/sys" "$SHIM/netinet" "$SHIM/arpa"
cat > "$SHIM/sys/socket.h" <<'EOF'
#pragma once
// POSIX socket -> Winsock2 兼容层（仅供 net.cpp 原样编译，勿作通用头用）
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstddef>
#ifndef O_NONBLOCK
#define O_NONBLOCK 0x800
#endif
#ifndef F_GETFL
#define F_GETFL 3
#endif
#ifndef F_SETFL
#define F_SETFL 4
#endif
static inline void cf_wsa_init(){
  static int done=0;
  if(!done){WSADATA w;WSAStartup(MAKEWORD(2,2),&w);done=1;}
}
static inline int cf_socket(int af,int ty,int pr){
  cf_wsa_init();return (int)::socket(af,ty,pr);}
static inline int cf_bind(int fd,const sockaddr* a,socklen_t n){
  return ::bind((SOCKET)fd,a,(int)n);}
static inline int cf_listen(int fd,int backlog){
  return ::listen((SOCKET)fd,backlog);}
static inline int cf_accept(int fd,sockaddr* a,socklen_t* n){
  return (int)::accept((SOCKET)fd,a,(int*)n);}
static inline int cf_connect(int fd,const sockaddr* a,socklen_t n){
  return ::connect((SOCKET)fd,a,(int)n);}
static inline int cf_send(int fd,const void* buf,size_t len,int flags){
  return ::send((SOCKET)fd,(const char*)buf,(int)len,flags);}
static inline int cf_recv(int fd,void* buf,size_t len,int flags){
  return ::recv((SOCKET)fd,(char*)buf,(int)len,flags);}
static inline int cf_setsockopt(int fd,int lv,int name,const void* v,socklen_t n){
  // POSIX SO_RCVTIMEO/SNDTIMEO 传 timeval，winsock 要 DWORD 毫秒
  if(lv==SOL_SOCKET&&(name==SO_RCVTIMEO||name==SO_SNDTIMEO)&&n>=8){
    const long* tv=(const long*)v;
    DWORD ms=(DWORD)(tv[0]*1000+tv[1]/1000);
    return ::setsockopt((SOCKET)fd,lv,name,(const char*)&ms,sizeof(ms));
  }
  return ::setsockopt((SOCKET)fd,lv,name,(const char*)v,(int)n);}
// extern "C"：后面包含的头文件若声明 close/fcntl，宏改名后链接性不冲突
extern "C" inline int cf_close(int fd){return ::closesocket((SOCKET)fd);}
extern "C" inline int cf_fcntl(int fd,int cmd,...){
  if(cmd==F_SETFL){ // net.cpp 只用它开 O_NONBLOCK
    u_long nb=1;return ::ioctlsocket((SOCKET)fd,FIONBIO,&nb);}
  return 0; // F_GETFL 等
}
#define socket cf_socket
#define bind cf_bind
#define listen cf_listen
#define accept cf_accept
#define connect cf_connect
#define send cf_send
#define recv cf_recv
#define setsockopt cf_setsockopt
#define close cf_close
#define fcntl cf_fcntl
EOF
cat > "$SHIM/netinet/in.h" <<'EOF'
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
EOF
cat > "$SHIM/netinet/tcp.h" <<'EOF'
#pragma once
#include <winsock2.h>
#ifndef TCP_NODELAY
#define TCP_NODELAY 0x0001
#endif
EOF
cat > "$SHIM/arpa/inet.h" <<'EOF'
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
EOF
# -static-libgcc/-static-libstdc++: exe 不依赖 mingw 运行库 dll，拷到 windows-test-host 直接跑
# -mconsole: 保留 stdout 日志（--shot 证据/报错可见）；正式发布可改 -mwindows
"$CXX" -std=c++17 -O2 -I"$SHIM" -o shuttleforge-cut-win.exe \
  src/main_win.cpp src/engine.cpp src/gl.cpp \
  src/scripting.cpp src/net.cpp src/audio.cpp \
  src/shuttleforge/math.cpp src/shuttleforge/rng.cpp src/shuttleforge/time.cpp \
  -static-libgcc -static-libstdc++ -mconsole \
  -lopengl32 -lgdi32 -luser32 -lws2_32 -lwinmm \
  -Wl,-Bstatic,--whole-archive -lwinpthread -Wl,--no-whole-archive,-Bdynamic
ls -la shuttleforge-cut-win.exe
