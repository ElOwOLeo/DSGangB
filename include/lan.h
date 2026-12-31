#pragma once
enum { LAN_IDLE, LAN_STARTING, LAN_SEARCHING, LAN_ASSOCIATING, LAN_DHCP, LAN_READY, LAN_FAILED };
typedef struct { int assoc, radio, slots, started, attempts, error, frames; } LanDiagnostics;
extern LanDiagnostics lanDiagnostics;
extern int lanStatus, lanFailedStep;
void lanOpen(const char *hostIp);
void lanUpdate(void);
void lanShutdown(void);
void lanAddress(char *out);
