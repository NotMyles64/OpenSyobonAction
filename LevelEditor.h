#ifndef SYOBON_LEVEL_EDITOR_H
#define SYOBON_LEVEL_EDITOR_H

#include "DxLib.h"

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
