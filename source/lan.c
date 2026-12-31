#include <nds.h>
#include <dswifi9.h>
#include <wfc.h>
#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include "net.h"
#include "lan.h"
#define CONNECT_TIMEOUT 2700
#define MAX_ATTEMPTS 5
#define SETTLE_FRAMES 60
LanDiagnostics lanDiagnostics;
static int attemptFrame;
int lanStatus, lanFailedStep;
static int channel=-1, hasPeer, initialized, frames, discovering;
static struct sockaddr_in peer;
static u32 parseAddress(const char *s){ u32 part[4]={0}; int i=0; for(;*s&&i<4;s++){ if(*s=='.') i++; else part[i]=part[i]*10+*s-'0'; } return (part[0]&255)|((part[1]&255)<<8)|((part[2]&255)<<16)|((part[3]&255)<<24); }
void lanAddress(char *out){ u32 ip=lanStatus==LAN_READY?Wifi_GetIP():0; int n=0; for(int p=0;p<4;p++){ int v=(ip>>(p*8))&255; if(v>99) out[n++]='0'+v/100; if(v>9) out[n++]='0'+v/10%10; out[n++]='0'+v%10; if(p<3) out[n++]='.'; } out[n]=0; }
static void lanSend(const void *data,int size){ if(lanStatus==LAN_READY&&hasPeer) sendto(channel,data,size,0,(struct sockaddr*)&peer,sizeof(peer)); }
static void lanPoll(void){ if(lanStatus!=LAN_READY) return;
  for(int i=0;i<8;i++){ u8 data[128]; struct sockaddr_in from; socklen_t length=sizeof(from); int got=recvfrom(channel,data,sizeof(data),0,(struct sockaddr*)&from,&length); if(got<=0) break;
    if(netState==NET_HOSTING){ if(got!=sizeof(JoinPacket)) continue; peer=from; hasPeer=1; } else if(discovering){ if(got!=sizeof(StartPacket)) continue; peer=from; discovering=0; } else if(!hasPeer||from.sin_addr.s_addr!=peer.sin_addr.s_addr) continue;
    netReceive(data,got); } }
static void closeSocket(void){ if(channel>=0) closesocket(channel); channel=-1; }
void lanShutdown(void){ closeSocket(); if(initialized) Wifi_DisconnectAP(); lanStatus=LAN_IDLE; hasPeer=0; }
static const NetTransport lanTransport={lanSend,lanPoll,lanShutdown};
static void fail(void){ lanFailedStep=lanStatus; closeSocket(); if(initialized) Wifi_DisconnectAP(); lanStatus=LAN_FAILED; }
static void beginAttempt(void){ wfcLoadFromNvram(); lanDiagnostics.slots=wfcGetNumSlots(); lanDiagnostics.started=wfcBeginAutoConnect(); lanDiagnostics.attempts++; attemptFrame=frames; lanStatus=LAN_SEARCHING; }
static void openSocket(void){ struct sockaddr_in local; int enabled=1; memset(&local,0,sizeof(local)); local.sin_family=AF_INET; local.sin_port=htons(NET_PORT);
  errno=0; channel=socket(AF_INET,SOCK_DGRAM,0); if(channel<0||bind(channel,(struct sockaddr*)&local,sizeof(local))<0||ioctl(channel,FIONBIO,&enabled)<0){ lanDiagnostics.error=errno; lanStatus=LAN_DHCP+1; fail(); return; } lanStatus=LAN_READY;
  if(discovering){ struct in_addr gateway, mask, first, second; struct in_addr own=Wifi_GetIPInfo(&gateway,&mask,&first,&second); peer.sin_addr.s_addr=own.s_addr|~mask.s_addr; } }
static void readName(void){ int n=0; for(int i=0;i<PersonalData->nameLen&&n<NET_NAME-1;i++){ int c=PersonalData->name[i]; if(c>='a'&&c<='z') c-=32; if(c>=32&&c<=90) netLocalName[n++]=c; } if(n) netLocalName[n]=0; }
void lanOpen(const char *hostIp){ lanShutdown(); netTransport=&lanTransport; readName(); memset(&lanDiagnostics,0,sizeof(lanDiagnostics)); frames=0; lanFailedStep=0; lanStatus=LAN_STARTING;
  discovering=hostIp&&!hostIp[0]; if(hostIp){ memset(&peer,0,sizeof(peer)); peer.sin_family=AF_INET; peer.sin_port=htons(NET_PORT); peer.sin_addr.s_addr=parseAddress(hostIp); hasPeer=1; } }
void lanUpdate(void){ if(lanStatus==LAN_READY&&(netState==NET_HOSTING||netState==NET_JOINING)&&(keysDown()&KEY_B)){ netClose(); return; }
  if(lanStatus<LAN_STARTING||lanStatus>LAN_DHCP) return;
  if(keysDown()&KEY_B){ lanShutdown(); netClose(); return; }
  if(++frames>CONNECT_TIMEOUT){ fail(); return; }
  if(frames<3) return;
  if(!initialized){ if(!Wifi_InitDefault(INIT_ONLY)){ fail(); return; } initialized=1; }
  if(frames==3){ beginAttempt(); return; }
  int s=Wifi_AssocStatus(); lanDiagnostics.assoc=s; lanDiagnostics.radio=wlmgrGetState(); lanDiagnostics.frames=frames;
  if(s==ASSOCSTATUS_ASSOCIATED) openSocket();
  else if(s==ASSOCSTATUS_SEARCHING) lanStatus=LAN_SEARCHING;
  else if(s==ASSOCSTATUS_ASSOCIATING) lanStatus=LAN_ASSOCIATING;
  else if(s==ASSOCSTATUS_ACQUIRINGDHCP) lanStatus=LAN_DHCP;
  else if(frames-attemptFrame>SETTLE_FRAMES){ if(lanDiagnostics.attempts<MAX_ATTEMPTS) beginAttempt(); else fail(); } }
