#ifndef SYOBON_MULTIPLAYER_H
#define SYOBON_MULTIPLAYER_H

#include "DxLib.h"

struct SyobonPlayerState {
    int mainmsgtype;
    int ma, mb, mnobia, mnobib, mhp;
    int mc, md, macttype, atkon, atktm, mactsok, msstar;
    int mactp, mact;
    int mtype, mxtype, mtm, mzz;
    int mzimen, mrzimen, mkasok, mmuki, mmukitm, mjumptm, mkeytm, mcleartm;
    int mmutekitm, mmutekion;
    int mztm, mztype;
    int actaon[7];
    int mmsgtm, mmsgtype;
    int nokori;
    int worldX, worldY;
    int velocityX, velocityY;
    int grounded, jumpWasDown;
    int enabled, alive, waitingForTeam, deathAnimActive, deathAnimTimer;
    int colorR, colorG, colorB;
};

extern SyobonPlayerState syobonPlayers[SYOBON_MAX_PLAYERS];
extern int syobonPlayerCount;

void MultiplayerSetPlayerCount(int count);
void MultiplayerResetPlayers(int spawnX, int spawnY);
void MultiplayerResetPlayer(int player, int spawnX, int spawnY);
void MultiplayerMarkPlayerDead(int player);
int MultiplayerAllPlayersDead(void);
int MultiplayerGetPlayerColor(int player);
void MultiplayerUpdateFrame(void);
void MultiplayerDrawFrame(void);
void MultiplayerRunOriginalPlayerPhase(int player, int phase);
void MultiplayerShutdown(void);

#endif
