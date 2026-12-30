#pragma once
void initScenery(void);
void drawAtmosphere(const int *camera);
void drawSceneProps(void);
void applyAtmosphere(void);
int lightColor(int color,int strength);
void vertex(int x,int y,int z);
void box(int x,int y,int z,int w,int h,int d,int color);
void tube(const int *a,const int *b,int width,int color);
int shade(int color,int light);
