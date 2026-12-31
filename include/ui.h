#pragma once
#define GO_MENU_ACTION 5
void add(int x,int y,int w,int h,const char *label,int action);
void text(int x,int y,const char *s,unsigned short color);
void number(int x,int y,int v);
void initUi(void);
void drawUi(void);
void handleTouch(void);
int touchEmotes(void);
extern int paused, framesPerSecond;
void showHang(int phase);
