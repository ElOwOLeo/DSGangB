#include <nds.h>
#include "game.h"
#include "render.h"
#include "ui.h"
#include "net.h"
#include "lan.h"
#include "audio.h"
static int readPad(u32 held){ int keys=(held>>4)&15; if(held&KEY_L) keys|=GRAB_L; if(held&KEY_R) keys|=GRAB_R; if(held&KEY_Y) keys|=PUNCH_L; if(held&KEY_A) keys|=PUNCH_R; if(held&KEY_B) keys|=JUMP; if(held&KEY_X) keys|=LIFT; return keys; }
static volatile int vblanks, heartbeat, phase;
static void countBlank(void){ vblanks++; if(++heartbeat==300) showHang(phase); }
int main(void){ int frames=0, shown=0, linked=0;
  if(isDSiMode()) setCpuClock(true);
  powerOn(POWER_ALL); lcdMainOnTop(); initRender(); resetRound(); initUi(); initAudio(); glEnable(GL_BLEND); glEnable(GL_ANTIALIAS); resetRound();
  irqSet(IRQ_VBLANK,countBlank);
  while(pmMainLoop()){ heartbeat=0; phase=1; swiWaitForVBlank(); scanKeys(); seed+=keysHeld()!=0&&screenState!=STATE_PLAY; phase=2; handleTouch(); frames++; lanUpdate(); if(netState) netPoll();
    if(shown!=screenState+netState*16+lanStatus*256){ shown=screenState+netState*16+lanStatus*256; drawUi(); }
    if(vblanks>=60){ framesPerSecond=frames*60/vblanks; frames=0; vblanks=0; if(screenState==STATE_PLAY||screenState==STATE_MULTI) drawUi(); }
    if(screenState==STATE_VICTORY) countdown=0;
    int playing=screenState==STATE_PLAY, attract=screenState<=STATE_SETTINGS;
    if(playing&&!netState&&(keysDown()&KEY_START)){ paused=!paused; drawUi(); }
    if(keysDown()&KEY_SELECT) showNames=!showNames;
    if(attract) countdown=0;
    if(netState){ uint16_t pair[2], input[MAX_FIGHTERS]={0}; linked=1;
      if(netUpdate(playing?readPad(keysHeld())|touchEmotes():0,pair)){ for(int f=2;f<fighterCount;f++) if(countdown<STEP_FRAMES) input[f]=botKeys(f); input[0]=pair[0]; input[1]=pair[1];
        if(countdown&&!(countdown%STEP_FRAMES)) playBeep(countdown==STEP_FRAMES); phase=3; simulateFrame(input); } }
    else if(linked){ linked=0; if(screenState!=STATE_MENU&&screenState!=STATE_MULTI){ netClose(); screenState=STATE_MENU; resetRound(); } }
    else if(!(paused&&playing)){ uint16_t input[MAX_FIGHTERS]={0}; int before=screenState;
      if(screenState!=STATE_CUSTOM) for(int f=0;f<fighterCount;f++){
        if(f==0) input[0]=attract?botKeys(0):playing?readPad(keysHeld())|touchEmotes():0;
        else if(attract||(playing&&botEnabled&&countdown<STEP_FRAMES)) input[f]=botKeys(f);
        if(screenState==STATE_VICTORY&&!(levelClock&31)) input[f]=JUMP; }
      if(countdown&&!(countdown%STEP_FRAMES)) playBeep(countdown==STEP_FRAMES);
      phase=3; simulateFrame(input); if(before!=screenState) drawUi(); }
    if(screenState==STATE_VICTORY&&!(levelClock&7)){ int at[3]={((levelClock*731)&16383)-8192,11000,0}; spawnDust(at); }
    phase=4; updateAudio(); phase=5; renderFrame(); }
}
