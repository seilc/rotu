#include "xCommon.h"
#include "zNPCDriller.h"

#include "xAnim.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xMovePoint.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xString.h"
#include "zBomb.h"
#include "zCineFXShared.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMeshPosition.h"
#include "zMrIncrediblePlayer.h"
#include "zNPCCombat.h"
#include "zNPCCoverPoint.h"
#include "zNPCDrillMovementDust.h"
#include "zNPCLevelSpecific.h"
#include "zNPCMgr.h"
#include "zNPCNavigation.h"
#include "zPlayer.h"
#include "zShrapnelAsset.h"
#include "zSparkEmitter.h"
#include "zSparkEmitterAsset.h"

#include <string.h>

namespace zNPC {

static zFX::zNPCDrillMovementDust::config sNPCDrillerDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCDrillerTunnelDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCDrillerTunnelPlumeDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCDrillerMovementDirtConfig;
static zFX::zNPCDrillMovementDust::config sNPCDrillerHitGroundDirtConfig;
static zSparkEmitterAsset sNPCDrillerArmSparks;

static xHierarchyBoundInitData sNPCDrillerCharacterBounds[] = {
    { 8, 0.5f, zHT_LEFT },
    { 13, 0.5f, zHT_RIGHT },
    { 4, 0.5f, zHT_FRONT },
    { 20, 0.5f, zHT_LEFT },
    { 23, 0.5f, zHT_RIGHT },
    { -2, 0.0f, 0 }
};

static zCombatAttack sDrillerCombatAttackBasic[4];
static zCombatAttack sDrillerCombatAttackElite[4];

static zNPCCombatInitData sDrillerCombatInitDataBasic = {
    sNPCDrillerCharacterBounds, 1.3f, sDrillerCombatAttackBasic, ARRAY_LENGTH(sDrillerCombatAttackBasic)
};
static zNPCCombatInitData sDrillerCombatInitDataElite = {
    sNPCDrillerCharacterBounds, 1.3f, sDrillerCombatAttackElite, ARRAY_LENGTH(sDrillerCombatAttackElite)
};

zNPCDrillerMgr gzNPCDrillerMgr;

void zNPCDrillerDrillUp::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "DR_L_Up", AnimState_EndStop, 0x4000018, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCDrillerDrillUp::enterBehavior(const zNPCCommonBehavior*)
{
    xEnt* target = owner->perception.GetPriorityTarget();
    if (target) {
        owner->SetAttackingPlayerEnt(target, 2.0f);
    }

    setAnimState(xStrHash("DR_L_Up"), 0.0f, NULL);
    owner->SetRandomAnimSpeed(0.85f, 1.0f);
    firstUpdate = TRUE;
    owner->StartRumble(owner->GetGenericRumbleType(), NULL);
}

F32 zNPCDrillerDrillUp::GetAIHelperHintSafeDistance()
{
    if (owner->GetVariant() == 1) {
        return 5.0f;
    }
    return 0.0f;
}

void zNPCDrillerDrillUp::updateBehavior(F32 dt)
{
    zNPCDriller* npc = (zNPCDriller*)owner;
    if (firstUpdate) {
        npc->ResetDrillDirt(1);
        npc->EmitTunnelDecal();
        firstUpdate = FALSE;
    }

    if (!xEntIsVisible(owner)) {
        xEntShow(owner);
    }

    if (owner->model->Anim->Single->Time < 0.5f && (xEntGetAnimFlags(owner) & 0x10)) {
        xVec3* targetPos = npc->perception.GetPriorityTargetPos();
        if (targetPos) {
            xVec3 dir;
            dir.Sub(*targetPos, owner->frame->mat.pos);
            turn_to_face(&dir, dt);
        }
    }

    F32 time = owner->model->Anim->Single->Time;
    if (time < 0.6f || (time > 1.65f && time < 1.95f)) {
        npc->EmitDrillDirt(1, dt);
    }
}

void zNPCDrillerDrillUp::exitBehavior()
{
    owner->ExitingSpawnState();
    if (hasAnimEnded(NULL)) {
        owner->StartRumble((ezNPCRumbleType)(owner->GetGenericRumbleType() - 1), NULL);
    }
}

bool zNPCDrillerDrillUp::DamageTransitionAllowable()
{
    F32 minTime = owner->GetVariant() == 1 ? 0.6f : 0.4f;
    if (owner->get_instance()->InSpawnState()) {
        return false;
    }
    return owner->model->Anim->Single->Time >= minTime;
}

void zNPCDrillerDrillUp::setup()
{
    move::setup();
}

bool zNPCDriller_DrillUpToShuffleAndTauntTest(xEnt* owner, behavior* current, behavior*)
{
    if ((xEntGetAnimFlags(owner) & 0x8) && current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

void zNPCDrillerDrillDown::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "DR_L_DownCycle", AnimState_EndLoop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "DR_L_Down", AnimState_EndStop, 0x4000004, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

F32 zNPCDrillerDrillDown::GetAIHelperHintSafeDistance()
{
    if (owner->GetVariant() == 1) {
        return 5.0f;
    }
    return 0.0f;
}

void zNPCDrillerDrillDown::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState(xStrHash("DR_L_DownCycle"), 0.3f, NULL);
    ((zNPCDriller*)owner)->ResetDrillDirt(0);
    drillTime = getAnimDuration() * xrand_RandomFloatRange(1.0f, 2.0f);
    owner->StartRumble(owner->GetGenericRumbleType(), NULL);
}

void zNPCDrillerDrillDown::updateBehavior(F32 dt)
{
    zNPCDriller* npc = (zNPCDriller*)owner;
    if (drillTime > 0.0f) {
        drillTime -= dt;
        npc->EmitDrillDirt(0, dt);
        if (drillTime <= 0.0f) {
            setAnimState(xStrHash("DR_L_Down"), 0.0f, NULL);
            npc->SetRandomAnimSpeed(1.0f, 1.4f);
            npc->EmitTunnelDecal();
        }
    }
}

void zNPCDrillerDrillDown::setup()
{
    move::setup();
}

bool zNPCDriller_DrillDownToTunnelTest(xEnt* owner, behavior* current, behavior*)
{
    if ((xEntGetAnimFlags(owner) & 0x4) && current->hasAnimEnded(NULL)) {
        ((zNPCDriller*)owner)->ResetDrillDirt(0);
        ((zNPCDriller*)owner)->EmitDrillDirt(4, globals.update_dt);
        return true;
    }
    return false;
}

void zNPCDrillerDrillDownAndWait::create_anim_table(xAnimTable*)
{
}

void zNPCDrillerDrillDownAndWait::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("DR_L_Down"), 0.0f, NULL)) {
        setAnimState(xStrHash("DR_L_Down"), 0.3f, NULL);
        zNPCDriller* npc = (zNPCDriller*)owner;
        npc->SetRandomAnimSpeed(1.5f, 2.0f);
        npc->ResetDrillDirt(0);
    }
    owner->set_shadow_strength(0.0f);
}

void zNPCDrillerDrillDownAndWait::updateBehavior(F32 dt)
{
    zNPCDriller* npc = (zNPCDriller*)owner;
    if (!hasAnimEnded(NULL)) {
        npc->EmitDrillDirt(0, dt);
    }
}

void zNPCDrillerDrillDownAndWait::exitBehavior()
{
    owner->set_shadow_strength(1.0f);
}

void zNPCDrillerTunnel::create_anim_table(xAnimTable*)
{
}

void zNPCDrillerTunnel::enterBehavior(const zNPCCommonBehavior*)
{
    if (owner->perception.IsPriorityTargetAPlayer()) {
        angle = 0.7f * xurand();
    } else {
        angle = 2.0f * xurand();
    }
    distance = 6.0f * xurand();
    distance += 4.0f;
    minTime = 1.5f;
    maxTime = 3.0f;
    owner->set_shadow_strength(0.0f);
    xEntHide(owner);
}

void zNPCDrillerTunnel::updateBehavior(F32 dt)
{
    xVec2 dir;
    dir.x = globals.cam->mat.at.x;
    dir.y = globals.cam->mat.at.z;
    dir.normalize();
    dir.rotate(angle);

    destination = *xEntGetPos(owner);

    xEnt* target = owner->perception.GetPriorityTarget();
    if (target) {
        if (xEntGetPos(owner)->Distance2(*xEntGetPos(target)) >= xsqr(10.0f)) {
            xVec3 pos = *xEntGetPos(target);
            zMeshPosition meshPos = owner->navigation_behavior->GetMeshPosition();
            meshPos.UpdatePositionAutoY(pos);
            xVec3Copy(&pos, &meshPos.GetPoint());
            *xEntGetPos(owner) = pos;
        }

        destination = *xEntGetPos(target);
        destination.x += dir.x * distance;
        destination.z += dir.y * distance;
    }

    move_to(destination, dt, false, true, true, xsqr(0.4f));
    minTime -= dt;
    maxTime -= dt;
}

void zNPCDrillerTunnel::exitBehavior()
{
    owner->set_shadow_strength(1.0f);
    xEntShow(owner);
}

bool zNPCDriller_TunnelToDrillUpTest(xEnt*, behavior* current, behavior*)
{
    zNPCDrillerTunnel* tunnel = (zNPCDrillerTunnel*)current;
    if (tunnel->maxTime <= 0.0f) {
        return true;
    }
    if (tunnel->minTime > 0.0f) {
        return false;
    }
    if (tunnel->have_arrived()) {
        return true;
    }
    if (tunnel->is_stuck()) {
        return true;
    }
    return false;
}

bool zNPCDriller_ShuffleAndTauntToDrillDownTest(xEnt* owner, behavior*, behavior*)
{
    if (!((zNPCDriller*)owner)->CanDrill()) {
        return false;
    }
    if (gzNPCDrillerMgr.TimeToDrill()) {
        gzNPCDrillerMgr.RestartTunnelTimer(false);
        return true;
    }
    return false;
}

void zNPCDrillerMeleeAttack::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "RA_T_Over", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "RA_L_Swing", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCDrillerMeleeAttack::enterBehavior(const zNPCCommonBehavior*)
{
    xEnt* target = owner->perception.GetPriorityTarget();
    if (target) {
        owner->SetAttackingPlayerEnt(target, 2.0f);
    }

    if (owner->GetVariant() == 0) {
        setAnimState(xStrHash("RA_L_Swing"), 0.3f, NULL);
    } else if (owner->GetVariant() == 1) {
        setAnimState(xStrHash("RA_T_Over"), 0.3f, NULL);
    }

    widget.enter((zNPCMelee*)owner);
}

void zNPCDrillerMeleeAttack::exitBehavior()
{
    zNPCMeleeMeleeAttack::exitBehavior();
}

void zNPCDrillerMeleeAttack::updateBehavior(F32 dt)
{
    xVec3* targetPos = owner->perception.GetPriorityTargetPos();
    if (targetPos) {
        xVec3 dir;
        dir.Sub(*targetPos, *xEntGetPos(owner));
        turn_to_face(&dir, dt);
    }

    widget.update((zNPCMelee*)owner, dt);

    if (owner->GetVariant() == 0 && owner->lastAnimTime < 0.6f && owner->model->Anim->Single->Time >= 0.6f) {
        owner->StartRumble(owner->GetGenericRumbleType(), NULL);
    }
}

void zNPCDrillerCover::create_anim_table(xAnimTable*)
{
}

void zNPCDrillerCover::setup()
{
    zNPCMeleeCover::setup();
}

void zNPCDrillerCover::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("DR_L_Down"), 0.0f, NULL)) {
        setAnimState(xStrHash("DR_L_Down"), 0.3f, NULL);
        zNPCDriller* npc = (zNPCDriller*)owner;
        npc->SetRandomAnimSpeed(1.5f, 2.0f);
        npc->ResetDrillDirt(0);
    }
}

void zNPCDrillerCover::exitBehavior()
{
}

void zNPCDrillerCover::updateBehavior(F32 dt)
{
    if (!hasAnimEnded(NULL)) {
        ((zNPCDriller*)owner)->EmitDrillDirt(0, dt);
    }
}

void zNPCDrillerCoverTunnel::create_anim_table(xAnimTable*)
{
}

void zNPCDrillerCoverTunnel::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    atCover = false;
    coverPoint = ((zNPCMeleeCover*)prev_behavior)->GetCoverPoint();
    xVec3Copy(&coverPos, coverPoint->GetCoverLocation());
    owner->set_shadow_strength(0.0f);
}

void zNPCDrillerCoverTunnel::exitBehavior()
{
    owner->set_shadow_strength(1.0f);
    zEntEvent(owner, eEventNPCBrokeCover);
}

void zNPCDrillerCoverTunnel::updateBehavior(F32 dt)
{
    if (!atCover) {
        move_to(coverPos, dt, false, true, true, xsqr(0.4f));
        if (have_arrived()) {
            atCover = true;
        }
    }
}

void zNPCDriller::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(meleeAttackState, zNPCDrillerMeleeAttack);
    zNPC_ADD_BEHAVIOR(drillUpState, zNPCDrillerDrillUp);
    zNPC_ADD_BEHAVIOR(drillDownState, zNPCDrillerDrillDown);
    zNPC_ADD_BEHAVIOR(tunnelState, zNPCDrillerTunnel);
    zNPC_ADD_BEHAVIOR(coverState, zNPCDrillerCover);
    zNPC_ADD_BEHAVIOR(coverTunnelState, zNPCDrillerCoverTunnel);
    zNPC_ADD_BEHAVIOR(drillDownAndWaitState, zNPCDrillerDrillDownAndWait);

    zNPCMelee::BuildStateMachine();

    idleState->replaceTest(noticeState, zNPCMeleeIdleToNoticeTest, chooseAttackState, zNPCMeleeIdleToNoticeTest,
                           "zNPCMeleeIdleToNoticeTest");
    shuffleAndTauntState->addTest(drillDownState, zNPCDriller_ShuffleAndTauntToDrillDownTest,
                                  "zNPCDriller_ShuffleAndTauntToDrillDownTest", 0.0f);

    drillUpState->setFlags(zBEHAVIORFLAG_Attack | zBEHAVIORFLAG_NukeImmune);
    drillUpState->addTest(shuffleAndTauntState, zNPCDriller_DrillUpToShuffleAndTauntTest,
                          "zNPCDriller_DrillUpToShuffleAndTauntTest", 0.0f);

    drillDownState->addTest(tunnelState, zNPCDriller_DrillDownToTunnelTest, "zNPCDriller_DrillDownToTunnelTest", 0.0f);

    tunnelState->setFlags(zBEHAVIORFLAG_NukeImmune);
    tunnelState->addTest(drillUpState, zNPCDriller_TunnelToDrillUpTest, "zNPCDriller_TunnelToDrillUpTest", 0.0f);

    coverState->replaceTest(chooseAttackState, zNPCMeleeCoverToChooseAttackTest, coverTunnelState,
                            zNPCDriller_DrillDownToTunnelTest, "zNPCDriller_DrillDownToTunnelTest");

    coverTunnelState->setFlags(zBEHAVIORFLAG_NukeImmune);
    coverTunnelState->addTest(drillUpState, zNPCMeleeCoverToChooseAttackTest, "zNPCMeleeCoverToChooseAttackTest", 0.0f);
}

void zNPCDriller::SetDefaultAndEventStates()
{
    zNPCMelee::SetDefaultAndEventStates();
}

zNPCDriller::zNPCDriller()
{
    drillUpState = NULL;
    drillDownState = NULL;
    tunnelState = NULL;
    canDrill = true;
}

void zNPCDriller::SetVariantFlags()
{
    U32 variant = GetVariant();
    if (variant == 0) {
        canBlock = false;
        canDodge = false;
        canJump = true;
    } else if (variant == 1) {
        canBlock = true;
        canDodge = true;
        canJump = true;
    }
}

bool zNPCDriller::ShouldDisplayDamageVisual()
{
    if (zNPCMelee::ShouldDisplayDamageVisual()) {
        behavior* cur = manager.getCurrentBehavior();
        if (cur == tunnelState || cur == coverTunnelState || cur == drillDownAndWaitState || cur == drillDownState) {
            return false;
        }
        return true;
    }
    return false;
}

void zNPCDriller::UpdateBlurs(F32 dt)
{
    zNPCBlurFXUpdate(this, gDrillerDrillBitBlurDriver, dt);
}

void zNPCDriller::init(zNPCInstance* init_inst)
{
    zNPCMelee::init(init_inst);

    blurInstance = zNPCBlurFXAddInstance(3, xStrHash("fx_driller_mvmt.dff"), 19, 0.0f, -0.2f, 0.0f);

    zNPCSpinBoneSetup(&bodySpinBone, 3.0f, 15.0f, 5.0f, 10.0f, 20.0f, 30.0f, 5.0f, 10.0f);
    zNPCSpinBoneSetup(&drillSpinBone, 3.0f, 15.0f, 5.0f, 10.0f, 20.0f, 30.0f, 5.0f, 10.0f);

    sNPCDrillerDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCDrillerDirtConfig.emit_rate = 50.0f;
    sNPCDrillerDirtConfig.fade_start = 0.4f;
    sNPCDrillerDirtConfig.glow = 0.6f;
    sNPCDrillerDirtConfig.max_life = 0.4f;
    sNPCDrillerDirtConfig.min_life = 0.4f;
    sNPCDrillerDirtConfig.max_size = 1.0f;
    sNPCDrillerDirtConfig.min_size = 0.5f;
    sNPCDrillerDirtConfig.size_delta = 6.0f;
    sNPCDrillerDirtConfig.slow = 20.0f;
    sNPCDrillerDirtConfig.velocity_min = 0.0f;
    sNPCDrillerDirtConfig.velocity_max = 1.0f;
    sNPCDrillerDirtConfig.gravity = 15.0f;
    sNPCDrillerDirtConfig.start_velocity.assign(0.0f, 0.0f, 0.0f);

    sNPCDrillerTunnelDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCDrillerTunnelDirtConfig.emit_rate = 100.0f;
    sNPCDrillerTunnelDirtConfig.fade_start = 0.2f;
    sNPCDrillerTunnelDirtConfig.glow = 0.5f;
    sNPCDrillerTunnelDirtConfig.max_life = 0.4f;
    sNPCDrillerTunnelDirtConfig.min_life = 0.4f;
    sNPCDrillerTunnelDirtConfig.max_size = 0.5f;
    sNPCDrillerTunnelDirtConfig.min_size = 0.25f;
    sNPCDrillerTunnelDirtConfig.size_delta = 10.5f;
    sNPCDrillerTunnelDirtConfig.slow = 20.0f;
    sNPCDrillerTunnelDirtConfig.velocity_min = 0.0f;
    sNPCDrillerTunnelDirtConfig.velocity_max = 2.0f;
    sNPCDrillerTunnelDirtConfig.start_velocity.assign(0.0f, 1.0f, 0.0f);

    sNPCDrillerTunnelPlumeDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCDrillerTunnelPlumeDirtConfig.emit_rate = 20.0f;
    sNPCDrillerTunnelPlumeDirtConfig.fade_start = 0.2f;
    sNPCDrillerTunnelPlumeDirtConfig.glow = 0.6f;
    sNPCDrillerTunnelPlumeDirtConfig.max_life = 0.8f;
    sNPCDrillerTunnelPlumeDirtConfig.min_life = 0.4f;
    sNPCDrillerTunnelPlumeDirtConfig.max_size = 0.4f;
    sNPCDrillerTunnelPlumeDirtConfig.min_size = 0.2f;
    sNPCDrillerTunnelPlumeDirtConfig.size_delta = 4.0f;
    sNPCDrillerTunnelPlumeDirtConfig.slow = 20.0f;
    sNPCDrillerTunnelPlumeDirtConfig.velocity_min = 0.0f;
    sNPCDrillerTunnelPlumeDirtConfig.velocity_max = 15.0f;
    sNPCDrillerTunnelPlumeDirtConfig.velocity_dir_scale.assign(0.2f, 1.0f, 0.2f);
    sNPCDrillerTunnelPlumeDirtConfig.start_velocity.assign(0.0f, 2.0f, 0.0f);

    sNPCDrillerMovementDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCDrillerMovementDirtConfig.emit_rate = 50.0f;
    sNPCDrillerMovementDirtConfig.fade_start = 0.4f;
    sNPCDrillerMovementDirtConfig.glow = 0.5f;
    sNPCDrillerMovementDirtConfig.max_life = 0.4f;
    sNPCDrillerMovementDirtConfig.min_life = 0.4f;
    sNPCDrillerMovementDirtConfig.max_size = 1.0f;
    sNPCDrillerMovementDirtConfig.min_size = 0.5f;
    sNPCDrillerMovementDirtConfig.size_delta = 2.5f;
    sNPCDrillerMovementDirtConfig.slow = 20.0f;
    sNPCDrillerMovementDirtConfig.velocity_min = 2.0f;
    sNPCDrillerMovementDirtConfig.velocity_max = 3.0f;
    sNPCDrillerMovementDirtConfig.gravity = 15.0f;
    sNPCDrillerMovementDirtConfig.start_velocity.assign(0.0f, 1.0f, 0.0f);

    sNPCDrillerHitGroundDirtConfig = zFX::zNPCDrillMovementDust::default_config;
    sNPCDrillerHitGroundDirtConfig.emit_rate = 50.0f;
    sNPCDrillerHitGroundDirtConfig.fade_start = 0.4f;
    sNPCDrillerHitGroundDirtConfig.glow = 0.5f;
    sNPCDrillerHitGroundDirtConfig.max_life = 0.4f;
    sNPCDrillerHitGroundDirtConfig.min_life = 0.4f;
    sNPCDrillerHitGroundDirtConfig.max_size = 1.0f;
    sNPCDrillerHitGroundDirtConfig.min_size = 0.5f;
    sNPCDrillerHitGroundDirtConfig.size_delta = 2.5f;
    sNPCDrillerHitGroundDirtConfig.slow = 20.0f;
    sNPCDrillerHitGroundDirtConfig.velocity_min = 1.0f;
    sNPCDrillerHitGroundDirtConfig.velocity_max = 1.0f;
    sNPCDrillerHitGroundDirtConfig.gravity = 15.0f;
    sNPCDrillerHitGroundDirtConfig.start_velocity.assign(0.0f, 2.0f, 0.0f);

    sNPCDrillerArmSparks.SetDefaults();
    sNPCDrillerArmSparks.num_sparks = 5;
    sNPCDrillerArmSparks.period = 0.3f;

    const char* downName, *upName;
    GetParameter("DownShrapnel", &downName, "");
    GetParameter("UpShrapnel", &upName, "");
    if (strcmp(upName, "") != 0) {
        upShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(upName));
    } else {
        upShrapnel = NULL;
    }
    if (strcmp(downName, "") != 0) {
        downShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(downName));
    } else {
        downShrapnel = NULL;
    }

    static const xDecal::curve_node decalCurve[] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
        { 0.04f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
        { 0.64f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
        { 0.88f, { 1.0f, 1.0f, 1.0f, 0.27f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f, 0.7f } }
    };

    memset(&tunnelDecalContext, 0, sizeof(tunnelDecalContext));
    tunnelDecalResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));

    tunnelDecalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    tunnelDecalContext.blend_mode = xDecal::BLEND_MODE_AVERAGE;
    tunnelDecalContext.uv[0].assign(0.0f, 0.0f);
    tunnelDecalContext.uv[1].assign(1.0f, 1.0f);

    const char* decalName;
    GetParameter("TunnelDecal", &decalName, "");
    if (strcmp(decalName, "") != 0) {
        tunnelDecalContext.texture = (RwTexture*)xSTFindAsset(xStrHash(decalName));
    } else {
        tunnelDecalContext.texture = NULL;
    }
    tunnelDecalContext.curve = &tunnelDecalResponseCurve;
    tunnelDecalContext.life = 5.0f;
    tunnelDecalContext.max_dist = 3.0f;
    tunnelDecalContext.size.assign(2.0f, 2.0f);

    lastPos = frame->mat.pos;
    debrisEmitRemaining = 0.0f;
}

void zNPCDriller::reset()
{
    zNPCMelee::reset();
    lastPos = frame->mat.pos;
    debrisEmitRemaining = 0.0f;
}

void zNPCDriller::ResetDrillDirt(U32 type)
{
    dirtEmitRemaining = 0.0f;
    fragTimer = 0.0f;
    if (type == 1 && upShrapnel) {
        EmitDrillFrag(1);
    }
}

void zNPCDriller::EmitDrillDirt(U32 type, F32 dt)
{
    zFX::zNPCDrillMovementDust::config* cfg = &sNPCDrillerDirtConfig;
    xVec3 up = *xEntGetUpDirection(this);
    F32 emitRate;

    switch (type) {
    case 0:
        if (downShrapnel && fragTimer <= 0.0f) {
            EmitDrillFrag(0);
            fragTimer = 5.0f;
        } else {
            fragTimer -= dt;
        }
        break;
    case 2:
        cfg = &sNPCDrillerTunnelDirtConfig;
        break;
    case 3:
        cfg = &sNPCDrillerMovementDirtConfig;
        zFX::zNPCDrillMovementDust::EmitDebris(this, lastPos, frame->mat.pos, debrisEmitRemaining, false);
        break;
    case 4:
    {
        cfg = &sNPCDrillerTunnelPlumeDirtConfig;
        F32 rate = cfg->emit_rate;
        emitRate = rate;
        cfg->emit_rate = rate / dt;
        break;
    }
    }

    zFX::zNPCDrillMovementDust::emit(*xEntGetPos(this), up, dirtEmitRemaining, g_O3, dt, cfg, -1);

    if (type == 4) {
        sNPCDrillerTunnelPlumeDirtConfig.emit_rate = emitRate;
    }
}

void zNPCDriller::EmitDrillFrag(U32 type)
{
    switch (type) {
    case 0:
    {
        xVec3 offset = xVec3::m_Null;
        downShrapnel->initCB(downShrapnel, model, NULL, &offset, NULL);
        break;
    }
    case 1:
    {
        xVec3 offset = xVec3::m_Null;
        upShrapnel->initCB(upShrapnel, model, NULL, &offset, NULL);
        break;
    }
    }
}

void zNPCDriller::EmitTunnelDecal()
{
    if (tunnelDecalContext.texture) {
        xMat4x3 mat;
        xVec3Copy(&mat.pos, &frame->mat.pos);
        mat.pos.AddScale(frame->mat.up, 0.5f * tunnelDecalContext.max_dist);
        mat.up = frame->mat.at;
        mat.right = frame->mat.right;
        mat.at.assign(0.0f, -1.0f, 0.0f);
        xDecal::emit(tunnelDecalContext, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    }
}

static void ForkAttacks(zCombatAttack* attacks, S32 index, U32 state, S16 damage, F32 attackStart, F32 attackEnd,
                        U16 source)
{
    attacks[index].state = state;
    attacks[index].attackStart = attackStart;
    attacks[index].attackEnd = attackEnd;
    attacks[index].attackRadius = 0.85f;
    attacks[index].damage = damage;
    attacks[index].source = source;
    attacks[index].velocityAway = 8.0f;
    attacks[index].hitBones[0].bone = 12;
    attacks[index].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
    attacks[index].hitBones[1].bone = 17;
    attacks[index].hitBones[1].boneOffset.assign(0.0f, 0.0f, 0.0f);
}

zNPCCombatInitData* zNPCDriller::GetCombatData()
{
    U32 variant = GetVariant();
    if (variant == 0) {
        return &sDrillerCombatInitDataBasic;
    } else if (variant == 1) {
        return &sDrillerCombatInitDataElite;
    }
    return &sDrillerCombatInitDataBasic;
}

void zNPCDriller::NPCFXUpdate(F32 dt)
{
    zNPCCommon::NPCFXUpdate(dt);

    behavior* cur = manager.getCurrentBehavior();
    if (cur->inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL) || cur->inAnimState(xStrHash("SA_L_ShuffleB"), 0.0f, NULL) ||
        cur->inAnimState(xStrHash("SA_L_Walk01"), 0.0f, NULL) || cur->inAnimState(xStrHash("RA_T_Over"), 0.0f, NULL)) {
        EmitDrillDirt(3, dt);
    }

    if (cur->inAnimState(xStrHash("SA_L_Taunt2"), 0.0f, NULL)) {
        if (model->Anim->Single->Time < 0.4f &&
            model->Anim->Single->Time + dt * model->Anim->Single->CurrentSpeed > 0.2f) {
            xMat4x3 boneMat;
            xMat4x3Mul(&boneMat, (xMat4x3*)&model->Mat[13], (xMat4x3*)model->Mat);
            xVec3 dir;
            dir.Add(*xEntGetUpDirection(this), *xEntGetFacingDirection(this));
            dir.normalize();
            if (model->Anim->Single->Time < 0.2f &&
                model->Anim->Single->Time + dt * model->Anim->Single->CurrentSpeed > 0.2f &&
                !zNPCLevelSpecificIsIceLevel()) {
                zSparkEmitter::EmitSparks(sNPCDrillerArmSparks, boneMat.pos, dir, dt, -1, -1,
                                          ISND_INVALID_SND_GROUP_HANDLE);
            }
            zFX::zNPCDrillMovementDust::emit(boneMat.pos, *xEntGetUpDirection(this), dirtEmitRemaining, g_O3, dt,
                                             &sNPCDrillerHitGroundDirtConfig, -1);
            StartRumble(ezNPCRT_Tiny, &boneMat.pos);
        }

        if (model->Anim->Single->Time < 0.75f &&
            model->Anim->Single->Time + dt * model->Anim->Single->CurrentSpeed > 0.55f) {
            xMat4x3 boneMat;
            xMat4x3Mul(&boneMat, (xMat4x3*)&model->Mat[18], (xMat4x3*)model->Mat);
            xVec3 dir;
            dir.Add(*xEntGetUpDirection(this), *xEntGetFacingDirection(this));
            dir.normalize();
            if (model->Anim->Single->Time < 0.55f &&
                model->Anim->Single->Time + dt * model->Anim->Single->CurrentSpeed > 0.55f &&
                !zNPCLevelSpecificIsIceLevel()) {
                zSparkEmitter::EmitSparks(sNPCDrillerArmSparks, boneMat.pos, dir, dt, -1, -1,
                                          ISND_INVALID_SND_GROUP_HANDLE);
            }
            zFX::zNPCDrillMovementDust::emit(boneMat.pos, *xEntGetUpDirection(this), dirtEmitRemaining, g_O3, dt,
                                             &sNPCDrillerHitGroundDirtConfig, -1);
            StartRumble(ezNPCRT_Tiny, &boneMat.pos);
        }
    }

    if (!(cur->getFlags() & zBEHAVIORFLAG_NukeImmune) && cur != manager.getFrozenBehavior() &&
        cur != manager.getFrozenThrowBehavior() && cur != manager.getFrozenCarryBehavior() &&
        cur != manager.getCarryBehavior() && cur != manager.getThrowBehavior() &&
        cur != manager.getDamageBehavior() && cur != manager.getProjectileBehavior()) {
        xVec3 offset;
        offset.y = 0.5f;
        offset.z = 0.0f;
        offset.x = 0.0f;
        xVec3 pos = get_bone_world_position_offset(6, offset);
        zPlayer* mri = CURPLAYERS.GetMrI();
        if (((zMrIncrediblePlayer*)mri)->SuperSlamming() && manager.getCurrentBehavior() != manager.getShieldBehavior()) {
            sphere_damage_against_player(this, mri, pos, 1.0f, 20, 0.0f, 0.0f, zHS_ENEMY_FLYBACK, zHT_GENERAL);
        }
    }

    lastPos = frame->mat.pos;
}

void zNPCDriller::render_npc()
{
    zNPCCommon::render_npc();
}

void zNPCDriller::InitCombatAttacks()
{
    ForkAttacks(sDrillerCombatAttackBasic, 0, xStrHash("RA_L_Swing"), 10, 0.6f, 0.9f, zHS_ENEMY_DAMAGE);
    ForkAttacks(sDrillerCombatAttackBasic, 1, xStrHash("DR_L_Up"), 10, 10.0f, 10.0f, zHS_ENEMY_DAMAGE);
    ForkAttacks(sDrillerCombatAttackBasic, 2, xStrHash("DR_L_Down"), 10, 0.0f, 10.0f, zHS_ENEMY_FLYBACK);
    ForkAttacks(sDrillerCombatAttackBasic, 3, xStrHash("DR_L_DownCycle"), 10, 0.0f, 10.0f, zHS_ENEMY_FLYBACK);
    ForkAttacks(sDrillerCombatAttackElite, 0, xStrHash("RA_T_Over"), 10, 0.1f, 2.0f, zHS_ENEMY_FLYBACK);
    ForkAttacks(sDrillerCombatAttackElite, 1, xStrHash("DR_L_Up"), 10, 1.65f, 1.9f, zHS_ENEMY_DAMAGE);
    ForkAttacks(sDrillerCombatAttackElite, 2, xStrHash("DR_L_Down"), 10, 0.0f, 10.0f, zHS_ENEMY_FLYBACK);
    ForkAttacks(sDrillerCombatAttackElite, 3, xStrHash("DR_L_DownCycle"), 10, 0.0f, 10.0f, zHS_ENEMY_FLYBACK);

    ResetHitReactionTable(NPC_TYPE_DRILLER, zHR_FlyBack, zHR_Smash);
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL1] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL2] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL3] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_INCREDISLAM_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_INCREDISLAM_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_INCREDISLAM_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL1] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL3] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_LEDGE_UP] = zHR_Damage;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_NUKE_MRI] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_NUKE_FRO] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Normal][zHS_THROW] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_LEDGE_UP] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL1] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL2] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL3] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_NUKE_MRI] = zHR_Smash;
    hitReactionTable[NPC_TYPE_DRILLER][zHRS_Frozen][zHS_NUKE_FRO] = zHR_Smash;
}

static const U32 sDrillerSparkBones[NUM_MELEE_SPARK_BONES] = { 12, 11, 10, 9, 8, 6, 13, 14, 15, 16, 17 };

const U32* zNPCDriller::SparksGetBones()
{
    return sDrillerSparkBones;
}

void zNPCDriller::create_anim_table(xAnimTable* table)
{
    zNPCMelee::create_anim_table(table);
    zNPCDrillerMeleeAttack::create_anim_table(table);
    zNPCDrillerDrillUp::create_anim_table(table);
    zNPCDrillerDrillDown::create_anim_table(table);
    zNPCDrillerTunnel::create_anim_table(table);
    zNPCDrillerCover::create_anim_table(table);
    zNPCDrillerCoverTunnel::create_anim_table(table);
    zNPCDrillerDrillDownAndWait::create_anim_table(table);
}

bool zNPCDriller::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                              U32 to_param_widget_id)
{
    switch (to_event) {
    case eEventNPCAttackPlayer:
        if (manager.getCurrentBehavior() == drillDownAndWaitState) {
            manager.setBehavior(tunnelState);
            return true;
        }
        if (manager.getCurrentBehavior() == coverTunnelState) {
            manager.setBehavior(drillUpState);
            return true;
        }
        return zNPCMelee::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);

    case eEventNPCDrillDownAndWait:
        if (manager.getCurrentBehavior()->CoverTransitionAllowable()) {
            manager.setBehavior(drillDownAndWaitState);
        }
        return true;

    case eEventNPCEnterDriller:
        if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }

        activate();
        if (to_param_widget) {
            *xEntGetPos(this) = *((xMovePoint*)to_param_widget)->pos;
        }
        xEntShow(this);
        manager.setBehavior(drillUpState);
        ForceAnimSystemUpdate();
        return true;

    case eEventNPCDrillOff:
        canDrill = false;
        return true;

    case eEventNPCDrillOn:
        canDrill = true;
        return true;
    }

    return zNPCMelee::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

bool zNPCDriller::CanHelperAITarget()
{
    if (zNPCCommon::CanHelperAITarget()) {
        behavior* cur = manager.getCurrentBehavior();
        if (cur == tunnelState || cur == coverTunnelState || cur == drillDownAndWaitState) {
            return false;
        }
        return true;
    }
    return false;
}

void zNPCDriller::render_extra()
{
    zNPCCommon::render_extra();
    if (xEntIsVisible(this)) {
        if (!(model->Flags & ModelInstance_NoRender)) {
            if (alive()) {
                behavior* cur = manager.getCurrentBehavior();
                if (gBlurFXModelSpinAttack && cur->inAnimState(xStrHash("RA_T_Over"), 0.0f, NULL)) {
                    xMat4x3 boneMat;
                    xMat4x3Copy(&boneMat, (xMat4x3*)&model->Mat[12]);
                    xMat4x3Mul(&boneMat, &boneMat, (xMat4x3*)model->Mat);
                    F32 t = 2.0f * ((model->Anim->Single->Time - 0.6f) /
                                    (model->Anim->Single->State->Data->Duration - 0.6f - 0.2f)) - 1.0f;
                    F32 scale = 1.0f - xsqr(t);
                    if (scale < 0.01f) {
                        scale = 0.01f;
                    }
                    gBlurFXModelSpinAttack->Scale = scale;
                    xMat4x3 rot;
                    xMat4x3Identity(&rot);
                    xMat3x3Euler(&rot, 0.0f, 0.0f, PI);
                    xMat4x3Mul((xMat4x3*)gBlurFXModelSpinAttack->Mat, &rot, &boneMat);
                    xModelRender(gBlurFXModelSpinAttack);

                    xMat4x3 boneMat2;
                    xMat4x3Copy(&boneMat2, (xMat4x3*)&model->Mat[17]);
                    xMat4x3Mul(&boneMat2, &boneMat2, (xMat4x3*)model->Mat);
                    F32 t2 = 2.0f * ((model->Anim->Single->Time - 0.6f) /
                                     (model->Anim->Single->State->Data->Duration - 0.6f - 0.2f)) - 1.0f;
                    F32 scale2 = 1.0f - xsqr(t2);
                    if (scale2 < 0.01f) {
                        scale2 = 0.01f;
                    }
                    gBlurFXModelSpinAttack->Scale = scale2;
                    xMat4x3 rot2;
                    xMat4x3Identity(&rot2);
                    xMat3x3Euler(&rot2, 0.0f, 0.0f, PI);
                    xMat4x3Mul((xMat4x3*)gBlurFXModelSpinAttack->Mat, &rot2, &boneMat2);
                    xModelRender(gBlurFXModelSpinAttack);
                }
            }
        }
    }
}

void zNPCDriller::BehaviorUpdate(F32 dt)
{
    zNPCMelee::BehaviorUpdate(dt);
    zNPCSpinBoneUpdate(&bodySpinBone, this, dt);
    zNPCSpinBoneUpdate(&drillSpinBone, this, dt);
}

void zNPCDriller::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zNPCSpinBoneBeforeAnimMatrices(&bodySpinBone, 6, quat, &xVec3::m_UnitAxisY);
    zNPCSpinBoneBeforeAnimMatrices(&drillSpinBone, 12, quat, &xVec3::m_UnitAxisZ);
    zNPCSpinBoneBeforeAnimMatrices(&drillSpinBone, 17, quat, &xVec3::m_UnitAxisZ);
    zNPCCommon::before_anim_matrices(play, quat, tran, boneCount);
}

void zNPCDriller::cinfxDrillTunnelUpUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    }
}

void zNPCDriller::cinfxDrillTunnelUpAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32,
                                            U32, U32&)
{
    static bool decalEmitted = false;
    static F32 cinfxEmitRemaining = 0.0f;
    static xVec3 bonePos;
    static xMat4x3 attachMat;

    if (!decalEmitted) {
        const xMat4x3& rootMat = *(const xMat4x3*)animMat;
        const xMat4x3& boneMat = *(const xMat4x3*)&animMat[fxrec->index.idx_bone + 1];
        if (fxrec->index.idx_bone == 0) {
            attachMat = rootMat;
        } else {
            xMat4x3Mul(&attachMat, &boneMat, &rootMat);
        }
        xMat4x3ToWorld(&bonePos, &attachMat, &fxrec->basic.pos_A[0]);
        decalEmitted = true;

        static xDecal::emit_context cinfxDrillCrater;
        static xResponseCurve cinfxDrillCraterResponseCurve;
        static const xDecal::curve_node decalCurve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
            { 0.04f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 0.64f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 0.88f, { 1.0f, 1.0f, 1.0f, 0.27f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f, 0.7f } }
        };

        memset(&cinfxDrillCrater, 0, sizeof(cinfxDrillCrater));
        cinfxDrillCraterResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));

        cinfxDrillCrater.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
        cinfxDrillCrater.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        cinfxDrillCrater.uv[0].assign(0.0f, 0.0f);
        cinfxDrillCrater.uv[1].assign(1.0f, 1.0f);
        cinfxDrillCrater.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal"));
        cinfxDrillCrater.curve = &cinfxDrillCraterResponseCurve;
        cinfxDrillCrater.life = 5.0f;
        cinfxDrillCrater.max_dist = 3.0f;
        cinfxDrillCrater.size.assign(2.0f, 2.0f);

        if (cinfxDrillCrater.texture) {
            xMat4x3 mat;
            xVec3Copy(&mat.pos, &bonePos);
            mat.pos.AddScale(rootMat.up, 0.5f * cinfxDrillCrater.max_dist);
            mat.up = rootMat.at;
            mat.right = rootMat.right;
            mat.at.assign(0.0f, -1.0f, 0.0f);
            xDecal::emit(cinfxDrillCrater, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        }
    }

    zFX::zNPCDrillMovementDust::emit(bonePos, attachMat.up, cinfxEmitRemaining, g_O3, 1.0f / 30.0f,
                                     &sNPCDrillerDirtConfig, -1);
}

void zNPCDriller::cinfxDrillTunnelUpRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCDriller::cinfxDrillTunnelUpAddTweaks(const char*, NCINEntry*)
{
}

static bool cinfxTunnelDownDecalEmitted;

void zNPCDriller::cinfxDrillTunnelDownUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        cinfxTunnelDownDecalEmitted = false;
    }
}

void zNPCDriller::cinfxDrillTunnelDownAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat,
                                              U32, U32, U32&)
{
    static F32 cinfxEmitRemaining = 0.0f;
    static xVec3 bonePos;
    static xMat4x3 attachMat;

    if (!cinfxTunnelDownDecalEmitted) {
        cinfxTunnelDownDecalEmitted = true;
        const xMat4x3& rootMat = *(const xMat4x3*)animMat;
        const xMat4x3& boneMat = *(const xMat4x3*)&animMat[fxrec->index.idx_bone + 1];
        if (fxrec->index.idx_bone == 0) {
            attachMat = rootMat;
        } else {
            xMat4x3Mul(&attachMat, &boneMat, &rootMat);
        }
        xMat4x3ToWorld(&bonePos, &attachMat, &fxrec->basic.pos_A[0]);

        static xDecal::emit_context cinfxDrillCrater;
        static xResponseCurve cinfxDrillCraterResponseCurve;
        static const xDecal::curve_node decalCurve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
            { 0.04f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 0.64f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
            { 0.88f, { 1.0f, 1.0f, 1.0f, 0.27f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f, 0.7f } }
        };

        memset(&cinfxDrillCrater, 0, sizeof(cinfxDrillCrater));
        cinfxDrillCraterResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));

        cinfxDrillCrater.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
        cinfxDrillCrater.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        cinfxDrillCrater.uv[0].assign(0.0f, 0.0f);
        cinfxDrillCrater.uv[1].assign(1.0f, 1.0f);
        cinfxDrillCrater.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_driller_crater_decal"));
        cinfxDrillCrater.curve = &cinfxDrillCraterResponseCurve;
        cinfxDrillCrater.life = 5.0f;
        cinfxDrillCrater.max_dist = 3.0f;
        cinfxDrillCrater.size.assign(2.0f, 2.0f);

        if (cinfxDrillCrater.texture) {
            xMat4x3 mat;
            xVec3Copy(&mat.pos, &bonePos);
            mat.pos.AddScale(rootMat.up, 0.5f * cinfxDrillCrater.max_dist);
            mat.up = rootMat.at;
            mat.right = rootMat.right;
            mat.at.assign(0.0f, -1.0f, 0.0f);
            xDecal::emit(cinfxDrillCrater, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        }
    }

    zFX::zNPCDrillMovementDust::emit(bonePos, attachMat.up, cinfxEmitRemaining, g_O3, 1.0f / 30.0f,
                                     &sNPCDrillerDirtConfig, -1);
}

void zNPCDriller::cinfxDrillTunnelDownRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCDriller::cinfxDrillTunnelDownAddTweaks(const char*, NCINEntry*)
{
}

void zNPCDriller::cinfxDrillTunnelPlumeUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    }
}

void zNPCDriller::cinfxDrillTunnelPlumeAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat,
                                               U32, U32, U32&)
{
    static F32 cinfxEmitRemaining = 0.0f;
    static bool plumeEmitted = false;

    if (!plumeEmitted) {
        plumeEmitted = true;
        const xMat4x3& rootMat = *(const xMat4x3*)animMat;
        const xMat4x3& boneMat = *(const xMat4x3*)&animMat[fxrec->index.idx_bone + 1];
        xMat4x3 attachMat;
        if (fxrec->index.idx_bone == 0) {
            attachMat = rootMat;
        } else {
            xMat4x3Mul(&attachMat, &boneMat, &rootMat);
        }
        xVec3 bonePos;
        xMat4x3ToWorld(&bonePos, &attachMat, &fxrec->basic.pos_A[0]);

        F32 emitRate = sNPCDrillerTunnelPlumeDirtConfig.emit_rate;
        sNPCDrillerTunnelPlumeDirtConfig.emit_rate = emitRate / (1.0f / 30.0f);
        zFX::zNPCDrillMovementDust::emit(bonePos, attachMat.up, cinfxEmitRemaining, g_O3, 1.0f / 30.0f,
                                         &sNPCDrillerTunnelPlumeDirtConfig, -1);
        sNPCDrillerTunnelPlumeDirtConfig.emit_rate = emitRate;
    }
}

void zNPCDriller::cinfxDrillTunnelPlumeRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCDriller::cinfxDrillTunnelPlumeAddTweaks(const char*, NCINEntry*)
{
}

void zNPCDriller::cinfxDrillerLandUpdate(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    }
}

void zNPCDriller::cinfxDrillerLandAnimate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32,
                                          U32, U32&)
{
    static F32 cinfxEmitRemaining = 0.0f;

    const xMat4x3& rootMat = *(const xMat4x3*)animMat;
    const xMat4x3& boneMat = *(const xMat4x3*)&animMat[fxrec->index.idx_bone + 1];
    xMat4x3 attachMat;
    if (fxrec->index.idx_bone == 0) {
        attachMat = rootMat;
    } else {
        xMat4x3Mul(&attachMat, &boneMat, &rootMat);
    }
    xVec3 bonePos;
    xMat4x3ToWorld(&bonePos, &attachMat, &fxrec->basic.pos_A[0]);

    zFX::zNPCDrillMovementDust::emit(bonePos, attachMat.up, cinfxEmitRemaining, g_O3, 1.0f / 30.0f,
                                     &sNPCDrillerDirtConfig, -1);
}

void zNPCDriller::cinfxDrillerLandRender(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCDriller::cinfxDrillerLandAddTweaks(const char*, NCINEntry*)
{
}

void zNPCDrillerMgr::Reset(bool longWait)
{
    RestartTunnelTimer(longWait);
}

void zNPCDrillerMgr::SceneTimestep(F32 dt)
{
    tunnelTimer -= dt;
}

bool zNPCDrillerMgr::TimeToDrill()
{
    return tunnelTimer <= 0.0f;
}

void zNPCDrillerMgr::RestartTunnelTimer(bool longWait)
{
    if (longWait) {
        tunnelTimer = 60.0f;
    } else {
        tunnelTimer = 15.0f;
    }
}

} // namespace zNPC
