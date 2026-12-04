#ifndef ZNPC_H
#define ZNPC_H

#include "xBase.h"
#include "xVec3.h"
#include "zNPCAsset.h"

struct xModelAssetInfo;

struct zStoredSpawn
{
    S32 valid;
    xBase* from;
    xBase* to;
    U32 toEvent;
    F32 toParam[4];
    xBase* toParamWidget;
    U32 toParamWidgetID;
};

namespace zNPC {

class zNPCBase;

class zNPCInstance : public xBase
{
protected:
    struct instance_flags
    {
        bool living : 1;
        bool activated : 1;
        bool visibilityCull : 1;
        U32 pad : 29;
    };

    zNPCBase* npc_data;
    U32 type;
    zNPCAsset* npc_asset;
    S32 npc_asset_size;
    const xModelAssetInfo* model_asset;
    xVec3 last_pos;
    xVec3 last_orientation;
    bool canAttack;
    bool canDetect;
    bool canChase;
    bool hasNuke;
    bool ignoreAllDamage;
    bool inSpawnState;
    bool noMoreSpawning;
    xVec3 moveRadiusCenter;
    bool hasManualMoveRadiusCenter;
    xVec3 manualMoveRadiusCenter;
    F32 moveRadius2;
    F32 moveInnerRadius2;
    instance_flags flags;

public:
    zNPCInstance(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size);
    void Reset();
    void SetMovementRadius(F32 inRadius);
    void SetManualMovementRadiusCenter(xVec3* inCenter);
    void ExitingSpawnState();
    F32 get_update_dist2() const;
    F32 get_surrender_dist2() const;
    bool StoreSpawnInfo(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void RespawnFromStoredInfo();
    bool ShouldHaveData();

    virtual void create_data(void* mem) = 0;

    zStoredSpawn storedSpawn;

    void reset_last_frame()
    {
        xVec3Copy(&last_pos, &npc_asset->ent_asset.pos);
        xVec3Copy(&last_orientation, &npc_asset->ent_asset.ang);
    }

    zNPCBase* get_data() { return npc_data; }

    void SetSpawnState(bool inState) { inSpawnState = inState; }
    bool InSpawnState() { return inSpawnState; }

    instance_flags get_flags() const { return flags; }
    U32 get_type() const { return type; }

    const xVec3& get_last_pos() const { return last_pos; }

    bool ShouldIgnoreAllDamage() { return ignoreAllDamage; }

    xVec3* get_last_pos_ptr() { return &last_pos; }
};

}

#endif
