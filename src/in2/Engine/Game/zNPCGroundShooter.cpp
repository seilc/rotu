#include "xCommon.h"
#include "zNPCGroundShooter.h"

#include "xAnim.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xMathInlines.h"
#include "xRand.h"
#include "xString.h"
#include "zCineFXShared.h"
#include "zCombat.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zNPCAssetGroundShooter.h"
#include "zNPCCombat.h"
#include "zNPCLevelSpecific.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileTrackingGrub.h"
#include "zPlayer.h"

#include <string.h>

namespace {

const xVec3 SHIELD_OFFSET = { 0.2f, 1.6f, 0.0f };

} // namespace

namespace zNPC {

bool zNPCGroundShooterChooseAttackToMeleeAttackTest(xEnt*, behavior*, behavior*)
{
    return false;
}

bool zNPCGroundShooterChooseAttackToStepInTest(xEnt* owner, behavior*, behavior*)
{
    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    if (!npc->CanChase()) {
        return false;
    }
    F32 dist = npc->perception.GetPriorityTargetDistance();
    if (dist <= xsqr(22.0f) && dist >= npc->detectionRadius2) {
        return true;
    }
    return false;
}

bool zNPCGroundShooterChooseAttackToChaseTest(xEnt* owner, behavior*, behavior*)
{
    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    if (!npc->CanChase()) {
        return false;
    }
    F32 dist = npc->perception.GetPriorityTargetDistance();
    if (dist <= xsqr(24.0f) && dist >= xsqr(22.0f)) {
        return true;
    }
    return false;
}

bool zNPCGroundShooterChooseAttackToRunAwayTest(xEnt* owner, behavior*, behavior*)
{
    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    if (!npc->CanChase()) {
        return false;
    }
    if (npc->GetVariant() == 1) {
        return false;
    }
    const xVec3* pos = xEntGetPos(owner);
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (pos->Distance2(*xEntGetPos(CURPLAYERS[i])) <= xsqr(5.0f)) {
            return true;
        }
    }
    return false;
}

bool zNPCGroundShooterDamageStandingToRunawayTest(xEnt* owner, behavior* current, behavior*)
{
    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    if (!npc->CanChase()) {
        return false;
    }
    if (npc->GetVariant() == 1) {
        return false;
    }
    if (current->hasAnimEnded(NULL)) {
        if (xurand() >= zNPCLevelSpecificGetRunawayChance()) {
            return false;
        }
        zCombat* combat = npc->get_combat();
        if (combat && (F32)combat->currentHitPoints / (F32)combat->maximumHitPoints <= 0.5f) {
            return true;
        }
    }
    return false;
}

bool zNPCGroundShooterStandingDamageToMeleeAttackTest(xEnt* owner, behavior* current, behavior*)
{
    if (!((zNPCGroundShooter*)owner)->CanAttack()) {
        return false;
    }
    if (current->hasAnimEnded(NULL)) {
        return true;
    }
    return false;
}

bool zNPCGroundShooter_EnterShootTest(xEnt* owner, behavior*, behavior*)
{
    const xVec3* pos = xEntGetPos(owner);
    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    xEnt* target = npc->perception.GetPriorityTarget();
    if (target == CURPLAYERS[0] || target == CURPLAYERS[1]) {
        F32 dist = npc->DistanceToPriorityTarget();
        if (dist < xsqr(5.0f) || dist > npc->detectionRadius2) {
            return false;
        }
    }
    if (!npc->ShootTimerExpired()) {
        return false;
    }
    return true;
}

bool zNPCGroundShooterShootToChooseAttackTest(xEnt*, behavior* current, behavior*)
{
    zNPCGroundShooterShoot* shoot = (zNPCGroundShooterShoot*)current;
    return shoot->action == 6 && shoot->actionTime >= 1.0f;
}

bool zNPCGroundShooterShootToCoverTest(xEnt*, behavior* current, behavior*)
{
    zNPCGroundShooterShoot* shoot = (zNPCGroundShooterShoot*)current;
    if (shoot->action == 6 && shoot->actionTime >= 0.3f && shoot->returnToCover) {
        shoot->returnToCover = false;
        return true;
    }
    return false;
}

bool zNPCGroundShooterShootToRunawayTest(xEnt* owner, behavior* current, behavior*)
{
    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    if (!npc->CanChase()) {
        return false;
    }
    if (npc->GetVariant() == 1) {
        return false;
    }
    if (((zNPCGroundShooterShoot*)current)->action == 2) {
        const xVec3* pos = xEntGetPos(owner);
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (pos->Distance2(*xEntGetPos(CURPLAYERS[i])) <= xsqr(5.0f)) {
                return true;
            }
        }
    }
    return false;
}

bool zNPCGroundShooterShootToMeleeAttackTest(xEnt* owner, behavior* current, behavior* next)
{
    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    if (!npc->CanAttack()) {
        return false;
    }
    xEnt* target = npc->perception.GetPriorityTarget();
    if (npc->GetVariant() != 1 && (target == CURPLAYERS[0] || target == CURPLAYERS[1])) {
        return false;
    }
    return zNPCMelee_StepInToMeleeAttackTest(owner, current, next);
}

void zNPCGroundShooterShoot::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "SH_L_Aim01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SH_T_Shoot01", 0, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
    xAnimTableNewState(table, "SH_L_Alert01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, NULL);
}

void zNPCGroundShooterShoot::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    action = 0;
    actionTime = 0.0f;
    aimTime = xrand_RandomFloatRange(0.5f, 1.5f);
    returnToCover = prev_behavior == owner->manager.getCoverBehavior();
    canDodge = !returnToCover;
}

void zNPCGroundShooterShoot::exitBehavior()
{
    currentPattern++;
    if (currentPattern >= 5) {
        currentPattern = 0;
    }
    if (returnToCover) {
        owner->manager.getCoverBehavior()->exitBehavior();
    }
    ((zNPCGroundShooter*)owner)->ResetShootTimer();
    ((zNPCGroundShooter*)owner)->SetBlendToVerticalNormal(TRUE);
}

void zNPCGroundShooterShoot::setup()
{
    firingPattern = currentPattern = ((zNPCAssetGroundShooter*)owner->get_instance()->get_npc_asset())->firingPattern;
}

void zNPCGroundShooterShoot::FiringPatternSingleShotUpdate(F32)
{
    if (!inAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL)) {
        setAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL);
        owner->model->Anim->Single->CurrentSpeed = 1.0f;
        owner->model->Anim->Single->State->Speed = 1.0f;
        FireProjectile();
        shotsRemaining--;
    }
}

void zNPCGroundShooterShoot::FiringPatternRapidShotUpdate(F32 dt)
{
    if (!inAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL)) {
        if (!TestAim(dt)) {
            Aim(dt);
        }
        fireTimer -= dt;
        if (fireTimer <= 0.0f) {
            setAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL);
            owner->model->Anim->Single->CurrentSpeed = 2.0f;
            FireProjectile();
            shotsRemaining--;
        }
    }
}

void zNPCGroundShooterShoot::FiringPatternHorizontalSweepUpdate(F32 dt)
{
    if (!inAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL)) {
        if (std::fabsf(turnAngle) > 0.0f) {
            turnAngle -= apply_angle_diff(turnAngle, dt, ((zNPCGroundShooter*)owner)->GetTurnSpeed());
        } else {
            fireTimer -= dt;
            if (fireTimer <= 0.0f && std::fabsf(sweepAngle) >= std::fabsf(sweepStep)) {
                setAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL);
                owner->model->Anim->Single->CurrentSpeed = 2.0f;
                FireProjectile();
                shotsRemaining--;
                sweepAngle = 0.0f;
            } else {
                sweepAngle += apply_angle_diff(sweepStep - sweepAngle, dt, ((zNPCGroundShooter*)owner)->GetTurnSpeed());
            }
        }
    }
}

void zNPCGroundShooterShoot::FiringPatternVerticalSweepUpdate(F32 dt)
{
    if (!inAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL)) {
        F32 angle = ((zNPCGroundShooter*)owner)->GetVerticalAimAngle();
        fireTimer -= dt;
        if (fireTimer <= 0.0f) {
            setAnimState(xStrHash("SH_T_SHOOT01"), 0.0f, NULL);
            owner->model->Anim->Single->CurrentSpeed = 2.0f;
            FireProjectile();
            shotsRemaining--;
            ((zNPCGroundShooter*)owner)->SetVerticalAimAngle(angle + sweepStep);
        }
    }
}

void zNPCGroundShooterShoot::FireProjectile()
{
    if (owner->GetVariant() == 1) {
        TGrubConfig config;
        memset(&config, 0, sizeof(config));
        config.owner = owner;
        config.target = owner->perception.GetPriorityTarget();
        config.damage = 10;
        xVec3Copy(&config.startDir, &aimMat.right);
        xVec3Copy(&config.startPos, &aimMat.pos);
        config.startPos.AddScale(config.startDir, 3.0f);
        zNPCProjectileTrackingGrub::GetSystem()->CreateProjectile(&config);
    } else {
        GrubConfig config;
        memset(&config, 0, sizeof(config));
        config.owner = owner;
        config.damage = 10;
        xVec3Copy(&config.startPos, &aimMat.pos);
        xVec3Copy(&config.dir, &aimMat.right);
        config.startPos.AddScale(config.dir, 3.0f);
        zNPCProjectileGrub::GetSystem()->CreateProjectile(&config);
    }
    owner->StartRumble(ezNPCRT_Small, NULL);
}

void zNPCGroundShooterShoot::Aim(F32 dt)
{
    F32 maxAngle = PI / 4 * dt;
    xVec3 aimDir, toTarget;
    xVec3Copy(&aimDir, &aimMat.right);

    xEnt* target = owner->perception.GetPriorityTarget();
    xVec3 targetPos = target->bound.sph.center;
    xVec3 offset;
    offset.Sub(aimMat.pos, targetPos);
    offset.safe_normalize(aimDir);
    offset.Scale(1.5f);
    targetPos.Add(offset);
    toTarget.Sub(targetPos, aimMat.pos);

    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    F32 angle = get_angle_difference(&aimDir, &toTarget);
    if (!xfeq0(angle)) {
        apply_angle_diff(angle, dt, npc->GetTurnSpeed());
    }

    xMat4x3 mat, boneMat, rotMat;
    mat = aimMat;
    xMat4x3Copy(&boneMat, (xMat4x3*)&owner->model->Mat[3]);
    xMat4x3Mul(&boneMat, &boneMat, (xMat4x3*)owner->model->Mat);
    xMat4x3RotY(&rotMat, angle, &boneMat.pos);
    xMat4x3Mul(&mat, &mat, &rotMat);

    xVec3 dir;
    xVec3Copy(&dir, &mat.right);
    xVec3 toTarget2, muzzle;
    muzzle.Sub(mat.pos, boneMat.pos);
    xVec3 muzzleDir;
    xVec3Copy(&muzzleDir, &muzzle);
    muzzleDir.safe_normalize(muzzle);
    xVec3 muzzleBack;
    xVec3Copy(&muzzleBack, &muzzleDir);
    muzzleBack.negate();
    xVec3 boneToTarget;
    boneToTarget.Sub(targetPos, boneMat.pos);
    xVec3 boneToTargetDir;
    xVec3Copy(&boneToTargetDir, &boneToTarget);
    boneToTargetDir.safe_normalize(boneToTarget);

    F32 targetAngle = xacos(muzzleDir.dot(boneToTargetDir));
    F32 muzzleAngle = xacos(muzzleBack.dot(dir));
    toTarget2.Sub(targetPos, mat.pos);

    xVec3 normal;
    normal.cross(muzzle, dir);
    normal.cross(normal, muzzle);
    F32 delta, sign;
    if (normal.dot(dir) * normal.dot(toTarget2) > 0.0f) {
        sign = -1.0f;
    } else {
        sign = 1.0f;
    }
    delta = -(targetAngle +
              sign * (PI - muzzleAngle - xasin(muzzle.length() * isin(muzzleAngle) / boneToTarget.length())));
    if (delta < -maxAngle) {
        delta = -maxAngle;
    } else if (delta > maxAngle) {
        delta = maxAngle;
    }
    ((zNPCGroundShooter*)owner)->SetVerticalAimAngle(delta + ((zNPCGroundShooter*)owner)->GetVerticalAimAngle());

    xVec3 up = { 0.0f, 1.0f, 0.0f };
    xVec3 side;
    side.cross(up, aimDir);
    side.normalize();
    side.Add(boneMat.pos);
    xMat4x3ToLocal(((zNPCGroundShooter*)owner)->GetRotationAxis(), &boneMat, &side);
    ((zNPCGroundShooter*)owner)->SetVerticalAimAngle(
        CLAMP(((zNPCGroundShooter*)owner)->GetVerticalAimAngle(), -PI / 4, PI / 4));
}

bool zNPCGroundShooterShoot::TestAim(F32)
{
    bool aimed = false;
    xVec3 toTarget, aimDir;
    xVec3Copy(&aimDir, &aimMat.right);

    xEnt* target = owner->perception.GetPriorityTarget();
    xVec3 targetPos = target->bound.sph.center;
    xVec3 offset;
    offset.Sub(aimMat.pos, targetPos);
    offset.safe_normalize(aimDir);
    offset.Scale(1.5f);
    targetPos.Add(offset);
    toTarget.Sub(targetPos, aimMat.pos);

    F32 dist = toTarget.dot(aimDir);
    if (dist > 0.0f) {
        xVec3 closest;
        closest.AddScale(aimMat.pos, aimDir, dist);
        xVec3 miss;
        miss.Sub(targetPos, closest);
        if (miss.length2() <= xsqr(0.1f)) {
            aimed = true;
        }
    }
    return aimed;
}

void zNPCGroundShooterShoot::FiringPatternPrepare(F32)
{
    fireTimer = 0.0f;
    F32 direction = 1.0f;
    switch (currentPattern) {
    case 0:
        shotsRemaining = 1;
        break;
    case 1:
        shotsRemaining = 3;
        break;
    case 3:
        direction = -1.0f;
    case 2:
        shotsRemaining = 4;
        sweepStep = PI / 2 / shotsRemaining * direction;
        sweepAngle = 0.0f;
        turnAngle = 1.25f * (-PI / 4 * direction);
        break;
    case 4:
        shotsRemaining = 4;
        ((zNPCGroundShooter*)owner)->SetVerticalAimAngle(-PI / 8);
        sweepStep = PI / 4 / shotsRemaining;
        break;
    }
}

void zNPCGroundShooterShoot::updateBehavior(F32 dt)
{
    actionTime += dt;
    if (action != 3 && firingPattern != currentPattern) {
        currentPattern = firingPattern;
    }

    xMat4x3Copy(&aimMat, (xMat4x3*)&owner->model->Mat[16]);
    xMat4x3Mul(&aimMat, &aimMat, (xMat4x3*)owner->model->Mat);
    xVec3 muzzle = { -1.0f, 0.0f, 0.25f };
    xMat4x3ToWorld(&muzzle, &aimMat, &muzzle);
    xVec3Copy(&aimMat.pos, &muzzle);

    if (!owner->perception.GetPriorityTarget() && action != 6) {
        setAnimState(xStrHash("SH_L_Alert01"), 0.3f, NULL);
        SetActionExitWait();
        actionTime = 0.0f;
        return;
    }

    zNPCGroundShooter* npc = (zNPCGroundShooter*)owner;
    switch (action) {
    case 0: {
        xVec2 facing;
        facing.x = owner->frame->mat.at.x;
        facing.y = owner->frame->mat.at.z;
        xVec2 toTarget;
        toTarget.x = owner->perception.GetPriorityTargetPos()->x - owner->frame->mat.pos.x;
        toTarget.y = owner->perception.GetPriorityTargetPos()->z - owner->frame->mat.pos.z;
        toTarget.safe_normalize(facing);
        if (toTarget.dot(facing) > 0.9f) {
            action = 1;
            actionTime = 0.0f;
            setAnimState(xStrHash("SH_L_Aim01"), 0.3f, NULL);
            SetActionAim();
        } else {
            turn_to_face_pos(npc->perception.GetPriorityTargetPos(), dt, npc->GetTurnSpeed());
        }
        break;
    }
    case 1:
    case 6: {
        xVec3* targetPos = npc->perception.GetPriorityTargetPos();
        if (targetPos) {
            turn_to_face_pos(targetPos, dt, npc->GetTurnSpeed());
        }
        break;
    }
    case 2:
        if (TestAim(dt)) {
            if (actionTime >= aimTime || returnToCover) {
                action = 3;
                FiringPatternPrepare(dt);
                actionTime = 0.0f;
            }
        } else if (actionTime >= 10.0f) {
            setAnimState(xStrHash("SH_L_Alert01"), 0.3f, NULL);
            SetActionExitWait();
            action = 6;
            actionTime = 0.0f;
        } else {
            Aim(dt);
        }
        break;
    case 3:
        switch (currentPattern) {
        case 0:
            FiringPatternSingleShotUpdate(dt);
            break;
        case 1:
            FiringPatternRapidShotUpdate(dt);
            break;
        case 2:
        case 3:
            FiringPatternHorizontalSweepUpdate(dt);
            break;
        case 4:
            FiringPatternVerticalSweepUpdate(dt);
            break;
        }
        break;
    }

    if (inAnimState(xStrHash("SH_T_Shoot01"), 0.0f, NULL) && hasAnimEnded(NULL)) {
        if (ShotsRemaining()) {
            setAnimState(xStrHash("SH_L_Aim01"), 0.3f, NULL);
            ResetCoolDown();
        } else if (KeepShooting()) {
            setAnimState(xStrHash("SH_L_Aim01"), 0.3f, NULL);
            SetActionAim();
        } else {
            setAnimState(xStrHash("SH_L_Alert01"), 0.3f, NULL);
            SetActionExitWait();
        }
    }
}

U32 zNPCGroundShooterShoot::SetActionAim()
{
    action = 2;
    actionTime = 0.0f;
    ((zNPCGroundShooter*)owner)->SetBlendToVerticalNormal(FALSE);
    return 0;
}

U32 zNPCGroundShooterShoot::SetActionExitWait()
{
    action = 6;
    actionTime = 0.0f;
    ((zNPCGroundShooter*)owner)->SetBlendToVerticalNormal(TRUE);
    return 0;
}

U32 zNPCGroundShooterShoot::KeepShooting()
{
    if (returnToCover) {
        return FALSE;
    }
    return FALSE;
}

U32 zNPCGroundShooterShoot::ShotsRemaining()
{
    bool remaining = shotsRemaining > 0;
    if (remaining) {
        ResetCoolDown();
    }
    return remaining;
}

U32 zNPCGroundShooterShoot::ResetCoolDown()
{
    fireTimer = 0.2f;
    return 0;
}

bool zNPCGroundShooterCoverToShootTest(xEnt*, behavior* current, behavior*)
{
    zNPCGroundShooterCover* cover = (zNPCGroundShooterCover*)current;
    if (cover->ShootFromCover()) {
        cover->leaveCover = false;
        return true;
    }
    return false;
}

void zNPCGroundShooterCover::enterBehavior(const zNPCCommonBehavior* prev_behavior)
{
    shootTimer = xrand_RandomFloatRange(1.0f, 5.0f);
    leaveCover = true;
    zNPCMeleeCover::enterBehavior(prev_behavior);
}

void zNPCGroundShooterCover::updateBehavior(F32 dt)
{
    if (atCover) {
        shootTimer -= dt;
    }
    zNPCMeleeCover::updateBehavior(dt);
}

void zNPCGroundShooterCover::exitBehavior()
{
    if (leaveCover) {
        zNPCMeleeCover::exitBehavior();
    }
    leaveCover = true;
}

bool zNPCGroundShooterChooseAttackToShuffleAndTauntTest(xEnt* owner, behavior*, behavior*)
{
    return !((zNPCGroundShooter*)owner)->ShootTimerExpired();
}

void zNPCGroundShooterMeleeAttack::enterBehavior(const zNPCCommonBehavior*)
{
    xEnt* target = owner->perception.GetPriorityTarget();
    if (target) {
        owner->SetAttackingPlayerEnt(target, 2.0f);
    }
    setAnimState(xStrHash("RA_T_AttackSwing"), 0.3f, NULL);
    owner->SetRandomAnimSpeed(0.8f, 1.2f);
    widget.enter((zNPCMelee*)owner);
}

zNPCGroundShooter::zNPCGroundShooter()
{
}

void zNPCGroundShooter::init(zNPCInstance* init_inst)
{
    zNPCMelee::init(init_inst);
    turnSpeed = 4 * PI / 3;
    blendToVerticalNormal = TRUE;
    ResetShootTimer();
}

static xHierarchyBoundInitData sNPCGroundShooterCharacterBounds[] = {
    { 14, 0.5f, zHT_LEFT },
    { 6, 0.5f, zHT_RIGHT },
    { 5, 0.4f, zHT_FRONT },
    { 27, 0.4f, zHT_LEFT },
    { 28, 0.4f, zHT_LEFT },
    { 23, 0.4f, zHT_RIGHT },
    { 24, 0.4f, zHT_RIGHT },
    { 3, 0.6f, zHT_FRONT },
    { 21, 0.5f, zHT_BACK },
    { 22, 0.5f, zHT_BACK },
    { -2, 0.0f, 0 },
};

static zCombatAttack sGroundShooterCombatAttackBasic[1];
static zCombatAttack sGroundShooterCombatAttackElite[1];

static zNPCCombatInitData sGroundShooterCombatInitDataBasic = {
    sNPCGroundShooterCharacterBounds, 1.3f, sGroundShooterCombatAttackBasic, ARRAY_LENGTH(sGroundShooterCombatAttackBasic)
};
static zNPCCombatInitData sGroundShooterCombatInitDataElite = {
    sNPCGroundShooterCharacterBounds, 1.3f, sGroundShooterCombatAttackElite, ARRAY_LENGTH(sGroundShooterCombatAttackElite)
};

static void SetUpCombatAttacks()
{
    sGroundShooterCombatAttackBasic[0].state = xStrHash("RA_T_AttackSwing");
    sGroundShooterCombatAttackBasic[0].attackStart = 0.0f;
    sGroundShooterCombatAttackBasic[0].attackEnd = 10.0f;
    sGroundShooterCombatAttackBasic[0].attackRadius = 0.5f;
    sGroundShooterCombatAttackBasic[0].damage = 20;
    sGroundShooterCombatAttackBasic[0].source = zHS_ENEMY_DAMAGE;
    sGroundShooterCombatAttackBasic[0].velocityAway = 8.0f;
    sGroundShooterCombatAttackBasic[0].hitBones[0].bone = 8;
    sGroundShooterCombatAttackBasic[0].hitBones[0].boneOffset.assign(0.0f, 0.0f, -0.25f);

    sGroundShooterCombatAttackElite[0].state = xStrHash("RA_T_AttackSwing");
    sGroundShooterCombatAttackElite[0].attackStart = 0.0f;
    sGroundShooterCombatAttackElite[0].attackEnd = 10.0f;
    sGroundShooterCombatAttackElite[0].attackRadius = 0.5f;
    sGroundShooterCombatAttackElite[0].damage = 20;
    sGroundShooterCombatAttackElite[0].source = zHS_ENEMY_DAMAGE;
    sGroundShooterCombatAttackElite[0].velocityAway = 8.0f;
    sGroundShooterCombatAttackElite[0].hitBones[0].bone = 8;
    sGroundShooterCombatAttackElite[0].hitBones[0].boneOffset.assign(0.0f, 0.0f, -0.25f);
}

zNPCCombatInitData* zNPCGroundShooter::GetCombatData()
{
    U32 variant = GetVariant();
    if (variant == 0) {
        return &sGroundShooterCombatInitDataBasic;
    } else if (variant == 1) {
        return &sGroundShooterCombatInitDataElite;
    }
    return &sGroundShooterCombatInitDataBasic;
}

void zNPCGroundShooter::create_anim_table(xAnimTable* table)
{
    zNPCMelee::create_anim_table(table);
    zNPCGroundShooterShoot::create_anim_table(table);
}

void zNPCGroundShooter::InitCombatAttacks()
{
    SetUpCombatAttacks();

    ResetHitReactionTable(NPC_TYPE_SHOOTER, zHR_FlyBack, zHR_Smash);
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL1] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL2] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_ICE_GLIDE_LEVEL3] = zHR_FlyIceGlide;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_INCREDISLAM_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_INCREDISLAM_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_INCREDISLAM_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_3_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL1] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_MRI_4_LEVEL3] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_1_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_2_LEVEL3] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_3_LEVEL3] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL2] = zHR_FlyUp;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_PUNCH_FRO_4_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_LEDGE_UP] = zHR_Damage;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL1] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL2] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_DODGE_ROLL_LEVEL3] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_NUKE_MRI] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_NUKE_FRO] = zHR_FlyBack;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Normal][zHS_THROW] = zHR_FlyBackFar;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_ICE_GLIDE_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_INCREDISLAM_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_INCREDISLAM_FALL_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_1_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_2_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_3_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_MRI_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_1_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL1] = zHR_None;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL2] = zHR_None;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_2_LEVEL3] = zHR_None;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_3_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL1] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL2] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_PUNCH_FRO_4_LEVEL3] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_LEDGE_UP] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL1] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL2] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_DODGE_ROLL_LEVEL3] = zHR_InstaThaw;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_NUKE_MRI] = zHR_Smash;
    hitReactionTable[NPC_TYPE_SHOOTER][zHRS_Frozen][zHS_NUKE_FRO] = zHR_Smash;
}

static const U32 sGroundShooterSparkBones[] = { 15, 19, 17, 20, 14, 5, 6, 7, 8, 9, 13 };

const U32* zNPCGroundShooter::SparksGetBones()
{
    return sGroundShooterSparkBones;
}

bool zNPCGroundShooter::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                                    U32 to_param_widget_id)
{
    switch (to_event) {
    case eEventNPCRangerSetFiringPattern:
        shootState->SetFiringPattern(to_param[0]);
        return true;
    case eEventNPCRetreatToCover:
        if (manager.getCurrentBehavior() == shootState && shootState->returnToCover) {
            ((zNPCMeleeCover*)manager.getCoverBehavior())->SetCoverPoint((zNPCCoverPoint*)to_param_widget);
            return true;
        }
        return zNPCMelee::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    }
    return zNPCMelee::systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zNPCGroundShooter::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(shootState, zNPCGroundShooterShoot);
    zNPC_ADD_BEHAVIOR(coverState, zNPCGroundShooterCover);
    zNPC_ADD_BEHAVIOR(meleeAttackState, zNPCGroundShooterMeleeAttack);
    zNPCMelee::BuildStateMachine();
    shootState->setFlags(zBEHAVIORFLAG_Attack);
    meleeAttackState->setFlags(zBEHAVIORFLAG_Attack);
    chooseAttackState->insertTest(
        combatIdleState, zNPCMelee_NoTargetTest, meleeAttackState, zNPCMelee_ChooseAttackToMeleeAttackTest,
        runawayState, zNPCGroundShooterChooseAttackToRunAwayTest, "zNPCGroundShooterChooseAttackToRunAwayTest");
    chooseAttackState->insertTest(
        runawayState, zNPCGroundShooterChooseAttackToRunAwayTest, meleeAttackState,
        zNPCMelee_ChooseAttackToMeleeAttackTest, shootState, zNPCGroundShooter_EnterShootTest,
        "zNPCGroundShooter_EnterShootTest");
    damageStandingState->insertTest(
        runawayState, zNPCMelee_DamageStandingToRunawayTest, combatIdleState, zNPCMeleeDamageStandingExitTest,
        meleeAttackState, zNPCGroundShooterStandingDamageToMeleeAttackTest,
        "zNPCGroundShooterStandingDamageToMeleeAttackTest");
    shootState->addTest(coverState, zNPCGroundShooterShootToCoverTest, "zNPCGroundShooterShootToCoverTest", 0.0f);
    shootState->addTest(chooseAttackState, zNPCGroundShooterShootToChooseAttackTest, "zNPCGroundShooterShootToChooseAttackTest", 0.0f);
    shootState->addTest(runawayState, zNPCGroundShooterShootToRunawayTest, "zNPCGroundShooterShootToRunawayTest", 0.0f);
    shootState->addTest(meleeAttackState, zNPCGroundShooterShootToMeleeAttackTest, "zNPCGroundShooterShootToMeleeAttackTest", 0.0f);
    coverState->addTest(shootState, zNPCGroundShooterCoverToShootTest, "zNPCGroundShooterCoverToShootTest", 0.0f);
    chooseAttackState->addTest(shuffleAndTauntState, zNPCGroundShooterChooseAttackToShuffleAndTauntTest, "zNPCGroundShooterChooseAttackToShuffleAndTauntTest", 0.0f);
    chooseAttackState->replaceTest(
        meleeAttackState, zNPCMelee_ChooseAttackToMeleeAttackTest, meleeAttackState,
        zNPCGroundShooterChooseAttackToMeleeAttackTest, "zNPCGroundShooterChooseAttackToMeleeAttackTest");
    chooseAttackState->replaceTest(
        stepInState, zNPCMelee_ChooseAttackToStepInTest, stepInState, zNPCGroundShooterChooseAttackToStepInTest,
        "zNPCGroundShooterChooseAttackToStepInTest");
    chooseAttackState->replaceTest(
        chaseState, zNPCMelee_ChooseAttackToChaseTest, chaseState, zNPCGroundShooterChooseAttackToChaseTest,
        "zNPCGroundShooterChooseAttackToChaseTest");
    damageStandingState->replaceTest(
        runawayState, zNPCMelee_DamageStandingToRunawayTest, runawayState, zNPCGroundShooterDamageStandingToRunawayTest,
        "zNPCGroundShooterDamageStandingToRunawayTest");
}

void zNPCGroundShooter::SetDefaultAndEventStates()
{
    zNPCMelee::SetDefaultAndEventStates();
    manager.setRangeAttackBehavior(shootState);
}

U32 zNPCGroundShooter::GetVariant()
{
    return inst->get_npc_asset()->npcFlags & 0x1;
}

void zNPCGroundShooter::SetVariantFlags()
{
    U32 variant = GetVariant();
    if (variant == 0) {
        canBlock = true;
        canDodge = false;
        canJump = true;
    } else if (variant == 1) {
        canBlock = true;
        canDodge = true;
        canJump = true;
    }
}

void zNPCGroundShooter::ResetShootTimer()
{
    shootTimer = zNPCLevelSpecificGetRangerFireTimer();
}

void zNPCGroundShooter::update_npc(F32 dt)
{
    zNPCCommon::update_npc(dt);
    UpdateShootTimer(dt);
}

void zNPCGroundShooter::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    if (!xfeq0(verticalAimAngle)) {
        xQuat rot;
        xVec3 axis = { 1.0f, 0.0f, 0.0f };
        xVec3Copy(&axis, &rotationAxis);
        xQuatFromAxisAngle(&rot, &axis, -verticalAimAngle);
        xQuatMul(&quat[3], &rot, &quat[3]);
    }
    if (blendToVerticalNormal) {
        verticalAimAngle -= CLAMP(verticalAimAngle, -PI / 4 * globals.update_dt, PI / 4 * globals.update_dt);
    }
    zNPCCommon::before_anim_matrices(play, quat, tran, boneCount);
}

F32 zNPCGroundShooter::GetShieldMidHeight()
{
    return 0.5f;
}

F32 zNPCGroundShooter::GetShieldScale()
{
    return 1.5f;
}

void zNPCGroundShooter::GetShieldOffset(xVec3& offset)
{
    offset = SHIELD_OFFSET;
}

xSndGroupHandle zNPCGroundShooter::GetOneLinerSoundHandle(ezNPCOneLinerType type)
{
    if (GetVariant() == 0) {
        U32 sounds[ezOLT_Total] = {
            HASH_RA_OneLiner_Noticing, HASH_RA_OneLiner_Attacking, HASH_RA_OneLiner_Retreating,
            HASH_RA_OneLiner_TakingDamage, HASH_RA_OneLiner_PickedUp, HASH_RA_OneLiner_Frozen,
            HASH_RA_OneLiner_Defeated, HASH_RA_OneLiner_Blocking, 0
        };
        if (sounds[type]) {
            return xSndMgrGetSoundGroup(sounds[type]);
        }
    } else {
        U32 sounds[ezOLT_Total] = {
            HASH_RAE_OneLiner_Noticing, HASH_RAE_OneLiner_Attacking, HASH_RAE_OneLiner_Retreating,
            HASH_RAE_OneLiner_TakingDamage, HASH_RAE_OneLiner_PickedUp, HASH_RAE_OneLiner_Frozen,
            HASH_RAE_OneLiner_Defeated, HASH_RAE_OneLiner_Blocking, 0
        };
        if (sounds[type]) {
            return xSndMgrGetSoundGroup(sounds[type]);
        }
    }
    return ISND_INVALID_SND_GROUP_HANDLE;
}

static bool sFiringUT15;

void zNPCGroundShooter::cinfxUpdateUT15(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (fxrec->flg_stat & NCIN_FXF_START) {
        sFiringUT15 = false;
    }

    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    }
}

void zNPCGroundShooter::cinfxAnimateUT15(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32, U32, U32&)
{
    if (!sFiringUT15) {
        sFiringUT15 = true;

        xMat4x3 mat;
        xMat4x3Mul(&mat, (const xMat4x3*)&animMat[fxrec->index.idx_bone], (const xMat4x3*)animMat);

        GrubConfig config;
        memset(&config, 0, sizeof(config));
        config.owner = NULL;
        config.damage = 10;
        xVec3Copy(&config.startPos, &mat.pos);
        xVec3Copy(&config.dir, &mat.right);
        zNPCProjectileGrub::GetSystem()->CreateProjectile(&config);
    }
}

void zNPCGroundShooter::cinfxRenderUT15(const zCutsceneMgr*, NCINEntry*)
{
}

} // namespace zNPC
