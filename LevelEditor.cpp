// Include the standard library before main.h: the legacy game header
// defines macros named byte and end(), which otherwise pollute STL headers.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#include "LevelEditor.h"
#include "Multiplayer.h"

// Only the game state touched by the editor is imported here. Avoid main.h:
// its legacy end()/byte macros leak into unrelated C++ library code.
extern int mainZ, sta, stb, stc;
extern int zxon, maintm, nokori, over, fast, trap, tyuukan;
extern int ma, mb, stagecolor;
extern Mix_Music* otom[6];
extern SDL_Surface* grap[161][8];
void bgmchange(Mix_Music* music);

namespace {
const int kEditorRows = 17;
const int kMaximumWidth = 5000;
const int kMaximumPlaytestBlocks = 600;
const int kMaximumEditorPlayers = MULTIPLAYER_MAX_PLAYERS;
const int kPalettePageSize = 30;
// Raw SDL joystick indices for the Nintendo Switch Pro layout.
// Face buttons: B=0, A=1, Y=2, X=3, Minus=4, Plus=6.
// Shoulder buttons: L=9, R=10. ZL is read from its raw button/trigger axis.
const int kEditorButtonCount = 16;
const int kEditorSwitchA = 1;
const int kEditorSwitchB = 0;
const int kEditorSwitchX = 3;
const int kEditorSwitchL = 9;
const int kEditorSwitchZL = 11;
const int kEditorSwitchZLAxis = 4;
const int kEditorGenericA = 0;
const int kEditorGenericB = 1;
const int kEditorGenericX = 2;
const int kEditorGenericL1 = 4;
const int kEditorGenericR1 = 5;
static const int kSupportedTileIds[] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    16, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
    40, 41, 43, 44,
    50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60,
    80, 81, 82, 83, 84, 85, 86, 98
};
const int kSupportedTileCount = sizeof(kSupportedTileIds) / sizeof(kSupportedTileIds[0]);
const char* kSavePath = "custom_levels/last.syo";

std::vector<unsigned char> editorTiles;
std::vector<unsigned char> editorBlockKind;
std::vector<unsigned char> editorBreakOnContact;
std::vector<unsigned char> editorReward;
std::vector<LevelEditorEntity> editorEntities;
bool entityLayerVisible = true;
int editorWidth = 100;
int selectedTiles[kMaximumEditorPlayers] = {1, 1, 1, 1, 1, 1, 1, 1};
double editorCursorColumn[kMaximumEditorPlayers] = {0};
double editorCursorRow[kMaximumEditorPlayers] = {0};
bool editorCursorInitialized[kMaximumEditorPlayers] = {false};
bool gamepadButtonWasDown[kMaximumEditorPlayers][16] = {{false}};
int brushToastFrames[kMaximumEditorPlayers] = {0};
int palettePage = 0;
bool controlsOpen = false;
int selectedColumn = -1;
int selectedRow = -1;
bool selectedTileValid = false;
bool paletteOpen = false;
bool gridVisible = true;
bool linkingMode = false;
bool trapPlacementMode = false;
int editorLayer = 0;
bool eraseMode = false;
int eraseButtonX = 0, eraseButtonY = 40;
bool eraseButtonDragging = false, eraseButtonMoved = false;
int eraseDragOffsetX = 0, eraseDragOffsetY = 0;
int selectedTrapType = 51;
int linkingEntityIndex = -1;
const int kEditableTrapTypes[] = {1, 2, 5, 40, 50, 51, 52, 100, 101, 102, 103, 104, 105, 180, 200, 300, 500};
const int kEditableTrapTypeCount = sizeof(kEditableTrapTypes) / sizeof(kEditableTrapTypes[0]);
const char* TrapName(int type) { switch(type) {
case 1:return "V. Pipe End"; case 2:return "V. Pipe Line"; case 5:return "H. Pipe Line"; case 40:return "H. Pipe End"; case 50:return "Fixed V. Pipe End(?)"; case 51:return "Brown Falling Bricks"; case 52:return "Brown Falling Ground"; case 100:return "Shooting Up Fish"; case 101:return "Shooting Down Fish"; case 102:return "Onion Rain"; case 103:return "Laser Shooter"; case 104:return "Crazy Laser Shooter"; case 105:return "Unknown"; case 180:return "Fireball Shooter"; case 200:return "Castle.. Blocks?"; case 300:return "Goal!"; case 500:return "Checkpoint"; default:return "Unknown Trap"; } }
const char* EditorLayerName() { static const char* names[]={"Tiles","Traps","Enemys","Scenery"}; return names[std::max(0,std::min(3,editorLayer))]; }
bool inspectorOpen = false;
bool playtesting = false;
bool loggerOpen = false;
bool originalStagePickerOpen = false;
int originalStagePickerSelection = 0;
struct OriginalStageChoice { int a, b, c; const char* label; };
const OriginalStageChoice kOriginalStages[] = {
    {1, 1, 0, "1-1"},
    {1, 2, 0, "1-2 Part 1"}, {1, 2, 1, "1-2 Part 2"},
    {1, 2, 2, "1-2 Part 3"},
    {1, 3, 6, "1-3 Bonus"}, {1, 3, 0, "1-3"},
    {1, 3, 1, "1-3 Part 2"}, {1, 3, 5, "1-3 Part 3"},
    {1, 4, 0, "1-4"}, {2, 1, 0, "2-1"},
    {2, 2, 0, "2-2 Part 1"}, {2, 2, 1, "2-2 Part 2"},
    {2, 2, 2, "2-2 Part 3"}, {2, 3, 0, "2-3"},
    {2, 4, 1, "2-4 Part 2"}, {2, 4, 2, "2-4 Part 3"},
    {3, 1, 0, "3-1"}
};
const int kOriginalStageCount = sizeof(kOriginalStages) / sizeof(kOriginalStages[0]);
int hoveredTileId = 0;
int hoveredColumn = -1;
int hoveredRow = -1;
double cameraColumn = 0.0;
double cameraRow = 0.0;
double zoom = 0.70;
bool previousLeftMouse = false;
bool previousRightMouse = false;
bool previousKeys[SDLK_LAST];
std::string statusText;
int statusFrames = 0;

// Used by the save-file loader before its implementation below.
bool IsSupportedTileId(int tile);

int IndexFor(int column, int row)
{
    return row * editorWidth + column;
}

unsigned char& TileAt(int column, int row)
{
    return editorTiles[IndexFor(column, row)];
}

void SetStatus(const std::string& message, int frames = 180)
{
    statusText = message;
    statusFrames = frames;
}

bool KeyPressed(int key)
{
    bool down = CheckHitKey(key) != 0;
    bool pressed = down && !previousKeys[key];
    previousKeys[key] = down;
    return pressed;
}

bool ShiftDown()
{
    return CheckHitKey(SDLK_LSHIFT) || CheckHitKey(SDLK_RSHIFT);
}

bool ControlDown()
{
    return CheckHitKey(SDLK_LCTRL) || CheckHitKey(SDLK_RCTRL);
}

int TileCount()
{
    int count = 0;
    for (size_t i = 0; i < editorTiles.size(); ++i) {
        if (editorTiles[i] != 0)
            ++count;
    }
    return count;
}

void CreateDefaultLevel()
{
    editorWidth = 100;
    editorTiles.assign(editorWidth * kEditorRows, 0);
    editorBlockKind.assign(editorWidth * kEditorRows, 0);
    editorBreakOnContact.assign(editorWidth * kEditorRows, 0);
    editorReward.assign(editorWidth * kEditorRows, 0);

    // A short, safe starter floor makes the first playtest immediately usable.
    for (int column = 0; column < editorWidth; ++column) {
        TileAt(column, 15) = 5;
        TileAt(column, 16) = 6;
    }
}

bool SaveLevel()
{
#ifdef _WIN32
    _mkdir("custom_levels");
#else
    mkdir("custom_levels", 0755);
#endif

    std::ofstream file(kSavePath);
    if (!file.good())
        return false;

    file << "SYOBON_CUSTOM_LEVEL 2\n";
    file << editorWidth << " " << kEditorRows << "\n";
    for (int row = 0; row < kEditorRows; ++row) {
        for (int column = 0; column < editorWidth; ++column) {
            if (column)
                file << ' ';
            int index = IndexFor(column, row);
            file << static_cast<int>(editorTiles[index]) << ' '
                 << static_cast<int>(editorBlockKind[index]) << ' '
                 << static_cast<int>(editorBreakOnContact[index]) << ' '
                 << static_cast<int>(editorReward[index]);
        }
        file << '\n';
    }
    return file.good();
}

bool LoadLevel()
{
    std::ifstream file(kSavePath);
    if (!file.good())
        return false;

    std::string magic;
    int version = 0;
    int width = 0;
    int height = 0;
    if (!(file >> magic >> version) ||
        magic != "SYOBON_CUSTOM_LEVEL" || (version != 1 && version != 2) ||
        !(file >> width >> height) ||
        width < 20 || width > kMaximumWidth ||
        height != kEditorRows) {
        return false;
    }

    std::vector<unsigned char> loaded(width * kEditorRows, 0);
    std::vector<unsigned char> loadedKind(width * kEditorRows, 0);
    std::vector<unsigned char> loadedBreak(width * kEditorRows, 0);
    std::vector<unsigned char> loadedReward(width * kEditorRows, 0);
    for (int row = 0; row < kEditorRows; ++row) {
        for (int column = 0; column < width; ++column) {
            int value = 0;
            int kind = 0, breaks = 0, reward = 0;
            if (!(file >> value) || !IsSupportedTileId(value))
                return false;
            if (version >= 2 && (!(file >> kind >> breaks >> reward) ||
                kind < 0 || kind > 1 || breaks < 0 || breaks > 1 ||
                reward < 0 || reward > 4))
                return false;
            int index = row * width + column;
            loaded[index] = static_cast<unsigned char>(value);
            loadedKind[index] = static_cast<unsigned char>(kind);
            loadedBreak[index] = static_cast<unsigned char>(breaks);
            loadedReward[index] = static_cast<unsigned char>(reward);
        }
    }

    editorWidth = width;
    editorTiles.swap(loaded);
    editorBlockKind.swap(loadedKind);
    editorBreakOnContact.swap(loadedBreak);
    editorReward.swap(loadedReward);
    return true;
}

void ResizeLevel(int newWidth)
{
    if (newWidth < 20 || newWidth > kMaximumWidth)
        return;
    if (newWidth < editorWidth) {
        for (int row = 0; row < kEditorRows; ++row) {
            for (int column = newWidth; column < editorWidth; ++column) {
                if (TileAt(column, row) != 0) {
                    SetStatus("Cannot shrink: tiles exist past the new edge.");
                    return;
                }
            }
        }
    }

    std::vector<unsigned char> resized(newWidth * kEditorRows, 0);
    std::vector<unsigned char> resizedKind(newWidth * kEditorRows, 0);
    std::vector<unsigned char> resizedBreak(newWidth * kEditorRows, 0);
    std::vector<unsigned char> resizedReward(newWidth * kEditorRows, 0);
    int copyWidth = std::min(editorWidth, newWidth);
    for (int row = 0; row < kEditorRows; ++row) {
        for (int column = 0; column < copyWidth; ++column) {
            int oldIndex = IndexFor(column, row);
            int newIndex = row * newWidth + column;
            resized[newIndex] = editorTiles[oldIndex];
            resizedKind[newIndex] = editorBlockKind[oldIndex];
            resizedBreak[newIndex] = editorBreakOnContact[oldIndex];
            resizedReward[newIndex] = editorReward[oldIndex];
        }
    }
    editorTiles.swap(resized);
    editorBlockKind.swap(resizedKind);
    editorBreakOnContact.swap(resizedBreak);
    editorReward.swap(resizedReward);
    editorWidth = newWidth;
    cameraColumn = std::max(0.0, std::min(cameraColumn,
                       std::max(0.0, editorWidth - 1.0)));
    SetStatus("Level width changed to " + std::to_string(editorWidth) + " columns.");
}

void MoveSelection(int dx, int dy)
{
    if (!selectedTileValid)
        return;

    int newColumn = selectedColumn + dx;
    int newRow = selectedRow + dy;
    if (newColumn < 0 || newColumn >= editorWidth ||
        newRow < 0 || newRow >= kEditorRows)
        return;
    if (TileAt(newColumn, newRow) != 0) {
        SetStatus("Selected tile cannot move into an occupied cell.");
        return;
    }

    int oldIndex = IndexFor(selectedColumn, selectedRow);
    int newIndex = IndexFor(newColumn, newRow);
    editorTiles[newIndex] = editorTiles[oldIndex];
    editorBlockKind[newIndex] = editorBlockKind[oldIndex];
    editorBreakOnContact[newIndex] = editorBreakOnContact[oldIndex];
    editorReward[newIndex] = editorReward[oldIndex];
    editorTiles[oldIndex] = 0;
    editorBlockKind[oldIndex] = 0;
    editorBreakOnContact[oldIndex] = 0;
    editorReward[oldIndex] = 0;
    selectedColumn = newColumn;
    selectedRow = newRow;
}

int SupportedTileIndex(int tile)
{
    for (int i = 0; i < kSupportedTileCount; ++i) {
        if (kSupportedTileIds[i] == tile)
            return i;
    }
    return -1;
}

bool IsSupportedTileId(int tile)
{
    return tile == 0 || SupportedTileIndex(tile) >= 0;
}

void SetBrush(int player, int tile)
{
    if (player < 0 || player >= kMaximumEditorPlayers ||
        SupportedTileIndex(tile) < 0)
        return;
    if (selectedTiles[player] != tile) {
        selectedTiles[player] = tile;
        brushToastFrames[player] = 90;
    }
}

void CycleBrush(int player, int direction)
{
    if (player < 0 || player >= kMaximumEditorPlayers || direction == 0)
        return;
    int index = SupportedTileIndex(selectedTiles[player]);
    if (index < 0) index = 0;
    index = (index + direction + kSupportedTileCount) % kSupportedTileCount;
    SetBrush(player, kSupportedTileIds[index]);
}

void SelectBrushFromWheel(int wheel, int player)
{
    if (wheel == 0 || player < 0 || player >= kMaximumEditorPlayers)
        return;
    int index = SupportedTileIndex(selectedTiles[player]);
    if (index < 0) index = 0;
    while (wheel > 0) {
        index = (index + 1) % kSupportedTileCount;
        --wheel;
    }
    while (wheel < 0) {
        index = (index - 1 + kSupportedTileCount) % kSupportedTileCount;
        ++wheel;
    }
    SetBrush(player, kSupportedTileIds[index]);
}

void EditorPlayerColor(int player, Uint8& red, Uint8& green, Uint8& blue)
{
    static const Uint8 colors[8][3] = {
        {245, 245, 255}, {85, 155, 255}, {255, 100, 100}, {100, 230, 130},
        {245, 215, 80}, {190, 130, 255}, {80, 220, 215}, {255, 155, 75}
    };
    if (player < 0 || player >= kMaximumEditorPlayers)
        player = 0;
    red = colors[player][0];
    green = colors[player][1];
    blue = colors[player][2];
}

const char* TileName(int tile)
{
    static const char* names[45] = {
        "Empty", "Brick", "Coin block", "Used coin block", "Hard block",
        "Ground", "Ground alt.", "Hidden block", "Cloud block", "Coin",
        "Spike", "Removed", "Removed", "Removed", "Removed", "Removed",
        "Spring", "Removed", "Removed", "Removed",
        "Yellow platform", "Yellow platform", "Yellow platform",
        "Yellow platform", "Yellow platform", "Yellow platform",
        "Yellow platform", "Yellow platform", "Yellow platform",
        "Yellow platform", "Checkpoint flag", "Removed", "Removed",
        "Removed", "Removed", "Removed", "Removed", "Removed",
        "Removed", "Removed", "Vertical pipe end", "Vertical pipe middle",
        "Removed", "Horizontal pipe end", "Horizontal pipe middle"
    };
    if (tile >= 50 && tile <= 60) {
        static const char* enemies[11] = {
            "Onion", "Turtle Onion", "Closed Turtle Onion", "Fish",
            "Spiky Onion", "Bear", "Throwing Guy", "Airplane Onion",
            "Cape Guy", "Fire Shard", "Fire Blast"
        };
        return enemies[tile - 50];
    }
    if (tile >= 80 && tile <= 86) {
        static const char* backgrounds[7] = {
            "Big Bush", "Tiny Bush", "Cloud Guy", "Castle",
            "Mini Cloud Guy", "Tree", "Lava"
        };
        return backgrounds[tile - 80];
    }
    return tile >= 0 && tile <= 44 ? names[tile] : "Unknown";
}

bool IsInvisibleTile(int tile)
{
    return (tile >= 11 && tile <= 15) ||
           (tile >= 17 && tile <= 19) ||
           (tile >= 31 && tile <= 39) || tile == 42;
}

bool IsNonSolidInvisibleTile(int tile)
{
    return tile >= 31 && tile <= 39;
}

void TileColor(int tile, Uint8& red, Uint8& green, Uint8& blue)
{
    switch (tile) {
    case 1: red = 150; green = 87; blue = 52; break;
    case 2: red = 95; green = 155; blue = 215; break;
    case 3: red = 185; green = 185; blue = 185; break;
    case 4: red = 115; green = 115; blue = 125; break;
    case 5: red = 70; green = 170; blue = 70; break;
    case 6: red = 55; green = 105; blue = 55; break;
    case 7: red = 110; green = 65; blue = 160; break;
    case 8: red = 185; green = 135; blue = 65; break;
    case 9: red = 235; green = 195; blue = 55; break;
    case 10: red = 75; green = 175; blue = 175; break;
    case 11: red = 180; green = 95; blue = 95; break;
    case 12: red = 110; green = 145; blue = 205; break;
    case 13: red = 175; green = 125; blue = 195; break;
    case 14: red = 190; green = 155; blue = 90; break;
    case 15: red = 85; green = 145; blue = 105; break;
    case 16: red = 165; green = 165; blue = 90; break;
    case 17: red = 120; green = 120; blue = 180; break;
    case 18: red = 190; green = 115; blue = 155; break;
    case 20: case 21: case 22: case 23: case 24:
    case 25: case 26: case 27: case 28: case 29:
        red = 90; green = 145; blue = 185; break;
    case 30: red = 210; green = 70; blue = 70; break;
    case 40: case 41: case 43: case 44:
        red = 210; green = 120; blue = 65; break;
    case 50: case 51: case 52: case 53: case 54: case 55: case 56: case 57: case 58: case 59:
    case 60: case 61: case 62: case 63: case 64: case 65: case 66: case 67: case 68: case 69:
    case 70: case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 78: case 79:
        red = 210; green = 105; blue = 95; break;
    case 80: case 81: case 82: case 83: case 84: case 85: case 86: case 87: case 88: case 89:
        red = 115; green = 150; blue = 185; break;
    case 99: red = 245; green = 205; blue = 70; break;
    default: red = 130; green = 160; blue = 190; break;
    }
}

Uint32 Rgb(Uint8 red, Uint8 green, Uint8 blue)
{
    return SDL_MapRGB(screen->format, red, green, blue);
}

void FillBox(int x, int y, int width, int height, Uint32 color)
{
    SDL_Rect rectangle;
    rectangle.x = static_cast<Sint16>(x);
    rectangle.y = static_cast<Sint16>(y);
    rectangle.w = static_cast<Uint16>(std::max(0, width));
    rectangle.h = static_cast<Uint16>(std::max(0, height));
    SDL_FillRect(screen, &rectangle, color);
}

void DrawPalette(int mouseX, int mouseY)
{
    const int panelX = 5;
    const int panelY = 40;
    const int buttonWidth = 151;
    const int buttonHeight = 19;
    const int rowStep = 20;
    int pageCount = (kSupportedTileCount + kPalettePageSize - 1) / kPalettePageSize;
    FillBox(panelX, panelY, 320, 360, Rgb(28, 32, 45));
    rectangleColor(screen, panelX, panelY, panelX + 319, panelY + 359,
                   Rgb(115, 125, 145));
    DrawFormatString(panelX + 8, panelY + 5, Rgb(245, 245, 245),
                     "BRUSH PALETTE");
    DrawFormatString(panelX + 190, panelY + 5, Rgb(155, 205, 245),
                     "PAGE %d/%d", palettePage + 1, pageCount);
    DrawFormatString(panelX + 8, panelY + 22, Rgb(155, 175, 200),
                     "Choose a tile   [ / ] changes page");

    for (int slot = 0; slot < kPalettePageSize; ++slot) {
        int catalogIndex = palettePage * kPalettePageSize + slot;
        if (catalogIndex >= kSupportedTileCount)
            break;
        int tile = kSupportedTileIds[catalogIndex];
        int column = slot / 15;
        int row = slot % 15;
        int x = panelX + 6 + column * 156;
        int y = panelY + 45 + row * rowStep;
        Uint8 red, green, blue;
        TileColor(tile, red, green, blue);
        FillBox(x, y, buttonWidth - 5, buttonHeight, Rgb(38, 43, 57));
        if (tile == 1 && grap[1][4]) {
            DrawExtendGraphZ(x + 3, y + 3, 13, 13, grap[1][4], 0);
        } else {
            FillBox(x + 3, y + 3, 13, 13, Rgb(red, green, blue));
        }
        rectangleColor(screen, x + 3, y + 3, x + 15, y + 15,
                       tile == selectedTiles[0] ? Rgb(255, 235, 90)
                                                : Rgb(15, 15, 20));
        char label[48];
        snprintf(label, sizeof(label), "%d %s", tile, TileName(tile));
        DrawString(x + 20, y + 3, label,
                   tile == selectedTiles[0] ? Rgb(255, 235, 90)
                                            : Rgb(230, 235, 245));
        if (mouseX >= x && mouseX < x + buttonWidth - 5 &&
            mouseY >= y && mouseY < y + buttonHeight) {
            rectangleColor(screen, x, y, x + buttonWidth - 6,
                           y + buttonHeight - 1, Rgb(255, 255, 255));
        }
    }
}

bool IsPaletteClick(int mouseX, int mouseY, int& clickedTile)
{
    const int panelX = 5;
    const int panelY = 40;
    const int buttonWidth = 151;
    const int buttonHeight = 19;
    const int rowStep = 20;
    for (int slot = 0; slot < kPalettePageSize; ++slot) {
        int catalogIndex = palettePage * kPalettePageSize + slot;
        if (catalogIndex >= kSupportedTileCount)
            break;
        int column = slot / 15;
        int row = slot % 15;
        int x = panelX + 6 + column * 156;
        int y = panelY + 45 + row * rowStep;
        if (mouseX >= x && mouseX < x + buttonWidth - 5 &&
            mouseY >= y && mouseY < y + buttonHeight) {
            clickedTile = kSupportedTileIds[catalogIndex];
            return true;
        }
    }
    return false;
}
} // namespace

int LevelEditorCopyTrapEntities(LevelEditorEntity* target, int maxCount)
{
    if (!target || maxCount <= 0)
        return 0;
    int copied = 0;
    for (size_t i = 0; i < editorEntities.size() && copied < maxCount; ++i) {
        if (editorEntities[i].kind != 0)
            continue;
        target[copied++] = editorEntities[i];
    }
    return copied;
}

void LevelEditorSetOriginalEntities(const LevelEditorEntity* entities, int count)
{
    editorEntities.clear();
    if (!entities || count <= 0)
        return;
    editorEntities.assign(entities, entities + count);
}

void LevelEditorEnter()
{
    playtesting = false;
    MultiplayerInitialize();
    editorWidth = 100;
    editorTiles.clear();
    CreateDefaultLevel();
    if (LoadLevel())
        SetStatus("Loaded custom_levels/last.syo");
    else
        SetStatus("New level: starter floor created. Ctrl+S saves it.");

    for (int player = 0; player < kMaximumEditorPlayers; ++player) {
        selectedTiles[player] = 1;
        editorCursorColumn[player] = 5.0 + player * 2.0;
        editorCursorRow[player] = 12.0;
        editorCursorInitialized[player] = player == 0;
        brushToastFrames[player] = 0;
        for (int button = 0; button < kEditorButtonCount; ++button)
            gamepadButtonWasDown[player][button] = false;
    }
    palettePage = 0;
    controlsOpen = false;
    selectedTileValid = false;
    selectedColumn = -1;
    selectedRow = -1;
    paletteOpen = false;
    gridVisible = true;
    linkingMode = false;
    trapPlacementMode = false;
    editorLayer = 0; eraseMode = false; eraseButtonDragging = false; eraseButtonMoved = false;
    eraseButtonX = 0; eraseButtonY = 40;
    selectedTrapType = 51;
    linkingEntityIndex = -1;
    inspectorOpen = false;
    loggerOpen = false;
    originalStagePickerOpen = false;
    originalStagePickerSelection = 0;
    hoveredTileId = 0;
    hoveredColumn = -1;
    hoveredRow = -1;
    cameraColumn = 0.0;
    cameraRow = 0.0;
    zoom = 0.70;
    for (int i = 0; i < SDLK_LAST; ++i)
        previousKeys[i] = false;
    previousLeftMouse = false;
    previousRightMouse = false;
    previousLeftMouse = false;
    previousRightMouse = false;
    mainZ = 200;
    SDL_ShowCursor(SDL_ENABLE);
}

void LevelEditorUpdate()
{
    if (playtesting)
        return;

    MultiplayerInitialize();
    SDL_JoystickUpdate();

    int mouseX = -1;
    int mouseY = -1;
    GetMousePosition(&mouseX, &mouseY);
    Uint8 mouseButtons = GetMouseButtons();
    bool leftNow = (mouseButtons & SDL_BUTTON(1)) != 0;
    bool rightNow = (mouseButtons & SDL_BUTTON(3)) != 0;
    bool leftPressed = leftNow && !previousLeftMouse;
    bool rightPressed = rightNow && !previousRightMouse;
    previousLeftMouse = leftNow;
    previousRightMouse = rightNow;

    bool eraseButtonInteraction = false;
    if (leftPressed && mouseX >= eraseButtonX && mouseX < eraseButtonX + 80 &&
        mouseY >= eraseButtonY && mouseY < eraseButtonY + 24) {
        eraseButtonDragging = true;
        eraseButtonMoved = false;
        eraseDragOffsetX = mouseX - eraseButtonX;
        eraseDragOffsetY = mouseY - eraseButtonY;
        eraseButtonInteraction = true;
    }
    if (eraseButtonDragging && leftNow) {
        int nextX = std::max(0, std::min(screen->w - 80, mouseX - eraseDragOffsetX));
        int nextY = std::max(32, std::min(screen->h - 46, mouseY - eraseDragOffsetY));
        if (std::abs(nextX - eraseButtonX) > 2 || std::abs(nextY - eraseButtonY) > 2)
            eraseButtonMoved = true;
        eraseButtonX = nextX;
        eraseButtonY = nextY;
        eraseButtonInteraction = true;
    }
    if (eraseButtonDragging && !leftNow) {
        if (!eraseButtonMoved)
            eraseMode = !eraseMode;
        eraseButtonDragging = false;
        eraseButtonInteraction = true;
        SetStatus(eraseMode ? "Erase tool ON. Drag across tiles to erase." :
                              "Erase tool OFF.");
    }

    if (originalStagePickerOpen) {
        if (KeyPressed(SDLK_ESCAPE) || KeyPressed(SDLK_F9)) {
            originalStagePickerOpen = false;
            SetStatus("Original level picker closed.");
        } else {
            if (KeyPressed(SDLK_UP))
                originalStagePickerSelection = (originalStagePickerSelection + kOriginalStageCount - 1) % kOriginalStageCount;
            if (KeyPressed(SDLK_DOWN))
                originalStagePickerSelection = (originalStagePickerSelection + 1) % kOriginalStageCount;
            if (KeyPressed(SDLK_RETURN)) {
                const OriginalStageChoice& choice = kOriginalStages[originalStagePickerSelection];
                byte originalData[17][5001];
                int originalWidth = 0;
                if (LevelEditorPreloadOriginalStage(choice.a, choice.b, choice.c,
                                                    originalData, &originalWidth)) {
                    editorWidth = originalWidth;
                    editorTiles.assign(editorWidth * kEditorRows, 0);
                    editorBlockKind.assign(editorWidth * kEditorRows, 0);
                    editorBreakOnContact.assign(editorWidth * kEditorRows, 0);
                    editorReward.assign(editorWidth * kEditorRows, 0);
                    for (int row = 0; row < kEditorRows; ++row)
                        for (int column = 0; column < editorWidth; ++column)
                            TileAt(column, row) = originalData[row][column];
                    cameraColumn = 0.0;
                    cameraRow = 0.0;
                    zoom = 0.45;
                    selectedTileValid = false;
                    originalStagePickerOpen = false;
                    SetStatus(std::string("Loaded original level ") + choice.label +
                              " (unknown tile IDs are shown numerically).");
                } else {
                    SetStatus("Could not preload that original level.");
                }
            }
        }
        return;
    }
    if (KeyPressed(SDLK_F9)) {
        controlsOpen = false;
        originalStagePickerOpen = true;
        originalStagePickerSelection = 0;
        SetStatus("Choose an original level to preload.");
        return;
    }

    if (KeyPressed(SDLK_F8))
        controlsOpen = !controlsOpen;
    if (controlsOpen) {
        for (int player = 0; player < kMaximumEditorPlayers; ++player) {
            if (brushToastFrames[player] > 0)
                --brushToastFrames[player];
        }
        return;
    }

    SelectBrushFromWheel(GetMouseWheelDelta(), 0);

    if (KeyPressed(SDLK_F10)) {
        entityLayerVisible = !entityLayerVisible;
        SetStatus(entityLayerVisible ? "Entity layer visible (F10)." : "Entity layer hidden (F10).");
    }
    if (KeyPressed(SDLK_F7)) {
        loggerOpen = !loggerOpen;
        SetStatus(loggerOpen ? "Tile logger enabled (F7)." : "Tile logger hidden (F7).");
    }
    if (KeyPressed(SDLK_TAB)) {
        paletteOpen = !paletteOpen;
        SetStatus(paletteOpen ? "Tile palette opened." : "Tile palette closed.");
    }
    if (KeyPressed(SDLK_RETURN) && selectedTileValid) {
        inspectorOpen = !inspectorOpen;
        SetStatus(inspectorOpen ? "Block properties opened." : "Block properties closed.");
    }
    if (KeyPressed(SDLK_l)) {
        linkingMode = !linkingMode;
        linkingEntityIndex = -1;
        if (linkingMode)
            trapPlacementMode = false;
        SetStatus(linkingMode
            ? "LINK MODE: click a T marker, then click blocks of one matching ID. Right-click unlinks."
            : "Link mode off.");
    }
    if (KeyPressed(SDLK_F6)) {
        editorLayer = (editorLayer + 1) % 4;
        trapPlacementMode = editorLayer == 1;
        linkingMode = false; linkingEntityIndex = -1; eraseMode = false;
        SetStatus(std::string("Editor layer: ") + EditorLayerName());
    }
    if (KeyPressed(SDLK_COMMA) || KeyPressed(SDLK_PERIOD)) {
        int direction = CheckHitKey(SDLK_PERIOD) ? 1 : -1;
        int current = 0;
        for (int i = 0; i < kEditableTrapTypeCount; ++i)
            if (kEditableTrapTypes[i] == selectedTrapType) current = i;
        current = (current + direction + kEditableTrapTypeCount) % kEditableTrapTypeCount;
        selectedTrapType = kEditableTrapTypes[current];
        SetStatus("Trap marker type changed. Use F6 to place T markers.");
    }
    if (KeyPressed(SDLK_g))
        gridVisible = !gridVisible;
    if (KeyPressed(SDLK_HOME)) {
        cameraColumn = 0.0;
        cameraRow = 0.0;
        zoom = 0.70;
    }

    bool plusPressed = KeyPressed(SDLK_EQUALS);
    bool keypadPlusPressed = KeyPressed(SDLK_KP_PLUS);
    bool minusPressed = KeyPressed(SDLK_MINUS);
    bool keypadMinusPressed = KeyPressed(SDLK_KP_MINUS);
    if (plusPressed || keypadPlusPressed)
        zoom = std::min(1.50, zoom + 0.05);
    if (minusPressed || keypadMinusPressed)
        zoom = std::max(0.45, zoom - 0.05);

    if (paletteOpen && editorLayer == 0) {
        int pageCount = (kSupportedTileCount + kPalettePageSize - 1) / kPalettePageSize;
        if (KeyPressed(SDLK_LEFTBRACKET))
            palettePage = (palettePage + pageCount - 1) % pageCount;
        if (KeyPressed(SDLK_RIGHTBRACKET))
            palettePage = (palettePage + 1) % pageCount;
    } else {
        if (KeyPressed(SDLK_LEFTBRACKET))
            ResizeLevel(editorWidth - (ShiftDown() ? 500 : 100));
        if (KeyPressed(SDLK_RIGHTBRACKET))
            ResizeLevel(editorWidth + (ShiftDown() ? 500 : 100));
    }

    if (ControlDown() && KeyPressed(SDLK_s)) {
        SetStatus(SaveLevel() ? "Saved: custom_levels/last.syo"
                              : "Save failed. Check folder permissions.");
    }
    if (ControlDown() && KeyPressed(SDLK_o)) {
        SetStatus(LoadLevel() ? "Loaded: custom_levels/last.syo"
                              : "No valid saved custom level was found.");
        selectedTileValid = false;
    }

    if (KeyPressed(SDLK_BACKSPACE) && selectedTileValid) {
        int index = IndexFor(selectedColumn, selectedRow);
        TileAt(selectedColumn, selectedRow) = 0;
        editorBlockKind[index] = 0;
        editorBreakOnContact[index] = 0;
        editorReward[index] = 0;
        selectedTileValid = false;
        SetStatus("Selected tile deleted.");
    }

    if (selectedTileValid && !ControlDown() && !ShiftDown()) {
        if (KeyPressed(SDLK_w)) MoveSelection(0, -1);
        if (KeyPressed(SDLK_a)) MoveSelection(-1, 0);
        if (KeyPressed(SDLK_s)) MoveSelection(0, 1);
        if (KeyPressed(SDLK_d)) MoveSelection(1, 0);
    }

    if (KeyPressed(SDLK_p)) {
        int blocks = TileCount();
        if (blocks > kMaximumPlaytestBlocks) {
            SetStatus("Playtest limit: 600 placed tiles. Save still supports the full level.");
        } else {
            playtesting = true;
            sta = 1;
            stb = 1;
            stc = 0;
            mainZ = 10;
            zxon = 0;
            maintm = 0;
            nokori = 2;
            over = 0;
            fast = 0;
            trap = 0;
            tyuukan = 0;
            SetStatus("Starting custom level test...");
        }
    }

    const double cameraSpeed = 0.35;
    if (CheckHitKey(KEY_INPUT_LEFT)) cameraColumn -= cameraSpeed;
    if (CheckHitKey(KEY_INPUT_RIGHT)) cameraColumn += cameraSpeed;
    if (CheckHitKey(KEY_INPUT_UP)) cameraRow -= cameraSpeed;
    if (CheckHitKey(KEY_INPUT_DOWN)) cameraRow += cameraSpeed;

    double cellSize = 29.0 * zoom;
    int gridX = (paletteOpen && editorLayer == 0) ? 330 : 0;
    int gridY = 34;
    int viewWidth = std::max(1, screen->w - gridX);
    int viewHeight = std::max(1, screen->h - gridY - 22);
    hoveredTileId = 0;
    hoveredColumn = -1;
    hoveredRow = -1;
    int mouseColumn = -1;
    int mouseRow = -1;
    if (mouseX >= gridX && mouseY >= gridY &&
        mouseY < screen->h - 22) {
        mouseColumn = static_cast<int>(cameraColumn +
                       (mouseX - gridX) / cellSize);
        mouseRow = static_cast<int>(cameraRow +
                       (mouseY - gridY) / cellSize);
        if (mouseColumn >= 0 && mouseColumn < editorWidth &&
            mouseRow >= 0 && mouseRow < kEditorRows) {
            hoveredColumn = mouseColumn;
            hoveredRow = mouseRow;
            hoveredTileId = TileAt(mouseColumn, mouseRow);
        }
    }

    double visibleColumns = viewWidth / cellSize;
    double visibleRows = viewHeight / cellSize;
    cameraColumn = std::max(0.0, std::min(cameraColumn,
                          std::max(0.0, editorWidth - visibleColumns)));
    cameraRow = std::max(0.0, std::min(cameraRow,
                          std::max(0.0, kEditorRows - visibleRows)));

    int clickedEntity = -1;
    if (leftPressed && entityLayerVisible) {
        int bestDistance = 18 * 18;
        for (size_t i = 0; i < editorEntities.size(); ++i) {
            const LevelEditorEntity& entity = editorEntities[i];
            double worldColumn = entity.x / 29.0;
            double worldRow = entity.y / 29.0;
            int ex = gridX + static_cast<int>((worldColumn - cameraColumn) * cellSize);
            int ey = gridY + static_cast<int>((worldRow - cameraRow) * cellSize);
            int dx = mouseX - ex, dy = mouseY - ey;
            int distance = dx * dx + dy * dy;
            if (distance <= bestDistance) {
                bestDistance = distance;
                clickedEntity = static_cast<int>(i);
            }
        }
    }

    bool consumedMapClick = false;
    if (leftPressed && !eraseButtonInteraction && mouseX >= gridX && mouseY >= gridY &&
        mouseY < screen->h - 22 && mouseColumn >= 0 && mouseRow >= 0) {
        if (linkingMode) {
            if (clickedEntity >= 0) {
                if (editorEntities[clickedEntity].kind == 0) {
                    linkingEntityIndex = clickedEntity;
                    SetStatus("Selected T marker. Click blocks with one matching tile ID to link them.");
                } else {
                    SetStatus("Only T trap markers can link to blocks. E markers cannot.");
                }
            } else if (linkingEntityIndex >= 0 && TileAt(mouseColumn, mouseRow) != 0) {
                LevelEditorEntity& trapEntity = editorEntities[linkingEntityIndex];
                int cellIndex = IndexFor(mouseColumn, mouseRow);
                int tileId = TileAt(mouseColumn, mouseRow);
                int existingId = 0;
                if (!trapEntity.linkedCells.empty()) {
                    int first = trapEntity.linkedCells.front();
                    if (first >= 0 && first < static_cast<int>(editorTiles.size()))
                        existingId = editorTiles[first];
                }
                if (existingId != 0 && existingId != tileId) {
                    SetStatus("LINK REJECTED: all blocks linked to one T marker must share the same tile ID.");
                } else {
                    std::vector<int>::iterator it = std::find(
                        trapEntity.linkedCells.begin(), trapEntity.linkedCells.end(), cellIndex);
                    if (it == trapEntity.linkedCells.end()) {
                        trapEntity.linkedCells.push_back(cellIndex);
                        SetStatus("Block linked to T marker.");
                    } else {
                        trapEntity.linkedCells.erase(it);
                        SetStatus("Block unlinked from T marker.");
                    }
                }
            } else {
                SetStatus("LINK MODE: click a T marker first, then its blocks.");
            }
            consumedMapClick = true;
        } else if (editorLayer != 0) {
            LevelEditorEntity entity; entity.kind = editorLayer == 1 ? 0 : editorLayer == 2 ? 1 : 2;
            entity.x = mouseColumn * 29 + 14; entity.y = mouseRow * 29 + 14;
            entity.type = editorLayer == 1 ? selectedTrapType : 0; entity.width = 29; entity.height = 29;
            editorEntities.push_back(entity);
            SetStatus(std::string("Placed ") + (entity.kind == 0 ? "T" : entity.kind == 1 ? "E" : "S") + std::to_string(entity.type));
            consumedMapClick = true;
        }
    }

    if (leftPressed && mouseX >= 0 && mouseY >= 0 && !consumedMapClick) {
        int paletteTile = 0;
        if (paletteOpen && IsPaletteClick(mouseX, mouseY, paletteTile)) {
            SetBrush(0, paletteTile);
            selectedTileValid = false;
        } else if (mouseColumn >= 0 && ShiftDown() &&
                   mouseRow >= 0 && TileAt(mouseColumn, mouseRow) != 0) {
            selectedColumn = mouseColumn;
            selectedRow = mouseRow;
            SetBrush(0, TileAt(mouseColumn, mouseRow));
            selectedTileValid = true;
            SetStatus("Tile selected. Move it with WASD; Backspace deletes it.");
        } else if (ShiftDown()) {
            selectedTileValid = false;
        }
    }

    if (!linkingMode && editorLayer == 0 && !inspectorOpen && !eraseMode &&
        leftNow && !eraseButtonDragging && !ShiftDown() && mouseColumn >= 0 && mouseRow >= 0 &&
        mouseX >= gridX && mouseY >= gridY && mouseY < screen->h - 22) {
        TileAt(mouseColumn, mouseRow) = static_cast<unsigned char>(selectedTiles[0]);
        int index = IndexFor(mouseColumn, mouseRow);
        editorBlockKind[index] = 0;
        editorBreakOnContact[index] = 0;
        editorReward[index] = 0;
        selectedTileValid = false;
    }

    // Right-clicking a T marker deletes the marker and all of its links.
    // This takes priority over block unlinking/erasing at the same screen position.
    bool deletedTrapMarker = false;
    if (rightPressed && entityLayerVisible) {
        int clickedRightEntity = -1;
        int bestDistance = 18 * 18;
        for (size_t i = 0; i < editorEntities.size(); ++i) {
            const LevelEditorEntity& entity = editorEntities[i];
            double worldColumn = entity.x / 29.0;
            double worldRow = entity.y / 29.0;
            int ex = gridX + static_cast<int>((worldColumn - cameraColumn) * cellSize);
            int ey = gridY + static_cast<int>((worldRow - cameraRow) * cellSize);
            int dx = mouseX - ex;
            int dy = mouseY - ey;
            int distance = dx * dx + dy * dy;
            if (distance <= bestDistance) {
                bestDistance = distance;
                clickedRightEntity = static_cast<int>(i);
            }
        }
        if (clickedRightEntity >= 0 &&
            editorEntities[clickedRightEntity].kind == 0) {
            editorEntities.erase(editorEntities.begin() + clickedRightEntity);
            if (linkingEntityIndex == clickedRightEntity)
                linkingEntityIndex = -1;
            else if (linkingEntityIndex > clickedRightEntity)
                --linkingEntityIndex;
            SetStatus("T marker deleted and all its linked blocks unlinked.");
            deletedTrapMarker = true;
        }
    }

    if (!deletedTrapMarker && linkingMode && rightPressed &&
        mouseColumn >= 0 && mouseRow >= 0 &&
        mouseX >= gridX && mouseY >= gridY && mouseY < screen->h - 22) {
        if (linkingEntityIndex >= 0 &&
            linkingEntityIndex < static_cast<int>(editorEntities.size())) {
            std::vector<int>& links = editorEntities[linkingEntityIndex].linkedCells;
            int cellIndex = IndexFor(mouseColumn, mouseRow);
            links.erase(std::remove(links.begin(), links.end(), cellIndex), links.end());
            SetStatus("Block unlinked from selected T marker.");
        }
    }

    if (!deletedTrapMarker && !linkingMode && !inspectorOpen &&
        (rightPressed || (eraseMode && leftNow && !eraseButtonDragging)) && mouseColumn >= 0 && mouseRow >= 0 &&
        mouseX >= gridX && mouseY >= gridY && mouseY < screen->h - 22) {
        TileAt(mouseColumn, mouseRow) = 0;
        int index = IndexFor(mouseColumn, mouseRow);
        editorBlockKind[index] = 0;
        editorBreakOnContact[index] = 0;
        editorReward[index] = 0;
        if (selectedTileValid && selectedColumn == mouseColumn &&
            selectedRow == mouseRow)
            selectedTileValid = false;
    }

    int playerCount = MultiplayerGetPlayerCount();
    if (playerCount > kMaximumEditorPlayers)
        playerCount = kMaximumEditorPlayers;
    for (int player = 1; player < playerCount; ++player) {
        SDL_Joystick* pad = MultiplayerGetController(player);
        if (!pad) {
            for (int button = 0; button < kEditorButtonCount; ++button)
                gamepadButtonWasDown[player][button] = false;
            continue;
        }

        if (!editorCursorInitialized[player]) {
            editorCursorColumn[player] = std::min(editorWidth - 1.0, 5.0 + player * 2.0);
            editorCursorRow[player] = 12.0;
            editorCursorInitialized[player] = true;
        }

        int axisX = SDL_JoystickNumAxes(pad) > 0
            ? SDL_JoystickGetAxis(pad, 0) : 0;
        int axisY = SDL_JoystickNumAxes(pad) > 1
            ? SDL_JoystickGetAxis(pad, 1) : 0;
        double moveX = (axisX > 7000 || axisX < -7000) ? (axisX / 32768.0) * 0.20 : 0.0;
        double moveY = (axisY > 7000 || axisY < -7000) ? (axisY / 32768.0) * 0.20 : 0.0;
        if (SDL_JoystickNumHats(pad) > 0) {
            Uint8 hat = SDL_JoystickGetHat(pad, 0);
            if (hat & SDL_HAT_LEFT) moveX -= 0.20;
            if (hat & SDL_HAT_RIGHT) moveX += 0.20;
            if (hat & SDL_HAT_UP) moveY -= 0.20;
            if (hat & SDL_HAT_DOWN) moveY += 0.20;
        }
        editorCursorColumn[player] = std::max(0.0, std::min(
            editorCursorColumn[player] + moveX, editorWidth - 0.001));
        editorCursorRow[player] = std::max(0.0, std::min(
            editorCursorRow[player] + moveY, kEditorRows - 0.001));

        bool buttons[kEditorButtonCount] = {false};
        bool pressed[kEditorButtonCount] = {false};
        Sint16 switchZLAxis = 0;
        if (player == 1 && SDL_JoystickNumAxes(pad) > kEditorSwitchZLAxis)
            switchZLAxis = SDL_JoystickGetAxis(pad, kEditorSwitchZLAxis);
        bool switchZLDown = switchZLAxis < -10000 || switchZLAxis > 10000;
        for (int button = 0; button < kEditorButtonCount; ++button) {
            buttons[button] = (SDL_JoystickNumButtons(pad) > button &&
                               SDL_JoystickGetButton(pad, button) != 0) ||
                              (player == 1 && button == kEditorSwitchZL &&
                               switchZLDown);
            pressed[button] = buttons[button] && !gamepadButtonWasDown[player][button];
            gamepadButtonWasDown[player][button] = buttons[button];
        }

        // P2 uses Nintendo Switch Pro raw SDL layout. Minus (button 4) is
        // deliberately ignored. L moves backward; ZL moves forward.
        // Other gamepads retain the previous generic mapping.
        bool switchPro = (player == 1);
        int placeButton = switchPro ? kEditorSwitchA : kEditorGenericA;
        int eraseButton = switchPro ? kEditorSwitchB : kEditorGenericB;
        int sampleButton = switchPro ? kEditorSwitchX : kEditorGenericX;
        bool brushBack = switchPro ? pressed[kEditorSwitchL]
                                   : pressed[kEditorGenericL1];
        bool brushForward = switchPro ? pressed[kEditorSwitchZL]
                                      : pressed[kEditorGenericR1];
        if (brushBack) CycleBrush(player, -1);
        if (brushForward) CycleBrush(player, 1);

        int column = static_cast<int>(editorCursorColumn[player]);
        int row = static_cast<int>(editorCursorRow[player]);
        if (column < 0 || column >= editorWidth || row < 0 || row >= kEditorRows)
            continue;

        if (pressed[sampleButton] && TileAt(column, row) != 0)
            SetBrush(player, TileAt(column, row));

        if (!inspectorOpen && buttons[placeButton]) {
            TileAt(column, row) = static_cast<unsigned char>(selectedTiles[player]);
            int index = IndexFor(column, row);
            editorBlockKind[index] = 0;
            editorBreakOnContact[index] = 0;
            editorReward[index] = 0;
            selectedTileValid = false;
        }
        if (!inspectorOpen && buttons[eraseButton]) {
            TileAt(column, row) = 0;
            int index = IndexFor(column, row);
            editorBlockKind[index] = 0;
            editorBreakOnContact[index] = 0;
            editorReward[index] = 0;
            if (selectedTileValid && selectedColumn == column && selectedRow == row)
                selectedTileValid = false;
        }
    }

    if (inspectorOpen && leftPressed && selectedTileValid) {
        int panelX = screen->w - 224;
        int panelY = 44;
        int index = IndexFor(selectedColumn, selectedRow);
        if (mouseX >= panelX + 8 && mouseX <= panelX + 210) {
            if (mouseY >= panelY + 34 && mouseY < panelY + 62)
                editorBlockKind[index] = editorBlockKind[index] ? 0 : 1;
            else if (mouseY >= panelY + 68 && mouseY < panelY + 96)
                editorBreakOnContact[index] = editorBreakOnContact[index] ? 0 : 1;
            else if (mouseY >= panelY + 106 && mouseY < panelY + 134) { editorBlockKind[index] = 1; editorReward[index] = 1; }
            else if (mouseY >= panelY + 136 && mouseY < panelY + 164) { editorBlockKind[index] = 1; editorReward[index] = 2; }
            else if (mouseY >= panelY + 166 && mouseY < panelY + 194) { editorBlockKind[index] = 1; editorReward[index] = 3; }
            else if (mouseY >= panelY + 196 && mouseY < panelY + 224) { editorBlockKind[index] = 1; editorReward[index] = 4; }
        }
    }

    for (int player = 0; player < kMaximumEditorPlayers; ++player) {
        if (brushToastFrames[player] > 0)
            --brushToastFrames[player];
    }
    if (statusFrames > 0)
        --statusFrames;
}

void LevelEditorRender()
{
    if (!screen)
        return;

    int mouseX = -1;
    int mouseY = -1;
    GetMousePosition(&mouseX, &mouseY);

    SetFontSize(12);
    SDL_FillRect(screen, NULL, Rgb(23, 27, 37));
    FillBox(0, 0, screen->w, 32, Rgb(35, 43, 58));
    FillBox(0, screen->h - 22, screen->w, 22, Rgb(35, 43, 58));

    DrawFormatString(7, 8, Rgb(245,245,245), "SYOBON EDITOR 2.0 ALPHA | %d x 17 | %s | Zoom %d%%", editorWidth, EditorLayerName(), static_cast<int>(zoom*100));
    DrawFormatString(screen->w - 200, 8, Rgb(205, 215, 230),
                     "Tiles: %d  Entities: %d", TileCount(),
                     static_cast<int>(editorEntities.size()));

    double cellSize = 29.0 * zoom;
    int gridX = paletteOpen ? 330 : 0;
    int gridY = 34;
    int viewHeight = screen->h - gridY - 22;
    int viewWidth = screen->w - gridX;
    int firstColumn = std::max(0, static_cast<int>(std::floor(cameraColumn)));
    int lastColumn = std::min(editorWidth,
        static_cast<int>(std::ceil(cameraColumn + viewWidth / cellSize)) + 1);
    int firstRow = std::max(0, static_cast<int>(std::floor(cameraRow)));
    int lastRow = std::min(kEditorRows,
        static_cast<int>(std::ceil(cameraRow + viewHeight / cellSize)) + 1);

    for (int row = firstRow; row < lastRow; ++row) {
        for (int column = firstColumn; column < lastColumn; ++column) {
            int x = gridX + static_cast<int>((column - cameraColumn) * cellSize);
            int y = gridY + static_cast<int>((row - cameraRow) * cellSize);
            int size = static_cast<int>(std::ceil(cellSize));
            unsigned char tile = TileAt(column, row);
            if (tile != 0) {
                Uint8 red, green, blue;
                TileColor(tile, red, green, blue);
                if (IsInvisibleTile(tile)) {
                    Uint32 marker = IsNonSolidInvisibleTile(tile)
                        ? Rgb(90, 205, 145) : Rgb(225, 155, 105);
                    rectangleColor(screen, x + 3, y + 3, x + size - 4,
                                   y + size - 4, marker);
                    lineColor(screen, x + 4, y + size / 2,
                              x + size - 4, y + size / 2, marker);
                    DrawFormatString(x + 4, y + 4, marker, "%d", tile);
                } else if (!IsSupportedTileId(tile)) {
                    FillBox(x + 1, y + 1, size - 2, size - 2,
                            Rgb(red, green, blue));
                    rectangleColor(screen, x, y, x + size - 1, y + size - 1,
                                   Rgb(20, 24, 30));
                    DrawFormatString(x + 3, y + 3, Rgb(255, 255, 255), "%d", tile);
                } else if (tile == 7) {
                    rectangleColor(screen, x + 2, y + 2, x + size - 2,
                                   y + size - 2, Rgb(190, 115, 255));
                    lineColor(screen, x + 4, y + 4, x + size - 4,
                              y + size - 4, Rgb(190, 115, 255));
                } else if (tile == 1 && grap[1][4]) {
                    DrawExtendGraphZ(x + 1, y + 1, size - 2, size - 2,
                                     grap[1][4], 0);
                    rectangleColor(screen, x, y, x + size - 1, y + size - 1,
                                   Rgb(20, 24, 30));
                } else {
                    FillBox(x + 1, y + 1, size - 2, size - 2,
                            Rgb(red, green, blue));
                    rectangleColor(screen, x, y, x + size - 1, y + size - 1,
                                   Rgb(20, 24, 30));
                }
            }

            if (selectedTileValid && column == selectedColumn &&
                row == selectedRow) {
                rectangleColor(screen, x, y, x + size - 1, y + size - 1,
                               Rgb(255, 240, 70));
                rectangleColor(screen, x + 2, y + 2,
                               x + size - 3, y + size - 3,
                               Rgb(255, 240, 70));
            }
            if (gridVisible) {
                Uint32 gridColor = Rgb(48, 55, 69);
                lineColor(screen, x, y, x + size, y, gridColor);
                lineColor(screen, x, y, x, y + size, gridColor);
            }
        }
    }

    if (linkingMode && linkingEntityIndex >= 0 &&
        linkingEntityIndex < static_cast<int>(editorEntities.size())) {
        const LevelEditorEntity& selectedTrap = editorEntities[linkingEntityIndex];
        for (size_t link = 0; link < selectedTrap.linkedCells.size(); ++link) {
            int cellIndex = selectedTrap.linkedCells[link];
            if (cellIndex < 0 || cellIndex >= static_cast<int>(editorTiles.size()))
                continue;
            int row = cellIndex / editorWidth;
            int column = cellIndex % editorWidth;
            int x = gridX + static_cast<int>((column - cameraColumn) * cellSize);
            int y = gridY + static_cast<int>((row - cameraRow) * cellSize);
            int size = static_cast<int>(std::ceil(cellSize));
            rectangleColor(screen, x + 2, y + 2, x + size - 3, y + size - 3,
                           Rgb(255, 90, 235));
        }
    }

    int hoveredEntityIndex = -1;
    int hoveredEntityDistance = 1000000;
    if (entityLayerVisible) {
        for (size_t i = 0; i < editorEntities.size(); ++i) {
            const LevelEditorEntity& entity = editorEntities[i];
            double worldColumn = entity.x / 29.0;
            double worldRow = entity.y / 29.0;
            int x = gridX + static_cast<int>((worldColumn - cameraColumn) * cellSize);
            int y = gridY + static_cast<int>((worldRow - cameraRow) * cellSize);
            if (x < gridX - 24 || x > screen->w + 24 ||
                y < gridY - 24 || y > screen->h - 22 + 24)
                continue;
            int markerSize = std::max(8, static_cast<int>(12 * zoom));
            Uint32 color = entity.kind == 0 ? Rgb(255, 90, 90)
                         : entity.kind == 1 ? Rgb(255, 205, 65)
                                            : Rgb(90, 190, 255);
            FillBox(x - markerSize / 2, y - markerSize / 2,
                    markerSize, markerSize, color);
            rectangleColor(screen, x - markerSize / 2, y - markerSize / 2,
                           x + markerSize / 2, y + markerSize / 2,
                           Rgb(20, 24, 30));
            DrawFormatString(x + markerSize / 2 + 2, y - 7, color,
                             "%c%d", entity.kind == 0 ? 'T' :
                             entity.kind == 1 ? 'E' : 'S', entity.type);

            int dx = mouseX - x;
            int dy = mouseY - y;
            int distance = dx * dx + dy * dy;
            int hitRadius = std::max(10, markerSize + 4);
            if (distance <= hitRadius * hitRadius &&
                distance < hoveredEntityDistance) {
                hoveredEntityIndex = static_cast<int>(i);
                hoveredEntityDistance = distance;
            }
        }
    }

    if (hoveredEntityIndex >= 0) {
        const LevelEditorEntity& entity = editorEntities[hoveredEntityIndex];
        const char* entityKind = entity.kind == 0 ? "TRAP MARKER" :
                                 entity.kind == 1 ? "ENEMY MARKER" : "SCENERY";
        const Uint32 entityColor = entity.kind == 0 ? Rgb(255, 125, 125) :
                                   entity.kind == 1 ? Rgb(255, 215, 105) :
                                                      Rgb(120, 205, 255);
        const int panelWidth = 206;
        const int panelX = std::max(5, std::min(mouseX + 16,
                                               screen->w - panelWidth - 5));
        const int panelY = std::max(38, std::min(mouseY + 12,
                                                 screen->h - 104));
        FillBox(panelX, panelY, panelWidth, 94, Rgb(25, 31, 43));
        rectangleColor(screen, panelX, panelY, panelX + panelWidth - 1,
                       panelY + 93, entityColor);
        DrawString(panelX + 8, panelY + 7, entityKind, entityColor);
        if (entity.kind == 0) DrawFormatString(panelX + 8, panelY + 27, Rgb(245,245,245), "T%d: %s", entity.type, TrapName(entity.type));
        else DrawFormatString(panelX + 8, panelY + 27, Rgb(245,245,245), "Marker: %c%d", entity.kind == 1 ? 'E' : 'S', entity.type);
        DrawFormatString(panelX + 8, panelY + 46, Rgb(210, 220, 235),
                         "Position: %d, %d px", entity.x, entity.y);
        DrawFormatString(panelX + 8, panelY + 65, Rgb(210, 220, 235),
                         "Size: %d x %d px", entity.width, entity.height);
    }

    if (paletteOpen && editorLayer == 0)
        DrawPalette(mouseX, mouseY);

    // Player 1's mouse cursor is rendered in the same editor grid as the pads.
    if (mouseX >= gridX && mouseX < screen->w &&
        mouseY >= gridY && mouseY < screen->h - 22) {
        int mouseColumn = static_cast<int>(cameraColumn +
                           (mouseX - gridX) / cellSize);
        int mouseRow = static_cast<int>(cameraRow +
                        (mouseY - gridY) / cellSize);
        if (mouseColumn >= 0 && mouseColumn < editorWidth &&
            mouseRow >= 0 && mouseRow < kEditorRows) {
            int cursorX = gridX + static_cast<int>((mouseColumn - cameraColumn) * cellSize);
            int cursorY = gridY + static_cast<int>((mouseRow - cameraRow) * cellSize);
            int cursorSize = static_cast<int>(std::ceil(cellSize));
            rectangleColor(screen, cursorX + 1, cursorY + 1,
                           cursorX + cursorSize - 2, cursorY + cursorSize - 2,
                           Rgb(245, 245, 255));
        }
    }

    // Each connected controller owns a separate cursor and brush.
    int editorPlayerCount = MultiplayerGetPlayerCount();
    if (editorPlayerCount > kMaximumEditorPlayers)
        editorPlayerCount = kMaximumEditorPlayers;
    for (int player = 1; player < editorPlayerCount; ++player) {
        if (!MultiplayerGetController(player) || !editorCursorInitialized[player])
            continue;
        double cursorX = gridX + (editorCursorColumn[player] - cameraColumn) * cellSize;
        double cursorY = gridY + (editorCursorRow[player] - cameraRow) * cellSize;
        if (cursorX < gridX - 8 || cursorX > screen->w ||
            cursorY < gridY - 8 || cursorY > screen->h - 22)
            continue;
        Uint8 red, green, blue;
        EditorPlayerColor(player, red, green, blue);
        Uint32 color = Rgb(red, green, blue);
        int cx = static_cast<int>(cursorX);
        int cy = static_cast<int>(cursorY);
        rectangleColor(screen, cx + 1, cy + 1,
                       cx + static_cast<int>(cellSize) - 2,
                       cy + static_cast<int>(cellSize) - 2, color);
        DrawFormatString(cx + 2, cy - 12, color, "P%d", player + 1);
        if (brushToastFrames[player] > 0) {
            int fade = brushToastFrames[player] * 255 / 90;
            Uint8 tr = static_cast<Uint8>(red * fade / 255);
            Uint8 tg = static_cast<Uint8>(green * fade / 255);
            Uint8 tb = static_cast<Uint8>(blue * fade / 255);
            char toast[72];
            snprintf(toast, sizeof(toast), "ID %d: %s",
                     selectedTiles[player], TileName(selectedTiles[player]));
            int toastX = std::max(gridX, std::min(cx - 12, screen->w - 150));
            int toastY = std::max(gridY + 2, cy - 31);
            FillBox(toastX - 3, toastY - 2, 150, 17, Rgb(22, 27, 38));
            DrawString(toastX, toastY, toast, Rgb(tr, tg, tb));
        }
    }

    // Player 1 uses the mouse, but gets the same brief brush-name pop-up.
    if (brushToastFrames[0] > 0 && mouseX >= gridX && mouseY >= gridY) {
        Uint8 red, green, blue;
        EditorPlayerColor(0, red, green, blue);
        int fade = brushToastFrames[0] * 255 / 90;
        char toast[72];
        snprintf(toast, sizeof(toast), "ID %d: %s", selectedTiles[0],
                 TileName(selectedTiles[0]));
        int toastX = std::max(gridX, std::min(mouseX - 12, screen->w - 150));
        int toastY = std::max(gridY + 2, mouseY - 31);
        FillBox(toastX - 3, toastY - 2, 150, 17, Rgb(22, 27, 38));
        DrawString(toastX, toastY, toast,
                   Rgb(red * fade / 255, green * fade / 255, blue * fade / 255));
    }

    if (loggerOpen) {
        const int panelX = screen->w - 238;
        const int panelY = 42;
        FillBox(panelX, panelY, 232, 116, Rgb(25, 31, 43));
        rectangleColor(screen, panelX, panelY, panelX + 231, panelY + 115,
                       Rgb(105, 155, 190));
        DrawFormatString(panelX + 9, panelY + 7, Rgb(130, 220, 255),
                         "TILE LOGGER  [F7]");
        if (hoveredColumn >= 0) {
            DrawFormatString(panelX + 9, panelY + 29, Rgb(245, 245, 245),
                             "Cursor: (%d, %d)", hoveredColumn, hoveredRow);
            DrawFormatString(panelX + 9, panelY + 48, Rgb(255, 225, 125),
                             "ID %d: %s", hoveredTileId,
                             TileName(hoveredTileId));
            if (IsInvisibleTile(hoveredTileId)) {
                DrawFormatString(panelX + 9, panelY + 69,
                    IsNonSolidInvisibleTile(hoveredTileId)
                        ? Rgb(130, 235, 160) : Rgb(255, 170, 130),
                    IsNonSolidInvisibleTile(hoveredTileId)
                        ? "Known: invisible, non-solid"
                        : "Known: invisible, collision unknown");
            } else {
                DrawFormatString(panelX + 9, panelY + 69, Rgb(190, 205, 220),
                                 "Tile entry under cursor");
            }
        } else {
            DrawString(panelX + 9, panelY + 34,
                       "Move cursor over a map cell.", Rgb(220, 225, 235));
        }
        DrawFormatString(panelX + 9, panelY + 91, Rgb(155, 175, 195),
                         "P1 Brush %d  |  Placed: %d", selectedTiles[0], TileCount());
    }

    if (inspectorOpen && selectedTileValid) {
        int panelX = screen->w - 224;
        int panelY = 44;
        int index = IndexFor(selectedColumn, selectedRow);
        FillBox(panelX, panelY, 220, 250, Rgb(28, 32, 45));
        rectangleColor(screen, panelX, panelY, panelX + 219, panelY + 249, Rgb(135, 145, 165));
        DrawFormatString(panelX + 8, panelY + 7, Rgb(255,255,255), "BLOCK PROPERTIES");
        DrawFormatString(panelX + 8, panelY + 22, Rgb(190,200,215), "Cell %d, %d", selectedColumn, selectedRow);
        const char* kindText = editorBlockKind[index] ? "Question block: ON" : "Question block: OFF";
        const char* breakText = editorBreakOnContact[index] ? "Break on contact: ON" : "Break on contact: OFF";
        FillBox(panelX + 8, panelY + 34, 202, 28, Rgb(55,65,82));
        DrawString(panelX + 14, panelY + 43, kindText, Rgb(245,245,245));
        FillBox(panelX + 8, panelY + 68, 202, 28, Rgb(55,65,82));
        DrawString(panelX + 14, panelY + 77, breakText, Rgb(245,245,245));
        const char* rewards[4] = {"Bad Red Mushroom (buff)", "Good Red Mushroom (nothing)", "Purple Mushroom (deadly)", "Infinite Purple Mushrooms"};
        for (int i = 0; i < 4; ++i) {
            FillBox(panelX + 8, panelY + 106 + i * 30, 202, 27,
                    editorReward[index] == i + 1 ? Rgb(95,75,110) : Rgb(45,52,68));
            DrawString(panelX + 13, panelY + 114 + i * 30, rewards[i], Rgb(240,240,245));
        }
    }

    if (linkingMode) {
        FillBox(screen->w - 255, 34, 251, 38, Rgb(80, 48, 105));
        DrawString(screen->w - 248, 38, "LINK MODE: select T, then matching-ID blocks",
                   Rgb(255, 255, 255));
        if (linkingEntityIndex >= 0 &&
            linkingEntityIndex < static_cast<int>(editorEntities.size())) {
            const LevelEditorEntity& selectedTrap = editorEntities[linkingEntityIndex];
            DrawFormatString(screen->w - 248, 53, Rgb(235, 215, 255),
                             "T%d selected | linked blocks: %d",
                             selectedTrap.type,
                             static_cast<int>(selectedTrap.linkedCells.size()));
        }
    } else if (trapPlacementMode) {
        FillBox(screen->w - 255, 34, 251, 24, Rgb(95, 58, 48));
        DrawFormatString(screen->w - 248, 40, Rgb(255, 245, 235),
                         "PLACE T%d: %s | , / . changes type", selectedTrapType, TrapName(selectedTrapType));
    }

    if (statusFrames > 0 && !statusText.empty())
        DrawString(6, screen->h - 17, statusText.c_str(),
                   Rgb(245, 220, 125));
    else
        DrawFormatString(6, screen->h - 17, Rgb(220, 225, 235),
                         "Mouse: place/erase | F6: cycle layer | L: link T to blocks | P test | F8 controls");

    if (eraseButtonX == 0) eraseButtonX = screen->w - 88;
    FillBox(eraseButtonX, eraseButtonY, 80, 24, eraseMode ? Rgb(150,65,65) : Rgb(65,75,95));
    rectangleColor(screen, eraseButtonX, eraseButtonY, eraseButtonX+79, eraseButtonY+23, Rgb(225,230,240));
    DrawString(eraseButtonX+9, eraseButtonY+7, eraseMode ? "ERASING" : "ERASE TOOL", Rgb(255,255,255));
    int brushPlayerCount = MultiplayerGetPlayerCount();
    if (brushPlayerCount > kMaximumEditorPlayers)
        brushPlayerCount = kMaximumEditorPlayers;
    int brushX = 6;
    for (int player = 0; player < brushPlayerCount; ++player) {
        Uint8 red, green, blue;
        EditorPlayerColor(player, red, green, blue);
        DrawFormatString(brushX, screen->h - 38, Rgb(red, green, blue),
                         "P%d:%d", player + 1, selectedTiles[player]);
        brushX += 54;
    }
    if (selectedTileValid)
        DrawFormatString(screen->w - 205, screen->h - 38, Rgb(255, 240, 100),
                         "Picked (%d,%d)", selectedColumn, selectedRow);

    if (originalStagePickerOpen) {
        const int panelWidth = std::min(470, screen->w - 40);
        const int panelHeight = std::min(420, screen->h - 40);
        const int panelX = (screen->w - panelWidth) / 2;
        const int panelY = (screen->h - panelHeight) / 2;
        FillBox(panelX, panelY, panelWidth, panelHeight, Rgb(18, 23, 35));
        rectangleColor(screen, panelX, panelY, panelX + panelWidth - 1,
                       panelY + panelHeight - 1, Rgb(130, 175, 220));
        DrawFormatString(panelX + 14, panelY + 12, Rgb(255, 240, 145),
                         "PRELOAD ORIGINAL LEVEL  [F9]");
        DrawString(panelX + 14, panelY + 34,
                   "Up/Down: choose   Enter: load   Esc: cancel",
                   Rgb(190, 205, 225));
        const int rowHeight = 19;
        const int visibleRows = std::min(kOriginalStageCount,
                                         (panelHeight - 78) / rowHeight);
        int first = std::max(0, std::min(originalStagePickerSelection - visibleRows / 2,
                                         kOriginalStageCount - visibleRows));
        for (int row = 0; row < visibleRows; ++row) {
            int index = first + row;
            int y = panelY + 60 + row * rowHeight;
            if (index == originalStagePickerSelection)
                FillBox(panelX + 8, y - 1, panelWidth - 16, rowHeight,
                        Rgb(65, 85, 115));
            DrawFormatString(panelX + 18, y + 2,
                index == originalStagePickerSelection ? Rgb(255, 245, 150)
                                                       : Rgb(230, 235, 245),
                "%s", kOriginalStages[index].label);
        }
        DrawString(panelX + 14, panelY + panelHeight - 23,
                   "All original tile IDs are preserved. Unknown IDs show as numbers.",
                   Rgb(155, 195, 225));
    }

    if (controlsOpen) {
        FillBox(18, 20, screen->w - 36, screen->h - 40, Rgb(19, 24, 36));
        rectangleColor(screen, 18, 20, screen->w - 19, screen->h - 21,
                       Rgb(120, 155, 205));
        DrawFormatString(32, 31, Rgb(255, 245, 145),
                         "EDITOR CONTROLS  [F8 to close]");
        DrawString(32, 57, "P1  MOUSE + KEYBOARD", Rgb(245, 245, 255));
        DrawString(48, 76, "Left click: place   Right click: erase   Wheel: change tile",
                   Rgb(205, 215, 230));
        DrawString(48, 94, "Shift + left click: pick/move tile   Tab: palette",
                   Rgb(205, 215, 230));
        DrawString(48, 112, "Arrow keys: move camera   +/-: zoom   Home: reset view",
                   Rgb(205, 215, 230));
        DrawString(32, 142, "GAMEPAD PLAYERS  (each pad has its own cursor + tile brush)",
                   Rgb(145, 205, 255));
        DrawString(48, 161, "Left stick / D-pad: move cursor   A: place",
                   Rgb(205, 215, 230));
        DrawString(48, 179, "B: erase   X: sample tile under cursor",
                   Rgb(205, 215, 230));
        DrawString(48, 197, "L: previous brush   ZL: next brush",
                   Rgb(205, 215, 230));
        DrawString(32, 227, "P1 IS THE EDITOR ADMIN", Rgb(145, 205, 255));
        DrawString(48, 246, "Only P1 can select tiles for properties and edit block settings.",
                   Rgb(205, 215, 230));
        DrawString(48, 264, "P2-P8 can move, place, erase, sample and change their own brush.",
                   Rgb(205, 215, 230));
        DrawString(32, 286, "SHARED EDITOR", Rgb(145, 205, 255));
        DrawString(48, 305, "P: test   Ctrl+S: save   Ctrl+O: load   F7: logger",
                   Rgb(205, 215, 230));
        DrawString(48, 323, "F6: cycle Tiles/Traps/Enemys/Scenery   F9: preload   L: link",
                   Rgb(205, 215, 230));
        int count = MultiplayerGetPlayerCount();
        if (count > kMaximumEditorPlayers) count = kMaximumEditorPlayers;
        if (count <= 1) {
            DrawString(32, 300, "No gamepads detected. Connect one before starting the game.",
                       Rgb(190, 200, 215));
        } else {
            for (int player = 1; player < count; ++player) {
                Uint8 red, green, blue;
                EditorPlayerColor(player, red, green, blue);
                int column = (player - 1) / 4;
                int row = (player - 1) % 4;
                DrawFormatString(32 + column * 245, 300 + row * 19,
                                 Rgb(red, green, blue),
                                 "P%d = Gamepad %d", player + 1, player);
            }
        }
    }
}

void LevelEditorExitToTitle()
{
    playtesting = false;
    selectedTileValid = false;
    mainZ = 100;
    SDL_ShowCursor(SDL_DISABLE);
}

void LevelEditorReturnFromPlaytest()
{
    playtesting = false;
    mainZ = 200;
    zxon = 0;
    maintm = 0;
    selectedTileValid = false;
    SDL_ShowCursor(SDL_ENABLE);
    SetStatus("Returned from test. Your editor changes are still here.");
}

bool LevelEditorGetCellProperties(int column, int row, int* blockKind,
                                    int* breakOnContact, int* reward)
{
    if (!playtesting || column < 0 || column >= editorWidth ||
        row < 0 || row >= kEditorRows)
        return false;
    int index = IndexFor(column, row);
    if (blockKind) *blockKind = editorBlockKind[index];
    if (breakOnContact) *breakOnContact = editorBreakOnContact[index];
    if (reward) *reward = editorReward[index];
    return true;
}

bool LevelEditorIsPlaytesting()
{
    return playtesting;
}

bool LevelEditorCopyStageData(byte target[17][5001], int* width)
{
    if (!playtesting || width == NULL ||
        editorWidth < 20 || editorWidth > kMaximumWidth)
        return false;

    for (int row = 0; row < kEditorRows; ++row) {
        for (int column = 0; column <= kMaximumWidth; ++column)
            target[row][column] = 0;
        for (int column = 0; column < editorWidth; ++column)
            target[row][column] = TileAt(column, row);
    }
    *width = editorWidth;
    return true;
}
