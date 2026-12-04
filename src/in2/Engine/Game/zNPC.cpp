#include "xCommon.h"
#include "zNPC.h"

#include "containers.h"
#include "xCam.h"
#include "xEntMotion.h"
#include "xHud.h"
#include "zMeshPosition.h"
#include "zNPCBaseIN2.h"
#include "zNPCCommon.h"
#include "zNPCLevelSpecific.h"
#include "zNPCNavigation.h"
#include "zNPCTypes.h"

#include <string.h>

namespace zNPC {

zNPCInstance::zNPCInstance(const xModelAssetInfo* model_asset, U32 type, zNPCAsset* npc_asset, S32 npc_asset_size)
    : type(type), npc_asset(npc_asset), npc_asset_size(npc_asset_size), model_asset(model_asset)
{
    flags.visibilityCull = true;

    canAttack = canDetect = canChase = true;

    hasNuke = false;

    ignoreAllDamage = false;

    noMoreSpawning = false;

    npc_data = NULL;
    xBaseInit(this, &npc_asset->ent_asset);
    reset_last_frame();
    storedSpawn.valid = FALSE;

    baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VALID | k_XBASE_IS_VISIBLE_IN_CUTSCENES | k_XBASE_RECEIVES_SHADOWS;

    if (npc_asset->ent_asset.baseFlags & k_XBASE_IS_ENABLED) {
        flags.activated = true;
        flags.living = true;
    } else {
        flags.activated = false;
        flags.living = false;
    }

    moveRadiusCenter = npc_asset->ent_asset.pos;

    F32 defaultMovementRadius = 0.0f;
    if (gNPCGameLevel == ezGAMELEVEL_A10x || gNPCGameLevel == ezGAMELEVEL_A30x)
        SetMovementRadius(1000.0f);
    else
        SetMovementRadius(40.0f);
    hasManualMoveRadiusCenter = false;

    if (linkCount < 1) {
        link = NULL;
    } else {
        char* ptr = (char*)this->npc_asset;
        ptr += this->npc_asset_size;
        S32 amt_linkdata = linkCount * sizeof(xLinkAsset);
        amt_linkdata = (amt_linkdata + 3) & ~3;
        link = (xLinkAsset*)(ptr - amt_linkdata);
    }
}

void zNPCInstance::Reset()
{
    canAttack = canDetect = canChase = true;
    hasNuke = false;
    ignoreAllDamage = false;
}

void zNPCInstance::SetMovementRadius(F32 inRadius)
{
    moveRadius2 = inRadius;
    moveRadius2 *= moveRadius2;
    moveInnerRadius2 = 0.5f * inRadius;
    moveInnerRadius2 *= moveInnerRadius2;
}

void zNPCInstance::SetManualMovementRadiusCenter(xVec3* inCenter)
{
    hasManualMoveRadiusCenter = true;
    manualMoveRadiusCenter = *inCenter;
    moveRadiusCenter = manualMoveRadiusCenter;
}

void zNPCInstance::ExitingSpawnState()
{
    if (npc_data) {
        if (hasManualMoveRadiusCenter)
            moveRadiusCenter = manualMoveRadiusCenter;
        else
            moveRadiusCenter = *xEntGetPos(npc_data);

        zNPCCommon* npc_common = (zNPCCommon*)npc_data;
        zMeshPosition localMeshPos = npc_common->navigation_behavior->GetMeshPosition();
        localMeshPos.UpdatePositionAutoY(moveRadiusCenter);
        xVec3Copy(&moveRadiusCenter, &localMeshPos.GetPoint());
    }
}

F32 zNPCInstance::get_update_dist2() const
{
    F32 updateDist = zNPCLevelSpecificGetUpdateDistance();
    return xsqr(updateDist);
}

F32 zNPCInstance::get_surrender_dist2() const
{
    F32 surrenderDist = zNPCLevelSpecificGetSurrenderDistance();
    return xsqr(surrenderDist);
}

bool zNPCInstance::StoreSpawnInfo(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    if (storedSpawn.valid) {
        // BUG: self-compares, and toParam[3] twice
        bool result = storedSpawn.from == from && storedSpawn.to == to && storedSpawn.toEvent == toEvent &&
                      storedSpawn.toParamWidget == storedSpawn.toParamWidget &&
                      storedSpawn.toParamWidgetID == storedSpawn.toParamWidgetID &&
                      storedSpawn.toParam[0] == toParam[0] && storedSpawn.toParam[1] == toParam[1] &&
                      storedSpawn.toParam[3] == toParam[3] && storedSpawn.toParam[3] == toParam[3];
        if (!result) {
            return false;
        }
    }

    if (npc_asset->ent_asset.baseFlags & k_XBASE_IS_ENABLED) {
        return false;
    }

    storedSpawn.valid = TRUE;
    storedSpawn.from = from;
    storedSpawn.to = to;
    storedSpawn.toEvent = toEvent;
    memcpy(storedSpawn.toParam, toParam, sizeof(storedSpawn.toParam));
    storedSpawn.toParamWidget = toParamWidget;
    storedSpawn.toParamWidgetID = toParamWidgetID;
    SetSpawnState(true);
    return true;
}

void zNPCInstance::RespawnFromStoredInfo()
{
    if (storedSpawn.valid) {
        npc_data->systemEvent(storedSpawn.from, storedSpawn.to, storedSpawn.toEvent, storedSpawn.toParam, storedSpawn.toParamWidget, storedSpawn.toParamWidgetID);
    }
}

static void sNPCInstanceSetMatchingEntityVisibilityCullFlag(zNPCBase* npc, U32 visibilityCullFlag)
{
    if (!(npc->flags & k_XENT_IS_VISIBILITY_CULLED) && visibilityCullFlag) {
        npc->VisibilityCullCleanup();
        xEntVisibilityCullOn(npc);
    }
    else if ((npc->flags & k_XENT_IS_VISIBILITY_CULLED) && !visibilityCullFlag) {
        xEntVisibilityCullOff(npc);
    }
}

bool zNPCInstance::ShouldHaveData()
{
    if (!get_data()) {
        return flags.living && !flags.visibilityCull;
    }

    switch (get_data()->get_type()) {
    default:
        sNPCInstanceSetMatchingEntityVisibilityCullFlag(get_data(), flags.visibilityCull);
        return flags.living && !flags.visibilityCull;

    case NPC_TYPE_HUMANOID:
    case NPC_TYPE_DRILLER:
    case NPC_TYPE_SHOOTER:
    case NPC_TYPE_BOMBER:
    case NPC_TYPE_ENFORCER:
        zNPCCommon* npc = (zNPCCommon*)get_data();
        F32 distToArea2 = npc->frame->mat.pos.Distance2(moveRadiusCenter);
        if (distToArea2 > moveRadius2) {
            if (npc->flags & k_XENT_IS_VISIBILITY_CULLED) {
                xEntVisibilityCullOff(npc);
            }
            return flags.living;
        }
        sNPCInstanceSetMatchingEntityVisibilityCullFlag(get_data(), flags.visibilityCull);
        return flags.living && !flags.visibilityCull;
    }
}

} // namespace zNPC
