#include <string.h>
#include "game.h"
#include "net.h"
#define RING 64
int netState, netSlot, netDesync, netPing, netWaiting, netDelay=NET_DELAY_DEFAULT, netStalls, netWorstWait, netWorstGap;
static int inputDelay, sinceInput, gapWindow, windowFrames;
char netNames[2][NET_NAME], netLocalName[NET_NAME]="PLAYER";
const NetTransport *netTransport;
static uint16_t roomCode, clockTick, lastStamp;
static InputFrame mine[RING], theirs[RING];
static uint8_t queued[RING];
static uint32_t tick, theirTick[RING], hashes[RING], hashTick;
static int heard, silent;
static StartPacket settings;
static void transmit(const void *data,int size){ if(netTransport) netTransport->send(data,size); }
static PacketHeader header(int type){ PacketHeader h={NET_MAGIC,type,netSlot,roomCode}; return h; }
void netPoll(void){ if(netTransport) netTransport->poll(); }
void netClose(void){ if(netTransport) netTransport->close(); netTransport=0; netState=NET_OFF; netSlot=0; }
void netBegin(int host,uint16_t room){ netState=host?NET_HOSTING:NET_JOINING; netSlot=host?0:1; roomCode=host?room:0; netDesync=netPing=netWaiting=heard=silent=0; netStalls=netWorstWait=netWorstGap=sinceInput=gapWindow=windowFrames=0; lastStamp=0; }
static uint32_t checksum(void){ uint32_t h=seed; for(int i=0;i<NODES;i++) for(int k=0;k<3;k++) h=h*31+nodes[i].pos[k]; return h; }
static void start(const StartPacket *p){ seed=p->seed; level=p->stageId%STAGE_COUNT; randomStage=p->randomStage; gameMode=p->mode; opponents=p->cpus; winsNeeded=p->wins; gravity=p->gravity; balance=p->balance; punchPower=p->punch;
  for(int i=0;i<2;i++){ colorIndex[i]=p->color[i]&7; hat[i]=p->hat[i]%9; outfit[i]=p->outfit[i]%9; memcpy(netNames[i],p->name[i],NET_NAME); netNames[i][NET_NAME-1]=0; }
  botEnabled=1; tick=0; hashTick=0; memset(mine,0,sizeof(mine)); memset(queued,0,sizeof(queued)); memset(theirs,0,sizeof(theirs)); memset(theirTick,0,sizeof(theirTick)); memset(hashes,0,sizeof(hashes));
  inputDelay=p->inputDelay<NET_DELAY_MIN?NET_DELAY_MIN:p->inputDelay>NET_DELAY_MAX?NET_DELAY_MAX:p->inputDelay;
  for(int i=0;i<inputDelay;i++){ theirTick[i]=i+1; queued[i]=1; }
  netState=NET_RUNNING; silent=0; startMatch(); }
static void buildSettings(const JoinPacket *j){ settings.header=header(PACKET_START); settings.seed=seed?seed:1; settings.stageId=level; settings.randomStage=randomStage; settings.mode=gameMode; settings.inputDelay=netDelay; settings.cpus=opponents<1?1:opponents; settings.wins=winsNeeded;
  settings.gravity=gravity; settings.balance=balance; settings.punch=punchPower; settings.color[0]=colorIndex[0]; settings.hat[0]=hat[0]; settings.outfit[0]=outfit[0]; settings.color[1]=j->color; settings.hat[1]=j->hat; settings.outfit[1]=j->outfit;
  memcpy(settings.name[0],netLocalName,NET_NAME); memcpy(settings.name[1],j->name,NET_NAME); }
void netReceive(const void *data,int size){ PacketHeader h; if(size<(int)sizeof(h)) return; memcpy(&h,data,sizeof(h)); if(h.magic!=NET_MAGIC||h.slot==netSlot) return;
  if(netState==NET_HOSTING&&h.type==PACKET_JOIN&&size==sizeof(JoinPacket)){ JoinPacket j; memcpy(&j,data,sizeof(j)); buildSettings(&j); start(&settings); return; }
  if(netState==NET_JOINING&&h.type==PACKET_START&&size==sizeof(StartPacket)){ StartPacket s; memcpy(&s,data,sizeof(s)); roomCode=h.room; start(&s); return; }
  if(netState!=NET_RUNNING||h.type!=PACKET_INPUT||h.room!=roomCode||size!=sizeof(InputPacket)) return;
  InputPacket p; memcpy(&p,data,sizeof(p)); heard=1; if(sinceInput>gapWindow) gapWindow=sinceInput; sinceInput=0; lastStamp=p.stamp; if(p.echo) netPing=(uint16_t)(clockTick-p.echo)*1000/60;
  for(int i=0;i<NET_WINDOW;i++){ uint32_t t=p.tick+i; if(t>=tick&&t<tick+RING/2){ theirs[t%RING]=p.frames[i]; theirTick[t%RING]=t+1; } }
  if(p.checkTick&&p.checkTick<=hashTick&&hashTick-p.checkTick<60*RING&&hashes[(p.checkTick/60)%RING]!=p.check) netDesync=1; }
int netUpdate(InputFrame keys,InputFrame *pair){
  if(!++clockTick) clockTick=1;
  if(netState==NET_JOINING){ JoinPacket j={header(PACKET_JOIN),colorIndex[0],hat[0],outfit[0],{0}}; memcpy(j.name,netLocalName,NET_NAME); transmit(&j,sizeof(j)); return 0; }
  if(netState!=NET_RUNNING) return 0;
  if(netSlot==0&&!heard) transmit(&settings,sizeof(settings));
  int playing=screenState==STATE_PLAY, advance=0, ahead=(tick+inputDelay)%RING;
  if(heard&&playing) sinceInput++; if(++windowFrames>=120){ netWorstGap=gapWindow; gapWindow=windowFrames=0; }
  if(playing&&tick&&tick%60==0&&hashTick!=tick){ hashTick=tick; hashes[(tick/60)%RING]=checksum(); }
  if(!queued[ahead]){ mine[ahead]=keys; queued[ahead]=1; }
  InputPacket p={header(PACKET_INPUT),0,clockTick,lastStamp,hashTick,hashes[(hashTick/60)%RING],{0}};
  p.tick=tick+inputDelay+1>NET_WINDOW?tick+inputDelay+1-NET_WINDOW:0;
  for(int i=0;i<NET_WINDOW;i++) p.frames[i]=mine[(p.tick+i)%RING];
  transmit(&p,sizeof(p));
  if(playing&&theirTick[tick%RING]==tick+1){ pair[netSlot]=mine[tick%RING]; pair[1-netSlot]=theirs[tick%RING]; queued[(tick+RING/2)%RING]=0; mine[(tick+RING/2)%RING]=0; tick++; advance=1; silent=0; }
  else if(playing){ silent++; if(!countdown){ netStalls++; if(silent>netWorstWait) netWorstWait=silent; } }
  netWaiting=silent; if(silent>600) netState=NET_OFF;
  return advance; }
