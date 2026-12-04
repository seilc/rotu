#ifndef ZUIINCREDIBLES_H
#define ZUIINCREDIBLES_H

#include "types.h"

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
ePauseType zUIIncrediblesGetPauseType();
U32 zUIIncrediblesGetGameProgress();
U32 zUIIncrediblesGetAutoSaveStage();

#endif
