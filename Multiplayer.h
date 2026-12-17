#pragma once

#define MULTIPLAYER_MAX_PLAYERS 8

struct MultiplayerPlayerState {
    int ma, mb, mnobia, mnobib, mhp;
    int mc, md, macttype, atkon, atktm, mactsok, msstar, mactp, mact;
    int mtype, mxtype, mtm, mzz;
    int mzimen, mrzimen, mkasok, mmuki, mmukitm, mjumptm, mkeytm, mcleartm;
    int mmutekitm, mmutekion, mztm, mztype;
    int actaon[7];
    int mmsgtm, mmsgtype;
};

extern MultiplayerPlayerState multiplayerPlayerStates[MULTIPLAYER_MAX_PLAYERS];
extern int multiplayerPlayerCount;
extern int multiplayerPlayerIndex;
extern int multiplayerWorldUpdatePass;
extern int multiplayerBatchRendering;
extern bool multiplayerRenderThisPass;

void MultiplayerInitialize();
void MultiplayerResetPlayerStates();
void MultiplayerCopyPlayerZeroToOthers();
void MultiplayerLoadPlayer(int player);
void MultiplayerSavePlayer(int player);
bool MultiplayerShouldUpdateWorld();
bool MultiplayerIsBatchRendering();
int MultiplayerGetPlayerCount();
void MultiplayerSetPlayerCount(int count);
void MultiplayerHandleTitleInput();
bool MultiplayerAllPlayersDead();
void MultiplayerUpdateSharedCamera();
void MultiplayerGetSharedCameraTarget(int* cameraX, int* cameraY);
bool MultiplayerInputLeft();
bool MultiplayerInputRight();
bool MultiplayerInputDown();
bool MultiplayerInputJump();
