#ifndef ZVOLUME_H
#define ZVOLUME_H

#include "xVolume.h"

struct xVec3;

class zVolume : public xVolume
{
};

extern S32 gOccludeCount;

void zVolumeInit();
void zVolumeSetup();
zVolume* zVolumeGetVolume(U16 n);
void zVolume_OccludePrecalc(xVec3* camPos);
void zVolumeEventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32);

#endif
