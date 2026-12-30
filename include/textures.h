#pragma once
enum { TEX_HAZARD, TEX_CONCRETE, TEX_METAL, TEX_CANVAS, TEX_WOOD, TEX_ICE, TEX_COUNT };
void initTextures(void);
void useTexture(int id);
void clearTexture(void);
