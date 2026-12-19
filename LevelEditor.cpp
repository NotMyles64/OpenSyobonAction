// Include the standard library before main.h: the legacy game header
// defines macros named byte and end(), which otherwise pollute STL headers.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#include "LevelEditor.h"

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
const int kMaximumTileId = 44;
const char* kSavePath = "custom_levels/last.syo";

std::vector<unsigned char> editorTiles;
std::vector<unsigned char> editorBlockKind;
std::vector<unsigned char> editorBreakOnContact;
std::vector<unsigned char> editorReward;
int editorWidth = 100;
int selectedTile = 1;
int selectedColumn = -1;
int selectedRow = -1;
bool selectedTileValid = false;
bool paletteOpen = false;
bool gridVisible = true;
bool linkingMode = false;
bool inspectorOpen = false;
bool playtesting = false;
bool loggerOpen = false;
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
            if (!(file >> value) || value < 0 || value > kMaximumTileId)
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

void SelectBrushFromWheel(int wheel)
{
    if (wheel == 0)
        return;
    int next = selectedTile;
    while (wheel > 0) {
        ++next;
        if (next > kMaximumTileId)
            next = 1;
        --wheel;
    }
    while (wheel < 0) {
        --next;
        if (next < 1)
            next = kMaximumTileId;
        ++wheel;
    }
    selectedTile = next;
}

const char* TileName(int tile)
{
    static const char* names[45] = {
        "Empty", "Brick", "Coin block", "Used coin block", "Hard block",
        "Ground", "Ground alt.", "Hidden block", "Cloud block", "Coin",
        "Spike", "Invisible / solid?", "Invisible / solid?",
        "Invisible / solid?", "Invisible / solid?",
        "Invisible / solid?", "Spring", "Invisible / solid?",
        "Invisible / solid?", "Invisible / solid?",
        "Yellow platform", "Yellow platform", "Yellow platform",
        "Yellow platform", "Yellow platform", "Yellow platform",
        "Yellow platform", "Yellow platform", "Yellow platform",
        "Yellow platform", "Checkpoint flag", "Invisible / no collision",
        "Invisible / no collision", "Invisible / no collision",
        "Invisible / no collision", "Invisible / no collision",
        "Invisible / no collision", "Invisible / no collision",
        "Invisible / no collision", "Invisible / no collision",
        "Vertical pipe end", "Vertical pipe middle", "Invisible / unknown",
        "Horizontal pipe end", "Horizontal pipe middle"
    };
    return tile >= 0 && tile <= kMaximumTileId ? names[tile] : "Unknown";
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
    const int buttonWidth = 101;
    const int buttonHeight = 24;
    FillBox(panelX, panelY, 320, 410, Rgb(28, 32, 45));
    rectangleColor(screen, panelX, panelY, panelX + 319, panelY + 409,
                   Rgb(115, 125, 145));
    DrawFormatString(panelX + 8, panelY + 5, Rgb(245, 245, 245),
                     "BRUSH PALETTE");
    DrawFormatString(panelX + 8, panelY + 20, Rgb(155, 175, 200),
                     "ID   GAME TILE");

    static const char* names[45] = {
        "0 Empty", "1 Brick", "2 Coin block", "3 Used block", "4 Hard block",
        "5 Ground", "6 Ground alt.", "7 Hidden block", "8 Cloud block",
        "9 Coin", "10 Spike", "11 Invisible?", "12 Invisible?",
        "13 Invisible?", "14 Invisible?", "15 Invisible?",
        "16 Spring", "17 Invisible?", "18 Invisible?",
        "19 Invisible?", "20 Yellow plat.", "21 Yellow plat.",
        "22 Yellow plat.", "23 Yellow plat.", "24 Yellow plat.",
        "25 Yellow plat.", "26 Yellow plat.", "27 Yellow plat.",
        "28 Yellow plat.", "29 Yellow plat.", "30 Checkpoint",
        "31 Invisible", "32 Invisible", "33 Invisible", "34 Invisible",
        "35 Invisible", "36 Invisible", "37 Invisible", "38 Invisible",
        "39 Invisible", "40 Vert. pipe end", "41 Vert. pipe mid",
        "42 Invisible?", "43 Horiz. pipe end", "44 Horiz. pipe mid"
    };

    for (int tile = 1; tile <= kMaximumTileId; ++tile) {
        int index = tile - 1;
        int column = index % 3;
        int row = index / 3;
        int x = panelX + 6 + column * 104;
        int y = panelY + 42 + row * buttonHeight;
        Uint8 red, green, blue;
        TileColor(tile, red, green, blue);
        FillBox(x, y, buttonWidth - 5, buttonHeight - 3,
                Rgb(38, 43, 57));
        if (tile == 1 && grap[1][4]) {
            DrawExtendGraphZ(x + 3, y + 4, 14, 14, grap[1][4], 0);
        } else {
            FillBox(x + 3, y + 4, 14, 14, Rgb(red, green, blue));
        }
        rectangleColor(screen, x + 3, y + 4, x + 16, y + 17,
                       tile == selectedTile ? Rgb(255, 235, 90)
                                            : Rgb(15, 15, 20));
        DrawString(x + 21, y + 6, names[tile],
                   tile == selectedTile ? Rgb(255, 235, 90)
                                        : Rgb(230, 235, 245));
        if (mouseX >= x && mouseX < x + buttonWidth - 5 &&
            mouseY >= y && mouseY < y + buttonHeight - 3) {
            rectangleColor(screen, x, y, x + buttonWidth - 6,
                           y + buttonHeight - 4, Rgb(255, 255, 255));
        }
    }

}

bool IsPaletteClick(int mouseX, int mouseY, int& clickedTile)
{
    const int panelX = 5;
    const int panelY = 40;
    const int buttonWidth = 101;
    const int buttonHeight = 24;
    for (int tile = 1; tile <= kMaximumTileId; ++tile) {
        int index = tile - 1;
        int column = index % 3;
        int row = index / 3;
        int x = panelX + 6 + column * 104;
        int y = panelY + 42 + row * buttonHeight;
        if (mouseX >= x && mouseX < x + buttonWidth - 5 &&
            mouseY >= y && mouseY < y + buttonHeight - 3) {
            clickedTile = tile;
            return true;
        }
    }
    return false;
}

} // namespace

void LevelEditorEnter()
{
    playtesting = false;
    editorWidth = 100;
    editorTiles.clear();
    CreateDefaultLevel();
    if (LoadLevel())
        SetStatus("Loaded custom_levels/last.syo");
    else
        SetStatus("New level: starter floor created. Ctrl+S saves it.");

    selectedTile = 1;
    selectedTileValid = false;
    selectedColumn = -1;
    selectedRow = -1;
    paletteOpen = false;
    gridVisible = true;
    linkingMode = false;
    inspectorOpen = false;
    loggerOpen = false;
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
    mainZ = 200;
    SDL_ShowCursor(SDL_ENABLE);
}

void LevelEditorUpdate()
{
    if (playtesting)
        return;

    int mouseX = -1;
    int mouseY = -1;
    GetMousePosition(&mouseX, &mouseY);
    Uint8 mouseButtons = GetMouseButtons();
    bool leftNow = (mouseButtons & SDL_BUTTON(1)) != 0;
    bool rightNow = (mouseButtons & SDL_BUTTON(3)) != 0;
    bool leftPressed = leftNow && !previousLeftMouse;
    previousLeftMouse = leftNow;
    previousRightMouse = rightNow;

    SelectBrushFromWheel(GetMouseWheelDelta());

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
        SetStatus(linkingMode
            ? "Link mode selected. Trigger-link tools are coming in the next phase."
            : "Link mode off.");
    }
    if (KeyPressed(SDLK_g)) {
        gridVisible = !gridVisible;
    }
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

    if (KeyPressed(SDLK_LEFTBRACKET))
        ResizeLevel(editorWidth - (ShiftDown() ? 500 : 100));
    if (KeyPressed(SDLK_RIGHTBRACKET))
        ResizeLevel(editorWidth + (ShiftDown() ? 500 : 100));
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
    int gridX = paletteOpen ? 330 : 0;
    int gridY = 34;
    int viewWidth = std::max(1, screen->w - gridX);
    int viewHeight = std::max(1, screen->h - gridY - 22);
    hoveredTileId = 0;
    hoveredColumn = -1;
    hoveredRow = -1;
    if (mouseX >= gridX && mouseY >= gridY &&
        mouseY < screen->h - 22) {
        int column = static_cast<int>(cameraColumn +
                       (mouseX - gridX) / cellSize);
        int row = static_cast<int>(cameraRow +
                       (mouseY - gridY) / cellSize);
        if (column >= 0 && column < editorWidth &&
            row >= 0 && row < kEditorRows) {
            hoveredColumn = column;
            hoveredRow = row;
            hoveredTileId = TileAt(column, row);
        }
    }

    double visibleColumns = viewWidth / cellSize;
    double visibleRows = viewHeight / cellSize;
    cameraColumn = std::max(0.0, std::min(cameraColumn,
                          std::max(0.0, editorWidth - visibleColumns)));
    cameraRow = std::max(0.0, std::min(cameraRow,
                       std::max(0.0, kEditorRows - visibleRows)));

    // Palette selection and tile selection happen on the initial click.
    if (leftPressed && mouseX >= 0 && mouseY >= 0) {
        int paletteTile = 0;
        if (paletteOpen && IsPaletteClick(mouseX, mouseY, paletteTile)) {
            selectedTile = paletteTile;
            selectedTileValid = false;
        } else if (mouseX >= gridX && mouseY >= gridY &&
                   mouseY < screen->h - 22 && ShiftDown()) {
            int column = static_cast<int>(cameraColumn +
                           (mouseX - gridX) / cellSize);
            int row = static_cast<int>(cameraRow +
                           (mouseY - gridY) / cellSize);
            if (column >= 0 && column < editorWidth &&
                row >= 0 && row < kEditorRows &&
                TileAt(column, row) != 0) {
                selectedColumn = column;
                selectedRow = row;
                selectedTile = TileAt(column, row);
                selectedTileValid = true;
                SetStatus("Tile selected. Move it with WASD; Backspace deletes it.");
            } else {
                selectedTileValid = false;
            }
        }
    }

    // Hold left mouse and move to paint continuously across the level.
    // Shift+left remains reserved for selecting a tile.
    if (!inspectorOpen && leftNow && !ShiftDown() && mouseX >= gridX &&
        mouseY >= gridY && mouseY < screen->h - 22) {
        int column = static_cast<int>(cameraColumn +
                       (mouseX - gridX) / cellSize);
        int row = static_cast<int>(cameraRow +
                       (mouseY - gridY) / cellSize);
        if (column >= 0 && column < editorWidth &&
            row >= 0 && row < kEditorRows) {
            TileAt(column, row) = static_cast<unsigned char>(selectedTile);
            int index = IndexFor(column, row);
            editorBlockKind[index] = 0;
            editorBreakOnContact[index] = 0;
            editorReward[index] = 0;
            selectedTileValid = false;
        }
    }

    // Right mouse can also be held and dragged to erase continuously.
    if (!inspectorOpen && rightNow && mouseX >= gridX && mouseY >= gridY &&
        mouseY < screen->h - 22) {
        int column = static_cast<int>(cameraColumn +
                       (mouseX - gridX) / cellSize);
        int row = static_cast<int>(cameraRow +
                       (mouseY - gridY) / cellSize);
        if (column >= 0 && column < editorWidth &&
            row >= 0 && row < kEditorRows) {
            TileAt(column, row) = 0;
            if (selectedTileValid && selectedColumn == column &&
                selectedRow == row)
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

    if (statusFrames > 0)
        --statusFrames;
}

void LevelEditorRender()
{
    if (!screen)
        return;

    SetFontSize(12);
    SDL_FillRect(screen, NULL, Rgb(23, 27, 37));
    FillBox(0, 0, screen->w, 32, Rgb(35, 43, 58));
    FillBox(0, screen->h - 22, screen->w, 22, Rgb(35, 43, 58));

    DrawFormatString(7, 8, Rgb(245, 245, 245),
                     "LEVEL EDITOR  |  %d x 17  |  Brush %d  |  Zoom %d%%",
                     editorWidth, selectedTile, static_cast<int>(zoom * 100));
    DrawFormatString(screen->w - 108, 8, Rgb(205, 215, 230),
                     "Tiles: %d", TileCount());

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

    if (paletteOpen)
        DrawPalette(-1, -1);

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
                         "Brush %d  |  Placed: %d", selectedTile, TileCount());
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
        FillBox(screen->w - 154, 34, 150, 24, Rgb(80, 48, 105));
        DrawFormatString(screen->w - 148, 40, Rgb(255, 255, 255),
                         "LINK MODE (TOOLS LATER)");
    }

    if (statusFrames > 0 && !statusText.empty())
        DrawString(6, screen->h - 17, statusText.c_str(),
                   Rgb(245, 220, 125));
    else
        DrawFormatString(6, screen->h - 17, Rgb(220, 225, 235),
                         "LMB place  |  RMB erase  |  Wheel brush  |  P test  |  F7 logger");

    if (selectedTileValid) {
        DrawFormatString(6, screen->h - 38, Rgb(255, 240, 100),
                         "Selected: tile %d at (%d, %d)",
                         selectedTile, selectedColumn, selectedRow);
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
