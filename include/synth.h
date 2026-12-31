#pragma once
#include <stdint.h>
#define SYNTH_RATE 11025
typedef struct { int milliseconds, startHz, endHz, vibratoHz, vibratoDepth, overtone, noise, syllables, attackMs; } ClipRecipe;
int synthLength(const ClipRecipe *recipe);
void synthRender(const ClipRecipe *recipe,int16_t *out);
