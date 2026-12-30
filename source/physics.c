#include "game.h"
Node nodes[NODES]; Fighter fighters[MAX_FIGHTERS]; Particle particles[16];
int gravity=16, balance=90, punchPower=700, hitStop, shake, botEnabled=1, countdown, soundEvents;
int screenState, winsNeeded=3, showNames=1, randomStage, colorIndex[MAX_FIGHTERS]={0,1,2,3,4,5,6,7}, hat[MAX_FIGHTERS], outfit[MAX_FIGHTERS], opponents=1, fighterCount=2, level, levelClock;
static const int limbA[6]={0,1,1,1,2,2}, limbB[6]={1,2,3,4,5,6}, limbLength[6]={1300,1650,1900,1900,1950,1950};
static const int radius[BODY]={950,950,850,430,430,430,430};
int absolute(int v){ return v<0?-v:v; }
static int squareRoot(int v){ if(v<=0) return 0; int r=0,b=1<<30; while(b>v) b>>=2; while(b){ if(v>=r+b){ v-=r+b; r=(r>>1)+b; } else r>>=1; b>>=2; } return r; }
int divide(int a,int b){ return b?a/b:0; }
int distanceBetween(int a,int b){ int s=0; for(int k=0;k<3;k++){ int d=(nodes[a].pos[k]-nodes[b].pos[k])>>2; if(d>12000) d=12000; if(d<-12000) d=-12000; s+=d*d; } return squareRoot(s)<<2; }
void constrain(int a,int b,int rest,int stiffness){ int d=distanceBetween(a,b); if(d<16) return; int f=divide((d-rest)*stiffness,d);
  for(int k=0;k<3;k++){ int c=((nodes[b].pos[k]-nodes[a].pos[k])*f)>>9; if(c>900) c=900; if(c<-900) c=-900; if(!nodes[a].pinned) nodes[a].pos[k]+=c; if(!nodes[b].pinned) nodes[b].pos[k]-=c; } }
void impulse(int n,int x,int y,int z){ nodes[n].prev[0]-=x; nodes[n].prev[1]-=y; nodes[n].prev[2]-=z; }
void spawnDust(const int *at){ int made=0; for(int i=0;i<16&&made<5;i++) if(!particles[i].life){ Particle *p=&particles[i]; for(int k=0;k<3;k++) p->pos[k]=at[k];
  p->vel[0]=(made-2)*60; p->vel[1]=90+made*15; p->vel[2]=((made&1)?70:-70); p->life=20; made++; } }
static void place(int n,int x,int y,int z,int r){ Node *m=&nodes[n]; m->pos[0]=m->prev[0]=x; m->pos[1]=m->prev[1]=y; m->pos[2]=m->prev[2]=z; m->radius=r; m->pinned=m->ghost=0; m->health=0; }
LooseHat looseHats[MAX_FIGHTERS]; Wave waves[4];
void dropHat(int who,int x,int z){ Fighter *f=&fighters[who]; if(!f->wearing) return; LooseHat *h=&looseHats[who]; for(int k=0;k<3;k++) h->pos[k]=nodes[who*BODY].pos[k]; h->pos[1]+=900; h->vel[0]=x; h->vel[1]=380; h->vel[2]=z; h->type=f->wearing; f->wearing=0; }
static void updateHats(void){ for(int i=0;i<4;i++) if(waves[i].life) waves[i].life--;
  for(int i=0;i<MAX_FIGHTERS;i++){ LooseHat *h=&looseHats[i]; if(!h->type||h->pos[1]<-30000) continue; h->vel[1]-=gravity; for(int k=0;k<3;k++) h->pos[k]+=h->vel[k];
    int ground=floorBelow(h->pos[0],h->pos[1]+600,h->pos[2]); if(ground!=NO_FLOOR&&h->pos[1]<ground+250){ h->pos[1]=ground+250; h->vel[1]=h->vel[1]<-60?-h->vel[1]/3:0; h->vel[0]-=h->vel[0]/8; h->vel[2]-=h->vel[2]/8; }
    for(int f=0;f<fighterCount;f++){ Fighter *p=&fighters[f]; if(p->out) continue;
      for(int n=3;n<7;n++){ const Node *m=&nodes[f*BODY+n]; if(absolute(m->pos[0]-h->pos[0])+absolute(m->pos[1]-h->pos[1])+absolute(m->pos[2]-h->pos[2])>1100) continue;
        if(n<5&&p->grab[n-3]!=-1&&!p->wearing){ p->wearing=h->type; h->type=0; } else if(n>=5){ h->vel[0]=(m->pos[0]-m->prev[0])*2; h->vel[2]=(m->pos[2]-m->prev[2])*2; h->vel[1]=120; } break; } if(!h->type) break; } } }
static void slamCheck(void){ for(int f=0;f<fighterCount;f++){ Fighter *p=&fighters[f]; if(p->out||!p->thrown) continue; p->thrown--;
    for(int n=0;n<3;n++){ const Node *m=&nodes[f*BODY+n]; if(m->prev[1]-m->pos[1]<170||floorBelow(m->pos[0],m->pos[1],m->pos[2])<m->pos[1]-m->radius-500) continue;
      for(int i=0;i<4;i++) if(!waves[i].life){ for(int k=0;k<3;k++) waves[i].pos[k]=m->pos[k]; waves[i].pos[1]-=m->radius-60; waves[i].life=18; break; }
      spawnDust(m->pos); soundEvents|=SFX_SLAM; shake=10; hitStop=3; p->thrown=0; p->stability-=45; p->stun=40; dropHat(f,90,60); if(p->stability<=0&&!p->knockout) knockOut(f); break; } } }
static void spawnFighter(int f){ Fighter *p=&fighters[f]; int wins=p->wins, side=(f&1)?1:-1, rank=f>>1, spread=stages[level].spawn*ONE/10, x=side*(spread-rank*spread/5), z=(rank&1)?1500:0; *p=(Fighter){0}; p->wins=wins; p->stability=100; p->grip=600; p->wearing=hat[f]; looseHats[f].type=0; p->faceX=-side; p->grab[0]=p->grab[1]=-1;
  if(floorHeight(x,z)==NO_FLOOR) z=0; int ground=floorHeight(x,z); if(ground==NO_FLOOR) ground=0; ground+=rank*1800;
  for(int n=0;n<BODY;n++) place(f*BODY+n,x+(n==3?-1500:n==4?1500:n==5?-700:n==6?700:0),ground+(n==0?6200:n==1?4900:n==2?3200:n<5?3500:1200),z,radius[n]); }
static void removeFighter(int f){ fighters[f].out=1; fighters[f].grab[0]=fighters[f].grab[1]=-1; for(int n=0;n<BODY;n++){ Node *m=&nodes[f*BODY+n]; m->ghost=m->pinned=1; } }
void resetRound(void){ resetSimulation(); resetLevel(); soundEvents|=SFX_BELL; countdown=botEnabled?STEP_FRAMES*4:0; fighterCount=screenState==STATE_PLAY?1+opponents:2;
  int used=1<<colorIndex[0]; for(int f=1;f<MAX_FIGHTERS;f++){ while(used>>colorIndex[f]&1) colorIndex[f]=(colorIndex[f]+1)%8; used|=1<<colorIndex[f]; }
  for(int f=2;f<MAX_FIGHTERS;f++){ hat[f]=(f*3)%9; outfit[f]=f%5; }
  for(int f=0;f<MAX_FIGHTERS;f++){ spawnFighter(f); if(f>=fighterCount) removeFighter(f); }
  int ring=stages[level].hazard==ROPES, ground=floorHeight(0,-2500)+0*(hillX=floorHeight(0,0)==NO_FLOOR?stages[level].spawn*ONE/10:0);
  place(PROP_START,0,ground==NO_FLOOR?3000:ground+900,-2500,900); place(PROP_START+1,0,9000,2500,900); for(int i=2;i<4;i++) place(PROP_START+i,i==2?-2500:2500,12000,0,700);
  for(int i=0;i<4;i++){ Node *m=&nodes[POST_START+i]; place(POST_START+i,(i&1)?ringHalf-600:600-ringHalf,1800,(i&2)?ringHalf-600:600-ringHalf,600); m->pinned=1; m->health=ring?3:0; m->ghost=!ring; } }
static void bounceRopes(Node *m){ if(m->ghost||m->pos[1]<600||m->pos[1]>4200) return; int limit=ringHalf-600; if(stages[level].hazard!=ROPES) return;
  for(int side=0;side<3;side++){ int axis=side?0:2, sign=side==2?1:-1; int postA=POST_START+(side==2?1:0), postB=POST_START+(side==0?1:side==1?2:3);
    int over=m->pos[axis]*sign-limit; if(!ropeHealth[side]) continue;
    if(over>0&&over<900&&(m->pos[axis]-m->prev[axis])*sign>260){ if(!--ropeHealth[side]) soundEvents|=SFX_BREAK; }
    if(over>0&&over<900&&nodes[postA].health&&nodes[postB].health){ m->pos[axis]-=sign*over; m->prev[axis]=m->pos[axis]+sign*(over>>1); } } }
static void collide(void){ for(int a=0;a<NODES;a++) for(int b=a+1;b<NODES;b++){ if(a<PROP_START&&b<PROP_START&&a/BODY==b/BODY) continue; if(nodes[a].ghost||nodes[b].ghost) continue;
    int r=nodes[a].radius+nodes[b].radius; if(absolute(nodes[a].pos[0]-nodes[b].pos[0])<r&&absolute(nodes[a].pos[1]-nodes[b].pos[1])<r&&absolute(nodes[a].pos[2]-nodes[b].pos[2])<r&&distanceBetween(a,b)<r) constrain(a,b,r,160); } }
static void hazards(void){ int wind=gustForce(), kind=stages[level].hazard;
  for(int i=0;i<NODES;i++){ Node *m=&nodes[i]; if(m->pinned||m->ghost) continue; if(wind) m->prev[0]-=wind;
    if(kind==TRAFFIC){ int dx=m->pos[0]-truckX(); if(absolute(dx)<2600&&m->pos[2]>-1000&&m->pos[2]<9500&&m->pos[1]<4200){ impulse(i,420,200,0); if(i<PROP_START&&i%BODY==1&&!fighters[i/BODY].knockout){ knockOut(i/BODY); dropHat(i/BODY,200,0); } } }
    if(kind==WATER&&m->pos[1]<-6000){ for(int k=0;k<3;k++) m->prev[k]+=(m->pos[k]-m->prev[k])>>3; m->pos[1]+=gravity+(m->pos[1]<-8000?8:-6); }
    for(int b=0;b<MAX_BOXES;b++){ int v[6]; if(stages[level].boxes[b].kind==SWING&&boxBounds(b,v)&&m->pos[0]>v[0]-600&&m->pos[0]<v[1]+600&&m->pos[1]>v[4]&&m->pos[1]<v[5]+600&&m->pos[2]>v[2]&&m->pos[2]<v[3]) impulse(i,((levelClock%240)<120)?30:-30,12,0); } } }
static int eliminated(int f){ Node *p=&nodes[f*BODY+2]; int kind=stages[level].hazard;
  if(kind==PIT&&absolute(p->pos[0])<4400&&absolute(p->pos[2])<6500&&p->pos[1]<-1500) return 1;
  if(kind==WATER&&nodes[f*BODY].pos[1]<-7500){ if(++fighters[f].breath>360) return 1; } else fighters[f].breath=0;
  return p->pos[1]<deathLine||p->pos[1]<-28000||(p->pos[1]<-16000&&kind!=WATER); }
static void crushCheck(void){ for(int c=PROP_START;c<POST_START;c++){ int speed=0; for(int k=0;k<3;k++) speed+=absolute(nodes[c].pos[k]-nodes[c].prev[k]);
    if(speed<260) continue; for(int f=0;f<fighterCount;f++) for(int n=0;n<2;n++) if(!fighters[f].out&&!fighters[f].knockout&&distanceBetween(c,f*BODY+n)<nodes[c].radius+radius[n]+300) knockOut(f); } }
void startMatch(void){ seed=seed*1664525u+1013904223u; if(!seed) seed=1; for(int i=0;i<MAX_FIGHTERS;i++) fighters[i].wins=0; screenState=STATE_PLAY; if(randomStage) level=(level+1)%STAGE_COUNT; resetRound(); }
void stepPhysics(void){ updateLevel();
  for(int i=0;i<NODES;i++){ Node *m=&nodes[i]; if(m->pinned||m->pos[1]<-29000&&m->ghost) continue; for(int k=0;k<3;k++){ int v=((m->pos[k]-m->prev[k])*246)>>8; if(v>900) v=900; if(v<-900) v=-900; m->prev[k]=m->pos[k]; m->pos[k]+=v-(k==1?gravity:0); } }
  hazards(); crushCheck(); updateHats(); slamCheck();
  for(int f=0;f<fighterCount;f++) if(!fighters[f].out) for(int n=0;n<BODY;n++){ Node *m=&nodes[f*BODY+n], *c=&nodes[f*BODY+1];
      if(absolute(m->pos[0]-c->pos[0])+absolute(m->pos[1]-c->pos[1])+absolute(m->pos[2]-c->pos[2])>9000) for(int k=0;k<3;k++) m->pos[k]=m->prev[k]=c->pos[k]; }
  for(int pass=0;pass<4;pass++){
    for(int f=0;f<fighterCount;f++){ if(fighters[f].out) continue; int b=f*BODY; for(int l=0;l<6;l++) constrain(b+limbA[l],b+limbB[l],limbLength[l],210); constrain(b,b+2,2950,40);
      for(int h=0;h<2;h++){ int g=fighters[f].grab[h], hand=b+3+h; nodes[hand].pinned=g==LEDGE; if(g==LEDGE) for(int k=0;k<3;k++) nodes[hand].prev[k]=nodes[hand].pos[k]; else if(g>=0) constrain(hand,g,400,220); } }
    collide();
    for(int i=0;i<NODES;i++){ Node *m=&nodes[i]; if(m->ghost||m->pinned) continue; bounceRopes(m);
      int before=m->prev[1]-m->pos[1]; if(i<PROP_START&&i%BODY<2&&before>260&&floorBelow(m->pos[0],m->pos[1]+600,m->pos[2])>m->pos[1]-m->radius){ shake=6; soundEvents|=SFX_LAND; spawnDust(m->pos); }
      collideStage(m);
      for(int k=0;k<3;k++){ if(m->pos[k]>90000) m->pos[k]=90000; if(m->pos[k]<-90000) m->pos[k]=-90000; } } }
  for(int i=0;i<16;i++) if(particles[i].life){ Particle *p=&particles[i]; p->life--; p->vel[1]-=12; for(int k=0;k<3;k++) p->pos[k]+=p->vel[k]; }
  for(int i=PROP_START;i<POST_START;i++) if(nodes[i].pos[1]<-16000) place(i,0,12000,(i&1)?2500:-2500,900);
  for(int f=0;f<fighterCount;f++){ if(!roundOver&&fighters[f].out==2&&bombTimer<60){ soundEvents|=SFX_FALL; removeFighter(f); int alive=0,last=0; for(int i=0;i<fighterCount;i++) if(!fighters[i].out){ alive++; last=i; } if(alive<2){ roundOver=100; roundWinner=last; return; } bombTimer=900; }
    if(!roundOver&&!fighters[f].out&&eliminated(f)){ if(gameMode==MODE_KING&&screenState==STATE_PLAY){ int score=hillScore[f]; spawnFighter(f); hillScore[f]=score; soundEvents|=SFX_FALL; continue; }
    if(screenState!=STATE_PLAY){ spawnFighter(f); continue; }
    soundEvents|=SFX_FALL; spawnDust(nodes[f*BODY+2].pos); shake=12; removeFighter(f);
    int alive=0, last=0; for(int i=0;i<fighterCount;i++) if(!fighters[i].out){ alive++; last=i; }
    if(alive>1) continue;
    roundOver=100; roundWinner=last; return; } } }
