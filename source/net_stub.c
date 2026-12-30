#include "net.h"
#include "wifi.h"
#include "lan.h"
int netState, netSlot, netDesync, netPing, netWaiting, lanStatus;
volatile int Wifi_InitStep;
void netBegin(int host,uint16_t room){ (void)host; (void)room; }
void netEnd(void){ netState=NET_OFF; }
int netUpdate(uint16_t keys,uint16_t *pair){ (void)keys; (void)pair; return 0; }
int wifiOpen(void){ return 0; }
int wifiInit(void){ return 0; }
void wifiClose(void){}
void wifiPoll(void){}
unsigned short wifiRoom(void){ return 0; }
int lanOpen(const char *hostIp){ (void)hostIp; return 0; }
void lanAddress(char *out){ out[0]=0; }
