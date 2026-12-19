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

#endif
