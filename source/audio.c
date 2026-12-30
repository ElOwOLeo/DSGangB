#include <nds.h>
#include "game.h"
#include "audio.h"
typedef struct { int handle, frames; } Voice;
static Voice voices[16];
static void play(int channel,int hertz,int volume,int frames){ Voice *v=&voices[channel]; if(v->frames) soundKill(v->handle);
  v->handle=channel>=14?soundPlayNoise(hertz*8,volume,64):soundPlayPSG(DutyCycle_25,hertz*8,volume,64); v->frames=v->handle>=0?frames:0; }
static void stopFinished(void){ for(int i=0;i<16;i++) if(voices[i].frames&&!--voices[i].frames) soundKill(voices[i].handle); }
void initAudio(void){ soundEnable(); }
void playBeep(int isGo){ play(8,isGo?880:440,110,isGo?30:12); }
void updateAudio(void){ static const short lead[32]={330,0,392,440,0,392,330,0,294,0,330,392,0,330,294,0,330,0,392,440,0,523,494,0,440,392,0,330,294,330,0,0};
  static const short bass[8]={110,110,147,165,110,110,98,123}; static int tick;
  static const short menu[16]={262,330,392,330,440,392,330,262,294,349,440,349,392,330,294,0}; static const short win[8]={523,659,784,1047,784,1047,1319,1319}; static int jingle, previous;
  if(screenState==STATE_VICTORY&&previous!=STATE_VICTORY) jingle=64;
  previous=screenState;
  if(jingle){ if(!(jingle&7)) play(9,win[7-((jingle-1)>>3)],90,9); jingle--; }
  if(screenState<=STATE_SETTINGS){ if(!(tick%14)) play(9,menu[(tick/14)&15],34,11); }
  else if(screenState==STATE_PLAY&&!(tick%10)){ int step=(tick/10)&31; if(lead[step]) play(9,lead[step],38,8); if(!(step&1)) play(10,bass[(step>>2)&7],55,9); if((step&3)==2) play(14,900,25,3); }
  tick++;
  if(screenState==STATE_PLAY){ int kind=stages[level].hazard; if(kind==WIND&&gustForce()&&!(tick%12)) play(14,400,45,14); if(kind==WATER&&!(tick%90)) play(14,220,28,40); }
  if(screenState<=STATE_SETTINGS) soundEvents&=SFX_CLICK;
  if(soundEvents&SFX_CLICK) play(8,990,70,3);
  if(soundEvents&SFX_LAND) play(14,160,70,5);
  if(soundEvents&SFX_SLAM){ play(15,60,127,22); play(13,70,127,10); }
  else if(soundEvents&SFX_STRONG) play(15,220,127,14);
  else if(soundEvents&SFX_BREAK) play(15,1400,110,20);
  else if(soundEvents&SFX_FALL) play(15,90,120,45);
  else if(soundEvents&SFX_HIT) play(15,500,100,7);
  if(soundEvents&SFX_BELL){ play(11,1320,110,45); play(12,1760,70,45); }
  if(soundEvents&SFX_KO) play(13,130,120,30);
  if(soundEvents&SFX_JUMP) play(8,620,60,6);
  if(soundEvents&SFX_GRAB) play(8,240,70,4);
  soundEvents=0; stopFinished(); }
