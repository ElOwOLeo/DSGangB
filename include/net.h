#pragma once
#include <stdint.h>
#define NET_MAGIC 0x52474452u
#define NET_PORT 7777
#define NET_WINDOW 8
enum { NET_OFF, NET_HOSTING, NET_JOINING, NET_RUNNING };
enum { PACKET_JOIN=1, PACKET_START, PACKET_INPUT };
typedef struct __attribute__((packed)) { uint32_t magic; uint8_t type, slot; uint16_t room; uint32_t tick, checkTick, check, seed;
  uint16_t keys[NET_WINDOW]; int16_t level, randomStage, mode, opponents, wins, gravity, balance, punch; uint8_t color[2], hat[2], outfit[2]; uint16_t stamp, echo; } NetPacket;
_Static_assert(sizeof(NetPacket)==66,"packet size");
typedef struct { void (*send)(const void *data,int size); void (*poll)(void); void (*close)(void); } NetTransport;
extern const NetTransport *netTransport;
extern int netState, netSlot, netDesync, netPing, netWaiting;
void netBegin(int host,uint16_t room);
void netEnd(void);
void netReceive(const void *data,int size);
int netUpdate(uint16_t keys,uint16_t *pair);
