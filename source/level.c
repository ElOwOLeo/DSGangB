#include "game.h"
#define B(x,z,w,d,t,b) {x,z,w,d,t,b,SOLID}
#define T(v) ((v)*ONE/10)
const StageDef stages[STAGE_COUNT]={
 {"MINI RING",ROPES,0,11,{B(0,0,20,20,0,-14)}},
 {"BEAM",0,0,11,{B(0,0,55,7,0,-6)}},
 {"PILLAR",0,0,10,{B(0,0,22,12,0,-60),B(0,0,12,22,0,-60)}},
 {"ELEVATORS",CABLES,0,30,{{0}}},
 {"RING PRO",ROPES,0,20,{B(0,0,34,34,0,-14),B(-34,-34,4,4,30,0),B(34,-34,4,4,30,0),B(-34,34,4,4,30,0),B(34,34,4,4,30,0)}},
 {"ROOFTOP",WIND,0,22,{B(-26,0,26,20,0,-60),B(26,0,26,20,14,-60),B(0,-8,3,10,26,14)}},
 {"FACTORY",PIT,0,33,{B(-33,0,22,30,0,-10),B(33,0,22,30,0,-10),B(0,-23,11,7,0,-10),B(0,23,11,7,0,-10)}},
 {"BLEACHERS",0,0,16,{B(0,14,45,12,0,-10),B(0,-4,45,6,12,-10),B(0,-16,45,6,24,-10)}},
 {"BROKEN BRIDGE",BRIDGE,0,35,{B(-35,0,17,22,0,-12),B(35,0,17,22,0,-12),B(-50,0,2,22,9,0),B(50,0,2,22,9,0)}},
 {"CONTAINER",CRANE,0,18,{{0}}},
 {"PENDULUM",0,0,22,{B(0,0,40,24,0,-10),{0,0,3,12,14,3,SWING}}},
 {"ICE",0,1,18,{B(0,0,40,30,0,-12)}},
 {"TWIN ROOFS",0,0,40,{B(-40,0,27,30,0,-60),B(40,0,27,30,0,-60),B(-40,-22,8,6,14,0),B(40,22,8,6,14,0)}},
 {"TOWER",0,0,35,{B(0,0,65,35,0,-14),B(0,0,11,11,30,0),B(-18,0,6,8,14,0),B(18,0,6,8,14,0)}},
 {"PLANT",PIT,0,45,{B(-45,0,22,35,0,-12),B(45,0,22,35,0,-12),B(0,0,11,35,0,-12),B(-45,-22,14,6,16,0),B(45,20,14,6,16,0),B(0,0,9,9,20,0)}},
 {"DOCK POOL",WATER,0,48,{B(-48,0,20,30,0,-60),B(48,0,20,30,0,-60),B(0,-28,28,3,-8,-60),B(0,0,8,8,-14,-20)}} ,{"MEGA CITY",0,0,60,{B(-90,0,45,50,0,-30),B(0,0,35,50,10,-30),B(90,0,45,50,0,-30),B(0,0,10,10,40,10),B(-110,-30,12,12,25,0),B(110,30,12,12,25,0)}},
 {"FORTRESS",0,0,50,{B(0,0,130,80,0,-20),B(0,0,30,30,20,0),B(0,0,12,12,45,20),B(-90,-50,10,10,30,0),B(90,-50,10,10,30,0),B(-90,50,10,10,30,0),B(90,50,10,10,30,0)}},
 {"ISLANDS",WATER,0,75,{B(-75,0,35,40,0,-60),B(75,0,35,40,0,-60),B(0,0,22,22,0,-60),B(-31,0,9,5,-4,-10),B(31,0,9,5,-4,-10),B(0,-55,30,18,6,-60),B(0,55,30,18,6,-60)}},
 {"HIGHWAY",TRAFFIC,0,70,{B(-95,0,40,22,0,-10),B(0,0,45,22,0,-10),B(95,0,40,22,0,-10),B(-25,-8,10,7,12,0),B(30,8,14,7,16,0),B(100,-6,8,8,12,0)}}
};

Lift lifts[2];
int planks=63, plankStress[6], bridgeStress, liftCount, cableHealth[8], ringHalf, ropeHealth[3], glassHealth[8];
static int triangle(int t,int period){ int p=t%period, half=period>>1; return p<half?p:period-p; }
static int plank(const Lift *l,int x){ int i=(x-l->x+l->halfX)*6/(2*l->halfX); return i<0?0:i>5?5:i; }
static int inside(const Lift *l,int x,int z){ return (stages[level].hazard!=BRIDGE||(planks>>plank(l,x)&1))&& absolute(x-l->x)<l->halfX&&absolute(z)<l->halfZ; }
int liftSurface(int i,int x,int z){ const Lift *l=&lifts[i]; int u=(x-l->x+l->halfX)*128/l->halfX, v=(z+l->halfZ)*128/l->halfZ;
  u=u<0?0:u>256?256:u; v=v<0?0:v>256?256:v;
  return l->base+(((l->off[0]*(256-u)+l->off[1]*u)>>8)*(256-v)+((l->off[2]*(256-u)+l->off[3]*u)>>8)*v>>8); }
int cableX(int i){ const Lift *l=&lifts[i>>2]; return l->x+((i&1)?l->halfX:-l->halfX); }
int cableZ(int i){ return (i&2)?lifts[i>>2].halfZ:-lifts[i>>2].halfZ; }
int boxBounds(int i,int *out){ const Box *b=&stages[level].boxes[i]; if(!b->halfX) return 0; int dx=b->kind==SWING?(triangle(levelClock,240)-60)*T(30)/60:0;
  out[0]=T(b->x-b->halfX)+dx; out[1]=T(b->x+b->halfX)+dx; out[2]=T(b->z-b->halfZ); out[3]=T(b->z+b->halfZ); out[4]=T(b->bottom); out[5]=T(b->top); return 1; }
int floorBelow(int x,int y,int z){ int best=NO_FLOOR, v[6]; for(int i=0;i<MAX_BOXES;i++) if(boxBounds(i,v)&&x>v[0]&&x<v[1]&&z>v[2]&&z<v[3]&&v[5]<=y&&v[5]>best) best=v[5];
  for(int i=0;i<liftCount;i++) if(inside(&lifts[i],x,z)){ int h=liftSurface(i,x,z); if(h<=y&&h>best&&h>-20000) best=h; } return best; }
int floorHeight(int x,int z){ return floorBelow(x,30000,z); }
void resetLevel(void){ int kind=stages[level].hazard; levelClock=0; for(int i=0;i<3;i++) ropeHealth[i]=4; for(int i=0;i<8;i++){ cableHealth[i]=3; glassHealth[i]=kind==CABLES?3:0; }
  ringHalf=T(stages[level].boxes[0].halfX); liftCount=kind==CABLES?2:(kind==CRANE||kind==BRIDGE)?1:0; bridgeStress=0; planks=63; for(int i=0;i<6;i++) plankStress[i]=0; if(kind==BRIDGE) for(int i=0;i<8;i++) cableHealth[i]=0;
  for(int i=0;i<2;i++){ lifts[i]=(Lift){0}; lifts[i].x=kind==CRANE?0:(i?12500:-12500); lifts[i].halfX=kind==CRANE?17000:9000; lifts[i].halfZ=kind==CRANE?9000:9500; if(kind==BRIDGE){ lifts[i].x=0; lifts[i].halfX=7600; lifts[i].halfZ=2400; } } }
int truckX(void){ return (levelClock%600)*300-90000; }
void updateLevel(void){ levelClock++; int kind=stages[level].hazard;
  for(int i=0;i<liftCount;i++){ Lift *l=&lifts[i]; int load[4]={0}, broken=0;
    if(kind==CABLES){ int wave=triangle(levelClock,600)*16-2400; l->base=i?-wave:wave; }
    for(int c=0;c<4;c++) if(!cableHealth[i*4+c]) broken++;
    for(int f=0;f<fighterCount;f++){ const Node *p=&nodes[f*BODY+2]; if(fighters[f].out||!inside(l,p->pos[0],p->pos[2])||absolute(p->pos[1]-liftSurface(i,p->pos[0],p->pos[2]))>6000) continue;
      if(kind==BRIDGE){ int k=plank(l,p->pos[0]); if(++plankStress[k]>420&&(planks>>k&1)){ planks&=~(1<<k); soundEvents|=SFX_BREAK; spawnDust(p->pos); } }
      load[(p->pos[0]>l->x)+(p->pos[2]>0?2:0)]+=kind==CRANE?500:250; }
    for(int c=0;c<4;c++){ if(kind==BRIDGE){ if(bridgeStress>2400) l->vel[c]-=5; else { bridgeStress+=load[c]>0; l->vel[c]+=(-load[c]*4-l->off[c])>>7; l->vel[c]-=l->vel[c]>>4; } } else if(broken==4){ l->vel[c]-=5; } else { int target=cableHealth[i*4+c]?-load[c]:-(2500+1500*broken)-load[c]*2;
          l->vel[c]+=(target-l->off[c])>>7; l->vel[c]-=l->vel[c]>>4; }
      l->off[c]+=l->vel[c]; if(l->off[c]<-24000){ l->off[c]=-24000; l->vel[c]=0; } } } }
static void glassWall(Node *m,int i,int side){ const Lift *l=&lifts[i]; int axis=side<2?0:2, sign=(side&1)?1:-1;
  int wall=axis?sign*l->halfZ:l->x+sign*l->halfX, other=axis?absolute(m->pos[0]-l->x)<l->halfX:absolute(m->pos[2])<l->halfZ, h=liftSurface(i,m->pos[0],m->pos[2]);
  if(!glassHealth[i*4+side]||!other||m->pos[1]<h||m->pos[1]>h+4500||absolute(m->pos[axis]-wall)>=m->radius) return;
  m->pos[axis]=wall+(m->prev[axis]<wall?-m->radius:m->radius); }
void collideStage(Node *m){ int v[6], r=m->radius;
  for(int i=0;i<liftCount;i++){ const Lift *l=&lifts[i]; int x=m->pos[0], z=m->pos[2];
    if(inside(l,x,z)){ int h=liftSurface(i,x,z); if(h>-20000&&m->pos[1]<h+r&&m->prev[1]>=h-1500){ m->pos[1]=h+r; m->prev[0]+=(x-m->prev[0])>>4; m->prev[2]+=(z-m->prev[2])>>4;
          m->prev[0]-=(liftSurface(i,x-600,z)-liftSurface(i,x+600,z))>>6; m->prev[2]-=(liftSurface(i,x,z-600)-liftSurface(i,x,z+600))>>6; } }
    for(int s=0;s<4;s++) glassWall(m,i,s); }
  for(int i=0;i<MAX_BOXES;i++){ if(!boxBounds(i,v)) continue; int x=m->pos[0], y=m->pos[1], z=m->pos[2];
    if(x<=v[0]-r||x>=v[1]+r||z<=v[2]-r||z>=v[3]+r||y>=v[5]+r||y<=v[4]-r) continue;
    if(m->prev[1]>=v[5]+r-350&&x>v[0]&&x<v[1]&&z>v[2]&&z<v[3]){ m->pos[1]=v[5]+r; int grip=(stages[level].slippery||eventKind==2)?7:3; m->prev[0]+=(x-m->prev[0])>>grip; m->prev[2]+=(z-m->prev[2])>>grip; continue; }
    int push[5]={x-(v[0]-r),v[1]+r-x,z-(v[2]-r),v[3]+r-z,v[5]+r-y}, best=0; for(int k=1;k<5;k++) if(push[k]<push[best]) best=k;
    if(best==0) m->pos[0]=v[0]-r; if(best==1) m->pos[0]=v[1]+r; if(best==2) m->pos[2]=v[2]-r; if(best==3) m->pos[2]=v[3]+r; if(best==4) m->pos[1]=v[5]+r; } }
int climbTop(const int *p){ int v[6]; for(int i=0;i<liftCount*4;i++) if(cableHealth[i]&&absolute(p[0]-cableX(i))<1100&&absolute(p[2]-cableZ(i))<1100&&p[1]<9500) return 9000;
  for(int i=0;i<MAX_BOXES;i++){ if(!boxBounds(i,v)) continue; if(p[0]<v[0]-900||p[0]>v[1]+900||p[2]<v[2]-900||p[2]>v[3]+900||p[1]<v[4]-600||p[1]>v[5]+900) continue;
    if(!(p[0]>v[0]+700&&p[0]<v[1]-700&&p[2]>v[2]+700&&p[2]<v[3]-700)) return v[5]+300; }
  for(int i=0;i<liftCount;i++){ const Lift *l=&lifts[i]; int h=liftSurface(i,p[0],p[2]); if(absolute(p[0]-l->x)<l->halfX+900&&absolute(p[2])<l->halfZ+900&&!inside(l,p[0],p[2])&&absolute(p[1]-h)<1500) return h+300; }
  return NO_FLOOR; }
void damageScenery(const int *at){
  for(int i=0;i<liftCount*4;i++) if(cableHealth[i]&&absolute(at[0]-cableX(i))<1300&&absolute(at[2]-cableZ(i))<1300){ soundEvents|=--cableHealth[i]?SFX_HIT:SFX_BREAK; spawnDust(at); return; }
  for(int i=0;i<liftCount;i++) for(int s=0;s<4;s++){ const Lift *l=&lifts[i]; int near=s<2?absolute(at[0]-l->x-((s&1)?l->halfX:-l->halfX))<1400&&absolute(at[2])<l->halfZ:absolute(at[2]-((s&1)?l->halfZ:-l->halfZ))<1400&&absolute(at[0]-l->x)<l->halfX;
      if(near&&glassHealth[i*4+s]){ soundEvents|=--glassHealth[i*4+s]?SFX_HIT:SFX_BREAK; spawnDust(at); return; } } }
int gustForce(void){ int t=levelClock%420; return (stages[level].hazard==WIND&&t>270)?(((levelClock/420)&1)?-7:7):0; }
