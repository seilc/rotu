#ifndef ZUIINCREDIBLES_H
#define ZUIINCREDIBLES_H

#include "types.h"

typedef struct _xCounter xCounter;

enum ePauseType
{
    PAUSE_NORMAL,
    PAUSE_STATS,
    PAUSE_JOIN,
    PAUSE_UPGRADE,
    PAUSE_MAINMENU
};

bool zUIIncrediblesIsSceneCompleted(S32 idx);
bool zUIIncrediblesAdvanceStage();
void zUIIncrediblesResetGame();
void zUIIncrediblesWarp(xCounter* counter);
void zUIIncrediblesWarpDirect(U32 sceneIndex);
void zUIIncrediblesWarp(U32 sceneCode);
void zUIIncrediblesHitCheckPoint();
void zUIIncrediblesPlayedMovie(S32 index);
void zUIIncrediblesOpenBonus(S32 index);
ePauseType zUIIncrediblesGetPauseType();
void zUIIncrediblesSetPauseType(ePauseType type);
U32 zUIIncrediblesGetGameProgress();
U32 zUIIncrediblesGetAutoSaveStage();

#endif
