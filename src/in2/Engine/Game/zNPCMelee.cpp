#include "xCommon.h"
#include "zNPCMelee.h"

#include "xAnim.h"
#include "xBound.h"
#include "xClumpColl.h"
#include "xCollide.h"
#include "xCollideSweptSphere.h"
#include "xDraw.h"
#include "xFX.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xMovePoint.h"
#include "xNavigationMeshAsset.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSurface.h"
#include "zAnimCustom.h"
#include "zBase.h"
#include "zBomb.h"
#include "zBulletTime.h"
#include "zCheat.h"
#include "zCineFXShared.h"
#include "zCombo.h"
#include "zCommonPlayer.h"
#include "zDestructible.h"
#include "zEconomics.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zFXFreezeNPC.h"
#include "zFXLightDust.h"
#include "zFXRibbonPool.h"
#include "zFXShockwave.h"
#include "zForceFieldEffect.h"
#include "zGlobals.h"
#include "zGoo.h"
#include "zHashes.h"
#include "zInteraction.h"
#include "zMeshCircle.h"
#include "zMeshCollision.h"
#include "zMeshPosition.h"
#include "zMrIncrediblePlayer.h"
#include "zNPCBomber.h"
#include "zNPCCombat.h"
#include "zNPCCommonBehavior.h"
#include "zNPCCoverPoint.h"
#include "zNPCCustomAV.h"
#include "zNPCDodgeList.h"
#include "zNPCFootsteps.h"
#include "zNPCLevelSpecific.h"
#include "zNPCMgr.h"
#include "zNPCNavigation.h"
#include "zNPCOneLiner.h"
#include "zOneLinerSystem.h"
#include "zNPCProjectileGrubFX.h"
#include "zOtherAsset.h"
#include "zPickup.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zSplash.h"
#include "zSurface.h"
#include "zThrowableSystem.h"

static const U32 zANIM_CS_L_Run01 = xStrHash("CS_L_Run01");
static const U32 zANIM_SA_L_Walk01 = xStrHash("SA_L_Walk01");

static zFX::light_dust::config sNPCMeleeLightDustConfig;
static zFX::light_dust::config sNPCMeleeFootstepDustConfig;
static zFX::light_dust::config sNPCMeleeShuffleDustConfig;
static zFX::light_dust::config sNPCMeleeEliteWeaponSmokeConfig;
static zFX::light_dust::config sNPCDamageSmokeConfig;

F32 sProjBoundShift = 1.5f;

namespace {

const xVec3 SHIELD_OFFSET = { -0.3f, 1.3f, 0.25f };

zFXShockwaveConfig biggestThrowShockwaveConfig;

void zNPC_ForceEffect(xAnimPlay* play, const char* stateName)
{
    xAnimState* state = xAnimTableGetState(play->Table, stateName);
    if (state) {
        xAnimSingle* single = &play->Single[state->Flags & AnimState_IndexMask];
        xAnimEffect* effect = state->Effects;
        if (effect) {
            effect->Flags |= 0x1;
            effect->Flags |= 0x4;
            EffectSingleStart_ForceEffect(single, effect);
            effect->Flags &= (U16)~0x1;
            effect->Flags &= (U16)~0x4;
        }
    }
}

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

} // namespace

static zFXShockwaveConfig zNPCHammerShockWave;

namespace zNPC {

static zNPCFootstep sNPCMeleeFootstepTable[] = {
    { zANIM_CS_L_Run01, 0.35f, 0.1f, 21, 0.0f, NULL, &sNPCMeleeFootstepDustConfig },
    { zANIM_CS_L_Run01, 0.1f, 0.1f, 25, 0.0f, NULL, &sNPCMeleeFootstepDustConfig },
    { zANIM_SA_L_Walk01, 0.65f, 0.1f, 21, 0.0f, NULL, &sNPCMeleeFootstepDustConfig },
    { zANIM_SA_L_Walk01, 0.1f, 0.1f, 25, 0.0f, NULL, &sNPCMeleeFootstepDustConfig },
    { 0 }
};

void zNPCMeleePatrol::create_anim_table(xAnimTable*)
{
}

void zNPCMeleePatrol::setup()
{
    zNPCMove::setup();
}

void zNPCMeleePatrol::updateBehavior(F32 dt)
{
    move_to(*targetMovePoint->pos, dt, false, true, true, xsqr(0.4f));
    if (have_arrived()) {
        zEntEvent(owner, targetMovePoint, eEventArrive);
        S32 next = (S32)(xurand() * targetMovePoint->asset->numPoints);
        targetMovePoint = targetMovePoint->nodes[next];
    }
}

void zNPCMeleePatrol::SetTargetMovePoint(xBase* movePoint)
{
    targetMovePoint = (xMovePoint*)movePoint;
}

void zNPCMeleePatrol::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL)) {
        setAnimState(xStrHash("CS_L_Run01"), 0.3f, NULL);
    }
}

bool zNPCMeleeIdleToNoticeTest(xEnt* owner, behavior*, behavior*)
{
    if (!((zNPCMelee*)owner)->CanDetect()) {
        return false;
    }

    F32 dist = ((zNPCMelee*)owner)->DistanceToPriorityTarget();
    if (dist >= 0.0f && dist <= ((zNPCMelee*)owner)->detectionRadius2) {
        return true;
    }
    return false;
}

void zNPCMeleeIdle::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "BU_L_Wait01", AnimState_EndLoop, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeIdle::exitBehavior()
{
    zEntEvent(owner, owner, eEventNPCAlert);
}

void zNPCMeleeIdle::updateBehavior(F32)
{
}

void zNPCMeleeIdle::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("BU_L_Wait01"), 0.0f, NULL) && !owner->GetInterestPointerGroup()) {
        setAnimState(xStrHash("BU_L_Wait01"), 0.3f, NULL);
        owner->SetRandomAnimSpeed(0.7f, 1.3f);
    }
}

void zNPCMeleeIdle::setup()
{
    move::setup();
    zNPCMelee* npc = (zNPCMelee*)owner;
    npc->GetParameter("Detection Radius", &npc->detectionRadius, 40.0f);
    npc->detectionRadius2 = xsqr(npc->detectionRadius);
}

bool zNPCMeleeIdle::systemEvent(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventNPCNotice:
        zEntEvent(owner, owner, eEventNPCNotice);
        break;
    }
    return false;
}

bool zNPCMeleeNoticeToChooseAttackTest(xEnt*, behavior* current, behavior*)
{
    if (current->inAnimState("NT_S_Notice", 0.0f, NULL) && current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

void zNPCMeleeNotice::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "NT_S_Notice", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeNotice::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState("NT_S_Notice", 0.0f, NULL)) {
        setAnimState("NT_S_Notice", 0.3f, NULL);
        owner->SetRandomAnimSpeed(0.8f, 1.2f);
    }
}

void zNPCMeleeNotice::updateBehavior(F32)
{
    zNPCOneLinerPlayInternal(owner, ezOLT_Noticing);
}

void zNPCMeleeCombatIdle::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "BU_T_Alert01", AnimState_EndLoop, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeCombatIdle::enterBehavior(const zNPCCommonBehavior*)
{
    waitTimer = 0.0f;
}

void zNPCMeleeCombatIdle::updateBehavior(F32 dt)
{
    waitTimer -= dt;
    if (waitTimer > 0.0f && !inAnimState(xStrHash("BU_T_Alert01"), 0.0f, NULL)) {
        setAnimState(xStrHash("BU_T_Alert01"), 0.3f, NULL);
        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    }

    if (!owner->get_instance()->CanChase() && !inAnimState(xStrHash("BU_T_Alert01"), 0.0f, NULL)) {
        setAnimState(xStrHash("BU_T_Alert01"), 0.3f, NULL);
        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    }
}

bool zNPCMelee_CombatIdleToChooseAttackTest(xEnt* owner, behavior* current, behavior*)
{
    if (((zNPCMelee*)owner)->CanAttack() && ((zNPCMeleeCombatIdle*)current)->waitTimer <= 0.0f) {
        return true;
    }
    return false;
}

void zNPCMeleeEscapeNoEnterVolume::setup()
{
    zNPCMove::setup();
}

void zNPCMeleeEscapeNoEnterVolume::create_anim_table(xAnimTable*)
{
}

void zNPCMeleeEscapeNoEnterVolume::enterBehavior(const zNPCCommonBehavior*)
{
    escaped = false;

    zNPCCommon* npc = owner;
    zEntTrigger* trigger = zSpecialTriggersTree::IntersectingSphere(*xEntGetPos(npc), npc->bound.sph.r, eNoEnterVolume, eNPCJumpVolume);
    if (trigger) {
        static F32 escapeNoEnterSpeed = 0.75f;

        if (!inAnimState(zANIM_CS_L_Run01, 0.0f, NULL)) {
            setAnimState(zANIM_CS_L_Run01, 0.5f, NULL);
            owner->SetRandomAnimSpeedAndTime(escapeNoEnterSpeed, 0.1f + escapeNoEnterSpeed);
        }

        triggerAsset = (xTriggerAsset*)(trigger->asset + 1);
        escapePos = triggerAsset->safeAreaCenter;

        F32 radius = triggerAsset->safeAreaRadius / 100.0f;
        radius *= xsqrt(xrand_RandomUnitFloatLessThan1());
        F32 angle = DEG2RAD(xrand_RandomFloatRange(0.0f, 360.0f));
        escapePos.x += radius * icos(angle);
        escapePos.z += radius * isin(angle);
    } else {
        escaped = true;
    }
}

void zNPCMeleeEscapeNoEnterVolume::updateBehavior(F32 dt)
{
    move_to(escapePos, dt, false, true, true, xsqr(0.4f));

    F32 radius = triggerAsset->safeAreaRadius / 100.0f;
    xVec3 toCenter;
    xVec3Sub(&toCenter, &triggerAsset->safeAreaCenter, xEntGetPos(owner));
    if (xsqr(toCenter.x) + xsqr(toCenter.z) < xsqr(radius)) {
        zEntEvent(owner, eEventNPCHasArrived);
        escaped = true;
    }
}

bool zNPCMelee_EscapeNoEnterVolumeToChooseAttackTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCMeleeEscapeNoEnterVolume*)current)->escaped;
}

void zNPCMeleeWaitNoEnterVolume::create_anim_table(xAnimTable*)
{
}

void zNPCMeleeWaitNoEnterVolume::enterBehavior(const zNPCCommonBehavior*)
{
    waitTimer = xrand_RandomFloatRange(3.0f, 7.0f);
    alertTimer = 0.0f;
}

void zNPCMeleeWaitNoEnterVolume::updateBehavior(F32 dt)
{
    waitTimer -= dt;
    tauntTimer -= dt;

    if (alertTimer < 0.2f) {
        alertTimer += dt;
        if (alertTimer >= 0.2f) {
            setAnimState("BU_T_Alert01", 0.3f, NULL);
            owner->SetRandomAnimSpeed(0.7f, 1.3f);
        }
    }

    if (waitTimer <= 0.0f && inAnimState("BU_T_Alert01", 0.0f, NULL)) {
        if (xrand_RandomInt32() & 1) {
            setAnimState("SA_L_Taunt1", 0.3f, NULL);
        } else {
            setAnimState("SA_L_Taunt2", 0.3f, NULL);
        }
        owner->SetRandomAnimSpeed(0.95f, 1.05f);
        tauntTimer = (2.0f + (xrand_RandomInt32() & 1)) * getAnimDuration();
    }

    zNPCCommon* npc = owner;
    xVec3* targetPos;
    xEnt* target = npc->perception.GetPriorityTarget();
    if (gNPCMgrGroupTarget.valid && target && target->baseType == eBaseTypePlayer) {
        targetPos = &gNPCMgrGroupTarget.center;
    } else {
        targetPos = npc->perception.GetPriorityTargetPos();
    }

    if (targetPos) {
        xVec3 toTarget;
        toTarget.Sub(*targetPos, owner->frame->mat.pos);
        turn_to_face(&toTarget, dt, -1.0f);
    }
}

bool zNPCMeleeWaitNoEnterVolume::DoneTaunting()
{
    if (waitTimer <= 0.0f && tauntTimer <= 0.0f &&
        (inAnimState("SA_L_Taunt1", 0.0f, NULL) || inAnimState("SA_L_Taunt2", 0.0f, NULL))) {
        return true;
    }
    return false;
}

bool zNPCMeleeWaitNoEnterVolumeToChooseAttackTest(xEnt*, behavior* current, behavior*)
{
    bool result = false;
    if (!((zNPCMeleeWaitNoEnterVolume*)current)->VolumeOn() ||
        ((zNPCMeleeWaitNoEnterVolume*)current)->DoneTaunting()) {
        result = true;
    }
    return result;
}

void zNPCMeleeJumpBase::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "JP_T_JumpStart01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "JP_L_JumpCycle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "JP_L_JumpFall01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "JP_S_JumpLand01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "JP_T_JumpStart01", "JP_L_JumpCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 6, 0, 0.0f, NULL);
}

void zNPCMeleeJumpBase::setup()
{
    owner->GetParameter("FaceJumpDirection", &faceJumpDirection, true);
    zNPCMove::setup();
    dustEmitRemaining = 0.0f;
    dustTimer = 0.0f;
    jumpHeight = 0.0f;
    behaviorFlags |= zBEHAVIORFLAG_Jumping;
}

void zNPCMeleeJumpBase::JumpInit(const xVec3& target, F32 height)
{
    xVec3Copy(&jumpTarget, &target);
    jumpHeight = height;
    jumpComplete = false;
    dustEmitRemaining = 0.0f;
    dustTimer = 0.0f;
    landed = false;
    startJump = true;
}

void zNPCMeleeJumpBase::JumpInit(const xVec3& target, const xVec3&)
{
    xVec3Copy(&jumpTarget, &target);
    jumpHeight = 0.0f;
    jumpComplete = false;
    dustEmitRemaining = 0.0f;
    dustTimer = 0.0f;
    landed = false;
    startJump = true;
}

void zNPCMeleeJumpBase::updateBehavior(F32 dt)
{
    if (!inAnimState("JP_T_JumpStart01", 0.0f, NULL)) {
        if (startJump) {
            if (!jumpHeight) {
                jumpHeight = jumpPeak.y - owner->frame->mat.pos.y;
            }

            zNPCCommon* npc = owner;
            F32 gravity;
            npc->GetParameter("JumpGravity", &gravity, 50.0f);

            owner->navigation_behavior->remove();
            zMeshPosition& meshPos = owner->navigation_behavior->GetMeshPosition();
            meshPos.UpdatePositionAutoY(jumpTarget);

            zMeshCircle* circle = owner->navigation_behavior->get_circle();
            zMeshCircle* nearbyCircles = meshPos.GetMesh()->GetNearbyCircles(meshPos.GetPoint(), circle->radius, 2.0f, npc, NULL, 0);
            zMeshCollisionDepenetrateEnemies(meshPos, circle->radius, nearbyCircles, 0);
            circle->SetPosition(meshPos.GetPoint());
            meshPos.GetMesh()->AddCircle(circle);

            jump.Init(*xEntGetPos(npc), owner->navigation_behavior->GetMeshPosition().GetPoint(), gravity, jumpHeight);
            move_speed = jump.GetHorizontalSpeed();
            jump.Update(0.0f);
            startJump = false;
        }

        jump.Update(dt);
    } else {
        return;
    }

    dustTimer -= dt;
    if (dustTimer > 0.0f) {
        zFX::light_dust::emit(owner->frame->mat.pos, owner->frame->mat.up, dustEmitRemaining, g_O3, dt, &sNPCMeleeLightDustConfig);
    }

    if (jump.PastApex() && inAnimState("JP_L_JumpCycle01", 0.0f, NULL)) {
        setAnimState("JP_L_JumpFall01", 0.3f, NULL);
    } else if (jump.GetTimeRemaining() < 0.1f && inAnimState("JP_L_JumpFall01", 0.0f, NULL)) {
        setAnimState("JP_S_JumpLand01", 0.3f, NULL);
        owner->StartRumble(owner->GetGenericRumbleType(), NULL);
    } else if (inAnimState("JP_S_JumpLand01", 0.0f, NULL) && hasAnimEnded(owner->model)) {
        jumpComplete = true;
    }

    if (!jump.IsActive() && !landed) {
        dustTimer = 0.1f;
        landed = true;
    }

    owner->frame->mat.pos = jump.GetPosition();
    owner->frame->mode = 1;
    owner->navigation_behavior->dont_apply_dpos();

    if (faceJumpDirection) {
        xVec3 dir;
        jump.GetDirection(dir);
        turn_to_face(&dir, dt, -1.0f);
    }
}

void zNPCMeleeJumpBase::NoEnterCollision(zEntTrigger*)
{
}

bool zNPCMeleeJumpBase::IsJumpComplete()
{
    return jumpComplete;
}

void zNPCMeleeJumpBase::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState("JP_T_JumpStart01", 0.3f, NULL);
    owner->SetRandomAnimSpeed(0.8f, 1.2f);
}

void zNPCMeleeJumpTransient::create_anim_table(xAnimTable*)
{
}

void zNPCMeleeJumpTransient::setup()
{
    zNPCMeleeJumpBase::setup();
}

void zNPCMeleeJumpTransient::updateBehavior(F32 dt)
{
    zNPCMeleeJumpBase::updateBehavior(dt);
}

void zNPCMeleeJumpTransient::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    xVec3 landPoint;
    landPoint.x = transientData->contextDataF32[0];
    landPoint.y = transientData->contextDataF32[1];
    landPoint.z = transientData->contextDataF32[2];
    JumpInit(landPoint, transientData->contextDataF32[3]);
    zNPCMeleeJumpBase::enterBehavior(prev_behavior);
}

bool zNPCMeleeJumpTransient::isTransientComplete()
{
    return IsJumpComplete();
}

void zNPCMeleeStepIn::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SA_L_Walk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeStepIn::NoEnterCollision(zEntTrigger* trigger)
{
    owner->manager.setBehavior(owner->manager.getWaitNoEnterBehavior());
    ((zNPCMeleeWaitNoEnterVolume*)owner->manager.getWaitNoEnterBehavior())->SetNoEnterVolume(trigger);
}

void zNPCMeleeStepIn::setup()
{
    zNPCMove::setup();
}

void zNPCMeleeStepIn::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("SA_L_Walk01"), 0.0f, NULL)) {
        setAnimState(xStrHash("SA_L_Walk01"), 0.3f, NULL);
    }
    owner->SetRandomAnimSpeed(0.8f, 1.2f);
    owner->navigation_behavior->reset_stuck();
}

void zNPCMeleeStepIn::updateBehavior(F32 dt)
{
    zNPCCommon* npc = owner;
    xVec3* targetPos = npc->perception.GetPriorityTargetPos();
    if (!targetPos) {
        return;
    }

    if (npc->perception.IsPriorityTargetAPlayer() || !npc->navigation_behavior) {
        move_to(*targetPos, dt, false, true, true, xsqr(0.4f));
    } else {
        F32 range = 1.5f * npc->navigation_behavior->get_circle()->GetRadius();
        zMeshCircle* threat = npc->navigation_behavior->get_current_threat();
        if (threat && threat->ownerEntity == npc->perception.GetPriorityTarget()) {
            range += threat->GetRadius();
        }
        move_to(*targetPos, dt, false, true, true, xsqr(range));
    }
}

bool zNPCMelee_StepInToMeleeAttackTest(xEnt* owner, behavior*, behavior*)
{
    zNPCMelee* npc = (zNPCMelee*)owner;
    if (!npc->CanAttack()) {
        return false;
    }

    F32 dist = npc->DistanceToPriorityTarget();
    if (dist <= 0.0f || dist >= npc->attackDistance2) {
        return false;
    }

    xVec3* targetPos = npc->perception.GetPriorityTargetPos();
    if (!targetPos) {
        return false;
    }

    xVec3 toTarget;
    toTarget.Sub(*targetPos, *xEntGetPos(npc));
    toTarget.normalize();
    xVec3* facing = xEntGetFacingDirection(npc);
    if (toTarget.dot(*facing) < 0.6f) {
        return false;
    }

    xEnt* target = npc->perception.GetPriorityTarget();
    if ((target == CURPLAYERS[0] || target == CURPLAYERS[1]) && !npc->IsOnScreenAndAlongSideTarget()) {
        return false;
    }
    return true;
}

bool zNPCMelee_ChooseAttackToMeleeAttackTest(xEnt* owner, behavior* current, behavior* next)
{
    return zNPCMelee_StepInToMeleeAttackTest(owner, current, next);
}

bool zNPCMelee_CannotChaseTest(xEnt* owner, behavior*, behavior*)
{
    return !((zNPCMelee*)owner)->CanChase();
}

bool zNPCMelee_StepInToChaseTest(xEnt* owner, behavior*, behavior*)
{
    if (!((zNPCMelee*)owner)->CanChase()) {
        return false;
    }
    F32 dist = ((zNPCMelee*)owner)->DistanceToPriorityTarget();
    return dist >= xsqr(8.0f);
}

void zNPCMeleeShuffleAndTaunt::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SA_L_ShuffleL", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_ShuffleR", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_ShuffleB", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_Taunt1", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SA_L_Taunt2", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

F32 zNPCMelee::GetWaitTime()
{
    F32 minTime = 0.0f, maxTime = 1.0f;
    if (perception.IsPriorityTargetAPlayer()) {
        S32 attackers = zPlayer::NPCAttackerGetTotalForAll(ezNPCAT_Melee) - 1;
        if (attackers < 0) {
            attackers = 0;
        }
        F32 extra = 1.5f * attackers;
        minTime += extra;
        maxTime += extra;
    }
    return xrand_RandomFloatRange(minTime, maxTime);
}

void zNPCMeleeShuffleAndTaunt::enterBehavior(const zNPCCommonBehavior*)
{
    if (skipWait) {
        state = WAIT;
        stateTimer = 0.0f;
        skipWait = false;
    } else {
        state = WAIT;
        stateTimer = xrand_RandomFloatRange(1.0f, 1.5f);
        if (!inAnimState("SA_L_ShuffleB", 0.0f, NULL)) {
            setAnimState("SA_L_ShuffleB", 0.3f, NULL);
        }
    }

    target = owner->perception.GetPriorityTarget();
    if (xrand_RandomInt32() & 1) {
        side = SIDE_LEFT;
    } else {
        side = SIDE_RIGHT;
    }
    chaseDistance = 9999.99f;
    waitTimer = stateTimer + owner->GetShuffleAndTauntWaitTime();
}

void zNPCMeleeShuffleAndTaunt::ShuffleToWeakSide()
{
    zNPCCommon* npc = owner;
    xEnt* target = npc->perception.GetPriorityTarget();
    if (target) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (CURPLAYERS[i] == target) {
                F32 rightDist = 0.0f, leftDist = 0.0f;
                S32 rightCount = 0, leftCount = 0;
                xVec3* pos = xEntGetPos(owner);
                xVec3* right = xEntGetRightDirection(owner);
                S32 total = CURPLAYERS[i]->NPCAttackerGetTotal(ezNPCAT_Melee);
                for (S32 j = 0; j < total; j++) {
                    zNPCCommon* attacker = CURPLAYERS[i]->NPCAttackerGet(ezNPCAT_Melee, j);
                    if (attacker->id != npc->id) {
                        xVec3 dir;
                        dir.Sub(*pos, *xEntGetPos(attacker));
                        F32 dist = dir.normalize();
                        if (right->dot(dir) > 0.0f) {
                            leftDist += dist;
                            leftCount++;
                        } else {
                            rightDist += dist;
                            rightCount++;
                        }
                    }
                }

                if (leftCount > rightCount) {
                    side = SIDE_LEFT;
                } else if (leftCount < rightCount) {
                    side = SIDE_RIGHT;
                } else if (leftDist == rightDist) {
                    if (xrand_RandomInt32() & 1) {
                        side = SIDE_LEFT;
                    } else {
                        side = SIDE_RIGHT;
                    }
                } else if (leftDist > rightDist) {
                    side = SIDE_RIGHT;
                } else {
                    side = SIDE_LEFT;
                }
                return;
            }
        }
    }

    if (xrand_RandomInt32() & 1) {
        side = SIDE_LEFT;
    } else {
        side = SIDE_RIGHT;
    }
}

void zNPCMeleeShuffleAndTaunt::updateBehavior(F32 dt)
{
    zNPCCommon* npc = owner;

    waitTimer -= dt;

    if (state == WAIT) {
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            if (xrand_RandomInt32() & 1) {
                state = SHUFFLE;
            } else {
                state = TAUNT;
            }

            xVec3* targetPos = npc->perception.GetPriorityTargetPos();
            if (targetPos) {
                chaseDistance = 2.0f + targetPos->Distance2(*xEntGetPos(npc));
                if (chaseDistance < xsqr(8.0f)) {
                    chaseDistance = xsqr(8.0f);
                }
            } else {
                chaseDistance = xsqr(8.0f);
            }
        }

        if (npc->GetNPCType() == eNPCType_Humanoid && (xrand_RandomInt32() & 7)) {
            S32 bone = (xrand_RandomInt32() & 1) ? 0x1d : 0x1a;
            xMat4x3 boneMat;
            xMat4x3Mul(&boneMat, (xMat4x3*)&owner->model->Mat[bone], (xMat4x3*)owner->model->Mat);
            zFX::light_dust::emit(boneMat.pos, *xEntGetUpDirection(npc), dustEmitRemaining, g_O3, globals.update_dt, &sNPCMeleeShuffleDustConfig);
        }
    }

    switch (state) {
    case SHUFFLE:
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            state = TAUNT;
            if (xurand() < 0.75f) {
                setAnimState(xStrHash("BU_T_Alert01"), 0.3f, NULL);
                stateTimer = ((zNPCMelee*)npc)->GetWaitTime();
            } else {
                if (xrand_RandomInt32() & 1) {
                    setAnimState(xStrHash("SA_L_Taunt1"), 0.3f, NULL);
                } else {
                    setAnimState(xStrHash("SA_L_Taunt2"), 0.3f, NULL);
                }
                owner->SetRandomAnimSpeed(0.95f, 1.05f);
                stateTimer = getAnimDuration() * xrand_RandomRange(2, 5);
            }
        } else if (npc->GetNPCType() == eNPCType_Humanoid && (xrand_RandomInt32() & 7)) {
            S32 bone = (xrand_RandomInt32() & 1) ? 0x1d : 0x1a;
            xMat4x3 boneMat;
            xMat4x3Mul(&boneMat, (xMat4x3*)&owner->model->Mat[bone], (xMat4x3*)owner->model->Mat);
            zFX::light_dust::emit(boneMat.pos, *xEntGetUpDirection(npc), dustEmitRemaining, g_O3, globals.update_dt, &sNPCMeleeShuffleDustConfig);
        }
        break;
    case TAUNT:
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            state = SHUFFLE;
            stateTimer = xrand_RandomFloatRange(2.0f, 2.5f);
            ShuffleToWeakSide();
            if (side == SIDE_LEFT) {
                setAnimState(xStrHash("SA_L_ShuffleL"), 0.3f, NULL);
                side = SIDE_RIGHT;
            } else {
                setAnimState(xStrHash("SA_L_ShuffleR"), 0.3f, NULL);
                side = SIDE_LEFT;
            }
        }
        break;
    }

    xEnt* target = npc->perception.GetPriorityTarget();
    xVec3* targetPos;
    if (gNPCMgrGroupTarget.valid && target && target->baseType == eBaseTypePlayer) {
        targetPos = &gNPCMgrGroupTarget.center;
    } else {
        targetPos = npc->perception.GetPriorityTargetPos();
    }

    if (targetPos) {
        xVec3 toTarget;
        toTarget.Sub(*targetPos, owner->frame->mat.pos);
        turn_to_face(&toTarget, dt, -1.0f);
    }
}

void zNPCMeleeShuffleAndTaunt::setup()
{
    zNPCMove::setup();
    skipWait = false;
    dustEmitRemaining = 0.0f;
}

bool zNPCMelee_ShuffleAndTauntToChooseAttackTest(xEnt* owner, behavior* current, behavior*)
{
    if (((zNPCMeleeShuffleAndTaunt*)current)->waitTimer > 0.0f) {
        return false;
    }

    zNPCCommon* npc = (zNPCCommon*)owner;
    zPlayer* player = (zPlayer*)npc->perception.GetPriorityTarget();
    if (player) {
        if (npc->perception.IsPriorityTargetAPlayer()) {
            if (!player->RoundRobinIsValid()) {
                return true;
            }
            if (player->RoundRobinIsNPC(npc)) {
                return true;
            }
        } else {
            return true;
        }
    }
    return false;
}

bool zNPCMelee_ShuffleAndTauntToChaseTest(xEnt* owner, behavior* current, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)owner;
    zNPCMeleeShuffleAndTaunt* shuffle = (zNPCMeleeShuffleAndTaunt*)current;
    if (!npc->CanChase()) {
        return false;
    }

    if (npc->perception.GetPriorityTargetDistance() >= shuffle->chaseDistance) {
        return npc->manager.GetTimeInState() >= 1.0f;
    }

    if (shuffle->target != npc->perception.GetPriorityTarget()) {
        F32 dist = shuffle->chaseDistance;
        if (dist >= xsqr(50.0f)) {
            dist = xsqr(10.0f);
        }
        if (npc->perception.GetPriorityTargetDistance() >= dist) {
            return true;
        }
    }
    return false;
}

bool zNPCMelee_ChooseAttackToStepInTest(xEnt* owner, behavior*, behavior*)
{
    if (!((zNPCMelee*)owner)->CanChase()) {
        return false;
    }
    F32 dist = ((zNPCMelee*)owner)->perception.GetPriorityTargetDistance();
    return dist <= xsqr(8.0f);
}

bool zNPCMelee_ChooseAttackToChaseTest(xEnt* owner, behavior*, behavior*)
{
    if (!((zNPCMelee*)owner)->CanChase()) {
        return false;
    }
    F32 dist = ((zNPCMelee*)owner)->perception.GetPriorityTargetDistance();
    return dist >= xsqr(8.0f);
}

void zNPCWidgetAttack::enter(zNPCMelee* npc)
{
    timer = 0.3f * npc->manager.getCurrentBehavior()->getAnimDuration() - npc->manager.getCurrentBehavior()->getAnimTime();
    done = false;
}

void zNPCWidgetAttack::update(zNPCMelee* npc, F32 dt)
{
    if (!done) {
        timer -= dt;
        if (timer <= 0.0f) {
            done = true;
            if (!npc->perception.IsPriorityTargetAPlayer()) {
                xEnt* target = npc->perception.GetPriorityTarget();
                if (target) {
                    zEntEvent(npc, target, eEventNPCAttackedWidget);
                }
            }
        }
    }
}

void zNPCWidgetAttack::exit(zNPCMelee* npc)
{
    if (!npc->perception.IsPriorityTargetAPlayer()) {
        xEnt* target = npc->perception.GetPriorityTarget();
        if (target) {
            zEntEvent(npc, target, eEventNPCFinishedAttackingWidget);
        }
    }
}

void zNPCMeleeMeleeAttack::setup()
{
    zNPCMelee* npc = (zNPCMelee*)owner;
    move::setup();

    F32 dist;
    owner->GetParameter("MeleeAttackDistance", &dist, 3.0f);
    npc->attackDistance2 = xsqr(dist);
    dist += 1.0f;
    npc->attackBreakDistance2 = xsqr(dist);
}

void zNPCMeleeMeleeAttack::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "RA_T_AttackOver", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "RA_T_AttackSwing", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "RA_T_AttackMulti", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeMeleeAttack::enterBehavior(const zNPCCommonBehavior*)
{
    xEnt* target = owner->perception.GetPriorityTarget();
    if (target) {
        owner->SetAttackingPlayerEnt(target, 2.0f);
    }

    if (owner->GetVariant() == 0) {
        attackAnim = xStrHash("RA_T_AttackOver");
        setAnimState(attackAnim, 0.3f, NULL);
    } else if (owner->GetVariant() == 1) {
        U32 swing = xStrHash("RA_T_AttackSwing");
        U32 multi = xStrHash("RA_T_AttackMulti");
        if (attackAnim == swing) {
            setAnimState(multi, 0.3f, NULL);
            attackAnim = multi;
        } else {
            setAnimState(swing, 0.3f, NULL);
            attackAnim = swing;
        }
    }

    widget.enter((zNPCMelee*)owner);
    shockwaveDone = FALSE;
}

void zNPCMeleeMeleeAttack::SetAsNotCurrent()
{
    zNPCCommon* npc = owner;
    if (npc->perception.IsPriorityTargetAPlayer()) {
        xEnt* target = npc->perception.GetPriorityTarget();
        if (target) {
            zPlayer* player = (zPlayer*)target;
            if (player->RoundRobinIsNPC(npc)) {
                player->RoundRobinAttacking();
            }
        }
    }
    widget.exit((zNPCMelee*)npc);
}

void zNPCMeleeMeleeAttack::exitBehavior()
{
    SetAsNotCurrent();
    owner->get_combat()->ForceReset();
}

void zNPCMeleeMeleeAttack::updateBehavior(F32 dt)
{
    zNPCOneLinerPlayInternal(owner, ezOLT_Attacking);

    if (owner->GetVariant() != 0 && owner->GetHealthPercentage() < 0.33f) {
        xVec3* targetPos = owner->perception.GetPriorityTargetPos();
        if (targetPos) {
            xVec3 dir;
            dir.Sub(*targetPos, *xEntGetPos(owner));
            turn_to_face(&dir, dt, 1000.0f);
        }
    }

    if (((zNPCMelee*)owner)->GetNPCType() == eNPCType_Humanoid && inAnimState(xStrHash("RA_T_AttackOver"), 0.0f, NULL) && !shockwaveDone &&
        owner->model->Anim->Single->Time >= 1.45f) {
        xMat4x3 mat;
        xMat4x3Copy(&mat, (xMat4x3*)&owner->model->Mat[14]);
        xMat4x3Mul(&mat, &mat, (xMat4x3*)owner->model->Mat);
        mat.pos.AddScale(mat.right, -1.2f);
        xMat3x3SMul(&mat, &owner->frame->mat, 0.6f);
        mat.pos.y = owner->frame->mat.pos.y;
        zFXShockwaveStart(&zNPCHammerShockWave, mat.pos, 1.0f);
        ((zNPCMelee*)owner)->EmitShockwaveDecal(mat.pos);
        owner->StartRumble(ezNPCRT_Medium, &mat.pos);
        shockwaveDone = TRUE;
    }

    widget.update((zNPCMelee*)owner, dt);
}

bool zNPCMelee_MeleeAttackToShuffleAndTauntTest(xEnt* owner, behavior* current, behavior*)
{
    if (((zNPCCommon*)owner)->perception.IsPriorityTargetAPlayer() && current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

bool zNPCMelee_MeleeAttackToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    if (current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

bool zNPCMeleeEnterSwitchTest(xEnt* owner, behavior*, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)owner;
    if (npc->leverAction == 1) {
        if (npc->lever->GetState() != eSwitchLeverOn) {
            return true;
        }
    } else if (npc->leverAction == 2) {
        if (npc->lever->GetState() != eSwitchLeverOff) {
            return true;
        }
    }
    return false;
}

bool zNPCMeleeSwitchLeverToCombatIdleTest(xEnt* owner, behavior* current, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)owner;
    zNPCMeleeSwitchLever* switchLever = (zNPCMeleeSwitchLever*)current;
    if (switchLever->state != zNPCMeleeSwitchLever::DONE) {
        if (npc->leverAction == 1) {
            if (npc->lever->GetState() == eSwitchLeverOn) {
                goto done;
            }
        } else if (npc->leverAction == 2) {
            if (npc->lever->GetState() == eSwitchLeverOff) {
                goto done;
            }
        }
        return false;
    }

done:
    if (switchLever->locked) {
        npc->lever->Unlock(npc);
        switchLever->locked = false;
    }
    ((zNPCMelee*)npc)->IgnoreLever();
    return true;
}

void zNPCMeleeSwitchLever::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SW_T_LeverUp", 0, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SW_T_LeverDown", 0, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeSwitchLever::GetLeverMoveToPos(xVec3* pos)
{
    zNPCCommon* npc = owner;
    *pos = *npc->lever->GetLocation();
    xVec3* facing = xEntGetFacingDirection(npc->lever->GetObject());
    xVec3AddScaleMacro(pos, pos, facing, 0.3f);
}

void zNPCMeleeSwitchLever::enterBehavior(const zNPCCommonBehavior*)
{
    zNPCCommon* npc = owner;
    locked = false;

    if (!inAnimState(zANIM_CS_L_Run01, 0.0f, NULL)) {
        setAnimState(zANIM_CS_L_Run01, 0.3f, NULL);
        npc->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    }

    S32 frames;
    owner->GetParameter("GrabSwitchTime", &frames, 9);
    grabSwitchTime = frames / 30.0f;

    xVec3 leverPos = *npc->lever->GetLocation();
    xVec3 pos = *xEntGetPos(npc);
    xVec3 dir;
    dir.Sub(leverPos, pos);
    dir.normalize();

    moveToPos = *npc->lever->GetLocation();
    xEnt* object = npc->lever->GetObject();
    xVec3* facing = xEntGetFacingDirection(object);
    if (dir.dot(*facing) < 0.0f) {
        state = APPROACH;
        xVec3* right = xEntGetRightDirection(object);
        F32 side = dir.dot(*right) >= 0.0f ? -2.0f : 2.0f;
        moveToPos.x += right->x * side;
        moveToPos.y += right->y * side;
        moveToPos.z += right->z * side;
        xVec3AddToMacro(&moveToPos, facing);
    } else {
        state = MOVE_TO_LEVER;
        GetLeverMoveToPos(&moveToPos);
    }
}

void zNPCMeleeSwitchLever::exitBehavior()
{
    zNPCCommon* npc = owner;
    if (locked && npc->lever) {
        npc->lever->Unlock(npc);
        locked = false;
    }
}

void zNPCMeleeSwitchLever::GetLeverFaceDir(xVec3* dir)
{
    *dir = *xEntGetFacingDirection(owner->lever->GetObject());
}

void zNPCMeleeSwitchLever::updateBehavior(F32 dt)
{
    zNPCCommon* npc = owner;
    switch (state) {
    case APPROACH:
        move_to(moveToPos, dt, false, true, true, xsqr(0.4f));
        if (have_arrived()) {
            state = MOVE_TO_LEVER;
            GetLeverMoveToPos(&moveToPos);
        }
        break;
    case MOVE_TO_LEVER:
        move_to(moveToPos, dt, false, true, true, xsqr(0.4f));
        if (have_arrived() && npc->lever->Lock(npc)) {
            locked = true;
            state = PULL;
            if (npc->leverAction == 1) {
                setAnimState("SW_T_LeverDown", 0.3f, NULL);
            } else {
                setAnimState("SW_T_LeverUp", 0.3f, NULL);
            }
        }
        break;
    case PULL: {
        xVec3 dir;
        GetLeverFaceDir(&dir);
        turn_to_face(&dir, dt, -1.0f);
        if (getAnimTime() >= grabSwitchTime) {
            if (npc->leverAction == 1) {
                zEntEvent(npc->lever, eEventOn);
            } else {
                zEntEvent(npc->lever, eEventOff);
            }
            state = FINISH;
        }
        break;
    }
    case FINISH: {
        xVec3 dir;
        GetLeverFaceDir(&dir);
        turn_to_face(&dir, dt, -1.0f);
        if (hasAnimEnded(NULL)) {
            state = DONE;
        }
        break;
    }
    case DONE:
        break;
    }
}

void zNPCMeleeChase::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "CS_L_Run01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeChase::setup()
{
    zNPCMove::setup();
}

void zNPCMeleeChase::enterBehavior(const zNPCCommonBehavior*)
{
    owner->navigation_behavior->reset_stuck();
    anim = zANIM_CS_L_Run01;
    animPending = TRUE;
}

void zNPCMeleeChase::updateBehavior(F32 dt)
{
    if (animPending) {
        setAnimState(anim, 0.3f, NULL);
        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
        animPending = FALSE;
    }

    zNPCCommon* npc = owner;
    xVec3* targetPos = npc->perception.GetPriorityTargetPos();
    if (inAnimState(zANIM_CS_L_Run01, 0.0f, NULL)) {
        if (npc->surroundedValid) {
            npc->surroundedValid = false;
            move_to(npc->surroundedMoveTo, dt, false, true, true, xsqr(0.4f));
        } else if (targetPos) {
            move_to(*targetPos, dt, false, true, true, xsqr(0.4f));
        }
    } else if (targetPos) {
        xVec3 dir;
        dir.Sub(*targetPos, *xEntGetPos(owner));
        turn_to_face(&dir, dt, -1.0f);
    }

    if (targetPos) {
        xVec3 dir;
        dir.Sub(*targetPos, *xEntGetPos(npc));
        dir.normalize();
        xVec3 pos = *targetPos;
        pos.x -= 0.1f * dir.x;
        pos.y -= 0.1f * dir.y;
        pos.z -= 0.1f * dir.z;
        zNPCMgr_SurroundedAdd(npc, &pos);
    }
}

void zNPCMeleeChase::NoEnterCollision(zEntTrigger* trigger)
{
    owner->manager.setBehavior(owner->manager.getWaitNoEnterBehavior());
    ((zNPCMeleeWaitNoEnterVolume*)owner->manager.getWaitNoEnterBehavior())->SetNoEnterVolume(trigger);
}

bool zNPCMelee_ChaseToMeleeAttackTest(xEnt* owner, behavior*, behavior*)
{
    zNPCMelee* npc = (zNPCMelee*)owner;
    if (!npc->CanAttack()) {
        return false;
    }

    F32 dist = npc->DistanceToPriorityTarget();
    if (dist >= 0.0f && dist <= npc->attackDistance2) {
        xEnt* target = npc->perception.GetPriorityTarget();
        if (target == CURPLAYERS[0] || target == CURPLAYERS[1]) {
            if (npc->IsOnScreenAndAlongSideTarget()) {
                return true;
            }
        } else {
            return true;
        }
    }
    return false;
}

bool zNPCMelee_ChaseToShuffleAndTauntTest(xEnt* owner, behavior*, behavior* next)
{
    zNPCMelee* npc = (zNPCMelee*)owner;
    if (!npc->perception.IsPriorityTargetAPlayer()) {
        return false;
    }

    xEnt* target = npc->perception.GetPriorityTarget();
    zPlayer* player = (zPlayer*)target;
    F32 dist = npc->DistanceToPriorityTarget();
    if (dist >= 0.0f && dist <= npc->attackBreakDistance2 && player->RoundRobinIsValid()) {
        ((zNPCMeleeShuffleAndTaunt*)next)->skipWait = true;
        return true;
    }
    return false;
}

void zNPCMeleeReturnToArea::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(zANIM_CS_L_Run01, 0.0f, NULL)) {
        setAnimState(zANIM_CS_L_Run01, 0.3f, NULL);
    }
    owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    owner->navigation_behavior->reset_stuck();
    center = owner->get_instance()->GetMoveRadiusCenter();
}

void zNPCMeleeReturnToArea::updateBehavior(F32 dt)
{
    move_to(center, dt, false, true, true, xsqr(0.4f));
}

void zNPCMeleeReturnToArea::NoEnterCollision(zEntTrigger* trigger)
{
    owner->manager.setBehavior(owner->manager.getWaitNoEnterBehavior());
    ((zNPCMeleeWaitNoEnterVolume*)owner->manager.getWaitNoEnterBehavior())->SetNoEnterVolume(trigger);
}

bool zNPCMelee_ReturnToAreaToWaitInAreaTest(xEnt* owner, behavior*, behavior*)
{
    return !((zNPCCommon*)owner)->OutsideInnerMoveRadius(NULL);
}

void zNPCMeleeWaitInArea::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("BU_T_Alert01"), 0.0f, NULL)) {
        setAnimState(xStrHash("BU_T_Alert01"), 0.3f, NULL);
    }
    owner->SetRandomAnimSpeed(0.8f, 1.2f);
    owner->navigation_behavior->reset_stuck();
    waitTimer = xrand_RandomFloatRange(10.0f, 20.0f);
}

void zNPCMeleeWaitInArea::updateBehavior(F32 dt)
{
    waitTimer -= dt;
    xVec3* targetPos = owner->perception.GetPriorityTargetPos();
    if (targetPos) {
        xVec3 dir;
        dir.Sub(*targetPos, owner->frame->mat.pos);
        turn_to_face(&dir, dt, -1.0f);
    }
}

bool zNPCMelee_WaitInAreaToCombatIdleTest(xEnt* owner, behavior* current, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)owner;
    if (((zNPCMeleeWaitInArea*)current)->waitTimer <= 0.0f) {
        return true;
    }

    xVec3* targetPos = npc->perception.GetPriorityTargetPos();
    if (targetPos && !npc->OutsideMoveRadius(targetPos)) {
        return true;
    }
    return false;
}

void zNPCMeleeRunaway::UpdateMoveDirection()
{
    zNPCCommon* npc = owner;
    xVec3* targetPos = npc->perception.GetPriorityTargetPos();
    if (targetPos) {
        moveDir = *xEntGetPos(npc);
        moveDir.Sub(*targetPos);
        moveDir.normalize();
        if (shuffleBack) {
            moveDir.negate();
        }
    }
}

void zNPCMeleeRunaway::enterBehavior(const zNPCCommonBehavior*)
{
    shuffleBack = true;
    if (shuffleBack) {
        if (!inAnimState(xStrHash("SA_L_ShuffleB"), 0.0f, NULL)) {
            setAnimState(xStrHash("SA_L_ShuffleB"), 0.3f, NULL);
        }
    } else if (!inAnimState(zANIM_CS_L_Run01, 0.0f, NULL)) {
        setAnimState(zANIM_CS_L_Run01, 0.3f, NULL);
    }

    owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    UpdateMoveDirection();
    runTimer = xrand_RandomFloatRange(2.0f, 4.0f);
    owner->navigation_behavior->reset_stuck();
}

void zNPCMeleeRunaway::updateBehavior(F32 dt)
{
    zNPCOneLinerPlayInternal(owner, ezOLT_Retreating);
    UpdateMoveDirection();

    xVec3 pos = *xEntGetPos(owner);
    xVec3 dest;
    xVec3AddScaleMacro(&dest, &pos, &moveDir, 10.0f);
    move_to(dest, dt, false, true, true, xsqr(0.4f));
    runTimer -= dt;
}

void zNPCMeleeRunaway::NoEnterCollision(zEntTrigger* trigger)
{
    owner->manager.setBehavior(owner->manager.getWaitNoEnterBehavior());
    ((zNPCMeleeWaitNoEnterVolume*)owner->manager.getWaitNoEnterBehavior())->SetNoEnterVolume(trigger);
}

bool zNPCMelee_RunawayToRunawayWaitTest(xEnt* owner, behavior* current, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)owner;
    if (((zNPCMeleeRunaway*)current)->runTimer <= 0.0f) {
        return true;
    }
    if (!npc->CanChase()) {
        return false;
    }
    if (npc->OutsideMoveRadius(NULL)) {
        return true;
    }
    if (npc->perception.GetPriorityTarget() && npc->perception.GetPriorityTargetDistance() >= xsqr(15.0f)) {
        return true;
    }
    return false;
}

void zNPCMeleeRunawayWait::enterBehavior(const zNPCCommonBehavior*)
{
    waitTimer = zNPCLevelSpecificGetRunawayWaitTimer();
    if (owner->GetNPCType() == eNPCType_Enforcer) {
        setAnimState("BU_T_Alert01", 0.3f, NULL);
        waitTimer *= 2.0f;
    } else if (xrand_RandomInt32() & 1) {
        setAnimState("SA_L_Taunt1", 0.3f, NULL);
    } else {
        setAnimState("SA_L_Taunt2", 0.3f, NULL);
    }
    owner->SetRandomAnimSpeed(0.95f, 1.05f);
}

void zNPCMeleeRunawayWait::updateBehavior(F32 dt)
{
    waitTimer -= dt;
}

bool zNPCMelee_RunawayWaitToChooseAttackTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCMeleeRunawayWait*)current)->waitTimer <= 0.0f;
}

bool zNPCMelee_ReturnToAreaTest(xEnt* owner, behavior*, behavior*)
{
    if (((zNPCCommon*)owner)->OutsideMoveRadius(NULL)) {
        return true;
    }
    return false;
}

bool zNPCMelee_ProjectileToCombatIdleTest(xEnt* owner, behavior*, behavior*)
{
    return (xEntGetAnimFlags(owner) & 0x4) != 0;
}

static bool sProjDrawCenter;
static bool sProjDrawBounds;
static bool sProjDrawVel;
static bool sProjDrawRotation;
static F32 sProjBlendTime = 0.15f;
static F32 sProjBlendSpeed = 1.0f / sProjBlendTime;
static F32 sProjBounceBouncy = 0.65f;
static F32 sProjBounceTransBouncy = 0.15f;
static F32 sProjFrictionBouncy = 75.0f;
static F32 sProjVelMultiplierBouncy = 1.35f;
static F32 sProjAirResist = 0.02f;
static F32 sProjBounce = 0.25f;
static F32 sProjBounceTrans = 0.3f;
static F32 sProjFriction = 100.0f;
static F32 sProjLimbGrav = 7.5f;
static F32 sProjMaxAngAccel = 10000015.0f;
static F32 sProjMaxAngVel = 15.0f;
static F32 sProjLerpSpeed = 1.0f;
static F32 sProjMinVel2 = xsqr(7.0f);
static F32 sProjMinVelY = 5.0f;
static F32 sProjNPCGravity = 35.0f;
static F32 sProjNPCHeight = 2.0f;
static F32 sProjNPCRadius = 0.45f;
static F32 sProjThrowVelAngle = 0.254f;
static F32 sProjDropVelMag = 5.6f;
static F32 sProjDropVelAngle = 0.464f;
static F32 sProjBoundResetSpeed = 1.0f;
static F32 sProjNPCFallThru = 1.0f;
static zNPCProjectileGrubArc::ArcConfig sNPCProjectileGrubArcBreakCarryConfig = { 1.0f, 1.5f, 0.8f, 1.5f, 10.0f, 0.12f, true, true };

S32 zNPCMeleeProjectile::staticFlags;
xVec3 zNPCMeleeProjectile::rootOffset[2][2];
xQuat zNPCMeleeProjectile::rootQuat[2][2];

U32 zNPCMeleeProjectile::ThrowableCollide(F32&, xEnt*, const xVec3*, const xVec3*, F32, F32, void*)
{
    return 4;
}

void zNPCMeleeProjectile::reset_position(S32 b1, S32 b2, bool checkRay)
{
    xMat4x3Mul((xMat4x3*)owner->model->Mat, (xMat4x3*)owner->model->Mat + 1, (xMat4x3*)owner->model->Mat);

    xMat3x3 ori;
    xQuatToMat(&rootQuat[b1][b2], &ori);
    xMat3x3Mul((xMat3x3*)owner->model->Mat, &ori, (xMat3x3*)owner->model->Mat);

    xVec3 offset;
    xVec3Copy(&offset, &rootOffset[b1][b2]);
    xMat3x3RMulVec(&offset, (xMat3x3*)owner->model->Mat, &offset);
    xVec3AddTo(&((xMat4x3*)owner->model->Mat)->pos, &offset);
    xMat4x3Copy(&owner->frame->mat, (xMat4x3*)owner->model->Mat);

    if (checkRay) {
        ray_check_from_player();
    }

    xVec3Init(&centerVel, 0.0f, 0.0f, 0.0f);
    xVec3Copy(&centerPos, &owner->frame->mat.pos);
    centerPos.AddScale(owner->frame->mat.up, 0.5f * sProjNPCHeight);

    bilinear[0] = b1;
    bilinear[1] = b2;
    owner->model->Anim->Single->BilinearLerp[0] = bilinear[0];
    owner->model->Anim->Single->BilinearLerp[1] = bilinear[1];
    owner->model->Anim->Single->Blend->BilinearLerp[0] = bilinear[0];
    owner->model->Anim->Single->Blend->BilinearLerp[1] = bilinear[1];

    if (b1 == 0 && b2 == 0) {
        centerPos.AddScale(owner->frame->mat.at, -1.0f);
    } else if (b1 == 1 && b2 == 1) {
        centerPos.AddScale(owner->frame->mat.at, 1.0f);
    } else if (b1 == 0 && b2 == 1) {
        centerPos.AddScale(owner->frame->mat.right, -1.0f);
    } else {
        centerPos.AddScale(owner->frame->mat.right, 1.0f);
    }

    flags |= 0x100;
}

void zNPCMeleeProjectile::ray_check_from_player()
{
    xVec3 dir;
    xVec3Sub(&dir, &owner->frame->mat.pos, xBoundCenter(&CURPLAYERS[0]->bound));
    dir.AddScale(owner->frame->mat.up, 0.5f * sProjNPCHeight);

    F32 len = xVec3Length(&dir);
    if (len < EPSILON) {
        return;
    }

    xVec3SMulBy(&dir, 1.0f / len);

    xRay3 ray;
    xCollis rayCollis;
    rayCollis.flags = k_HIT_CALC_BOUND;
    xVec3Copy(&ray.origin, xBoundCenter(&CURPLAYERS[0]->bound));
    xVec3Copy(&ray.dir, &dir);
    ray.max_t = len + sProjNPCRadius;
    ray.min_t = 0.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    if (rayCollis.flags & k_HIT_IT) {
        owner->frame->mat.pos.AddScale(ray.dir, -sProjNPCRadius - (ray.max_t - rayCollis.dist));
    }
    xVec3Copy(&((xMat4x3*)owner->model->Mat)->pos, &owner->frame->mat.pos);
}

void zNPCMeleeProjectile::enterBehavior(const zNPCCommonBehavior*)
{
    frameCount = 0;
    noSplash = FALSE;
    landed = false;

    if (!(flags & 0x100)) {
        xVec3Init(&centerVel, 0.0f, 0.0f, 0.0f);
        xVec3Copy(&centerPos, &owner->frame->mat.pos);
        centerPos.AddScale(owner->frame->mat.up, 0.5f * sProjNPCHeight);
    }
    flags &= ~0x100;

    xVec3Init(&owner->frame->vel, 0.0f, 0.0f, 0.0f);
    angVel = 0.0f;
    xVec3Init(&rotVec, 0.0f, 0.0f, 0.0f);

    if (!inAnimState("PR_L_Flying01", 0.0f, NULL)) {
        setAnimState("PR_L_Flying01", 0.3f, NULL);
    }

    flags |= 0x9;
    behaviorFlags |= zBEHAVIORFLAG_Uninterruptable;
    zNPCDodgeListAdd(owner, NULL);
}

void zNPCMeleeProjectile::exitBehavior()
{
    flags &= ~0xc00;
    owner->chkby |= k_XENT_COLLTYPE_NPC;
    owner->bound_offset.y = default_bound_offset;
    owner->commonFlags.hurtByPlayer = false;

    if (ribbon) {
        zFXRibbonPoolDelete(ribbon);
        ribbon = NULL;
    }

    if (zThrowableSystemFindRunningThrow(owner) != -1) {
        zThrowableSystemDestroy(owner, true);
    }

    owner->perception.ForceCompleteUpdate();
    zNPCDodgeListRemove(owner);

    if (!(flags & 0x20) && owner->get_combat()->currentHitPoints > 0) {
        zEntEvent(owner, owner, eEventNPCFinishedTakingDamage);
    }
}

void zNPCMeleeProjectile::reset()
{
    setup();
    flags &= ~0x61;
    initial_damage();
}

void zNPCMeleeProjectile::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "PR_L_Flying01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PR_T_LandBack01", AnimState_EndStop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PR_T_LandLeft01", AnimState_EndStop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PR_T_LandRight01", AnimState_EndStop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PR_T_LandFront01", AnimState_EndStop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PR_T_Getup01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PR_T_Getup02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "PR_T_Getup03", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "PR_T_Getup01", "BU_T_Alert01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
    xAnimTableNewTransition(table, "PR_T_Getup02", "BU_T_Alert01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
    xAnimTableNewTransition(table, "PR_T_Getup03", "BU_T_Alert01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
}

void zNPCMeleeProjectile::setHurtAndRewardFlags(zCombatDamageInfo& damageInfo)
{
    bool fromPlayer = false;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i] == damageInfo.from) {
            owner->commonFlags.hurtByPlayer = true;
            owner->commonFlags.shouldGivePower = true;
            xEnt* attacker = owner->GetAttackingPlayerEnt();
            if (CURPLAYERS[(i + 1) & 1] == attacker) {
                ((zCommonPlayer*)CURPLAYERS[i])->SavedFriend();
            }
            fromPlayer = true;
        }
    }

    if (!fromPlayer) {
        xBase* source = damageInfo.from;
        if (source && source->baseType == eBaseTypeNPC) {
            if (((zNPCCommon*)source)->commonFlags.hurtByPlayer) {
                owner->commonFlags.hurtByPlayer = true;
                owner->commonFlags.shouldGivePower = true;
            } else {
                owner->commonFlags.hurtByPlayer = false;
                owner->commonFlags.shouldGivePower = false;
            }
        } else {
            owner->commonFlags.hurtByPlayer = false;
            owner->commonFlags.shouldGivePower = false;
        }
    }
}

bool zNPCMeleeProjectile::damage(zCombatDamageInfo& damageInfo)
{
    lastDamageFrom = damageInfo.from;

    if (damageInfo.source != zHS_THROW && zThrowableSystemFindRunningThrow(owner) != -1) {
        zThrowableSystemDestroy(owner, true);
    }

    if (gCheatExtraShrapnel && deathGrndUpFrag && deathGrndUpFrag->initCB) {
        deathGrndUpFrag->initCB(deathGrndUpFrag, owner->model, NULL, &damageInfo.knockback, NULL);
    }

    behavior* current = owner->get_current_behavior();
    zCombat* combat = owner->get_combat();
    if (this == current && damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
        zCombo_Add(0.0f, eComboType_NonDecreasing);
    }

    if (damageInfo.source == zHS_LASERBEAM && deathGrndDnFrag && deathGrndDnFrag->initCB) {
        vel = xVec3::m_Null;
        deathGrndDnFrag->initCB(deathGrndDnFrag, owner->model, NULL, &vel, NULL);
        owner->manager.getCurrentBehavior()->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
        owner->manager.setBehavior(owner->manager.getDeathBehavior());
        return false;
    }

    if (combat->currentHitPoints <= 0) {
        if (!(flags & 0x20)) {
            if (!(flags & 0x1) || (flags & 0x18) != 0x8) {
                zNPC_ForceEffect(owner->model->Anim, "TD_T_HitMelee01");
                setAnimState("PR_L_Flying01", 0.3f, NULL);
            }
            flags &= ~0x18;
            flags |= 0x29;
            setHurtAndRewardFlags(damageInfo);
            if (owner->navigation_behavior) {
                owner->navigation_behavior->remove();
            }
        }
    } else {
        if (!(flags & 0x1) || !(flags & 0x8)) {
            zNPC_ForceEffect(owner->model->Anim, "TD_T_HitMelee01");
            setAnimState("PR_L_Flying01", 0.3f, NULL);
        }
        setHurtAndRewardFlags(damageInfo);
        if (owner->navigation_behavior) {
            owner->navigation_behavior->remove();
        }
        flags &= ~0x18;
        flags |= 0x9;
    }

    owner->chkby &= (U8)~k_XENT_COLLTYPE_NPC;
    xVec3Copy(&vel, &damageInfo.knockback);
    vel.Scale(xrand_RandomFloatRange(0.9f, 1.1f));
    if (vel.y < 10.0f) {
        vel.y = 10.0f;
    }

    if (flags & 0x20) {
        F32 speedAwaySquared = xsqr(vel.x) + xsqr(vel.z);
        if (deathType == eDeathType_Fade) {
            if (damageInfo.source == zHS_THROW) {
                flags |= 0x200;
            } else if ((speedAwaySquared >= xsqr(7.0f) || gCheatExtraShrapnel) && deathGrndUpFrag && deathGrndUpFrag->initCB) {
                deathGrndUpFrag->initCB(deathGrndUpFrag, owner->model, NULL, &vel, NULL);
            }
        }
    }

    if (damageInfo.source != zHS_THROW && hitFrag && hitFrag->initCB) {
        hitFrag->initCB(hitFrag, owner->model, NULL, &vel, NULL);
    }

    if (gCheatBouncyHenchmen) {
        xVec3SMulBy(&vel, sProjVelMultiplierBouncy);
    }

    if (!ribbon) {
        ribbon = initRibbon(zFXRibbonPoolNew());
    }

    return true;
}

bool zNPCMeleeProjectile::systemEvent(xBase*, xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventControlOff:
        if (owner == toParamWidget) {
            flags |= 0x40;
            xVec3Copy(&rotVec, &((xMat4x3*)owner->model->Mat)->pos);
            owner->chkby &= (U8)~k_XENT_COLLTYPE_PC;
        }
        break;
    case eEventControlOn:
        if (owner == toParamWidget) {
            flags &= ~0x40;
            angVel = 0.0f;
            xVec3Init(&rotVec, 0.0f, 0.0f, 0.0f);
            owner->chkby |= k_XENT_COLLTYPE_PC;
            if (toParam) {
                xVec3Init(&vel, toParam[0], toParam[1], toParam[2]);
            } else {
                xVec3Init(&vel, 0.0f, 0.0f, 0.0f);
            }
        }
        break;
    case eEventLaunchNPC:
    {
        pointer_asset* pointer = (pointer_asset*)toParamWidget;
        if (pointer && pointer->valid()) {
            xMat3x3 mat;
            xMat3x3Euler(&mat, DEG2RAD(pointer->yaw), DEG2RAD(pointer->pitch), DEG2RAD(pointer->roll));
            initial_velocity.Scale(mat.at, toParam[0]);
            zCombatDamage(owner, zCombatDamageInfo(CURPLAYERS[0], 1, zHS_THROW, zHT_GENERAL, initial_velocity, xVec3::m_Null, xVec3::m_Null, 0));
        }
        break;
    }
    }
    return false;
}

void zNPCMeleeProjectile::dead()
{
}

void zNPCMeleeProjectile::set_state_landing(const xVec3& world_contact_pos)
{
    landed = true;

    zMeshPosition meshPos;
    meshPos.FindAnyValidAutoY(world_contact_pos, eNPCJumpVolume, false);
    if (meshPos.Valid()) {
        zMeshCircle* circle = owner->navigation_behavior->get_circle();
        zMeshCollisionDepenetrateEnemies(meshPos, circle->radius, meshPos.GetMesh()->GetNearbyCircles(meshPos.GetPoint(), circle->radius, 2.0f, owner, NULL, 0), 0);
    }

    if (!meshPos.Valid()) {
        flags |= 0x20;
        dead();
    }

    flags &= ~0x18;
    flags |= 0x10;
    owner->bound_offset.y = default_bound_offset - sProjBoundShift;
    flags |= 0x800;

    if (!(flags & 0x20)) {
        if (zCombatGetFrom(owner)->currentHitPoints <= 0) {
            flags |= 0x20;
        }

        if (!owner->navigation_behavior) {
            flags |= 0x20;
            dead();
        } else if (!owner->navigation_behavior->add()) {
            flags |= 0x20;
            dead();
        }

        if (flags & 0x20) {
            owner->chkby &= (U8)~k_XENT_COLLTYPE_PC;
            if (owner->navigation_behavior) {
                owner->navigation_behavior->remove();
            }
        }
    }

    if ((flags & 0x20) && deathGrndDnFrag && deathGrndDnFrag->initCB && (xrand_RandomInt32() & 1)) {
        deathGrndDnFrag->initCB(deathGrndDnFrag, owner->model, NULL, &vel, NULL);
        behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
        owner->manager.setBehavior(owner->manager.getDeathBehavior());
        return;
    }

    if ((flags & 0x20) && deathType != eDeathType_Explode) {
        koTimer = koTime;
    } else {
        koTimer = 0.0f;
    }

    zFXRibbonPoolDelete(ribbon);
    ribbon = NULL;

    bool flipYaw = false;
    F32 atY = owner->frame->mat.at.y;
    F32 rightY = owner->frame->mat.right.y;
    if (atY > 0.0f) {
        if (rightY > 0.0f) {
            if (atY < rightY) {
                setAnimState("PR_T_LandRight01", sProjBlendTime, NULL);
            } else {
                setAnimState("PR_T_LandBack01", sProjBlendTime, NULL);
            }
        } else if (atY < -rightY) {
            setAnimState("PR_T_LandLeft01", sProjBlendTime, NULL);
        } else {
            setAnimState("PR_T_LandBack01", sProjBlendTime, NULL);
        }
    } else if (rightY > 0.0f) {
        if (-atY < rightY) {
            setAnimState("PR_T_LandRight01", sProjBlendTime, NULL);
        } else {
            setAnimState("PR_T_LandFront01", sProjBlendTime, NULL);
            flipYaw = true;
        }
    } else if (atY > rightY) {
        setAnimState("PR_T_LandLeft01", sProjBlendTime, NULL);
    } else {
        setAnimState("PR_T_LandFront01", sProjBlendTime, NULL);
        flipYaw = true;
    }

    xMat3x3 newMat;
    xVec3Init(&newMat.up, 0.0f, 1.0f, 0.0f);
    xVec3Init(&newMat.at, -owner->frame->mat.up.x, 0.0f, -owner->frame->mat.up.z);
    F32 len = xVec3Length(&newMat.at);
    if (len < EPSILON) {
        xVec3Copy(&newMat.at, &owner->frame->mat.at);
    } else {
        xVec3SMulBy(&newMat.at, 1.0f / len);
    }
    xVec3Cross(&newMat.right, &newMat.up, &newMat.at);
    if (flipYaw) {
        xVec3Inv(&newMat.right, &newMat.right);
        xVec3Inv(&newMat.at, &newMat.at);
    }

    xQuatFromMat(&blendFromOri, &owner->frame->mat);
    xVec3Copy(&blendFromPos, &owner->frame->mat.pos);
    xQuatFromMat(&blendToOri, &newMat);

    if (!(flags & 0x20) && !owner->inSlowEnemyCollisionVolume) {
        xVec3Copy(&blendToPos, &meshPos.GetPoint());
    } else {
        xVec3Copy(&blendToPos, &world_contact_pos);
    }

    if (sProjBlendTime < EPSILON) {
        sProjBlendSpeed = 1.0f;
        blendFactor = 1.0f;
    } else {
        sProjBlendSpeed = 1.0f / sProjBlendTime;
        blendFactor = 0.0f;
    }
}

bool zNPCMeleeProjectile::runnable(F32 dt)
{
    if ((inAnimState(xStrHash("PR_T_Getup03"), 0.0f, NULL) && !inAnimState(xStrHash("PR_T_Getup03"), dt, NULL)) ||
        (inAnimState(xStrHash("PR_T_Getup02"), 0.0f, NULL) && !inAnimState(xStrHash("PR_T_Getup02"), dt, NULL)) ||
        (inAnimState(xStrHash("PR_T_Getup01"), 0.0f, NULL) && !inAnimState(xStrHash("PR_T_Getup01"), dt, NULL))) {
        flags &= ~0x1;
    }
    return flags & 0x1;
}

void zNPCMeleeProjectile::updateBehavior(F32 dt)
{
    bool hit = false;

    if (!(flags & 0x20) && zCombatGetFrom(owner)->currentHitPoints <= 0) {
        flags |= 0x220;
        if (owner->navigation_behavior) {
            owner->navigation_behavior->remove();
        }
    }

    if (flags & 0x20) {
        zNPCOneLinerPlayInternal(owner, ezOLT_Defeated);
    } else {
        zNPCOneLinerPlayInternal(owner, ezOLT_TakingDamage);
    }

    if (dustTime > 0.0f) {
        zFX::light_dust::emit(dustPos, dustNormal, dustEmitRemaining, g_O3, dt, &sNPCMeleeLightDustConfig);
        dustTime -= dt;
    }

    xSweptSphere sws;

    if (flags & 0x400) {
        F32 diff = default_bound_offset - owner->bound_offset.y;
        owner->bound_offset.y += CLAMP(diff, -sProjBoundResetSpeed * dt, sProjBoundResetSpeed * dt);
        if (default_bound_offset == owner->bound_offset.y ||
            (default_bound_offset != owner->bound_offset.y && xeq(default_bound_offset / owner->bound_offset.y, 1.0f, EPSILON))) {
            owner->bound_offset.y = default_bound_offset;
            flags &= ~0xc00;
        }
    }

    owner->frame->mode &= ~0x6;
    owner->frame->mode |= 0x1;

    if ((inAnimState(xStrHash("PR_T_Getup03"), 0.0f, NULL) && !inAnimState(xStrHash("PR_T_Getup03"), dt, NULL)) ||
        (inAnimState(xStrHash("PR_T_Getup02"), 0.0f, NULL) && !inAnimState(xStrHash("PR_T_Getup02"), dt, NULL)) ||
        (inAnimState(xStrHash("PR_T_Getup01"), 0.0f, NULL) && !inAnimState(xStrHash("PR_T_Getup01"), dt, NULL))) {
        behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
    }

    if ((flags & 0x18) == 0x10) {
        if (!(flags & 0x80)) {
            if (owner->model->Anim->Single->CurrentSpeed < EPSILON) {
                flags |= 0x80;
            }
        } else {
            koTimer -= dt;
            if (koTimer <= 0.0f) {
                if (flags & 0x20) {
                    if (deathType == eDeathType_Explode && deathGrndUpFrag && deathGrndUpFrag->initCB) {
                        vel = xVec3::m_Null;
                        deathGrndUpFrag->initCB(deathGrndUpFrag, owner->model, NULL, &vel, NULL);
                    }
                    behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
                    owner->manager.setBehavior(owner->manager.getDeathBehavior());
                    return;
                }

                if (inAnimState(xStrHash("PR_T_LandFront01"), 0.0f, NULL)) {
                    flags |= 0x400;
                    setAnimState(xStrHash("PR_T_Getup03"), 0.3f, NULL);
                    owner->SetRandomAnimSpeed(0.8f, 1.2f);
                } else if (xrand_RandomInt32() & 1) {
                    flags |= 0x400;
                    setAnimState(xStrHash("PR_T_Getup01"), 0.3f, NULL);
                    owner->SetRandomAnimSpeed(0.8f, 1.2f);
                } else {
                    flags |= 0x400;
                    setAnimState(xStrHash("PR_T_Getup02"), 0.3f, NULL);
                    owner->SetRandomAnimSpeed(0.8f, 1.2f);
                }
                flags &= ~0x80;
            } else if (flags & 0x20) {
                F32 percent = koTimer / koTime;
                owner->set_shadow_strength(percent);
                for (xModelInstance* it = owner->model; it; it = it->Next) {
                    it->Alpha = percent;
                    it->BlueMultiplier = percent;
                    it->RedMultiplier = percent;
                    it->GreenMultiplier = percent;
                    it->Scale.x = 1.0f;
                    it->Scale.y = percent;
                    it->Scale.z = 1.0f;
                    it->Flags |= ModelInstance_ExternalColor;
                    it->Pipe.Flags |= ePIPEZBUFFER_ZFIRST | eBRIGHT;
                }
            }
        }

        if (blendFactor >= 1.0f) {
            return;
        }

        blendFactor += sProjBlendSpeed * dt;
        if (blendFactor >= 1.0f) {
            xQuatToMat(&blendToOri, &owner->frame->mat);
            xVec3Copy(&owner->frame->mat.pos, &blendToPos);
        } else {
            xQuat ori;
            xQuatSlerp(&ori, &blendFromOri, &blendToOri, blendFactor);
            xQuatToMat(&ori, &owner->frame->mat);
            xVec3SMul(&owner->frame->mat.pos, &blendFromPos, 1.0f - blendFactor);
            owner->frame->mat.pos.AddScale(blendToPos, blendFactor);
        }
        return;
    }

    if (ribbon) {
        xMat4x3 boneInWorld;
        xMat4x3Mul(&boneInWorld, (xMat4x3*)owner->model->Mat + (waistBone + 1), (xMat4x3*)owner->model->Mat);
        ribbon->insert(boneInWorld.pos, boneInWorld.right, 1.0f, 1.0f, 0);
    }

    vel.y -= sProjNPCGravity * dt;

    F32 timeLeft = dt;
    S32 numIter = 0, rc, hitAnything = FALSE;

    xVec3 pos[2];
    xVec3Copy(&pos[0], &owner->frame->mat.pos);
    pos[0].AddScale(owner->frame->mat.up, 0.5f * sProjNPCHeight);
    xVec3Copy(&pos[1], &pos[0]);
    pos[1].AddScale(vel, dt);

    S32 damage = 15, powerMult = -1;
    bool notThrown = false;
    xSweptSphere hitSws;
    zHitTarget hitTarget = zHT_GENERAL;
    F32 impactSpeed, normComp;

    while (timeLeft > 0.0f && numIter < 3) {
        memset(&sws, 0, sizeof(sws));

        S32 throwIndex = zThrowableSystemFindRunningThrow(owner);
        if (throwIndex == -1) {
            xSweptSpherePrepare(&sws, &pos[0], &pos[1], sProjNPCRadius, 1);
            notThrown = true;
        } else {
            zNPCCommon* npc = owner;
            *npc->GetOldBound() = npc->bound;
            xVec3 curPos;
            zThrowableSystemSweptSpherePrepare(throwIndex, sws, dt, curPos, 1, 0);
        }

        xVec3 diff;
        diff.Sub(sws.end, sws.start);
        if (diff.length2() / xsqr(dt) > xsqr(10.0f)) {
            owner->commonFlags.noDamageSmoke = true;
        }

        U8 npcInvisibleCollisionHack;
        if (flags & 0x40) {
            npcInvisibleCollisionHack = CURPLAYERS.GetMrI()->chkby;
            CURPLAYERS.GetMrI()->chkby = k_XENT_COLLTYPE_NONE;
        }

        U32 previousFlags = xClumpColl_SetFilterFlags(0, 12, 12);
        rc = xSweptSphereToNPC(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_NPC) |
             (xNPCSweptSphereToStatDyn(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_NPC, 0, false) |
              xSweptSphereToEnv(&sws, xglobals->sceneCur->env));
        if (rc && zGooIs((xEnt*)sws.optr)) {
            rc = 0;
            if (!noSplash) {
                zSplashEmit(splashType, sws.worldContact);
            }
        }
        xClumpColl_RestoreFilterFlags(previousFlags);

        if (flags & 0x40) {
            CURPLAYERS.GetMrI()->chkby = npcInvisibleCollisionHack;
        }

        if (!rc) {
            if (!hit) {
                frameCount = 0;
            }
            timeLeft = -1.0f;
        } else {
            if (throwIndex != -1) {
                zThrowableSystemDestroy(owner, true);
            }

            if (!hit) {
                hit = true;
                frameCount++;
            }

            if (frameCount > 9) {
                if (deathWallFrag && deathWallFrag->initCB) {
                    vel = xVec3::m_Null;
                    xVec3Copy(&((xMat4x3*)owner->model->Mat)->pos, &owner->frame->mat.pos);
                    if (deathWallFrag) {
                        deathWallFrag->initCB(deathWallFrag, owner->model, NULL, &vel, NULL);
                    }
                }
                behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
                owner->manager.setBehavior(owner->manager.getDeathBehavior());
                return;
            }

            if (throwIndex != -1) {
                flags &= ~0x40;
                xVec3ScaleC(vel, vel, 0.15f);
                powerMult = ((zCommonPlayer*)CURPLAYERS.GetMrI())->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance);
            }

            hitAnything = TRUE;
            xSweptSphereGetResults(&sws);

            xEnt* hitEnt = (xEnt*)sws.optr;
            if (hitEnt && hitEnt->model && hitEnt->model->Surf) {
                zSurfAssetIN* surf = ((zSurfaceProps*)hitEnt->model->Surf->moprops)->asset;
                if (surf->damage_amount > 0 && surf->damage_type == zHS_FIRE) {
                    owner->manager.setBehavior(owner->manager.getDeathBehavior());
                    return;
                }
                if (surf->swimmable_surface) {
                    owner->manager.setBehavior(owner->manager.getDeathBehavior());
                    zSplashEmit(0, sws.worldContact);
                    return;
                }
            }

            normComp = xVec3Dot(&sws.worldNormal, &vel);
            impactSpeed = normComp;
            vel.AddScale(sws.worldNormal, -normComp);
            F32 len = xVec3Length(&vel);
            F32 transferComp = 0.0f;
            S32 isNPC = 0;

            if (hitEnt) {
                xVec3 hitVel;
                xVec3SMul(&hitVel, &sws.worldNormal, normComp);

                if (damageToDo > 0) {
                    damage = damageToDo;
                    damageToDo = 0;
                }
                if (hitEnt->baseType == eBaseTypePlayer) {
                    damage = 0;
                }
                if (throwIndex != -1) {
                    switch (powerMult) {
                    case ezCommonPlayerUpgradeLevel_Normal:
                        break;
                    case ezCommonPlayerUpgradeLevel_Level1:
                        damage = 1.5f * damage;
                        break;
                    case ezCommonPlayerUpgradeLevel_Level2:
                        damage *= 2;
                        break;
                    }
                }

                hitTarget = (zHitTarget)zCombatGetHitTarget(owner, hitEnt);
                hitSws = sws;

                if (zCombatGetFrom(owner)->currentHitPoints > 0 || throwIndex == -1 || powerMult != ezCommonPlayerUpgradeLevel_Level2) {
                    zCombatDamage(hitEnt, zCombatDamageInfo(lastDamageFrom, damage, throwIndex != -1 ? zHS_THROW : zHS_PROJECTILE, hitTarget, hitVel, sws.worldContact, xVec3::m_Null, 0));
                }

                if (hitEnt->baseType == eBaseTypeNPC) {
                    isNPC = 1;
                    normComp *= -sProjNPCFallThru;
                }
            } else {
                dustTime = 0.15f;
                xVec3Copy(&dustPos, &sws.worldContact);
                xVec3Copy(&dustNormal, &sws.worldNormal);
            }

            if (len > EPSILON) {
                F32 newParComp;
                if (gCheatBouncyHenchmen) {
                    newParComp = len - sProjFrictionBouncy * dt;
                } else {
                    newParComp = len - sProjFriction * dt;
                }
                if (newParComp < 0.0f) {
                    newParComp = 0.0f;
                }
                if (gCheatBouncyHenchmen) {
                    transferComp = newParComp * sProjBounceTransBouncy;
                } else {
                    transferComp = newParComp * sProjBounceTrans;
                }
                newParComp -= transferComp;
                xVec3SMulBy(&vel, newParComp / len);
            }

            if (gCheatBouncyHenchmen) {
                vel.AddScale(sws.worldNormal, -normComp * sProjBounceBouncy + transferComp);
            } else {
                vel.AddScale(sws.worldNormal, -normComp * sProjBounce + transferComp);
            }

            if (gCheatExtraShrapnel && deathGrndUpFrag && deathGrndUpFrag->initCB) {
                deathGrndUpFrag->initCB(deathGrndUpFrag, owner->model, NULL, &vel, NULL);
            }

            if (sws.curdist > sws.dist - EPSILON) {
                timeLeft = -1.0f;
                xVec3Copy(&pos[1], &sws.worldPos);
            } else {
                if (flags & 0x200) {
                    owner->imminent_death();
                }

                if (!isNPC && sws.worldNormal.y > M_SQRT1_2 &&
                    (xVec3Length2(&vel) < sProjMinVel2 || vel.y < sProjMinVelY)) {
                    set_state_landing(sws.worldContact);
                    return;
                }

                timeLeft *= 1.0f - sws.curdist / sws.dist;
                xVec3Copy(&pos[0], &sws.worldPos);
                xVec3Copy(&pos[1], &pos[0]);
                pos[1].AddScale(vel, timeLeft);
                flags &= ~0x200;
            }
            numIter++;
        }
    }

    if (numIter == 3) {
        set_state_landing(sws.worldContact);
    }

    xVec3Copy(&owner->frame->mat.pos, &pos[1]);
    owner->frame->mat.pos.AddScale(owner->frame->mat.up, 0.5f * -sProjNPCHeight);

    if (zCombatGetFrom(owner)->currentHitPoints <= 0 && hitAnything && deathWallFrag && deathWallFrag->initCB &&
        (xrand_RandomRange(1, 3) == 1 || notThrown)) {
        vel = xVec3::m_Null;
        xVec3Copy(&((xMat4x3*)owner->model->Mat)->pos, &owner->frame->mat.pos);
        if (deathWallFrag) {
            deathWallFrag->initCB(deathWallFrag, owner->model, NULL, &vel, NULL);
        }
        behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
        owner->manager.setBehavior(owner->manager.getDeathBehavior());
        if (powerMult == ezCommonPlayerUpgradeLevel_Level2 && notThrown) {
            impactSpeed = xabs(impactSpeed);
            sphere_damage(CURPLAYERS.GetMrI(), hitSws.worldContact, 3.0f, 0, damage, impactSpeed, 0.0f, zHS_THROW, hitTarget);
            zFXShockwaveStart(&biggestThrowShockwaveConfig, hitSws.worldContact, 3.0f, false);
        }
        return;
    }

    F32 speed = xVec3Length(&vel);
    xVec3 velDir;
    xVec3Copy(&velDir, &vel);
    if (speed > EPSILON) {
        xVec3SMulBy(&velDir, 1.0f / speed);
    }

    xVec3 velFlat;
    xVec3Copy(&velFlat, &vel);
    velFlat.AddScale(owner->frame->mat.up, -xVec3Dot(&owner->frame->mat.up, &velFlat));

    xVec3 cross;
    F32 ang;
    F32 flatLen = xVec3Length(&velFlat);
    if (flatLen < EPSILON) {
        xVec3Copy(&cross, &owner->frame->mat.right);
        ang = M_PI_2;
    } else {
        xVec3SMulBy(&velFlat, 1.0f / flatLen);
        xVec3Cross(&cross, &velFlat, &velDir);
        ang = xasin(xVec3Normalize(&cross, &cross));
    }

    if (xVec3Dot(&cross, &rotVec) < 0.0f) {
        xVec3Inv(&cross, &cross);
        ang = -ang;
    }

    F32 maxAngVel = dt * (angVel + sProjMaxAngAccel * dt);
    F32 minAngVel = dt * (angVel - sProjMaxAngAccel * dt);
    if (ang > maxAngVel) {
        ang = maxAngVel;
    }
    if (ang < minAngVel) {
        ang = minAngVel;
    }

    F32 maxAng = sProjMaxAngVel * dt;
    if (ang > maxAng) {
        ang = maxAng;
    }
    if (ang < -maxAng) {
        ang = -maxAng;
    }

    xMat3x3 rot;
    xMat3x3Rot(&rot, &cross, ang);
    angVel = ang / dt;
    if (angVel < 0.0f) {
        angVel = -angVel;
    }
    xVec3Copy(&rotVec, &cross);

    xVec3 center;
    xVec3Copy(&center, &owner->frame->mat.pos);
    center.AddScale(owner->frame->mat.up, 0.5f * sProjNPCHeight);

    if (sProjDrawBounds) {
        xDrawSetColor(g_RED);
        xDrawSphere(&center, sProjNPCRadius);
    }
    if (sProjDrawVel) {
        xDrawSetColor(g_BLUE);
        xDrawArrow(&center, &vel, false, 1.0f);
    }
    if (sProjDrawRotation) {
        xDrawSetColor(g_BLUE);
        xDrawArrow(&center, &rotVec, false, angVel);
    }

    xMat3x3Mul(&owner->frame->mat, &owner->frame->mat, &rot);
    center.AddScale(owner->frame->mat.up, 0.5f * -sProjNPCHeight);
    xVec3Copy(&owner->frame->mat.pos, &center);

    if (!(flags & 0x2)) {
        xVec3 axis[2];
        xVec3SMul(&axis[0], &owner->frame->mat.at, -M_SQRT1_2);
        axis[0].AddScale(owner->frame->mat.right, -M_SQRT1_2);
        xVec3SMul(&axis[1], &owner->frame->mat.at, -M_SQRT1_2);
        axis[1].AddScale(owner->frame->mat.right, M_SQRT1_2);

        xVec3 oldCenter;
        xVec3Copy(&oldCenter, &centerPos);
        centerVel.y -= sProjLimbGrav * dt;
        centerPos.AddScale(centerVel, dt * (1.0f - sProjAirResist));

        xVec3 offset;
        xVec3Sub(&offset, &centerPos, &owner->frame->mat.pos);
        offset.AddScale(owner->frame->mat.up, 0.5f * -sProjNPCHeight);

        F32 offsetLen = xVec3Length(&offset);
        if (offsetLen > 1.0f) {
            xVec3SMulBy(&offset, 1.0f / offsetLen);
            xVec3Add(&centerPos, &offset, &owner->frame->mat.pos);
            centerPos.AddScale(owner->frame->mat.up, 0.5f * sProjNPCHeight);
        }

        xVec3Sub(&centerVel, &centerPos, &oldCenter);
        xVec3SMulBy(&centerVel, 1.0f / dt);

        if (sProjDrawCenter) {
            xDrawSetColor(g_BLUE);
            xDrawSphere(&centerPos, sProjNPCRadius);
        }

        bilinear[0] = -0.5f * xVec3Dot(&offset, &axis[0]) + 0.5f;
        bilinear[1] = -0.5f * xVec3Dot(&offset, &axis[1]) + 0.5f;
    }

    F32 lerpDiff = bilinear[0] - owner->model->Anim->Single->BilinearLerp[0];
    if (lerpDiff < -sProjLerpSpeed * dt) {
        lerpDiff = -sProjLerpSpeed * dt;
    }
    if (lerpDiff > sProjLerpSpeed * dt) {
        lerpDiff = sProjLerpSpeed * dt;
    }
    owner->model->Anim->Single->BilinearLerp[0] += lerpDiff;
    owner->model->Anim->Single->Blend->BilinearLerp[0] = owner->model->Anim->Single->BilinearLerp[0];

    lerpDiff = bilinear[1] - owner->model->Anim->Single->BilinearLerp[1];
    if (lerpDiff < -sProjLerpSpeed * dt) {
        lerpDiff = -sProjLerpSpeed * dt;
    }
    if (lerpDiff > sProjLerpSpeed * dt) {
        lerpDiff = sProjLerpSpeed * dt;
    }
    owner->model->Anim->Single->BilinearLerp[1] += lerpDiff;
    owner->model->Anim->Single->Blend->BilinearLerp[1] = owner->model->Anim->Single->BilinearLerp[1];
}

void zNPCMeleeProjectile::setup()
{
    move::setup();
    splashType = zSplashFindType("Default Splash");
    noSplash = FALSE;
    dustEmitRemaining = 0.0f;
    dustTime = 0.0f;
    flags = 0;

    const char* shrapnelName;
    owner->GetParameter("DeathGrndUpShrapnel", &shrapnelName, "");
    if (strcmp(shrapnelName, "") != 0) {
        deathGrndUpFrag = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
    } else {
        deathGrndUpFrag = NULL;
    }

    owner->GetParameter("DeathGrndDnShrapnel", &shrapnelName, "");
    if (strcmp(shrapnelName, "") != 0) {
        deathGrndDnFrag = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
    } else {
        deathGrndDnFrag = NULL;
    }

    owner->GetParameter("DeathWallShrapnel", &shrapnelName, "");
    if (strcmp(shrapnelName, "") != 0) {
        deathWallFrag = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
    } else {
        deathWallFrag = NULL;
    }

    owner->GetParameter("HitProjectileShrapnel", &shrapnelName, "");
    if (strcmp(shrapnelName, "") != 0) {
        hitFrag = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
    } else {
        hitFrag = NULL;
    }

    owner->GetParameter("KOTime", &koTime, 1.0f);

    bool explode;
    owner->GetParameter("Explode", &explode, false);
    if (explode) {
        deathType = eDeathType_Explode;
    } else {
        deathType = eDeathType_Fade;
    }

    waistBone = 2;

    if (!(staticFlags & 0x1)) {
        xAnimState* astate = xAnimTableGetState(owner->model->Anim->Table, "PR_L_Flying01");
        for (S32 i = 0; i < 2; i++) {
            for (S32 j = 0; j < 2; j++) {
                F32 lerps[2];
                lerps[0] = i;
                lerps[1] = j;
                xVec3 tranArray[64];
                xQuat quatArray[64];
                xAnimFileEval(astate->Data, 0.0f, lerps, 0, tranArray, quatArray, NULL);
                xQuatCopy(&rootQuat[i][j], &quatArray[1]);
                xVec3Inv(&rootOffset[i][j], &tranArray[1]);
            }
        }
        staticFlags |= 0x1;
    }

    default_bound_offset = owner->bound_offset.y;

    const char* pointer_name;
    owner->GetParameter("InitialDirection", &pointer_name, "");
    U32 pointer_id = xStrHash(pointer_name);
    pointer_asset* pointer = pointer_id ? (pointer_asset*)xSTFindAsset(pointer_id) : NULL;
    if (pointer && pointer->valid()) {
        xMat3x3 mat;
        xMat3x3Euler(&mat, DEG2RAD(pointer->yaw), DEG2RAD(pointer->pitch), DEG2RAD(pointer->roll));
        F32 speed;
        owner->GetParameter("InitialSpeed", &speed, 20.0f);
        initial_velocity.Scale(mat.at, speed);
        flags |= 0x1000;
    } else {
        flags &= ~0x1000;
    }

    biggestThrowShockwaveConfig.maxTime = 0.5f;
    biggestThrowShockwaveConfig.maxScale.assign(1.0f);
    biggestThrowShockwaveConfig.modelFile = xModelFindAtomic(HASH_fx_nuke_bob_shock);
    biggestThrowShockwaveConfig.surface = NULL;
}

void zNPCMeleeProjectile::initial_damage()
{
    if (flags & 0x1000) {
        zCombatDamage(owner, zCombatDamageInfo(CURPLAYERS[0], 1, zHS_THROW, zHT_GENERAL, initial_velocity, xVec3::m_Null, xVec3::m_Null, 0));
    }
}

U32 zNPCMeleeCarry::IsThrowBeginning(xAnimTransition*, xAnimSingle*)
{
    if (xStrHash("CarryThrow01") == player->model->Anim->Single->State->ID) {
        return TRUE;
    }
    return FALSE;
}

U32 zNPCMeleeCarry::IsPlayerWalking(xAnimTransition*, xAnimSingle*)
{
    return ((zCommonPlayer*)player)->GetSpeed() != 0;
}

U32 zNPCMeleeCarry::IsPlayerStopped(xAnimTransition*, xAnimSingle*)
{
    return ((zCommonPlayer*)player)->GetSpeed() == 0;
}

void zNPCMeleeCarry::ThrowDone()
{
    zNPCCommon* npc = owner;
    zNPCMeleeProjectile* throwState = (zNPCMeleeProjectile*)npc->manager.getThrowBehavior();
    npc->manager.getCarryBehavior();
    throwState->damage(damageInfo);
    npc->manager.setBehavior(throwState);
    npc->SetProjectileExtControl(true);
    throwState->reset_position(1, 1, true);
    npc->chkby |= k_XENT_COLLTYPE_PC;
    npc->penby |= k_XENT_COLLTYPE_PC;
}

void zNPCMeleeCarry::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "CA_T_CarryPickup01", AnimState_EndTransition, 0x20, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "CA_L_CarryIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "CA_L_CarryWalk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "CA_T_CarryThrow01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewTransition(table, "CA_T_CarryPickup01", "CA_L_CarryIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
    xAnimTableNewTransition(table, "CA_L_CarryIdle01", "CA_L_CarryWalk01", anIsPlayerWalking, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
    xAnimTableNewTransition(table, "CA_L_CarryWalk01", "CA_L_CarryIdle01", anIsPlayerStopped, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
    xAnimTableNewTransition(table, "CA_L_CarryIdle01", "CA_T_CarryThrow01", anIsThrowBeginning, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
    xAnimTableNewTransition(table, "CA_L_CarryWalk01", "CA_T_CarryThrow01", anIsThrowBeginning, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f, NULL);
}

bool zNPCMeleeCarry::runnable(F32)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        switch (CURPLAYERS[i]->brain_id) {
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
            if (CURPLAYERS[i]->GetCarriedEntity() == owner || entered) {
                player = CURPLAYERS[i];
                return true;
            }
            break;
        }
    }
    return false;
}

void zNPCMeleeCarry::enterBehavior(const zNPCCommonBehavior*)
{
    behaviorFlags |= zBEHAVIORFLAG_Uninterruptable;
    carryTime = 0.0f;
    arcEmitTimer = 0.0f;
    entered = true;
    setAnimState("CA_T_CarryPickup01", 0.3f, NULL);
    damageInfo.source = zHS_THROW;
    xMat3x3RMulVec(&prevCenter, (xMat3x3*)owner->model->Mat, &((xMat4x3*)owner->model->Mat)[4].pos);
    xVec3AddTo(&prevCenter, &((xMat4x3*)owner->model->Mat)->pos);
    if (owner->navigation_behavior) {
        owner->navigation_behavior->remove();
    }
    throwTarget = NULL;
}

void zNPCMeleeCarry::exitBehavior()
{
    entered = false;
    if (player) {
        ((zCommonPlayer*)player)->BreakGrab();
    }
}

void zNPCMeleeCarry::updateBehavior(F32 dt)
{
    zCombat* combat = player->GetCombat();
    if (carryTime < 4.5f && carryTime + dt > 4.5f) {
        zNPCProjectileGrubArc::Emit(arcEmitTimer, &sNPCProjectileGrubArcBreakCarryConfig, owner->model);
        owner->StartRumble(owner->GetGenericRumbleType(), NULL);
    }
    carryTime += dt;
    zNPCOneLinerPlayInternal(owner, ezOLT_PickedUp);
}

bool zNPCMeleeCarry::ShouldEscapeGrab()
{
    if (xStrHash("CarryThrow01") == player->model->Anim->Single->State->ID) {
        return false;
    }
    return carryTime > 5.0f;
}

bool zNPCMeleeCarry::systemEvent(xBase*, xBase*, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventThrown:
        if (entered) {
            behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            bool use_bullet_time = false, use_bullet_cam = false;
            owner->GetParameter("BulletTime", &use_bullet_time, false);
            owner->GetParameter("BulletTimeCam", &use_bullet_cam, false);
            if (toParamWidget) {
                throwTarget = (xEnt*)toParamWidget;
            } else {
                throwTarget = NULL;
            }
            ThrowDone();
        }
        break;
    case eEventDrop:
        if (entered) {
            behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            zPlayer* player = this->player;
            zNPCCommon* npc = owner;
            zNPCMeleeCarry* bhvr = (zNPCMeleeCarry*)npc->manager.getCarryBehavior();

            xVec3 hitVel;
            xVec3Sub(&hitVel, &bhvr->prevCenter, &((xMat4x3*)player->model->Mat)->pos);
            hitVel.y = 0.0f;
            F32 len = xVec3Length(&hitVel);
            F32 atVel = sProjDropVelMag * icos(sProjDropVelAngle);
            F32 upVel = sProjDropVelMag * isin(sProjDropVelAngle);
            xVec3SMulBy(&hitVel, atVel / len);
            hitVel.y += upVel;

            zCombatDamageInfo info = zCombatDamageInfo(player, 0, zHS_THROW, zHT_GENERAL, hitVel, xVec3::m_Null, xVec3::m_Null, 0);
            npc->manager.getThrowBehavior()->damage(info);
            npc->manager.setBehavior(npc->manager.getThrowBehavior());
            ((zNPCMeleeProjectile*)npc->manager.getThrowBehavior())->reset_position(1, 1, false);
            npc->chkby |= k_XENT_COLLTYPE_PC;
            npc->penby |= k_XENT_COLLTYPE_PC;
            return false;
        }
        break;
    }
    return false;
}

bool zNPCMeleeCarry::damage(zCombatDamageInfo& damageInfo)
{
    this->damageInfo = damageInfo;
    return true;
}

U32 zNPCMeleeFrozenCarry::ThrowableDestroy(void*, bool)
{
    behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
    Shatter(CURPLAYERS.GetMrI());
    return 0;
}

U32 zNPCMeleeFrozenCarry::ThrowDone(xAnimTransition*, xAnimSingle*)
{
    zNPCCommon* npc = owner;
    npc->manager.getFrozenThrowBehavior();
    zNPCMeleeFrozenCarry* bhvr = (zNPCMeleeFrozenCarry*)npc->manager.getFrozenCarryBehavior();

    F32 angle;
    xVec3 hitVel;
    if (bhvr->throwTarget) {
        angle = zThrowableSystemGetLaunchPointAngle(player, npc, bhvr->throwTarget, xBoundCenter(&bhvr->throwTarget->bound), &g_O3);
        xVec3Sub(&hitVel, xBoundCenter(&bhvr->throwTarget->bound), &((xMat4x3*)npc->model->Mat)->pos);
        hitVel.y = 0.0f;
        xVec3Normalize(&hitVel, &hitVel);
        bhvr->throwTarget = NULL;
    } else {
        angle = sProjThrowVelAngle;
        xVec3Copy(&hitVel, &((xMat4x3*)player->model->Mat)->at);
    }

    F32 vel = zThrowableSystemGetLaunchVelocity(npc);
    F32 atVel = vel * icos(angle);
    F32 upVel = vel * isin(angle);
    xVec3SMulBy(&hitVel, atVel);
    hitVel.y += upVel;

    zCombatDamageInfo info = zCombatDamageInfo(player, zCombatGetFrom(npc)->currentHitPoints, zHS_THROW, zHT_GENERAL, hitVel, xVec3::m_Null, xVec3::m_Null, 0);
    npc->manager.getFrozenThrowBehavior()->damage(info);
    npc->manager.setBehavior(npc->manager.getFrozenThrowBehavior());
    npc->chkby |= k_XENT_COLLTYPE_PC;
    npc->penby |= k_XENT_COLLTYPE_PC;
    return 0;
}

void zNPCMeleeFrozenCarry::create_anim_table(xAnimTable*)
{
}

void zNPCMeleeFrozenCarry::setup()
{
    zNPCMeleeFrozenBaseClass::setup();
    crackShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_thaw"));
}

bool zNPCMeleeFrozenCarry::runnable(F32)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        switch (CURPLAYERS[i]->brain_id) {
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
            if (CURPLAYERS[i]->GetCarriedEntity() == owner || entered) {
                player = CURPLAYERS[i];
                return true;
            }
            break;
        }
    }
    return false;
}

static void PickFreezeCycle(zNPCCommonBehavior* bhvr, zNPCCommon* npc)
{
    static S32 curPick = -1;

    if (!bhvr->inAnimState(xStrHash("FR_T_Cycle01"), 0.0f, NULL) &&
        !bhvr->inAnimState(xStrHash("FR_T_Cycle02"), 0.0f, NULL) &&
        !bhvr->inAnimState(xStrHash("FR_T_Cycle03"), 0.0f, NULL)) {
        zFXFreezeNPC::Freeze(npc, 0.0f, npc->GetNPCIceType());

        S32 pick;
        do {
            pick = xrand_RandomRange(0, 2) % 3;
        } while (pick == curPick);
        curPick = pick;

        switch (pick) {
        case 0:
            bhvr->setAnimState("FR_T_Cycle01", 0.5f, NULL);
            break;
        case 1:
            bhvr->setAnimState("FR_T_Cycle02", 0.5f, NULL);
            break;
        case 2:
        default:
            bhvr->setAnimState("FR_T_Cycle03", 0.5f, NULL);
            break;
        }
    }
}

void zNPCMeleeFrozenCarry::enterBehavior(const zNPCCommonBehavior*)
{
    behaviorFlags |= zBEHAVIORFLAG_Uninterruptable;
    carryTime = 0.0f;
    grabAnimDone = false;
    PickFreezeCycle(this, owner);
    entered = true;
    xMat3x3RMulVec(&prevCenter, (xMat3x3*)owner->model->Mat, &((xMat4x3*)owner->model->Mat)[4].pos);
    xVec3AddTo(&prevCenter, &((xMat4x3*)owner->model->Mat)->pos);
    if (owner->navigation_behavior) {
        owner->navigation_behavior->remove();
    }
    throwTarget = NULL;
}

void zNPCMeleeFrozenCarry::exitBehavior()
{
    entered = false;
    if (player) {
        ((zCommonPlayer*)player)->BreakGrab();
    }
}

void zNPCMeleeFrozenCarry::updateBehavior(F32 dt)
{
    zCombat* combat = player->GetCombat();
    carryTime += dt;
    if (10.0f - carryTime < 1.0f && crackShrapnel) {
        crackShrapnel->initCB(crackShrapnel, owner->model, NULL, NULL, NULL);
    }
    if (!grabAnimDone && xStrHash("CarryThrowBegin02") == player->model->Anim->Single->State->ID) {
        grabAnimDone = true;
    }
}

bool zNPCMeleeFrozenCarry::ShouldEscapeGrab()
{
    if (xStrHash("CarryThrow01") == player->model->Anim->Single->State->ID) {
        return false;
    }
    return carryTime > 10.0f;
}

U32 zNPCMeleeFrozenCarry::ThrowableCollide(F32& blastRadius, xEnt*, const xVec3* point, const xVec3* vel, F32 damageMultiplier, F32 radiusMultiplier, void*)
{
    F32 speed = xVec3Length(vel);
    blastRadius = owner->bound.sph.r * radiusMultiplier;
    ((zMrIncrediblePlayer*)CURPLAYERS.GetMrI())->SetFrozenThrowDamage(TRUE);
    sphere_damage(CURPLAYERS.GetMrI(), *point, blastRadius, 0, 15.0f * damageMultiplier, speed, 0.0f, zHS_THROW, zHT_GENERAL);
    ((zMrIncrediblePlayer*)CURPLAYERS.GetMrI())->SetFrozenThrowDamage(FALSE);
    return 1;
}

bool zNPCMeleeFrozenCarry::systemEvent(xBase*, xBase*, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventThrown:
        if (entered) {
            behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            bool use_bullet_time = false, use_bullet_cam = false;
            owner->GetParameter("BulletTime", &use_bullet_time, false);
            owner->GetParameter("BulletTimeCam", &use_bullet_cam, false);
            zNPCCommon* npc = owner;
            npc->manager.setBehavior(npc->manager.getFrozenThrowBehavior());
            ThrowDone(NULL, NULL);
            if (toParamWidget) {
                throwTarget = (xEnt*)toParamWidget;
            } else {
                throwTarget = NULL;
            }
        }
        break;
    case eEventDrop:
        if (entered) {
            behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            zPlayer* player = this->player;
            zNPCCommon* npc = owner;
            zNPCMeleeFrozenCarry* bhvr = (zNPCMeleeFrozenCarry*)npc->manager.getFrozenCarryBehavior();

            xVec3 hitVel;
            xVec3Sub(&hitVel, &bhvr->prevCenter, &((xMat4x3*)player->model->Mat)->pos);
            hitVel.y = 0.0f;
            F32 len = xVec3Length(&hitVel);
            F32 atVel = sProjDropVelMag * icos(sProjDropVelAngle);
            F32 upVel = sProjDropVelMag * isin(sProjDropVelAngle);
            xVec3SMulBy(&hitVel, atVel / len);
            hitVel.y += upVel;

            zCombatDamageInfo info = zCombatDamageInfo(player, 0, zHS_THROW, zHT_GENERAL, hitVel, xVec3::m_Null, xVec3::m_Null, 0);
            npc->manager.getFrozenThrowBehavior()->damage(info);
            npc->manager.setBehavior(npc->manager.getFrozenThrowBehavior());
            npc->manager.getFrozenThrowBehavior();
            npc->chkby |= k_XENT_COLLTYPE_PC;
            npc->penby |= k_XENT_COLLTYPE_PC;
            return false;
        }
        break;
    }
    return false;
}

void zNPCMeleeFrozenProjectile::enterBehavior(const zNPCCommonBehavior*)
{
    behaviorFlags |= zBEHAVIORFLAG_Uninterruptable;
    PickFreezeCycle(this, owner);
    zNPCDodgeListAdd(owner, NULL);
}

void zNPCMeleeFrozenProjectile::exitBehavior()
{
    owner->perception.ForceCompleteUpdate();
    if (zThrowableSystemFindRunningThrow(owner) != -1) {
        zThrowableSystemDestroy(owner, true);
    }
    zNPCDodgeListRemove(owner);
}

U32 zNPCMeleeFrozenProjectile::ThrowableDestroy(void*, bool)
{
    behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
    Shatter(CURPLAYERS.GetMrI());
    return 0;
}

U32 zNPCMeleeFrozenProjectile::ThrowableCollide(F32& blastRadius, xEnt* hit, const xVec3* point, const xVec3* vel, F32 damageMultiplier, F32 radiusMultiplier, void*)
{
    F32 speed = xVec3Length(vel);
    blastRadius = owner->bound.sph.r * radiusMultiplier;
    ((zMrIncrediblePlayer*)CURPLAYERS.GetMrI())->SetFrozenThrowDamage(TRUE);
    zHitTarget hitTarget = (zHitTarget)zCombatGetHitTarget(owner, hit);
    sphere_damage(CURPLAYERS.GetMrI(), *point, blastRadius, 0, 15.0f * damageMultiplier, speed, 0.0f, zHS_THROW, hitTarget);
    ((zMrIncrediblePlayer*)CURPLAYERS.GetMrI())->SetFrozenThrowDamage(FALSE);
    return 1;
}

void zNPCMeleeFrozenProjectile::reset()
{
    setup();
}

void zNPCMeleeFrozenProjectile::create_anim_table(xAnimTable*)
{
}

bool zNPCMeleeFrozenProjectile::damage(zCombatDamageInfo&)
{
    return false;
}

bool zNPCMeleeFrozenProjectile::systemEvent(xBase*, xBase*, U32, const F32*, xBase*, U32)
{
    return false;
}

void zNPCMeleeFrozenProjectile::updateBehavior(F32)
{
}

void zNPCMeleeFrozenProjectile::setup()
{
    zNPCMeleeFrozenBaseClass::setup();
}

U32 zNPCMeleeFrozen::ThrowableDestroy(void*, bool)
{
    behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
    Shatter(CURPLAYERS.GetMrI());
    return 0;
}

void zNPCMeleeFrozen::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "FR_T_Cycle01", AnimState_EndLoop, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "FR_T_Cycle02", AnimState_EndLoop, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "FR_T_Cycle03", AnimState_EndLoop, 4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeFrozen::enterBehavior(const zNPCCommonBehavior*)
{
    behaviorFlags |= zBEHAVIORFLAG_Uninterruptable;
    thawTimer = thawTime;
    PickFreezeCycle(this, owner);
    owner->shakeModelDisp.assign(0.0f);
    shakeDir = 1.0f;
    freezeAmount = 0.0f;
}

bool zNPCMeleeFrozen::damage(zCombatDamageInfo&)
{
    return false;
}

void zNPCMeleeFrozen::updateBehavior(F32 dt)
{
    if (freezeAmount < 1.0f) {
        freezeAmount += 2.0f * dt;
    } else {
        freezeAmount = 1.0f;
        if (owner->skipThaw) {
            thawTimer = thawTime;
        } else {
            thawTimer -= dt;
        }
    }
    if (freezeAmount > 1.0f) {
        freezeAmount = 1.0f;
    }
    zFXFreezeNPC::Freeze(owner, freezeAmount, owner->GetNPCIceType());
    if (thawTimer <= 1.0f) {
        if (thawShrapnel) {
            thawShrapnel->initCB(thawShrapnel, owner->model, NULL, NULL, NULL);
        }
        owner->shakeModelDisp.x += dt * (50.0f * shakeDir);
        if (owner->shakeModelDisp.x <= -0.05f || owner->shakeModelDisp.x >= 0.05f) {
            shakeDir = -shakeDir;
        }
        if (owner->shakeModelDisp.x < -0.05f) {
            owner->shakeModelDisp.x = -0.05f;
        } else if (owner->shakeModelDisp.x > 0.05f) {
            owner->shakeModelDisp.x = 0.05f;
        }
    }
}

void zNPCMeleeFrozen::setup()
{
    zNPCMeleeFrozenBaseClass::setup();
    thawTime = owner->GetThawTime();
    thawShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("ice_thaw"));
}

void zNPCMeleeFrozen::exitBehavior()
{
    owner->shakeModelDisp.assign(0.0f);
}

bool zNPCMelee_FrozenToThawTest(xEnt*, behavior* current, behavior*)
{
    if (((zNPCMeleeFrozen*)current)->thawTimer <= 0.0f) {
        current->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
        return true;
    }
    return false;
}

void zNPCMeleeThaw::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "TH_T_Thaw", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeThaw::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState("TH_T_Thaw", 0.3f, NULL);
    owner->freezeValue = 0.0f;
    zFXFreezeNPC::Thaw(owner, owner->GetNPCIceType());
}

bool zNPCMelee_ThawToChooseAttackTest(xEnt*, behavior* current, behavior*)
{
    if (current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

bool zNPCMelee_CannotAttackTest(xEnt* owner, behavior*, behavior*)
{
    return !((zNPCCommon*)owner)->CanAttack();
}

bool zNPCMelee_NoTargetTest(xEnt* owner, behavior*, behavior*)
{
    return ((zNPCCommon*)owner)->perception.GetPriorityTarget() == NULL;
}

void zNPCMeleeDeath::setup()
{
    memset(&deathFlags, 0, sizeof(deathFlags));
    U32 counterID = owner->get_instance()->get_npc_asset()->respawnCounterID;
    if (counterID) {
        respawnCounter = (xCounter*)zSceneFindObject(counterID);
    } else {
        respawnCounter = NULL;
    }
}

void zNPCMeleeDeath::enterBehavior(const zNPCCommonBehavior*)
{
    deathFlags.dying = true;
    behaviorFlags |= zBEHAVIORFLAG_Uninterruptable;
    S32 npcType = owner->GetNPCType();
    xEnt* killer = owner->GetKiller();
    if (!gCheats.makeHarder) {
        globals.economics->GivePlayersHealthFromNPC(npcType, owner);
    }
    if (owner->HasNuke()) {
        zPlayer* recipient = NULL;
        zCommonPlayer* player0 = (zCommonPlayer*)CURPLAYERS[0];
        zCommonPlayer* player1 = (zCommonPlayer*)CURPLAYERS[1];
        S32 canTake[2] = { 1, 1 };
        canTake[0] = player0->GetNukes() < player0->GetNukeCapacity();
        canTake[1] = player1->GetNukes() < player1->GetNukeCapacity();
        S32 score[2] = { 0, 0 };
        score[0] = canTake[0] * (16 * player0->Get_humanPlayer() + 8 * (player0 == killer) + (player1->GetNukes() - player0->GetNukes()));
        score[1] = canTake[1] * (16 * player1->Get_humanPlayer() + 8 * (player1 == killer) + (player0->GetNukes() - player1->GetNukes()));
        if (score[0] > score[1]) {
            recipient = player0;
        }
        if (score[1] > score[0]) {
            recipient = player1;
        }
        if (score[0] == score[1] && score[0] != 0) {
            recipient = CURPLAYERS[xrand_RandomRange(0, 1)];
        }
        if (recipient) {
            xVec3 loc = { owner->frame->mat.pos.x, owner->frame->mat.pos.y, owner->frame->mat.pos.z };
            zPickup::SpawnExtra(HASH_Nuke, eNuke, loc, recipient, eFlyToHUD, 0, eNoSplitXP);
        }
    }
    globals.economics->GivePlayerXPFromNPC(npcType, owner, killer);
}

void zNPCMeleeDeath::updateBehavior(F32)
{
    if (deathFlags.dying) {
        zNPCCommon* npc = owner;
        owner->RegisterOurDeath((zPlayer*)owner->GetKiller());
        owner->StartRumble(owner->GetGenericRumbleType(), NULL);
        zEntEvent(npc, eEventKilled);
        if (respawnCounter && respawnCounter->count > 0) {
            zEntEvent(respawnCounter, eEventDecrement);
            npc->get_instance()->get_npc_asset();
            zNPCInstance* inst = npc->get_instance();
            inst->reset_last_frame();
            inst->set_activated(false);
            npc->reset();
            npc->perception.Reset(npc);
            xEntHide(npc);
            zEntEvent(npc, eEventEnable);
            behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            npc->get_instance()->RespawnFromStoredInfo();
            zEntEvent(npc, eEventNPCRespawned);
            behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            memset(&deathFlags, 0, sizeof(deathFlags));
        } else {
            Kill();
            behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
            memset(&deathFlags, 0, sizeof(deathFlags));
        }
    }
}

S32 zNPCMeleeDeath::GetDeathType()
{
    if (deathFlags.deathType4) {
        return 4;
    }
    if (deathFlags.deathType1) {
        return 1;
    }
    return deathFlags.deathType2 ? 2 : 0;
}

void zNPCMeleeDeath::SetDeathType(S32 type)
{
    switch (type) {
    case 4:
        deathFlags.deathType4 = true;
        break;
    case 1:
        deathFlags.deathType1 = true;
        break;
    case 2:
        deathFlags.deathType2 = true;
        break;
    }
}

bool zNPCMeleeExitDefaultJumpSpawnTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCMeleeJumpBase*)current)->IsJumpComplete();
}

void zNPCMeleeDefaultJumpSpawn::create_anim_table(xAnimTable*)
{
}

void zNPCMeleeDefaultJumpSpawn::exitBehavior()
{
    owner->ExitingSpawnState();
}

bool zNPCMeleeDefaultJumpSpawn::DamageTransitionAllowable()
{
    return false;
}

void zNPCMeleeFrozenBaseClass::setup()
{
    const char* shrapnelName;
    owner->GetParameter("DeathGrndUpShrapnel", &shrapnelName, "");
    if (strcmp(shrapnelName, "") != 0) {
        shatterShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
    } else {
        shatterShrapnel = NULL;
    }
}

void zNPCMeleeFrozenBaseClass::Shatter(xEnt* shatterer)
{
    owner->SetKiller(shatterer);
    zFXFreezeNPC::Shatter(owner, owner->GetNPCIceType());
    if (shatterShrapnel && shatterShrapnel->initCB) {
        xVec3 vel = xVec3::m_Null;
        shatterShrapnel->initCB(shatterShrapnel, owner->model, NULL, &vel, NULL);
    }
    ((zNPCMeleeDeath*)owner->manager.getDeathBehavior())->SetDeathType(1);
    owner->manager.setBehavior(owner->manager.getDeathBehavior());
}

bool zNPCMeleeExitScareTest(xEnt*, behavior* current, behavior*)
{
    zNPCMeleeScare* scare = (zNPCMeleeScare*)current;
    return scare->IsJumpComplete() && scare->isAnimStateStopped(scare->GetCustomAnimID(3), NULL);
}

void zNPCMeleeScare::create_anim_table(xAnimTable*)
{
}

void zNPCMeleeScare::enterBehavior(const zNPCCommonBehavior*)
{
    zAnimCustomPlay(customAnimIDs[0], owner->model, 0, false, 0.1f, 0.1f, 1.0f);
    owner->SetRandomAnimSpeed(0.8f, 1.2f);
}

void zNPCMeleeScare::updateBehavior(F32 dt)
{
    if (!zAnimCustomInAnimState(customAnimIDs[0], owner->model)) {
        if (startJump) {
            if (!jumpHeight) {
                jumpHeight = jumpPeak.y - owner->frame->mat.pos.y;
            }

            zNPCCommon* npc = owner;
            F32 gravity;
            npc->GetParameter("JumpGravity", &gravity, 50.0f);
            jump.Init(*xEntGetPos(npc), jumpTarget, gravity, jumpHeight);
            move_speed = jump.GetHorizontalSpeed();
            jump.Update(0.0f);
            startJump = false;
        }

        jump.Update(dt);
    } else {
        if (isAnimStateStopped(customAnimIDs[0], NULL)) {
            zAnimCustomPlay(customAnimIDs[1], owner->model, 0, false, 0.1f, 0.1f, 1.0f);
            owner->SetRandomAnimSpeed(0.8f, 1.2f);
        }
        return;
    }

    dustTimer -= dt;
    if (dustTimer > 0.0f) {
        zFX::light_dust::emit(owner->frame->mat.pos, owner->frame->mat.up, dustEmitRemaining, g_O3, dt, &sNPCMeleeLightDustConfig);
    }

    if (jump.PastApex() && zAnimCustomInAnimState(customAnimIDs[1], owner->model)) {
        zAnimCustomPlay(customAnimIDs[2], owner->model, 0, false, 0.1f, 0.1f, 1.0f);
        owner->SetRandomAnimSpeed(0.8f, 1.2f);
    } else if (jump.GetTimeRemaining() < 0.1f && zAnimCustomInAnimState(customAnimIDs[2], owner->model)) {
        zAnimCustomPlay(customAnimIDs[3], owner->model, 0, false, 0.1f, 0.1f, 1.0f);
        owner->SetRandomAnimSpeed(0.8f, 1.2f);
    } else if (zAnimCustomInAnimState(customAnimIDs[3], owner->model) && isAnimStateStopped(customAnimIDs[3], NULL)) {
        jumpComplete = true;
    }

    if (!jump.IsActive() && !landed) {
        dustTimer = 0.1f;
        landed = true;
    }

    owner->frame->mat.pos = jump.GetPosition();
    owner->frame->mode = 1;
    owner->navigation_behavior->dont_apply_dpos();

    if (faceJumpDirection) {
        xVec3 dir;
        jump.GetDirection(dir);
        turn_to_face(&dir, dt, -1.0f);
    }
}

void zNPCMeleeScare::exitBehavior()
{
    owner->ExitingSpawnState();
    move::reset();
}

bool zNPCMeleeEnterBlockTest(xEnt* ent, behavior*, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)ent;
    if (!npc->HasBlockAbility()) {
        return false;
    }
    if (npc->GetBlockDirection() == 0) {
        return false;
    }

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        bool attacking = false;
        if (CURPLAYERS[i]->GetCombat()->runningAttack) {
            attacking = true;
        }
        if (attacking) {
            const xVec3* playerPos = xEntGetPos(CURPLAYERS[i]);
            xVec3 diff;
            diff.Sub(*playerPos, *xEntGetPos(npc));
            if (diff.length2() > xsqr(3.0f)) {
                continue;
            }

            F32 chance = zNPCLevelSpecificGetBlockChance();
            if (!CURPLAYERS[i]->Get_humanPlayer()) {
                chance *= 2.5f;
            }
            if (CURPLAYERS[i]->NPCAttackerGetTotal(ezNPCAT_Melee)) {
                chance /= CURPLAYERS[i]->NPCAttackerGetTotal(ezNPCAT_Melee);
            }
            if (chance > xrand_RandomFloatRange(0.0f, 1.0f)) {
                return true;
            }
        }
    }
    return false;
}

bool zNPCMeleeBlockToBlockHitTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCMeleeBlock*)current)->blocked;
}

bool zNPCMeleeBlockToCombatIdleTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCMeleeBlock*)current)->blockTime >= 0.5f;
}

void zNPCMeleeBlock::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "BL_L_BlockCycle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeBlock::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState("BL_L_BlockCycle01", 0.3f, NULL);
    blocked = false;
    unblockable = false;
    blockTime = 0.0f;
}

void zNPCMeleeBlock::updateBehavior(F32 dt)
{
    blockTime += dt;
    if (blockTime >= 0.5f) {
        zNPCCommon* npc = owner;
        npc->perception.GetPriorityTarget();
        xVec3* targetPos = npc->perception.GetPriorityTargetPos();
        if (targetPos) {
            xVec3 toTarget;
            toTarget.Sub(*targetPos, owner->frame->mat.pos);
            turn_to_face(&toTarget, dt, -1.0f);
        }
    }
    zNPCOneLinerPlayInternal(owner, ezOLT_Blocking);
}

bool zNPCMeleeBlock::damage(zCombatDamageInfo& damageInfo)
{
    if (Unblockable(damageInfo)) {
        unblockable = true;
        blocked = false;
        return false;
    }

    unblockable = false;
    blocked = true;
    if (blockDamage > 0) {
        zCombatDamage((xEnt*)damageInfo.from, zCombatDamageInfo(owner, blockDamage, zHS_MELEE_MID, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 0));
    }
    return true;
}

void zNPCMeleeBlock::setup()
{
    owner->GetParameter("BlockDamage", &blockDamage, 0);
    zNPCMove::setup();
}

bool zNPCMeleeBlock::Unblockable(const zCombatDamageInfo& damageInfo)
{
    if (!damageInfo.from) {
        return true;
    }

    S32 dir = owner->GetBlockDirection();
    if (dir == 0) {
        return true;
    }
    if (dir == 1 && damageInfo.target == zHT_BACK) {
        return true;
    }

    if (damageInfo.source == zHS_THROW || damageInfo.source == zHS_ICE_GLIDE_LEVEL3 ||
        damageInfo.source == zHS_NUKE_MRI || damageInfo.source == zHS_NUKE_FRO ||
        damageInfo.source == zHS_INCREDISLAM_LEVEL1 || damageInfo.source == zHS_INCREDISLAM_LEVEL2 ||
        damageInfo.source == zHS_INCREDISLAM_LEVEL3 || damageInfo.source == zHS_PUNCH_MRI_4_LEVEL2 ||
        damageInfo.source == zHS_PUNCH_MRI_4_LEVEL3 ||
        damageInfo.source == zHS_INCREDISLAM_FALL_LEVEL3 || damageInfo.source == zHS_LASERBEAM) {
        return true;
    }

    if (damageInfo.from && damageInfo.from->baseType == eBaseTypeTrigger) {
        return true;
    }
    return false;
}

bool zNPCMeleeBlockHitToBlockTest(xEnt*, behavior* current, behavior*)
{
    return current->hasAnimEnded(NULL);
}

void zNPCMeleeBlockHit::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "BL_L_BlockHit01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "BL_L_BlockHit02", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "BL_L_BlockHit03", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeBlockHit::enterBehavior(const zNPCCommonBehavior*)
{
    zCombatDamageInfo* damageInfo = owner->GetCurrentCombatInfo();
    owner->GetParameter("BlockDamage", &blockDamage, 0);
    SetupBlockHit(damageInfo);
}

void zNPCMeleeBlockHit::updateBehavior(F32 dt)
{
    xVec3 toHit;
    toHit.Sub(hitFrom, owner->frame->mat.pos);
    turn_to_face(&toHit, dt, -1.0f);
}

bool zNPCMeleeBlockHit::damage(zCombatDamageInfo& damageInfo)
{
    if (Unblockable(damageInfo)) {
        unblockable = true;
        return false;
    }

    if (blockDamage > 0) {
        zCombatDamage((xEnt*)damageInfo.from, zCombatDamageInfo(owner, blockDamage, zHS_MELEE_MID, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, 0));
    }
    SetupBlockHit(&damageInfo);
    return true;
}

void zNPCMeleeBlockHit::setup()
{
    owner->GetParameter("BlockDamage", &blockDamage, 0);
    zNPCMove::setup();
}

void zNPCMeleeBlockHit::SetupBlockHit(const zCombatDamageInfo* damageInfo)
{
    switch (damageInfo->source) {
    case zHS_DODGE_ROLL_LEVEL1:
    case zHS_DODGE_ROLL_LEVEL2:
    case zHS_LEDGE_UP:
    case zHS_PUNCH_MRI_1_LEVEL1:
    case zHS_PUNCH_MRI_2_LEVEL1:
    case zHS_PUNCH_FRO_1_LEVEL1:
    case zHS_PUNCH_FRO_2_LEVEL1:
        setAnimState("BL_L_BlockHit01", 0.3f, NULL);
        canBlock = TRUE;
        break;
    case zHS_ICE_GLIDE_LEVEL1:
    case zHS_DODGE_ROLL_LEVEL3:
    case zHS_INCREDISLAM_FALL_LEVEL1:
    case zHS_PUNCH_MRI_1_LEVEL2:
    case zHS_PUNCH_MRI_2_LEVEL2:
    case zHS_PUNCH_FRO_1_LEVEL2:
    case zHS_PUNCH_FRO_2_LEVEL2:
        setAnimState("BL_L_BlockHit02", 0.3f, NULL);
        canBlock = TRUE;
        break;
    case zHS_ICE_GLIDE_LEVEL2:
    case zHS_INCREDISLAM_FALL_LEVEL2:
    case zHS_PUNCH_MRI_1_LEVEL3:
    case zHS_PUNCH_MRI_2_LEVEL3:
    case zHS_PUNCH_MRI_3_LEVEL1:
    case zHS_PUNCH_MRI_3_LEVEL2:
    case zHS_PUNCH_FRO_1_LEVEL3:
    case zHS_PUNCH_FRO_2_LEVEL3:
        setAnimState("BL_L_BlockHit03", 0.3f, NULL);
        canBlock = FALSE;
        break;
    default:
        setAnimState("BL_L_BlockHit01", 0.3f, NULL);
        canBlock = TRUE;
        break;
    }

    xEnt* from = (xEnt*)damageInfo->from;
    // BUG: from is read before its NULL check
    if (from->baseType != eBaseTypeLaserBeam && from) {
        if (from->frame) {
            hitFrom = from->frame->mat.pos;
        } else {
            hitFrom = xEntGetFrame(from)->pos;
        }
    } else {
        hitFrom.Add(xEntGetFrame(owner)->pos, xEntGetFrame(owner)->at);
    }
    unblockable = false;
}

bool zNPCMeleeBlockHit::Unblockable(const zCombatDamageInfo& damageInfo)
{
    if (!damageInfo.from) {
        return true;
    }

    S32 dir = owner->GetBlockDirection();
    if (dir == 0) {
        return true;
    }
    if (canBlock != TRUE) {
        return true;
    }
    if (dir == 1 && damageInfo.target == zHT_BACK) {
        return true;
    }

    if (damageInfo.source == zHS_THROW || damageInfo.source == zHS_ICE_GLIDE_LEVEL3 ||
        damageInfo.source == zHS_NUKE_MRI || damageInfo.source == zHS_NUKE_FRO ||
        damageInfo.source == zHS_INCREDISLAM_LEVEL1 || damageInfo.source == zHS_INCREDISLAM_LEVEL2 ||
        damageInfo.source == zHS_INCREDISLAM_LEVEL3 || damageInfo.source == zHS_PUNCH_MRI_4_LEVEL2 ||
        damageInfo.source == zHS_PUNCH_MRI_4_LEVEL3 ||
        damageInfo.source == zHS_INCREDISLAM_FALL_LEVEL3 || damageInfo.source == zHS_LASERBEAM) {
        return true;
    }
    return false;
}

bool zNPCMeleeCoverToChooseAttackTest(xEnt* ent, behavior* current, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)ent;
    zNPCCoverPoint* coverPoint = ((zNPCMeleeCover*)current)->GetCoverPoint();
    if (CURPLAYERS[0] && coverPoint->GetCoverPlane()->Dist(CURPLAYERS[0]->frame->mat.pos) < 0.0f) {
        npc->perception.DamagedBy(CURPLAYERS[0]);
        return true;
    }
    if (CURPLAYERS[1] && coverPoint->GetCoverPlane()->Dist(CURPLAYERS[1]->frame->mat.pos) < 0.0f) {
        npc->perception.DamagedBy(CURPLAYERS[1]);
        return true;
    }
    if (coverPoint->GetCoverObject() && !zDestructibleGetFromEntity(coverPoint->GetCoverObject())->active) {
        return true;
    }
    return false;
}

void zNPCMeleeCover::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "CV_L_Crouch", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeCover::setup()
{
    zNPCMove::setup();
    coverPoint = NULL;
}

void zNPCMeleeCover::enterBehavior(const zNPCCommonBehavior*)
{
    atCover = false;
}

void zNPCMeleeCover::exitBehavior()
{
    if (coverPoint) {
        coverPoint->Release(owner);
        coverPoint = NULL;
    }
    zEntEvent(owner, eEventNPCBrokeCover);
}

void zNPCMeleeCover::updateBehavior(F32 dt)
{
    if (!atCover) {
        move_to(*coverPoint->GetCoverLocation(), dt, false, true, true, xsqr(0.4f));
        if (have_arrived()) {
            setAnimState(xStrHash("CV_L_Crouch"), 0.3f, NULL);
            atCover = true;
        } else if (!inAnimState(xStrHash("CS_L_Run01"), 0.0f, NULL)) {
            setAnimState(xStrHash("CS_L_Run01"), 0.3f, NULL);
        }
    } else {
        xVec3* targetPos = owner->perception.GetPriorityTargetPos();
        if (targetPos) {
            xVec3 toTarget;
            xVec3Sub(&toTarget, targetPos, coverPoint->GetCoverLocation());
            turn_to_face(&toTarget, dt, -1.0f);
        }
        if (!inAnimState(xStrHash("CV_L_Crouch"), 0.0f, NULL)) {
            setAnimState(xStrHash("CV_L_Crouch"), 0.3f, NULL);
        }
    }
}

void zNPCMeleeCover::SetCoverPoint(zNPCCoverPoint* point)
{
    if (point) {
        point->Seize(owner);
        coverPoint = point;
        atCover = false;
    }
}

bool zNPCMeleeShieldToChooseAttackTest(xEnt*, behavior* current, behavior*)
{
    return ((zNPCMeleeShield*)current)->GetShieldStatus();
}

void zNPCMeleeShield::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SD_L_Shield01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeShield::enterBehavior(const zNPCCommonBehavior*)
{
    damageAllowed = false;
    shieldDone = false;
    setAnimState("SD_L_Shield01", 0.3f, NULL);
    owner->SetRandomAnimSpeed(1.0f, 1.3f);
    shieldTime = xrand_RandomFloatRange(3.0f, 4.0f);
    fadeTimer = 0.0f;
    fadingOut = false;

    xVec3 offset;
    owner->GetShieldOffset(offset);
    forceField = zForceFieldEffect::GetForceField(owner->GetShieldMidHeight(), owner->GetShieldScale(), offset, true);
    rippleTimer = 0.0f;
}

void zNPCMeleeShield::KeepShielding()
{
    shieldTime = xrand_RandomFloatRange(3.0f, 4.0f);
}

F32 zNPCMeleeShield::CalcRippleStrength(F32 damage)
{
    F32 halfShield = 0.5f * owner->GetMaxShieldValue();
    F32 strength;
    if (damage >= halfShield) {
        strength = 0.5f;
    } else {
        strength = damage / halfShield;
    }
    if (strength < 0.05f) {
        strength = 0.05f;
    }
    return strength;
}

bool zNPCMeleeShield::damage(zCombatDamageInfo& damageInfo)
{
    switch (damageInfo.source) {
    case zHS_LASERBEAM:
        damageAllowed = true;
        if (forceField) {
            forceField->ImpactSimple(damageInfo.hitLocation, 0.5f);
        }
        return false;
    case zHS_NUKE_MRI:
    case zHS_NUKE_FRO:
        damageAllowed = true;
        if (forceField) {
            forceField->EmitRandomRipple(0.5f);
        }
        owner->shieldCurrent = 0.0f;
        return false;
    case zHS_THROW:
        owner->shieldCurrent -= 0.5f * owner->GetMaxShieldValue();
        if (owner->shieldCurrent < 0.0f) {
            owner->shieldCurrent = 0.0f;
        }
        if (forceField) {
            forceField->ImpactSimple(damageInfo.hitLocation, 0.5f);
        }
        return true;
    case zHS_FREEZE: {
        F32 freezeDamage;
        switch (((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance)) {
        case 0:
            freezeDamage = globals.update_dt * (owner->GetMaxShieldValue() / 4.0f);
            break;
        case 1:
            freezeDamage = globals.update_dt * (owner->GetMaxShieldValue() / 3.0f);
            break;
        case 2:
            freezeDamage = globals.update_dt * (owner->GetMaxShieldValue() / 2.0f);
            break;
        }

        owner->shieldCurrent -= freezeDamage;
        if (owner->shieldCurrent < 0.0f) {
            owner->shieldCurrent = 0.0f;
        }
        if (forceField && rippleTimer >= 0.5f) {
            forceField->EmitRandomRipple(CalcRippleStrength(freezeDamage));
            rippleTimer = 0.0f;
        }
        return true;
    }
    case zHS_EVENT:
        damageAllowed = true;
        owner->shieldCurrent = 0.0f;
        return true;
    default:
        owner->shieldCurrent -= damageInfo.damage;
        if (owner->shieldCurrent < 0.0f) {
            owner->shieldCurrent = 0.0f;
        }
        if (forceField) {
            forceField->ImpactSimple(damageInfo.hitLocation, CalcRippleStrength(damageInfo.damage));
        }
        return true;
    }
}

void zNPCMeleeShield::SetupShield(U32, const xVec3& poi)
{
    xVec3Copy(&shieldPoi, &poi);
}

void zNPCMeleeShield::exitBehavior()
{
    SetAsNotCurrent();
}

void zNPCMeleeShield::SetAsNotCurrent()
{
    if (forceField) {
        forceField->FreeForceField();
        forceField = NULL;
    }
}

void zNPCMeleeShield::updateBehavior(F32 dt)
{
    zNPCOneLinerPlayInternal(owner, ezOLT_Blocking);
    ShieldFX(dt);
    rippleTimer += dt;

    if (fadingOut) {
        if (owner->shieldCurrent <= 0.0f && forceField) {
            forceField->DestroyShield(dt, owner->model);
            owner->DestroyShieldGenerator();
        }
        fadeTimer -= dt;
        if (fadeTimer <= 0.0f) {
            shieldDone = true;
        }
    } else {
        shieldTime -= dt;
        if (shieldTime <= 0.0f) {
            fadingOut = true;
            fadeTimer = zForceFieldEffect::GetShieldFadeOutTime();
            if (forceField) {
                forceField->FadeOutShield();
            }
            return;
        }
        if (owner->shieldCurrent <= 0.0f) {
            fadingOut = true;
            fadeTimer = zForceFieldEffect::GetShieldFadeOutTime();
            if (forceField) {
                forceField->DestroyShield(dt, owner->model);
                owner->DestroyShieldGenerator();
            }
            return;
        }
    }

    xVec3 toPoi;
    toPoi.Sub(shieldPoi, owner->frame->mat.pos);
    turn_to_face(&toPoi, dt, -1.0f);
}

inline void zNPCMeleeShield::ShieldFX(F32 dt)
{
    if (forceField) {
        forceField->SetShieldStrength(MAX(0.05f, owner->shieldCurrent / owner->GetMaxShieldValue()));
        xMat4x3 mat = owner->frame->mat;
        forceField->Move(mat);
        forceField->Update(dt);
    }
}

void zNPCMeleeShield::preRender()
{
}

void zNPCMeleeShield::render()
{
}

bool zNPCMelee_DamageStandingToRunawayTest(xEnt* ent, behavior* current, behavior*)
{
    zNPCCommon* npc = (zNPCCommon*)ent;
    if (npc->CanChase() && current->hasAnimEnded(NULL)) {
        F32 roll = xurand();
        if (roll < zNPCLevelSpecificGetRunawayChance()) {
            zPlayer* target = (zPlayer*)npc->perception.GetPriorityTarget();
            if (target && target->baseType == eBaseTypePlayer) {
                S32 attackers = target->NPCAttackerGetTotal(ezNPCAT_Melee);
                if (attackers <= xrand_RandomRange(1, 2)) {
                    return true;
                }
            }
            if (npc->GetHealthPercentage() <= 0.33f) {
                return true;
            }
        }
    }
    return false;
}

bool zNPCMeleeDamageStandingExitTest(xEnt*, behavior* current, behavior*)
{
    return current->hasAnimEnded(NULL);
}

void zNPCMeleeDamageStanding::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "TD_T_Hit01_F", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "TD_T_Hit01_B", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "TD_T_Hit01_L", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "TD_T_Hit01_R", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCMeleeDamageStanding::enterBehavior(const zNPCCommonBehavior*)
{
    zNPCCommon* npc = owner;
    switch (npc->GetCurrentCombatInfo()->target) {
    case zHT_BACK:
        setAnimState(xStrHash("TD_T_Hit01_B"), 0.3f, NULL);
        break;
    case zHT_LEFT:
        setAnimState(xStrHash("TD_T_Hit01_L"), 0.3f, NULL);
        break;
    case zHT_RIGHT:
        setAnimState(xStrHash("TD_T_Hit01_R"), 0.3f, NULL);
        break;
    case zHT_FRONT:
    default:
        setAnimState(xStrHash("TD_T_Hit01_F"), 0.3f, NULL);
        break;
    }
    npc->SetRandomAnimSpeed(0.8f, 1.2f);
}

void zNPCMeleeDamageStanding::exitBehavior()
{
    xVec3Copy(&owner->frame->vel, &g_O3);
    zEntEvent(owner, owner, eEventNPCFinishedTakingDamage);
}

void zNPCMeleeDamageStanding::updateBehavior(F32)
{
    zNPCCommon* npc = owner;
    zNPCOneLinerPlayInternal(npc, ezOLT_TakingDamage);
    npc->frame->vel.x = 1.5f * hitDir.x;
    npc->frame->vel.z = 1.5f * hitDir.z;
}

bool zNPCMeleeDamageStanding::damage(zCombatDamageInfo& damageInfo)
{
    if (damageInfo.from) {
        if (damageInfo.from->baseType == eBaseTypePlayer) {
            hitDir = *xEntGetFacingDirection((xEnt*)damageInfo.from);
        }
        if (damageInfo.from == CURPLAYERS.GetMrI() && hitShrapnel && hitShrapnel->initCB) {
            xVec3 vel = hitDir;
            vel.Scale(1.5f);
            hitShrapnel->initCB(hitShrapnel, owner->model, NULL, &vel, NULL);
        }
    }
    return true;
}

void zNPCMeleeDamageStanding::setup()
{
    const char* shrapnelName;
    owner->GetParameter("HitStandingShrapnel", &shrapnelName, "");
    if (strcmp(shrapnelName, "") != 0) {
        hitShrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
    } else {
        hitShrapnel = NULL;
    }
}

bool zNPCMelee_IncidentalMoveToToIncidentalPerformActionTest(xEnt* ent, behavior* current, behavior*)
{
    zNPCMelee* partner = ((zNPCMelee*)ent)->incidentalPartner;
    if (((zNPCIncidentalMoveTo*)current)->arrived && partner->incidentalMoveToState->arrived) {
        return true;
    }
    return false;
}

bool zNPCMelee_BreakIncidentalTest(xEnt* ent, behavior*, behavior*)
{
    zNPCMelee* partner = ((zNPCMelee*)ent)->incidentalPartner;
    if (!partner) {
        return true;
    }
    if (!xEntIsEnabled(partner)) {
        return true;
    }
    if (!partner->alive()) {
        return true;
    }

    behavior* current = partner->manager.getCurrentBehavior();
    if (current != partner->incidentalMoveToState && current != partner->incidentalPerformActionState) {
        return true;
    }
    return false;
}

void zNPCIncidentalMoveTo::enterBehavior(const zNPCCommonBehavior*)
{
    zNPCCommon* npc = owner;
    if (!inAnimState(zANIM_CS_L_Run01, 0.0f, NULL)) {
        setAnimState(zANIM_CS_L_Run01, 0.3f, NULL);
        npc->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    }
    arrived = false;
}

void zNPCIncidentalMoveTo::updateBehavior(F32 dt)
{
    zNPCMelee* npc = (zNPCMelee*)owner;
    zNPCMelee* partner = npc->incidentalPartner;
    if (partner) {
        xVec3* npcPos = xEntGetPos(npc);
        xVec3* partnerPos = xEntGetPos(partner);
        if (npcPos->Distance2(*partnerPos) <= xsqr(4.0f)) {
            xVec3 toPartner;
            toPartner.Sub(*partnerPos, owner->frame->mat.pos);
            turn_to_face(&toPartner, dt, -1.0f);
            if (npc->frame->mat.at.dot(partner->frame->mat.at) <= -0.9f) {
                arrived = true;
            }
        } else {
            move_to(*partnerPos, dt, false, true, true, xsqr(0.4f));
        }
    }
}

void zNPCIncidentalMoveTo::NoEnterCollision(zEntTrigger* trigger)
{
    owner->manager.setBehavior(owner->manager.getWaitNoEnterBehavior());
    ((zNPCMeleeWaitNoEnterVolume*)owner->manager.getWaitNoEnterBehavior())->SetNoEnterVolume(trigger);
}

bool zNPCMelee_IncidentalPerformActionToCombatIdleTest(xEnt* ent, behavior* current, behavior*)
{
    if (ent->model->Anim->Single->State->Flags & AnimState_EndLoop) {
        if (((zNPCIncidentalPerformAction*)current)->actionTimer <= 0.0f) {
            return true;
        }
    } else if (current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

void zNPCIncidentalPerformAction::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "IN_T_Action", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCIncidentalPerformAction::enterBehavior(const zNPCCommonBehavior*)
{
    setAnimState(xStrHash("IN_T_Action"), 0.3f, NULL);
}

void zNPCIncidentalPerformAction::updateBehavior(F32 dt)
{
    actionTimer -= dt;
}

void zNPCIncidentalPerformAction::exitBehavior()
{
    ((zNPCMelee*)owner)->incidentalPartner = NULL;
}

void zNPCIncidentalPerformAction::NoEnterCollision(zEntTrigger* trigger)
{
    owner->manager.setBehavior(owner->manager.getWaitNoEnterBehavior());
    ((zNPCMeleeWaitNoEnterVolume*)owner->manager.getWaitNoEnterBehavior())->SetNoEnterVolume(trigger);
}

void zNPCMelee::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(deathState, zNPCMeleeDeath);
    zNPC_ADD_BEHAVIOR(idleState, zNPCMeleeIdle);
    zNPC_ADD_BEHAVIOR(combatIdleState, zNPCMeleeCombatIdle);
    zNPC_ADD_BEHAVIOR(meleeAttackState, zNPCMeleeMeleeAttack);
    zNPC_ADD_BEHAVIOR(chooseAttackState, zNPCMeleeChooseAttack);
    zNPC_ADD_BEHAVIOR(chaseState, zNPCMeleeChase);
    zNPC_ADD_BEHAVIOR(shuffleAndTauntState, zNPCMeleeShuffleAndTaunt);
    zNPC_ADD_BEHAVIOR(stepInState, zNPCMeleeStepIn);
    zNPC_ADD_BEHAVIOR(projectileState, zNPCMeleeProjectile);
    zNPC_ADD_BEHAVIOR(frozenState, zNPCMeleeFrozen);
    zNPC_ADD_BEHAVIOR(thawState, zNPCMeleeThaw);
    zNPC_ADD_BEHAVIOR(carryState, zNPCMeleeCarry);
    zNPC_ADD_BEHAVIOR(frozenCarryState, zNPCMeleeFrozenCarry);
    zNPC_ADD_BEHAVIOR(frozenProjectileState, zNPCMeleeFrozenProjectile);
    zNPC_ADD_BEHAVIOR(scareState, zNPCMeleeScare);
    zNPC_ADD_BEHAVIOR(blockState, zNPCMeleeBlock);
    zNPC_ADD_BEHAVIOR(blockHitState, zNPCMeleeBlockHit);
    zNPC_ADD_BEHAVIOR(escapeNoEnterVolumeState, zNPCMeleeEscapeNoEnterVolume);
    zNPC_ADD_BEHAVIOR(waitNoEnterVolumeState, zNPCMeleeWaitNoEnterVolume);
    zNPC_ADD_BEHAVIOR(damageStandingState, zNPCMeleeDamageStanding);
    zNPC_ADD_BEHAVIOR(patrolState, zNPCMeleePatrol);
    zNPC_ADD_BEHAVIOR(coverState, zNPCMeleeCover);
    zNPC_ADD_BEHAVIOR(switchLeverState, zNPCMeleeSwitchLever);
    zNPC_ADD_BEHAVIOR(shieldState, zNPCMeleeShield);
    zNPC_ADD_BEHAVIOR(noticeState, zNPCMeleeNotice);
    zNPC_ADD_BEHAVIOR(defaultJumpSpawnState, zNPCMeleeDefaultJumpSpawn);
    zNPC_ADD_BEHAVIOR(runawayState, zNPCMeleeRunaway);
    zNPC_ADD_BEHAVIOR(runawayWaitState, zNPCMeleeRunawayWait);
    zNPC_ADD_BEHAVIOR(returnToAreaState, zNPCMeleeReturnToArea);
    zNPC_ADD_BEHAVIOR(waitInAreaState, zNPCMeleeWaitInArea);
    zNPC_ADD_BEHAVIOR(incidentalMoveToState, zNPCIncidentalMoveTo);
    zNPC_ADD_BEHAVIOR(incidentalPerformActionState, zNPCIncidentalPerformAction);
    zNPC_ADD_BEHAVIOR(jumpTransientState, zNPCMeleeJumpTransient);
    zNPCCommon::BuildStateMachine();
    idleState->addTest(noticeState, zNPCMeleeIdleToNoticeTest, "zNPCMeleeIdleToNoticeTest", 0.0f);
    idleState->addTest(interestingIdleState, zNPCCommonIdleToInterestingIdleTest, "zNPCCommonIdleToInterestingIdleTest", 0.0f);
    interestingIdleState->addTest(noticeState, zNPCMeleeIdleToNoticeTest, "zNPCMeleeIdleToNoticeTest", 0.0f);
    noticeState->addTest(chooseAttackState, zNPCMeleeNoticeToChooseAttackTest, "zNPCMeleeNoticeToChooseAttackTest", 0.0f);
    combatIdleState->addTest(blockState, zNPCMeleeEnterBlockTest, "zNPCMeleeEnterBlockTest", 0.0333f);
    combatIdleState->addTest(chooseAttackState, zNPCMelee_CombatIdleToChooseAttackTest, "zNPCMelee_CombatIdleToChooseAttackTest", 0.0f);
    combatIdleState->addTest(switchLeverState, zNPCMeleeEnterSwitchTest, "zNPCMeleeEnterSwitchTest", 0.0f);
    chooseAttackState->setFlags(zBEHAVIORFLAG_Attack);
    chooseAttackState->addTest(combatIdleState, zNPCMelee_CannotAttackTest, "zNPCMelee_CannotAttackTest", 0.0f);
    chooseAttackState->addTest(combatIdleState, zNPCMelee_NoTargetTest, "zNPCMelee_NoTargetTest", 0.0f);
    chooseAttackState->addTest(meleeAttackState, zNPCMelee_ChooseAttackToMeleeAttackTest, "zNPCMelee_ChooseAttackToMeleeAttackTest", 0.0f);
    chooseAttackState->addTest(combatIdleState, zNPCMelee_CannotChaseTest, "zNPCMelee_CannotChaseTest", 0.0f);
    chooseAttackState->addTest(stepInState, zNPCMelee_ChooseAttackToStepInTest, "zNPCMelee_ChooseAttackToStepInTest", 0.0f);
    chooseAttackState->addTest(chaseState, zNPCMelee_ChooseAttackToChaseTest, "zNPCMelee_ChooseAttackToChaseTest", 0.0f);
    chooseAttackState->addTest(returnToAreaState, zNPCMelee_ReturnToAreaTest, "zNPCMelee_ReturnToAreaTest", 0.0f);
    chooseAttackState->addTest(combatIdleState, AlwaysTrue, "AlwaysTrue", 0.0f);
    escapeNoEnterVolumeState->addTest(chooseAttackState, zNPCMelee_EscapeNoEnterVolumeToChooseAttackTest, "zNPCMelee_EscapeNoEnterVolumeToChooseAttackTest", 0.0f);
    waitNoEnterVolumeState->addTest(blockState, zNPCMeleeEnterBlockTest, "zNPCMeleeEnterBlockTest", 0.0333f);
    waitNoEnterVolumeState->addTest(chooseAttackState, zNPCMeleeWaitNoEnterVolumeToChooseAttackTest, "zNPCMeleeWaitNoEnterVolumeToChooseAttackTest", 0.0f);
    waitNoEnterVolumeState->addTest(blockState, zNPCMeleeEnterBlockTest, "zNPCMeleeEnterBlockTest", 0.0f);
    waitNoEnterVolumeState->addTest(meleeAttackState, zNPCMelee_ChaseToMeleeAttackTest, "zNPCMelee_ChaseToMeleeAttackTest", 0.0f);
    stepInState->setFlags(zBEHAVIORFLAG_Attack);
    stepInState->addTest(blockState, zNPCMeleeEnterBlockTest, "zNPCMeleeEnterBlockTest", 0.0333f);
    stepInState->addTest(combatIdleState, zNPCMelee_NoTargetTest, "zNPCMelee_NoTargetTest", 0.0f);
    stepInState->addTest(combatIdleState, zNPCMelee_CannotChaseTest, "zNPCMelee_CannotChaseTest", 0.0f);
    stepInState->addTest(meleeAttackState, zNPCMelee_StepInToMeleeAttackTest, "zNPCMelee_StepInToMeleeAttackTest", 0.0f);
    stepInState->addTest(chaseState, zNPCMelee_StepInToChaseTest, "zNPCMelee_StepInToChaseTest", 0.0f);
    stepInState->addTest(returnToAreaState, zNPCMelee_ReturnToAreaTest, "zNPCMelee_ReturnToAreaTest", 0.0f);
    shuffleAndTauntState->setFlags(zBEHAVIORFLAG_Attack);
    shuffleAndTauntState->addTest(blockState, zNPCMeleeEnterBlockTest, "zNPCMeleeEnterBlockTest", 0.0333f);
    shuffleAndTauntState->addTest(combatIdleState, zNPCMelee_NoTargetTest, "zNPCMelee_NoTargetTest", 0.0f);
    shuffleAndTauntState->addTest(combatIdleState, zNPCMelee_CannotChaseTest, "zNPCMelee_CannotChaseTest", 0.0f);
    shuffleAndTauntState->addTest(chooseAttackState, zNPCMelee_ShuffleAndTauntToChooseAttackTest, "zNPCMelee_ShuffleAndTauntToChooseAttackTest", 0.0f);
    shuffleAndTauntState->addTest(chaseState, zNPCMelee_ShuffleAndTauntToChaseTest, "zNPCMelee_ShuffleAndTauntToChaseTest", 0.0f);
    chaseState->setFlags(zBEHAVIORFLAG_Attack);
    chaseState->addTest(blockState, zNPCMeleeEnterBlockTest, "zNPCMeleeEnterBlockTest", 0.0333f);
    chaseState->addTest(combatIdleState, zNPCMelee_NoTargetTest, "zNPCMelee_NoTargetTest", 0.0f);
    chaseState->addTest(combatIdleState, zNPCMelee_CannotChaseTest, "zNPCMelee_CannotChaseTest", 0.0f);
    chaseState->addTest(shuffleAndTauntState, zNPCMelee_ChaseToShuffleAndTauntTest, "zNPCMelee_ChaseToShuffleAndTauntTest", 0.0f);
    chaseState->addTest(meleeAttackState, zNPCMelee_ChaseToMeleeAttackTest, "zNPCMelee_ChaseToMeleeAttackTest", 0.0f);
    chaseState->addTest(returnToAreaState, zNPCMelee_ReturnToAreaTest, "zNPCMelee_ReturnToAreaTest", 0.0f);
    shieldState->addTest(chooseAttackState, zNPCMeleeShieldToChooseAttackTest, "zNPCMeleeShieldToChooseAttackTest", 0.0f);
    meleeAttackState->setFlags(zBEHAVIORFLAG_Attack);
    meleeAttackState->addTest(combatIdleState, zNPCMelee_NoTargetTest, "zNPCMelee_NoTargetTest", 0.0f);
    meleeAttackState->addTest(shuffleAndTauntState, zNPCMelee_MeleeAttackToShuffleAndTauntTest, "zNPCMelee_MeleeAttackToShuffleAndTauntTest", 0.0f);
    meleeAttackState->addTest(combatIdleState, zNPCMelee_MeleeAttackToCombatIdleTest, "zNPCMelee_MeleeAttackToCombatIdleTest", 0.0f);
    projectileState->addTest(chooseAttackState, zNPCMelee_ProjectileToCombatIdleTest, "zNPCMelee_ProjectileToCombatIdleTest", 0.0f);
    frozenState->addTest(thawState, zNPCMelee_FrozenToThawTest, "zNPCMelee_FrozenToThawTest", 0.0f);
    thawState->addTest(chooseAttackState, zNPCMelee_ThawToChooseAttackTest, "zNPCMelee_ThawToChooseAttackTest", 0.0f);
    defaultJumpSpawnState->addTest(chooseAttackState, zNPCMeleeExitDefaultJumpSpawnTest, "zNPCMeleeExitDefaultJumpSpawnTest", 0.0f);
    scareState->addTest(chooseAttackState, zNPCMeleeExitScareTest, "zNPCMeleeExitScareTest", 0.0f);
    blockState->addTest(blockHitState, zNPCMeleeBlockToBlockHitTest, "zNPCMeleeBlockToBlockHitTest", 0.0f);
    blockState->addTest(combatIdleState, zNPCMeleeBlockToCombatIdleTest, "zNPCMeleeBlockToCombatIdleTest", 0.0f);
    blockHitState->addTest(blockState, zNPCMeleeBlockHitToBlockTest, "zNPCMeleeBlockHitToBlockTest", 0.0f);
    coverState->addTest(chooseAttackState, zNPCMeleeCoverToChooseAttackTest, "zNPCMeleeCoverToChooseAttackTest", 0.0f);
    damageStandingState->addTest(runawayState, zNPCMelee_DamageStandingToRunawayTest, "zNPCMelee_DamageStandingToRunawayTest", 0.0f);
    damageStandingState->addTest(combatIdleState, zNPCMeleeDamageStandingExitTest, "zNPCMeleeDamageStandingExitTest", 0.0f);
    switchLeverState->addTest(combatIdleState, zNPCMeleeSwitchLeverToCombatIdleTest, "zNPCMeleeSwitchLeverToCombatIdleTest", 0.0f);
    runawayState->addTest(runawayWaitState, zNPCMelee_RunawayToRunawayWaitTest, "zNPCMelee_RunawayToRunawayWaitTest", 0.0f);
    runawayState->addTest(blockState, zNPCMeleeEnterBlockTest, "zNPCMeleeEnterBlockTest", 0.0333f);
    runawayWaitState->addTest(returnToAreaState, zNPCMelee_ReturnToAreaTest, "zNPCMelee_ReturnToAreaTest", 0.0f);
    runawayWaitState->addTest(chooseAttackState, zNPCMelee_RunawayWaitToChooseAttackTest, "zNPCMelee_RunawayWaitToChooseAttackTest", 0.0f);
    returnToAreaState->addTest(waitInAreaState, zNPCMelee_ReturnToAreaToWaitInAreaTest, "zNPCMelee_ReturnToAreaToWaitInAreaTest", 0.0f);
    waitInAreaState->addTest(combatIdleState, zNPCMelee_WaitInAreaToCombatIdleTest, "zNPCMelee_WaitInAreaToCombatIdleTest", 0.0f);
    incidentalMoveToState->addTest(incidentalPerformActionState, zNPCMelee_IncidentalMoveToToIncidentalPerformActionTest, "zNPCMelee_IncidentalMoveToToIncidentalPerformActionTest", 0.0f);
    incidentalMoveToState->addTest(chooseAttackState, zNPCMelee_BreakIncidentalTest, "zNPCMelee_BreakIncidentalTest", 0.0f);
    incidentalPerformActionState->addTest(combatIdleState, zNPCMelee_IncidentalPerformActionToCombatIdleTest, "zNPCMelee_IncidentalPerformActionToCombatIdleTest", 0.0f);
    incidentalPerformActionState->addTest(combatIdleState, zNPCMelee_BreakIncidentalTest, "zNPCMelee_BreakIncidentalTest", 0.0f);
}

void zNPCMelee::SetDefaultAndEventStates()
{
    zNPCCommon::SetDefaultAndEventStates();
    manager.setDefaultBehavior(idleState);
    manager.setDeathBehavior(deathState);
    manager.setNoEnterBehavior(escapeNoEnterVolumeState, waitNoEnterVolumeState);
    manager.setJumpBehavior(jumpTransientState);
    manager.setDamageBehavior(damageStandingState);
    manager.setProjectileBehavior(projectileState);
    manager.setCarryBehavior(carryState, projectileState);
    manager.setFrozenBehavior(frozenState, thawState);
    manager.setFrozenCarryBehavior(frozenCarryState, frozenProjectileState);
    manager.setBlockBehavior(blockState);
    manager.setBlockHitBehavior(blockHitState);
    manager.setCoverBehavior(coverState);
    manager.setShieldBehavior(shieldState);
}

zNPCMelee::zNPCMelee()
{
    deathState = NULL;
    idleState = NULL;
    combatIdleState = NULL;
    meleeAttackState = NULL;
    chooseAttackState = NULL;
    chaseState = NULL;
    shuffleAndTauntState = NULL;
    stepInState = NULL;
    projectileState = NULL;
    frozenState = NULL;
    thawState = NULL;
    carryState = NULL;
    frozenCarryState = NULL;
    frozenProjectileState = NULL;
    scareState = NULL;
    blockState = NULL;
    blockHitState = NULL;
    escapeNoEnterVolumeState = NULL;
    waitNoEnterVolumeState = NULL;
    jumpTransientState = NULL;
    damageStandingState = NULL;
    patrolState = NULL;
    coverState = NULL;
    shieldState = NULL;
    noticeState = NULL;
    defaultJumpSpawnState = NULL;
    runawayState = NULL;
    runawayWaitState = NULL;
    returnToAreaState = NULL;
    waitInAreaState = NULL;
    incidentalMoveToState = NULL;
    incidentalPerformActionState = NULL;
}

xHierarchyBoundInitData sNPCMeleeCharacterBounds[] = {
    { 6, 0.5f, zHT_LEFT },
    { 12, 0.5f, zHT_RIGHT },
    { 2, 0.7f, zHT_FRONT },
    { 3, 0.6f, zHT_FRONT },
    { 19, 0.3f, zHT_LEFT },
    { 20, 0.3f, zHT_LEFT },
    { 23, 0.3f, zHT_RIGHT },
    { 24, 0.3f, zHT_RIGHT },
    { -2, 0.0f, 0 },
};

static zCombatAttack sMeleeCombatAttackBasic[1];
static zCombatAttack sMeleeCombatAttackElite[2];

static zNPCCombatInitData sMeleeCombatInitDataBasic = {
    sNPCMeleeCharacterBounds, 1.3f, sMeleeCombatAttackBasic, ARRAY_LENGTH(sMeleeCombatAttackBasic)
};
static zNPCCombatInitData sMeleeCombatInitDataElite = {
    sNPCMeleeCharacterBounds, 1.3f, sMeleeCombatAttackElite, ARRAY_LENGTH(sMeleeCombatAttackElite)
};

static void SetupClubAttacks(zCombatAttack* attacks, S32 index, U32 state, S16 damage, F32 attackStart, F32 attackEnd, F32 attackRadius)
{
    zCombatAttack* attack = &attacks[index];
    attack->state = state;
    attack->attackStart = attackStart;
    attack->attackEnd = attackEnd;
    attack->attackRadius = attackRadius;
    attack->damage = damage;
    attack->source = zHS_ENEMY_DAMAGE;
    attack->velocityAway = 8.0f;
    attack->hitBones[0].bone = 16;
    attack->hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
}

void zNPCMelee::InitCombatAttacks()
{
    SetupClubAttacks(sMeleeCombatAttackBasic, 0, xStrHash("RA_T_AttackOver"), 10, 1.3f, 1.55f, 1.0f);
    sMeleeCombatAttackBasic[0].hitBones[1].bone = 16;
    sMeleeCombatAttackBasic[0].hitBones[1].boneOffset.assign(-1.0f, 0.0f, 0.0f);
    SetupClubAttacks(sMeleeCombatAttackElite, 0, xStrHash("RA_T_AttackSwing"), 15, 1.2f, 1.9f, 1.0f);
    SetupClubAttacks(sMeleeCombatAttackElite, 1, xStrHash("RA_T_AttackMulti"), 10, 1.2f, 2.1f, 1.0f);

    ResetHitReactionTable(NPC_TYPE_HUMANOID, zHR_FlyBack, zHR_Smash);
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_ICE_GLIDE_LEVEL1] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_ICE_GLIDE_LEVEL2] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_ICE_GLIDE_LEVEL3] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_INCREDISLAM_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_INCREDISLAM_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_INCREDISLAM_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL1] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL3] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_LEDGE_UP] = zHR_Damage;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_DODGE_ROLL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_DODGE_ROLL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_DODGE_ROLL_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_NUKE_MRI] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_NUKE_FRO] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Normal][zHS_THROW] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_INCREDISLAM_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_INCREDISLAM_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_INCREDISLAM_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_LEDGE_UP] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL1] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL2] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL3] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_NUKE_MRI] = zHR_Smash;
    hitReactionTable[NPC_TYPE_HUMANOID][zHRS_Frozen][zHS_NUKE_FRO] = zHR_Smash;
}

zNPCCombatInitData* zNPCMelee::GetCombatData()
{
    U32 variant = GetVariant();
    if (variant == 0) {
        return &sMeleeCombatInitDataBasic;
    } else if (variant == 1) {
        return &sMeleeCombatInitDataElite;
    }
    return &sMeleeCombatInitDataBasic;
}

void zNPCMelee::SetCombat()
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

void zNPCMelee::SetVariantFlags()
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

void zNPCMelee::reset()
{
    zNPCCommon::reset();
    sparkTimer = 0.0f;
    smokeTimer = 0.0f;
    smokeIdxA = SparksGetRandomIdx();
    smokeIdxB = SparksGetRandomIdx();
    incidentalPartner = NULL;
}

void zNPCMelee::init(zNPCInstance* init_inst)
{
    zNPCCommon::init(init_inst);
    damageSmokeEmitRemaining = 0.0f;
    weaponSmokeEmitRemaining = 0.0f;
    manager.createTransientStack(4);
    BuildStateMachine();
    SetDefaultAndEventStates();
    SetCombat();
    SetVariantFlags();

    weaponSmokePos.x = HUGE;
    weaponSmokePos.y = HUGE;
    weaponSmokePos.z = HUGE;

    sNPCMeleeLightDustConfig = zFX::light_dust::default_config;
    sNPCMeleeLightDustConfig.emit_rate = 100.0f;
    sNPCMeleeLightDustConfig.fade_start = 0.2f;
    sNPCMeleeLightDustConfig.glow = 0.4f;
    sNPCMeleeLightDustConfig.max_life = 0.4f;
    sNPCMeleeLightDustConfig.min_life = 0.4f;
    sNPCMeleeLightDustConfig.max_size = 0.25f;
    sNPCMeleeLightDustConfig.min_size = 0.25f;
    sNPCMeleeLightDustConfig.size_delta = 1.5f;
    sNPCMeleeLightDustConfig.slow = 40.0f;
    sNPCMeleeLightDustConfig.velocity_min = 7.0f;
    sNPCMeleeLightDustConfig.velocity_max = 9.0f;

    sNPCMeleeFootstepDustConfig = zFX::light_dust::default_config;
    sNPCMeleeFootstepDustConfig.emit_rate = 150.0f;
    sNPCMeleeFootstepDustConfig.fade_start = 0.2f;
    sNPCMeleeFootstepDustConfig.glow = 0.06f;
    sNPCMeleeFootstepDustConfig.max_life = 0.4f;
    sNPCMeleeFootstepDustConfig.min_life = 0.4f;
    sNPCMeleeFootstepDustConfig.max_size = 0.25f;
    sNPCMeleeFootstepDustConfig.min_size = 0.25f;
    sNPCMeleeFootstepDustConfig.size_delta = 1.5f;
    sNPCMeleeFootstepDustConfig.slow = 40.0f;
    sNPCMeleeFootstepDustConfig.velocity_min = 3.5f;
    sNPCMeleeFootstepDustConfig.velocity_max = 4.5f;

    sNPCMeleeShuffleDustConfig = zFX::light_dust::default_config;
    sNPCMeleeShuffleDustConfig.emit_rate = 75.0f;
    sNPCMeleeShuffleDustConfig.fade_start = 0.2f;
    sNPCMeleeShuffleDustConfig.glow = 0.06f;
    sNPCMeleeShuffleDustConfig.max_life = 0.4f;
    sNPCMeleeShuffleDustConfig.min_life = 0.4f;
    sNPCMeleeShuffleDustConfig.max_size = 0.25f;
    sNPCMeleeShuffleDustConfig.min_size = 0.25f;
    sNPCMeleeShuffleDustConfig.size_delta = 1.5f;
    sNPCMeleeShuffleDustConfig.slow = 40.0f;
    sNPCMeleeShuffleDustConfig.velocity_min = 3.0f;
    sNPCMeleeShuffleDustConfig.velocity_max = 4.0f;

    sNPCMeleeEliteWeaponSmokeConfig = zFX::light_dust::default_config;
    sNPCMeleeEliteWeaponSmokeConfig.emit_rate = 120.0f;
    sNPCMeleeEliteWeaponSmokeConfig.fade_start = 0.8f;
    sNPCMeleeEliteWeaponSmokeConfig.glow = 0.9f;
    sNPCMeleeEliteWeaponSmokeConfig.max_life = 0.7f;
    sNPCMeleeEliteWeaponSmokeConfig.min_life = 0.5f;
    sNPCMeleeEliteWeaponSmokeConfig.max_size = 0.25f;
    sNPCMeleeEliteWeaponSmokeConfig.min_size = 0.25f;
    sNPCMeleeEliteWeaponSmokeConfig.size_delta = 1.2f;
    sNPCMeleeEliteWeaponSmokeConfig.slow = 40.0f;
    sNPCMeleeEliteWeaponSmokeConfig.velocity_min = 3.0f;
    sNPCMeleeEliteWeaponSmokeConfig.velocity_max = 4.0f;
    sNPCMeleeEliteWeaponSmokeConfig.r = 128;
    sNPCMeleeEliteWeaponSmokeConfig.g = 128;
    sNPCMeleeEliteWeaponSmokeConfig.b = 128;

    sNPCDamageSmokeConfig = zFX::light_dust::default_config;
    sNPCDamageSmokeConfig.emit_rate = 80.0f;
    sNPCDamageSmokeConfig.fade_start = 0.5f;
    sNPCDamageSmokeConfig.glow = 0.8f;
    sNPCDamageSmokeConfig.max_life = 1.7f;
    sNPCDamageSmokeConfig.min_life = 1.5f;
    sNPCDamageSmokeConfig.max_size = 0.25f;
    sNPCDamageSmokeConfig.min_size = 0.25f;
    sNPCDamageSmokeConfig.size_delta = 0.0f;
    sNPCDamageSmokeConfig.slow = 1.0f;
    sNPCDamageSmokeConfig.velocity_min = 0.0f;
    sNPCDamageSmokeConfig.velocity_max = 0.0f;
    sNPCDamageSmokeConfig.r = 64;
    sNPCDamageSmokeConfig.g = 64;
    sNPCDamageSmokeConfig.b = 64;
    sNPCDamageSmokeConfig.start_velocity.x = 0.0f;
    sNPCDamageSmokeConfig.start_velocity.y = 1.5f;
    sNPCDamageSmokeConfig.start_velocity.z = 0.0f;

    if (GetNPCType() == eNPCType_Humanoid && !zNPCFootstepsManager::GetTable(eNPCType_Humanoid)) {
        const char* shrapnelName;

        GetParameter("RunShrapnelL", &shrapnelName, "");
        zShrapnelAsset* fragL = strcmp(shrapnelName, "") != 0 ? (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName)) : NULL;

        GetParameter("RunShrapnelR", &shrapnelName, "");
        zShrapnelAsset* fragR = strcmp(shrapnelName, "") != 0 ? (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName)) : NULL;

        sNPCMeleeFootstepTable[0].frag = fragL;
        sNPCMeleeFootstepTable[1].frag = fragR;
        sNPCMeleeFootstepTable[2].frag = fragL;
        sNPCMeleeFootstepTable[3].frag = fragR;
        zNPCFootstepsManager::RegisterTable(eNPCType_Humanoid, sNPCMeleeFootstepTable);
    }

    if (GetNPCType() == eNPCType_Humanoid && GetVariant() == 0) {
        zNPCHammerShockWave.maxTime = 0.3f;
        zNPCHammerShockWave.maxScale.assign(8.0f, 8.0f, 8.0f);
        if (zNPCLevelSpecificIsIceLevel()) {
            zNPCHammerShockWave.modelFile = xModelFindAtomic(xStrHash("fx_molebot_slam_shock_icy"));
        }
        if (zNPCLevelSpecificIsMetalLevel()) {
            zNPCHammerShockWave.modelFile = xModelFindAtomic(xStrHash("fx_molebot_slam_shock"));
        }
        if (zNPCLevelSpecificIsDirtLevel()) {
            zNPCHammerShockWave.modelFile = xModelFindAtomic(xStrHash("fx_molebot_slam_shock"));
        }
        zNPCHammerShockWave.surface = (xSurface*)xSTFindAsset(xStrHash("TEMP_SHOCKWAVE_SURF"));

        static const xDecal::curve_node decalCurve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } }
        };

        memset(&decalContext, 0, sizeof(decalContext));
        decalResponseCurve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));

        decalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
        decalContext.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        decalContext.uv[0].assign(0.0f, 0.0f);
        decalContext.uv[1].assign(1.0f, 1.0f);
        if (zNPCLevelSpecificIsIceLevel()) {
            decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_molebot_slam_decal_icy"));
        }
        if (zNPCLevelSpecificIsMetalLevel()) {
            decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_molebot_slam_decal_metal"));
        }
        if (zNPCLevelSpecificIsDirtLevel()) {
            decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_molebot_slam_decal"));
        }
        decalContext.curve = &decalResponseCurve;
        decalContext.life = 5.0f;
        decalContext.max_dist = 1.0f;
        decalContext.size.assign(3.0f, 3.0f);
    }
}

void zNPCMelee::create_anim_table(xAnimTable* table)
{
    zNPCMeleeIdle::create_anim_table(table);
    zNPCMeleeCombatIdle::create_anim_table(table);
    zNPCMeleeChase::create_anim_table(table);
    zNPCMeleeMeleeAttack::create_anim_table(table);
    zNPCMeleeProjectile::create_anim_table(table);
    zNPCMeleeShuffleAndTaunt::create_anim_table(table);
    zNPCMeleeStepIn::create_anim_table(table);
    zNPCMeleeFrozen::create_anim_table(table);
    zNPCMeleeThaw::create_anim_table(table);
    zNPCMeleeCarry::create_anim_table(table);
    zNPCMeleeFrozenCarry::create_anim_table(table);
    zNPCMeleeFrozenProjectile::create_anim_table(table);
    zNPCMeleeScare::create_anim_table(table);
    zNPCMeleeBlock::create_anim_table(table);
    zNPCMeleeBlockHit::create_anim_table(table);
    zNPCMeleeEscapeNoEnterVolume::create_anim_table(table);
    zNPCMeleeWaitNoEnterVolume::create_anim_table(table);
    zNPCMeleeDamageStanding::create_anim_table(table);
    zNPCMeleePatrol::create_anim_table(table);
    zNPCMeleeCover::create_anim_table(table);
    zNPCMeleeSwitchLever::create_anim_table(table);
    zNPCMeleeShield::create_anim_table(table);
    zNPCMeleeNotice::create_anim_table(table);
    zNPCMeleeJumpBase::create_anim_table(table);
    zNPCMeleeJumpTransient::create_anim_table(table);
    zNPCMeleeDefaultJumpSpawn::create_anim_table(table);
    zNPCIncidentalPerformAction::create_anim_table(table);
    zNPCCommon::create_anim_table(table);
}

U32 zNPCMelee::GetVariant()
{
    return inst->get_npc_asset()->npcFlags & 0x1;
}

void zNPCMelee::NPCFXUpdate(F32 dt)
{
    zNPCCommon::NPCFXUpdate(dt);
    NPCFXdt += dt;

    if (GetVariant() == 1 && (manager.getCurrentBehavior()->inAnimState("RA_T_AttackSwing", 0.0f, NULL) ||
                              manager.getCurrentBehavior()->inAnimState("RA_T_AttackMulti", 0.0f, NULL))) {
        xVec3 offset;
        offset.y = 0.45f;
        offset.z = 0.0f;
        offset.x = 0.45f;
        xVec3 pos = get_bone_world_position_offset(15, offset);
        if (weaponSmokePos.x != HUGE && weaponSmokePos.y != HUGE && weaponSmokePos.z != HUGE) {
            zFX::light_dust::emit_line(weaponSmokePos, pos, *xEntGetUpDirection(this), weaponSmokeEmitRemaining, g_O3, dt,
                                       &sNPCMeleeEliteWeaponSmokeConfig);
        } else {
            zFX::light_dust::emit(pos, *xEntGetUpDirection(this), weaponSmokeEmitRemaining, g_O3, 0.0f,
                                  &sNPCMeleeEliteWeaponSmokeConfig);
        }
        weaponSmokePos = pos;
    } else if (GetVariant() == 1 && NPCFXdt > 1.0f) {
        NPCFXdt -= 1.0f + xrand_RandomFloatRange(0.0f, 0.2f);
        F32 emitRemaining = 1.0f;
        xVec3 offset;
        offset.y = 0.45f;
        offset.z = 0.0f;
        offset.x = 0.45f;
        xVec3 pos = get_bone_world_position_offset(15, offset);
        zFX::light_dust::emit(pos, *xEntGetUpDirection(this), emitRemaining, g_O3, 0.0f, &sNPCMeleeEliteWeaponSmokeConfig);
        weaponSmokePos = pos;
    }
}

bool zNPCMelee::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                            U32 to_param_widget_id)
{
    if (manager.getCurrentBehavior() == manager.getDeathBehavior() && to_event != eEventKilled &&
        to_event != eEventReset) {
        return true;
    }

    switch (to_event) {
    case eEventPlayerHit:
        if (zCombatGetActiveDamageInfo()) {
            return true;
        }
        return true;

    case eEventNPCPlayAnim:
        zAnimCustomPlay(to_param_widget_id, model, 0, false, 0.0f, 0.0f, 1.0f);
        return true;

    case eEventNPCEnterIdleSpawn:
        if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }

        activate();
        manager.setBehavior(idleState);
        ExitingSpawnState();
        ForceAnimSystemUpdate();
        return true;

    case eEventNPCEnterCustomAnimSpawn:
    {
        if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }

        activate();
        xEntShow(this);
        perception.ForceCompleteUpdate();
        perception.UpdateBasics(0.033333335f);
        perception.UpdateComplete(0.033333335f, false);
        manager.setBehavior(chooseAttackState);
        ((zNPCCustomAV*)to_param_widget)->SetSpawnCustomAV(id);

        zTransientNodeData transientData;
        transientData.contextDataPtr[0] = to_param_widget;
        transientData.contextDataS32[0] = 1;
        manager.PushTransient(playCustomTransient, &transientData);
        ForceAnimSystemUpdate();
        return true;
    }

    case eEventNPCEnterRunningSpawn:
        if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }

        activate();
        xEntShow(this);
        perception.ForceCompleteUpdate();
        perception.UpdateBasics(0.033333335f);
        perception.UpdateComplete(0.033333335f, false);
        manager.setBehavior(chaseState);
        ExitingSpawnState();
        ForceAnimSystemUpdate();
        return true;

    case eEventNPCEnterScare:
    {
        if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }

        activate();

        xVec3 target;
        target.AddScale(frame->mat.pos, frame->mat.at, to_param[0]);
        zMeshPosition meshPos(navigation_behavior->GetMeshPosition());
        if (!meshPos.UpdatePositionAutoY(target)) {
            return false;
        }

        xVec3 dest;
        xVec3Copy(&dest, &meshPos.GetPoint());

        U32 animID = to_param_widget_id;
        for (S32 i = 0; i < 4; i++) {
            if (animID) {
                scareState->SetCustomAnim(animID, i);
            }
            animID = zAnimCustomGetNextID(animID);
        }

        scareState->JumpInit(dest, to_param[1]);
        manager.setBehavior(scareState);
        ForceAnimSystemUpdate();
        return true;
    }

    case eEventNPCEnterDefaultJumpSpawn:
    {
        if (!inst->StoreSpawnInfo(from, to, to_event, to_param, to_param_widget, to_param_widget_id)) {
            return true;
        }

        activate();

        xVec3 target;
        target.AddScale(frame->mat.pos, frame->mat.at, to_param[0]);
        zMeshPosition meshPos(navigation_behavior->GetMeshPosition());
        if (!meshPos.UpdatePositionAutoY(target)) {
            return false;
        }

        xVec3 dest;
        xVec3Copy(&dest, &meshPos.GetPoint());
        defaultJumpSpawnState->JumpInit(dest, to_param[1]);
        manager.setBehavior(defaultJumpSpawnState);
        ForceAnimSystemUpdate();
        return true;
    }

    case eEventNPCRetreatToCover:
        ((zNPCMeleeCover*)manager.getCoverBehavior())->SetCoverPoint((zNPCCoverPoint*)to_param_widget);
        manager.setBehavior(manager.getCoverBehavior());
        return true;

    case eEventNPCMoveToReset:
        manager.ResetTransients(false);
    case eEventNPCMoveTo:
    {
        zTransientNodeData transientData;
        transientData.contextDataPtr[0] = (void*)zANIM_CS_L_Run01;
        transientData.contextDataPtr[1] = (void*)xStrHash("BU_T_Alert01");
        transientData.contextDataPtr[2] = to_param_widget;
        manager.PushTransient(moveToTransient, &transientData);
        return true;
    }

    case eEventNPCAttackPlayer:
        perception.ResetWidgetTarget();
        manager.setBehavior(chooseAttackState);
        return true;

    case eEventNPCPatrol:
        activate();
        patrolState->SetTargetMovePoint(to_param_widget);
        manager.setBehavior(patrolState);
        return true;

    case eEventNPCAttackWidgetSmashMe:
        perception.SetSmashMeWidgetTarget(
            to_param_widget->baseType == eBaseTypeNPC ? (xEnt*)((zNPCInstance*)to_param_widget)->get_data()
                                                      : (xEnt*)to_param_widget);
        manager.setBehavior(combatIdleState);
        return true;

    case eEventNPCAttackWidget:
        perception.SetWidgetTarget(
            to_param_widget->baseType == eBaseTypeNPC ? (xEnt*)((zNPCInstance*)to_param_widget)->get_data()
                                                      : (xEnt*)to_param_widget,
            false);
        manager.setBehavior(combatIdleState);
        return true;

    case eEventNPCAttackWidgetForever:
        perception.SetWidgetTarget(
            to_param_widget->baseType == eBaseTypeNPC ? (xEnt*)((zNPCInstance*)to_param_widget)->get_data()
                                                      : (xEnt*)to_param_widget,
            true);
        manager.setBehavior(combatIdleState);
        return true;

    case eEventNPCLeverOn:
    {
        zSwitchLeverState state = ((zSwitchLever*)to_param_widget)->GetState();
        if (state == eSwitchLeverOff || state == eSwitchLeverSwitchingOff) {
            lever = (zSwitchLever*)to_param_widget;
            leverAction = 1;
            manager.setBehavior(switchLeverState);
        }
        return true;
    }

    case eEventNPCLeverOff:
    {
        zSwitchLeverState state = ((zSwitchLever*)to_param_widget)->GetState();
        if (state == eSwitchLeverOn || state == eSwitchLeverSwitchingOn) {
            lever = (zSwitchLever*)to_param_widget;
            leverAction = 2;
            manager.setBehavior(switchLeverState);
        }
        return true;
    }

    case eEventNPCLeverIgnore:
        IgnoreLever();
        return true;

    case eEventNPCCeaseToExist:
        manager.setBehavior(manager.getDeathBehavior());
        return true;

    case eEventNPCDeathDamage:
    {
        zCombat* combat = get_combat();
        xVec3 dir, knockback;
        if (to_param_widget) {
            xVec3Copy(&dir, (xVec3*)to_param_widget);
            dir.Sub(*xEntGetPos(this));
            dir.normalize();

            xVec3Copy(&knockback, &dir);
            if (knockback.y < 1.5f) {
                knockback.y = 1.5f;
                knockback.normalize();
            }
            if (to_param[0] != 0.0f) {
                knockback.x *= to_param[0];
                knockback.z *= to_param[0];
            }
            if (to_param[1] != 0.0f) {
                knockback.y *= to_param[1];
            }

            damage(zCombatDamageInfo(NULL, combat->currentHitPoints, zHS_EVENT, zHT_GENERAL, knockback, xVec3::m_Null,
                                     dir, 0));
        } else {
            xVec3Copy(&dir, xEntGetFacingDirection(this));
            xVec3Inv(dir);

            xVec3Copy(&knockback, &dir);
            if (knockback.y < 1.5f) {
                knockback.y = 1.5f;
                knockback.normalize();
            }

            damage(zCombatDamageInfo(NULL, combat->currentHitPoints, zHS_LASERBEAM, zHT_GENERAL, knockback,
                                     xVec3::m_Null, dir, 0));
        }
        return true;
    }

    case eEventNPCGotoIdle:
        manager.setBehavior(idleState);
        return true;

    case eEventNPCGotoCombatIdle:
        manager.setBehavior(combatIdleState);
        return true;

    case eEventNPCGotoChase:
        manager.setBehavior(chaseState);
        return true;

    case eEventNPCIsStuck:
    {
        zMeshCircle* threat = navigation_behavior->get_current_threat();
        F32 dist2 = HUGE;
        if (threat) {
            dist2 = xEntGetPos(this)->Distance2(threat->GetCenter());
        }
        if (dist2 <= xsqr(5.0f)) {
            zEntEvent(this, eEventNPCIsStuck, this, eEventNPCAttackWidget, NULL, threat->ownerEntity,
                      threat->ownerEntity->id);
            navigation_behavior->reset_stuck();
        }
        return true;
    }
    }

    return zNPCCommon::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zNPCMelee::IgnoreLever()
{
    lever = NULL;
    leverAction = 0;
}

F32 zNPCMelee::weaponGetMaxRange()
{
    return 2.0f;
}

F32 zNPCMelee::GetShuffleAndTauntWaitTime()
{
    return zNPCLevelSpecificGetShuffleWaitTimer();
}

void zNPCMelee::ProjectileCollisionOn()
{
    if (manager.getCurrentBehavior() == manager.getProjectileBehavior() ||
        manager.getCurrentBehavior() == manager.getThrowBehavior()) {
        chkby |= k_XENT_COLLTYPE_NPC;
    }
}

void zNPCMelee::ProjectileCollisionOff()
{
    if (manager.getCurrentBehavior() == manager.getProjectileBehavior() ||
        manager.getCurrentBehavior() == manager.getThrowBehavior()) {
        chkby &= (U8)~k_XENT_COLLTYPE_NPC;
    }
}

void zNPCMelee::SetProjectileExtControl(bool extControl)
{
    if (get_current_behavior() == manager.getProjectileBehavior()) {
        zNPCMeleeProjectile* projectile = (zNPCMeleeProjectile*)manager.getProjectileBehavior();
        if (extControl) {
            projectile->flags |= 0x40;
            xVec3Copy(&projectile->rotVec, (xVec3*)&model->Mat->pos);
        } else {
            projectile->flags &= ~0x40;
            xVec3Init(&projectile->rotVec, 0.0f, 0.0f, 0.0f);
            xVec3Init(&projectile->vel, 0.0f, 0.0f, 0.0f);
        }
    }
}

static const U32 sMeleeSparkBones[NUM_MELEE_SPARK_BONES] = { 4, 5, 6, 7, 2, 3, 2, 10, 11, 12, 13 };

const U32* zNPCMelee::SparksGetBones()
{
    return sMeleeSparkBones;
}

S32 zNPCMelee::SparksGetLeftIdx()
{
    return 2;
}

S32 zNPCMelee::SparksGetGeneralIdx()
{
    return 5;
}

S32 zNPCMelee::SparksGetRightIdx()
{
    return 8;
}

S32 zNPCMelee::SparksGetRandomIdx()
{
    SparksGetBones();
    return xrand_RandomRange(0, NUM_MELEE_SPARK_BONES - 1);
}

void zNPCMelee::damage(const zCombatDamageInfo& damageInfo)
{
    if (inst->ShouldIgnoreAllDamage()) {
        return;
    }

    if (damageInfo.target == zHT_LEFT) {
        emit_sparks(SparksGetLeftIdx(), damageInfo.damage);
    } else if (damageInfo.target == zHT_RIGHT) {
        emit_sparks(SparksGetRightIdx(), damageInfo.damage);
    } else {
        emit_sparks(SparksGetGeneralIdx(), damageInfo.damage);
    }

    if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer && valid_damage(damageInfo)) {
        zPlayer* player = (zPlayer*)damageInfo.from;
        if (manager.getCurrentBehavior() == meleeAttackState &&
            perception.GetPriorityTarget() == player->GetOtherPlayer()) {
            zOneLinerSystemPlay(player, zOLT_Saves);
        }
    }

    zNPCCommon::damage(damageInfo);
}

void zNPCMelee::emit_sparks(S32 index, S32 amount)
{
    const U32* bones = SparksGetBones();
    if (index < 0) {
        index = 0;
    }
    if (index >= NUM_MELEE_SPARK_BONES) {
        index = NUM_MELEE_SPARK_BONES - 1;
    }

    U32 roll = xrand_RandomInt32() & 0xFF;
    if (roll > 0x7F) {
        S32 sparksType = zExplosion::find_type(HASH_Driller_Sparks);
        S32 sparks2Type = zExplosion::find_type(HASH_Driller_Sparks2);
        S32 type = amount > 17 ? sparksType : sparks2Type;

        U32 bone = bones[index] + 1;
        xMat4x3 mat;
        xModelGetBoneMat(mat, *model, bone);
        xVec3 loc;
        loc = mat.pos;

        for (S32 i = 0; i < MAX_MELEE_SPARKS; i++) {
            if (sparks[i].time == 0.0f) {
                sparks[i].time = 1.0f;
                sparks[i].bone = bone;
                sparks[i].emitter.start(type, loc);
                break;
            }
        }
    } else if (roll < 0x40) {
        emit_sparks(index - 1, amount >> 1);
    } else {
        emit_sparks(index + 1, amount >> 1);
    }
}

void zNPCMelee::emit_damage_smoke(S32 index, xVec3& pos, S32)
{
    if (commonFlags.noDamageSmoke) {
        return;
    }

    const U32* bones = SparksGetBones();
    if (index < 0) {
        index = 0;
    }
    if (index >= NUM_MELEE_SPARK_BONES) {
        index = NUM_MELEE_SPARK_BONES - 1;
    }

    xMat4x3 mat;
    xModelGetBoneMat(mat, *model, bones[index] + 1);
    xVec3 loc;
    loc = mat.pos;
    loc.x += xrand_RandomFloatRange(-0.1f, 0.1f);
    loc.y += xrand_RandomFloatRange(-0.1f, 0.1f);
    loc.z += xrand_RandomFloatRange(-0.1f, 0.1f);

    zFX::light_dust::emit_line(pos, loc, *xEntGetUpDirection(this), damageSmokeEmitRemaining, g_O3, globals.update_dt,
                               &sNPCDamageSmokeConfig);
    pos = loc;
}

bool zNPCMelee::ShouldDisplayDamageVisual()
{
    behavior* current = manager.getCurrentBehavior();
    if (current == frozenState || current == frozenCarryState || current == frozenProjectileState) {
        return false;
    }
    return true;
}

bool zNPCMelee::ShouldEscapeGrab()
{
    if (manager.getCurrentBehavior() == manager.getCarryBehavior()) {
        return ((zNPCMeleeCarry*)manager.getCarryBehavior())->ShouldEscapeGrab();
    } else if (manager.getCurrentBehavior() == manager.getFrozenCarryBehavior()) {
        return ((zNPCMeleeFrozenCarry*)manager.getFrozenCarryBehavior())->ShouldEscapeGrab();
    }
    return false;
}

U32 zNPCMelee::GetInterestingIdleAnimID(U32 index)
{
    switch (index) {
    case 0:
        return xStrHash("BU_L_Wait01");
    case 1:
        return xStrHash("RA_T_AttackOver");
    }
    return 0;
}

U32 zNPCMelee::GetInterestingMovementAnimID(U32 index)
{
    switch (index) {
    case 0:
        return xStrHash("SA_L_Walk01");
    case 1:
        return xStrHash("SA_L_Walk01");
    }
    return 0;
}

F32 zNPCMelee::GetInterestingIdleAnimTime(U32 index)
{
    switch (index) {
    case 0:
        return 0.0f;
    case 1:
        return 0.0f;
    }
    return 0.0f;
}

static bool sShockwaveUT13;

void zNPCMelee::cinfxUpdateUT13(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (fxrec->flg_stat & 0x4) {
        sShockwaveUT13 = false;
    }

    if (killit) {
        fxrec->flg_stat |= 0x2;
    }
}

void zNPCMelee::cinfxAnimateUT13(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    if (!sShockwaveUT13) {
        sShockwaveUT13 = true;

        const xMat4x3* bone_mat = (const xMat4x3*)&animMat[fxrec->index.idx_bone];
        const xMat4x3* root_mat = (const xMat4x3*)animMat;

        xMat4x3 mat;
        if (fxrec->index.idx_bone == 0) {
            mat = *root_mat;
        } else {
            xMat4x3Mul(&mat, bone_mat, root_mat);
        }

        xMat3x3SMul(&mat, root_mat, 0.6f);
        zFXShockwaveStart(&zNPCHammerShockWave, mat.pos, 1.0f);
    }
}

void zNPCMelee::cinfxRenderUT13(const zCutsceneMgr*, NCINEntry*)
{
}

void zNPCMelee::InterestingIdleFX(U32 index)
{
    switch (index) {
    case 0:
        return;
    case 1:
        if (GetNPCType() == eNPCType_Humanoid &&
            manager.getCurrentBehavior()->inAnimState(xStrHash("RA_T_AttackOver"), 0.0f, NULL) && !idleShockwaveDone &&
            model->Anim->Single->Time >= 1.45f) {
            xMat4x3 mat;
            xMat4x3Copy(&mat, (xMat4x3*)&model->Mat[14]);
            xMat4x3Mul(&mat, &mat, (xMat4x3*)model->Mat);
            mat.pos.AddScale(mat.right, -1.2f);
            xMat3x3SMul(&mat, &frame->mat, 0.6f);
            mat.pos.y = frame->mat.pos.y;
            zFXShockwaveStart(&zNPCHammerShockWave, mat.pos, 1.0f);
            EmitShockwaveDecal(mat.pos);
            idleShockwaveDone = TRUE;
            StartRumble(ezNPCRT_Medium, &mat.pos);
        }
        break;
    }
}

void zNPCMelee::EmitShockwaveDecal(xVec3& pos)
{
    if (decalContext.texture) {
        xMat4x3 mat;
        xVec3Copy(&mat.pos, &pos);
        mat.pos.AddScale(frame->mat.up, 0.5f * decalContext.max_dist);
        mat.up = frame->mat.at;
        mat.right = frame->mat.right;
        mat.at.assign(0.0f, -1.0f, 0.0f);
        xDecal::emit(decalContext, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    }
}

void zNPCMelee::ResetInterestingIdleFX()
{
    idleShockwaveDone = FALSE;
}

void zNPCMelee::BehaviorUpdate(F32 dt)
{
    if (ShouldDisplayDamageVisual()) {
        for (S32 i = 0; i < MAX_MELEE_SPARKS; i++) {
            if (sparks[i].time > 0.0f) {
                if (sparks[i].time <= dt) {
                    sparks[i].emitter.stop();
                    sparks[i].time = 0.0f;
                } else {
                    sparks[i].time -= dt;
                    xMat4x3 mat;
                    xModelGetBoneMat(mat, *model, sparks[i].bone);
                    xVec3 loc;
                    loc = mat.pos;
                    sparks[i].emitter.update(loc, dt, 1.0f);
                }
            }
        }

        zCombat* combat = get_combat();
        if (combat) {
            F32 health = (F32)combat->currentHitPoints / (F32)combat->maximumHitPoints;

            if (health <= 0.65f) {
                sparkTimer -= dt;
                if (sparkTimer <= 0.0f) {
                    sparkTimer = 0.75f;
                    emit_sparks(SparksGetRandomIdx(), xrand_RandomRange(15, 25));
                }
            }

            if (health <= 0.5f) {
                smokeTimer -= dt;
                if (smokeTimer <= 0.0f) {
                    smokeTimer = 1.5f + xrand_RandomFloatRange(0.0f, 1.5f);
                    const U32* bones = SparksGetBones();
                    xMat4x3 mat;
                    if (xrand_RandomInt32() & 1) {
                        smokeIdxA = SparksGetRandomIdx();
                        xModelGetBoneMat(mat, *model, bones[smokeIdxA]);
                        smokePosA = mat.pos;
                    } else {
                        smokeIdxB = SparksGetRandomIdx();
                        xModelGetBoneMat(mat, *model, bones[smokeIdxB]);
                        smokePosB = mat.pos;
                    }
                }

                emit_damage_smoke(smokeIdxA, smokePosA, xrand_RandomRange(15, 25));
                emit_damage_smoke(smokeIdxB, smokePosB, xrand_RandomRange(15, 25));
            }
        }
    }
}

F32 zNPCMelee::GetShieldMidHeight()
{
    return 0.3f;
}

F32 zNPCMelee::GetShieldScale()
{
    return 1.33f;
}

void zNPCMelee::GetShieldOffset(xVec3& offset)
{
    offset = SHIELD_OFFSET;
}

xSndGroupHandle zNPCMelee::GetOneLinerSoundHandle(ezNPCOneLinerType type)
{
    if (GetVariant() == 0) {
        U32 sounds[ezOLT_Total] = {
            HASH_MM_OneLiner_Noticing, HASH_MM_OneLiner_Attacking, HASH_MM_OneLiner_Retreating,
            HASH_MM_OneLiner_TakingDamage, HASH_MM_OneLiner_PickedUp, HASH_MM_OneLiner_Frozen,
            HASH_MM_OneLiner_Defeated, HASH_MM_OneLiner_Blocking, 0
        };
        if (sounds[type]) {
            return xSndMgrGetSoundGroup(sounds[type]);
        }
    } else {
        U32 sounds[ezOLT_Total] = {
            HASH_MME_OneLiner_Noticing, HASH_MME_OneLiner_Attacking, HASH_MME_OneLiner_Retreating,
            HASH_MME_OneLiner_TakingDamage, HASH_MME_OneLiner_PickedUp, HASH_MME_OneLiner_Frozen,
            HASH_MME_OneLiner_Defeated, HASH_MME_OneLiner_Blocking, 0
        };
        if (sounds[type]) {
            return xSndMgrGetSoundGroup(sounds[type]);
        }
    }
    return ISND_INVALID_SND_GROUP_HANDLE;
}

U32 zNPCHumanThrowableDestroyCB(xEnt* ent, void* context, bool destroy)
{
    return ((zNPCCommon*)ent)->manager.getCurrentBehavior()->ThrowableDestroy(context, destroy);
}

U32 zNPCHumanThrowableCollideCB(F32& blastRadius, xEnt* ent, xEnt* hit, const xVec3* point, const xVec3* vel,
                                F32 damageMultiplier, F32 radiusMultiplier, void* context)
{
    return ((zNPCCommon*)ent)->manager.getCurrentBehavior()->ThrowableCollide(blastRadius, hit, point, vel,
                                                                              damageMultiplier, radiusMultiplier,
                                                                              context);
}

void zNPCHumanThrowable::scene_setup()
{
    moreFlags |= k_MORE_FLAGS_THROWABLE;
    asset->moreFlags |= k_MORE_FLAGS_THROWABLE;
    if (!zThrowableSystemModelAddedBeforeSort(asset->modelInfoID)) {
        zThrowableSystemRegister(asset->modelInfoID, get_throw_anim_code(), 50.0f, 100.0f, 0.0f, 0.5f, 0.0f,
                                 zNPCHumanThrowableCollideCB, NULL, zNPCHumanThrowableDestroyCB, NULL, NULL, NULL, 0,
                                 NULL, NULL);
    }
    zNPCCommon::scene_setup();
}

U32 zNPCHumanThrowable::get_throw_anim_code()
{
    return manager.getCurrentBehavior()->getThrowAnimCode();
}

void zNPCHumanThrowable::culling_changed()
{
    if (baseFlags & k_XBASE_IS_UPDATE_CULLED) {
        U32 projectileType = xStrHash("projectile");
        behavior* current = get_current_behavior();
        if (current && current->type == projectileType) {
            manager.setBehavior(manager.getDeathBehavior());
        }
    }
}

} // namespace zNPC
