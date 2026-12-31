#pragma once
#include <stdint.h>
#define ONE 4096
#define HALF 14000
#define BODY 7
#define MAX_FIGHTERS 8
#define PROP_START (MAX_FIGHTERS*BODY)
#define POST_START (PROP_START+4)
#define NODES (POST_START+4)
#define LEDGE 100
enum { STATE_MENU, STATE_SELECT, STATE_CUSTOM, STATE_SETTINGS, STATE_PLAY, STATE_VICTORY, STATE_MULTI };
#define STAGE_COUNT 20
#define MAX_BOXES 8
enum { ROPES=1, WIND, PIT, CABLES, WATER, CRANE, BRIDGE, TRAFFIC };
enum { SOLID, GLASS, LIFT_BOX, SWING };
enum { PAD_RIGHT=1, PAD_LEFT=2, PAD_UP=4, PAD_DOWN=8, GRAB_L=16, GRAB_R=32, PUNCH_L=64, PUNCH_R=128, JUMP=256, LIFT=512, EMOTE=1024, FLOP=2048 };
typedef struct { int pos[3], prev[3], radius, health, pinned, ghost; } Node;
typedef struct { int emoting, thrown, mantle, wearing, grip, regen, flop, out, top[2], breath, stability, stun, knockout, faceX, faceZ, wins, walk, butt, grab[2], punch[2], cooldown[2]; } Fighter;
typedef struct { int pos[3], vel[3], life; } Particle;
typedef struct { short x, z, halfX, halfZ, top, bottom, kind; } Box;
typedef struct { const char *name; int hazard, slippery, spawn; Box boxes[MAX_BOXES]; } StageDef;
extern const StageDef stages[STAGE_COUNT];
typedef struct { int x, halfX, halfZ, base, off[4], vel[4]; } Lift;
extern Lift lifts[2];
extern int liftCount, opponents, fighterCount, outfit[MAX_FIGHTERS];
int liftSurface(int i,int x,int z);
extern int ringHalf, winsNeeded, showNames;
int boxBounds(int i,int *out);
int floorBelow(int x,int y,int z);
void collideStage(Node *m);
int climbTop(const int *p);
void resetLevel(void);
extern Node nodes[NODES];
extern Fighter fighters[MAX_FIGHTERS];
extern Particle particles[16];
extern int gravity, balance, punchPower, hitStop, shake, botEnabled;
int absolute(int v);
int distanceBetween(int a, int b);
int divide(int a, int b);
void constrain(int a, int b, int rest, int stiffness);
void impulse(int n, int x, int y, int z);
void spawnDust(const int *at);
void resetRound(void);
void stepPhysics(void);
void knockOut(int who);
void controlFighter(int who, int keys, int old);
int isGrounded(int who);
int botKeys(int who);
extern int screenState, randomStage, colorIndex[MAX_FIGHTERS], hat[MAX_FIGHTERS], ropeHealth[3], cableHealth[8], glassHealth[8];
void startMatch(void);
int cableX(int i);
int cableZ(int i);
int gustForce(void);
void damageScenery(const int *at);
#define NO_FLOOR -100000
#define STEP_FRAMES 45
enum { SFX_HIT=1, SFX_KO=2, SFX_FALL=4, SFX_JUMP=8, SFX_GRAB=16, SFX_BREAK=32, SFX_STRONG=64, SFX_BELL=128, SFX_CLICK=256, SFX_LAND=512, SFX_SLAM=1024 };
extern int level, levelClock, countdown, soundEvents;
int floorHeight(int x,int z);
void updateLevel(void);
extern uint32_t seed;
extern int roundOver, roundWinner, roundClock, deathLine, eventTimer, eventKind;
int gameRandom(int limit);
void resetSimulation(void);
void simulateFrame(const uint16_t *input);
void resetBots(void);
typedef struct { int pos[3], vel[3], type; } LooseHat;
typedef struct { int pos[3], life; } Wave;
extern LooseHat looseHats[MAX_FIGHTERS];
extern Wave waves[4];
extern int bridgeStress;
void dropHat(int who,int x,int z);
int truckX(void);
enum { MODE_BRAWL, MODE_KING, MODE_BOMB };
extern int gameMode, hillX, hillScore[MAX_FIGHTERS], bombHolder, bombTimer, planks, plankStress[6], cameraYaw;
