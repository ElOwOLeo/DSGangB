#pragma once
enum { LAN_IDLE, LAN_CONNECTING, LAN_READY, LAN_FAILED };
extern int lanStatus;
int lanOpen(const char *hostIp);
void lanAddress(char *out);
