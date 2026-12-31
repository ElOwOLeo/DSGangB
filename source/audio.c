#include <malloc.h>
#include <nds.h>
#include "game.h"
#include "audio.h"
#include "synth.h"
enum { CLIP_OOF, CLIP_GIGGLE, CLIP_LAUGH, CLIP_BOING, CLIP_WAIL, CLIP_BONK, CLIP_WHACK, CLIP_HOP, CLIP_POP, CLIP_CRACK, CLIP_CHIME, CLIP_PLUCK, CLIP_THUD, CLIP_COUNT };
static const ClipRecipe recipes[CLIP_COUNT]={
 {190,430,230,0,0,120,0,1,12},{390,620,760,28,35,100,0,3,8},{620,560,470,24,40,130,0,5,8},{380,170,520,17,90,60,0,1,5},
 {760,920,230,11,70,90,0,1,30},{130,240,95,0,0,70,40,1,2},{240,170,55,0,0,100,90,1,2},{150,250,640,0,0,50,0,1,8},
 {70,620,1150,0,0,20,0,1,3},{260,300,90,0,0,0,220,1,1},{650,880,880,6,4,90,0,1,4},{360,440,440,5,3,45,0,1,6},{220,130,42,0,0,30,70,1,2}};
static const int voicePitch[MAX_FIGHTERS]={100,120,86,110,94,128,80,114};
static s16 *samples[CLIP_COUNT];
static int bytes[CLIP_COUNT], cooldown[CLIP_COUNT], quiet[MAX_FIGHTERS], tick, previousScreen;
static Fighter before[MAX_FIGHTERS];
static u32 spice=0x2F6E2B1;
static int vary(int rate,int percent){ spice^=spice<<13; spice^=spice>>17; spice^=spice<<5; return rate+rate*((int)(spice%(percent*2+1))-percent)/100; }
static void start(int clip,int rate,int volume,int pan){ if(rate>60000) rate=60000; soundPlaySample(samples[clip],SoundFormat_16Bit,bytes[clip],rate,volume,pan<0?0:pan>127?127:pan,false,0); }
static void effect(int clip,int volume,int pan,int spread){ if(cooldown[clip]) return; cooldown[clip]=4; start(clip,vary(SYNTH_RATE,spread),volume,pan); }
static void voice(int fighter,int clip,int volume){ if(quiet[fighter]) return; quiet[fighter]=clip==CLIP_LAUGH||clip==CLIP_WAIL?45:22;
  start(clip,vary(SYNTH_RATE*voicePitch[fighter]/100,4),volume,64+(nodes[fighter*BODY].pos[0]>>9)); }
static void note(int hertz,int volume,int pan){ if(hertz) start(CLIP_PLUCK,SYNTH_RATE*hertz/440,volume,pan); }
void initAudio(void){ soundEnable(); for(int c=0;c<CLIP_COUNT;c++){ int length=synthLength(&recipes[c]); bytes[c]=(length*2)&~3; samples[c]=(s16*)memalign(32,length*2+4); synthRender(&recipes[c],samples[c]); DC_FlushRange(samples[c],length*2); } }
void playBeep(int isGo){ start(isGo?CLIP_CHIME:CLIP_PLUCK,isGo?SYNTH_RATE*5/4:SYNTH_RATE,110,64); }
static int holdsFighter(const Fighter *f){ for(int h=0;h<2;h++) if(f->grab[h]>=0&&f->grab[h]<PROP_START) return 1; return 0; }
static void watchFighters(void){ for(int i=0;i<fighterCount;i++){ Fighter *f=&fighters[i], *old=&before[i];
    if(quiet[i]) quiet[i]--;
    if(f->out&&!old->out) voice(i,CLIP_WAIL,95);
    else if(f->knockout>old->knockout+30){ effect(CLIP_BOING,95,64,10); voice(i,CLIP_OOF,120); }
    else if(f->stun>old->stun+10) voice(i,CLIP_OOF,100);
    if(holdsFighter(f)&&!holdsFighter(old)&&(vary(100,100)&1)) voice(i,CLIP_GIGGLE,75);
    if(!holdsFighter(f)&&holdsFighter(old)&&!f->knockout&&!f->out) voice(i,CLIP_LAUGH,80);
    if(f->emoting&&!(tick%48)) voice(i,(vary(100,100)&1)?CLIP_GIGGLE:CLIP_LAUGH,90);
    if(f->wins>old->wins) voice(i,CLIP_LAUGH,127);
    *old=*f; } }
static void playEvents(void){ int e=soundEvents; soundEvents=0;
  if(e&SFX_CLICK) effect(CLIP_POP,70,64,8);
  if(screenState<=STATE_SETTINGS||screenState==STATE_MULTI) return;
  if(e&SFX_SLAM) effect(CLIP_THUD,127,64,8), effect(CLIP_WHACK,110,64,10);
  if(e&SFX_STRONG) effect(CLIP_WHACK,120,64,12);
  else if(e&SFX_HIT) effect(CLIP_BONK,100,64,16);
  if(e&SFX_BREAK) effect(CLIP_CRACK,100,64,15);
  if(e&SFX_LAND) effect(CLIP_THUD,60,64,15);
  if(e&SFX_FALL) effect(CLIP_BOING,80,64,20);
  if(e&SFX_JUMP) effect(CLIP_HOP,65,64,12);
  if(e&SFX_GRAB) effect(CLIP_POP,80,64,14);
  if(e&SFX_KO) effect(CLIP_BOING,110,64,8);
  if(e&SFX_BELL) effect(CLIP_CHIME,90,64,0); }
static void playMusic(void){ static const short menu[16]={262,330,392,330,440,392,330,262,294,349,440,349,392,330,294,0};
  static const short fight[32]={330,0,392,440,0,392,330,0,294,0,330,392,0,330,294,0,330,0,392,440,0,523,494,0,440,392,0,330,294,330,0,0};
  static const short bass[8]={110,110,147,165,110,110,98,123}; static const short fanfare[8]={523,659,784,659,784,1047,784,1047}; static int jingle;
  if(screenState==STATE_VICTORY&&previousScreen!=STATE_VICTORY) jingle=80;
  previousScreen=screenState;
  if(jingle){ if(!(jingle%10)){ note(fanfare[8-jingle/10],95,64); note(fanfare[8-jingle/10]/2,55,40); } if(jingle==10) effect(CLIP_CHIME,100,64,0); jingle--; return; }
  if(screenState<=STATE_SETTINGS||screenState==STATE_MULTI){ if(!(tick%16)) note(menu[(tick/16)&15],38,54); return; }
  if(screenState!=STATE_PLAY||tick%11) return;
  int step=(tick/11)&31; note(fight[step],32,72); if(!(step&1)) note(bass[(step>>2)&7],48,54); }
void updateAudio(void){ tick++; for(int c=0;c<CLIP_COUNT;c++) if(cooldown[c]) cooldown[c]--;
  if(screenState==STATE_PLAY||screenState==STATE_VICTORY) watchFighters(); else for(int i=0;i<MAX_FIGHTERS;i++) before[i]=fighters[i];
  playEvents(); playMusic(); }
