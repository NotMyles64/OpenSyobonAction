#pragma once

#include <SDL/SDL.h>

#define MULTIPLAYER_MAX_PLAYERS 8

struct MultiplayerPlayerState {
    int ma, mb, mnobia, mnobib, mhp;
    int mc, md, macttype, atkon, atktm, mactsok, msstar, mactp, mact;
    int mtype, mxtype, mtm, mzz;
    int mzimen, mrzimen, mkasok, mmuki, mmukitm, mjumptm, mkeytm, mcleartm;
    int mmutekitm, mmutekion, mztm, mztype;
    int actaon[7];
    int mmsgtm, mmsgtype;
    int mushroomGrowth;
    int mushroomBurstTriggered;
};

extern MultiplayerPlayerState multiplayerPlayerStates[MULTIPLAYER_MAX_PLAYERS];
extern int multiplayerPlayerCount;
extern int multiplayerPlayerIndex;
extern int multiplayerWorldUpdatePass;

void MultiplayerInitialize();
void MultiplayerResetPlayerStates();
void MultiplayerCopyPlayerZeroToOthers();
void MultiplayerLoadPlayer(int player);
void MultiplayerSavePlayer(int player);
bool MultiplayerShouldUpdateWorld();
int MultiplayerGetPlayerCount();
SDL_Joystick* MultiplayerGetController(int player);
void MultiplayerSetPlayerCount(int count);
void MultiplayerHandleTitleInput();
bool MultiplayerAllPlayersDead();
void MultiplayerUpdateSharedCamera();
bool MultiplayerInputLeft();
bool MultiplayerInputRight();
bool MultiplayerInputDown();
bool MultiplayerInputJump();
