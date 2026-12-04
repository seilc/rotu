#ifndef ZBULLETTIME_H
#define ZBULLETTIME_H

#include "zQuaternion.h"

struct xBase;
struct xDynAsset;

void zBulletTime_Init();
F32 zBulletTime_GetOriginalTimer();
void zBulletTime_SetTimer(F32 value);
void zBulletTime_Activate(bool use_camera, bool);
F32 zBulletTime_GetScale();
bool zBulletTime_IsActive();
void zBulletTime_Stop();
F32 zBulletTime_Update(F32 dt);
void zBulletTimeAsset_Init(xBase& data, xDynAsset& asset, size_t);

#endif
