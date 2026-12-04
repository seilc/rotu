#ifndef ZGAME_H
#define ZGAME_H

#include "types.h"

extern F32 sTimeElapsed;
extern F32 gRealTimeElapsed;
extern S64 sTimeLast;
extern S64 sTimeCurrent;
extern U32 gSoak;
extern char** soaklevels;
extern S32 enableAudioAnnihilator;

S32 zGameIsPaused();
void zGameDemoText(F32 fTime);

#endif
