#include <nds.h>
#include "textures.h"
static int names[TEX_COUNT];
static u16 pixels[32*32];
static int noise(int x,int y){ unsigned n=x*374761393u+y*668265263u; n=(n^(n>>13))*1274126177u; return (n>>16)&7; }
static u16 texel(int id,int x,int y){ int n=noise(x,y), v;
  if(id==TEX_HAZARD) return ((x+y)>>3)&1?RGB15(31,27,0)|BIT(15):RGB15(3,3,3)|BIT(15);
  if(id==TEX_CONCRETE) v=23+n;
  else if(id==TEX_METAL) v=((x&15)>1&&(x&15)<5&&(y&15)>1&&(y&15)<5)?31:(x&15)==0||(y&15)==0?17:25+(n>>2);
  else if(id==TEX_CANVAS) v=((x^y)&2)?31:28;
  else if(id==TEX_WOOD){ v=(y&7)==0?14:27+(noise(x>>3,y>>3)>>1)-(n>>2); return RGB15(v,v*3>>2,v>>1)|BIT(15); }
  else { v=((x+y*2)&15)<2?31:26+(n>>2); return RGB15(v-5,v,31)|BIT(15); }
  return RGB15(v,v,v)|BIT(15); }
void initTextures(void){ vramSetBankB(VRAM_B_TEXTURE); glEnable(GL_TEXTURE_2D); glGenTextures(TEX_COUNT,names);
  for(int id=0;id<TEX_COUNT;id++){ for(int y=0;y<32;y++) for(int x=0;x<32;x++) pixels[y*32+x]=texel(id,x,y); DC_FlushRange(pixels,sizeof(pixels));
    glBindTexture(GL_TEXTURE_2D,names[id]); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,TEXTURE_SIZE_32,TEXTURE_SIZE_32,0,TEXGEN_TEXCOORD|GL_TEXTURE_WRAP_S|GL_TEXTURE_WRAP_T,pixels); }
  glBindTexture(GL_TEXTURE_2D,0); }
void useTexture(int id){ glEnd(); glBindTexture(GL_TEXTURE_2D,names[id]); glBegin(GL_QUADS); }
void clearTexture(void){ glEnd(); glBindTexture(GL_TEXTURE_2D,0); glBegin(GL_QUADS); }
