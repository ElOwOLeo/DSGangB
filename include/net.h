#pragma once
#include <stdint.h>
#define NET_MAGIC 0x4C444752u
#define NET_PORT 7777
#define NET_WINDOW 24
#define NET_DELAY_DEFAULT 6
#define NET_DELAY_MIN 2
#define NET_DELAY_MAX 10
#define NET_NAME 11
enum { NET_OFF, NET_HOSTING, NET_JOINING, NET_RUNNING };
enum { PACKET_JOIN=1, PACKET_START, PACKET_INPUT };
typedef uint16_t InputFrame;
typedef struct __attribute__((packed)) { uint32_t magic; uint8_t type, slot; uint16_t room; } PacketHeader;
typedef struct __attribute__((packed)) { PacketHeader header; uint8_t color, hat, outfit; char name[NET_NAME]; } JoinPacket;
typedef struct __attribute__((packed)) { PacketHeader header; uint32_t seed; uint8_t stageId, randomStage, mode, cpus, wins; int16_t gravity, balance, punch;
  uint8_t color[2], hat[2], outfit[2]; char name[2][NET_NAME]; uint8_t inputDelay; } StartPacket;
typedef struct __attribute__((packed)) { PacketHeader header; uint32_t tick; uint16_t stamp, echo; uint32_t checkTick, check; InputFrame frames[NET_WINDOW]; } InputPacket;
_Static_assert(sizeof(PacketHeader)==8,"header");
_Static_assert(sizeof(JoinPacket)==22,"join");
_Static_assert(sizeof(StartPacket)==52,"start");
_Static_assert(sizeof(InputPacket)==72,"input");
typedef struct { void (*send)(const void *data,int size); void (*poll)(void); void (*close)(void); } NetTransport;
extern const NetTransport *netTransport;
extern int netState, netSlot, netDesync, netPing, netWaiting, netDelay, netStalls, netWorstWait, netWorstGap;
extern char netNames[2][NET_NAME], netLocalName[NET_NAME];
void netBegin(int host,uint16_t room);
void netPoll(void);
void netClose(void);
void netReceive(const void *data,int size);
int netUpdate(InputFrame keys,InputFrame *pair);
