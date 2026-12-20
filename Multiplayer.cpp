#include "DxLib.h"
#include "Multiplayer.h"
#include <string.h>

extern int ma, mb, mnobia, mnobib, mhp;
extern int mc, md, macttype, atkon, atktm, mactsok, msstar, mactp, mact;
extern int mtype, mxtype, mtm, mzz;
extern int mzimen, mrzimen, mkasok, mmuki, mmukitm, mjumptm, mkeytm, mcleartm;
extern int mmutekitm, mmutekion, mztm, mztype;
extern int actaon[7];
extern int mmsgtm, mmsgtype;
extern int fx, fy, fzx, fxmax;
extern SDL_Joystick* joystick;

MultiplayerPlayerState multiplayerPlayerStates[MULTIPLAYER_MAX_PLAYERS];
int multiplayerPlayerCount = 1;
int multiplayerPlayerIndex = 0;
int multiplayerWorldUpdatePass = 1;

static SDL_Joystick* multiplayerControllers[MULTIPLAYER_MAX_PLAYERS] = { 0 };
static bool multiplayerInputInitialized = false;
static bool multiplayerF2WasDown = false;
static bool sharedCameraInitialized = false;
static int sharedCameraX = 0;
static int controllerRefreshFrames = 0;

void MultiplayerInitialize()
{
    if (multiplayerInputInitialized)
        return;

    multiplayerInputInitialized = true;
    multiplayerControllers[0] = joystick;

    int joystickCount = SDL_NumJoysticks();
    int detectedPlayers = joystickCount + 1; // Keyboard player plus connected controllers.
    if (detectedPlayers > MULTIPLAYER_MAX_PLAYERS)
        detectedPlayers = MULTIPLAYER_MAX_PLAYERS;
    MultiplayerSetPlayerCount(detectedPlayers);

    for (int i = 1; i < MULTIPLAYER_MAX_PLAYERS - 1 && i < joystickCount; ++i) {
        multiplayerControllers[i] = SDL_JoystickOpen(i);
    }
}

void MultiplayerResetPlayerStates()
{
    memset(multiplayerPlayerStates, 0, sizeof(multiplayerPlayerStates));
}

void MultiplayerCopyPlayerZeroToOthers()
{
    for (int i = 1; i < multiplayerPlayerCount; ++i) {
        multiplayerPlayerStates[i] = multiplayerPlayerStates[0];
        // Every player starts at the exact same level spawn coordinates.
        multiplayerPlayerStates[i].mactp = 0;
    }
    // A newly initialized level should begin with its own camera position.
    sharedCameraInitialized = true;
    sharedCameraX = fx;
}

void MultiplayerLoadPlayer(int player)
{
    if (player < 0 || player >= MULTIPLAYER_MAX_PLAYERS)
        return;

    const MultiplayerPlayerState& p = multiplayerPlayerStates[player];
    ma = p.ma - fx; mb = p.mb - fy; mnobia = p.mnobia; mnobib = p.mnobib; mhp = p.mhp;
    mc = p.mc; md = p.md; macttype = p.macttype; atkon = p.atkon;
    atktm = p.atktm; mactsok = p.mactsok; msstar = p.msstar;
    mactp = p.mactp; mact = p.mact;
    mtype = p.mtype; mxtype = p.mxtype; mtm = p.mtm; mzz = p.mzz;
    mzimen = p.mzimen; mrzimen = p.mrzimen; mkasok = p.mkasok;
    mmuki = p.mmuki; mmukitm = p.mmukitm; mjumptm = p.mjumptm;
    mkeytm = p.mkeytm; mcleartm = p.mcleartm;
    mmutekitm = p.mmutekitm; mmutekion = p.mmutekion;
    mztm = p.mztm; mztype = p.mztype;
    for (int i = 0; i < 7; ++i)
        actaon[i] = p.actaon[i];
    mmsgtm = p.mmsgtm; mmsgtype = p.mmsgtype;
}

void MultiplayerSavePlayer(int player)
{
    if (player < 0 || player >= MULTIPLAYER_MAX_PLAYERS)
        return;

    MultiplayerPlayerState& p = multiplayerPlayerStates[player];
    p.ma = ma + fx; p.mb = mb + fy; p.mnobia = mnobia; p.mnobib = mnobib; p.mhp = mhp;
    p.mc = mc; p.md = md; p.macttype = macttype; p.atkon = atkon;
    p.atktm = atktm; p.mactsok = mactsok; p.msstar = msstar;
    p.mactp = mactp; p.mact = mact;
    p.mtype = mtype; p.mxtype = mxtype; p.mtm = mtm; p.mzz = mzz;
    p.mzimen = mzimen; p.mrzimen = mrzimen; p.mkasok = mkasok;
    p.mmuki = mmuki; p.mmukitm = mmukitm; p.mjumptm = mjumptm;
    p.mkeytm = mkeytm; p.mcleartm = mcleartm;
    p.mmutekitm = mmutekitm; p.mmutekion = mmutekion;
    p.mztm = mztm; p.mztype = mztype;
    for (int i = 0; i < 7; ++i)
        p.actaon[i] = actaon[i];
    p.mmsgtm = mmsgtm; p.mmsgtype = mmsgtype;
}

bool MultiplayerShouldUpdateWorld()
{
    return multiplayerWorldUpdatePass != 0;
}

void MultiplayerRefreshControllers()
{
    MultiplayerInitialize();

    // SDL 1.2 does not provide joystick-added/removed events. Re-enumerate
    // the joystick subsystem periodically so unplugged and reconnected pads
    // are reflected in the player list.
    if (++controllerRefreshFrames < 30)
        return;
    controllerRefreshFrames = 0;

    for (int i = 0; i < MULTIPLAYER_MAX_PLAYERS; ++i) {
        SDL_Joystick* pad = multiplayerControllers[i];
        if (pad) {
            if (pad == joystick)
                joystick = 0;
            SDL_JoystickClose(pad);
            multiplayerControllers[i] = 0;
        }
    }

    SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) < 0)
        return;

    int joystickCount = SDL_NumJoysticks();
    int detectedPlayers = joystickCount + 1;
    if (detectedPlayers > MULTIPLAYER_MAX_PLAYERS)
        detectedPlayers = MULTIPLAYER_MAX_PLAYERS;

    for (int i = 0; i < detectedPlayers - 1; ++i) {
        multiplayerControllers[i] = SDL_JoystickOpen(i);
        if (i == 0)
            joystick = multiplayerControllers[i];
    }

    MultiplayerSetPlayerCount(detectedPlayers);
}

int MultiplayerGetPlayerCount()
{
    // Do not re-enumerate SDL joysticks here: this getter is called many
    // times per frame throughout gameplay. Refreshing from it repeatedly
    // caused SDL_QuitSubSystem/SDL_InitSubSystem to run during active play.
    MultiplayerInitialize();
    return multiplayerPlayerCount;
}

SDL_Joystick* MultiplayerGetController(int player)
{
    MultiplayerInitialize();
    if (player <= 0 || player >= multiplayerPlayerCount ||
        player >= MULTIPLAYER_MAX_PLAYERS)
        return 0;
    int controllerIndex = player - 1;
    return multiplayerControllers[controllerIndex];
}

void MultiplayerSetPlayerCount(int count)
{
    if (count < 1) count = 1;
    if (count > MULTIPLAYER_MAX_PLAYERS) count = MULTIPLAYER_MAX_PLAYERS;
    if (count > multiplayerPlayerCount) {
        // A returning controller rejoins with a fresh copy of Player 1's
        // current state instead of resetting every active player's progress.
        for (int i = multiplayerPlayerCount; i < count; ++i)
            multiplayerPlayerStates[i] = multiplayerPlayerStates[0];
    }
    multiplayerPlayerCount = count;
}

void MultiplayerHandleTitleInput()
{
    // Keep the title-screen player list in sync with controller hot-plugging.
    MultiplayerRefreshControllers();
}

bool MultiplayerAllPlayersDead()
{
    for (int i = 0; i < multiplayerPlayerCount; ++i) {
        if (multiplayerPlayerStates[i].mtype != 200 || multiplayerPlayerStates[i].mtm < 100)
            return false;
    }
    return true;
}

void MultiplayerUpdateSharedCamera()
{
    int cameraX = fx;

    bool found = false;
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;

    // Dead players do not pull the shared camera away from the survivors.
    for (int i = 0; i < multiplayerPlayerCount; ++i) {
        const MultiplayerPlayerState& p = multiplayerPlayerStates[i];
        if (p.mtype == 200 || p.mhp <= 0)
            continue;

        int playerLeft = p.ma;
        int playerRight = p.ma + p.mnobia;
        int playerTop = p.mb;
        int playerBottom = p.mb + p.mnobib;

        if (!found) {
            left = playerLeft;
            right = playerRight;
            top = playerTop;
            bottom = playerBottom;
            found = true;
        } else {
            if (playerLeft < left) left = playerLeft;
            if (playerRight > right) right = playerRight;
            if (playerTop < top) top = playerTop;
            if (playerBottom > bottom) bottom = playerBottom;
        }
    }

    // If every player is dead, leave the last camera position unchanged.
    if (!found)
        return;

    // Follow the group horizontally, but keep the camera locked to its
    // existing vertical position so it never bobs up and down.
    cameraX = (left + right) / 2 - fxmax / 2;

    if (cameraX < 0) cameraX = 0;
    if (!sharedCameraInitialized) {
        sharedCameraX = fx;
        sharedCameraInitialized = true;
    }

    // Ease toward the group instead of snapping. The minimum one-unit step
    // prevents the camera from getting stuck just short of its target.
    int difference = cameraX - sharedCameraX;
    if (difference != 0) {
        int step = difference / 5;
        if (step == 0) step = difference > 0 ? 1 : -1;
        sharedCameraX += step;
    }

    fx = sharedCameraX;
    // fy intentionally remains unchanged (steady Y-axis).
    fzx = fx;
}

static SDL_Joystick* CurrentPlayerJoystick()
{
    MultiplayerInitialize();
    if (multiplayerPlayerIndex < 1)
        return 0;

    // Player 2 uses controller 1, player 3 uses controller 2, etc.
    int index = multiplayerPlayerIndex - 1;
    if (index < 0 || index >= MULTIPLAYER_MAX_PLAYERS)
        return 0;
    return multiplayerControllers[index];
}

static bool JoystickAxisLeft(SDL_Joystick* pad)
{
    return pad && SDL_JoystickGetAxis(pad, JOYSTICK_XAXIS) < -10000;
}

static bool JoystickAxisRight(SDL_Joystick* pad)
{
    return pad && SDL_JoystickGetAxis(pad, JOYSTICK_XAXIS) > 10000;
}

static bool JoystickAxisDown(SDL_Joystick* pad)
{
    return pad && SDL_JoystickGetAxis(pad, JOYSTICK_YAXIS) > 10000;
}

static bool JoystickJump(SDL_Joystick* pad)
{
    return pad && SDL_JoystickGetButton(pad, JOYSTICK_JUMP) != 0;
}

bool MultiplayerInputLeft()
{
    if (multiplayerPlayerIndex == 0) {
        return CheckHitKey(KEY_INPUT_LEFT) != 0;
    }
    return JoystickAxisLeft(CurrentPlayerJoystick());
}

bool MultiplayerInputRight()
{
    if (multiplayerPlayerIndex == 0) {
        return CheckHitKey(KEY_INPUT_RIGHT) != 0;
    }
    return JoystickAxisRight(CurrentPlayerJoystick());
}

bool MultiplayerInputDown()
{
    if (multiplayerPlayerIndex == 0) {
        return CheckHitKey(KEY_INPUT_DOWN) != 0;
    }
    return JoystickAxisDown(CurrentPlayerJoystick());
}

bool MultiplayerInputJump()
{
    if (multiplayerPlayerIndex == 0) {
        return CheckHitKey(KEY_INPUT_Z) || CheckHitKey(KEY_INPUT_UP);
    }
    return JoystickJump(CurrentPlayerJoystick());
}
