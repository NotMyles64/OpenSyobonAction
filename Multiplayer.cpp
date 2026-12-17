#include "main.h"
#include <string.h>

MultiplayerPlayerState multiplayerPlayerStates[MULTIPLAYER_MAX_PLAYERS];
int multiplayerPlayerCount = 1;
int multiplayerPlayerIndex = 0;
int multiplayerWorldUpdatePass = 1;
int multiplayerBatchRendering = 0;

static SDL_Joystick* multiplayerControllers[MULTIPLAYER_MAX_PLAYERS] = { 0 };
static bool multiplayerInputInitialized = false;
static bool multiplayerF2WasDown = false;

void MultiplayerInitialize()
{
    if (multiplayerInputInitialized)
        return;

    multiplayerInputInitialized = true;
    multiplayerControllers[0] = joystick;

    int joystickCount = SDL_NumJoysticks();
    for (int i = 1; i < MULTIPLAYER_MAX_PLAYERS && i < joystickCount; ++i) {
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
        // Keep the starting characters from occupying exactly the same spot.
        multiplayerPlayerStates[i].ma += i * 3400;
        multiplayerPlayerStates[i].mactp = 0;
    }
}

void MultiplayerLoadPlayer(int player)
{
    if (player < 0 || player >= MULTIPLAYER_MAX_PLAYERS)
        return;

    const MultiplayerPlayerState& p = multiplayerPlayerStates[player];
    ma = p.ma; mb = p.mb; mnobia = p.mnobia; mnobib = p.mnobib; mhp = p.mhp;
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
    fx = p.fx; fy = p.fy; fzx = p.fzx; fzy = p.fzy;
}

void MultiplayerSavePlayer(int player)
{
    if (player < 0 || player >= MULTIPLAYER_MAX_PLAYERS)
        return;

    MultiplayerPlayerState& p = multiplayerPlayerStates[player];
    p.ma = ma; p.mb = mb; p.mnobia = mnobia; p.mnobib = mnobib; p.mhp = mhp;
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
    p.fx = fx; p.fy = fy; p.fzx = fzx; p.fzy = fzy;
}

bool MultiplayerShouldUpdateWorld()
{
    return multiplayerWorldUpdatePass != 0;
}

bool MultiplayerIsBatchRendering()
{
    return multiplayerBatchRendering != 0;
}

int MultiplayerGetPlayerCount()
{
    return multiplayerPlayerCount;
}

void MultiplayerSetPlayerCount(int count)
{
    if (count < 1) count = 1;
    if (count > MULTIPLAYER_MAX_PLAYERS) count = MULTIPLAYER_MAX_PLAYERS;
    if (count != multiplayerPlayerCount) {
        multiplayerPlayerCount = count;
        MultiplayerResetPlayerStates();
    }
}

void MultiplayerHandleTitleInput()
{
    bool down = CheckHitKey(KEY_INPUT_F2) != 0;
    if (down && !multiplayerF2WasDown) {
        MultiplayerSetPlayerCount(multiplayerPlayerCount % MULTIPLAYER_MAX_PLAYERS + 1);
    }
    multiplayerF2WasDown = down;
}

bool MultiplayerAllPlayersDead()
{
    for (int i = 0; i < multiplayerPlayerCount; ++i) {
        if (multiplayerPlayerStates[i].mtype != 200)
            return false;
    }
    return true;
}

void MultiplayerGetViewport(int player, int count, SDL_Rect* rect)
{
    if (!rect)
        return;

    int columns = 1;
    int rows = 1;
    if (count == 2) {
        columns = 2;
        rows = 1;
    } else if (count <= 4) {
        columns = 2;
        rows = 2;
    } else {
        columns = 4;
        rows = 2;
    }

    int cellWidth = 480 / columns;
    int cellHeight = 420 / rows;
    rect->x = (player % columns) * cellWidth;
    rect->y = (player / columns) * cellHeight;
    rect->w = (player == columns - 1) ? 480 - rect->x : cellWidth;
    rect->h = (player / columns == rows - 1) ? 420 - rect->y : cellHeight;
}

static SDL_Joystick* CurrentPlayerJoystick()
{
    MultiplayerInitialize();
    if (multiplayerPlayerIndex < 2)
        return 0;

    int index = multiplayerPlayerIndex - 2;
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
        bool keyboard = CheckHitKey(KEY_INPUT_LEFT) != 0;
        return keyboard || (multiplayerPlayerCount == 1 && JoystickAxisLeft(joystick));
    }
    if (multiplayerPlayerIndex == 1)
        return CheckHitKey(SDLK_a) != 0;
    return JoystickAxisLeft(CurrentPlayerJoystick());
}

bool MultiplayerInputRight()
{
    if (multiplayerPlayerIndex == 0) {
        bool keyboard = CheckHitKey(KEY_INPUT_RIGHT) != 0;
        return keyboard || (multiplayerPlayerCount == 1 && JoystickAxisRight(joystick));
    }
    if (multiplayerPlayerIndex == 1)
        return CheckHitKey(SDLK_d) != 0;
    return JoystickAxisRight(CurrentPlayerJoystick());
}

bool MultiplayerInputDown()
{
    if (multiplayerPlayerIndex == 0) {
        bool keyboard = CheckHitKey(KEY_INPUT_DOWN) != 0;
        return keyboard || (multiplayerPlayerCount == 1 && JoystickAxisDown(joystick));
    }
    if (multiplayerPlayerIndex == 1)
        return CheckHitKey(SDLK_s) != 0;
    return JoystickAxisDown(CurrentPlayerJoystick());
}

bool MultiplayerInputJump()
{
    if (multiplayerPlayerIndex == 0) {
        bool keyboard = CheckHitKey(KEY_INPUT_Z) || CheckHitKey(KEY_INPUT_UP);
        return keyboard || (multiplayerPlayerCount == 1 && JoystickJump(joystick));
    }
    if (multiplayerPlayerIndex == 1)
        return CheckHitKey(SDLK_w) || CheckHitKey(SDLK_SPACE);
    return JoystickJump(CurrentPlayerJoystick());
}
