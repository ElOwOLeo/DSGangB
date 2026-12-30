#include "game.h"
static int ticks[MAX_FIGHTERS], holds[MAX_FIGHTERS];
void resetBots(void){ for(int i=0;i<MAX_FIGHTERS;i++) ticks[i]=holds[i]=0; }
int botKeys(int who){ int tick=++ticks[who], hold=holds[who]; Fighter *me=&fighters[who]; Node *self=&nodes[who*BODY+2], *foe;
  int target=who?0:1, best=1<<30; for(int o=0;o<fighterCount;o++) if(o!=who&&!fighters[o].out){ int d=absolute(nodes[o*BODY+2].pos[0]-self->pos[0])+absolute(nodes[o*BODY+2].pos[2]-self->pos[2]); if(d<best){ best=d; target=o; } }
  foe=&nodes[target*BODY+2];
  if(me->knockout) return (tick&15)?0:JUMP;
  int keys=0, dx=foe->pos[0]-self->pos[0], dz=foe->pos[2]-self->pos[2];
  int x=self->pos[0], z=self->pos[2];
  int edge=floorHeight(x+2200,z)==NO_FLOOR||floorHeight(x-2200,z)==NO_FLOOR||floorHeight(x,z+2200)==NO_FLOOR||floorHeight(x,z-2200)==NO_FLOOR;
  if(me->grab[0]==LEDGE||me->grab[1]==LEDGE) return GRAB_L|GRAB_R|((tick&31)?0:JUMP);
  if(edge&&!hold){ dx=-self->pos[0]; dz=-self->pos[2]; }
  if(gameMode==MODE_KING&&absolute(x-hillX)+absolute(z)>3000&&best>3500){ dx=hillX-x; dz=-z; }
  if(gameMode==MODE_BOMB&&bombHolder!=who){ dx=x-nodes[bombHolder*BODY+2].pos[0]; dz=z-nodes[bombHolder*BODY+2].pos[2]; if(edge){ dx=-x; dz=-z; } hold=0; }
  if(dx>1500) keys|=PAD_RIGHT; if(dx<-1500) keys|=PAD_LEFT; if(dz>1500) keys|=PAD_DOWN; if(dz<-1500) keys|=PAD_UP;
  if(distanceBetween(who*BODY+2,target*BODY+2)<4500){ if(fighters[target].knockout&&hold<=0) hold=150; if(!(tick&31)) keys|=(tick&32)?PUNCH_L:PUNCH_R; if(!(tick&255)) hold=100; }
  if(hold>0){ hold--; keys|=GRAB_L|GRAB_R|LIFT; if(me->grab[0]>=0||me->grab[1]>=0){ keys&=~15; keys|=self->pos[0]>0?PAD_RIGHT:PAD_LEFT; if(edge) hold=0; } }
  if(stages[level].hazard==PIT&&absolute(x+dx/8)<3500&&absolute(z)<3500) keys|=JUMP;
  holds[who]=hold; return keys; }
