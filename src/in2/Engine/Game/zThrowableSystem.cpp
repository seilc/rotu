#include "xCommon.h"
#include "zThrowableSystem.h"

#include "xBound.h"
#include "xCam.h"
#include "xCollideSweptSphere.h"
#include "xClumpColl.h"
#include "xEntMotion.h"
#include "xFX.h"
#include "xHud.h"
#include "xMath.h"
#include "xMemMgr.h"
#include "xMemory.h"
#include "xModel.h"
#include "xRand.h"
#include "xString.h"
#include "xTableAsset.h"
#include "xSurface.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zBomb.h"
#include "zCombat.h"
#include "zDestructible.h"
#include "zEnt.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zFXRibbonPool.h"
#include "zFXShockwave.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zNPCCommon.h"
#include "zNPCRobotTank.h"
#include "zNPCTypes.h"
#include "zHashes.h"
#include "zHelperAI.h"
#include "zParticleCustom.h"
#include "zRocket.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zSmoke.h"
#include "zSplash.h"
#include "zSurface.h"

xTWEAKABLE F32 THROW_MAX_ANGLE = PI * 30.0f / 180.0f;
xTWEAKABLE F32 SIN_THROW_MAX_ANGLE = 0.5f;
xTWEAKABLE F32 COS_THROW_MAX_ANGLE = 0.8660254f;
xTWEAKABLE F32 TAN_THROW_MAX_ANGLE = 0.57735026f;
xTWEAKABLE F32 TAN_THROW_MIN_ANGLE = -0.36397022f;
xTWEAKABLE F32 DROP_ANGLE = PI * 150.0f / 180.0f;
xTWEAKABLE F32 SIN_DROP_ANGLE = 0.5f;
xTWEAKABLE F32 COS_DROP_ANGLE = -0.8660254f;
xTWEAKABLE F32 THROW_MAX_TIME = 10.0f;
xTWEAKABLE F32 THROW_TARGET_MAX_ANGLE = PI * 45.0f / 180.0f;
xTWEAKABLE F32 COS_THROW_TARGET_MAX_ANGLE = 0.707f;
xTWEAKABLE F32 SPLASH_MIN_DIST = 1.5f;
xTWEAKABLE F32 FALLING_DECELERATION_XZ = 60.0f;
xTWEAKABLE F32 FALLING_GRAVITY = 50.0f;

#define runningThrowsMaxCount ((U32)8)

namespace {

xTWEAKABLE F32 carryDamageMultipliers[ezCommonPlayerUpgradeLevel_Count] = { 1.0f, 1.5f, 2.0f };
xTWEAKABLE F32 carryRadiusMultipliers[ezCommonPlayerUpgradeLevel_Count] = { 1.0f, 1.0f, 1.5f };
const U32 throwEffectFlags[ezCommonPlayerUpgradeLevel_Count] = { 0, 4, 3 };
zFXShockwaveConfig shockwaveConfig;
xTWEAKABLE F32 SHOCKWAVE_TIME = 0.5f;

const xFXRibbon::curve_node ribbon_curve[2] = {
    { 0.0f, { 0xC8, 0xC8, 0xFF, 0x80 }, 1.0f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f }
};

xFXRibbon* initRibbon(xFXRibbon* ribbon)
{
    if (!ribbon) {
        return NULL;
    }

    static xFXRibbon::config_type cfg;
    cfg.flags = 1;
    cfg.blend_src = rwBLENDSRCALPHA;
    cfg.blend_dst = rwBLENDONE;
    cfg.life_time = 0.3f;
    cfg.pivot = 0.5f;
    cfg.curve = ribbon_curve;
    cfg.curve_size = ARRAY_LENGTH(ribbon_curve);
    cfg.raster = xFXRibbon::get_raster("fx_streak1");
    ribbon->set_config(&cfg);
    return ribbon;
}

struct StaticThrowableProperty
{
    U32 animCode;
    F32 minThrowSpeed;
    F32 maxThrowSpeed;
    F32 dropSpeed;
    F32 maxThrowTime;
    F32 rotationRate;
    zThrowableCollideCallback collideCB;
    zThrowableDestroyCallback destroyCB;
    const char* splashName;
    U32 flags;
};

StaticThrowableProperty staticThrowableProperties[ezThrowableSize_Count] = {
    { HASH_Small, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * PI, zThrowableSystemSmallCollideCB, zThrowableSystemDefaultDestroyCB,
      "Small Thrown Object Splash", 0 },
    { HASH_Medium, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * PI, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash", 0 },
    { HASH_Large, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * PI, zThrowableSystemLargeCollideCB, zThrowableSystemDefaultDestroyCB,
      "Large Thrown Object Splash", 0 },
};

struct ThrowableModelMap
{
    U32 model;
    U32 property;
    U32 animCode;
};

struct ThrowableTableAssetRow
{
    U32 model;
    U32 type;
    U32 shrapnel;
    S32 damage;
    F32 damageRadius;
};

struct ThrowableTableAsset : xTableAsset
{
    enum { VERSION = 3 };

    ThrowableTableAssetRow rows[];
};

ThrowableModelMap* throwModelMap;
U32 throwModelMapCount;
U32 throwModelMapMaxCount;

} // namespace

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

namespace {

zThrowableProperty* throwProperties;
U32 throwPropertiesCount;
U32 throwPropertiesMaxCount;

S32 UintCompare(U32 a, U32 b)
{
    if (a > b)
        return 1;
    if (a == b) {
        return 0;
    }
    return -1;
}

class BinaryMapCompare
{
public:
    S32 operator()(U32 a, const ThrowableModelMap& b) const { return UintCompare(a, b.model); }
};

zThrowableProperty* GetThrowableProperty(U32 id)
{
    if (id == 0xFFFFFFFF) {
        return NULL;
    }
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, id, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount ? &throwProperties[entry->property] : NULL;
}

inline void InsertModelMap(U32 model, U32 property, U32 animCode)
{
    ThrowableModelMap* point = &throwModelMap[throwModelMapCount];
    point->model = model;
    point->property = property;
    point->animCode = animCode;
    throwModelMapCount++;
}

} // namespace

struct RunningThrow
{
    xEnt* object;
    const xEnt* target;
    const zThrowableProperty* property;
    F32 time;
    F32 radius;
    F32 rotationRate;
    F32 emitRemaining;
    xVec3 startPosition;
    xVec3 velocity;
    xVec3 lastPosition;
    xVec3 collisionCenter;
    xVec3 rotationAxis;
    xVec3 splashLoc;
    zCommonPlayerUpgradeLevel upgradeLevel;
    xFXRibbon* ribbon;
    F32 ribDistance;
    xVec3 ribAverageWidth;
    bool splashed;
    bool dropped;
    bool firstUpdate;
};

namespace {

enum
{
    addedTargetsMaxCount = 16
};

struct PointTarget
{
    const xVec3* target;
    U8 priority;
};

RunningThrow* runningThrows;
PointTarget* addedTargets;
S32 addedTargetsCount;

RunningThrow* AllocateThrow(xEnt* object, const zThrowableProperty* property)
{
    if (!property) {
        property = GetThrowableProperty(object->asset->modelInfoID);
    }

    S32 index = zThrowableSystemFindRunningThrow(NULL);

    object->bupdate(object, (xVec3*)&object->model->Mat->pos);
    object->baseFlags |= k_XBASE_UNK_0x80;

    RunningThrow* thr = &runningThrows[index];
    thr->object = object;
    thr->time = 0.0f;
    thr->emitRemaining = 0.0f;
    thr->rotationRate = property->rotationRate;
    thr->property = property;
    thr->startPosition = *xBoundCenter(&object->bound);
    thr->lastPosition = *(xVec3*)&object->model->Mat->pos;
    thr->splashed = false;
    thr->splashLoc.x = HUGE;
    thr->dropped = false;
    thr->firstUpdate = true;

    switch (object->bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        thr->radius = object->bound.sph.r;
        xVec3Sub(&thr->collisionCenter, &object->bound.sph.center, &thr->startPosition);
        break;
    case k_XBOUNDTYPE_BOX:
    case k_XBOUNDTYPE_OBB:
    {
        F32 tx = object->bound.box.box.upper.x - object->bound.box.box.lower.x;
        F32 ty = object->bound.box.box.upper.z - object->bound.box.box.lower.y;
        F32 tz = object->bound.box.box.upper.z - object->bound.box.box.lower.z;
        // BUG: ty is added twice, tz never
        thr->radius = (tx + ty + ty) / 3.0f;
        xVec3Sub(&thr->collisionCenter, &object->bound.box.center, &thr->startPosition);
        break;
    }
    }

    if (!thr->ribbon && (throwEffectFlags[thr->upgradeLevel] & 4) && thr->object->baseType != eBaseTypeNPC) {
        thr->ribbon = initRibbon(zFXRibbonPoolNew());
    } else {
        thr->ribbon = NULL;
    }

    return thr;
}

namespace {

void CalcTrajectory(const xVec3* entCenter, const xVec3* point, const zThrowableProperty* property, const xVec3*,
                    RunningThrow* thr, F32* angle, F32* time)
{
    F32 targetTime = property->maxThrowTime;

    xVec3 direction;
    xVec3Sub(&direction, point, entCenter);
    F32 throwDistance = direction.normalize();

    F32 launchSpeed = throwDistance / property->maxThrowTime;
    if (launchSpeed < property->minThrowSpeed) {
        launchSpeed = property->minThrowSpeed;
        targetTime = throwDistance / property->minThrowSpeed;
    }

    F32 Vxz = launchSpeed * xsqrt(xsqr(direction.x) + xsqr(direction.z));
    F32 Vy = launchSpeed * direction.y;

    if (angle) {
        *angle = xasin(direction.y);
    }

    if (time) {
        *time = targetTime;
    }

    if (thr) {
        xVec3 directionXZ;
        xVec3Copy(&directionXZ, &direction);
        directionXZ.y = 0.0f;
        directionXZ.normalize();

        xVec3Cross(&thr->rotationAxis, &g_Y3, &directionXZ);
        xVec3SMul(&thr->velocity, &directionXZ, Vxz);
        thr->velocity.y = Vy;
    }
}

bool CanHit(const xVec3& pos, const xVec3& target, const xVec3& direction, F32 throwRange, F32 cosMaxAngle,
            F32* lengthReturn, F32* cosAngleReturn)
{
    F32 targetHeight;
    xVec3 posToTargetXZ;
    xVec3Sub(&posToTargetXZ, &target, &pos);
    targetHeight = posToTargetXZ.y;
    posToTargetXZ.y = 0.0f;

    F32 lengthToTargetXZ = xVec3LengthFast(&posToTargetXZ);
    xVec3SMulBy(&posToTargetXZ, 1.0f / MAX(EPSILON, lengthToTargetXZ));

    F32 cosAngle = xVec3Dot(&posToTargetXZ, &direction);
    if (cosAngle < cosMaxAngle) {
        return false;
    }

    F32 tanThrowAngle = targetHeight / lengthToTargetXZ;
    if (tanThrowAngle > TAN_THROW_MAX_ANGLE || tanThrowAngle < TAN_THROW_MIN_ANGLE) {
        return false;
    }

    F32 cosThrowAngle = xsqrt(1.0f / (xsqr(tanThrowAngle) + 1.0f));
    if (lengthToTargetXZ / cosThrowAngle > throwRange) {
        return false;
    }

    if (lengthReturn) {
        *lengthReturn = lengthToTargetXZ;
    }

    if (cosAngleReturn) {
        *cosAngleReturn = cosAngle;
    }

    return true;
}

} // namespace

void DestroyThrow(RunningThrow& thr)
{
    xEnt* ent = thr.object;
    if (ent) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (!CURPLAYERS[i]->Get_humanPlayer()) {
                CURPLAYERS[i]->GetHelperAI().InvalidateGuardPosition(*thr.object);
            }
        }
    }

    thr.object = NULL;

    if (thr.ribbon) {
        zFXRibbonPoolDelete(thr.ribbon);
        thr.ribbon = NULL;
    }
}

xTWEAKABLE F32 SPARK_EMIT_PER_DIST = 2.0f;
xTWEAKABLE F32 SPARK_EMIT_DIST_RAND = 0.5f;
xTWEAKABLE F32 SPARK_DIR_VARIANCE_ANGLE = PI * 15.0f / 180.0f;
xTWEAKABLE F32 SPARK_LIFETIME_MIN = 0.5f;
xTWEAKABLE F32 SPARK_LIFETIME_RAND = 0.5f;
xTWEAKABLE F32 SPARK_VELOCITY_MIN = 10.0f;
xTWEAKABLE F32 SPARK_VELOCITY_RAND = 6.0f;
xTWEAKABLE F32 SPARK_SIZE_MIN = 0.1f;
xTWEAKABLE F32 SPARK_SIZE_RAND = 0.05f;
xTWEAKABLE F32 GLINT_LENGTH_MIN = 0.3f;
xTWEAKABLE F32 GLINT_LENGTH_RAND = 0.15f;
xTWEAKABLE F32 GLINT_LENGTH_CLAMP_MIN = 0.5f;
xTWEAKABLE F32 GLINT_LENGTH_CLAMP_RAND = 0.15f;

void EmitSparks(const xVec3& start, const xVec3& dir, F32 distance, F32 dt)
{
    S32 numParticles = zParticleCustomRequestSpark(distance * SPARK_EMIT_PER_DIST + 0.5f, -1);
    if (numParticles > 0) {
        xVec3* locList = (xVec3*)xMEMPUSHTEMP(numParticles * sizeof(xVec3));
        xVec3* dirList = (xVec3*)xMEMPUSHTEMP(numParticles * sizeof(xVec3));
        F32* lenVelList = (F32*)xMEMPUSHTEMP(numParticles * sizeof(F32));

        F32 cosangle = icos(SPARK_DIR_VARIANCE_ANGLE);
        xMat3x3 dirMat;
        xMat3x3LookVec(&dirMat, &dir);

        // BUG: dirList is tested twice
        if (locList && dirList && dirList) {
            S32 particleCounter;
            xVec3* locPtr = locList;
            xVec3* dirPtr = dirList;
            F32* lenPtr = lenVelList;
            for (particleCounter = 0; particleCounter < numParticles; particleCounter++) {
                *locPtr = start;
                locPtr->AddScale(dir, distance * particleCounter / numParticles + xrand_RandomFloatRange(-SPARK_EMIT_DIST_RAND, SPARK_EMIT_DIST_RAND));
                locPtr++;

                F32 ang = 2.0f * PI * xurand();
                F32 uz = xurand() * (1.0f - cosangle) + cosangle;
                F32 r = xsqrt(1.0f - xsqr(uz));
                dirPtr->assign(r * icos(ang), r * isin(ang), uz);
                xMat3x3RMulVec(dirPtr, &dirMat, dirPtr);
                dirPtr->Scale(xrand_GenRandFloat() * SPARK_VELOCITY_RAND + SPARK_VELOCITY_MIN);
                dirPtr++;

                F32 length = xrand_GenRandFloat() * GLINT_LENGTH_RAND + GLINT_LENGTH_MIN;
                *lenPtr = MIN(length, GLINT_LENGTH_CLAMP_MIN);
                lenPtr++;
            }

            zParticleCustomEmitSpark(locList, dirList, numParticles, SPARK_LIFETIME_MIN, SPARK_LIFETIME_RAND, SPARK_SIZE_MIN,
                                     SPARK_SIZE_RAND, dt, 20.0f, -1);
            zParticleCustomEmitGlint(locList, dirList, lenVelList, numParticles, SPARK_LIFETIME_MIN, SPARK_LIFETIME_RAND,
                                     SPARK_SIZE_MIN, SPARK_SIZE_RAND, GLINT_LENGTH_MIN, GLINT_LENGTH_RAND,
                                     GLINT_LENGTH_CLAMP_MIN, GLINT_LENGTH_CLAMP_RAND, dt, 20.0f, -1);
        }

        xMEMPOPTEMP(lenVelList);
        xMEMPOPTEMP(dirList);
        xMEMPOPTEMP(locList);
    }
}

z::smoke_trail::smoke_config smokeConfig;

void SetupSmoke()
{
    smokeConfig = z::smoke_trail::default_config;
    smokeConfig.SMOKE_ALPHA_DELTA = -0.3f;
    smokeConfig.SMOKE_COLOR = 0.3f;
    smokeConfig.SMOKE_EMIT_RATE = 20.0f;
    smokeConfig.SMOKE_ROTATION_DELTA_MAX = 1.0f;
    smokeConfig.SMOKE_ROTATION_DELTA_MIN = -1.0f;
    smokeConfig.START_ALPHA = 0.6f;
    smokeConfig.SMOKE_SIZE_DELTA = 1.1f;
    smokeConfig.SMOKE_START_SIZE = 0.5f;
}

void EmitRibbon(RunningThrow& thr, xVec3& currentPosition, xVec3& lastPosition)
{
    if (thr.ribbon->empty()) {
        thr.ribbon->insert(lastPosition, xVec3::m_Null, 0.0f, 0.0f, 0);
        thr.ribDistance = 0.0f;
        thr.ribAverageWidth = xVec3::m_Null;
    }

    xVec3 dir;
    dir.Sub(currentPosition, thr.lastPosition);
    thr.ribDistance += currentPosition.Distance(thr.lastPosition);

    xVec3* prevWidth = &thr.ribbon->begin()->norm;

    if (xfeq0(dir.length2())) {
        return;
    }

    dir.normalize();
    xVec3 widthDir;
    widthDir.cross(dir, globals.cam->mat.at);
    if (xfeq0(widthDir.length2())) {
        return;
    }

    widthDir.normalize();
    thr.ribAverageWidth += widthDir;
    if (thr.ribDistance >= 0.2f) {
        thr.ribAverageWidth.safe_normalize(widthDir);
        xVec3 negWidthDir;
        negWidthDir.Negate(thr.ribAverageWidth);

        xVec3 norm;
        if (xVec3Dot(prevWidth, &negWidthDir) > xVec3Dot(prevWidth, &thr.ribAverageWidth)) {
            norm = negWidthDir;
        } else {
            norm = thr.ribAverageWidth;
        }

        for (S32 ct = 0; ct < (S32)thr.ribbon->size() && ct < 4; ct++) {
            norm += (thr.ribbon->begin() + ct)->norm;
        }

        norm.normalize();
        thr.ribbon->insert(currentPosition, norm, 1.0f, 1.0f, 0);
        thr.ribAverageWidth = xVec3::m_Null;
        thr.ribDistance = 0.0f;
    }
}

} // namespace

void zThrowableSystemClearAddedTargets()
{
    xMemorySetV32A32(addedTargets, 0, sizeof(PointTarget) * addedTargetsMaxCount);
    addedTargetsCount = 0;
}

S32 zThrowableSystemFindRunningThrow(const xEnt* object)
{
    if (!runningThrows) {
        return -1;
    }

    for (S32 i = 0; i < runningThrowsMaxCount; i++)
        if (runningThrows[i].object == object)
            return i;

    return -1;
}

xEnt* zThrowableSystemFindRunningThrowObject(S32 index)
{
    return runningThrows[index].object;
}

xEnt* zThrowableSystemFindRunningThrowTarget(S32 index)
{
    if (!runningThrows[index].object) {
        return NULL;
    }
    return (xEnt*)runningThrows[index].target;
}

void zThrowableSystemStartScenePrepare()
{
    throwModelMap = NULL;
    throwModelMapCount = 0;
    throwModelMapMaxCount = 0;
    throwProperties = NULL;
    throwPropertiesCount = 0;
    throwPropertiesMaxCount = 0;
    runningThrows = NULL;
    addedTargets = (PointTarget*)xMEMALLOC(sizeof(PointTarget) * addedTargetsMaxCount, 0);
    zThrowableSystemClearAddedTargets();

    SetupSmoke();

    shockwaveConfig.maxTime = SHOCKWAVE_TIME;
    shockwaveConfig.maxScale.assign(1.0f);
    shockwaveConfig.modelFile = xModelFindAtomic(HASH_fx_nuke_bob_shock);
    shockwaveConfig.surface = NULL;
}

void zThrowableSystemAddBasicTypes()
{
    S32 count = xSTAssetCountByType('TRWT');
    throwPropertiesMaxCount = 0x30;
    throwModelMapMaxCount = 0x90;
    for (S32 i = 0; i < count; i++) {
        U32 size;
        ThrowableTableAsset* table = (ThrowableTableAsset*)xSTFindAssetByType('TRWT', i, &size);
        throwModelMapMaxCount += table->numRows * 2;
        throwPropertiesMaxCount += table->numRows;
    }

    throwModelMapCount = 0;
    throwModelMap = (ThrowableModelMap*)xMEMALLOC(throwModelMapMaxCount * sizeof(ThrowableModelMap), 0);

    throwPropertiesCount = 0;
    throwProperties = (zThrowableProperty*)xMEMALLOC(throwPropertiesMaxCount * sizeof(zThrowableProperty), 0);
    xMemorySetV32A32(throwProperties, 0, throwPropertiesMaxCount * sizeof(zThrowableProperty));

    for (S32 i = 0; i < count; i++) {
        ThrowableTableAsset* table = (ThrowableTableAsset*)xSTFindAssetByType('TRWT', i, NULL);
        for (U32 j = 0; j < table->numRows; j++) {
            const StaticThrowableProperty& staticProperties = staticThrowableProperties[table->rows[j].type];
            throwProperties[throwPropertiesCount].maxThrowSpeed = staticProperties.maxThrowSpeed;
            throwProperties[throwPropertiesCount].minThrowSpeed = staticProperties.minThrowSpeed;
            throwProperties[throwPropertiesCount].dropSpeed = staticProperties.dropSpeed;
            throwProperties[throwPropertiesCount].rotationRate = staticProperties.rotationRate;
            throwProperties[throwPropertiesCount].maxThrowTime = staticProperties.maxThrowTime;
            throwProperties[throwPropertiesCount].collideCB = staticProperties.collideCB;
            throwProperties[throwPropertiesCount].destroyCB = staticProperties.destroyCB;
            throwProperties[throwPropertiesCount].collideCBData = &table->rows[j];
            throwProperties[throwPropertiesCount].destroyCBData = &table->rows[j];
            throwProperties[throwPropertiesCount].splashID = staticProperties.splashName ? zSplashFindType(staticProperties.splashName) : -1;
            throwProperties[throwPropertiesCount].splashID = staticProperties.splashName ? zSplashFindType(staticProperties.splashName) : -1;
            throwProperties[throwPropertiesCount].flags = staticProperties.flags;
            if (table->rows[j].shrapnel) {
                throwProperties[throwPropertiesCount].shrapnel = (zShrapnelAsset*)xSTFindAsset(table->rows[j].shrapnel);
            }

            throwModelMap[throwModelMapCount].model = table->rows[j].model;
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwModelMap[throwModelMapCount].model = xStrHashCat(table->rows[j].model, ".DFF");
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwModelMap[throwModelMapCount].model = xStrHashCat(table->rows[j].model, ".MINF");
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwPropertiesCount++;
        }
    }
}

void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 minThrowSpeed, F32 maxThrowSpeed, F32 dropSpeed,
                              F32 maxThrowTime, F32 rotationRate, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp)
{
    if (!throwModelMap) {
        return;
    }

    zThrowableProperty& props = throwProperties[throwPropertiesCount];
    props.minThrowSpeed = minThrowSpeed;
    props.maxThrowSpeed = maxThrowSpeed;
    props.maxThrowTime = maxThrowTime;
    props.dropSpeed = dropSpeed;
    props.rotationRate = rotationRate;
    props.collideCB = collide;
    props.collideCBData = collideData;
    props.destroyCB = destroy;
    props.destroyCBData = destroyData;
    props.shrapnel = shrapnel;
    props.splashID = splashName ? zSplashFindType(splashName) : -1;
    props.flags = flags;
    props.preferOffset = !preferOffset ? g_O3 : *preferOffset;
    props.preferUp = !preferUp ? g_Y3 : *preferUp;

    InsertModelMap(baseModel, throwPropertiesCount, animCode);
    InsertModelMap(xStrHashCat(baseModel, ".DFF"), throwPropertiesCount, animCode);
    InsertModelMap(xStrHashCat(baseModel, ".MINF"), throwPropertiesCount, animCode);

    throwPropertiesCount++;
}

void zThrowableSystemFinishScenePrepare()
{
    if (!throwModelMap) {
        return;
    }

    quicksort_uint(throwModelMap, throwModelMapCount, sizeof(ThrowableModelMap), 0);

    zScene* sc = globals.sceneCur;
    for (U32 i = 0; i < sc->num_base; i++) {
        xBase* base = sc->base[i];
        if (base && (base->baseType == eBaseTypeStatic || base->baseType == eBaseTypeBoulder ||
                     base->baseType == eBaseTypePlatform)) {
            xEnt* ent = (xEnt*)base;
            if (GetThrowableProperty(ent->asset->modelInfoID)) {
                ent->moreFlags |= k_MORE_FLAGS_THROWABLE;
                ent->asset->moreFlags |= k_MORE_FLAGS_THROWABLE;
            }
        }
    }

    runningThrows = (RunningThrow*)xMEMALLOC(sizeof(RunningThrow) * runningThrowsMaxCount, 0);
    xMemorySetV32A32(runningThrows, 0, sizeof(RunningThrow) * runningThrowsMaxCount);
}

void zThrowableSystemReset()
{
    if (throwModelMap)
        xMemorySetV32A32(runningThrows, 0, sizeof(RunningThrow) * runningThrowsMaxCount);
}

U32 zThrowableSystemGetAnimCode(U32 model)
{
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, model, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount ? entry->animCode : 0;
}

zThrowableProperty* zThrowableSystemGetProperty(U32 model)
{
    return GetThrowableProperty(model);
}

bool zThrowableSystemModelAddedBeforeSort(U32 model)
{
    for (U32 i = 0; i < throwModelMapCount; i++) {
        if (model == throwModelMap[i].model) {
            return true;
        }
    }
    return false;
}

F32 zThrowableSystemGetLaunchPointAngle(xEnt*, xEnt* ent, const xEnt*, const xVec3* point, const xVec3* velocity)
{
    F32 angle;
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    CalcTrajectory(xBoundCenter(&ent->bound), point, property, velocity, NULL, &angle, NULL);
    return angle;
}

void zThrowableSystemLaunchPoint(xEnt*, xEnt* ent, const xEnt* target, const xVec3* point, const xVec3*,
                                 zCommonPlayerUpgradeLevel throwUpgradeLevel, xVec3* throwVelocity)
{
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    RunningThrow* thr = AllocateThrow(ent, property);
    thr->upgradeLevel = throwUpgradeLevel;
    thr->target = target;
    CalcTrajectory(xBoundCenter(&ent->bound), point, property, NULL, thr, NULL, NULL);

    if (throwVelocity) {
        xVec3Copy(throwVelocity, &thr->velocity);
    }
}

F32 zThrowableSystemGetLaunchDirAngle()
{
    return 0.0f;
}

F32 zThrowableSystemGetLaunchVelocity(xEnt* ent)
{
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    return property->maxThrowSpeed;
}

void zThrowableSystemLaunchDirection(zPlayer* player, xEnt* ent, const xVec3* directionXZ,
                                     zCommonPlayerUpgradeLevel throwUpgradeLevel, xVec3* throwVelocity)
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
    thr->upgradeLevel = throwUpgradeLevel;
    xVec3SMul(&thr->velocity, directionXZ, thr->property->maxThrowSpeed);
    thr->velocity.y = 0.0f;
    xVec3Cross(&thr->rotationAxis, &g_Y3, directionXZ);

    player->model->Anim->Single->BilinearLerp[0] = 0.0f;

    if (throwVelocity) {
        xVec3Copy(throwVelocity, &thr->velocity);
    }
}

void zThrowableSystemDrop(xEnt* ent, const xVec3* direction)
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
    thr->upgradeLevel = ezCommonPlayerUpgradeLevel_Normal;
    xVec3SMul(&thr->velocity, direction, COS_DROP_ANGLE * thr->property->dropSpeed);
    thr->velocity.y = SIN_DROP_ANGLE * thr->property->dropSpeed;
    thr->rotationRate = 0.0f;
    thr->dropped = true;
}

void zThrowableSystemDestroy(xEnt* ent, bool impact)
{
    if (!runningThrows) {
        return;
    }

    S32 index = zThrowableSystemFindRunningThrow(ent);
    if (index != -1) {
        runningThrows[index].object = NULL;
    }

    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    if (property) {
        U32 result = property->destroyCB(ent, property->destroyCBData, impact);
        if ((result & 1) && property->shrapnel) {
            property->shrapnel->initCB(property->shrapnel, ent->model, NULL, NULL, NULL);
        }
    }
}

void zThrowableSystemSweptSpherePrepare(S32 index, xSweptSphere& sws, F32 dt, xVec3& curPos, S32 npcThrow, S32 useOldBound)
{
    if (index == -1) {
        return;
    }

    RunningThrow& thr = runningThrows[index];

    if (thr.firstUpdate) {
        curPos = thr.startPosition;
        xSweptSpherePrepare(&sws, &curPos, &curPos, thr.radius, 1);
        return;
    }

    F32 locTime = thr.time;
    locTime += dt;
    if (locTime > THROW_MAX_TIME) {
        xSweptSpherePrepare(&sws, &xVec3::m_Null, &xVec3::m_Null, 0.0f, 1);
        return;
    }

    xVec3 currentPosition;
    xVec3SMul(&currentPosition, &thr.velocity, locTime);
    xVec3Add(&currentPosition, &currentPosition, &thr.startPosition);
    if (thr.dropped) {
        currentPosition.y -= FALLING_GRAVITY * locTime * locTime / 2.0f;
    }
    else if (locTime >= thr.property->maxThrowTime) {
        F32 fallTime = locTime - thr.property->maxThrowTime;
        currentPosition.y -= FALLING_GRAVITY * fallTime * fallTime / 2.0f;

        xVec3 velDirXZ = { thr.velocity.x, 0.0f, thr.velocity.z };
        F32 speedXZ = velDirXZ.normalize();
        F32 maxDecelTime = speedXZ / FALLING_DECELERATION_XZ;
        F32 decelTime = MIN(maxDecelTime, fallTime);
        currentPosition.AddScale(velDirXZ, -0.5f * FALLING_DECELERATION_XZ * decelTime * decelTime);
        if (fallTime > maxDecelTime) {
            F32 zeroVelocityTime = fallTime - maxDecelTime;
            currentPosition.AddScale(velDirXZ, -zeroVelocityTime * speedXZ);
        }
    }

    xVec3 posToBoundCenter = g_O3;
    if (!xfeq0(thr.rotationRate) && !npcThrow) {
        xMat3x3 rot;
        xMat3x3RotC(&rot, &thr.rotationAxis, thr.rotationRate * dt);

        const xVec3& position = thr.lastPosition;
        const xVec3& boundCenter = *xBoundCenter(&thr.object->bound);
        posToBoundCenter.Sub(boundCenter, position);

        xMat3x3RMulVec(&posToBoundCenter, &rot, &posToBoundCenter);

        currentPosition -= posToBoundCenter;

        xMat3x3Mul((xMat3x3*)thr.object->model->Mat, (xMat3x3*)thr.object->model->Mat, &rot);
    } else {
        const xVec3& position = thr.lastPosition;
        xVec3 boundCenter;
        if (useOldBound) {
            boundCenter = *xBoundCenter(((zNPC::zNPCCommon*)thr.object)->GetOldBound());
        } else {
            boundCenter = *xBoundCenter(&thr.object->bound);
        }
        posToBoundCenter.Sub(boundCenter, position);
        currentPosition -= posToBoundCenter;
    }

    xVec3 collStart, collEnd;
    xVec3Add(&collStart, &thr.lastPosition, &thr.collisionCenter);
    xVec3Add(&collStart, &collStart, &posToBoundCenter);
    xVec3Add(&collEnd, &currentPosition, &thr.collisionCenter);
    xVec3Add(&collEnd, &collEnd, &posToBoundCenter);

    xSweptSpherePrepare(&sws, &collStart, &collEnd, thr.radius, 1);

    curPos = currentPosition;
}

void zThrowableSystemUpdate(F32 dt)
{
    if (!runningThrows) {
        return;
    }

    xSweptSphere sws;

    for (U32 i = 0; i < runningThrowsMaxCount; i++) {
        RunningThrow& thr = runningThrows[i];
        if (!thr.object) {
            continue;
        }

        if (thr.firstUpdate) {
            thr.firstUpdate = false;
            continue;
        }

        if (thr.object->baseFlags & k_XBASE_IS_UPDATE_CULLED) {
            zEntEvent(thr.object, thr.object, eEventDestroy);
            DestroyThrow(thr);
            continue;
        }

        xVec3 currentPosition;
        if (thr.object->baseType == eBaseTypeNPC &&
            ((zNPC::zNPCCommon*)thr.object)->manager.getCurrentBehavior() == ((zNPC::zNPCCommon*)thr.object)->manager.getThrowBehavior()) {
            zThrowableSystemSweptSpherePrepare(i, sws, dt, currentPosition, TRUE, TRUE);
        } else {
            zThrowableSystemSweptSpherePrepare(i, sws, dt, currentPosition, FALSE, FALSE);
        }

        U32 effectFlags = throwEffectFlags[thr.upgradeLevel];
        if (effectFlags) {
            xVec3 dir;
            dir.Sub(sws.end, sws.start);
            F32 dist = dir.safe_normalize(xVec3::m_Null);
            if (dist > 0.0f) {
                if (effectFlags & 1) {
                    xVec3 start;
                    start.AddScale(sws.start, dir, -sws.radius);
                    EmitSparks(start, dir, dist, dt);
                }
                if (effectFlags & 2) {
                    z::smoke_trail::emit(thr.emitRemaining, sws.end, thr.velocity, dt, &smokeConfig);
                }
                if (thr.ribbon) {
                    xVec3 start;
                    start.AddScale(sws.start, dir, -sws.radius);
                    EmitRibbon(thr, sws.end, start);
                }
            }
        }

        thr.time += dt;
        if (thr.time > THROW_MAX_TIME) {
            zEntEvent(thr.object, thr.object, eEventDestroy);
            DestroyThrow(thr);
            continue;
        }

        S32 result;
        U32 old_filter_flags = xClumpColl_SetFilterFlags(0, 0xc, 0xc);
        result = xSweptSphereToScene(&sws, globals.sceneCur, thr.object, k_XENT_COLLTYPE_PC, 0);
        if (sws.optr && xBaseIsEntity((xBase*)sws.optr) &&
            !xEntIsVisible((xEnt*)sws.optr) && !zDestructibleGetFromEntity((xEnt*)sws.optr)) {
            result = 0;
        }
        xClumpColl_RestoreFilterFlags(old_filter_flags);

        result |= xSweptSphereToPlayer(&sws, globals.sceneCur, CURPLAYERS.GetMrI(), k_XENT_COLLTYPE_PC, 0);
        if (result) {
            xSweptSphereGetResults(&sws);

            xSurface* ground = zSurfaceGetSurface(&sws);
            zSurfaceProps* prop = NULL;
            if (ground) {
                prop = (zSurfaceProps*)ground->moprops;
            }

            if (prop && prop->asset && prop->asset->swimmable_surface) {
                thr.splashed = true;
                thr.splashLoc.y = sws.worldContact.y;
                if (thr.property->splashID != -1) {
                    F32 dx = sws.worldContact.x - thr.splashLoc.x;
                    F32 dz = sws.worldContact.z - thr.splashLoc.z;
                    F32 xzdist2 = xsqr(dx) + xsqr(dz);
                    if (xzdist2 >= xsqr(SPLASH_MIN_DIST)) {
                        zSplashEmit(thr.property->splashID, sws.worldContact);
                        thr.splashLoc = sws.worldContact;
                    }
                }
            }
            else if (zThrowableSystemHandleCollision(thr.property, thr.object, (xEnt*)sws.optr, &sws.worldPos,
                                                       &sws.worldContact, &thr.velocity, thr.upgradeLevel)) {
                DestroyThrow(thr);
                continue;
            }
        }

        thr.lastPosition = currentPosition;
        *(xVec3*)&thr.object->model->Mat->pos = currentPosition;

        if (thr.object->frame) {
            thr.object->frame->mat = *(xMat4x3*)thr.object->model->Mat;
        }

        thr.object->bupdate(thr.object, &thr.lastPosition);
        xModelEval(thr.object->model);
        RwMatrixUpdate(thr.object->model->Mat);
        if (thr.object->baseType == eBaseTypeStatic) {
            zEntSimpleObj_MoveUpdate((zEntSimpleObj*)thr.object);
        }

        if (thr.splashed) {
            F32 ymin = thr.splashLoc.y - thr.radius;
            if (xEntGetCenter(thr.object)->y < ymin) {
                zEntEvent(thr.object, thr.object, eEventDestroy);
                DestroyThrow(thr);
                continue;
            }
        }
    }
}

bool zThrowableSystemHandleCollision(const zThrowableProperty* property, xEnt* thrown, xEnt* hit, const xVec3* objectPos,
                                     const xVec3* point, const xVec3* velocity, zCommonPlayerUpgradeLevel upgradeLevel)
{
    F32 blastRadius;

    if (thrown->frame) {
        thrown->frame->mat.pos = *objectPos;
    }

    thrown->model->Mat->pos = *(const RwV3d*)objectPos;

    xEntEnable(thrown);
    U32 result = property->collideCB(blastRadius, thrown, hit, point, velocity, carryDamageMultipliers[upgradeLevel],
                                     carryRadiusMultipliers[upgradeLevel], property->collideCBData);

    if (result & 1) {
        U32 result = property->destroyCB(thrown, property->destroyCBData, true);

        if ((result & 1) && property->shrapnel) {
            property->shrapnel->initCB(property->shrapnel, thrown->model, NULL, NULL, NULL);
        }

        if (upgradeLevel == ezCommonPlayerUpgradeLevel_Level2 && blastRadius > 0.0f) {
            zFXShockwaveStart(&shockwaveConfig, *point, blastRadius);
        }
        return true;
    }

    return false;
}

namespace {

class TargetFind
{
public:
    TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets, const xVec3* direction,
               S32 targetSize, S32* numFound, const zThrowableProperty* property);
    bool AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, F32 cosMaxAngle) const;

    bool operator()(xEnt& ent) const
    {
        if (*numFound >= targetSize) {
            return false;
        }

        if ((!xEntIsVisible(&ent) && !zDestructibleGetFromEntity(&ent)) || !xEntIsEnabled(&ent) || &ent == thrown) {
            return true;
        }

        zDestructible* dest;
        if (ent.baseType != eBaseTypeNPC || !((zNPC::zNPCCommon*)&ent)->CanBeTargeted()) {
            dest = zDestructibleGetFromEntity(&ent);
            if (!dest || dest->cur_hit_pts == dest->hit_pts) {
                return true;
            }
        }

        U8 priority;
        if (ent.baseType == eBaseTypeNPC) {
            priority = ((zNPC::zNPCCommon*)&ent)->get_target_priority();
        } else {
            priority = dest->asset->target_priority;
        }

        if (!priority) {
            return true;
        }

        if (ent.baseType == eBaseTypeNPC && ((zNPC::zNPCCommon*)&ent)->GetNPCType() == eNPCType_RobotTank) {
            return AddPossibleTarget(&ent, ((zNPC::zNPCRobotTank*)&ent)->GetReticlePos(), priority, COS_THROW_TARGET_MAX_ANGLE);
        }

        return AddPossibleTarget(&ent, xBoundCenter(&ent.bound), priority, COS_THROW_TARGET_MAX_ANGLE);
    }

private:
    xVec3 boundCenter;
    const xEnt* thrown;
    const xEnt* currentTarget;
    zThrowableSystemTarget* targets;
    const xVec3* direction;
    S32 targetSize;
    S32* numFound;
    const zThrowableProperty* property;
};

class zThrowableSortFunctor
{
public:
    S32 operator()(const void* e1, const void* e2) const
    {
        const zThrowableSystemTarget* target1 = (const zThrowableSystemTarget*)e1;
        const zThrowableSystemTarget* target2 = (const zThrowableSystemTarget*)e2;

        if (target1->priority == target2->priority) {
            if (target1->sortKey > target2->sortKey) {
                return 1;
            } else if (target1->sortKey == target2->sortKey) {
                return 0;
            }
            return -1;
        }

        return target1->priority > target2->priority ? -1 : 1;
    }
};

} // namespace

S32 zThrowableSystemFindTargets(zPlayer* player, const xEnt* thrown, const xVec3* direction,
                                zThrowableSystemTarget* targets, const xEnt* currentTarget, S32 targetSize)
{
    const zThrowableProperty* property = GetThrowableProperty(thrown->asset->modelInfoID);

    S32 numFound = 0;

    xSphere searchSphere;
    searchSphere.r = property->maxThrowSpeed * property->maxThrowTime;
    xVec3SMul(&searchSphere.center, direction, searchSphere.r);
    xVec3AddTo(&searchSphere.center, &player->frame->mat.pos);

    TargetFind findCB(thrown, currentTarget, targets, direction, targetSize, &numFound, property);

    S32 i;
    for (i = 0; i < addedTargetsCount; i++) {
        findCB.AddPossibleTarget(NULL, addedTargets[i].target, addedTargets[i].priority, COS_THROW_TARGET_MAX_ANGLE);
    }

    xBound bound;
    xBoundFromSphere(bound, searchSphere);
    xGridCheckBound(colls_grid, bound, bound.qcd, findCB);
    xGridCheckBound(colls_oso_grid, bound, bound.qcd, findCB);
    xGridCheckBound(npcs_grid, bound, bound.qcd, findCB);

    zThrowableSortFunctor functor;
    quicksort(targets, numFound, sizeof(zThrowableSystemTarget), functor);

    return numFound;
}

namespace {

bool TargetFind::AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, F32 cosMaxAngle) const
{
    F32 lengthToTarget, cosAngle;
    if (!CanHit(boundCenter, *pos, *direction, property->maxThrowSpeed * property->maxThrowTime, cosMaxAngle,
                &lengthToTarget, &cosAngle)) {
        return true;
    }

    targets[*numFound].target = pos;
    targets[*numFound].ent = ent;
    targets[*numFound].sortKey = 1.0f - cosAngle;
    targets[*numFound].priority = priority;
    return ++*numFound < targetSize;
}

TargetFind::TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets,
                       const xVec3* direction, S32 targetSize, S32* numFound, const zThrowableProperty* property)
    : thrown(thrown), currentTarget(currentTarget), targets(targets), direction(direction), targetSize(targetSize),
      numFound(numFound), property(property)
{
    xVec3Copy(&boundCenter, xBoundCenter(&thrown->bound));
}

U32 zThrowableSystemGeneralCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                     F32 damageMultiplier, F32 radiusMultiplier, void* userData, F32, S32 defaultDamage)
{
    S32 damage = defaultDamage;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    damage = damage * damageMultiplier;

    xVec3 knockback;
    xVec3SMul(&knockback, velocity, 0.25f);
    knockback.y = 0.0f;

    zHitTarget hitTarget = (zHitTarget)zCombatGetHitTarget(thrown, hit);

    if (hit && hit->baseType == eBaseTypeNPC) {
        zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)hit;
        npc->AboutToBeHitBy(thrown);
    }

    if (row && !xfeq0(row->damageRadius)) {
        blastRadius = row->damageRadius * radiusMultiplier;
        sphere_damage(CURPLAYERS.GetMrI(), *pos, blastRadius, 0, damage, knockback.length(), 0.0f, zHS_THROW, hitTarget);
    } else if (hit) {
        blastRadius = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(CURPLAYERS.GetMrI(), damage, zHS_THROW, hitTarget, knockback, *pos, xVec3::m_Null, 0));
    }

    if (hit && hit->baseType == eBaseTypeNPC) {
        zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)hit;
        return npc->destroy_throwable((zThrowableSize)row->type) ? 1 : 4;
    }

    return 1;
}

} // namespace

U32 zThrowableSystemSmallCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                   F32 damageMultiplier, F32 radiusMultiplier, void* userData)
{
    return zThrowableSystemGeneralCollideCB(blastRadius, thrown, hit, pos, velocity, damageMultiplier, radiusMultiplier, userData, 0.3f, 25);
}

U32 zThrowableSystemMediumCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                    F32 damageMultiplier, F32 radiusMultiplier, void* userData)
{
    return zThrowableSystemGeneralCollideCB(blastRadius, thrown, hit, pos, velocity, damageMultiplier, radiusMultiplier, userData, 0.3f, 25);
}

U32 zThrowableSystemLargeCollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                   F32 damageMultiplier, F32 radiusMultiplier, void* userData)
{
    return zThrowableSystemGeneralCollideCB(blastRadius, thrown, hit, pos, velocity, damageMultiplier, radiusMultiplier, userData, 0.3f, 25);
}

U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*, bool)
{
    xBaseEnable(ent);

    if ((ent->baseType == eBaseTypeStatic || ent->baseType == eBaseTypeRubbleChunk) && ((zEntSimpleObj*)ent)->destructible) {
        F32 params[4] = { 10000000.0f };

        S32 runningThrowIndex = zThrowableSystemFindRunningThrow(ent);
        if (runningThrowIndex != -1) {
            DestroyThrow(runningThrows[runningThrowIndex]);
        }

        zEntEvent(ent, eEventHit, params);

        return 0;
    } else if (ent->baseType == eBaseTypeBoulder) {
        zEntEvent(ent, eEventKill);
        return 1;
    }

    ent->chkby &= (U8)~(k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC);
    xEntHide(ent);

    if (ent->driver) {
        ent->driver->driving_count--;
        ent->driver = NULL;
    }

    zGridUpdateEnt(ent);
    return 1;
}
