#include <nds.h>
#include "game.h"
#include "render.h"
#include "scenery.h"
#include "net.h"
#include "font.h"
static int camera[3];
static const int sine[8]={0,500,707,500,0,-500,-707,-500};
void vertex(int x,int y,int z){ GFX_VERTEX16=((x>>1)&0xFFFF)|((y>>1)<<16); GFX_VERTEX16=(z>>1)&0xFFFF; }
int shade(int color,int light){ return (((color&31)*light)>>3)|(((((color>>5)&31)*light)>>3)<<5)|(((((color>>10)&31)*light)>>3)<<10); }
void solid(int v[8][3],int color){ static const int face[6][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}}; static const int light[6]={5,5,3,8,6,4};
  for(int f=0;f<6;f++){ GFX_COLOR=shade(color,light[f]); for(int i=0;i<4;i++){ int *p=v[face[f][i]]; vertex(p[0],p[1],p[2]); } } }
void box(int x,int y,int z,int w,int h,int d,int color){ int v[8][3]; for(int i=0;i<8;i++){ v[i][0]=x+((i&1)?w:-w); v[i][1]=y+((i&2)?h:-h); v[i][2]=z+((i&4)?d:-d); } solid(v,color); }
static void beam(const int *a,const int *b,int width,int color){ int v[8][3], dx=absolute(b[0]-a[0]), dy=absolute(b[1]-a[1]), dz=absolute(b[2]-a[2]), main=dy>=dx&&dy>=dz?1:dx>=dz?0:2;
  for(int i=0;i<8;i++){ const int *end=(i&4)?b:a; int u=(i&1)?width:-width, t=(i&2)?width:-width;
    v[i][0]=end[0]+(main==0?0:u); v[i][1]=end[1]+(main==0?u:main==2?t:0); v[i][2]=end[2]+(main==2?0:t); } solid(v,color); }
static const int ringX[8]={1000,707,0,-707,-1000,-707,0,707};
static void band(int x,int y0,int y1,int z,int r0,int r1,int color){ static const int light[8]={6,5,4,4,5,7,8,8}; int step=fighterCount>3?2:1;
  for(int i=0;i<8;i+=step){ int j=(i+step)&7; GFX_COLOR=shade(color,light[i]); vertex(x+ringX[i]*r0/1000,y0,z+ringX[(i+6)&7]*r0/1000); vertex(x+ringX[j]*r0/1000,y0,z+ringX[(j+6)&7]*r0/1000);
    vertex(x+ringX[j]*r1/1000,y1,z+ringX[(j+6)&7]*r1/1000); vertex(x+ringX[i]*r1/1000,y1,z+ringX[(i+6)&7]*r1/1000); } }
static void ball(const int *p,int r,int color){ int x=p[0], y=p[1], z=p[2];
  if(r<600){ band(x,y-r,y,z,r*4/10,r,shade(color,6)); band(x,y,y+r,z,r,r*4/10,color); return; }
  band(x,y-r,y-r/2,z,r*5/10,r*92/100,shade(color,6)); band(x,y-r/2,y,z,r*92/100,r,shade(color,7)); band(x,y,y+r*6/10,z,r,r*85/100,color); band(x,y+r*6/10,y+r,z,r*85/100,r*4/10,color); }
void tube(const int *a,const int *b,int width,int color){ int dx=absolute(b[0]-a[0]), dy=absolute(b[1]-a[1]), dz=absolute(b[2]-a[2]), m=dy>=dx&&dy>=dz?1:dx>=dz?0:2, u=m==0?1:0, v=m==2?1:2; static const int light[6]={8,7,5,4,5,7};
  static const int cx[6]={1000,500,-500,-1000,-500,500}, cy[6]={0,866,866,0,-866,-866};
  for(int i=0;i<6;i++){ GFX_COLOR=shade(color,light[i]); for(int k=0;k<4;k++){ int n=(i+(k==1||k==2))%6; const int *e=k<2?a:b; int p[3]={e[0],e[1],e[2]}; p[u]+=cx[n]*width/1000; p[v]+=cy[n]*width/1000; vertex(p[0],p[1],p[2]); } } }
static const unsigned short palette[8]={0x7E83,0x10BF,0x1FE4,0x03FF,0x6A1F,0x7C92,0x021F,0x77BD};
static void drawHat(int h,int x,int y,int z,int faceX,int fz,int color){
  if(h==1){ band(x,y+500,y+1100,z,950,400,shade(color,4)); box(x+faceX*900,y+600,z+fz*900,450,80,450,shade(color,4)); }
  if(h==2){ band(x,y+850,y+1250,z,650,650,RGB15(31,27,0)); for(int s=-1;s<2;s++) box(x+s*450,y+1450,z,130,220,130,RGB15(31,27,0)); }
  if(h==3){ band(x,y+200,y+800,z,1060,900,RGB15(21,22,24)); band(x,y+800,y+1150,z,900,0,RGB15(25,26,28)); }
  if(h==4) box(x+faceX*960,y+220,z+fz*960,faceX?100:700,240,faceX?700:100,RGB15(2,2,3));
  if(h==5) for(int s=-2;s<3;s++) box(x+faceX*s*330,y+1200-absolute(s)*120,z+fz*s*330,130,380,130,RGB15(31,8,20));
  if(h==6){ int top[3]={x,y+1000,z}; ball(top,900,RGB15(7,4,2)); }
  if(h==7) for(int s=-1;s<2;s+=2){ box(x+s*600,y+950,z,200,300,200,RGB15(30,28,22)); box(x+s*800,y+1350,z,110,200,110,RGB15(30,28,22)); }
  if(h==8){ box(x,y+1050,z,1000,90,150,RGB15(5,5,6)); for(int s=-1;s<2;s+=2) box(x+s*1020,y,z,220,420,420,RGB15(3,25,28)); }
}
static int tail[MAX_FIGHTERS][3], before[MAX_FIGHTERS][3];
static void drawCostume(int who,const int *head,const int *chest,const int *pelvis,int fz,int color){ Fighter *f=&fighters[who]; int suit=outfit[who], fx=f->faceX, x=head[0], y=head[1], z=head[2];
  if(suit==3){ int anchor[3]={chest[0]-fx*1000,chest[1]+500,chest[2]-fz*1000}; int *t=tail[who], *p=before[who];
    if(absolute(t[0]-anchor[0])+absolute(t[1]-anchor[1])+absolute(t[2]-anchor[2])>9000) for(int k=0;k<3;k++) t[k]=p[k]=anchor[k];
    for(int k=0;k<3;k++){ int v=(t[k]-p[k])*7/8; p[k]=t[k]; t[k]+=v-(k==1?40:0); }
    for(int k=0;k<3;k++){ int d=t[k]-anchor[k]; if(d>1900) t[k]=anchor[k]+1900; if(d<-1900) t[k]=anchor[k]-1900; }
    for(int s=-1;s<2;s++){ int a[3]={anchor[0]+(fx?0:s*450),anchor[1],anchor[2]+(fx?s*450:0)}, e[3]={t[0]+(fx?0:s*700),t[1],t[2]+(fx?s*700:0)}; tube(a,e,260,RGB15(27,2,4)); } }
  if(suit==5){ for(int s=-1;s<2;s++) box(x+fx*s*260,y+1050-absolute(s)*100,z+fz*s*260,160,250,160,RGB15(31,3,3)); box(x+fx*1100,y-80,z+fz*1100,fx?300:200,140,fx?200:300,RGB15(31,20,0)); }
  if(suit==6){ for(int i=0;i<4;i++) box(chest[0]-fx*(1000+i*80),chest[1]+300+i*260,chest[2]-fz*(1000+i*80),fx?330-i*80:80,140,fx?80:330-i*80,RGB15(14,17,20));
    for(int i=-2;i<3;i++) box(x+fx*900+(fx?0:i*230),y+560,z+fz*900+(fx?i*230:0),90,110,90,RGB15(31,31,31)); }
  if(suit==7){ band(x,y+250,y+560,z,975,940,RGB15(31,28,0)); band(pelvis[0],pelvis[1]+250,pelvis[1]+620,pelvis[2],950,950,RGB15(31,27,0)); box(x+fx*990,y+420,z+fz*990,150,330,150,RGB15(31,31,31)); }
  if(suit==8){ box(chest[0]+fx*1030,chest[1]+450,chest[2]+fz*1030,200,150,200,RGB15(31,3,3)); box(chest[0]+fx*1040,chest[1]-250,chest[2]+fz*1040,fx?60:190,600,fx?190:60,RGB15(31,3,3)); } }
static void drawFighter(int who){ int b=who*BODY; Fighter *f=&fighters[who]; if(f->out) return; int color=palette[colorIndex[who]]; if(f->stun&4) color=RGB15(31,28,4);
  int shiver=(f->grip<150&&(levelClock&2))?120:0; const int moved[3]={nodes[b].pos[0]+shiver,nodes[b].pos[1],nodes[b].pos[2]}; const int *head=moved, *chest=nodes[b+1].pos, *pelvis=nodes[b+2].pos; int suit=outfit[who];
  int shirt=suit==1?RGB15(5,5,7):suit==5?RGB15(31,31,28):suit==6?RGB15(14,17,20):color, legs=suit==5?RGB15(31,21,0):suit==6?RGB15(14,17,20):suit==2?RGB15(5,9,22):suit==1?RGB15(4,4,6):shade(color,6);
  tube(pelvis,chest,900,shirt); tube(chest,head,450,color); ball(chest,1000,shirt); ball(pelvis,920,suit==2?legs:shirt);
  for(int n=3;n<5;n++){ tube(chest,nodes[b+n].pos,390,shirt); ball(nodes[b+n].pos,470,color); }
  for(int n=5;n<7;n++){ tube(pelvis,nodes[b+n].pos,520,legs); ball(nodes[b+n].pos,470,shade(legs,6)); }
  int fz=f->faceZ?f->faceZ:f->faceX?0:1, front=chest[2]+fz*900, fx=chest[0]+f->faceX*900;
  if(suit==1) box(fx,chest[1]-100,front,f->faceX?60:150,600,f->faceX?150:60,RGB15(30,3,3));
  if(suit==4) for(int s=-1;s<2;s+=2) band(chest[0],chest[1]+s*300-120,chest[1]+s*300+120,chest[2],900,900,RGB15(31,31,31));
  ball(head,eventKind==3?1600:950,color);
  int scared=chest[1]<-3000; for(int o=0;o<fighterCount;o++) for(int k=0;k<2;k++) if(fighters[o].grab[k]>=b&&fighters[o].grab[k]<b+BODY) scared=1;
  if(f->knockout||f->flop) for(int s=-1;s<2;s+=2) for(int d=-1;d<2;d++){ int x=head[0]+f->faceX*950+(f->faceX?0:s*320+d*120), z=head[2]+fz*950+(f->faceX?s*320+d*120:0); box(x,head[1]+200+d*140,z,60,60,60,0); if(d) box(x,head[1]+200-d*140,z,60,60,60,0); }
  if(f->punch[0]||f->punch[1]) for(int s=-1;s<2;s+=2) box(head[0]+f->faceX*950+(f->faceX?0:s*300),head[1]+520,head[2]+fz*950+(f->faceX?s*300:0),f->faceX?60:220,60,f->faceX?220:60,0);
  if(((levelClock+who*37)%110>6||scared)&&!f->knockout&&!f->flop) for(int s=-1;s<2;s+=2){ int x=head[0]+f->faceX*920+(f->faceX?0:s*320), z=head[2]+fz*920+(f->faceX?s*320:0); box(x,head[1]+200,z,scared?230:170,scared?330:230,scared?230:170,RGB15(31,31,31)); box(x+f->faceX*150,head[1]+200,z+fz*150,80,110,80,0); }
  if(f->punch[0]||f->punch[1]||f->knockout) box(head[0]+f->faceX*930,head[1]-350,head[2]+fz*930,200,180,200,RGB15(8,0,0));
  int x=head[0], y=head[1], z=head[2], h=f->wearing; drawCostume(who,head,chest,pelvis,fz,color); drawHat(h,x,y,z,f->faceX,fz,color);
  for(int n=3;n<5;n++) if(f->punch[n-3]){ const Node *m=&nodes[b+n]; for(int t=1;t<4;t++){ int r=200-t*45; box(m->pos[0]-(m->pos[0]-m->prev[0])*t*2,m->pos[1]-(m->pos[1]-m->prev[1])*t*2,m->pos[2]-(m->pos[2]-m->prev[2])*t*2,r,r,r,RGB15(31,31,24)); } }
  if(gameMode==MODE_BOMB&&screenState==STATE_PLAY&&bombHolder==who){ int hot=bombTimer&(bombTimer>240?16:4); box(x,y+2100,z,520,520,520,hot?RGB15(31,4,2):RGB15(3,3,4)); box(x,y+2750,z,90,180,90,RGB15(31,28,0)); }
  if(f->knockout) for(int s=0;s<3;s++){ int a=((f->knockout>>2)+s*3)&7; box(x+sine[a]*2,y+1800,z+sine[(a+2)&7]*2,220,220,220,RGB15(31,31,0)); } }
void initRender(void){ videoSetMode(MODE_5_3D); vramSetBankA(VRAM_A_MAIN_BG); glInit(); glViewport(0,0,255,191); glClearColor(9,18,29,31); glClearDepth(0x7FFF);
  glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(50,256.0/192.0,0.5,40); glMatrixMode(GL_MODELVIEW); glPolyFmt(POLY_ALPHA(31)|POLY_CULL_NONE); initScenery(); }
static void letter(int x,int y,int z,int glyph){
  static const unsigned short shapes[10]={ 29647, 29671, 9367, 31087, 31599, 27566, 27565, 11245, 23421, 18727 };
  for(int i=0;i<15;i++) if(shapes[glyph]>>(14-i)&1) box(x+(i%3-1)*600,y-(i/3)*600,z,280,280,150,glyph>2?RGB15(8,31,8):RGB15(31,29,0)); }
static int hides(const int *v){ for(int f=0;f<fighterCount;f++){ const int *p=nodes[f*BODY+1].pos; if(!fighters[f].out&&p[2]<v[2]&&p[0]>v[0]-900&&p[0]<v[1]+900&&p[1]<v[5]-300&&p[1]>v[4]-6000) return 1; } return 0; }
static void drawScenery(void){ const StageDef *s=&stages[level]; int v[6];
  static const unsigned short tint[4]={0x4A52,0x2D7F,0x5E8C,0x3B3A};
  for(int i=0;i<MAX_BOXES;i++) if(s->boxes[i].kind!=GLASS&&boxBounds(i,v)){ int color=s->slippery?RGB15(25,30,31):s->boxes[i].kind==SWING?RGB15(31,6,2):tint[(level+i)&3];
    int h=(v[5]-v[4])>>1; if(hides(v)){ glEnd(); glPolyFmt(POLY_ALPHA(11)|POLY_CULL_NONE|POLY_ID(6+i)); glBegin(GL_QUADS); } box((v[0]+v[1])>>1,v[5]-h,(v[2]+v[3])>>1,(v[1]-v[0])>>1,h,(v[3]-v[2])>>1,color); glEnd(); applyAtmosphere(); glBegin(GL_QUADS); }
  for(int l=0;l<liftCount;l++){ const Lift *p=&lifts[l]; int q[8][3], crane=s->hazard==CRANE;
    for(int i=0;i<8;i++){ int x=p->x+((i&1)?p->halfX:-p->halfX), z=(i&4)?p->halfZ:-p->halfZ; q[i][0]=x; q[i][2]=z; q[i][1]=liftSurface(l,x,z)-((i&2)?0:crane?3500:900); }
    if(s->hazard==BRIDGE){ for(int k=0;k<6;k++) if(planks>>k&1){ int w=p->halfX/6, x=p->x-p->halfX+w*(2*k+1); box(x,liftSurface(l,x,0)-350,0,w-90,350,p->halfZ,plankStress[k]>280?RGB15(31,10,0):RGB15(17,10,4)); } } else
    solid(q,s->hazard==BRIDGE?RGB15(17,10,4):crane?(RGB15(27,9,3)):l?RGB15(30,18,3):RGB15(6,24,22));
    if(crane) for(int i=-3;i<4;i++) box(i*4500,liftSurface(l,i*4500,p->halfZ)-1750,p->halfZ+60,250,1500,40,RGB15(20,5,2));
    for(int c=0;s->hazard!=BRIDGE&&c<4;c++){ int i=l*4+c, a[3]={cableX(i),0,cableZ(i)}, top[3]={cableX(i),18000,cableZ(i)}; a[1]=liftSurface(l,a[0],a[2]); if(cableHealth[i]) tube(a,top,cableHealth[i]>1?70:45,cableHealth[i]>1?RGB15(3,3,4):RGB15(31,8,0)); else { top[1]=18000; a[1]=13000+(levelClock&31)*20; tube(a,top,60,RGB15(3,3,4)); } } }
  if(s->hazard==PIT){ box(0,-6000,0,4400,200,6400,RGB15(28,3,2)); for(int i=-1;i<2;i++) box(((levelClock&31)-16)*40,-5200,i*4000,3800,500,400,RGB15(18,19,20)); }
  if(s->hazard==WATER) box(0,-7600,0,11500,200,12500,RGB15(2,14,28));
  if(liftCount){ glEnd(); glPolyFmt(POLY_ALPHA(9)|POLY_CULL_NONE|POLY_ID(5)); glBegin(GL_QUADS);
    for(int i=0;i<liftCount*4;i++) if(glassHealth[i]){ const Lift *p=&lifts[i>>2]; int side=i&3, sign=(side&1)?1:-1, x=side<2?p->x+sign*p->halfX:p->x, z=side<2?0:sign*p->halfZ;
      box(x,liftSurface(i>>2,x,z)+2200,z,side<2?40:p->halfX,2200,side<2?p->halfZ:40,RGB15(14,28,31)); }
    glEnd(); applyAtmosphere(); glBegin(GL_QUADS); }
  }
static u8 *overlay;
static void pixel(int x,int y,int color){ if(x<0||x>255||y<0||y>191) return; u16 *p=(u16*)overlay+((y*256+x)>>1); *p=(x&1)?((*p&0x00FF)|(color<<8)):((*p&0xFF00)|color); }
static void drawNames(int c,int s,const int *m){ static char name[11]="P1";
  if(!overlay){ overlay=(u8*)bgGetGfxPtr(bgInit(3,BgType_Bmp8,BgSize_B8_256x256,0,0)); bgSetPriority(0,1); bgSetPriority(3,0); BG_PALETTE[1]=0x7FFF; dmaFillWords(0,overlay,65536);
    int n=0; for(int i=0;i<PersonalData->nameLen&&n<10;i++){ int ch=PersonalData->name[i]; if(ch>='a'&&ch<='z') ch-=32; if(ch>=32&&ch<=90) name[n++]=ch; } if(n) name[n]=0; }
  dmaFillWords(0,overlay,256*192); if(!showNames||screenState<=STATE_SETTINGS) return;
  for(int f=0;f<fighterCount;f++){ if(fighters[f].out) continue; const int *h=nodes[f*BODY].pos; int rx=h[0]-camera[0], rz=h[2]-camera[1], yc=cosLerp(cameraYaw), ys=sinLerp(cameraYaw); int hx=(((rx*yc+rz*ys)>>12)+camera[0])>>1, hy=(h[1]+1700)>>1, hz=(((rz*yc-rx*ys)>>12)+camera[1])>>1, x=hx+m[9], y=(int)(((long long)c*hy-(long long)s*hz)>>12)+m[10], z=(int)(((long long)s*hy+(long long)c*hz)>>12)+m[11];
    if(z>-2000) continue; const char *t=f==netSlot?name:(netState&&f<2)?(f?"P2":"P1"):(botEnabled?"CPU":"DUM"); int len=0; while(t[len]) len++;
    int sx=128+(int)((long long)x*206/-z)-len*3, sy=96-(int)((long long)y*206/-z)-8;
    for(int k=0;k<len;k++) for(int j=0;j<11;j++) for(int i=0;i<6;i++) if(font[t[k]-32][j]>>i&1) pixel(sx+k*6+i,sy+j,1); } }
static void drawExtras(void){
  for(int i=0;i<MAX_FIGHTERS;i++) if(looseHats[i].type&&looseHats[i].pos[1]>-30000) drawHat(looseHats[i].type,looseHats[i].pos[0],looseHats[i].pos[1]-850,looseHats[i].pos[2],0,1,palette[colorIndex[i]]);
  for(int i=0;i<4;i++) if(waves[i].life){ int r=(19-waves[i].life)*220; const int *p=waves[i].pos; band(p[0],p[1],p[1]+20,p[2],r,r+waves[i].life*14,RGB15(31,31,25)); }
  if(stages[level].hazard==TRAFFIC){ int x=truckX(); box(x,1500,4200,2400,1300,3200,RGB15(28,5,4)); box(x+3000,1100,4200,700,900,3000,RGB15(31,26,4)); for(int s=-1;s<2;s+=2) box(x+s*1500,200,7500,500,500,300,0);
    box(x,3600,4200,150,900,150,RGB15(8,8,8)); box(x,4600,4200,250,500,3600,RGB15(4,22,10)); if(levelClock%600>0&&x<-40000&&(levelClock&8)) box(-20000,6000,4200,500,900,500,RGB15(31,31,0)); } glEnd(); glPolyFmt(POLY_ALPHA(14)|POLY_CULL_NONE|POLY_ID(3)); glBegin(GL_QUADS);
  for(int f=0;f<fighterCount;f++) if(!fighters[f].out){ const int *p=nodes[f*BODY+2].pos; int g=floorBelow(p[0],p[1],p[2]); if(g!=NO_FLOOR){ box(p[0],g+25,p[2],1000,5,600,0); box(p[0],g+35,p[2],600,5,1000,0); } }
  glEnd(); applyAtmosphere(); glBegin(GL_QUADS);
  if(gameMode==MODE_KING&&screenState==STATE_PLAY){ int g=floorHeight(hillX,0); if(g!=NO_FLOOR) for(int s=-1;s<2;s+=2){ box(hillX+s*3500,g+60,0,150,40,3500,RGB15(31,28,0)); box(hillX,g+60,s*3500,3500,40,150,RGB15(31,28,0)); } }
  if(deathLine>-30000) box(0,deathLine,0,60000,100,45000,RGB15(31,8,0)); }
void renderFrame(void){
  static const unsigned short sky[4][3]={{9,18,29},{7,7,13},{31,19,12},{18,26,31}};
  glClearColor(sky[level&3][0],sky[level&3][1],sky[level&3][2],31);
  int low[2]={30000,30000}, high[2]={-30000,-30000}; for(int f=0;f<fighterCount;f++) if(!fighters[f].out) for(int k=0;k<2;k++){ int v=nodes[f*BODY+2].pos[k*2]; if(v<low[k]) low[k]=v; if(v>high[k]) high[k]=v; }
  if(low[0]>high[0]) low[0]=high[0]=low[1]=high[1]=0;
  int tx=(low[0]+high[0])>>1, tz=(low[1]+high[1])>>1, spread=high[0]-low[0]+high[1]-low[1];
  int distance=28000+(spread>>1)+(stages[level].spawn>30?5000:0); if(distance>48000) distance=48000;
  if(spread>36000){ tx=nodes[netSlot*BODY+2].pos[0]; tz=nodes[netSlot*BODY+2].pos[2]; spread=12000; } if(tx>50000) tx=50000; if(tx<-50000) tx=-50000; if(tz>30000) tz=30000; if(tz<-30000) tz=-30000;
  camera[0]+=(tx-camera[0])>>4; camera[1]+=(tz-camera[1])>>4; camera[2]+=(distance-camera[2])>>4;
  int jolt=shake?((shake&1)?shake*60:-shake*60):0; if(shake) shake--;
  const int c=3337, s=2376;
  m4x3 view={{ONE,0,0, 0,c,s, 0,-s,c, (-camera[0]+jolt)>>1, ((s*camera[1]>>12)+jolt-1500)>>1, (-(c*camera[1]>>12)-camera[2])>>1}};
  glLoadMatrix4x3(&view);
  glTranslatef32(camera[0]>>1,0,camera[1]>>1); glRotateYi(cameraYaw); glTranslatef32(-camera[0]>>1,0,-camera[1]>>1); glBegin(GL_QUADS);
  drawAtmosphere(camera); drawScenery(); drawSceneProps(); drawExtras();
  for(int i=POST_START;i<NODES;i++){ Node *m=&nodes[i]; if(!m->health&&m->ghost) continue; box(m->pos[0],m->pos[1],m->pos[2],350,1800,350,m->health>1?RGB15(28,28,30):RGB15(30,14,2)); }
  static const int rope[3][2]={{POST_START,POST_START+1},{POST_START,POST_START+2},{POST_START+1,POST_START+3}};
  for(int i=0;i<3;i++) if(stages[level].hazard==ROPES&&ropeHealth[i]&&nodes[rope[i][0]].health&&nodes[rope[i][1]].health) for(int h=600;h<=1600;h+=1000){ int a[3],b[3]; for(int k=0;k<3;k++){ a[k]=nodes[rope[i][0]].pos[k]; b[k]=nodes[rope[i][1]].pos[k]; } a[1]+=h; b[1]+=h; beam(a,b,70,RGB15(31,31,31)); }
  for(int i=PROP_START;i<POST_START;i++) box(nodes[i].pos[0],nodes[i].pos[1],nodes[i].pos[2],800,800,800,RGB15(22,13,4));
  for(int f=0;f<fighterCount;f++) drawFighter(f);
  for(int i=0;i<16;i++) if(particles[i].life){ int r=40+particles[i].life*7; box(particles[i].pos[0],particles[i].pos[1],particles[i].pos[2],r,r,r,screenState==STATE_VICTORY?(i&1?RGB15(31,8,20):i&2?RGB15(8,31,12):RGB15(31,28,0)):RGB15(29,27,22)); }
  if(gustForce()) for(int i=0;i<6;i++) box(((levelClock*(gustForce()>0?400:-400)+i*7000)&32767)-16384,2000+i*900,i*1800-5000,900,40,40,RGB15(31,31,31));
  if(screenState<=STATE_SETTINGS){ static const int title[5]={5,6,7,8,9}; for(int i=0;i<5;i++) letter(camera[0]+(i-2)*2300,13500+sine[((levelClock>>3)+i)&7],camera[1],title[i]); }
  else if(countdown){ int step=(countdown-1)/STEP_FRAMES, x=camera[0], z=camera[1];
    if(step) letter(x,13500,z,3-step); else { letter(x-1300,13500,z,3); letter(x+1300,13500,z,4); } }
  glEnd(); glFlush(0); drawNames(c,s,view.m); }
