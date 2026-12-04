#ifndef ZSPLASH_H
#define ZSPLASH_H

#include "xMath3.h"

void zSplashStartup();
void zSplashSceneEnter();
void zSplashSceneExit();
void zSplashUpdate(F32 dt);
void zSplashRender();
S32 zSplashFindType(const char* name);
void zSplashEmit(S32 type, const xVec3& loc);

#endif
