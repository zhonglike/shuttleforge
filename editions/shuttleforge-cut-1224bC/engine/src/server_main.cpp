// Shuttleforge Cut官方房间服务器（无图形，部署在所有者服务器）
#include "net.h"
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
int main(int argc,char**argv){
  int port=argc>1?atoi(argv[1]):27015;
  if(!net_server(port)){fprintf(stderr,"server start failed\n");return 1;}
  printf("official room running, port %d, Ctrl+C to stop\n",port);fflush(stdout);
  for(;;){net_update(0.05f,0,0,0,0,0);usleep(20000);}
}
