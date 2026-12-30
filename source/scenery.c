#include <nds.h>
#include "game.h"
#include "scenery.h"
#include "textures.h"
enum { THEME_RING, THEME_ROOF, THEME_FACTORY, THEME_DOCK, THEME_FROST, THEME_COUNT };
typedef struct { u16 top, horizon, ground, fog, key, fill; } Atmosphere;
static const Atmosphere atmospheres[THEME_COUNT]={
 {RGB15(2,1,6),RGB15(10,6,16),RGB15(4,3,8),RGB15(9,6,15),RGB15(32,30,27),RGB15(22,24,32)},
 {RGB15(8,3,14),RGB15(31,15,5),RGB15(7,3,9),RGB15(24,12,9),RGB15(32,26,21),RGB15(23,21,32)},
 {RGB15(1,4,6),RGB15(6,15,11),RGB15(2,4,4),RGB15(5,12,10),RGB15(25,32,25),RGB15(20,25,32)},
 {RGB15(8,17,31),RGB15(23,29,31),RGB15(3,13,22),RGB15(21,27,31),RGB15(32,31,27),RGB15(24,28,32)},
 {RGB15(5,8,18),RGB15(20,26,31),RGB15(10,14,21),RGB15(18,24,30),RGB15(28,31,32),RGB15(20,23,32)}};
static const u8 themes[STAGE_COUNT]={0,1,4,1,0,1,2,0,4,2,4,4,1,4,2,3,1,4,3,1};
static int frame;
static const short wave[16]={0,383,707,924,1000,924,707,383,0,-383,-707,-924,-1000,-924,-707,-383};
static int theme(void){ return themes[level]; }
int lightColor(int color,int strength){ const Atmosphere *a=&atmospheres[theme()]; int tint=strength>=6?a->key:a->fill, out=0;
  for(int c=0;c<15;c+=5){ int v=(((color>>c)&31)*strength*((tint>>c)&31))>>8; out|=(v>31?31:v)<<c; } return out; }
void initScenery(void){ initTextures(); glEnable(GL_FOG); glFogShift(4); for(int i=0;i<32;i++) glFogDensity(i,i*2); glFogOffset(0x7700); }
void applyAtmosphere(void){ int c=atmospheres[theme()].fog; glFogColor(c&31,(c>>5)&31,(c>>10)&31,31); glPolyFmt(POLY_ALPHA(31)|POLY_CULL_NONE|POLY_FOG); }
static void layer(int x0,int y0,int x1,int y1,int z,int color){ if(x0<-4095) x0=-4095; if(x1>4095) x1=4095; if(x0>=x1) return; GFX_COLOR=color;
  int px[4]={x0,x1,x1,x0}, py[4]={y0,y0,y1,y1}; for(int i=0;i<4;i++){ GFX_VERTEX16=(px[i]&0xFFFF)|(py[i]<<16); GFX_VERTEX16=z; } }
static void gradient(int y0,int y1,int low,int high){ int px[4]={-4095,4095,4095,-4095}; for(int i=0;i<4;i++){ GFX_COLOR=i<2?low:high; GFX_VERTEX16=(px[i]&0xFFFF)|((i<2?y0:y1)<<16); GFX_VERTEX16=4090; } }
void drawAtmosphere(const int *camera){ const Atmosphere *a=&atmospheres[theme()]; int t=theme(), slow=-(camera[0]>>6), far=slow>>1; frame++;
  glEnd(); glPolyFmt(POLY_ALPHA(31)|POLY_CULL_NONE); glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity(); glBegin(GL_QUADS);
  gradient(600,4095,a->horizon,a->top); gradient(-4095,600,a->ground,a->horizon);
  if(t==THEME_RING){ for(int row=0;row<3;row++){ int y=200+row*420; layer(-4095,y-300,4095,y,4085-row,RGB15(5+row,3,9+row)); for(int i=0;i<12;i++){ int x=-4000+i*690+row*230+far; layer(x,y+((i+row+(frame>>4))&1)*50,x+170,y+200+((i+row+(frame>>4))&1)*50,4060,RGB15((i*7+row*5)%24+6,(i*5)%20+4,(i*11)%24+6)); } }
    for(int i=0;i<4;i++){ int x=-3200+i*2100+far; layer(x,3300,x+500,3600,4050,RGB15(31,31,24)); layer(x+180,3600,x+320,4095,4050,RGB15(8,8,10)); } }
  if(t==THEME_ROOF){ layer(900+far,500,1900+far,1500,4088,RGB15(31,22,8));
    for(int i=0;i<10;i++){ int x=-4400+i*920+slow, h=700+((i*7)%5)*330; layer(x,-4095,x+760,h,4080,RGB15(6,3,9)); for(int w=0;w<6;w++) if((i*3+w)%4) layer(x+130+(w&1)*330,h-280-(w>>1)*320,x+290+(w&1)*330,h-140-(w>>1)*320,4070,RGB15(31,26,9)); }
    for(int i=0;i<2;i++){ int x=-2500+i*5200+slow; layer(x,1400,x+420,1900,4065,RGB15(4,2,6)); layer(x+180,500,x+240,1400,4065,RGB15(4,2,6)); layer(x-20,1900,x+440,2050,4065,RGB15(4,2,6)); } }
  if(t==THEME_FACTORY){ for(int i=0;i<5;i++){ int x=-3900+i*1800+slow, h=1200+(i&1)*600; layer(x,-4095,x+340,h,4080,RGB15(3,7,7)); layer(x,h-120,x+340,h,4078,(frame&32)&&(i&1)?RGB15(31,6,3):RGB15(10,3,3)); int y=h+((frame+i*50)%150)*7; layer(x+40,y,x+520,y+260,4075,RGB15(8,14,12)); }
    for(int i=0;i<2;i++){ int x=-1700+i*3400+slow; layer(x,2200,x+1700,2320,4072,RGB15(10,12,6)); layer(x+100,-4095,x+200,2200,4072,RGB15(10,12,6)); layer(x+1200,1700,x+1240,2200,4071,RGB15(10,12,6)); } layer(-4095,-4095,4095,100,4068,RGB15(3,6,6)); }
  if(t==THEME_DOCK){ layer(1700+far,1500,2600+far,2400,4088,RGB15(31,27,8)); for(int i=0;i<3;i++){ int x=((i*3100+frame*3)%10000)-5000; layer(x,2500+i*330,x+1000,2800+i*330,4080,RGB15(31,31,31)); layer(x+250,2800+i*330,x+700,3000+i*330,4080,RGB15(31,31,31)); }
    layer(-4095,-4095,4095,500,4070,RGB15(3,13,24)); int ship=((frame>>1)%11000)-5500; layer(ship,500,ship+1300,800,4060,RGB15(20,5,4)); layer(ship+300,800,ship+800,1100,4060,RGB15(27,27,28)); layer(ship+900,800,ship+1050,1400,4060,RGB15(6,6,8));
    for(int i=0;i<9;i++){ int x=((i*1000+frame*7)%9000)-4500; layer(x,300-(i%3)*400,x+420,350-(i%3)*400,4050,RGB15(20,28,31)); } }
  if(t==THEME_FROST){ for(int i=0;i<24;i++) layer(-4000+(i*731)%8000,1700+(i*977)%2300,-3960+(i*731)%8000,1740+(i*977)%2300,4086,RGB15(31,31,31));
    for(int i=0;i<6;i++){ int x=-4600+i*1800+slow; for(int k=0;k<4;k++) layer(x+k*220,-900+k*420,x+2100-k*220,-480+k*420,4080-k,k==3?RGB15(31,31,31):RGB15(11+k,16+k,24+k)); layer(x,-4095,x+2100,-900,4080,RGB15(11,16,24)); } }
  glEnd(); glMatrixMode(GL_PROJECTION); glPopMatrix(1); glMatrixMode(GL_MODELVIEW); glPopMatrix(1); applyAtmosphere(); glBegin(GL_QUADS); }
static void panel(const int p[4][3],int color,int repeatU,int repeatV){ GFX_COLOR=color; for(int i=0;i<4;i++){ GFX_TEX_COORD=TEXTURE_PACK(inttot16((i==1||i==2)?repeatU:0),inttot16(i>1?repeatV:0)); vertex(p[i][0],p[i][1],p[i][2]); } }
static void floorPanel(int x0,int x1,int y,int z0,int z1,int color){ const int p[4][3]={{x0,y,z0},{x1,y,z0},{x1,y,z1},{x0,y,z1}}; int u=(x1-x0)/100, v=(z1-z0)/100; panel(p,color,u>512?512:u,v>512?512:v); }
static void wallPanel(int x0,int x1,int y0,int y1,int z,int color){ const int p[4][3]={{x0,y0,z},{x1,y0,z},{x1,y1,z},{x0,y1,z}}; int u=(x1-x0)/70; panel(p,color,u>640?640:u,(y1-y0)/70); }
static void post(int x,int y0,int y1,int z,int width,int color){ int a[3]={x,y0,z}, b[3]={x,y1,z}; tube(a,b,width,color); }
static void gear(int x,int y,int z,int radius,int color){ for(int i=0;i<6;i++){ int k=(i*3+(frame>>2))&15; box(x+((wave[k]*radius)/1000),y+((wave[(k+4)&15]*radius)/1000),z,radius/5,radius/5,150,color); } box(x,y,z-40,radius/2,radius/2,100,shade(color,5)); }
void drawSceneProps(void){ int t=theme(), rich=fighterCount<=4, v[6];
  static const u8 floorTexture[THEME_COUNT]={TEX_CANVAS,TEX_CONCRETE,TEX_METAL,TEX_WOOD,TEX_ICE};
  static const u16 floorTint[THEME_COUNT]={RGB15(27,29,31),RGB15(21,19,19),RGB15(16,19,18),RGB15(30,27,22),RGB15(28,31,31)};
  useTexture(floorTexture[t]);
  for(int i=0;i<MAX_BOXES;i++) if(stages[level].boxes[i].kind==SOLID&&boxBounds(i,v)&&v[1]-v[0]>3000) floorPanel(v[0],v[1],v[5]+12,v[2],v[3],floorTint[t]);
  useTexture(t==THEME_FACTORY?TEX_HAZARD:t==THEME_DOCK?TEX_WOOD:TEX_CONCRETE);
  for(int i=0;i<MAX_BOXES;i++) if(stages[level].boxes[i].kind==SOLID&&boxBounds(i,v)&&v[1]-v[0]>3000) wallPanel(v[0],v[1],v[5]-900,v[5],v[3]+15,t==THEME_RING?RGB15(28,5,6):t==THEME_FROST?RGB15(18,22,28):RGB15(27,27,27));
  clearTexture();
  int count=0;
  for(int i=0;i<MAX_BOXES;i++){ if(stages[level].boxes[i].kind!=SOLID||!boxBounds(i,v)||v[1]-v[0]<=3000) continue; int cx=(v[0]+v[1])>>1, cz=(v[2]+v[3])>>1, w=(v[1]-v[0])>>1, d=(v[3]-v[2])>>1, top=v[5];
    if(rich||count<2) box(cx,top+40,v[2],w,110,120,shade(floorTint[t],6)); if(rich) box(v[0],top+40,cz,120,110,d,shade(floorTint[t],5)); if(rich) box(v[1],top+40,cz,120,110,d,shade(floorTint[t],5));
    if(v[4]<-20000) continue;
    for(int s=-1;s<2;s+=2){ if(t==THEME_FACTORY){ post(cx+s*(w-600),-16000,v[4],cz,260,RGB15(20,10,4)); box(cx+s*(w-600),v[4]-200,cz,600,120,400,RGB15(24,12,4)); }
      else post(cx+s*(w-800),-16000,v[4],cz,t==THEME_FROST?650:320,t==THEME_FROST?RGB15(16,21,27):RGB15(11,9,9)); }
    if(t==THEME_FROST&&rich) for(int k=-2;k<3;k++) box(cx+k*(w/3),v[4]-500-(k&1)*350,v[3]-300,200,500+(k&1)*350,200,RGB15(24,29,31));
    count++; }
  if(level<0||!count) return;
  if(t==THEME_RING){ for(int s=-1;s<2;s+=2){ for(int i=0;i<4;i++) box(s*7600+s*ringHalf,-1800+i*700,-3000+0*i,600-0*i,250,5000,RGB15(8+i*2,8,14+i*2));
      post(s*(ringHalf+2600),-9000,9500,-ringHalf-2000,160,RGB15(10,10,12)); box(s*(ringHalf+2600),9800,-ringHalf-2000,700,350,350,RGB15(31,31,22)); }
    for(int i=0;i<(rich?10:5);i++){ int hop=((frame+i*9)&31)<16?220:0; box((i-(rich?5:2))*2400,-1200+hop,-ringHalf-6500,500,700,300,RGB15((i*9)%25+6,(i*13)%20+5,(i*5)%25+6)); }
    if(stages[level].hazard==ROPES) for(int s=0;s<4;s++){ int x=(s&1)?ringHalf-600:600-ringHalf, z=(s&2)?ringHalf-600:600-ringHalf; post(x,500,3000,z,420,s&1?RGB15(28,4,5):RGB15(5,9,28)); } }
  if(t==THEME_ROOF){ boxBounds(0,v); int cx=(v[0]+v[1])>>1, back=v[2]-1600;
    box(v[0]+2200,v[5]+600,back,1300,600,900,RGB15(22,23,24)); for(int k=0;k<3;k++){ int a=(frame+k*5)&15; box(v[0]+2200+wave[a]*7/10,v[5]+1300,back+wave[(a+4)&15]*7/10,300,60,300,RGB15(6,6,7)); }
    post(v[1]-1800,v[5],v[5]+2600,back,100,RGB15(14,14,15)); box(v[1]-1800,v[5]+2900,back,900,700,120,RGB15(28,28,29)); post(v[1]-1800,v[5]+2900,v[5]+3500,back+600,50,RGB15(8,8,8));
    post(cx,v[5],v[5]+4200,back,60,RGB15(10,10,11)); if(frame&32) box(cx,v[5]+4300,back,140,140,140,RGB15(31,4,3));
    for(int k=0;k<4;k++) box(v[0]+k*((v[1]-v[0])/3),v[5]+3200+(k==1||k==2?-350:0),back,(v[1]-v[0])/8,25,25,RGB15(3,3,4));
    if(rich) for(int k=0;k<3;k++) post(cx-3000+k*900,v[5]-200,v[5]+900+k*200,back,200,RGB15(17,15,14)); }
  if(t==THEME_FACTORY){ gear(-12000,5000,-13000,3200,RGB15(17,15,10)); gear(-7400,2800,-13000,1900,RGB15(20,11,5));
    for(int s=-1;s<2;s+=2){ post(s*16000,-12000,9000,-11000,350,RGB15(18,11,5)); post(s*12500,-4000,2500,-10500,1500,RGB15(10,17,15)); }
    for(int k=-3;k<4;k++){ box(k*4600,9000,-11000,2300,130,130,RGB15(20,13,5)); box(k*4600,7600,-11000,130,1400,130,RGB15(20,13,5)); }
    if((frame%140)<24) for(int k=0;k<6;k++){ int age=frame%140; box(9000+(k-3)*age*60,8800-age*age*5-k*90,-10500,90,90,90,RGB15(31,25,4)); } }
  if(t==THEME_DOCK){ int cells=rich?7:4, size=42000/cells; for(int i=0;i<cells;i++) for(int j=0;j<cells;j++){ int x=-21000+i*size, z=-21000+j*size, p[4][3]={{x,0,z},{x+size,0,z},{x+size,0,z+size},{x,0,z+size}};
        for(int k=0;k<4;k++) p[k][1]=-7400+wave[(((p[k][0]+p[k][2])>>12)+(frame>>3))&15]*350/1000; GFX_COLOR=(i+j)&1?RGB15(3,16,27):RGB15(5,20,29); for(int k=0;k<4;k++) vertex(p[k][0],p[k][1],p[k][2]); }
    for(int k=-2;k<3;k++){ post(k*5200,-9000,900,-13500,220,RGB15(15,9,4)); if(k<2) box(k*5200+2600,600,-13500,2600,45,45,RGB15(27,23,14)); }
    for(int k=-1;k<2;k+=2){ int bob=wave[(frame>>3)&15]*400/1000*k; box(k*9000,-6800+bob,12000,600,600,600,RGB15(31,6,4)); box(k*9000,-6000+bob,12000,120,400,120,RGB15(31,31,31)); }
    for(int k=0;k<8;k++){ int a=k*2; box(10400+wave[a]*800/1000,900+wave[(a+4)&15]*800/1000,-13300,260,260,100,k&1?RGB15(31,31,31):RGB15(31,6,4)); } }
  if(t==THEME_FROST){ for(int s=-1;s<2;s+=2){ int x=s*(ringHalf+5500); post(x,-12000,3000,-9000,500,RGB15(14,17,22)); box(x,3400,-9000,450,450,450,(frame&16)?RGB15(31,25,8):RGB15(31,18,3)); box(x,4100,-9000,650,120,650,RGB15(31,31,31)); }
    box(0,5200,-12500,ringHalf+5500,220,220,RGB15(19,23,29)); for(int k=-1;k<2;k++){ int sway=wave[(frame>>3)&15]*250/1000; box(k*5000+sway,4300,-12500,450,700,40,k?RGB15(4,10,28):RGB15(28,5,5)); } } }
