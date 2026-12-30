#include "game.h"
uint32_t seed=1;
int roundOver, roundWinner, roundClock, deathLine, eventTimer, eventKind;
static uint16_t previous[MAX_FIGHTERS];
int gameMode, hillX, hillScore[MAX_FIGHTERS], bombHolder, bombTimer, cameraYaw;
static int bombPause;
static void pickHolder(void){ for(int i=0;i<64;i++){ int f=gameRandom(fighterCount); if(!fighters[f].out){ bombHolder=f; break; } } bombTimer=900; bombPause=60; }
static int near(int a,int b){ return distanceBetween(a*BODY+3,b*BODY+1)<1600||distanceBetween(a*BODY+4,b*BODY+1)<1600||distanceBetween(a*BODY+1,b*BODY+1)<2000; }
static void modeRules(void){
  if(gameMode==MODE_KING){ int inside=0, who=0; for(int f=0;f<fighterCount;f++){ const int *p=nodes[f*BODY+2].pos; if(!fighters[f].out&&absolute(p[0]-hillX)<3500&&absolute(p[2])<3500){ inside++; who=f; } }
    if(inside==1&&++hillScore[who]>=600){ roundWinner=who; roundOver=100; soundEvents|=SFX_BELL; } }
  if(gameMode==MODE_BOMB){ if(fighters[bombHolder].out) pickHolder(); if(bombPause) bombPause--;
    else for(int f=0;f<fighterCount;f++) if(f!=bombHolder&&!fighters[f].out&&near(bombHolder,f)){ bombHolder=f; bombPause=45; soundEvents|=SFX_GRAB; break; }
    if(!(bombTimer%(bombTimer>240?60:15))) soundEvents|=SFX_CLICK;
    if(!--bombTimer){ int f=bombHolder; knockOut(f); for(int n=0;n<BODY;n++) impulse(f*BODY+n,(n&1)?400:-400,800,0); spawnDust(nodes[f*BODY+1].pos); soundEvents|=SFX_SLAM; shake=20; fighters[f].out=2; bombTimer=150; }
  } }
int gameRandom(int limit){ seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return seed%limit; }
void resetSimulation(void){ hitStop=0; shake=0; roundOver=roundClock=eventTimer=eventKind=0; deathLine=-200000; for(int f=0;f<MAX_FIGHTERS;f++) hillScore[f]=0; bombTimer=900; bombPause=120; bombHolder=gameRandom(2); for(int f=0;f<MAX_FIGHTERS;f++) previous[f]=0; resetBots(); }
static void finishRound(void){ fighters[roundWinner].wins++;
  if(winsNeeded&&fighters[roundWinner].wins>=winsNeeded){ screenState=STATE_VICTORY; soundEvents|=SFX_BELL; }
  if(randomStage) level=(level+1+gameRandom(STAGE_COUNT-1))%STAGE_COUNT; resetRound(); }
void simulateFrame(const uint16_t *input){
  if(hitStop){ hitStop--; return; }
  if(roundOver){ if(!--roundOver){ finishRound(); return; } if(roundOver&1) return; }
  int match=screenState==STATE_PLAY, normal=gravity;
  if(countdown) countdown--;
  if(match&&!countdown){ roundClock++;
    if(eventTimer) eventTimer--; else eventKind=0;
    if(!(roundClock%1500)){ eventKind=1+gameRandom(3); eventTimer=480; soundEvents|=SFX_BELL; }
    if(roundClock>5400) deathLine=-16000+(roundClock-5400)*8; }
  if(eventKind==1) gravity=normal/3;
  for(int f=0;f<fighterCount;f++){ uint16_t keys=countdown>=STEP_FRAMES?0:input[f]; controlFighter(f,keys,previous[f]); previous[f]=keys; }
  stepPhysics(); if(match&&!countdown&&!roundOver) modeRules(); gravity=normal; }
