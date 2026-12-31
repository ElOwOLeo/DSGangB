#include "game.h"
void knockOut(int who){ Fighter *f=&fighters[who]; dropHat(who,(levelClock&1)?110:-110,70); soundEvents|=SFX_KO; f->knockout=220; f->stability=0; f->grab[0]=f->grab[1]=-1; hitStop=3; shake=10; spawnDust(nodes[who*BODY].pos); }
int isGrounded(int who){ for(int n=5;n<7;n++){ Node *m=&nodes[who*BODY+n]; int g=floorBelow(m->pos[0],m->pos[1],m->pos[2]); if(g!=NO_FLOOR&&m->pos[1]<g+800&&m->pos[1]>g) return 1; } return 0; }
static void pullHeight(int n,int target,int strength){ int c=((target-nodes[n].pos[1])*strength)>>8; nodes[n].pos[1]+=c; nodes[n].prev[1]+=c-(c>>3); }
static void keepBalance(int who){ Fighter *f=&fighters[who]; if(f->flop) return; int b=who*BODY, strength=f->stun?balance>>2:balance; if(f->knockout||!isGrounded(who)) return;
  int ground=floorBelow(nodes[b+2].pos[0],nodes[b+2].pos[1],nodes[b+2].pos[2]); if(ground==NO_FLOOR) ground=floorBelow(nodes[b+5].pos[0],nodes[b+5].pos[1],nodes[b+5].pos[2]); if(ground==NO_FLOOR) return;
  pullHeight(b+2,ground+2300,strength); pullHeight(b+1,ground+4000,strength); pullHeight(b,ground+5300,strength);
  for(int k=0;k<3;k+=2){ int center=0; for(int n=0;n<BODY;n++){ Node *m=&nodes[b+n]; m->prev[k]+=(m->pos[k]-m->prev[k])>>3; center+=m->pos[k]; } center/=BODY;
    int lateral=k==0?f->faceZ!=0:f->faceX!=0;
    for(int n=0;n<BODY;n++){ if((n==3||n==4)&&(f->punch[n-3]||f->grab[n-3]>=0)) continue; int offset=(lateral&&n>2)?((n&1)?1:-1)*(n<5?1200:500):0;
      int d=((center+offset-nodes[b+n].pos[k])*strength)>>8; nodes[b+n].pos[k]+=d; nodes[b+n].prev[k]+=d; } } }
static void release(int who,int hand){ Fighter *f=&fighters[who]; int g=f->grab[hand]; f->grab[hand]=-1; if(g<0||g==LEDGE||f->knockout) return;
  Node *chest=&nodes[who*BODY+1]; int x=(chest->pos[0]-chest->prev[0])*2+f->faceX*320, z=(chest->pos[2]-chest->prev[2])*2+f->faceZ*320;
  if(g<PROP_START) fighters[g/BODY].thrown=90; if(g<PROP_START) for(int n=0;n<BODY;n++) impulse(g/BODY*BODY+n,x,260,z); else impulse(g,x,260,z); }
static void findGrab(int who,int hand){ Fighter *f=&fighters[who]; int h=who*BODY+3+hand, chest=who*BODY+1; Node *m=&nodes[h];
  impulse(h,f->faceX*25,(nodes[chest].pos[1]-m->pos[1])>>6,f->faceZ*25);
  for(int i=0;i<NODES;i++){ if(i<PROP_START&&i/BODY==who) continue; if(i<PROP_START&&fighters[i/BODY].out) continue; if(nodes[i].ghost||nodes[i].pinned) continue; if(distanceBetween(h,i)<nodes[i].radius+900){ f->grab[hand]=i; soundEvents|=SFX_GRAB; return; } }
  int top=climbTop(m->pos); if(top!=NO_FLOOR){ f->grab[hand]=LEDGE; f->top[hand]=top; soundEvents|=SFX_GRAB; } }
static void strike(int who,int hand){ Fighter *f=&fighters[who]; int h=who*BODY+(hand<2?3+hand:(!isGrounded(who)?5:0));
  int running=f->walk>40, power=(hand==2||running)?punchPower+(punchPower>>1):punchPower;
  for(int o=0;o<fighterCount;o++) if(o!=who&&!fighters[o].out) for(int n=0;n<3;n++){ int other=o*BODY; if(distanceBetween(h,other+n)>=nodes[other+n].radius+600) continue; Fighter *t=&fighters[o];
    for(int m=0;m<BODY;m++) impulse(other+m,f->faceX*(power>>2),70,f->faceZ*(power>>2));
    int strong=n==0||hand==2||running; t->stability-=strong?38:18; if(strong){ soundEvents|=SFX_STRONG; dropHat(o,f->faceX*150,f->faceZ*150); } if(!strong) soundEvents|=SFX_HIT; t->stun=30; hitStop=2; shake=5; spawnDust(nodes[h].pos); if(hand<2) f->punch[hand]=0; else f->butt=0; if(t->stability<=0&&!t->knockout) knockOut(o); return; }
  if(hand<2&&f->punch[hand]==6) damageScenery(nodes[h].pos);
  for(int i=POST_START;i<NODES;i++) if(hand<2&&nodes[i].health&&distanceBetween(h,i)<1400){ f->punch[hand]=0; spawnDust(nodes[i].pos); soundEvents|=SFX_HIT; if(!--nodes[i].health){ soundEvents|=SFX_BREAK; nodes[i].pinned=0; nodes[i].ghost=1; } return; } }
void controlFighter(int who,int keys,int old){ Fighter *f=&fighters[who]; int b=who*BODY, hit=keys&~old;
  int dx=!!(keys&PAD_RIGHT)-!!(keys&PAD_LEFT), dz=!!(keys&PAD_DOWN)-!!(keys&PAD_UP);
  if(f->out) return;
  f->emoting=(keys&EMOTE)&&!f->knockout;
  if(keys&FLOP){ f->grab[0]=f->grab[1]=-1; f->flop=1; return; }
  f->flop=0;
  int holding=f->grab[0]>=0||f->grab[1]>=0;
  if(holding){ if(f->grip) f->grip--; else f->regen=-90; } else if(f->grip<600) f->grip+=3;
  if(f->regen<0){ f->regen++; keys&=~(GRAB_L|GRAB_R); f->grip=200; }
  if((keys&EMOTE)&&!f->knockout){ int w=(roundClock+levelClock)&16; impulse(b+3,w?120:-120,gravity+25,0); impulse(b+4,w?-120:120,gravity+25,0); impulse(b+1,w?30:-30,0,0); }
  if(f->stun) f->stun--;
  for(int h=0;h<2;h++) if(f->grab[h]==LEDGE&&climbTop(nodes[b+3+h].pos)==NO_FLOOR) f->grab[h]=-1; else if(f->grab[h]>=0&&f->grab[h]!=LEDGE&&nodes[f->grab[h]].ghost) f->grab[h]=-1;
  if(f->knockout){ f->knockout--; if(hit) f->knockout=f->knockout>8?f->knockout-8:0; if(!f->knockout) f->stability=60; keys=hit=dx=dz=0; }
  else if(f->stability<100&&!(levelClock&7)) f->stability++;
  if(!dx&&!dz) f->walk=0;
  int hanging=f->grab[0]==LEDGE||f->grab[1]==LEDGE, grounded=isGrounded(who);
  if(dx||dz){ f->faceX=dx; f->faceZ=dz; f->walk++; impulse(b+1,dx*28,0,dz*28); impulse(b+2,dx*14,0,dz*14); if(grounded) impulse(b+5+((f->walk>>4)&1),dx*40,(f->walk&15)?0:130,dz*40); }
  if((hit&JUMP)&&(grounded||hanging)){ int up=hanging?(keys&PAD_UP?0:420):300; soundEvents|=SFX_JUMP; for(int n=0;n<BODY;n++) impulse(b+n,f->faceX*40,up,f->faceZ*40); if(hanging&&up) f->grab[0]=f->grab[1]=-1; }
  for(int h=0;h<2;h++){ if(f->cooldown[h]) f->cooldown[h]--; if(f->punch[h]){ f->punch[h]--; strike(who,h); }
    if((hit&(PUNCH_L<<h))&&!f->cooldown[h]){ f->punch[h]=12; f->cooldown[h]=24; impulse(b+3+h,f->faceX*punchPower,120,f->faceZ*punchPower); impulse(b+1,f->faceX*60,0,f->faceZ*60); }
    if(!(keys&(GRAB_L<<h))) release(who,h); else if(f->grab[h]<0) findGrab(who,h);
    int g=f->grab[h];
    if((keys&LIFT)&&g>=0&&g!=LEDGE){ if(g<PROP_START) fighters[g/BODY].thrown=90; int limp=g<PROP_START&&fighters[g/BODY].knockout, force=gravity+(limp?20:6);
      if(nodes[g].pos[1]<8500){ if(g<PROP_START) for(int n=0;n<BODY;n++) impulse(g/BODY*BODY+n,0,force,0); else impulse(g,0,force+20,0); }
      impulse(b+3+h,0,gravity+30,0); } }
  if((hit&LIFT)&&!grounded&&!hanging&&!f->butt){ f->butt=18; for(int n=0;n<BODY;n++) impulse(b+n,f->faceX*(n>4?520:300),n>4?220:80,f->faceZ*(n>4?520:300)); }
  else if((hit&LIFT)&&f->grab[0]<0&&f->grab[1]<0&&!f->butt&&!f->cooldown[0]){ f->butt=14; f->cooldown[0]=f->cooldown[1]=30; impulse(b,f->faceX*750,100,f->faceZ*750); impulse(b+1,f->faceX*320,60,f->faceZ*320); }
  if(f->butt){ f->butt--; strike(who,2); }
  for(int h=0;h<2;h++) if(f->grab[h]==LEDGE){ Node *m=&nodes[b+3+h]; int climb=(keys&(PAD_UP|JUMP))?80:(keys&PAD_DOWN)?-80:0;
    if(climb>0&&m->pos[1]>=f->top[h]){ if(!f->mantle) f->mantle=34; continue; }
    m->pos[1]+=climb; m->prev[1]=m->pos[1]; }
  if(f->mantle){ f->mantle--; int step=f->mantle; for(int n=0;n<BODY;n++){ if(n==3||n==4) continue; if(step>14) impulse(b+n,0,n>=5?gravity+34:gravity+16,0); else impulse(b+n,f->faceX*34,gravity,f->faceZ*34); }
    if(step==14) impulse(b+6,f->faceX*200,260,f->faceZ*200);
    if(!step){ f->grab[0]=f->grab[1]=-1; for(int n=0;n<BODY;n++) impulse(b+n,f->faceX*110,150,f->faceZ*110); } if(f->knockout) f->mantle=0; }
  keepBalance(who); }
