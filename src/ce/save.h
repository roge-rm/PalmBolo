#ifndef CE_SAVE_H
#define CE_SAVE_H
#include "game.h"

void SaveFolder(const WCHAR *path, int length);
int LoadGameScale(void);
void SaveGameScale(int value);
int SaveExists(void);
int SaveSolo(GameState *g);
int ResumeSolo(GameState *g);
void ClearSolo(void);
#endif
