#ifndef ZSCREENWARP_H
#define ZSCREENWARP_H

#include "xBase.h"

struct xDynAsset;
struct zScreenWarpAsset;

class zScreenWarp : private xBase
{
    // flags
    enum zScreenWarpFlags
    {
        SW_FLAG_ENABLED = 0x1,
        SW_FLAG_RUNNING = 0x2
    };

public:
    static void SceneEnter();
    static void ResetAll();
    static void UpdateAll(F32 dt);
    static void RenderAll() {}
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);

private:
    zScreenWarp* next;
    zScreenWarpAsset* asset;
    F32 timer;
    U32 flags;

    void addDebugTweaks() {}
    void Reset();
    void Enable(bool bEnable);
    void Update(F32 dt);
    void UpdateState();
    static void EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32);
};

#endif
