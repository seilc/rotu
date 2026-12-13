#ifndef ZTHROWABLESYSTEM_H
#define ZTHROWABLESYSTEM_H

#include "zCommonPlayer.h"

struct xEnt;
struct xSweptSphere;
struct xVec3;
struct zPlayer;
struct zShrapnelAsset;

struct zThrowableSystemTarget
{
    const xVec3* target;
    const xEnt* ent;
    F32 sortKey;
    U8 priority;
};

#define runningThrowsMaxCount ((U32)8) // GUESSED NAME

// GUESSED NAMES
typedef U32 (*zThrowableCollideCallback)(F32&, xEnt*, xEnt*, const xVec3*, const xVec3*, F32, F32, void*);
typedef U32 (*zThrowableDestroyCallback)(xEnt*, void*, bool);

struct zThrowableProperty
{
    F32 minThrowSpeed;
    F32 maxThrowSpeed;
    F32 dropSpeed;
    F32 maxThrowTime;
    F32 rotationRate;
    zThrowableCollideCallback collideCB;
    void* collideCBData;
    zThrowableDestroyCallback destroyCB;
    void* destroyCBData;
    zShrapnelAsset* shrapnel;
    S32 splashID;
    U32 flags;
    xVec3 preferOffset;
    xVec3 preferUp;
};

void zThrowableSystemClearAddedTargets();
S32 zThrowableSystemFindRunningThrow(const xEnt* object);
xEnt* zThrowableSystemFindRunningThrowObject(S32 index);
xEnt* zThrowableSystemFindRunningThrowTarget(S32 index);
void zThrowableSystemStartScenePrepare();
void zThrowableSystemAddBasicTypes();
void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 minThrowSpeed, F32 maxThrowSpeed, F32 dropSpeed,
                              F32 maxThrowTime, F32 rotationRate, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp);
void zThrowableSystemFinishScenePrepare();
void zThrowableSystemReset();
U32 zThrowableSystemGetAnimCode(U32 model);
zThrowableProperty* zThrowableSystemGetProperty(U32 model);
bool zThrowableSystemModelAddedBeforeSort(U32 model);
F32 zThrowableSystemGetLaunchPointAngle(xEnt*, xEnt* ent, const xEnt*, const xVec3* point, const xVec3* velocity);
void zThrowableSystemLaunchPoint(xEnt*, xEnt* ent, const xEnt* target, const xVec3* point, const xVec3*,
                                 zCommonPlayerUpgradeLevel throwUpgradeLevel, xVec3* throwVelocity);
F32 zThrowableSystemGetLaunchDirAngle();
F32 zThrowableSystemGetLaunchVelocity(xEnt* ent);
void zThrowableSystemLaunchDirection(zPlayer* player, xEnt* ent, const xVec3* directionXZ,
                                     zCommonPlayerUpgradeLevel throwUpgradeLevel, xVec3* throwVelocity);
void zThrowableSystemDrop(xEnt* ent, const xVec3* direction);
void zThrowableSystemDestroy(xEnt* ent, bool impact);
void zThrowableSystemSweptSpherePrepare(S32 index, xSweptSphere& sws, F32 dt, xVec3& curPos, S32 npcThrow,
                                        S32 useOldBound);
void zThrowableSystemUpdate(F32 dt);
bool zThrowableSystemHandleCollision(const zThrowableProperty* property, xEnt* thrown, xEnt* hit, const xVec3* objectPos,
                                     const xVec3* point, const xVec3* velocity, zCommonPlayerUpgradeLevel upgradeLevel);
S32 zThrowableSystemFindTargets(zPlayer* player, const xEnt* thrown, const xVec3* direction,
                                zThrowableSystemTarget* targets, const xEnt* currentTarget, S32 targetSize);
U32 zThrowableSystemSmallCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                   F32 damageMultiplier, F32 radiusMultiplier, void* userData);
U32 zThrowableSystemMediumCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                    F32 damageMultiplier, F32 radiusMultiplier, void* userData);
U32 zThrowableSystemLargeCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                   F32 damageMultiplier, F32 radiusMultiplier, void* userData);
U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*, bool);

#endif
