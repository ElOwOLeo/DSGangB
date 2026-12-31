#include "synth.h"
static int sine(uint32_t phase){ int x=(int)((phase>>16)&0x7FFF); int y=(x*(32768-x))>>13; return (phase&0x80000000u)?-y:y; }
int synthLength(const ClipRecipe *r){ return r->milliseconds*SYNTH_RATE/1000; }
void synthRender(const ClipRecipe *r,int16_t *out){ int length=synthLength(r), part=length/r->syllables, attack=r->attackMs*SYNTH_RATE/1000+1; uint32_t phase=0, wobble=0, noise=0x1234567; int smooth=0;
  for(int i=0;i<length;i++){ int syllable=i/part, at=i%part, voiced=r->syllables>1?part*3/4:part; if(syllable>=r->syllables||at>=voiced){ out[i]=0; continue; }
    int envelope=at<attack?at*256/attack:(voiced-at)*256/(voiced-attack+1); if(r->syllables==1) envelope=(envelope*envelope)>>8;
    int hz=r->startHz+(r->endHz-r->startHz)*at/voiced+(r->syllables>1?syllable*(r->endHz-r->startHz)/3:0);
    wobble+=(uint32_t)r->vibratoHz*(0xFFFFFFFFu/SYNTH_RATE); hz+=sine(wobble)*r->vibratoDepth/8192; if(hz<30) hz=30;
    phase+=(uint32_t)hz*(0xFFFFFFFFu/SYNTH_RATE);
    int value=sine(phase)+sine(phase*2)*r->overtone/256+sine(phase*3)*r->overtone/640;
    noise^=noise<<13; noise^=noise>>17; noise^=noise<<5; smooth=(smooth*3+((int)(noise&16383)-8192))/4;
    value=(value*(256-r->noise)+smooth*4*r->noise)>>9; value=(value*envelope)>>8;
    if(value>32000) value=32000; if(value<-32000) value=-32000; out[i]=value; } }
