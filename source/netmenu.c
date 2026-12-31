#include <nds.h>
#include "game.h"
#include "net.h"
#include "lan.h"
#include "netmenu.h"
#include "ui.h"
enum { HOST=NET_ACTION, JOIN, CONNECT, BACK_PAD, MAP, MODE_NEXT, CPUS, CANCEL, LAG, BY_IP, KEY=NET_ACTION+20 };
static int typing, manual, addressLength=10;
static char address[16]="192.168.1.";
void netMenuReset(void){ typing=0; netClose(); }
void drawNetMenu(void){ u16 white=RGB15(31,31,31), yellow=RGB15(31,31,0), red=RGB15(31,6,0);
  static const char *steps[7]={"READY TO CONNECT","1 STARTING WIFI","2 SEARCHING AP","3 ASSOCIATING WPA2","4 GETTING IP","5 CONNECTED","FAILED AT STEP"};
  static const char *pad[12]={"1","2","3","4","5","6","7","8","9",".","0","DEL"}; static const char *modes[3]={"BRAWL","KING","BOMB"};
  if(typing){ text(8,6,"HOST IP",white); text(80,6,address,yellow); for(int i=0;i<12;i++) add(20+(i%3)*74,26+(i/3)*32,68,28,pad[i],KEY+i); add(20,158,142,30,"CONNECT",CONNECT); add(168,158,68,30,"BACK",BACK_PAD); return; }
  text(64,4,"LAN MULTIPLAYER",white); text(8,22,steps[lanStatus],lanStatus==LAN_FAILED?red:yellow); if(lanStatus==LAN_FAILED) number(120,22,lanFailedStep);
  if(lanStatus==LAN_READY){ char mine[16]; lanAddress(mine); text(8,38,mine,white); text(140,38,"PORT 7777",white); text(8,54,netState==NET_HOSTING?"ROOM OPEN - WAITING":manual?"CALLING HOST":"LOOKING FOR ROOM",white); }
  if(netState!=NET_OFF&&lanStatus!=LAN_READY&&lanStatus!=LAN_IDLE){ const char *label[7]={"ASSOC","RADIO","SLOTS","STARTED","ATTEMPT","ERRNO","FRAME"};
    int value[7]={lanDiagnostics.assoc,lanDiagnostics.radio,lanDiagnostics.slots,lanDiagnostics.started,lanDiagnostics.attempts,lanDiagnostics.error,lanDiagnostics.frames};
    for(int i=0;i<7;i++){ int x=(i&1)?136:8, y=84+(i/2)*15; text(x,y,label[i],white); number(x+70,y,value[i]); } }
  if(netState!=NET_OFF&&lanStatus==LAN_READY){ static int beat; beat=(beat+1)&3; text(150,54,"..."+3-beat,yellow); text(8,70,"PRESS B TO CANCEL",white); }
  if(netState==NET_OFF){ add(8,52,76,30,"HOST",HOST); add(90,52,76,30,"JOIN",JOIN); add(172,52,76,30,"BY IP",BY_IP); add(8,98,240,28,stages[level].name,MAP); add(8,132,116,26,modes[gameMode],MODE_NEXT); add(132,132,116,26,"CPUS",CPUS); number(220,139,opponents-1); add(70,164,116,26,"BACK",GO_MENU_ACTION); add(190,164,62,26,"LAG",LAG); number(228,171,netDelay); }
  else { if(lanStatus!=LAN_READY&&lanStatus!=LAN_FAILED) text(8,70,"PRESS B TO CANCEL",white); add(70,150,116,34,"CANCEL",CANCEL); } }
static void begin(int host){ netBegin(host,(u16)(seed^keysHeld()^REG_VCOUNT)|1); lanOpen(host?0:manual?address:""); }
void netMenuAction(int a){
  if(a==HOST){ manual=0; begin(1); }
  if(a==JOIN){ manual=0; begin(0); }
  if(a==BY_IP) typing=1;
  if(a==CONNECT){ typing=0; manual=1; begin(0); }
  if(a==BACK_PAD) typing=0;
  if(a==MAP) level=(level+1)%STAGE_COUNT, resetRound();
  if(a==MODE_NEXT) gameMode=(gameMode+1)%3;
  if(a==CPUS) opponents=opponents%7+1;
  if(a==CANCEL) netClose();
  if(a==LAG) netDelay=netDelay>=NET_DELAY_MAX?NET_DELAY_MIN:netDelay+1;
  if(a>=KEY&&a<KEY+12){ int k=a-KEY; if(k==11){ if(addressLength) address[--addressLength]=0; } else if(addressLength<15){ address[addressLength++]="123456789.0"[k]; address[addressLength]=0; } } }
