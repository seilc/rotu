#include "xCommon.h"
#include "zNPCScientist.h"

#include "xAnim.h"
#include "xHierarchyBound.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "zEvent.h"
#include "zExplosion.h"
#include "zHitParameters.h"
#include "zNPCCombat.h"
#include "zNPCCommonBehavior.h"
#include "zNPCMgr.h"

namespace zNPC {

static xHierarchyBoundInitData sNPCScientistCharacterBounds[] = {
    { 1, 1.4f, zHT_FRONT },
    { 3, 1.0f, zHT_FRONT },
    { 5, 0.5f, zHT_LEFT },
    { 9, 0.5f, zHT_RIGHT },
    { 15, 0.8f, zHT_LEFT },
    { 18, 0.8f, zHT_RIGHT },
    { -2, 0.0f, 0 },
};

static zNPCCombatInitData sScientistCombatInitData = { sNPCScientistCharacterBounds, 1.3f };

void zNPCScientistIdle::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "ID_L_Wait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "ID_L_Wait02", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "MO_L_Walk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "MO_L_Run01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCScientistIdle::SetRandomTimer()
{
    timer = xrand_RandomFloatRange(3.0f, 6.0f);
}

void zNPCScientistIdle::enterBehavior(const zNPCCommonBehavior*)
{
    if (xrand_RandomInt32() & 1) {
        setAnimState(xStrHash("ID_L_Wait01"), 0.3f, NULL);
    } else {
        setAnimState(xStrHash("ID_L_Wait02"), 0.3f, NULL);
    }

    owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    SetRandomTimer();
}

void zNPCScientistIdle::updateBehavior(F32 dt)
{
    timer -= dt;
    if (timer <= 0.0f) {
        SetRandomTimer();

        if (inAnimState(xStrHash("ID_L_Wait02"), 0.0f, NULL)) {
            setAnimState(xStrHash("ID_L_Wait01"), 0.3f, NULL);
        } else {
            setAnimState(xStrHash("ID_L_Wait02"), 0.3f, NULL);
        }

        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    }
}

void zNPCScientistInvestigate::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "IN_L_Investigate01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "IN_L_Investigate02", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "IN_L_Investigate03", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "IN_L_Poke01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCScientistInvestigate::SetObject(xBase* inObject)
{
    object = inObject;
}

void zNPCScientistInvestigate::SetRandomTimer()
{
    timer = xrand_RandomFloatRange(3.0f, 6.0f);
}

void zNPCScientistInvestigate::enterBehavior(const zNPCCommonBehavior*)
{
    switch (xrand_RandomInt32() % 3) {
    case 0:
        setAnimState(xStrHash("IN_L_Investigate01"), 0.3f, NULL);
        break;
    case 1:
        setAnimState(xStrHash("IN_L_Investigate02"), 0.3f, NULL);
        break;
    case 2:
    default:
        setAnimState(xStrHash("IN_L_Investigate03"), 0.3f, NULL);
        break;
    }

    owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    SetRandomTimer();
}

void zNPCScientistInvestigate::updateBehavior(F32 dt)
{
    xVec3 pos;
    owner->GetPosFromBase(object, &pos);
    turn_to_face_pos(&pos, dt, -1.0f);

    timer -= dt;
    if (timer <= 0.0f) {
        SetRandomTimer();

        if (inAnimState(xStrHash("IN_L_Investigate01"), 0.0f, NULL) ||
            inAnimState(xStrHash("IN_L_Investigate02"), 0.0f, NULL) ||
            inAnimState(xStrHash("IN_L_Investigate03"), 0.0f, NULL)) {
            setAnimState(xStrHash("IN_L_Poke01"), 0.3f, NULL);
        } else {
            switch (xrand_RandomInt32() % 3) {
            case 0:
                setAnimState(xStrHash("IN_L_Investigate01"), 0.3f, NULL);
                break;
            case 1:
                setAnimState(xStrHash("IN_L_Investigate02"), 0.3f, NULL);
                break;
            case 2:
            default:
                setAnimState(xStrHash("IN_L_Investigate03"), 0.3f, NULL);
                break;
            }
        }

        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    }
}

void zNPCScientistScared::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "ID_L_Scared01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCScientistScared::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState(xStrHash("ID_L_Scared01"), 0.3f, NULL);
    owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
}

void zNPCScientistPoint::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "PO_T_Turn01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PO_L_Point01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "PO_T_Turn01", "PO_L_Point01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
}

void zNPCScientistPoint::SetObject(xBase* inObject)
{
    object = inObject;
}

void zNPCScientistPoint::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState(xStrHash("PO_T_Turn01"), 0.3f, NULL);
    owner->SetRandomAnimSpeed(0.8f, 1.2f);
}

void zNPCScientistPoint::updateBehavior(F32 dt)
{
    xVec3 pos;
    owner->GetPosFromBase(object, &pos);
    turn_to_face_pos(&pos, dt, -1.0f);
}

void zNPCScientistComputer::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "ID_L_Comp01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "ID_L_Comp02", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "ID_L_Comp03", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "ID_L_Comp03", "ID_L_Comp01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.0f);
}

void zNPCScientistComputer::SetObject(xBase* inObject)
{
    object = inObject;
}

void zNPCScientistComputer::PickComputerAnimation()
{
    switch (xrand_RandomInt32() % 3) {
    case 0:
        setAnimState(xStrHash("ID_L_Comp01"), 0.3f, NULL);
        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
        break;
    case 1:
        setAnimState(xStrHash("ID_L_Comp02"), 0.3f, NULL);
        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
        break;
    case 2:
        setAnimState(xStrHash("ID_L_Comp03"), 0.3f, NULL);
        owner->SetRandomAnimSpeed(0.8f, 1.2f);
        break;
    }

    timer = xrand_RandomFloatRange(3.0f, 6.0f);
}

void zNPCScientistComputer::enterBehavior(const zNPCCommonBehavior*)
{
    PickComputerAnimation();
}

void zNPCScientistComputer::updateBehavior(F32 dt)
{
    xVec3 pos;
    owner->GetPosFromBase(object, &pos);
    turn_to_face_pos(&pos, dt, -1.0f);

    timer -= dt;
    if (timer <= 0.0f) {
        PickComputerAnimation();
    }
}

void zNPCScientistCheer::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "ID_L_Cheer01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCScientistCheer::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState(xStrHash("ID_L_Cheer01"), 0.3f, NULL);
    owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
}

void zNPCScientistCheer::updateBehavior(F32)
{
}

void zNPCScientistDeath::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "DE_S_Death01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCScientistDeath::setup()
{
    explosionType = zExplosion::find_type(xStrHash("Scientist Death Smoke"));
}

void zNPCScientistDeath::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState(xStrHash("DE_S_Death01"), 0.3f, NULL);
    owner->SetRandomAnimSpeed(1.0f, 1.3f);
    behaviorFlags |= zBEHAVIORFLAG_Uninterruptable;
}

void zNPCScientistDeath::updateBehavior(F32)
{
    if (inAnimState(xStrHash("DE_S_Death01"), 0.0f, NULL) && hasAnimEnded(NULL)) {
        xVec3 pos = owner->get_bone_world_position(3);
        zExplosion::emit(explosionType, pos);
        zEntEvent(owner, eEventKilled);
        Kill();
        behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
    }
}

zNPCScientist::zNPCScientist()
{
}

void zNPCScientist::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(idleState, zNPCScientistIdle);
    zNPC_ADD_BEHAVIOR(investigateState, zNPCScientistInvestigate);
    zNPC_ADD_BEHAVIOR(scaredState, zNPCScientistScared);
    zNPC_ADD_BEHAVIOR(pointState, zNPCScientistPoint);
    zNPC_ADD_BEHAVIOR(computerState, zNPCScientistComputer);
    zNPC_ADD_BEHAVIOR(deathState, zNPCScientistDeath);
    zNPC_ADD_BEHAVIOR(cheerState, zNPCScientistCheer);
    zNPCCommon::BuildStateMachine();
}

void zNPCScientist::SetDefaultAndEventStates()
{
    zNPCCommon::SetDefaultAndEventStates();
    manager.setDefaultBehavior(idleState);
    manager.setDeathBehavior(deathState);
    manager.setNoEnterBehavior(NULL, NULL);
    manager.setJumpBehavior(NULL);
    manager.setDamageBehavior(deathState);
    manager.setProjectileBehavior(deathState);
    manager.setCarryBehavior(NULL, NULL);
    manager.setFrozenBehavior(NULL, NULL);
    manager.setFrozenCarryBehavior(NULL, NULL);
    manager.setBlockBehavior(NULL);
    manager.setBlockHitBehavior(NULL);
    manager.setCoverBehavior(NULL);
    manager.setShieldBehavior(NULL);
}

void zNPCScientist::init(zNPCInstance* init_inst)
{
    zNPCCommon::init(init_inst);
    canJump = false;
    canDodge = false;
    canTakeDamage = true;
    manager.createTransientStack(4);
    BuildStateMachine();
    SetDefaultAndEventStates();
    SetCombat();
    SetVariantFlags();
}

void zNPCScientist::SetCombat()
{
    zNPCCombatInitData* combatData = GetCombatData();
    if (combatData) {
        S32 hitPoints = GetMaxHitPoints();
        F32 scale = 1.0f;
        GetParameter("Scale", &scale, 1.0f);
        char prefix[128] = "";
        zNPCCombatSetCombat(this, id, prefix, combatData, asset->modelInfoID, hitPoints, scale);
    }
}

zNPCCombatInitData* zNPCScientist::GetCombatData()
{
    return &sScientistCombatInitData;
}

void zNPCScientist::create_anim_table(xAnimTable* table)
{
    zNPCCommon::create_anim_table(table);
    zNPCScientistIdle::create_anim_table(table);
    zNPCScientistInvestigate::create_anim_table(table);
    zNPCScientistScared::create_anim_table(table);
    zNPCScientistComputer::create_anim_table(table);
    zNPCScientistPoint::create_anim_table(table);
    zNPCScientistDeath::create_anim_table(table);
    zNPCScientistCheer::create_anim_table(table);
}

bool zNPCScientist::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    switch (to_event) {
    case eEventNPCScientistWalk:
    {
        manager.ResetTransients(false);
        zTransientNodeData transientData;
        transientData.contextDataPtr[0] = (void*)xStrHash("MO_L_Walk01");
        transientData.contextDataPtr[1] = (void*)xStrHash("ID_L_Wait01");
        transientData.contextDataPtr[2] = to_param_widget;
        manager.PushTransient(moveToTransient, &transientData);
        return true;
    }

    case eEventNPCScientistCheer:
        manager.setBehavior(cheerState);
        return true;

    case eEventNPCScientistRun:
    {
        manager.ResetTransients(false);
        zTransientNodeData transientData;
        transientData.contextDataPtr[0] = (void*)xStrHash("MO_L_Run01");
        transientData.contextDataPtr[1] = (void*)xStrHash("ID_L_Wait01");
        transientData.contextDataPtr[2] = to_param_widget;
        manager.PushTransient(moveToTransient, &transientData);
        return true;
    }

    case eEventNPCScientistKill:
        manager.setBehavior(manager.getDeathBehavior());
        return true;

    case eEventNPCScientistInvestigate:
        investigateState->SetObject(to_param_widget);
        manager.setBehavior(investigateState);
        return true;

    case eEventNPCScientistComputer:
        computerState->SetObject(to_param_widget);
        manager.setBehavior(computerState);
        return true;

    case eEventNPCScientistPoint:
        pointState->SetObject(to_param_widget);
        manager.setBehavior(pointState);
        return true;

    case eEventNPCScientistScared:
        manager.setBehavior(scaredState);
        return true;

    case eEventNPCScientistIdle:
        manager.setBehavior(idleState);
        return true;

    case eEventNPCEnterIdleSpawn:
        inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
        activate();
        manager.setBehavior(idleState);
        ExitingSpawnState();
        return true;

    case eEventNPCEnterCustomAnimSpawn:
    {
        if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }

        activate();
        xEntShow(this);
        manager.setBehavior(idleState);

        zTransientNodeData transientData;
        transientData.contextDataPtr[0] = to_param_widget;
        transientData.contextDataS32[0] = 1;
        manager.PushTransient(playCustomTransient, &transientData);
        ForceAnimSystemUpdate();
        return true;
    }
    }

    return zNPCCommon::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zNPCScientist::SetVariantFlags()
{
}

void zNPCScientist::InitCombatAttacks()
{
    ResetHitReactionTable(NPC_TYPE_SCIENTIST, zHR_Damage, zHR_Smash);
}

void zNPCScientist::update_npc(F32 dt)
{
    if (zNPCMgr_isThisScientistInDanger(this)) {
        zEntEvent(this, eEventNPCScientistInDanger);
    }

    zNPCCommon::update_npc(dt);
}

}
