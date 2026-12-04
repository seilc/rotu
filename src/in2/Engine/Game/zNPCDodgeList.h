#ifndef ZNPCDODGELIST_H
#define ZNPCDODGELIST_H

#include "types.h"

struct xEnt;
struct xVec3;

void zNPCDodgeListInit();
void zNPCDodgeListReset();
U32 zNPCDodgeListGetDodgeDirection(xEnt* ent, xVec3& poi);
S32 zNPCDodgeListAdd(xEnt* inFlyingObject, xEnt* inTarget);
bool zNPCDodgeListRemove(xEnt* outFlyingObject);
void zNPCDodgeListUpdate(F32 dt);

#endif
