#ifndef SYOBON_LEVEL_EDITOR_H
#define SYOBON_LEVEL_EDITOR_H

#include "DxLib.h"
#include <vector>

struct LevelEditorEntity {
    int kind;       // 0 = trap, 1 = enemy spawn, 2 = scenery
    int x;          // world position in pixels
    int y;
    int type;
    int width;
    int height;
    std::vector<int> linkedCells; // editor cell indices linked to this trap
};

void LevelEditorSetOriginalEntities(const LevelEditorEntity* entities, int count);
int LevelEditorCopyTrapEntities(LevelEditorEntity* target, int maxCount);
int LevelEditorCopyEnemyEntities(LevelEditorEntity* target, int maxCount);
void LevelEditorEnter();
void LevelEditorUpdate();
void LevelEditorRender();
void LevelEditorExitToTitle();
void LevelEditorReturnFromPlaytest();
bool LevelEditorIsPlaytesting();
bool LevelEditorCopyStageData(byte target[17][5001], int* width);
bool LevelEditorPreloadOriginalStage(int stageA, int stageB, int stageC,
                                     byte target[17][5001], int* width);
bool LevelEditorGetCellProperties(int column, int row, int* blockKind,
                                   int* breakOnContact, int* reward);

#endif
