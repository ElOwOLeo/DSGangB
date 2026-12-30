#include <nds.h>
#include "game.h"
#include "ui.h"
#include "font.h"
#include "cover.h"
#include "net.h"
#include "wifi.h"
#include "lan.h"
extern volatile int Wifi_InitStep;
typedef struct { short x, y, w, h; const char *label; int action; } Button;
enum { GO_VS=1, GO_PRACTICE, GO_CUSTOM, GO_SETTINGS, GO_MENU, GO_MULTI, GO_EXIT, GO_HOST, GO_JOIN, HELP, MODE, HORN, CONFETTI, LINK, TYPE_OK, TYPE_BACK, NET_MAP, NET_CPUS, REMATCH, CHANGE_MAP, ROUNDS, DEFAULTS, RESTART, COLOR_A, COLOR_B, HAT_A, HAT_B, DRESS, DRESS_B, PAGE, FOES, PAUSE, NEXTMAP, STAGE=100, TUNE=130, TYPE_KEY=140 };
static u16 *screen;
static Button buttons[24];
static int useLan, typing, addressLength=10;
static char address[16]="192.168.1.";
static int count;
static const char *colors[8]={"BLUE","RED","GREEN","YELLOW","PINK","PURPLE","ORANGE","WHITE"};
static int page, multiNotice, helping;
#include <stdlib.h>
int paused, framesPerSecond;
int touchEmotes(void){ if(screenState!=STATE_PLAY||!(keysHeld()&KEY_TOUCH)) return 0; touchPosition t; touchRead(&t); if(t.py<150) return 0; return t.px<64?EMOTE:t.px<128?FLOP:0; }
static const char *hats[9]={"NONE","CAP","CROWN","HELMET","VISOR","MOHAWK","AFRO","HORNS","PHONES"};
static const char *outfits[9]={"NO OUTFIT","SUIT","OVERALLS","CAPE","STRIPES","CHICKEN","SHARK","LUCHADOR","TIE"};
static int showCover=1;
static void rectangle(int x,int y,int w,int h,u16 color){ for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) screen[j*256+i]=color|BIT(15); }
static void text(int x,int y,const char *s,u16 color){ for(;*s;s++,x+=7) for(int j=0;j<11;j++) for(int i=0;i<7;i++) if(font[*s-32][j]>>i&1) screen[(y+j)*256+x+i]=color|BIT(15); }
static void number(int x,int y,int v){ char out[6]; int n=5; out[5]=0; do{ out[--n]='0'+v%10; v/=10; }while(v&&n); text(x,y,out+n,RGB15(31,31,31)); }
static void add(int x,int y,int w,int h,const char *label,int action){ buttons[count++]=(Button){x,y,w,h,label,action}; rectangle(x,y,w,h,RGB15(8,8,17)); text(x+6,y+(h-11)/2,label,RGB15(31,31,31)); }
void drawUi(void){ u16 white=RGB15(31,31,31); count=0; if(showCover){ dmaCopy(cover,screen,sizeof(cover)); return; }
  if(helping){ static const char *lines[9]={"D-PAD: MOVE","L / R: GRAB (HOLD)","X: LIFT WHILE GRABBING","X: HEADBUTT  (AIR: DROPKICK)","Y / A: PUNCH    B: JUMP","CLIMB: GRAB WALL + UP OR B","THROW: WALK, THEN LET GO","SELECT: NAMES  START: PAUSE","KO: MASH BUTTONS"};
    rectangle(0,0,256,192,RGB15(3,3,7)); text(76,6,"CONTROLS",RGB15(31,31,0)); for(int i=0;i<9;i++) text(10,26+i*16,lines[i],white); add(78,170,100,20,"OK",HELP); return; } rectangle(0,0,256,192,RGB15(3,3,7));
  if(screenState==STATE_MENU){ add(8,24,116,40,"VS CPU",GO_VS); add(132,24,116,40,"PRACTICE",GO_PRACTICE); add(8,76,116,40,"LOBBY",GO_CUSTOM); add(132,76,116,40,"SETTINGS",GO_SETTINGS); add(8,128,116,40,"NET: SOON",0); add(132,128,116,40,"EXIT",GO_EXIT); add(226,2,28,20,"?",HELP); }
  if(screenState==STATE_MULTI&&typing){ static const char *pad[12]={"1","2","3","4","5","6","7","8","9",".","0","DEL"}; text(8,6,"HOST IP",white); text(80,6,address,RGB15(31,31,0));
    for(int i=0;i<12;i++) add(20+(i%3)*74,26+(i/3)*32,68,28,pad[i],TYPE_KEY+i); add(20,158,142,30,"CONNECT",TYPE_OK); add(168,158,68,30,"BACK",TYPE_BACK); return; }
  if(screenState==STATE_MULTI){ if(useLan){ char mine[16]; lanAddress(mine); text(8,66,lanStatus==LAN_READY?mine:lanStatus==LAN_CONNECTING?"CONNECTING":lanStatus==LAN_FAILED?"NO NETWORK":"OPEN / WEP ONLY",white); if(lanStatus==LAN_READY) text(130,66,"PORT 7777",white); }
    if(netState==NET_OFF) add(196,2,56,20,useLan?"LAN":"NIFI",LINK); text(60,6,"LOCAL MULTIPLAYER",white); if(netState==NET_HOSTING) text(40,30,"WAITING FOR PLAYER...",RGB15(31,31,0)); else if(netState==NET_JOINING) text(50,30,"SEARCHING HOST...",RGB15(31,31,0)); else { add(8,26,116,36,"HOST",GO_HOST); add(132,26,116,36,"JOIN",GO_JOIN); if(multiNotice) { text(40,82,"WIFI FAILED AT STEP",RGB15(31,6,0)); number(180,82,Wifi_InitStep); } }
    static const char *modes[3]={"BRAWL","KING","BOMB"}; if(!multiNotice) text(8,82,"HOST SETTINGS",white); add(8,98,240,28,stages[level].name,NET_MAP); add(8,132,116,26,modes[gameMode],MODE); add(132,132,116,26,"CPUS",NET_CPUS); number(220,139,opponents-1); add(70,164,116,26,"BACK",GO_MENU); }
  if(screenState==STATE_SELECT){ text(8,8,"SELECT STAGE",white); number(120,8,page+1); text(134,8,"/4",white);
    for(int i=0;i<6&&page*6+i<=STAGE_COUNT;i++){ int id=page*6+i; add(8+(i&1)*124,26+(i/2)*40,116,34,id==STAGE_COUNT?"RANDOM":stages[id].name,STAGE+id); }
    { static const char *modes[3]={"BRAWL","KING","BOMB"}; add(196,2,56,22,modes[gameMode],MODE); }
    add(4,156,56,28,"BACK",GO_MENU); add(64,156,56,28,"NEXT",PAGE); add(124,156,62,28,"WINS",ROUNDS); if(winsNeeded) number(166,165,winsNeeded); else text(162,165,"INF",white); add(190,156,62,28,botEnabled?"CPU":"DUM",FOES); number(234,165,opponents); }
  if(screenState==STATE_CUSTOM){ for(int f=0;f<2;f++){ int x=8+f*124; text(x,12,f?"PLAYER 2":"PLAYER 1",white); add(x,32,116,36,colors[colorIndex[f]],COLOR_A+f); add(x,72,116,32,hats[hat[f]],HAT_A+f); add(x,108,116,32,outfits[outfit[f]],DRESS+f); } add(70,148,116,32,"BACK",GO_MENU); }
  if(screenState==STATE_SETTINGS){ const char *label[3]={"GRAVITY","BALANCE","PUNCH"}; int value[3]={gravity,balance,punchPower};
    for(int r=0;r<3;r++){ int y=12+r*40; text(8,y+9,label[r],white); add(92,y,40,30,"-",TUNE+r*2); number(156,y+9,value[r]); add(208,y,40,30,"+",TUNE+r*2+1); }
    add(8,148,116,32,"DEFAULTS",DEFAULTS); add(132,148,116,32,"BACK",GO_MENU); }
  if(screenState==STATE_PLAY&&netState){ for(int f=0;f<fighterCount;f++){ int y=4+f*17; text(8,y,colors[colorIndex[f]],white); number(70,y,fighters[f].wins); if(fighters[f].out) text(96,y,"OUT",white); else rectangle(96,y+2,fighters[f].stability,8,RGB15(8,25,12)); }
    text(200,4,netSlot?"P2":"P1",RGB15(31,31,0)); text(150,40,netWaiting>30?"WAITING":"PING",white); number(206,40,netPing); if(netDesync) text(190,24,"DESYNC",RGB15(31,6,0)); add(4,154,58,34,"DANCE",0); add(66,154,58,34,"FLOP",0); add(190,154,62,34,"LEAVE",GO_MENU); }
  else if(screenState==STATE_PLAY&&paused){ text(100,10,"PAUSED",white); add(40,30,176,32,"RESUME",PAUSE); add(40,68,176,32,"RESTART ROUND",RESTART); add(40,106,176,32,"NEXT MAP",NEXTMAP); add(40,144,176,32,"MAIN MENU",GO_MENU); add(222,30,30,32,"?",HELP); }
  else if(screenState==STATE_PLAY){ for(int f=0;f<fighterCount;f++){ int y=4+f*17; text(8,y,colors[colorIndex[f]],white); number(70,y,fighters[f].wins); if(fighters[f].out) text(96,y,"OUT",white); else if(fighters[f].knockout) text(96,y,"K.O.!",RGB15(31,31,0)); else { rectangle(96,y+2,fighters[f].stability,5,RGB15(8,25,12)); rectangle(96,y+9,fighters[f].grip/6,3,RGB15(31,20,0)); } }
    if(fighters[netSlot].out){ add(4,154,58,34,"HORN",HORN); add(66,154,58,34,"PARTY",CONFETTI); } else { add(4,154,58,34,"DANCE",0); add(66,154,58,34,"FLOP",0); }
    if(gameMode==MODE_KING) for(int f=0;f<fighterCount;f++) number(228,48+f*12,hillScore[f]/60);
    if(gameMode==MODE_BOMB) number(232,52,bombTimer/60);
    text(150,80,"< CAM >",white); add(128,154,58,34,paused?"RESUME":"PAUSE",PAUSE); add(190,154,62,34,"NEXT",NEXTMAP);
    text(130,4,isDSiMode()?"DSI":"DS",white); text(210,4,"FPS",white); number(234,4,framesPerSecond); text(150,66,"VTX",white); number(178,66,GFX_VERTEX_RAM_USAGE); if(eventKind) text(200,20,eventKind==1?"MOON!":"ICE!",RGB15(31,31,0)); if(roundClock>5400) text(200,36,"SUDDEN",RGB15(31,6,0)); add(190,116,62,30,"RESET",RESTART); }
  if(screenState==STATE_VICTORY){ int w=0; for(int i=1;i<fighterCount;i++) if(fighters[i].wins>fighters[w].wins) w=i; text(70,30,colors[colorIndex[w]],RGB15(31,31,0)); text(130,30,"WINS!",RGB15(31,31,0)); if(netState) add(40,100,176,40,"MAIN MENU",GO_MENU); else { add(40,70,176,40,"REMATCH",REMATCH); add(40,122,176,40,"CHANGE MAP",CHANGE_MAP); } } }
static int limit(int v,int low,int high){ return v<low?low:v>high?high:v; }
static void perform(int a){
  if(a==GO_VS||a==GO_PRACTICE){ botEnabled=a==GO_VS; screenState=STATE_SELECT; }
  if(a==GO_CUSTOM) screenState=STATE_CUSTOM;
  if(a==GO_SETTINGS) screenState=STATE_SETTINGS;
  if(a==GO_MENU){ if(netState) wifiClose(); screenState=STATE_MENU; paused=0; resetRound(); }
  if(a!=GO_HOST&&a!=GO_JOIN&&a!=TYPE_OK) multiNotice=0;
  if(a==GO_MULTI){ screenState=STATE_MULTI; randomStage=0; }
  if(a==LINK) useLan=!useLan;
  if(a==TYPE_BACK) typing=0;
  if(a==GO_JOIN&&useLan){ typing=1; return; }
  if(a>=TYPE_KEY&&a<TYPE_KEY+12){ int k=a-TYPE_KEY; if(k==11){ if(addressLength) address[--addressLength]=0; } else if(addressLength<15){ address[addressLength++]="123456789.0"[k]; address[addressLength]=0; } }
  if(a==GO_HOST||a==GO_JOIN||a==TYPE_OK){ int host=a==GO_HOST; typing=0; multiNotice=!(useLan?lanOpen(host?0:address):wifiOpen()); if(!multiNotice) netBegin(host,wifiRoom()); }
  if(a==NET_MAP){ level=(level+1)%STAGE_COUNT; resetRound(); }
  if(a==NET_CPUS) opponents=opponents%7+1;
  if(a==GO_EXIT) exit(0);
  if(a==CHANGE_MAP) screenState=STATE_SELECT;
  if(a==REMATCH) startMatch();
  if(a==RESTART){ paused=0; resetRound(); }
  if(a==ROUNDS) winsNeeded=winsNeeded==1?3:winsNeeded==3?5:winsNeeded==5?7:winsNeeded==7?10:winsNeeded==10?0:1;
  if(a==FOES) opponents=opponents%7+1;
  if(a==DRESS||a==DRESS+1) outfit[a-DRESS]=(outfit[a-DRESS]+1)%9;
  if(a==HELP) helping=!helping;
  if(a==MODE) gameMode=(gameMode+1)%3;
  if(a==HORN) soundEvents|=SFX_BELL|SFX_KO;
  if(a==CONFETTI) for(int i=-1;i<2;i++){ int at[3]={nodes[2].pos[0]*0+i*5000,9000,0}; spawnDust(at); }
  if(a==PAGE) page=(page+1)%4;
  if(a==DEFAULTS){ gravity=16; balance=90; punchPower=700; }
  if(a==COLOR_A||a==COLOR_B) { int f=a-COLOR_A; do colorIndex[f]=(colorIndex[f]+1)%8; while(colorIndex[f]==colorIndex[1-f]); }
  if(a==HAT_A||a==HAT_B) hat[a-HAT_A]=(hat[a-HAT_A]+1)%9;
  if(a>=STAGE&&a<=STAGE+STAGE_COUNT){ randomStage=a==STAGE+STAGE_COUNT; if(!randomStage) level=a-STAGE; startMatch(); }
  if(a==PAUSE) paused=!paused;
  if(a==NEXTMAP){ level=(level+1)%STAGE_COUNT; paused=0; resetRound(); }
  if(a>=TUNE&&a<TUNE+6){ int r=(a-TUNE)>>1, s=(a&1)?1:-1; if(r==0) gravity=limit(gravity+s*2,4,60); else if(r==1) balance=limit(balance+s*5,10,140); else punchPower=limit(punchPower+s*50,100,900); } }
void initUi(void){ videoSetModeSub(MODE_5_2D); vramSetBankC(VRAM_C_SUB_BG); screen=bgGetGfxPtr(bgInitSub(3,BgType_Bmp16,BgSize_B16_256x256,0,0)); defaultExceptionHandler(); drawUi(); }
void handleTouch(void){ if(screenState==STATE_PLAY&&!paused&&(keysHeld()&KEY_TOUCH)){ static int lastX; touchPosition d; touchRead(&d); if(d.py>60&&d.py<112&&d.px>130){ if(!(keysDown()&KEY_TOUCH)){ cameraYaw+=(d.px-lastX)*60; if(cameraYaw>5000) cameraYaw=5000; if(cameraYaw<-5000) cameraYaw=-5000; } lastX=d.px; } }
  if(screenState!=STATE_PLAY) cameraYaw=0;
  if(showCover){ if(keysDown()){ showCover=0; soundEvents|=SFX_CLICK; drawUi(); } return; } if(!(keysDown()&KEY_TOUCH)) return; touchPosition t; touchRead(&t);
  for(int i=0;i<count;i++){ Button *b=&buttons[i]; if(t.px>=b->x&&t.px<b->x+b->w&&t.py>=b->y&&t.py<b->y+b->h){ soundEvents|=SFX_CLICK; perform(b->action); if((b->action>=COLOR_A&&b->action<=HAT_B)||b->action==DRESS||b->action==DRESS+1) resetRound(); drawUi(); return; } } }
static void report(const char *title,u32 value){ char hex[9]; for(int i=0;i<8;i++) hex[i]="0123456789ABCDEF"[(value>>(28-i*4))&15]; hex[8]=0; rectangle(0,0,256,192,RGB15(20,0,0)); text(60,70,title,RGB15(31,31,31)); text(96,96,hex,RGB15(31,31,0)); }
void showHang(int phase){ report("FROZEN IN PHASE",phase); }
