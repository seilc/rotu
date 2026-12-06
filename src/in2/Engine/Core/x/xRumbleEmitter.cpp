#include "xCommon.h"
#include "xRumbleEmitter.h"

#include "zEvent.h"
#include "xTRC.h"
#include "xRumbleManager.h"
#include "xGlobals.h"
#include "zScene.h"
#include "zPlayer.h"
#include "xSpacePartitionTree.h"

namespace {

void emitter_EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
    case eEventStartRumbleEffect:
    {
        xRumble::emitterBase* pEffect = (xRumble::emitterBase*)to;
        S32 startidx = 0;
        while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
            S32 padPort = xTRCPadGetPadPort(startidx);
            xRumble::Manager::Get().Add(&mPad[padPort], pEffect);
            startidx++;
        }
        break;
    }
    case eEventStopRumbleEffect:
    {
        xRumble::emitterBase* pEffect = (xRumble::emitterBase*)to;
        S32 startidx = 0;
        while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
            S32 padPort = xTRCPadGetPadPort(startidx);
            xRumble::Manager::Get().Stop(&mPad[padPort], pEffect);
            startidx++;
        }
        break;
    }
    }
}

}

namespace xRumble {

F32 effectAsset::GetIntensity(F32 currentTime, F32 totalTime) const
{
    switch (type) {
    case 0:
        return 1.0f;
    case 1:
    {
        F32 pulsePeriod = param1 + param2;
        if (currentTime - pulsePeriod * (U32)(currentTime / pulsePeriod) < param1) {
            return 1.0f;
        } else {
            return 0.0f;
        }
    }
    case 2:
        return (1.0f - icos(2.0f * PI * param1 * currentTime)) / 2.0f;
    case 3:
        if (totalTime - currentTime <= param1) {
            return (totalTime - currentTime) / param1;
        } else {
            return 1.0f;
        }
    case 4:
        if (currentTime < param1) {
            return currentTime / param1;
        } else {
            return 1.0f;
        }
    default:
        return 0.0f;
    }
}

void effect::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) effect((effectAsset*)&asset);
}

effect::effect(effectAsset* pAsset)
    : emitterBase()
{
    xBaseInit(this, pAsset);

    pEffectAsset = pAsset;
    eventFunc = emitter_EventCB;
    
    if (linkCount) {
        link = (xLinkAsset*)((U8*)pAsset + sizeof(effectAsset));
    }
}

void boxEmitter::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) boxEmitter((boxEmitterAsset*)&asset);
}

boxEmitter::boxEmitter(boxEmitterAsset* pAsset)
    : emitterBase()
{
    xBaseInit(this, pAsset);

    U32 size;
    pEffectAsset = (effectAsset*)xSTFindAsset(pAsset->effectID, &size);

    this->pAsset = pAsset;
    eventFunc = emitter_EventCB;

    if (linkCount) {
        link = (xLinkAsset*)((U8*)pAsset + sizeof(boxEmitterAsset));
    }
}

inline bool inBox(const xVec3& v, const xVec3& min, const xVec3& max)
{
    return v.x >= min.x && v.y >= min.y && v.z >= min.z &&
           v.x <= max.x && v.y <= max.y && v.z <= max.z;
}

bool boxEmitter::GetIntensity(const xVec3& playerPos, F32& intensity) const
{
    intensity = 0.0f;

#if PAL
    S32 charIndex = 0;
    if (CURPLAYERS[1]->Get_humanPlayer() && !CURPLAYERS[1]->IsDead())
        charIndex = 1;

    if (pAsset->onlyOnFloor && !(CURPLAYERS[charIndex]->collis->colls[0].flags & k_HIT_IT)) {
        return false;
    }
#else
    if (pAsset->onlyOnFloor && !(CURPLAYERS[0]->collis->colls[0].flags & k_HIT_IT)) {
        return false;
    }
#endif

    if (inBox(playerPos, pAsset->minCorner, pAsset->maxCorner)) {
        intensity = pEffectAsset->intensity;
        return true;
    }

    return false;
}

void sphericalEmitter::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) sphericalEmitter((sphericalEmitterAsset*)&asset);
}

sphericalEmitter::sphericalEmitter(sphericalEmitterAsset* pAsset)
    : emitterBase()
{
    xBaseInit(this, pAsset);

    this->pAsset = pAsset;
    eventFunc = emitter_EventCB;

    U32 size;
    pEffectAsset = (effectAsset*)xSTFindAsset(pAsset->effectID, &size);

    radiusSqrd = xsqr(pAsset->radius);

    if (linkCount) {
        link = (xLinkAsset*)((U8*)pAsset + sizeof(sphericalEmitterAsset));
    }
}

bool sphericalEmitter::GetIntensity(const xVec3& playerPos, F32& intensity) const
{
    intensity = 0.0f;

    F32 distSqrd = xVec3Dist2(&playerPos, &pAsset->position);

    if (distSqrd > radiusSqrd) {
        return false;
    }

    if (pAsset->onlyRumbleOnY && !xeq(pAsset->position.y / playerPos.y, 1.0f, 0.1f)) {
        return false;
    }

#if PAL
    S32 charIndex = 0;
    if (CURPLAYERS[1]->Get_humanPlayer() && !CURPLAYERS[1]->IsDead())
        charIndex = 1;

    if (pAsset->onlyOnFloor && !CURPLAYERS[charIndex]->IsFloorColliding()) {
        return false;
    }
#else
    if (pAsset->onlyOnFloor && !CURPLAYERS[0]->IsFloorColliding()) {
        return false;
    }
#endif

    if (pAsset->fallOff) {
        intensity = pEffectAsset->intensity * (1.0f - xsqrt(distSqrd) / pAsset->radius);
    } else {
        intensity = pEffectAsset->intensity;
    }

    return true;
}

void sphericalEmitter::UpdatePosition(const xVec3& playerPos) const
{
    pAsset->position = playerPos;
}

F32 sphericalEmitter::GetTimeLeft()
{
    F32 timeLeft = 0.0f;
    S32 startidx = 0;
    while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
        S32 padPort = xTRCPadGetPadPort(startidx);
        timeLeft += Manager::Get().GetRumbleTimeLeft(&mPad[padPort], this);
        startidx++;
    }
    return timeLeft;
}

FreezableObjectEffect::FreezableObjectEffect()
    : emitterBase()
{
    mDefaultSphericalEmitterAsset = NULL;
    pEffectAsset = NULL;
}

void FreezableObjectEffect::Init(U32 sphereEmitterID)
{
    mDefaultSphericalEmitterAsset = (sphericalEmitterAsset*)xSTFindAsset(sphereEmitterID, NULL);
    if (!mDefaultSphericalEmitterAsset) {
        return;
    }
    pEffectAsset = (effectAsset*)xSTFindAsset(mDefaultSphericalEmitterAsset->effectID, NULL);
    if (!pEffectAsset) {
        return;
    }
    xBaseInit(this, mDefaultSphericalEmitterAsset);
    eventFunc = emitter_EventCB;
    mModifiableAsset = *mDefaultSphericalEmitterAsset;
    mRadiusSqrd = xsqr(mModifiableAsset.radius);
}

bool FreezableObjectEffect::GetIntensity(const xVec3& position, F32& intensity) const
{
    intensity = 0.0f;

    if (!pEffectAsset) {
        return false;
    }

    F32 distSqrd = xVec3Dist2(&position, &mModifiableAsset.position);

    if (distSqrd > mRadiusSqrd) {
        return false;
    }

    if (mModifiableAsset.onlyRumbleOnY && !xeq(mModifiableAsset.position.y / position.y, 1.0f, 0.1f)) {
        return false;
    }

    if (mModifiableAsset.fallOff) {
        intensity = pEffectAsset->intensity * (1.0f - xsqrt(distSqrd) / mModifiableAsset.radius);
    } else {
        intensity = pEffectAsset->intensity;
    }

    return true;
}

void FreezableObjectEffect::UpdatePosition(xVec3& newPosition)
{
    mModifiableAsset.position = newPosition;
}

}
