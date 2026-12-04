#include "xCommon.h"
#include "zScreenWarp.h"

#include "containers.h"
#include "xCam.h"
#include "xDynAsset.h"
#include "xFont.h"
#include "xScreenWarp.h"
#include "zEvent.h"
#include "zGlobals.h"

struct zScreenWarpAsset : xDynAsset
{
    U32 effectType;
    U32 flags;
    xVec3 pos;
    F32 radius;
    F32 duration;
    F32 repeatDelay;
    F32 intensity;
    F32 frequency;
    F32 triggerDistance;
};

namespace {

zScreenWarp* sWarpList;

} // namespace

void zScreenWarp::SceneEnter()
{
    sWarpList = NULL;
}

void zScreenWarp::ResetAll()
{
    zScreenWarp* sw = sWarpList;
    while (sw) {
        sw->Reset();
        sw = sw->next;
    }
}

void zScreenWarp::UpdateAll(F32 dt)
{
    zScreenWarp* sw = sWarpList;
    while (sw) {
        sw->Update(dt);
        sw = sw->next;
    }
}

void zScreenWarp::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xBaseInit(&data, &asset);

    zScreenWarp* sw = (zScreenWarp*)&data;
    sw->asset = (zScreenWarpAsset*)&asset;
    sw->eventFunc = EventCB;
    sw->Reset();
    sw->addDebugTweaks();

    sw->next = sWarpList;
    sWarpList = sw;
}

void zScreenWarp::Reset()
{
    timer = 0.0f;
    flags = 0;
    Enable((asset->flags & SW_FLAG_ENABLED) ? true : false);
}

void zScreenWarp::Enable(bool bEnable)
{
    if (bEnable)
        flags |= SW_FLAG_ENABLED;
    else
        flags &= ~(SW_FLAG_ENABLED | SW_FLAG_RUNNING);
}

void zScreenWarp::Update(F32 dt)
{
    UpdateState();

    if (!(flags & SW_FLAG_RUNNING)) {
        return;
    }

    timer -= dt;
    if (timer > 0.0f) {
        return;
    }

    timer = asset->repeatDelay;
    xScreenWarp::emit(asset->pos, asset->radius, asset->duration, (xScreenWarp::type_enum)asset->effectType, asset->intensity, asset->frequency, 0);
}

void zScreenWarp::UpdateState()
{
    if (!(flags & SW_FLAG_ENABLED)) {
        return;
    }

    const xVec3* camPos = &globals.cam->mat.pos;
    F32 dist = xVec3DistFast(camPos, &asset->pos);

    bool bRunning = (flags & SW_FLAG_RUNNING) ? true : false;
    if (bRunning && dist > asset->triggerDistance) {
        flags &= ~SW_FLAG_RUNNING;
    }
    else if (!bRunning && dist < asset->triggerDistance) {
        flags |= SW_FLAG_RUNNING;
        timer = 0.0f;
    }
}

void zScreenWarp::EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zScreenWarp* sw = (zScreenWarp*)to;
    switch (toEvent) {
    case eEventOn:
        sw->Enable(true);
        break;
    case eEventOff:
        sw->Enable(false);
        break;
    case eEventReset:
    case eEventDebugReset:
        sw->Reset();
        break;
    }
}
